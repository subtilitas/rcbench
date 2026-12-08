/**
 * @file jd9853.c
 * @brief The Waveshare ESP32-C6-Touch-LCD-1.47's JD9853 over SPI (serial
 *        peripheral interface) through esp_lcd's panel IO (nc_lcd_drv.h).
 *
 * The order of the vendor's driver (Waveshare's esp_lcd_jd9853.c and its
 * board support code): the reset line low 10ms, high 10ms; sleep out and
 * 100ms; memory access control 0x00 (RGB element order, no mirror, no
 * swap: the factory example's rotation 0); RGB565; the vendor's set-up
 * (jd9853_init.h); colour inversion on (0x21); display on (0x29).  The
 * frame's column 0 is the controller's column NC_LCD_COL0 (34): the window
 * commands before each strip add it.  Turned to landscape
 * (nc_lcd_drv_turn(), NC_LCD_MADCTL_LEFT or NC_LCD_MADCTL_RIGHT) the
 * controller's columns are the frame's rows, and the offset goes to the
 * rows.
 *
 * SPI2 at 40MHz, mode 0: the vendor's example runs 80MHz, more than the
 * GPIO matrix the board's pins (GPIO1, GPIO2) go through is specified for
 * (the ESP32-C6 data sheet's 40MHz).  A full frame is 110,080 bytes: 22ms
 * on the wire (arithmetic, not measured).  The window's commands before
 * each strip wait for the strip before it to leave (esp_lcd's tx_param
 * waits for the queued transfers), so the bounce buffer is filled only
 * once its last transfer ended, as on the ILI9341V.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_lcd_drv.h"

#if NC_BOARD_LCD == NC_LCD_JD9853

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "jd9853_init.h"

/** @brief The SPI clock, Hz. */
#define LCD_PCLK_HZ (40u * 1000u * 1000u)

/** @brief The log's tag. */
static const char *TAG = "lcd";
/** @brief The panel IO. */
static esp_lcd_panel_io_handle_t s_io;
/** @brief The frame is landscape: NC_LCD_COL0 offsets the rows. */
static bool s_land;

/**
 * @brief Send one command with its parameters.
 * @param c the command
 * @param p   its parameters, NULL for none
 * @param n   their bytes
 * @return true when it went
 */
static bool cmd(uint8_t c, const uint8_t *p, size_t n)
{
    return esp_lcd_panel_io_tx_param(s_io, c, n > 0u ? p : NULL, n)
           == ESP_OK;
}

/**
 * @brief Set the window a following memory write fills, the offset of the
 *        controller's 240 columns added: to the columns in portrait, to
 *        the rows in landscape.  Waits for the colour transfers queued
 *        before it.
 * @param x0 the first column
 * @param y0 the first row
 * @param x1 the column after the last
 * @param y1 the row after the last
 * @return true when both commands went
 */
static bool set_window(int x0, int y0, int x1, int y1)
{
    if (s_land) {
        y0 += NC_LCD_COL0;
        y1 += NC_LCD_COL0;
    } else {
        x0 += NC_LCD_COL0;
        x1 += NC_LCD_COL0;
    }
    const uint8_t col[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0,
                             (uint8_t)((x1 - 1) >> 8), (uint8_t)(x1 - 1) };
    const uint8_t row[4] = { (uint8_t)(y0 >> 8), (uint8_t)y0,
                             (uint8_t)((y1 - 1) >> 8), (uint8_t)(y1 - 1) };
    return cmd(0x2Au, col, sizeof col) && cmd(0x2Bu, row, sizeof row);
}

bool nc_lcd_drv_init(const nc_lcd_cfg_t *cfg, size_t strip_bytes,
                     esp_lcd_panel_io_color_trans_done_cb_t done)
{
    (void)cfg;
    (void)done;
    const gpio_config_t rst = {
        .pin_bit_mask = 1ull << NC_PIN_LCD_RST,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_config(&rst);
    (void)gpio_set_level(NC_PIN_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    (void)gpio_set_level(NC_PIN_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(10));
    const spi_bus_config_t bus = {
        .sclk_io_num = NC_PIN_LCD_SCLK,
        .mosi_io_num = NC_PIN_LCD_MOSI,
        .miso_io_num = -1,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = (int)strip_bytes,
    };
    const esp_lcd_panel_io_spi_config_t io = {
        .cs_gpio_num = NC_PIN_LCD_CS,
        .dc_gpio_num = NC_PIN_LCD_DC,
        .spi_mode = 0,
        .pclk_hz = LCD_PCLK_HZ,
        .trans_queue_depth = 4,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    if (spi_bus_initialize(NC_LCD_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK
        || esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)NC_LCD_HOST,
                                    &io, &s_io) != ESP_OK) {
        ESP_LOGE(TAG, "the display's SPI set-up failed");
        s_io = NULL;
        return false;
    }
    static const uint8_t madctl = 0x00u;
    static const uint8_t colmod = 0x55u;
    bool ok = cmd(0x11u, NULL, 0u);
    vTaskDelay(pdMS_TO_TICKS(100));
    ok = ok && cmd(0x36u, &madctl, 1u) && cmd(0x3Au, &colmod, 1u);
    for (size_t k = 0; ok && k < sizeof k_jd9853_init / sizeof k_jd9853_init[0];
         ++k) {
        const jd9853_cmd_t *c = &k_jd9853_init[k];
        ok = cmd(c->cmd, c->data, c->len);
        if (!ok) {
            ESP_LOGE(TAG, "the JD9853 refused command 0x%02X",
                     (unsigned)c->cmd);
        }
        if (c->ms > 0u) {
            vTaskDelay(pdMS_TO_TICKS(c->ms));
        }
    }
    ok = ok && cmd(0x21u, NULL, 0u) && cmd(0x36u, &madctl, 1u)
         && cmd(0x29u, NULL, 0u);
    if (!ok) {
        ESP_LOGE(TAG, "the JD9853 did not take its set-up");
        s_io = NULL;
    }
    return ok;
}

bool nc_lcd_drv_turn(uint8_t madctl, bool land)
{
    if (s_io == NULL || !cmd(0x36u, &madctl, 1u)) {
        return false;
    }
    s_land = land;
    return true;
}

bool nc_lcd_drv_begin(int x0, int y0, int x1, int y1)
{
    /* The window first: it waits for the strip before to leave. */
    return s_io != NULL && set_window(x0, y0, x1, y1);
}

bool nc_lcd_drv_send(int x0, int y0, int x1, int y1, const uint16_t *px)
{
    return s_io != NULL
           && esp_lcd_panel_io_tx_color(s_io, 0x2Cu, px,
                                        (size_t)(x1 - x0) * (size_t)(y1 - y0)
                                            * 2u) == ESP_OK;
}

bool nc_lcd_drv_sleep(void)
{
    if (s_io == NULL) {
        return false;
    }
    const bool ok = cmd(NC_LCD_CMD_DISPOFF, NULL, 0u)
                    && cmd(NC_LCD_CMD_SLPIN, NULL, 0u);
    vTaskDelay(pdMS_TO_TICKS(NC_LCD_SLPIN_MS));
    return ok;
}

#endif /* NC_BOARD_LCD == NC_LCD_JD9853 */
