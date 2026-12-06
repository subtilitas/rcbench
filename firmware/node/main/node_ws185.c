/**
 * @file node_ws185.c
 * @brief The Waveshare ESP32-S3-Touch-LCD-1.85's bring-up (node.h): the
 *        power latch, the TCA9554 expander and the resets it drives, the
 *        ST77916 display with its backlight, the boot face, and the PWR
 *        key.
 *
 * Start order (nc_board_ws185.h): IO7 high first in app_main()
 * (node_ws185_hold()); then, before the role starts, the expander on the
 * main I2C bus (IO11, IO10): P0 (touch reset), P1 (display reset) and P2
 * (microSD chip select) made outputs, high; P1 low 10ms, high, 120ms
 * wait; P0 low 10ms, high, 50ms wait.  The bus is deleted afterwards: the
 * power role sets up its own on the same pins, and the expander keeps its
 * outputs.  The display takes the ST77916 set-up of the node core
 * (st77916_init.h), the boot face (shared/dial, dk518_boot_draw()) is drawn
 * into a frame of 360 x 360 pixels in PSRAM and sent, and the backlight
 * goes to 100%.
 *
 * The `ws185` task polls every 20ms: the BLE name, which the boot face
 * shows once the host knows its address; and the PWR key (IO6, low while
 * pressed).  The key counts only after it was seen released once, since
 * it is held to switch the board on.  Held 5s, the backlight goes off and
 * IO7 goes low: on the cell the board goes dark; on USB it runs on, and
 * the console says so.
 *
 * The touch controller (CST816 on IO1, IO3) is reset and not read: the
 * touch zones and the faces after the boot face are the next slice's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if CONFIG_RCNODE_BOARD_WS185

#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_app_desc.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "dk518_face.h"
#include "gfx.h"
#include "nc_lcd.h"
#include "nc_power.h"
#include "st77916_init.h"
#include "tca9554.h"

/** @brief The log's tag. */
static const char *TAG = "ws185";

/** @brief The expander's bus clock, Hz. */
#define EXIO_HZ 400000u
/** @brief One expander transaction's timeout, ms. */
#define EXIO_TIMEOUT_MS 20
/** @brief The task's period, ms. */
#define POLL_MS 20u
/** @brief How long the PWR key is held to switch off, ms. */
#define OFF_HOLD_MS 5000u
/** @brief The task's stack, bytes. */
#define TASK_STACK 4096u

/** @brief The frame, NC_LCD_SIZE x NC_LCD_SIZE RGB565 in PSRAM; NULL
 *         without PSRAM or without a display. */
static gfx_color_t *s_fb;
/** @brief The BLE name the boot face shows. */
static char s_shown[RCNODE_NAME_MAX + 1u];

void node_ws185_hold(void)
{
    nc_power_hold();
}

/**
 * @brief Send one expander register write.
 * @param dev the expander
 * @param w   the write
 * @return true when the part acknowledged it
 */
static bool exio_send(i2c_master_dev_handle_t dev, const tca9554_wr_t *w)
{
    const uint8_t b[2] = { w->reg, w->val };
    return i2c_master_transmit(dev, b, sizeof b, EXIO_TIMEOUT_MS) == ESP_OK;
}

/**
 * @brief Pulse one expander output low, then wait.
 * @param dev     the expander
 * @param t       its state
 * @param pin     the pin
 * @param low_ms  the pulse, ms
 * @param wait_ms the wait after it, ms
 * @return true when both writes were acknowledged
 */
static bool exio_pulse(i2c_master_dev_handle_t dev, tca9554_t *t,
                       unsigned pin, uint32_t low_ms, uint32_t wait_ms)
{
    tca9554_wr_t w;
    bool ok = tca9554_level(t, pin, false, &w) && exio_send(dev, &w);
    vTaskDelay(pdMS_TO_TICKS(low_ms));
    ok = tca9554_level(t, pin, true, &w) && exio_send(dev, &w) && ok;
    vTaskDelay(pdMS_TO_TICKS(wait_ms));
    return ok;
}

/**
 * @brief The expander's outputs and the two resets, on a bus of its own
 *        that is deleted afterwards.
 * @return true when the expander acknowledged every write
 */
