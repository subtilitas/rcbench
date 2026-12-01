/**
 * @file
 * @brief A SERVO run against its pulse: each row's direction of travel,
 *        a new line at each reversal, and the sweep's period read from
 *        the reversals.
 *
 * A row's direction is the sign of the step in `pulse` from the row before
 * it that has a number.  A step of 0 keeps the direction in force, so a
 * hold at an end (a SWEEP's dwell, a pause, a square's flat) stays with
 * the move that led to it.  The rows before the first move take the first
 * move's direction; a file whose pulse never moves is one rising line.
 *
 * A reversal is a row whose direction differs from the one in force: it
 * starts a new line of its direction, joined from the row before it
 * (LOG_ROW_TURN), so the two directions meet at the turn and no line runs
 * back across the plot from one stroke to the next.  Rows rising are trace
 * 0, rows falling trace 1 (log_trace_t.falling).
 *
 * The period is the time from a reversal to the next reversal of the same
 * kind (a top to the next top, a bottom to the next bottom).  It is shown
 * only for a sweep that repeats, by three rules:
 *
 * | Rule | Figure |
 * | --- | --- |
 * | periods measured | at least LOG_SWEEP_MIN_PERIODS (2): 4 reversals |
 * | periods that agree | within LOG_SWEEP_TIME_TOL (10%) of their median; at least 2 of them, and at least 2 in 3 of all |
 * | ends that agree | each reversal's end pulse within LOG_SWEEP_END_TOL (2%) of the pulse's span from the median end of its kind |
 *
 * The period is the mean of the periods that agree.  A paused sweep keeps
 * its period while at least 2 in 3 of its periods miss the pause: the
 * periods across the pause are longer and left out.  A
 * LIVE drag's reversals come at uneven times and to uneven ends: no
 * period.  Reversals past the first LOG_SWEEP_TURNS_MAX (256) still split
 * the rows; they do not enter the period.  At the bench's 19 rows a
 * second a reversal is found to within 53ms, so sweeps faster than about
 * 1Hz show no period.
 *
 * Pure C, no ESP-IDF.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "log_marks.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The reversals kept for the period; later ones are counted. */
#define LOG_SWEEP_TURNS_MAX   256
/** @brief The fewest periods that make a period. */
#define LOG_SWEEP_MIN_PERIODS 2
/** @brief A period agrees within this share of the periods' median. */
#define LOG_SWEEP_TIME_TOL    0.10f
/** @brief An end agrees within this share of the pulse's span. */
#define LOG_SWEEP_END_TOL     0.02f

/** @brief A run's direction of travel, its reversals and its period. */
typedef struct {
    int   reversals;   /**< reversals in the run, all of them           */
    int   periods;     /**< periods measured between kept reversals     */
    int   agree;       /**< of them, the ones within LOG_SWEEP_TIME_TOL */
    bool  periodic;    /**< the rules hold: period_s is the period      */
    float period_s;    /**< the period, s; 0 without one                */
} log_sweep_t;

/**
 * @brief Split a run into its rising and falling rows, and read its period.
 * @param x    Per row, the pulse; a row that is not finite is in no trace.
 * @param t    Per row, its time in s; NULL for a file without a time
 *             column, which then has no period.
 * @param n    The rows.
 * @param mk   Takes each row's trace and LOG_ROW_TURN in row[], the two
 *             traces in trace[] and n_traces 2; NULL reads the period only.
 *             Rows past mk->rows are left alone.
 * @param out  Takes the reversals and the period; cleared first.
 */
void log_sweep_split(const float *x, const float *t, int n,
                     log_markset_t *mk, log_sweep_t *out);

/**
 * @brief Split a run read from its file, by log_sweep_split()'s rules,
 *        from its pulse cells as read: a row whose cell is empty or no
 *        number is in no trace.  A build (log_csv_build()) gives such a
 *        row the value before it, which would put it in that row's trace.
 * @param src     The file, open.
 * @param an      Its analysis.
 * @param column  The pulse's column in @p an.
 * @param t       Per row, its time in s; NULL for no period.
 * @param n       The rows, as the build holds them.
 * @param mk      As log_sweep_split()'s.
 * @param out     As log_sweep_split()'s.
 * @return LOG_OK; LOG_ERR_ARG for a NULL argument, a column outside
 *         @p an or @p n below 1, LOG_ERR_MEMORY when the @p n floats
 *         cannot be had, else log_csv_each_row()'s error.  On an error
 *         @p mk and @p out are left as they are.
 */
log_err_t log_sweep_split_cells(log_source_t *src, const log_analysis_t *an,
                                int column, const float *t, int n,
                                log_markset_t *mk, log_sweep_t *out);

/** @brief Where each trace's line stands while a series is drawn row by
 *         row (log_link_step()). */
typedef struct {
    int prev[LOG_TRACES_MAX];  /**< per trace, its last row drawn; -1 none */
    int last;                  /**< the last row drawn of any trace; -1   */
} log_link_t;

/**
 * @brief Start drawing a series: no trace has a row yet.
 * @param lk  The links.
 */
void log_link_start(log_link_t *lk);

/**
 * @brief The row that row @p i of one series joins from.
 *
 * A row joins from its trace's last row drawn; a row that turns
 * (LOG_ROW_TURN) from the last row drawn of any trace.  A turn without a
 * value starts its trace afresh: the trace's next row joins from nothing,
 * never from the stroke before the turn.
 *
 * @param lk     The links; updated.
 * @param i      The row.
 * @param bits   Its markset bits (log_markset_t.row).
 * @param value  The series has a value on the row.
 * @return the row to join from; -1 for none, and for a row in no trace or
 *         without a value, which is not drawn.
 */
int log_link_step(log_link_t *lk, int i, unsigned bits, bool value);

#ifdef __cplusplus
}
#endif
