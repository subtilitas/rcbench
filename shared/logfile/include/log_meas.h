/**
 * @file
 * @brief The figures LOGS measures between its two cursors A and B: a
 *        series' value at each and their difference, the time between them
 *        and its reciprocal, the minimum, maximum, mean and peak to peak
 *        over the rows between, the slope, and a current's charge, energy
 *        and mean power.
 *
 * A row holds a number where its cell read as one (log_data_t.have).  An
 * empty or unreadable cell holds the value before it for the trace; no
 * figure here takes that value.
 *
 * - At a cursor: the row's own number, or none.  The difference B less A
 *   needs both.
 * - Minimum, maximum, mean, peak to peak: over the numbers from the lower
 *   row to the higher, both included.  The mean is their sum over their
 *   count, a row a weight of 1.
 * - On an XY graph the rows between are those between the cursors' lines:
 *   every row of the file whose x lies from A's to B's, both included.
 * - Slope: the difference over tB less tA, the unit a second.  It needs both
 *   values, a time column and two different times.
 * - Charge: of a current (log_meas_current()), the trapezoids of current
 *   over time, in mAh.  Rows of one time are one instant.  A trapezoid joins
 *   one number to the next.  It is left out where an instant between the
 *   two holds no number, and where rows are missing between them
 *   (log_gap_before()): that is a gap, it adds nothing, and gaps says so.
 * - Energy: the trapezoids of voltage times current, in Wh, over the
 *   instants with a row that holds both.  The mean power is the energy over
 *   the time its trapezoids cover, in W.
 *
 * A current counts with its sign: a run that brakes or charges takes from
 * its charge and its energy.
 *
 * Which voltage belongs to a current comes from the names the firmware
 * writes, through k_sources in log_meas.c alone (tools/gen_log_presets.py
 * reads it for the browser log viewer): `out 3 current` with
 * `out 3 voltage`.  Any other pair gives no energy.  Both must be among the
 * series loaded.
 *
 * The sums are in double, in the file's order, over the floats loaded.
 * viewer/test/cursor-figures.json holds them for the browser log viewer
 * (test/host/cursor_figures.c).
 *
 * Pure C, no ESP-IDF.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>

#include "log_csv.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The shortest step in time that is a gap, whatever the rate, s. */
#define LOG_GAP_MIN_S 0.5
/** @brief A step in time is a gap past this many median row intervals. */
#define LOG_GAP_MEDIANS 3.0

/** @brief Why a series has no charge or no energy. */
typedef enum {
    LOG_MEAS_OK = 0,      /**< it has the figure                          */
    LOG_MEAS_NO_CURRENT,  /**< the series is no current                   */
    LOG_MEAS_NO_TIME,     /**< the rows stand at no time                  */
    LOG_MEAS_NO_VOLTAGE,  /**< no voltage of the same source is loaded    */
    LOG_MEAS_NO_SPAN      /**< no trapezoid: one instant, or gaps only    */
} log_meas_why_t;

/** @brief A series' figures between the cursors. */
typedef struct {
    bool   at_a;      /**< A's row holds a number                         */
    bool   at_b;      /**< B's row holds a number                         */
    double a;         /**< the value at A; 0 without                      */
    double b;         /**< the value at B; 0 without                      */
    double diff;      /**< b less a; 0 unless both are there              */
    int    n;         /**< numbers between the cursors, both rows counted */
    double min;       /**< the smallest; 0 with none                      */
    double max;       /**< the largest; 0 with none                       */
    double mean;      /**< the sum over n; 0 with none                    */
    double pp;        /**< max less min; 0 with none                      */
    bool   has_slope; /**< slope holds a figure                           */
    double slope;     /**< diff over tB less tA, the unit a second        */
    log_meas_why_t no_charge;  /**< LOG_MEAS_OK with a charge             */
    double mah;       /**< the charge, mAh, signed                        */
    bool   charge_gaps;        /**< a gap was left out of the charge      */
    log_meas_why_t no_energy;  /**< LOG_MEAS_OK with an energy            */
    double wh;        /**< the energy, Wh, signed                         */
    double watt;      /**< the mean power, W, signed                      */
    bool   energy_gaps;        /**< a gap was left out of the energy      */
} log_meas_t;

