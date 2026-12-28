/**
 * @file
 * @brief The test seam of files_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "files_screen.h"

/**
 * @brief The view on top.
 * @return the view
 */
files_view_t files_screen_view(void);

/**
 * @brief The active pane: the one OPEN, RENAME, DELETE, NEW and INFO act
 *        in, and whose entry COPY and MOVE take to the other.
 * @return 0 for the left pane, 1 for the right
 */
int files_screen_active(void);

/**
 * @brief A pane as last read.
 * @param i  0 for the left pane, 1 for the right
 * @return the pane, or NULL for another @p i
 */
const fm_tree_t *files_screen_pane(int i);

/**
 * @brief A pane's first row on screen.
 * @param i  0 for the left pane, 1 for the right
 * @return the row's index on the page, 0 for another @p i
 */
int files_screen_scroll(int i);

/**
 * @brief The message line: the last result or refusal, worded in the
 *        language showing; "" for none.  The write gate's sentence, drawn
 *        while the line holds nothing, is not part of it.
 * @return the line, in a buffer the next call overwrites
 */
const char *files_screen_message(void);

/**
 * @brief Whether a request is under way on the card's task.
 * @return true until its answer is taken
 */
bool files_screen_busy(void);
