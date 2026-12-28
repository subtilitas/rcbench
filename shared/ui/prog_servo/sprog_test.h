/**
 * @file
 * @brief The test seam of sprog.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sprog.h"

/**
 * @brief The cell of row @p row while it shows on the tab shown.
 * @param f   the frame
 * @param row the row, an index of def->rows
 * @return the cell, or NULL
 */
sprog_cell_t *sprog_cell(sprog_t *f, int row);

/** @brief Shows the table's tab @p tab where it shows; notes from page 1.
 * @param f the frame
 * @param tab the tab */
void sprog_tab_set(sprog_t *f, int tab);
