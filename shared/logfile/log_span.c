/**
 * @file
 * @brief The windows of LOGS' zoom keys and the rows of a knob's turn.  See log_span.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_span.h"

#include <math.h>
#include <stddef.h>

bool log_zoom_rows(int count, int win0, int win_n, int at, int dir,
                   int min_n, int *out0, int *out_n)
{
    if (out0 == NULL || out_n == NULL) {
        return false;
    }
    *out0 = win0;
    *out_n = win_n;
    if (count < 1 || win_n < 1 || dir == 0) {
        return false;
    }
    if (at < win0 || at > win0 + win_n - 1) {
        at = win0 + (win_n - 1) / 2;
    }
    long n = (dir > 0) ? (long)win_n / 2 : (long)win_n * 2;
    const long lo = (count < min_n) ? count : (min_n < 1 ? 1 : min_n);
    n = (n < lo) ? lo : (n > count) ? count : n;
    /* The row's fraction of the window, kept in the new one. */
    const double f = (win_n > 1) ? (double)(at - win0) / (double)(win_n - 1)
                                 : 0.5;
    long w0 = lround((double)at - f * (double)(n - 1));
    w0 = (w0 < 0) ? 0 : (w0 > count - n) ? count - n : w0;
    *out0 = (int)w0;
    *out_n = (int)n;
    return *out0 != win0 || *out_n != win_n;
}

void log_zoom_time(float t0, float t1, float at, int dir, float *lo,
                   float *hi)
{
    if (lo == NULL || hi == NULL) {
        return;
    }
    const float span = t1 - t0;
    if (!(span > 0.0f) || dir == 0) {
        *lo = t0;
        *hi = t1;
        return;
    }
    /* A time a rounding past an end is held to it; no time at all is
     * the middle. */
    at = !isfinite(at) ? t0 + 0.5f * span : (at < t0) ? t0 : (at > t1) ? t1
                                                                       : at;
    const float f = (at - t0) / span;
    const float ns = (dir > 0) ? 0.5f * span : 2.0f * span;
    *lo = at - f * ns;
    *hi = *lo + ns;
}

int log_knob_rows(int *acc, int steps, int per_row)
{
    if (acc == NULL || per_row < 1) {
        return 0;
    }
    const long total = (long)*acc + (long)steps;
    /* Truncated toward zero: the remainder keeps the turn's sign. */
    const long rows = total / per_row;
    *acc = (int)(total - rows * per_row);
    return (int)rows;
}
