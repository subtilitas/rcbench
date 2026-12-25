/**
 * @file
 * @brief What a batch says of the plane: the summary a person reads after it,
 *        left against right, out of the batch's rows alone.
 *
 * A row (plane_sum_row_t) is a pair of surfaces, left and right, or one
 * surface or servo that has no counterpart.  Its figures (plane_fig_t) are
 * those of the batch's kind of run:
 *
 * | Run         | Figures                                              |
 * | ----------- | ---------------------------------------------------- |
 * | RUDDER AUTO | the throw up, the throw down, 0.1°                   |
 * | LIMIT RUN   | the end up, the end down, us; without the direction of a side the ends toward 1000us and 2000us |
 * | TEST        | the longest travel, ms; holding and highest current, mA |
 *
 * One thing only is out of tolerance: a throw further from the angle asked
 * for than the TOLERANCE of its group, both as they were in the run.  A
 * difference between left and right has no verdict: two sides within the
 * tolerance can differ by twice of it.
 *
 * A difference (plane_diff_t) is given only for figures that were taken the
 * same way:
 *
 *  - throws about the hinge line are not held against throws about NODE AXIS,
 *    nor either against those of a file of format 1, which does not say;
 *  - ends are held up against up, as their distance from PULSE CENTER, since
 *    the servos of two wings are often mounted mirrored: 1000us is up on one
 *    side and down on the other;
 *  - currents of the bench are the rail's, with every servo plugged in at
 *    rest beside the one that runs.  The rest measured before the run is
 *    subtracted from them; with a rest over PLANE_SUM_REST_MA, or none
 *    measured, they are shown as they were and not compared.  A servo node measures each port by itself:
 *    nothing is subtracted there;
 *  - TESTs at two voltages are not compared.
 *
 * What counts is the last finished run of a position.  Figures of goals set
 * anew since, and of a servo that is no longer there, are marked and count
 * for nothing.  A position that has another servo now is open, and so is one
 * that had none.
 *
 * Pure C, no heap; the caller holds everything.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "plane.h"
#include "plane_batch_file.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rest current up to which currents are compared, mA: chosen, not
 *         measured. */
#define PLANE_SUM_REST_MA 200u
/** @brief Figures of a side at most. */
#define PLANE_SUM_FIGS 3u

/** @brief Whether a side's row counts. */
typedef enum {
    PLANE_MARK_NONE = 0,    /**< it does                                 */
    PLANE_MARK_NO_SERVO,    /**< the position had no servo               */
    PLANE_MARK_OLD_GOALS,   /**< the group's goals were set anew since:
                                 the position is open                    */
    PLANE_MARK_OTHER_SERVO, /**< the position has another servo now, or
                                 none                                    */
} plane_mark_t;

/** @brief What a side's currents are. */
typedef enum {
    PLANE_AMPS_RAIL = 0,    /**< the rail's, its rest not measured       */
    PLANE_AMPS_ABOVE,       /**< the rail's above its rest               */
    PLANE_AMPS_BUSY,        /**< the rail's as it was, its rest over
                                 PLANE_SUM_REST_MA                       */
    PLANE_AMPS_PORT,        /**< the port's own, on a servo node         */
} plane_amps_t;

/** @brief Why there is no difference. */
typedef enum {
    PLANE_CMP_OK = 0,       /**< there is one                            */
    PLANE_CMP_ALONE,        /**< the row has no two sides that count     */
    PLANE_CMP_NONE,         /**< a side has no such figure               */
    PLANE_CMP_AXIS,         /**< one side about the hinge line, the other
                                 about NODE AXIS                         */
    PLANE_CMP_ABOUT,        /**< of one side it is not known which       */
    PLANE_CMP_WAY,          /**< the direction of a side is not known    */
    PLANE_CMP_REST,         /**< a side's rest is high or not measured, or
                                 one side's current is the rail's and the
                                 other's its port's                      */
    PLANE_CMP_SUPPLY,       /**< two voltages                            */
} plane_cmp_t;

/** @brief A figure of a side. */
typedef struct {
    bool    known;          /**< it was measured                         */
    bool    out;            /**< a throw out of its tolerance            */
    int32_t v;              /**< 0.1°, us, ms or mA                      */
} plane_fig_t;

/** @brief A difference, left against right. */
typedef struct {
    uint8_t why;            /**< a plane_cmp_t                           */
    int32_t v;              /**< its size, 0.1°, us, ms or mA            */
} plane_diff_t;

/** @brief A side of a row. */
typedef struct {
    plane_key_t key;        /**< the position; PLANE_K_NONE for none     */
    uint8_t     state;      /**< a plane_state_t                         */
    uint8_t     mark;       /**< a plane_mark_t                          */
    uint8_t     amps;       /**< a plane_amps_t                          */
    bool        axis;       /**< its throws are about NODE AXIS          */
    bool        unsure;     /**< it is not known what they are about     */
    bool        by_pulse;   /**< its ends are toward 1000us and 2000us: up
                                 and down are not known                  */
    plane_fig_t fig[PLANE_SUM_FIGS]; /**< see the file's head            */
} plane_sum_side_t;

/** @brief A row. */
typedef struct {
    plane_sum_side_t side[2]; /**< left and right; a single one is [0]   */
    plane_diff_t diff[PLANE_SUM_FIGS]; /**< by figure                    */
} plane_sum_row_t;

/** @brief What to do next. */
typedef enum {
    PLANE_NEXT_NOTHING = 0, /**< every position has its result           */
    PLANE_NEXT_RESTORE,     /**< a servo holds the values of a run that
                                 failed after a write                    */
    PLANE_NEXT_FAILED,      /**< a position failed                       */
    PLANE_NEXT_OPEN,        /**< a position is open                      */
    PLANE_NEXT_BINDS,       /**< a search found an end that binds        */
    PLANE_NEXT_SKIPPED,     /**< a position was skipped                  */
} plane_next_t;

/** @brief The summary. */
typedef struct {
    uint8_t  run;           /**< a plane_run_t                           */
    uint8_t  figs;          /**< figures of a side                       */
    uint8_t  rows;          /**< entries in @c row                       */
    uint8_t  total;         /**< positions that count                    */
    uint8_t  count[PLANE_STATE_COUNT]; /**< of them by plane_state_t     */
    uint8_t  apart;         /**< servos the run does not take: RUDDER AUTO
                                 without a hinge                         */
    bool     changed;       /**< the plane is not the batch's any more    */
    uint8_t  next;          /**< a plane_next_t                          */
    plane_key_t next_key;   /**< whose it is; PLANE_K_NONE for nothing   */
    plane_sum_row_t row[PLANE_SHOWN_MAX]; /**< in the plane's order      */
} plane_sum_t;

/**
 * @brief Make the summary of a batch.
 * @param s    Receives it.
 * @param d    The batch.
 * @param then The plane as the batch has it (plane_batch_then()).
 * @param now  The plane as it is, for its last batch: goals and servos
 *             changed since are marked.  NULL for an older one, whose rows
 *             stand as they were.
 */
void plane_sum_make(plane_sum_t *s, const plane_batch_data_t *d,
                    const plane_t *then, const plane_t *now);

#ifdef __cplusplus
}
#endif
