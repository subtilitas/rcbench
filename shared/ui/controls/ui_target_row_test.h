/**
 * @file
 * @brief The test seam of ui_target_row.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_target_row.h"

/**
 * @brief The value box: the row less the label's share.
 * @param t The row.
 * @return The row less UI_TARGET_LABEL_W px at its left, or
 *         UI_TARGET_LABEL_W_TALL from UI_TARGET_TALL_H on; an empty
 *         rectangle for NULL or a row no wider than the label.
 */
gfx_rect_t ui_target_row_value_rect(const ui_target_row_t *t);

/**
 * @brief The face the row draws its label and its value in.
 * @param t The row.
 * @return The 10 x 20 face from UI_TARGET_TALL_H on, UI_FONT_LABEL under
 *         it and for NULL.
 */
const gfx_font_t *ui_target_row_font(const ui_target_row_t *t);
