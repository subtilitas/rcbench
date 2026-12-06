/**
 * @file
 * @brief The M5Stack Dial's GC9A01 round display: the node core's display
 *        (firmware/nodecore, nc_lcd.h, gc9a01.c) under the names dial.h
 *        gives it.
 *
 * The frame is 240 x 240 RGB565 in the CPU's byte order; the core sends a
 * rectangle as its own window, as many of its rows a strip as the bounce
 * buffer of 4,800 pixels (20 full rows) holds.  A full frame is 115,200
 * bytes: about 23ms on the wire at 40MHz (arithmetic, not measured).
 *
 * SPDX-License-Identifier: MIT
 */
#include "dial.h"

#include "nc_lcd.h"

void dial_lcd_backlight(unsigned pct)
{
    nc_lcd_backlight(pct);
}

bool dial_lcd_init(void)
{
    return nc_lcd_init(NULL);
}

void dial_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h)
{
    (void)nc_lcd_flush_rect(fb, x, y, w, h);
}

void dial_lcd_flush(const uint16_t *fb, int y0, int y1)
{
    dial_lcd_flush_rect(fb, 0, y0, DIAL_LCD_SIZE, y1 - y0);
}