/** @brief The rows and the axis a measurement takes. */
typedef struct {
    bool timed;       /**< the picture runs over time: slope, charge,
                           energy; false on an XY graph                   */
    bool (*use)(int row, void *ctx);  /**< whether a row is taken; NULL
                                           takes every row                */
    void *ctx;        /**< handed to use                                  */
    const float *x;   /**< an XY graph's x column, a value a row: the rows
                           between the cursors are those of the whole file
                           whose x lies from A's to B's; NULL takes the
                           rows from A to B in the file's order           */
} log_meas_rows_t;

/**
 * @brief Whether a build's rows stand at the times of a time column: the
 *        reader names one.  Without it the build's times are row numbers.
 * @param d  The build; NULL is false.
 * @return true with a time column.
 */
bool log_has_time(const log_data_t *d);

/**
 * @brief A build's gap threshold: the larger of LOG_GAP_MEDIANS median row
 *        intervals and LOG_GAP_MIN_S, in whole milliseconds.
 * @param d  The build.
 * @return the threshold, ms.
 */
long log_gap_ms(const log_data_t *d);

/**
 * @brief Whether the step in time from row @p i - 1 to row @p i of a build
 *        is longer than @p gap_ms, both in whole milliseconds.
 * @param d       The build.
 * @param gap_ms  The threshold (log_gap_ms()).
 * @param i       The row.
 * @return true for a gap; false for the first row and without a time
 *         column (log_has_time()).
 */
bool log_gap_before(const log_data_t *d, long gap_ms, int i);

/**
 * @brief Whether series @p k is a current that a charge comes from: its
 *        unit is A, mA or uA, and its name is none the firmware gives a
 *        setting, a level or a peak (`limit`, `free`, `threshold`,
 *        `ch1 max`).
 * @param d       The build.
 * @param k       The series.
 * @param factor  Takes the factor from its unit to A; may be NULL.
 * @return true for one.
 */
bool log_meas_current(const log_data_t *d, int k, double *factor);

/**
 * @brief The series that holds the voltage of current @p k's source.
 * @param d       The build.
 * @param k       The current's series.
 * @param factor  Takes the factor from its unit to V; may be NULL.
 * @return the series, -1 when @p k is no current, its name is not in the
 *         table, or no series loaded is that voltage.
 */
int log_meas_voltage(const log_data_t *d, int k, double *factor);

/**
 * @brief Series @p k's values at rows @p a and @p b, their difference and
 *        the slope, without a look at the rows between.
 * @param d      The build.
 * @param k      The series, 0 to n_fields - 1.
 * @param a      Cursor A's row.
 * @param b      Cursor B's row.
 * @param timed  The picture runs over time: the slope is taken.
 * @param out    Takes the figures, those over the rows between empty.
 * @return as log_meas().
 */
bool log_meas_ends(const log_data_t *d, int k, int a, int b, bool timed,
                   log_meas_t *out);

/**
 * @brief Series @p k's figures between rows @p a and @p b.
 * @param d     The build.
 * @param k     The series, 0 to n_fields - 1.
 * @param a     Cursor A's row.
 * @param b     Cursor B's row, on either side of A or on its row.
 * @param rows  The rows taken and the axis; NULL takes every row over the
 *              file's time column.
 * @param out   Takes the figures; not NULL.
 * @return false with a NULL argument, a series or a row the build does not
 *         hold; @p out is then empty.
 */
bool log_meas(const log_data_t *d, int k, int a, int b,
              const log_meas_rows_t *rows, log_meas_t *out);

/**
 * @brief The time from A to B and its reciprocal.
 * @param d   The build.
 * @param a   Cursor A's row.
 * @param b   Cursor B's row.
 * @param dt  Takes tB less tA, s, negative with B before A; 0 without a
 *            time column.
 * @param hz  Takes 1 over the length of dt, Hz, never negative; 0 for
 *            none.
 * @return true when @p hz holds a frequency: a time column and two
 *         different times.
 */
bool log_meas_time(const log_data_t *d, int a, int b, double *dt,
                   double *hz);

/**
 * @brief A figure measured in text, in the decimals its size needs: none
 *        from 100 on, 1 from 10, 2 from 0.1, one more for each further
 *        power of ten, 6 at most, by the size it reads as: 9.996 is `10.0`.
 *        The browser log viewer writes the same.
 * @param out   Takes the text.
 * @param n     Bytes at @p out.
 * @param v     The figure; one that is not finite writes `---`.
 * @param unit  Its unit, behind it without a space.
 */
void log_meas_text(char *out, size_t n, double v, const char *unit);

#ifdef __cplusplus
}
#endif
