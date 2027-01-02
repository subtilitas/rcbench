/**
 * @file
 * @brief The balance node's session in pure C: a report turned into a
 *        reading and its quality word, the captures of a balance, the
 *        correction shared/vibe solves from them and the CSV
 *        (comma-separated values) row of each solution.
 *
 * No SDK (software development kit), no screen, no settings and no texts:
 * the file needs rcnode.h (the report) and vibe_solve.h (the solver) only.
 * node_balance.h adds the panel's texts and its one instance on top.
 *
 * A report is fresh for NB_STALE_MS (1000ms, 4 report periods) after it
 * came; an older one, or none, reads NB_LIVE_STALE and never shows its old
 * value.  The quality word follows the report's RCNODE_BF_* flags in a
 * fixed order: the sensor's DC level, a clipped sample, an rpm out of
 * range, a lost index, no revolution counted, too few revolutions for the
 * quality, no index (magnitude only), then the quality percentage: GOOD
 * from 90%, FAIR from 70%, else POOR.
 *
 * A capture averages the next NB_CAP_REPORTS fresh reports after TAKE,
 * 2s at 250ms, as a vector (the two-run method needs the phase) and as a
 * magnitude (the four-run method needs only it).  It fails on a gap of
 * NB_STALE_MS, on a report the demodulator marks unusable (the sensor's
 * DC level out, a clipped sample, an rpm out of range, a lost or refused
 * index edge, a mode or blade count changed, no counted revolution), a
 * report without the index in the two-run method, or an rpm more than
 * NB_RPM_DRIFT_PCT from the capture's first report.  A trial whose mean
 * rpm lies more than NB_RPM_DRIFT_PCT from the baseline's fails too, when
 * it ends or when the baseline is taken again: shared/vibe solves runs of
 * one rpm only.  The baseline also fails once the throttle the bench sends
 * (nb_output()) lies more than NB_OUT_MOVE from where TAKE found it, and
 * keeps the one it ended at: the limit of the trials (nb_reference(),
 * rpm_limit.h).  The two-run method takes the baseline and the trial mass
 * in line with blade 1 (0°); the four-run method the baseline and the
 * trial mass at 0°, 120° and 240°; the three-run method (two blades, no
 * index) the bare rotor, a strip on blade A and the same strip on blade
 * B, its runs held to NB_RPM_DRIFT3_PCT of the bare run's rpm, each with
 * the standard error of its mean for vibe_three_solve().  Angles count against the direction of
 * rotation from the index mark, as shared/vibe's do.
 *
 * Every function is pure: the state lives in the caller's nb_session_t.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rcnode.h"
#include "vibe_solve.h"
#include "vibe_three.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Captures. @{ */
#define NB_SLOTS         4u    /**< the four-run method's runs */
#define NB_CAP_REPORTS   8u    /**< reports a capture averages: 2s at 250ms */
#define NB_RPM_DRIFT_PCT 5u    /**< the most a capture's rpm may move, % */
#define NB_RPM_DRIFT3_PCT 2u   /**< three runs: the most a run's mean rpm may lie from the bare run's, % */
#define NB_TARGET_G    0.03f   /**< three runs: a bare rotor at or under this 1x, g, needs no correction */
#define NB_OUT_MOVE   100u     /**< the most the throttle sent may move in the baseline, 0.01%: 1 point */
#define NB_CSV_MAX     200u    /**< a CSV row with its newline and NUL */
#define NB_STALE_MS   1000u    /**< a report this old is stale: 4 periods */
/** @} */

/** @brief What the readings show. */
typedef enum {
    NB_LIVE_SIMULATED = 0, /**< node OFF or none bound: the screen's model */
    NB_LIVE_STALE,         /**< on and bound, no fresh report: "--" */
    NB_LIVE_FRESH,         /**< a report within NB_STALE_MS */
} nb_live_t;

