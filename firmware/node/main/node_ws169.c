/**
 * @file node_ws169.c
 * @brief The Waveshare ESP32-S3-Touch-LCD-1.69's bring-up (node.h): the
 *        power latch, the buzzer held silent, the board's one I2C bus, the
 *        touch controller's reset, the ST7789V2 display with its frame in
 *        PSRAM and its backlight, and the board's power.
 *
 * Start order (nc_board_ws169.h): IO41 high first in app_main()
 * (node_board_hold()), so the board stays on when the PWR key is let go,
 * and IO42 low, so the buzzer is off; then, before the role starts, the
 * I2C bus on IO11 (SDA) and IO10 (SCL), R1 and R2 2.2kΩ to 3V3 on the
 * board, internal pull-ups off; the CST816's reset (IO13) low 10ms, high,
 * 50ms wait; the display (st7789.c), a frame of 280 x 240 RGB565 pixels
 * (134,400 bytes) in PSRAM cleared to the screens' background and sent, the
 * backlight at 100%; the board's power (node_ws185_pwr.c: the PWR key,
 * dimming, AUTO OFF, the cutoff, the latch's release as the off).
 *
 * The screens from the first on, and the touch reads, are node_rdisp.c's,
 * which draws into the same frame (node_board_frame()) with nui_draw().
 * One mutex (node_board_lcd_take()) keeps a draw and a flush from two tasks
 * apart.  The bus stays open for the board's life: the angle role's QMI8658
 * (node_ang.c), the power role's INA228 and TMP1075s (node_pwr.c) and the
 * touch controller all take it (node_board_i2c()).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if CONFIG_RCNODE_BOARD_WS169

#include <string.h>

#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"

#include "gfx.h"
#include "nc_lcd.h"
#include "nc_power.h"
#include "nui.h"
#include "ui_theme.h"

/** @brief The log's tag. */
static const char *TAG = "ws169";

/** @brief The frame, NC_LCD_W x NC_LCD_H RGB565 in PSRAM; NULL without
 *         PSRAM or without a display. */
static gfx_color_t *s_fb;
/** @brief One task at a time in the frame and on the display's bus. */
static SemaphoreHandle_t s_lcd;
/** @brief The board's one I2C bus. */
static i2c_master_bus_handle_t s_bus;
/** @brief One task at a time across a reset of the bus. */
static SemaphoreHandle_t s_i2c;

void node_board_hold(void)
{
    nc_power_hold();
    const gpio_config_t buzzer = {
        .pin_bit_mask = 1ull << NC_PIN_BUZZER,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_set_level(NC_PIN_BUZZER, 0);
    (void)gpio_config(&buzzer);
}

uint16_t *node_board_frame(void)
{
    return s_fb;
}

i2c_master_bus_handle_t node_board_i2c(void)
{
    return s_bus;
}

void node_board_i2c_take(void)
{
    if (s_i2c != NULL) {
        (void)xSemaphoreTake(s_i2c, portMAX_DELAY);
    }
}

void node_board_i2c_give(void)
{
    if (s_i2c != NULL) {
        (void)xSemaphoreGive(s_i2c);
    }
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

/** @brief Open the I2C bus.  @return true when it opened */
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
        ESP_LOGE(TAG, "the I2C bus on IO%d/IO%d did not start", NC_PIN_SDA,
                 NC_PIN_SCL);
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

void node_board_start(void)
{
    s_i2c = xSemaphoreCreateMutex();
    const bool bus = bus_open();
    touch_reset();
    s_lcd = xSemaphoreCreateMutex();
    s_fb = heap_caps_malloc((size_t)NC_LCD_W * NC_LCD_H
                                * sizeof(gfx_color_t), MALLOC_CAP_SPIRAM);
    if (s_fb == NULL) {
        ESP_LOGE(TAG, "no memory for the frame (PSRAM): no display");
    } else if (!nc_lcd_init(NULL)) {
        ESP_LOGE(TAG, "the display did not start");
        heap_caps_free(s_fb);
        s_fb = NULL;
    } else {
        gfx_canvas_t c;
        gfx_canvas_init(&c, s_fb, NC_LCD_W, NC_LCD_H, 0);
        gfx_clear(&c, nui_color((uint8_t)UI_C_BG));
        (void)nc_lcd_flush_rect(s_fb, 0, 0, NC_LCD_W, NC_LCD_H);
        nc_lcd_backlight(100u);
    }
    node_ws185_pwr_start();   /* the cutoff runs even without a display */
    ESP_LOGI(TAG, "%s: I2C %s, display %s", NC_BOARD_NAME,
             bus ? "up" : "off", s_fb != NULL ? "up" : "off");
}

#endif /* CONFIG_RCNODE_BOARD_WS169 */