static bool exio_resets(void)
{
    i2c_master_bus_config_t bc;
    memset(&bc, 0, sizeof bc);
    bc.i2c_port = -1;
    bc.sda_io_num = NC_PIN_SDA;
    bc.scl_io_num = NC_PIN_SCL;
    bc.clk_source = I2C_CLK_SRC_DEFAULT;
    bc.glitch_ignore_cnt = 7;
    i2c_master_bus_handle_t bus = NULL;
    if (i2c_new_master_bus(&bc, &bus) != ESP_OK) {
        ESP_LOGE(TAG, "the I2C bus on IO%d/IO%d did not start", NC_PIN_SDA,
                 NC_PIN_SCL);
        return false;
    }
    i2c_device_config_t dc;
    memset(&dc, 0, sizeof dc);
    dc.dev_addr_length = I2C_ADDR_BIT_LEN_7;
    dc.device_address = NC_EXIO_ADDR;
    dc.scl_speed_hz = EXIO_HZ;
    i2c_master_dev_handle_t dev = NULL;
    bool ok = i2c_master_bus_add_device(bus, &dc, &dev) == ESP_OK;
    if (ok) {
        tca9554_t t;
        tca9554_wr_t w;
        tca9554_init(&t);
        const uint8_t outs = (uint8_t)((1u << NC_EXIO_TP_RST)
                                       | (1u << NC_EXIO_LCD_RST)
                                       | (1u << NC_EXIO_SD_CS));
        ok = tca9554_outputs(&t, outs, &w) && exio_send(dev, &w);
        ok = exio_pulse(dev, &t, NC_EXIO_LCD_RST, 10u, 120u) && ok;
        ok = exio_pulse(dev, &t, NC_EXIO_TP_RST, 10u, 50u) && ok;
        (void)i2c_master_bus_rm_device(dev);
    }
    (void)i2c_del_master_bus(bus);
    if (!ok) {
        ESP_LOGE(TAG, "the TCA9554 at 0x%02X did not answer",
                 (unsigned)NC_EXIO_ADDR);
    }
    return ok;
}

/** @brief Draw the boot face with the BLE name as now and send it. */
static void boot_face(void)
{
    if (s_fb == NULL) {
        return;
    }
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, NC_LCD_SIZE, NC_LCD_SIZE, 0);
    const dk518_boot_t b = {
        .name = node_ble_name(),
        .version = esp_app_get_description()->version,
        .board = "WAVESHARE 1.85",
        .title = node_role->role == RCNODE_ROLE_ANGLE ? "ANGLE" : "POWER",
    };
    if (dk518_boot_draw(&c, &b)
        && nc_lcd_flush_rect(s_fb, 0, 0, NC_LCD_SIZE, NC_LCD_SIZE)) {
        strncpy(s_shown, b.name, sizeof s_shown - 1u);
        s_shown[sizeof s_shown - 1u] = '\0';
    }
}

/**
 * @brief The `ws185` task: the boot face's name and the PWR key.
 * @param arg unused
 */
static void ws185_task(void *arg)
{
    (void)arg;
    bool armed = false;      /* the key was seen released since the start */
    uint32_t held_ms = 0u;
    bool off = false;
    for (;;) {
        vTaskDelay(pdMS_TO_TICKS(POLL_MS));
        if (strncmp(node_ble_name(), s_shown, sizeof s_shown) != 0) {
            boot_face();
        }
        const bool down = gpio_get_level(NC_PIN_PWR_KEY) == 0;
        if (!down) {
            armed = true;
            held_ms = 0u;
            continue;
        }
        if (!armed || off) {
            continue;
        }
        held_ms += POLL_MS;
        if (held_ms >= OFF_HOLD_MS) {
            off = true;
            ESP_LOGI(TAG, "PWR held 5s: off; on USB the board runs on");
            nc_lcd_backlight(0u);
            nc_power_release();
        }
    }
}

void node_ws185_start(void)
{
    const gpio_config_t key = {
        .pin_bit_mask = 1ull << NC_PIN_PWR_KEY,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    (void)gpio_config(&key);
    const bool exio = exio_resets();
    const nc_lcd_cfg_t cfg = {
        .init_cmds = k_st77916_init,
        .init_n = sizeof k_st77916_init / sizeof k_st77916_init[0],
    };
    s_fb = heap_caps_malloc((size_t)NC_LCD_SIZE * NC_LCD_SIZE
                                * sizeof(gfx_color_t), MALLOC_CAP_SPIRAM);
    if (s_fb == NULL) {
        ESP_LOGE(TAG, "no memory for the frame (PSRAM): no display");
    } else if (!exio || !nc_lcd_init(&cfg)) {
        ESP_LOGE(TAG, "the display did not start");
        heap_caps_free(s_fb);
        s_fb = NULL;
    } else {
        boot_face();
        nc_lcd_backlight(100u);
    }
    ESP_LOGI(TAG, "%s: expander %s, display %s", NC_BOARD_NAME,
             exio ? "up" : "silent", s_fb != NULL ? "up" : "off");
    if (xTaskCreate(ws185_task, "ws185", TASK_STACK, NULL, 3, NULL)
        != pdPASS) {
        ESP_LOGE(TAG, "no memory for the ws185 task");
    }
}

#endif /* CONFIG_RCNODE_BOARD_WS185 */
