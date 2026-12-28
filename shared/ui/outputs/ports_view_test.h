/**
 * @file
 * @brief The test seam of ports_view.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ports_view.h"

/**
 * @brief J2's positions 4 to 1 in a row of cells, those on servo rail
 *        @p rail framed and underlined in red: what a SENSORS channel on a
 *        rail watches.
 * @param c the canvas
 * @param box where it may go; drawn at its left, 28px tall
 * @param rail 'A' or 'B'
 * @return true when it fit
 */
bool ports_view_rail(gfx_canvas_t *c, gfx_rect_t box, char rail);

/**
 * @brief A connector on the carrier in a row of cells, its pins 1 to @p n
 *        with their names, pin @p lit framed: J5 on Sensor SDA, J6 on PD
 *        mini TX.
 * @param c the canvas
 * @param box where it may go; drawn at its left, 30px tall
 * @param ref "J6"
 * @param pins the pins' names, pin 1 first
 * @param n how many, at most 4
 * @param lit the pin lit, 0 for pin 1, -1 for none
 * @return true when it fit
 */
bool ports_view_jst(gfx_canvas_t *c, gfx_rect_t box, const char *ref,
                    const char *const *pins, int n, int lit);
