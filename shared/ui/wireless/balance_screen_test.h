/**
 * @file
 * @brief The test seam of balance_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "balance_screen.h"

/**
 * @brief Drops the screen's cached chrome in every framebuffer: the next frame
 *        of each repaints the whole screen.
 */
void balance_invalidate(void);

/**
 * @brief The keypad a tap on the blade count opens over both cards, for
 *        tests and the renderer.
 * @return The keypad, open or closed.
 */
const ui_keypad_t *balance_screen_keypad(void);

/**
 * @brief Where the blade count is drawn and tapped, in the screen's
 *        coordinates: between BLADES and the "-" key.
 * @return The value's rectangle.
 */
gfx_rect_t balance_screen_blades_rect(void);

/**
 * @brief The SIMULATED mark the BALANCE pane shows beside its readings, or NULL on
 *  the other panes: the angle and both masses are fixed values.
 *
 * @return the mark; NULL on the other panes
 */
const char *balance_screen_model_mark(void);

/**
 * @brief The words beside the mark ("Not measured."), or NULL where it is not
 *  shown.
 *
 * @return the words; NULL where they are not shown
 */
const char *balance_screen_model_note(void);

/**
 * @brief The two blades a correction at @p angle (degrees from the index mark) falls
 * between, on a rotor of @p blades blades.  Both are 1..blades and wrap, so a
 * correction past the last blade reads "between N and 1".
 *
 * @param angle the correction's angle, degrees from the index mark
 * @param blades the rotor's blade count
 * @param lo receives the lower blade
 * @param hi receives the upper blade
 */
void balance_nearest_blades(float angle, int blades, int *lo, int *hi);
