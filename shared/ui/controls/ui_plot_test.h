/**
 * @file
 * @brief The test seam of ui_plot.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_plot.h"

/**
 * @brief Round @p v up to 1, 1.2, 1.5, 2, 2.5, 3, 4, 5, 6, 8 or 10 times a
 *        power of ten.
 *
 * The finer steps keep a 6S pack (25.2V) on a 0 to 30V scale rather than
 * the 0 to 50V a 1/2/5 ladder gives.
 * @param v The value.
 * @return The step at or above it.
 */
float ui_plot_nice_ceil(float v);

/**
 * @brief Tap a legend chip: focus it, or hide it if it was already focused.
 * @param p      The plot.
 * @param series The series of the chip.
 */
void ui_plot_touch_series(ui_plot_t *p, int series);

/**
 * @brief Where @p value lands inside a plot @p h tall.
 * @param p      The plot.
 * @param series The series whose scale it is on.
 * @param value  The value.
 * @param y0     The plot's top.
 * @param h      The plot's height.
 * @return The row, clamped to the box.
 */
int ui_plot_map_y(const ui_plot_t *p, int series, float value, int y0, int h);
