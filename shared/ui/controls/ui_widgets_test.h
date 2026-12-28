/**
 * @file
 * @brief The test seam of ui_widgets.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_widgets.h"

/**
 * @brief Right-aligned numeric readout in the hero face, with a unit suffix.
 *
 * @param c the canvas to draw on
 * @param box the readout's box
 * @param number the number
 * @param unit the unit
 * @param color the number's color
 */
void ui_value(gfx_canvas_t *c, gfx_rect_t box, const char *number,
              const char *unit, gfx_color_t color);

/**
 * @brief The face a choice face or row @p h px tall draws its text in.
 * @param h The face's or the row's height, in pixels.
 * @return UI_FONT_TAG (20 x 36) from UI_CHOICE_ROW_H on, UI_FONT_HEAD
 *         (16 x 28) under it.
 */
const gfx_font_t *ui_choice_font(int h);

/**
 * @brief The flash's time left, @p ms_left, after @p dt_s seconds.
 *
 * One step goes no further than the start of the next phase, so every
 * phase is drawn on at least one frame at any frame rate: at 10 frames a
 * second the flash takes 6 frames, 600ms, instead of skipping phases.
 * @param ms_left The time left, in ms.
 * @param dt_s    The time passed, in seconds; under 0 counts as 0.
 * @return The time left, 0 at the least.
 */
int ui_hold_flash_left(int ms_left, float dt_s);
