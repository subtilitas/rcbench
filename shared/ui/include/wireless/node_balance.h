/**
 * @file
 * @brief The balance node's readings on the panel: the texts of the
 *        BALANCE screen and the MOTOR & ESC BALANCE tab, and the panel's
 *        one instance of the session in nb_core.h, with its solution and
 *        the state of each CSV (comma-separated values) row on the card.
 *
 * nb_core.h holds the pure part: the reading of a report, the quality
 * word's order, the captures, the solution and the CSV row.  This file
 * adds what needs the panel: the quality word's text in the operator's
 * language (ui_text.h), the shown magnitude, angle and rpm, the trial mass
 * from SET_BAL_TRIAL (settings.h) and the instance for the UI task.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "bal_ctl.h"
#include "nb_core.h"
#include "rcnode.h"
#include "rpm_limit.h"
#include "vibe_solve.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Where the last CSV row of a solution is. */
typedef enum {
    NB_CSV_NONE = 0, /**< no row taken for the solution shown */
    NB_CSV_WAITING,  /**< taken, the card task has not answered */
    NB_CSV_WRITTEN,  /**< written and synced to the card */
    NB_CSV_FAILED,   /**< not written: no card, a full queue or an error */
} nb_csv_t;

/**
 * @brief The word's text in the operator's language.
 * @param q The word.
 * @return The text; "--" for NB_Q_NONE and out of range.
 */
const char *nb_quality_text(nb_quality_t q);

/**
 * @brief The magnitude as shown: "0.42g", "412 counts", "--" when stale or
 *        without a counted revolution.
 * @param r The reading.  @param out The text.  @param n Its size.
 * @return out.
 */
const char *nb_fmt_mag(const nb_reading_t *r, char *out, size_t n);

/**
 * @brief The angle as shown: "265°", "--" when stale or without phase.
 * @param r The reading.  @param out The text.  @param n Its size.
 * @return out.
 */
const char *nb_fmt_deg(const nb_reading_t *r, char *out, size_t n);

/**
 * @brief The rpm as shown: "8000rpm", "--" when stale or 0.
 * @param r The reading.  @param out The text.  @param n Its size.
 * @return out.
 */
const char *nb_fmt_rpm(const nb_reading_t *r, char *out, size_t n);

/* ------------------------------------------- the panel's one instance */

/** @brief What the captures belong to: a change in any member but a
 *         reconnect of the same node clears them. */
typedef struct {
    bool        on;     /**< BALANCE NODE ON */
    const char *addr;   /**< the bound node's address, "" or NULL none */
    uint32_t    boots;  /**< the node's restarts found (bal_view_t) */
    int         blades; /**< the rotor's blades */
    int         rotor;  /**< propeller or ducted fan */
} nb_context_t;

/**
 * @brief The captures' context, each frame before node_balance_feed():
 *        the captures, and with them the solution and its CSV row, clear
 *        when the node is switched OFF or ON, another node is bound, the
 *        node restarted, or BLADES or the rotor change.  An unbind keeps
 *        them until a node other than the last one is bound; a dropped
 *        link and a reconnect of the same node keep them.  The first call
 *        after node_balance_reset() only records.  When BLADES or the
 *        rotor empty runs that were taken, the band says so
 *        (MB_CLEARED_BLADES, MB_CLEARED_ROTOR).
 * @param c The context; NULL is ignored.
 */
void node_balance_context(const nb_context_t *c);

/**
 * @brief The node's state for the screens, each frame from the panel.
 * @param present Whether the node is on and bound: false shows the model.
 * @param r       The last report while the link is up, NULL otherwise: a
 *                dropped link shows "--" (NB_LIVE_STALE).
 * @param age_ms  Its age, ms.
 */
void node_balance_feed(bool present, const rcnode_bal_report_t *r,
                       uint32_t age_ms);

/**
 * @brief The throttle the bench sends now, each frame before the touch and
 *        before node_balance_feed() (nb_output()).
 * @param out 0.01%; 0 while the bench drives no motor.
 */
void node_balance_output(uint16_t out);

/**
 * @brief The BASELINE run that stands, for the limit of the runs after it
 *        (rpm_limit.h), each frame after node_balance_feed().
 * @param out Receives it; seq 0 with none.
 */
void node_balance_reference(rpm_limit_ref_t *out);

/** @brief The reading the screens show. @return Never NULL. */
const nb_reading_t *node_balance_live(void);

/**
 * @brief Whether the readings are the node's: Balance node ON and a node
 *        bound, whether or not its link is up now.
 *
 * False only while the screens show the model and SIMULATED: the BALANCE
 * screen, MOTOR & ESC > BALANCE and the overview's BALANCE tile all take
 * this word.
 *
 * @return true when the node is the configured source.
 */
bool node_balance_source(void);

/** @brief The captures. @return Never NULL. */
nb_session_t *node_balance_session(void);

/**
 * @brief Moves whenever the reading or the captures change: a screen
 *        repaints on it.
 * @return The revision.
 */
uint32_t node_balance_rev(void);

/**
 * @brief Moves when the solution, its trial mass or its CSV row's state
 *        change, or a capture does: the result's part of a screen
 *        repaints on it.
 * @return The revision.
 */
uint32_t node_balance_result_rev(void);

/**
 * @brief The solution of the captures and its trial mass, solved again
 *        when SET_BAL_TRIAL differs from the trial mass it was solved
 *        with: a result never pairs with an older trial mass.
 * @param out     Receives the solution, may be NULL.
 * @param trial_g Receives its trial mass, may be NULL.
 * @return false while the captures are not ready, and for three runs.
 */
bool node_balance_result(vibe_solution_t *out, float *trial_g);

/**
 * @brief Three runs' solution and the strip's mass (SET_BAL_TRIAL), solved
 *        again as node_balance_result() is.
 * @param out     Receives the solution, may be NULL.
 * @param strip_g Receives the strip's mass, may be NULL.
 * @return false while the captures are not ready or the method is not
 *         three runs.
 */
bool node_balance_result3(vibe_three_t *out, float *strip_g);

/**
 * @brief The CSV row of a solution not yet taken, once; a solution solved
 *        again for a new trial mass gives a new row.  A row taken waits
 *        (NB_CSV_WAITING) under node_balance_csv_seq() for
 *        node_balance_csv_done().
 * @param blades The rotor's blades.
 * @param out    The row.
 * @param n      Its size.
 * @return The length, 0 for none.
 */
size_t node_balance_take_csv(int blades, char *out, size_t n);

/** @brief The number of the last row taken. @return It, 0 before any. */
uint32_t node_balance_csv_seq(void);

/**
 * @brief The card's answer for a row: written or not.  An answer for a
 *        row older than the last taken is ignored.
 * @param seq The row's node_balance_csv_seq().
 * @param ok  Whether it was written and synced.
 */
void node_balance_csv_done(uint32_t seq, bool ok);

/** @brief Where the shown solution's row is. @return The state. */
nb_csv_t node_balance_csv_state(void);

/** @brief Back to power-up: no node, two runs, nothing taken. */
void node_balance_reset(void);

#ifdef __cplusplus
}
#endif
