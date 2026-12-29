/**
 * @file
 * @brief The arithmetic of LOGS' zoom keys and the knob: the window that
 *        `-` and `+` leave in rows and in time, and the rows a knob's turn
 *        is worth.  log_meas.h holds the figures between the two cursors.
 *
 * `+` halves the window and `-` doubles it, around a row or a time that
 * keeps its place on the plot: at the same fraction of the window's width
 * before and after.  A window in rows holds at least the smaller of the
 * file's rows and the narrowest window, and at most the file; it stays
 * inside the file.
 *
 * Pure C, no ESP-IDF.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief The window in rows that `+` (@p dir 1) or `-` (@p dir -1) leaves:
 *        half or twice @p win_n rows, row @p at at the same fraction of
 *        the window as before.
 * @param count    The file's rows, 1 or more.
 * @param win0     The window's first row.
 * @param win_n    Its rows, 1 or more.
 * @param at       The row that keeps its place; outside the window, the
 *                 window's middle row keeps its place.
 * @param dir      1 to zoom in, -1 to zoom out.
 * @param min_n    The narrowest window, rows.
 * @param out0     Takes the new first row.
 * @param out_n    Takes the new rows.
 * @return true when the window changes.
 */
bool log_zoom_rows(int count, int win0, int win_n, int at, int dir,
                   int min_n, int *out0, int *out_n);

/**
 * @brief The range of time that `+` (@p dir 1) or `-` (@p dir -1) asks
 *        for: half or twice the length from @p t0 to @p t1, @p at at the
 *        same fraction of it.  The caller holds the range to the run and to
 *        its narrowest window.
 * @param t0     The range's first time, s.
 * @param t1     Its last, above @p t0.
 * @param at     The time that keeps its place, held to the range; not a
 *               number (NAN), the range's middle keeps its place.
 * @param dir    1 to zoom in, -1 to zoom out.
 * @param lo     Takes the new first time.
 * @param hi     Takes the new last time.
 */
void log_zoom_time(float t0, float t1, float at, int dir, float *lo,
                   float *hi);

/**
 * @brief The whole rows a turn of the wired knob is worth: @p steps added
 *        to the remainder at @p acc, a row each @p per_row steps either
 *        way, the rest kept at @p acc with its sign.
 * @param acc      The remainder; moved on.
 * @param steps    The steps of this turn, positive clockwise.
 * @param per_row  The steps a row, 1 or more.
 * @return the rows, positive clockwise.
 */
int log_knob_rows(int *acc, int steps, int per_row);

#ifdef __cplusplus
}
#endif
