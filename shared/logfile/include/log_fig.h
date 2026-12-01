/**
 * @file
 * @brief The figures LOGS' TABLE compares between up to 4 runs of one kind:
 *        each run's columns read once, and every figure defined here once.
 *
 * Three kinds of file give figures (log_preset.h): LIMIT (a LIMIT RUN),
 * ATEST (an AUTOMATIC TEST) and SERVO (a SERVO run, a slow triangle SWEEP
 * among them).  log_fig_read() takes the columns the figures need in one
 * walk of the file (log_csv_each_row()), independent of the 4 series the
 * plot holds.  At most LOG_FIG_ROWS rows are taken; a longer file sets cut
 * and its figures come from its first LOG_FIG_ROWS rows.
 *
 * The rows a figure uses:
 *
 * | Kind | Rows used | Trace for the noise |
 * | --- | --- | --- |
 * | LIMIT | the first search's rows (`search` at its smallest) that are not BOUND | the side |
 * | SERVO | every row after the pulse first moves; a row takes the direction of the last pulse change (rising or falling) | a run of one direction between two reversals |
 * | ATEST | the rows of one step, keyed by `test` and `set (V)` | a run of one `phase` |
 *
 * Definitions, with the matched range [lo, hi] the pulse range every file
 * compared covers (log_fig_matched()):
 *
 * - **Bins.** LOG_FIG_BIN_US wide from lo; a row is in the bin of its pulse.
 *   A mean over the range is the mean of the bins' means, so a pulse the
 *   run measured twice (the center on both sides) weighs as one.
 * - **Peak.** The largest current of a used row in [lo, hi].
 * - **Noise.** The root mean square of a row's current less the mean of the
 *   LOG_FIG_NOISE_ROWS rows centered on it, over the rows in [lo, hi]
 *   whose whole window lies in one trace: stick-slip shows as noise, a
 *   slope does not.
 * - **Line.** A least-squares line of the angle over the pulse, through
 *   the used rows in [lo, hi] with an angle.  The gain is its slope in
 *   degrees a 100us; the deviation of a row is its angle less the line's;
 *   the span is the line's angle range over the pulses fitted.  The
 *   deviations in % are of that span.
 * - **Center offset.** The line's angle at the center: LIMIT's first row's
 *   pulse, SERVO's middle of [lo, hi].
 * - **Direction (SERVO).** A row whose pulse rises over the row before is
 *   rising, one whose pulse falls is falling, one whose pulse holds keeps
 *   the direction before it.  A reversal is a row whose direction differs
 *   from the row's before.  The period is the one the graph's summary
 *   line shows over the pulse (log_sweep.h: top to top and bottom to
 *   bottom, from 4 reversals, regular times and ends).  It and the
 *   reversal peak need a time column that never steps back
 *   (log_time_runs_back()).  The reversal peak is the mean, over
 *   the reversals, of the largest current within LOG_FIG_REVERSAL_S after
 *   each; a reversal with no current in that time is left out.  The
 *   hysteresis is the mean and the largest difference between
 *   the rising and the falling mean angle of a bin that holds both.
 * - **Moves (ATEST).** A move is a run of MOVE rows and the HOLD rows after
 *   it.  Its travel is the first `travel (ms)` among them, its angle
 *   travel the first `travel angle (ms)`; its span the angle on its last
 *   row less the angle on the last row before it.  Its speed is the angle
 *   travel scaled to 60° of span, s/60°, for a span of LOG_FIG_SPAN_MIN or
 *   more.
 *
 * A figure that a file cannot give (no angle column, no row in the range,
 * one row, no travel value) is not ok: the table writes it `--`.
 *
 * Pure C, no ESP-IDF.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "log_csv.h"
#include "log_info.h"
#include "log_preset.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The most rows of a file the figures take. */
#define LOG_FIG_ROWS       4096
/** @brief A bin's width over the pulse, us. */
#define LOG_FIG_BIN_US     10.0f
/** @brief The most bins over the matched range; a wider range widens the
 *         bins to (hi - lo) / (LOG_FIG_BINS - 1). */
#define LOG_FIG_BINS       256
/** @brief The rows of the moving mean the noise is measured about. */
#define LOG_FIG_NOISE_ROWS 5
/** @brief The time after a reversal its peak is looked for in, s. */
#define LOG_FIG_REVERSAL_S 0.2f
/** @brief The smallest angle span a speed is formed from, degrees. */
#define LOG_FIG_SPAN_MIN   1.0f
/** @brief The most files a table compares. */
#define LOG_FIG_FILES      4
/** @brief The most steps of an AUTOMATIC TEST a table lists. */
#define LOG_FIG_STEPS      16