/** @brief The quality word, in the order it is chosen. */
typedef enum {
    NB_Q_NONE = 0,    /**< no fresh report: "--" */
    NB_Q_SENSOR,      /**< RCNODE_BF_DC_OK clear: the sensor's DC level is out */
    NB_Q_CLIPPED,     /**< RCNODE_BF_CLIPPED */
    NB_Q_RPM_RANGE,   /**< RCNODE_BF_RPM_RANGE */
    NB_Q_INDEX_LOST,  /**< RCNODE_BF_INDEX_LOST */
    NB_Q_RPM_NEEDED,  /**< RCNODE_BF_AMBIG: two peaks are each other's harmonic; the rpm is needed */
    NB_Q_NO_INDEX,    /**< no revolution counted in no-index mode */
    NB_Q_NO_REV,      /**< RCNODE_BF_VALID clear */
    NB_Q_SETTLING,    /**< RCNODE_BF_QUALITY clear */
    NB_Q_NO_PHASE,    /**< RCNODE_BF_NO_INDEX: magnitudes, no angle */
    NB_Q_GOOD,        /**< quality 90% or more */
    NB_Q_FAIR,        /**< 70% to 89% */
    NB_Q_POOR,        /**< under 70% */
    NB_Q_COUNT        /**< the number of words */
} nb_quality_t;

/** @brief One report as the screen shows it. */
typedef struct {
    uint8_t  live;     /**< nb_live_t */
    uint8_t  word;     /**< nb_quality_t */
    bool     counts;   /**< magnitudes in ADC counts, not g (RCNODE_BF_COUNTS) */
    bool     valid;    /**< mag holds: a revolution counted (RCNODE_BF_VALID) */
    bool     phase;    /**< deg holds: a counted revolution against the index */
    float    mag;      /**< the 1x magnitude, g, or counts with counts */
    float    deg;      /**< the 1x phase, 0 to below 360° */
    uint16_t rpm;      /**< 0 when no revolution was counted */
    uint8_t  quality;  /**< %, 0 to 100 */
} nb_reading_t;

/** @brief The balance methods. */
typedef enum {
    NB_TWO_RUNS = 0, /**< baseline, trial at 0°: needs the index */
    NB_FOUR_RUNS,    /**< baseline, trial at 0°, 120°, 240°: magnitudes */
    NB_THREE_RUNS,   /**< two blades: bare, a strip on blade A, the same
                          strip on blade B: magnitudes (vibe_three.h) */
    NB_METHOD_COUNT  /**< the number of methods */
} nb_method_t;

/** @brief A capture's state. */
typedef enum {
    NB_CAP_EMPTY = 0, /**< not taken */
    NB_CAP_TAKING,    /**< averaging */
    NB_CAP_DONE,      /**< averaged */
    NB_CAP_FAILED,    /**< ended early: fail says why */
} nb_cap_state_t;

/** @brief Why a capture failed. */
typedef enum {
    NB_FAIL_NONE = 0, /**< it did not */
    NB_FAIL_STALE,    /**< no report for NB_STALE_MS, or the node went */
    NB_FAIL_NO_REV,   /**< a report without a counted revolution */
    NB_FAIL_NO_PHASE, /**< two runs: a report without the index */
    NB_FAIL_RPM,      /**< the rpm moved more than NB_RPM_DRIFT_PCT, or in
                           the baseline the throttle more than NB_OUT_MOVE */
    NB_FAIL_RPM_BASE, /**< a trial's mean rpm more than NB_RPM_DRIFT_PCT
                           from the baseline's */
    NB_FAIL_SENSOR,   /**< RCNODE_BF_DC_OK clear: the sensor's DC level is
                           out, a sensor missing or a wiring fault */
    NB_FAIL_CLIPPED,  /**< RCNODE_BF_CLIPPED: an ADC sample at an end */
    NB_FAIL_RPM_RANGE,/**< RCNODE_BF_RPM_RANGE: the rpm written gives a
                           revolution out of range */
    NB_FAIL_INDEX,    /**< RCNODE_BF_INDEX_LOST or RCNODE_BF_EDGE_DROPPED:
                           revolutions without or with a refused edge */
    NB_FAIL_RPM_NEEDED,/**< RCNODE_BF_AMBIG: two peaks are each other's
                           harmonic and no rpm was written */
    NB_FAIL_RESTART,  /**< RCNODE_BF_RESTARTED: the mode or the blade
                           count changed in the report */
    NB_FAIL_COUNT     /**< the number of reasons */
} nb_fail_t;

