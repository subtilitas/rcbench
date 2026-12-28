/**
 * @file
 * @brief The test seam of pin_take.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "pin_take.h"

/**
 * @brief Whether the card is open.
 * @return true while it is
 */
bool pin_take_is_open(void);

/**
 * @brief The card's box.
 * @return the box, empty while no card is open
 */
gfx_rect_t pin_take_rect(void);

/**
 * @brief Line @p which of the open card, in the language in force.
 * @param which the line
 * @param buf   takes it, or an empty string
 * @param cap   bytes at @p buf
 * @return false while no card is open
 */
bool pin_take_line(pin_take_line_t which, char *buf, size_t cap);

/**
 * @brief How the open card lays its lines out, in the language in force.
 * @param out takes the layout
 * @return false while no card is open
 */
bool pin_take_layout(pin_take_layout_t *out);
