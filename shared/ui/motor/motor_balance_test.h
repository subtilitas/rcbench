/**
 * @file
 * @brief The test seam of motor_balance.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "motor_balance.h"

/**
 * @brief Where a key sits in @p area; a TAKE key the method does not use
 *        has width 0, and so do the TAKE keys while BALANCE NODE shows and
 *        BALANCE NODE while they do.
 * @param key  mbal_key_t.
 * @param area The pane.
 * @return The key's rectangle.
 */
gfx_rect_t mbal_key_rect(int key, gfx_rect_t area);

/**
 * @brief The key the step line names, drawn in the OK colour.
 * @return mbal_key_t, -1 for none.
 */
int mbal_next_key(void);

/** @brief The keypad, for the tests and the renders.
 *  @return The keypad, never NULL. */
const ui_keypad_t *mbal_keypad(void);
