/**
 * @file st7789.c
 * @brief The Waveshare ESP32-S3-Touch-LCD-1.69's ST7789V2 over SPI (serial
 *        peripheral interface) through esp_lcd's panel IO (nc_lcd_drv.h).
 *
 * Set-up: the reset line low 10ms, high, 120ms wait; sleep out (0x11) and
 * 120ms; memory access control NC_LCD_MADCTL; RGB565 (0x3A = 0x55); colour
 * inversion on (0x21), as Waveshare's board support code; normal display
 * mode (0x13); display on (0x29).  Every other register keeps its reset
 * value, as esp_lcd's ST7789 driver, which Waveshare's code uses, leaves
 * them.
 *
 * The glass shows 280 of the controller's 320 rows, from row NC_LCD_COL0
 * (20) on.  With MADCTL's MV set those rows are the frame's columns: the
 * window commands before each strip add the offset to the columns.
 *
 * SPI2 at 40MHz, mode 0, through the GPIO matrix.  A full frame is 134,400
 * bytes: 26.9ms on the wire (arithmetic, not measured).  The window's
 * commands before each strip wait for the strip before it to leave
 * (esp_lcd's tx_param waits for the queued transfers), so the bounce buffer
 * is filled only once its last transfer ended, as on the ILI9341V.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_lcd_drv.h"

#if NC_BOARD_LCD == NC_LCD_ST7789

#include "driver/gpio.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/** @brief The SPI clock, Hz. */
#define LCD_PCLK_HZ (40u * 1000u * 1000u)

/** @brief One set-up command: its byte, its parameter and the wait. */
typedef struct {
    uint8_t cmd;  /**< the command */
    uint8_t len;  /**< its parameter bytes, 0 or 1 */
    uint8_t data; /**< the parameter */
    uint8_t ms;   /**< the wait after it, ms */
} st7789_cmd_t;

/** @brief The set-up, in the order the panel takes it. */
static const st7789_cmd_t k_init[] = {
    { 0x11u, 0u, 0u, 120u },             /* sleep out */
    { 0x36u, 1u, NC_LCD_MADCTL, 0u },    /* memory access control */
    { 0x3Au, 1u, 0x55u, 0u },            /* RGB565 */
    { 0x21u, 0u, 0u, 0u },               /* inversion on */
    { 0x13u, 0u, 0u, 0u },               /* normal display mode */
    { 0x29u, 0u, 0u, 0u },               /* display on */
};

/** @brief The log's tag. */
static const char *TAG = "lcd";
/** @brief The panel IO. */
static esp_lcd_panel_io_handle_t s_io;

/**
 * @brief Set the window a following memory write fills, NC_LCD_COL0 added
 *        to the columns.  Waits for the colour transfers queued before it.
 * @param x0 the first column
 * @param y0 the first row
 * @param x1 the column after the last
 * @param y1 the row after the last
 * @return true when both commands went
 */
static bool set_window(int x0, int y0, int x1, int y1)
{
    x0 += NC_LCD_COL0;
    x1 += NC_LCD_COL0;
    const uint8_t col[4] = { (uint8_t)(x0 >> 8), (uint8_t)x0,
                             (uint8_t)((x1 - 1) >> 8), (uint8_t)(x1 - 1) };
    const uint8_t row[4] = { (uint8_t)(y0 >> 8), (uint8_t)y0,
                             (uint8_t)((y1 - 1) >> 8), (uint8_t)(y1 - 1) };
    return esp_lcd_panel_io_tx_param(s_io, 0x2A, col, sizeof col) == ESP_OK
           && esp_lcd_panel_io_tx_param(s_io, 0x2B, row, sizeof row)
              == ESP_OK;
}

/** @brief The reset line: low 10ms, high, 120ms until a command. */
static void reset_panel(void)
{
    const gpio_config_t rst = {
        .pin_bit_mask = 1ull << NC_PIN_LCD_RST,
        .mode = GPIO_MODE_OUTPUT,
    };
    (void)gpio_config(&rst);
    (void)gpio_set_level(NC_PIN_LCD_RST, 0);
    vTaskDelay(pdMS_TO_TICKS(10));
    (void)gpio_set_level(NC_PIN_LCD_RST, 1);
    vTaskDelay(pdMS_TO_TICKS(120));
}

bool nc_lcd_drv_init(const nc_lcd_cfg_t *cfg, size_t strip_bytes,
                     esp_lcd_panel_io_color_trans_done_cb_t done)
{
    (void)cfg;
    (void)done;
    reset_panel();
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
    for (size_t k = 0; k < sizeof k_init / sizeof k_init[0]; ++k) {
        const st7789_cmd_t *c = &k_init[k];
        if (esp_lcd_panel_io_tx_param(s_io, c->cmd,
                                      c->len > 0u ? &c->data : NULL,
                                      c->len) != ESP_OK) {
            ESP_LOGE(TAG, "the ST7789V2 refused command 0x%02X",
                     (unsigned)c->cmd);
            s_io = NULL;
            return false;
        }
        if (c->ms > 0u) {
            vTaskDelay(pdMS_TO_TICKS(c->ms));
        }
    }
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
           && esp_lcd_panel_io_tx_color(s_io, 0x2C, px,
                                        (size_t)(x1 - x0) * (size_t)(y1 - y0)
                                            * 2u) == ESP_OK;
}

#endif /* NC_BOARD_LCD == NC_LCD_ST7789 */
