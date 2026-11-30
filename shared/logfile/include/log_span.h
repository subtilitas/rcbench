/**
 * @file
 * @brief The arithmetic of LOGS' two cursors and zoom keys: the minimum,
 *        maximum and mean of a series between two rows, the window that
 *        `-` and `+` leave in rows and in time, and the rows a knob's turn
 *        is worth.
 *
 * A span between two cursors holds both rows and every row between them,
 * in either order.  A value that is not a finite number (an empty cell
 * before the first number) is no value of the span.  The mean is the sum
 * in double over the values taken, divided by their count.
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

/** @brief A series' figures between two rows. */
typedef struct {
    int   n;     /**< the values taken; 0 for none              */
    float min;   /**< the smallest; 0 with none                 */
    float max;   /**< the largest; 0 with none                  */
    float mean;  /**< the sum over n; 0 with none               */
} log_span_t;

/**
 * @brief The figures of @p v from row @p a to row @p b, both taken.
 * @param v     The series, one value a row; NULL takes nothing.
 * @param a     One end, a row; in either order with @p b.
 * @param b     The other end.
 * @param use   Whether row i is taken; NULL takes every row.
 * @param ctx   Handed to @p use.
 * @param out   Takes the figures; not NULL.
 * @return true when at least one value is taken.
 */
bool log_span_stats(const float *v, int a, int b,
                    bool (*use)(int row, void *ctx), void *ctx,
                    log_span_t *out);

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
