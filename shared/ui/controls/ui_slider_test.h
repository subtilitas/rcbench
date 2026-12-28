/**
 * @file
 * @brief The test seam of ui_slider.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_slider.h"

/**
 * @brief Sets the presets, laid out in a row inside @p row with 4px gaps.
 * @param s the slider
 * @param values the presets' values
 * @param labels their labels
 * @param count how many
 * @param row the row they take
 */
void ui_slider_set_presets(ui_slider_t *s, const float *values,
                           const char *const *labels, int count,
                           gfx_rect_t row);
