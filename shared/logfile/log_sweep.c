/**
 * @file log_sweep.c
 * @brief A SERVO run against its pulse: the rising and the falling rows,
 *        the reversals and the period.  See log_sweep.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_sweep.h"

#include <math.h>
#include <string.h>

#include "log_numbers.h"

/** @brief The trace of the rows rising. */
#define TR_RISE 0
/** @brief The trace of the rows falling. */
#define TR_FALL 1

/** @brief The kept reversals: their times, end pulses and kinds.  Static,
 *         not on the stack: the panel reads a file on its draw task. */
static float g_turn_t[LOG_SWEEP_TURNS_MAX];
static float g_turn_x[LOG_SWEEP_TURNS_MAX];  /**< The end pulse of each. */
static bool  g_turn_top[LOG_SWEEP_TURNS_MAX];/**< A top: rising to falling. */
/** @brief Scratch for a median. */
static float g_sort[LOG_SWEEP_TURNS_MAX];
/** @brief The ends of one kind, or the periods, a median is taken of. */
static float g_vals[LOG_SWEEP_TURNS_MAX];

/**
 * @brief The median of @p n values.
 * @param v  The values; left as they are.
 * @param n  How many, 1 to LOG_SWEEP_TURNS_MAX.
 * @return the median; the mean of the middle two for an even @p n.
 */
static float median(const float *v, int n)
{
    for (int i = 0; i < n; ++i) {
        float x = v[i];
        int j = i;
        while (j > 0 && g_sort[j - 1] > x) {
            g_sort[j] = g_sort[j - 1];
            --j;
        }
        g_sort[j] = x;
    }
    return (n % 2 != 0) ? g_sort[n / 2]
                        : 0.5f * (g_sort[n / 2 - 1] + g_sort[n / 2]);
}

/**
 * @brief Whether every kept reversal of one kind ends within @p tol of the
 *        median end of that kind.
 * @param n    Reversals kept.
 * @param top  The kind: tops, else bottoms.
 * @param tol  The tolerance, in the pulse's unit.
 * @return true when they agree, and for a kind with no reversal.
 */
static bool ends_agree(int n, bool top, float tol)
{
    float *ends = g_vals;
    int m = 0;
    for (int i = 0; i < n; ++i) {
        if (g_turn_top[i] == top) {
            ends[m++] = g_turn_x[i];
        }
    }
    if (m == 0) {
        return true;
    }
    const float mid = median(ends, m);
    for (int i = 0; i < m; ++i) {
        if (fabsf(ends[i] - mid) > tol) {
            return false;
        }
    }
    return true;
}

/**
 * @brief The period from the kept reversals, by the rules of log_sweep.h.
 * @param n     Reversals kept.
 * @param span  The pulse's span over the run.
 * @param out   Takes periods, agree, periodic and period_s.
 */
static void period_of(int n, float span, log_sweep_t *out)
{
    float *p = g_vals;
    int np = 0;
    for (int i = 0; i + 2 < n; ++i) {
        const float d = g_turn_t[i + 2] - g_turn_t[i];
        if (isfinite(d) && d > 0.0f) {
            p[np++] = d;
        }
    }
    out->periods = np;
    if (np < LOG_SWEEP_MIN_PERIODS) {
        return;
    }
    const float mid = median(p, np);
    float sum = 0.0f;
    int agree = 0;
    for (int i = 0; i < np; ++i) {
        if (fabsf(p[i] - mid) <= LOG_SWEEP_TIME_TOL * mid) {
            sum += p[i];
            ++agree;
        }
    }
    out->agree = agree;
    const float tol = LOG_SWEEP_END_TOL * span;
    if (agree < LOG_SWEEP_MIN_PERIODS || 3 * agree < 2 * np
        || !ends_agree(n, true, tol) || !ends_agree(n, false, tol)) {
        return;
    }
    out->periodic = true;
    out->period_s = sum / (float)agree;
}

/**
 * @brief Set row @p i's trace in @p mk, where @p mk holds the row.
 * @param mk    The markers, or NULL.
 * @param i     The row.
 * @param bits  Its trace and flags.
 */
static void set_row(log_markset_t *mk, int i, unsigned bits)
{
    if (mk != NULL && i < mk->rows && i < LOG_MARKS_ROWS) {
        mk->row[i] = (uint8_t)((mk->row[i] & ~(LOG_ROW_TRACE | LOG_ROW_TURN))
                               | bits);
    }
}

