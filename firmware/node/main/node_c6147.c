/**
 * @file node_c6147.c
 * @brief The Waveshare ESP32-C6-Touch-LCD-1.47's bring-up (node.h): the
 *        board's one I2C bus, the TF card off the display's bus, the
 *        touch controller's reset, the JD9853 display with its frame in
 *        internal RAM and its backlight, and the board's power.
 *
 * Start order (nc_board_c6147.h), before the role starts: GPIO4 (the TF
 * card's chip select) high, so the card leaves the clock and data lines it
 * shares with the display; the I2C bus on GPIO18 (SDA) and GPIO19 (SCL),
 * R11 and R12 10kΩ to 3V3 on the board, internal pull-ups off; the
 * AXS5106L's reset (GPIO20) low 10ms, high, 50ms wait; the display
 * (jd9853.c), a frame of 172 x 320 RGB565 pixels (110,080 bytes) from
 * internal RAM cleared to the faces' background and sent, the backlight
 * at 100%; the board's power (node_ws185_pwr.c: the BOOT key, dimming,
 * AUTO OFF, the cutoff, deep sleep as the off).  Before that sleep
 * node_board_sleep() powers the QMI8658 down, puts the display in sleep in
 * and holds the backlight's pin and the touch controller's reset low: the
 * board keeps 3V3 through it.  The board has no PSRAM:
 * the frame takes internal RAM before Bluetooth LE starts.
 *
 * The faces from the first on, and the touch reads, are node_rdisp.c's,
 * which draws into the same frame (node_board_frame()) with
 * dkr_render_scene().  One mutex (node_board_lcd_take()) keeps a draw and
 * a flush from two tasks apart.  The bus stays open for the board's life:
 * the angle role's QMI8658 (node_ang.c), the power role's INA228 and
 * TMP1075s (node_pwr.c) and the touch controller all take it
 * (node_board_i2c()).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if CONFIG_RCNODE_BOARD_C6147

#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "dk518_face.h"
#include "nc_lcd.h"
#include "qmi8658.h"
#include "ui_theme.h"

/** @brief The log's tag. */
static const char *TAG = "c6147";
/** @brief The QMI8658's clock and timeout for the power-down, Hz and
 *         ms. @{ */
#define IMU_HZ         400000u
#define IMU_TIMEOUT_MS 20      /**< one write's timeout */
/** @} */

/** @brief The frame, NC_LCD_W x NC_LCD_H RGB565 in internal RAM; NULL
 *         without a display. */
static gfx_color_t *s_fb;
/** @brief One task at a time in the frame and on the display's bus. */
static SemaphoreHandle_t s_lcd;
/** @brief The board's one I2C bus. */
static i2c_master_bus_handle_t s_bus;

void node_board_hold(void)
{
    /* No latch: the board runs while it has a cell or USB. */
}

uint16_t *node_board_frame(void)
{
    return s_fb;
}

i2c_master_bus_handle_t node_board_i2c(void)
{
    return s_bus;
}

void node_board_lcd_take(void)
{
    if (s_lcd != NULL) {
        (void)xSemaphoreTake(s_lcd, portMAX_DELAY);
    }
}

void node_board_lcd_give(void)
{
    if (s_lcd != NULL) {
        (void)xSemaphoreGive(s_lcd);
    }
}

/** @brief The TF card's chip select high: the card off the shared clock
 *         and data lines. */
