/**
 * @file
 * @brief LOGS' plot keys and two cursors, for the panel's knob and the
 *        Dial, the host tests and the renderer: where cursors A and B
 *        stand, the figures of each series at them and between them, the
 *        line under the plot that names them, and a turn of the knob or the
 *        Dial.
 *
 * The plot's footer holds `<`, `>`, `-`, `+`, FIT, CURSOR and ANALYSIS
 * between BACK and MORE.  `<` and `>` move the cursor a row (on an XY graph
 * to the next row it draws); `-` doubles the window and `+` halves it around
 * the cursor, down to 8 rows; FIT shows the whole run.  Held, `<`, `>`, `-`
 * and `+` repeat at the bench's key rate (ui_key_repeat()): the first repeat
 * 0.45s after the press, then 8 a second, 30 a second from 2.25s on.  A tap
 * acts on its release; a key that repeated adds nothing on its release.  An
 * XY graph shows the whole file: `-`, `+` and FIT are grey there.
 *
 * CURSOR sets cursor B a quarter of the plot right of A, left of it where
 * there is no room, and hands the finger, `<`, `>`, the knob and the Dial to
 * B; its next tap removes B.  A press within 24px of a cursor's line takes
 * that cursor, the nearer of two, and it is the one moved from then on; it
 * leaves its row when the finger has gone 6px.  A press elsewhere on the
 * plot puts the cursor moved there.  A second finger zooms, and both
 * cursors stay on their rows.  A cursor dragged to the plot's edge moves a
 * zoomed window on.  A cursor off the plot has its tag at the edge it lies
 * beyond; a press on the tag takes it and brings the window to it.
 *
 * With two cursors the line under the plot names both, their distance, B
 * less A, and its frequency, and each chip is a card with its series' value
 * at A, at B and B-A.  ANALYSIS turns the cards to the figures between the
 * cursors, both rows included (log_meas.h).  An XY graph takes only the
 * rows it draws and has no figure over time.  The figures come from the
 * loaded data, so a zoomed window and the whole run give the same figures
 * for the same pair.  A new file, or another picture of a RUDDR file,
 * starts with one cursor.
 *
 * A turn of the Dial moves the cursor one row a detent; the wired knob one
 * row each PV_KNOB_STEPS (256) of its 16,384 steps a turn, 64 rows a turn,
 * the rest kept for the next turn.  Off the plot the turn does nothing.
 *
 * While TABLE shows (log_table_int.h), `-`, `+`, FIT, CURSOR and ANALYSIS
 * are grey; `<`, `>` and each row a turn is worth scroll the table a page,
 * and the line under the plot names the table's lines on screen.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief A turn of the knob or the Dial on LOGS: the cursor moved a row a
 *        Dial detent and a row each PV_KNOB_STEPS knob steps, as `<` and
 *        `>` move it.
 * @param knob_steps  The wired knob's steps, positive clockwise.
 * @param detents     The Dial's detents, positive clockwise.
 * @return true when the cursor moved, or the table took the turn.
 */
bool log_viewer_turn(int knob_steps, int detents);

#ifdef __cplusplus
}
#endif