void log_sweep_split(const float *x, const float *t, int n,
                     log_markset_t *mk, log_sweep_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (mk != NULL) {
        mk->n_traces = 2;
        memset(&mk->trace[TR_RISE], 0, sizeof(mk->trace[TR_RISE]));
        memset(&mk->trace[TR_FALL], 0, sizeof(mk->trace[TR_FALL]));
        mk->trace[TR_FALL].falling = true;
    }
    if (x == NULL || n <= 0) {
        return;
    }
    int dir = 0;          /* 1 rising, -1 falling, 0 not moved yet */
    int prev = -1;        /* the last row with a number */
    int first = -1;       /* the first row with a number */
    float lo = 0.0f;
    float hi = 0.0f;
    int kept = 0;
    for (int i = 0; i < n; ++i) {
        if (!isfinite(x[i])) {
            set_row(mk, i, LOG_TRACE_NONE);
            continue;
        }
        if (first < 0) {
            first = i;
            lo = hi = x[i];
        }
        lo = (x[i] < lo) ? x[i] : lo;
        hi = (x[i] > hi) ? x[i] : hi;
        const int step = (prev < 0 || x[i] == x[prev]) ? 0
                         : (x[i] > x[prev]) ? 1 : -1;
        if (step != 0 && dir == 0) {
            /* The first move: the rows before it take its direction. */
            for (int j = first; j < i; ++j) {
                if (isfinite(x[j])) {
                    set_row(mk, j, (step > 0) ? TR_RISE : TR_FALL);
                }
            }
            dir = step;
        } else if (step != 0 && step != dir) {
            dir = step;
            ++out->reversals;
            set_row(mk, i, (unsigned)((dir > 0) ? TR_RISE : TR_FALL)
                               | LOG_ROW_TURN);
            if (kept < LOG_SWEEP_TURNS_MAX && t != NULL) {
                g_turn_t[kept] = t[i];
                g_turn_x[kept] = x[prev];
                g_turn_top[kept] = dir < 0;
                ++kept;
            }
            prev = i;
            continue;
        }
        set_row(mk, i, (dir < 0) ? TR_FALL : TR_RISE);
        prev = i;
    }
    if (t != NULL) {
        period_of(kept, hi - lo, out);
    }
}

/** @brief log_sweep_split_cells()'s walk over the rows. */
typedef struct {
    const log_analysis_t *an;  /**< the file's analysis      */
    int column;                /**< the pulse's column        */
    float *x;                  /**< takes each row's pulse    */
    int n;                     /**< the rows x holds          */
} cells_walk_t;

/**
 * @brief One row of the walk: its pulse cell as a number, NAN for an empty
 *        cell, one that is no number and a row too short to hold it.
 * @param ctx    The walk.
 * @param row    The row.
 * @param cells  Its cells.
 * @param n      How many.
 * @return false past the rows the walk holds.
 */
static bool take_cell(void *ctx, int row, const char *const *cells, int n)
{
    cells_walk_t *w = (cells_walk_t *)ctx;
    if (row >= w->n) {
        return false;
    }
    double d = 0.0;
    const char *c = (w->column < n) ? cells[w->column] : "";
    w->x[row] = (c[0] != '\0'
                 && log_parse_with(c, w->an->convention, &d, NULL, 0))
                    ? (float)d : NAN;
    return true;
}

log_err_t log_sweep_split_cells(log_source_t *src, const log_analysis_t *an,
                                int column, const float *t, int n,
                                log_markset_t *mk, log_sweep_t *out)
{
    if (src == NULL || an == NULL || out == NULL || column < 0
        || column >= an->n_columns || n <= 0) {
        return LOG_ERR_ARG;
    }
    float *x = (float *)log_mem_alloc((size_t)n * sizeof(float));
    if (x == NULL) {
        return LOG_ERR_MEMORY;
    }
    for (int i = 0; i < n; ++i) {
        x[i] = NAN;
    }
    cells_walk_t w = { an, column, x, n };
    const log_err_t err = log_csv_each_row(src, an, take_cell, &w);
    if (err == LOG_OK) {
        log_sweep_split(x, t, n, mk, out);
    }
    log_mem_free(x);
    return err;
}

void log_link_start(log_link_t *lk)
{
    if (lk == NULL) {
        return;
    }
    for (int t = 0; t < LOG_TRACES_MAX; ++t) {
        lk->prev[t] = -1;
    }
    lk->last = -1;
}

int log_link_step(log_link_t *lk, int i, unsigned bits, bool value)
{
    const int t = (int)(bits & LOG_ROW_TRACE);
    if (lk == NULL || t == (int)LOG_TRACE_NONE || t >= LOG_TRACES_MAX) {
        return -1;
    }
    const bool turn = (bits & LOG_ROW_TURN) != 0u;
    if (!value) {
        /* A turn without a value still ends the stroke before it. */
        if (turn) {
            lk->prev[t] = -1;
        }
        return -1;
    }
    const int from = turn ? lk->last : lk->prev[t];
    lk->prev[t] = i;
    lk->last = i;
    return from;
}
