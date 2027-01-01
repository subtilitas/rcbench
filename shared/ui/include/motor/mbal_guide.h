/**
 * @file
 * @brief MOTOR & ESC > BALANCE's step line: the one action that comes next
 *        in a balance, derived from the node's reading and the runs, and
 *        the key it names.
 *
 * mbg_derive() is pure: the same reading, runs and solver status give the
 * same step.  mbg_text() writes the step in the operator's language.  The
 * order, first that holds:
 *
 * 1. Every run taken: the correction, or why there is none and CLEAR;
 *    runs an unbind kept keep it.
 * 2. Balance node OFF or no node bound: BALANCE NODE, which opens the
 *    node's entry on WIRELESS, and what to do there.
 * 3. A run averaging: hold the throttle.
 * 4. Bound, no fresh report: the node's cell and its reach.
 * 5. The first run not taken: failed, why and its key again; two runs on
 *    reports without the index, 4 RUNS; nothing taken and no revolution,
 *    step 1 (blades, rotor, the motor at one throttle); else that run's
 *    key, step 2 to 5.
 *
 * Used by motor_balance.c and the host suite's test_mbal_guide.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "nb_core.h"
#include "vibe_solve.h"
#include "vibe_three.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the step line asks for. */
typedef enum {
    MBG_NO_NODE = 0, /**< Balance node OFF or none bound: bind one */
    MBG_NO_REPORT,   /**< bound, no fresh report: cell and reach */
    MBG_SETUP,       /**< step 1: blades, rotor, the motor at one throttle */
    MBG_NEED_INDEX,  /**< two runs on reports without the index: 4 RUNS */
    MBG_TAKE,        /**< the next run: its key */
    MBG_TAKING,      /**< a run averages: hold the throttle */
    MBG_RETRY,       /**< a run failed: why, and its key again */
    MBG_DONE,        /**< every run taken: the correction */
    MBG_NOTHING,     /**< three runs below the target: nothing to add */
    MBG_REDO,        /**< every run taken, no correction: CLEAR, again */
    MBG_COUNT        /**< the number of kinds */
} mbg_kind_t;

/** @brief One step. */
typedef struct {
    uint8_t kind; /**< mbg_kind_t */
    uint8_t step; /**< 1 to 5 for MBG_SETUP, MBG_TAKE and MBG_TAKING; 0 */
    int16_t slot; /**< the run it names, -1 none */
    uint8_t why;  /**< MBG_RETRY: nb_fail_t; MBG_DONE, MBG_NOTHING,
                       MBG_REDO: the solver's status, 0xFF unsolved */
    int16_t key;  /**< the key to press next (mbal_key_t), -1 none */
} mbg_step_t;

/** @brief why when every run is taken and the runs have no solution. */
#define MBG_UNSOLVED 0xFFu

/**
 * @brief The step that comes next.
 * @param r      The node's reading (node_balance_live()); NULL reads as
 *               no node.
 * @param s      The runs (node_balance_session()); NULL reads as no node.
 * @param solved Whether the runs have a solution: node_balance_result()
 *               for two and four runs, node_balance_result3() for three.
 * @param status Its status: vibe_solve_status_t, or vibe_three_status_t
 *               for three runs.
 * @return The step.
 */
mbg_step_t mbg_derive(const nb_reading_t *r, const nb_session_t *s,
                      bool solved, uint8_t status);

/** @brief Why a run has not the first run's rpm, and what helps. */
typedef enum {
    MBG_RPM_PLAIN = 0, /**< no limit in force: the throttle as for the first */
    MBG_RPM_SHORT,     /**< under it, the throttle short of the limit */
    MBG_RPM_PACK,      /**< under it with the throttle at the limit: the pack
                            gives less than it did */
    MBG_RPM_OVER,      /**< over it: less throttle */
} mbg_rpm_t;

/** @brief What mbg_text() needs beyond the step. */
typedef struct {
    uint8_t               method;  /**< nb_method_t */
    int                   rotor;   /**< balance_rotor_t */
    int                   blades;  /**< 2 to 12 */
    float                 trial_g; /**< the trial mass or the strip, g */
    uint8_t               taken;   /**< MBG_TAKING: reports averaged */
    bool                  limit;   /**< the first run's throttle is the limit
                                        of the others (rpm_limit.h) */
    uint8_t               rpm;     /**< MBG_RETRY for the rpm: mbg_rpm_t */
    const vibe_solution_t *sol;    /**< MBG_DONE, two and four runs */
    const vibe_three_t    *three;  /**< MBG_DONE, three runs */
} mbg_fmt_t;

/**
 * @brief The step in the operator's language, e.g.
 *        "3 STOP, TAPE 0.50g ON BLADE 1, SAME THROTTLE, PRESS TRIAL 0°";
 *        with the limit in force THROTTLE TO LIMIT in place of SAME
 *        THROTTLE.
 * @param st  The step.
 * @param f   The rest; NULL writes "".
 * @param out The text.
 * @param n   Its size.
 * @return out.
 */
const char *mbg_text(const mbg_step_t *st, const mbg_fmt_t *f, char *out,
                     size_t n);

/**
 * @brief The label of run @p slot's key: BASELINE, TRIAL 0° to 240°, or
 *        BARE, STRIP ON A and STRIP ON B with three runs.
 * @param method nb_method_t.
 * @param slot   0 to 3.
 * @param out    The label.
 * @param n      Its size.
 * @return out.
 */
const char *mbg_slot_label(uint8_t method, int slot, char *out, size_t n);

#ifdef __cplusplus
}
#endif
