/**
 * @file
 * @brief The test seam of log_cursors.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "log_cursors.h"
#include "log_meas.h"

/**
 * @brief Cursor A's row.
 * @return the row, -1 with no data.
 */
int log_viewer_cursor_a(void);

/**
 * @brief Cursor B's row.
 * @return the row, -1 before CURSOR set it or with no data.
 */
int log_viewer_cursor_b(void);

/**
 * @brief Whether the finger, `<`, `>`, the knob and the Dial move B.
 * @return true while B is the cursor moved.
 */
bool log_viewer_moves_b(void);

/**
 * @brief Series @p k's figures between the cursors, as its card has them.
 * @param k    The series, 0 to the plot's series less 1.
 * @param out  Takes the figures; not NULL.
 * @return true with two cursors; false while they wait for the finger to
 *         lift.
 */
bool log_viewer_meas(int k, log_meas_t *out);

/**
 * @brief Whether the cards show the figures between the cursors.
 * @return true with ANALYSIS on.
 */
bool log_viewer_figures(void);

/**
 * @brief The line under the plot, right-aligned in the label row: with
 *        one cursor its x and row (`pulse 1500us   row 27 of 52`,
 *        `t = 1.200s   sample 13/40`), with two both, their distance and
 *        its frequency (`A 1.200s  |  B 2.000s  |  B-A 0.800s  |  1.25Hz`).
 * @param out  Takes the line.
 * @param n    Bytes at @p out.
 */
void log_viewer_readout(char *out, size_t n);

/**
 * @brief Whether the footer's key at (@p x, @p y) takes a press now.
 * @param x  Pixel column, in the screen's coordinates.
 * @param y  Pixel row.
 * @return true on an enabled key of the plot's footer.
 */
bool log_viewer_key_enabled(int x, int y);
