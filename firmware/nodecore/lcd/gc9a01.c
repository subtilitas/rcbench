/**
 * @file gc9a01.c
 * @brief The M5Stack Dial's GC9A01 round display over SPI (serial
 *        peripheral interface) through Espressif's esp_lcd_gc9a01
 *        component (nc_lcd_drv.h).
 *
 * SPI2 at 40MHz, mode 0, 8-bit commands and parameters, BGR element order,
 * colour inversion on and the x axis mirrored, as the board support
 * package sets it up.  The reset line is shared with the touch controller
 * and the RFID part: the panel's reset resets them too.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_lcd_drv.h"

#if NC_BOARD_LCD == NC_LCD_GC9A01

#include "driver/spi_master.h"
#include "esp_lcd_gc9a01.h"
#include "esp_lcd_panel_ops.h"
#include "esp_log.h"

/** @brief The SPI clock, Hz. */
#define LCD_PCLK_HZ (40u * 1000u * 1000u)

/** @brief The log's tag. */
static const char *TAG = "lcd";
/** @brief The panel; NULL until it took its set-up. */
static esp_lcd_panel_handle_t s_panel;

bool nc_lcd_drv_init(const nc_lcd_cfg_t *cfg, size_t strip_bytes,
                     esp_lcd_panel_io_color_trans_done_cb_t done)
{
    esp_lcd_panel_io_handle_t io_h = NULL;
    esp_lcd_panel_handle_t panel = NULL;
    (void)cfg;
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
        .on_color_trans_done = done,
        .lcd_cmd_bits = 8,
        .lcd_param_bits = 8,
    };
    const esp_lcd_panel_dev_config_t dev = {
        .reset_gpio_num = NC_PIN_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_BGR,
        .bits_per_pixel = 16,
    };
    if (spi_bus_initialize(NC_LCD_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK
        || esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)NC_LCD_HOST,
                                    &io, &io_h) != ESP_OK
        || esp_lcd_new_panel_gc9a01(io_h, &dev, &panel) != ESP_OK) {
        ESP_LOGE(TAG, "the display's set-up failed");
        return false;
    }
    if (esp_lcd_panel_reset(panel) != ESP_OK
        || esp_lcd_panel_init(panel) != ESP_OK
        || esp_lcd_panel_invert_color(panel, true) != ESP_OK
        || esp_lcd_panel_mirror(panel, true, false) != ESP_OK
        || esp_lcd_panel_disp_on_off(panel, true) != ESP_OK) {
        ESP_LOGE(TAG, "the GC9A01 did not take its set-up");
        return false;
    }
    s_panel = panel;
    return true;
}

bool nc_lcd_drv_begin(int x0, int y0, int x1, int y1)
{
    /* nc_lcd.c took the end of the strip before. */
    (void)x0;
    (void)y0;
    (void)x1;
    (void)y1;
    return s_panel != NULL;
}

bool nc_lcd_drv_send(int x0, int y0, int x1, int y1, const uint16_t *px)
{
    return s_panel != NULL
           && esp_lcd_panel_draw_bitmap(s_panel, x0, y0, x1, y1, px)
                  == ESP_OK;
}

#endif /* NC_BOARD_LCD == NC_LCD_GC9A01 */