/** @brief An AUTOMATIC TEST row's `phase`. */
typedef enum {
    LOG_FIG_PH_NONE = 0,  /**< empty or another word */
    LOG_FIG_PH_SET,       /**< SET                   */
    LOG_FIG_PH_SETTLE,    /**< SETTLE                */
    LOG_FIG_PH_IDLE,      /**< IDLE                  */
    LOG_FIG_PH_MOVE,      /**< MOVE                  */
    LOG_FIG_PH_HOLD       /**< HOLD                  */
} log_fig_phase_t;

/** @brief An AUTOMATIC TEST row's `test`. */
typedef enum {
    LOG_FIG_TEST_NONE = 0,  /**< empty                */
    LOG_FIG_TEST_STEP,      /**< STEP                 */
    LOG_FIG_TEST_BROWNOUT,  /**< BROWN-OUT            */
    LOG_FIG_TEST_OTHER      /**< another word         */
} log_fig_test_t;

/** @brief A LIMIT row's `state`. */
typedef enum {
    LOG_FIG_ST_NONE = 0,  /**< empty    */
    LOG_FIG_ST_BASE,      /**< BASE     */
    LOG_FIG_ST_FREE,      /**< FREE     */
    LOG_FIG_ST_BOUND      /**< BOUND    */
} log_fig_state_t;

/** @brief A SERVO row's direction. */
typedef enum {
    LOG_FIG_DIR_NONE = 0,  /**< the pulse has not moved yet */
    LOG_FIG_DIR_RISE,      /**< rising                      */
    LOG_FIG_DIR_FALL       /**< falling                     */
} log_fig_dir_t;

/** @brief One row as the figures read it: NAN for an empty cell or a
 *         column the file lacks. */
typedef struct {
    float   t;           /**< time, s from the first row            */
    float   pulse;       /**< pulse (LIMIT, SERVO) or command (ATEST), us */
    float   cur;         /**< current, A                            */
    float   ang;         /**< angle, degrees                        */
    float   volt;        /**< voltage, V                            */
    float   set;         /**< ATEST: the set voltage, V             */
    float   travel;      /**< ATEST: travel (ms)                    */
    float   travel_ang;  /**< ATEST: travel angle (ms)              */
    float   free_a;      /**< LIMIT: free (A)                       */
    float   end_us;      /**< LIMIT: end point (us)                 */
    int16_t step;        /**< ATEST: the step number; 0 without     */
    int16_t seg;         /**< the noise's trace; -1 for an unused row */
    uint8_t phase;       /**< ATEST: log_fig_phase_t                */
    uint8_t test;        /**< ATEST: log_fig_test_t                 */
    uint8_t side;        /**< LIMIT: log_side_t                     */
    uint8_t state;       /**< LIMIT: log_fig_state_t                */
    uint8_t search;      /**< LIMIT: the search, 1 to 3; 0 without  */
    uint8_t dir;         /**< SERVO: log_fig_dir_t                  */
} log_fig_row_t;

/** @brief One file's rows for the figures, and its description. */
typedef struct {
    log_preset_id_t kind;  /**< LIMIT, ATEST or SERVO                     */
    int  rows;             /**< rows taken                                */
    bool cut;              /**< the file holds more than LOG_FIG_ROWS     */
    int  file_rows;        /**< the rows the file holds, taken or not     */
    log_fig_row_t *row;    /**< the rows, from log_mem_alloc()            */
    bool has_angle;        /**< a numeric angle column                    */
    bool has_time;         /**< a time column                             */
    bool has_info;         /**< the `info` cell held a known key          */
    /** @brief The `info` cell; ATEST's `meter` and `angle source` columns
     *         fill meter and angle where the cell has none. */
    log_info_t info;
} log_fig_run_t;

/**
 * @brief Whether a kind of file gives figures.
 * @param kind  The file's preset.
 * @return true for LIMIT, ATEST and SERVO.
 */
bool log_fig_kind_ok(log_preset_id_t kind);

/**
 * @brief Read a file's rows for the figures: one walk over its rows, the
 *        rows held in a block of log_mem_alloc(), each row's trace and
 *        direction set.
 * @param src   The file.
 * @param an    Its analysis.
 * @param kind  Its preset: LIMIT, ATEST or SERVO.
 * @param out   Takes the rows; free with log_fig_free().
 * @return LOG_OK; LOG_ERR_ARG with a NULL argument or another kind;
 *         LOG_ERR_NO_ROWS for a file of no rows; LOG_ERR_MEMORY when the
 *         block cannot be had; the walk's error.
 */