/** @brief What TAKE got. */
typedef enum {
    NB_TAKE_STARTED = 0, /**< the capture runs */
    NB_TAKE_NO_DATA,     /**< refused: no fresh report */
    NB_TAKE_BUSY,        /**< refused: another capture runs */
    NB_TAKE_SLOT,        /**< refused: no such run in this method */
} nb_take_t;

/** @brief One capture. */
typedef struct {
    uint8_t      state;   /**< nb_cap_state_t */
    uint8_t      fail;    /**< nb_fail_t */
    uint8_t      n;       /**< reports averaged so far */
    bool         counts;  /**< its magnitudes are ADC counts */
    uint16_t     rpm0;    /**< its first report's rpm */
    float        sx;      /**< the sum of mag cos(deg) */
    float        sy;      /**< the sum of mag sin(deg) */
    float        smag;    /**< the sum of the magnitudes */
    float        mag0;    /**< its first report's magnitude */
    float        sdev;    /**< the sum of magnitude - mag0 */
    float        sdev2;   /**< the sum of (magnitude - mag0)^2: the spread
                               without the cancellation of raw squares */
    float        srpm;    /**< the sum of the rpm */
    vibe_polar_t vec;     /**< done: the mean vector */
    float        mag;     /**< done: the mean magnitude */
    float        mag_se;  /**< done: its standard error, the spread of the
                               reports over the root of their count */
    float        rpm;     /**< done: the mean rpm */
    uint16_t     out0;    /**< the throttle sent as it began, 0.01% */
    uint16_t     out;     /**< done: the throttle sent as it ended, 0.01% */
} nb_cap_t;

/** @brief The captures of one balance. */
typedef struct {
    uint8_t  method;          /**< nb_method_t */
    nb_cap_t cap[NB_SLOTS];   /**< 0 the baseline, 1 to 3 the trials */
    int8_t   taking;          /**< the capture that runs, -1 none */
    bool     have_last;       /**< last_seq and last_t hold a report */
    uint8_t  last_seq;        /**< the last report seen */
    uint32_t last_t;          /**< its t_node */
    uint32_t rev;             /**< counts every change */
    uint16_t out;             /**< the throttle sent now, 0.01%; 0 none */
    uint32_t base_seq;        /**< the baselines that ended DONE, counted */
} nb_session_t;

/**
 * @brief A report as the screen shows it.
 * @param present Whether the node is on and bound: false shows the
 *                screen's model (NB_LIVE_SIMULATED).
 * @param r       The last report while the link is up, NULL otherwise.
 * @param age_ms  Its age, ms.
 * @param out     Receives the reading.
 */
void nb_read(bool present, const rcnode_bal_report_t *r, uint32_t age_ms,
             nb_reading_t *out);

/** @brief Clear: two runs, nothing taken. @param s NULL does nothing. */
void nb_init(nb_session_t *s);

/**
 * @brief Another method: every capture cleared.
 * @param s The session.  @param m nb_method_t; another value is ignored.
 */
void nb_set_method(nb_session_t *s, uint8_t m);

/**
 * @brief The runs a method takes.
 * @param m nb_method_t.
 * @return 2, 3 or 4; 0 for another value.
 */
uint8_t nb_slots(uint8_t m);

/**
 * @brief TAKE for run @p slot: it averages the next fresh reports.  A run
 *        taken again starts over.
 * @param s     The session.
 * @param slot  The run, below nb_slots().
 * @param fresh Whether the reading is NB_LIVE_FRESH now.
 * @return What it got.
 */
nb_take_t nb_take(nb_session_t *s, uint8_t slot, bool fresh);

/**
 * @brief Every capture cleared, the method kept.
 * @param s The session.
 */
void nb_clear(nb_session_t *s);

/**
 * @brief The node's state, each frame: a running capture takes each new
 *        report (a seq or a t_node not seen) and fails on a stale one.
 * @param s       The session.
 * @param present Whether the node is on and bound.
 * @param r       The last report while the link is up, NULL otherwise.
 * @param age_ms  Its age, ms.
 */
