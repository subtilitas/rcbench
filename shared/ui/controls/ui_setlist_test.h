/**
 * @file
 * @brief The test seam of ui_setlist.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ui_setlist.h"

/**
 * @brief The row under a point of the pane.
 * @param sl The list.
 * @param x  The point's x, px.
 * @param y  Its y.
 * @return The row; -1 off every row.
 */
int ui_setlist_row_at(const ui_setlist_t *sl, int x, int y);