log_err_t log_fig_read(log_source_t *src, const log_analysis_t *an,
                       log_preset_id_t kind, log_fig_run_t *out);

/**
 * @brief Free a run's rows; the run reads as empty after.
 * @param run  The run; NULL does nothing.
 */
void log_fig_free(log_fig_run_t *run);

/**
 * @brief The pulse range of the rows a run's figures use.
 * @param run  The run.
 * @param lo   Takes its smallest pulse.
 * @param hi   Takes its largest.
 * @return false for an ATEST run, which has no range, and a run without a
 *         used row with a pulse.
 */
bool log_fig_range(const log_fig_run_t *run, float *lo, float *hi);

/**
 * @brief The matched range of @p n runs: the pulses every one covers.
 * @param runs  The runs.
 * @param n     How many, 1 to LOG_FIG_FILES.
 * @param lo    Takes the range's start.
 * @param hi    Takes its end.
 * @return false when the ranges do not overlap or a run has none.
 */
bool log_fig_matched(const log_fig_run_t *const *runs, int n, float *lo,
                     float *hi);

/** @brief The figures; their rows per kind are in log_fig_kinds.c. */
typedef enum {
    LOG_FIG_FREE_LOW = 0,  /**< LIMIT: the low side's free current, A    */
    LOG_FIG_FREE_HIGH,     /**< LIMIT: the high side's, A                */
    LOG_FIG_MEAN_CUR,      /**< LIMIT: mean current over the range, A    */
    LOG_FIG_PEAK_CUR,      /**< LIMIT: peak current, A                   */
    LOG_FIG_MEAN_RISE,     /**< SERVO: mean current rising, A            */
    LOG_FIG_MEAN_FALL,     /**< SERVO: mean current falling, A           */
    LOG_FIG_PEAK_RISE,     /**< SERVO: peak current rising, A            */
    LOG_FIG_PEAK_FALL,     /**< SERVO: peak current falling, A           */
    LOG_FIG_NOISE,         /**< LIMIT, SERVO: current noise, A           */
    LOG_FIG_REVERSAL,      /**< SERVO: reversal peak, A                  */
    LOG_FIG_PERIOD,        /**< SERVO: the sweep's period, s             */
    LOG_FIG_BOUND_LOW,     /**< LIMIT: the low side's bound pulse, us    */
    LOG_FIG_BOUND_HIGH,    /**< LIMIT: the high side's, us               */
    LOG_FIG_END_LOW,       /**< LIMIT: the low side's end point, us      */
    LOG_FIG_END_HIGH,      /**< LIMIT: the high side's, us               */
    LOG_FIG_GAIN,          /**< LIMIT, SERVO: the line's gain, °/100us   */
    LOG_FIG_GAIN_LOW,      /**< LIMIT: the low side's line's gain        */
    LOG_FIG_GAIN_HIGH,     /**< LIMIT: the high side's                   */
    LOG_FIG_CENTER,        /**< LIMIT, SERVO: the center offset, °       */
    LOG_FIG_DEV_MAX,       /**< the largest deviation from the line, °   */
    LOG_FIG_DEV_RMS,       /**< the RMS deviation, °                     */
    LOG_FIG_DEV_MAX_PCT,   /**< the largest deviation, % of the span     */
    LOG_FIG_DEV_RMS_PCT,   /**< the RMS deviation, % of the span         */
    LOG_FIG_HYST_MEAN,     /**< SERVO: the mean hysteresis, °            */
    LOG_FIG_HYST_MAX,      /**< SERVO: the largest, °                    */
    LOG_FIG_VOLT,          /**< LIMIT, SERVO: the mean voltage, V        */
    LOG_FIG_STEP,          /**< ATEST: a step's heading: its number      */
    LOG_FIG_IDLE_CUR,      /**< ATEST: mean IDLE current, A              */
    LOG_FIG_IDLE_NOISE,    /**< ATEST: IDLE current noise, A             */
    LOG_FIG_MOVE_CUR,      /**< ATEST: mean MOVE current, A              */
    LOG_FIG_MOVE_PEAK,     /**< ATEST: peak MOVE current, A              */
    LOG_FIG_HOLD_CUR,      /**< ATEST: mean HOLD current, A              */
    LOG_FIG_TRAVEL_MEAN,   /**< ATEST: mean travel time, ms              */
    LOG_FIG_TRAVEL_MAX,    /**< ATEST: longest travel time, ms           */
    LOG_FIG_TRAVEL_ANG,    /**< ATEST: mean travel time from the angle   */
    LOG_FIG_SPEED,         /**< ATEST: mean speed, s/60°                 */
    LOG_FIG_UNTIMED,       /**< ATEST: moves without a travel time       */
    LOG_FIG_COUNT
} log_fig_id_t;

