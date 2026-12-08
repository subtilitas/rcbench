/**
 * @file nc_lcd_drv.h
 * @brief The node core's display drivers, one per controller
 *        (ili9341.c, gc9a01.c, st77916.c, jd9853.c); the board's
 *        NC_BOARD_LCD
 *        compiles one of them.  nc_lcd.c calls them and holds the bounce
 *        buffer, the strip loop and the backlight.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "esp_lcd_panel_io.h"
#include "nc_lcd.h"

/** @brief The SPI (serial peripheral interface) host every board's display
 *         takes. */
#define NC_LCD_HOST SPI2_HOST

/**
 * @brief Set up the bus and the panel.
 * @param cfg         nc_lcd_init()'s set-up, NULL where the panel needs none
 * @param strip_bytes the bounce buffer's bytes: the bus's largest transfer
 * @param done        the callback at the end of a colour transfer, for the
 *                    drivers that wait on it (NC_LCD_DRV_WAITS)
 * @return true when every step went
 */
bool nc_lcd_drv_init(const nc_lcd_cfg_t *cfg, size_t strip_bytes,
                     esp_lcd_panel_io_color_trans_done_cb_t done);

/**
 * @brief Make ready for one strip before the bounce buffer is written: the
 *        ILI9341V and the JD9853 set their window here, and those
 *        commands wait for the strip before to leave the buffer.  The other drivers need nothing
 *        (nc_lcd.c waits for their strip's end).
 * @param x0 the first column
 * @param y0 the first row
 * @param x1 the column after the last
 * @param y1 the row after the last
 * @return true when the strip may be written and sent
 */
bool nc_lcd_drv_begin(int x0, int y0, int x1, int y1);

/**
 * @brief Send one strip: the rectangle x0..x1, y0..y1 (ends excluded),
 *        after nc_lcd_drv_begin() for the same rectangle.
 * @param x0 the first column
 * @param y0 the first row
 * @param x1 the column after the last
 * @param y1 the row after the last
 * @param px the pixels, bytes swapped, in DMA-capable RAM
 * @return true when the transfer was queued
 */
bool nc_lcd_drv_send(int x0, int y0, int x1, int y1, const uint16_t *px);

#if NC_BOARD_LCD == NC_LCD_JD9853
/**
 * @brief Write the memory access control and take the window's offsets of
 *        a turn.  Waits for the colour transfers queued before it.
 * @param madctl the MADCTL byte (NC_LCD_MADCTL_*)
 * @param land   the frame is landscape: the column offset goes to the rows
 * @return true when the command went
 */
bool nc_lcd_drv_turn(uint8_t madctl, bool land);
#endif

#if NC_BOARD_LCD == NC_LCD_JD9853
/**
 * @brief Put the panel to sleep: DISPOFF, SLPIN, the wait after it.  Waits
 *        for the colour transfers queued before it.
 * @return true when both commands went
 */
bool nc_lcd_drv_sleep(void);
#endif

#if NC_BOARD_LCD == NC_LCD_ILI9341 || NC_BOARD_LCD == NC_LCD_JD9853
/** @brief The ILI9341V's and the JD9853's window commands wait for the
 *         strip before. */
#define NC_LCD_DRV_WAITS 0
#else
/** @brief The strip's end is waited for through @p done. */
#define NC_LCD_DRV_WAITS 1
#endif