void nb_feed(nb_session_t *s, bool present, const rcnode_bal_report_t *r,
             uint32_t age_ms);

/**
 * @brief The throttle the bench sends now, each frame before nb_feed() and
 *        before a TAKE of the frame.
 * @param s   The session.
 * @param out 0.01%; 0 while the bench drives no motor.
 */
void nb_output(nb_session_t *s, uint16_t out);

/**
 * @brief The baseline that stands, for the limit of the trials.
 * @param s        The session.
 * @param throttle Receives the throttle sent as it ended, 0.01%.
 * @param rpm      Receives its mean rpm.
 * @return Its number, from 1; 0 with no baseline DONE, both values 0 then.
 */
uint32_t nb_reference(const nb_session_t *s, uint16_t *throttle,
                      uint16_t *rpm);

/**
 * @brief Whether every run of the method is DONE, every trial within
 *        NB_RPM_DRIFT_PCT of the baseline's mean rpm (NB_RPM_DRIFT3_PCT
 *        for three runs).
 * @param s The session.
 * @return true when nb_solve() has its input.
 */
bool nb_ready(const nb_session_t *s);

/**
 * @brief The correction of the captures through shared/vibe.
 * @param s       The session.
 * @param trial_g The trial mass, g.
 * @param out     Receives the solution.
 * @return false, out untouched, until nb_ready(), and for three runs.
 */
bool nb_solve(const nb_session_t *s, float trial_g, vibe_solution_t *out);

/**
 * @brief Three runs solved through vibe_three_solve(): the bare run, the
 *        strip on blade A, the strip on blade B, each with its standard
 *        error; NB_TARGET_G as the target (none when the magnitudes are
 *        ADC counts).
 * @param s       The session, NB_THREE_RUNS.
 * @param strip_g The strip's mass, g.
 * @param out     Receives the solution.
 * @return false, out untouched, until nb_ready() or in another method.
 */
bool nb_solve3(const nb_session_t *s, float strip_g, vibe_three_t *out);

/**
 * @brief The two blades an angle falls between, numbered from 1 at the
 *        index mark in the sense the angles count.
 * @param angle  The angle, degrees from the index mark, 0 to below 360.
 * @param blades The rotor's blades; below 1 counts as 1.
 * @param lo     Receives the blade before the angle.
 * @param hi     Receives the blade after it.
 */
void nb_nearest_blades(float angle, int blades, int *lo, int *hi);

/**
 * @brief The CSV header line, with its newline.
 * @return The line.
 */
const char *nb_csv_header(void);

/**
 * @brief One CSV row of a solved balance, with its newline.
 *
 * Its cells: method, trial mass, each run's magnitude, angle and rpm, the
 * unit, the status, the correction's mass and angle, the blade count and the
 * two blades it falls between, then the throttle sent in each run, %.
 *
 * @param s       The session, nb_ready().
 * @param trial_g The trial mass, g.
 * @param sol     Its solution.
 * @param blades  The rotor's blades.
 * @param out     The row.
 * @param n       Its size, NB_CSV_MAX.
 * @return The length; 0 when it does not fit or the session is not ready.
 */
size_t nb_csv_row(const nb_session_t *s, float trial_g,
                  const vibe_solution_t *sol, int blades, char *out,
                  size_t n);

/**
 * @brief One CSV row of three runs, in the columns of nb_csv_header():
 *        method "three", the strip's mass, the unit, each run's magnitude
 *        and rpm (no angles), the status (OK, BELOW_TARGET, WEAK,
 *        INCONSISTENT, BAD_INPUT), the correction's mass, where_deg 0 for
 *        blade A and 180 for blade B, blades 2, and the blade (1 for A, 2
 *        for B) in both blade columns.
 * @param s       The session, NB_THREE_RUNS and nb_ready().
 * @param strip_g The strip's mass, g.
 * @param sol     Its solution.
 * @param out     The row.
 * @param n       Its size, NB_CSV_MAX.
 * @return The length; 0 when it does not fit or the session is not ready.
 */
size_t nb_csv_row3(const nb_session_t *s, float strip_g,
                   const vibe_three_t *sol, char *out, size_t n);

#ifdef __cplusplus
}
#endif