static void sd_off(void)
{
    const gpio_config_t cs = {
        .pin_bit_mask = 1ull << NC_PIN_SD_CS,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_set_level(NC_PIN_SD_CS, 1);
    (void)gpio_config(&cs);
    (void)gpio_set_level(NC_PIN_SD_CS, 1);
}

/** @brief The I2C bus.  @return true when it opened */
static bool bus_open(void)
{
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NC_PIN_SDA;
    bc.scl_io_num = NC_PIN_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    bc.flags.enable_internal_pullup = 0;
    if (i2c_new_master_bus(&bc, &s_bus) != ESP_OK) {
        s_bus = NULL;
        ESP_LOGE(TAG, "the I2C bus on GPIO%d/GPIO%d did not start",
                 NC_PIN_SDA, NC_PIN_SCL);
        return false;
    }
    return true;
}

/** @brief The touch controller's reset: low 10ms, high, 50ms wait. */
static void touch_reset(void)
{
    const gpio_config_t rst = {
        .pin_bit_mask = 1ull << NC_PIN_TP_RST,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_config(&rst);
    (void)gpio_set_level(NC_PIN_TP_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    (void)gpio_set_level(NC_PIN_TP_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(50));
}

/** @brief The QMI8658 powered down (qmi8658_power_down()), in either
 *         role: the power role never sets it up, and its power-on state
 *         keeps the 2MHz oscillator running. */
static void imu_off(void)
{
    if (s_bus == NULL) {
        return;
    }
    i2c_device_config_t dc;
    memset(&dc, 0, sizeof dc);
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = NC_IMU_ADDR;
    dc.scl_speed_hz = IMU_HZ;
    i2c_master_dev_handle_t imu;
    if (i2c_master_bus_add_device(s_bus, &dc, &imu) != ESP_OK) {
        return;
    }
    qmi8658_wr_t w[QMI8658_POWER_DOWN_WRITES];
    const size_t n = qmi8658_power_down(w, QMI8658_POWER_DOWN_WRITES);
    for (size_t k = 0u; k < n; ++k) {
        const uint8_t b[2] = { w[k].reg, w[k].val };
        if (i2c_master_transmit(imu, b, sizeof b, IMU_TIMEOUT_MS)
            != ESP_OK) {
            ESP_LOGW(TAG, "QMI8658 power-down: 0x%02X not written",
                     (unsigned)w[k].reg);
        }
    }
    (void)i2c_master_bus_rm_device(imu);
}

void node_board_sleep(void)
{
    imu_off();
    node_board_lcd_take();          /* no draw after this; never given */
    if (s_fb != NULL && !nc_lcd_sleep()) {
        ESP_LOGW(TAG, "the display did not take SLPIN");
    }
    for (int pin = 0; pin < 64; ++pin) {
        if ((NC_SLEEP_HOLD_LOW >> pin) & 1ull) {
            const gpio_config_t o = {
                .pin_bit_mask = 1ull << pin,
                .mode = GPIO_MODE_OUTPUT,
            };
            (void)gpio_config(&o);
            (void)gpio_set_level((gpio_num_t)pin, 0);
            (void)gpio_hold_en((gpio_num_t)pin);
        }
    }
}

void node_board_start(void)
{
    for (int pin = 0; pin < 64; ++pin) {
        if ((NC_SLEEP_HOLD_LOW >> pin) & 1ull) {
            (void)gpio_hold_dis((gpio_num_t)pin);   /* the last sleep's */
        }
    }
    sd_off();
    const bool bus = bus_open();
    touch_reset();
    s_lcd = xSemaphoreCreateMutex();
    s_fb = heap_caps_malloc((size_t)NC_LCD_W * NC_LCD_H
                                * sizeof(gfx_color_t),
                            MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    if (s_fb == NULL) {
        ESP_LOGE(TAG, "no memory for the frame: no display");
    } else if (!nc_lcd_init(NULL)) {
        ESP_LOGE(TAG, "the display did not start");
        heap_caps_free(s_fb);
        s_fb = NULL;
    } else {
        gfx_canvas_t c;
        gfx_canvas_init(&c, s_fb, NC_LCD_W, NC_LCD_H, 0);
        gfx_clear(&c, dk518_color((uint8_t)UI_C_BG, 255u));
        (void)nc_lcd_flush_rect(s_fb, 0, 0, NC_LCD_W, NC_LCD_H);
        nc_lcd_backlight(100u);
    }
    node_ws185_pwr_start();   /* the cutoff runs even without a display */
    ESP_LOGI(TAG, "%s: I2C %s, display %s", NC_BOARD_NAME,
             bus ? "up" : "off", s_fb != NULL ? "up" : "off");
}

#endif /* CONFIG_RCNODE_BOARD_C6147 */