/** @brief Which step of an AUTOMATIC TEST a figure is of. */
typedef struct {
    uint8_t test;  /**< log_fig_test_t                        */
    float   set;   /**< the set voltage, V; within 50mV matches
                        (log_fig_same_set())                     */
} log_fig_step_t;

/**
 * @brief Whether two set voltages name one step: within 0.05V, compared in
 *        whole millivolts so that 6.00V and 6.05V match.
 * @param a  A set voltage, V.
 * @param b  Another, V.
 * @return true when they are 50mV or less apart; false for one not finite.
 */
bool log_fig_same_set(float a, float b);

/**
 * @brief One figure of one run.
 * @param run   The run.
 * @param id    The figure.
 * @param step  ATEST: the step; NULL for the other kinds.
 * @param lo    LIMIT, SERVO: the matched range's start, us.
 * @param hi    Its end, us.
 * @param out   Takes the value; LOG_FIG_STEP's is the step's number.
 * @return false when the run cannot give it: the figure's rows, column or
 *         step are missing, too few rows, a span or a spread of 0.
 */
bool log_fig_value(const log_fig_run_t *run, log_fig_id_t id,
                   const log_fig_step_t *step, float lo, float hi,
                   float *out);

/* ------------------------------------------- the table (log_fig_kinds.c) */

/** @brief How a figure is written and compared. */
typedef struct {
    const char *key;   /**< its name in the figures' JSON, "free_low"     */
    const char *unit;  /**< its unit, written without a space; "" none    */
    uint8_t decimals;  /**< digits after the point                        */
    bool    pct;       /**< a difference is in % of the reference's value;
                            else in the figure's unit                     */
} log_fig_meta_t;

/**
 * @brief How figure @p id is written.
 * @param id  The figure.
 * @return its entry; NULL for an id outside the table.
 */
const log_fig_meta_t *log_fig_meta(log_fig_id_t id);

/** @brief The most lines a table holds: 16 steps of 11 lines. */
#define LOG_FIG_LINES (LOG_FIG_STEPS * 11)

/** @brief One line of the table: one figure of every file. */
typedef struct {
    log_fig_id_t   id;                  /**< the figure                   */
    log_fig_step_t step;                /**< ATEST: its step              */
    bool  ok[LOG_FIG_FILES];            /**< per file, it has a value     */
    float v[LOG_FIG_FILES];             /**< per file, the value          */
} log_fig_line_t;

/** @brief The table of up to LOG_FIG_FILES runs of one kind. */
typedef struct {
    log_preset_id_t kind;               /**< the runs' kind               */
    int   n_files;                      /**< runs compared                */
    bool  matched;                      /**< LIMIT, SERVO: the runs share
                                             a pulse range                */
    float lo;                           /**< its start, us                */
    float hi;                           /**< its end, us                  */
    int   n_steps;                      /**< ATEST: steps listed          */
    int   n_lines;                      /**< lines in use                 */
    log_fig_line_t line[LOG_FIG_LINES]; /**< each line                    */
} log_fig_table_t;

/**
 * @brief The table of @p n runs: the matched range, then the kind's
 *        figures in their order, each line whose figure at least one run
 *        gives.  An AUTOMATIC TEST lists a heading and its figures a step,
 *        the first run's steps first and then the steps only the others
 *        hold, a step being its `test` and its set voltage.
 * @param runs  The runs; run 1 is the reference.
 * @param n     How many, 1 to LOG_FIG_FILES.
 * @param out   Takes the table.
 * @return false for no run, more than LOG_FIG_FILES, a NULL run or runs
 *         of two kinds.
 */
bool log_fig_table(const log_fig_run_t *const *runs, int n,
                   log_fig_table_t *out);

/**
 * @brief A figure's value as the table writes it: `0.182A`, `212ms`.
 * @param id   The figure.
 * @param v    The value.
 * @param out  Takes the text.
 * @param n    Its size, bytes.
 * @return the text's length.
 */
size_t log_fig_format(log_fig_id_t id, float v, char *out, size_t n);

/**
 * @brief A figure's difference to the reference as the table writes it:
 *        `-31%` for a figure compared in %, `-48ms` for another.
 * @param id   The figure.
 * @param v    The value.
 * @param ref  The reference's value.
 * @param out  Takes the text; "" for a heading and for a % of a
 *             reference of 0.
 * @param n    Its size, bytes.
 * @return the text's length.
 */
size_t log_fig_format_diff(log_fig_id_t id, float v, float ref, char *out,
                           size_t n);

#ifdef __cplusplus
}
#endif
