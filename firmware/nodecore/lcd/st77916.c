/**
 * @file st77916.c
 * @brief The ST77916 round display over QSPI (quad SPI) through
 *        Espressif's esp_lcd_st77916 component (nc_lcd_drv.h); the
 *        vendor's set-up is the caller's (nc_lcd_cfg_t).
 *
 * QSPI mode 0 at 40MHz, the component's default (the Guition JC3636K518C's
 * demo clocks it at 80MHz), 32-bit commands and 8-bit parameters, RGB565
 * with the high byte first, RGB element order.  A whole 360 x 360 frame
 * takes about 13ms on the wire at 40MHz over four lines (arithmetic, not
 * measured).
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_lcd_drv.h"

#if NC_BOARD_LCD == NC_LCD_ST77916

#include "driver/spi_master.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_st77916.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/** @brief The QSPI clock, Hz. */
#define LCD_PCLK_HZ (40u * 1000u * 1000u)

/** @brief A command on QSPI: write opcode 0x02 in bits 24 to 31, the
 *         command in bits 8 to 15, as the component codes its own. */
#define QSPI_CMD(c) ((int)((0x02u << 24) | ((unsigned)(c) << 8)))
/** @brief ST77916 commands the component has no call for. @{ */
#define ST_DISPOFF 0x28u /**< display off */
#define ST_SLPIN   0x10u /**< sleep in */
/** @} */
/** @brief The controller's sleep-in time, ms. */
#define ST_SLPIN_MS 120u

/** @brief The log's tag. */
static const char *TAG = "lcd";
/** @brief The panel; NULL until it took its set-up. */
static esp_lcd_panel_handle_t s_panel;
/** @brief The panel's IO, with s_panel. */
static esp_lcd_panel_io_handle_t s_io;

bool nc_lcd_drv_init(const nc_lcd_cfg_t *cfg, size_t strip_bytes,
                     esp_lcd_panel_io_color_trans_done_cb_t done)
{
    esp_lcd_panel_io_handle_t io_h = NULL;
    esp_lcd_panel_handle_t panel = NULL;
    if (cfg == NULL || cfg->init_cmds == NULL) {
        ESP_LOGE(TAG, "the ST77916 needs its set-up commands");
        return false;
    }
    const spi_bus_config_t bus = ST77916_PANEL_BUS_QSPI_CONFIG(
        NC_PIN_LCD_SCLK, NC_PIN_LCD_D0, NC_PIN_LCD_D1, NC_PIN_LCD_D2,
        NC_PIN_LCD_D3, (int)strip_bytes);
    esp_lcd_panel_io_spi_config_t io =
        ST77916_PANEL_IO_QSPI_CONFIG(NC_PIN_LCD_CS, done, NULL);
    io.pclk_hz = LCD_PCLK_HZ;
    st77916_vendor_config_t vendor = {
        .init_cmds = (const st77916_lcd_init_cmd_t *)cfg->init_cmds,
        .init_cmds_size = cfg->init_n,
    };
    vendor.flags.use_qspi_interface = 1;
    const esp_lcd_panel_dev_config_t dev = {
        .reset_gpio_num = NC_PIN_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB,
        .bits_per_pixel = 16,
        .vendor_config = &vendor,
    };
    if (spi_bus_initialize(NC_LCD_HOST, &bus, SPI_DMA_CH_AUTO) != ESP_OK
        || esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)NC_LCD_HOST,
                                    &io, &io_h) != ESP_OK
        || esp_lcd_new_panel_st77916(io_h, &dev, &panel) != ESP_OK) {
        ESP_LOGE(TAG, "the display's set-up failed");
        return false;
    }
    if (esp_lcd_panel_reset(panel) != ESP_OK
        || esp_lcd_panel_init(panel) != ESP_OK
        || esp_lcd_panel_disp_on_off(panel, true) != ESP_OK) {
        ESP_LOGE(TAG, "the ST77916 did not take its set-up");
        return false;
    }
    s_io = io_h;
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

bool nc_lcd_drv_sleep(void)
{
    if (s_panel == NULL
        || esp_lcd_panel_io_tx_param(s_io, QSPI_CMD(ST_DISPOFF), NULL, 0)
               != ESP_OK
        || esp_lcd_panel_io_tx_param(s_io, QSPI_CMD(ST_SLPIN), NULL, 0)
               != ESP_OK) {
        return false;
    }
    vTaskDelay(pdMS_TO_TICKS(ST_SLPIN_MS));
    return true;
}

#endif /* NC_BOARD_LCD == NC_LCD_ST77916 */
