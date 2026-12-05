/**
 * @file node_lcd.c
 * @brief The ES3C28P's display for the display node: the node core's
 *        display (firmware/nodecore, nc_lcd.h, ili9341.c) under the names
 *        node.h gives it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#if NODE_BOARD_DISPLAY

#include "nc_lcd.h"

bool node_lcd_init(void)
{
    return nc_lcd_init(NULL);
}

void node_lcd_backlight(bool on)
{
    nc_lcd_backlight(on ? 100u : 0u);
}

void node_lcd_flush_rect(const uint16_t *fb, int x, int y, int w, int h)
{
    (void)nc_lcd_flush_rect(fb, x, y, w, h);
}

#endif /* NODE_BOARD_DISPLAY */
