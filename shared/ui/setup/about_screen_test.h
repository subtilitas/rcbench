/**
 * @file
 * @brief The test seam of about_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "about_screen.h"

/** @brief Open ABOUT at its top; its home tag and BACK return to SETUP. */
void about_screen_open(void);

/**
 * @brief The rows the column holds in the language showing.
 * @return The count.
 */
int about_screen_rows(void);

/**
 * @brief The row on top of the column.
 * @return The row, from 0.
 */
int about_screen_top(void);

/**
 * @brief Scroll by @p rows rows, held to the first and the last screen.
 * @param rows Rows down; negative up.
 */
void about_screen_scroll(int rows);

/**
 * @brief Whether the last row shows at the column's foot.
 * @return True at the end.
 */
bool about_screen_at_end(void);

/**
 * @brief Row @p row's text, for a row of the generated parts.
 * @param row The row, from 0.
 * @return The text; NULL for a row of the screen's own lines or past the
 *         last.
 */
const char *about_screen_gen_text(int row);
