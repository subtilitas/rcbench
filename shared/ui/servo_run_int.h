/**
 * @file
 * @brief The private side of servo_run.h: the one gate in front of the
 *        three runs' starts (servo_run_gate.c), what each run gives it, and
 *        what the SERVO screen tells the interface (servo_run.c).
 *
 * A run's gate is a list of checks in a fixed order, each a part of what a
 * start asks of the bench, and the row of the READY card each text belongs
 * to.  The files servo_rudder_auto_ready.c, servo_limit_ready.c and
 * servo_test_ready.c hold the checks; the walks over them are here once, so
 * the hold, the card and servo_run_blocked() cannot differ.
 *
 * The calls go by the kind through a switch and no table of pointers:
 * tools/stack_check.py follows them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_run.h"

#ifdef __cplusplus
extern "C" {
#endif

/* --- what each run gives ------------------------------------------------- */

/** @brief RUDDER AUTO's checks.  @return how many */
int rauto_checks(void);
/** @brief RUDDER AUTO's check @p k.  @param k from 0
 *  @return why a run cannot start on its account; NULL when it is met */
const char *rauto_check(int k);
/** @brief LIMIT RUN's checks.  @return how many */
int lim_checks(void);
/** @brief LIMIT RUN's check @p k.  @param k from 0
 *  @return as rauto_check() */
const char *lim_check(int k);
/** @brief TEST's checks.  @return how many */
int test_checks(void);
/** @brief TEST's check @p k.  @param k from 0
 *  @return as rauto_check() */
const char *test_check(int k);
/** @brief Whether TEST's hold fixes @p why itself: NOT ARMED, and on a SAFE
 *         bench a port's PORT PWM off or its pulse waiting for SAFE.
 *  @param why a gate text  @return true for amber */
bool test_seq_fixes(const char *why);

/** @brief RUDDER AUTO's hold completed: the start's steps begin. */
void rauto_begin(void);
/**
 * @brief The reason of RUDDER AUTO's ended run in the language showing:
 *        SURFACE BINDS AT with its angle, or the reason's entry.
 * @param b where it goes  @param n its size
 */
void rauto_why_text(char *b, size_t n);

/* --- the gate, servo_run_gate.c ------------------------------------------- */

/** @brief The bench is SAFE and nothing arms it: the steps a hold switches
 *         are taken only then.  @return true then */
bool svs_bench_safe(void);
/** @brief The PD mini answers with its output on.  @return true then */
bool svs_pd_output_on(void);

/** @brief The first check of @p kind that is not met, in its order.
 *  @param kind the run  @return its text; NULL when every one is met */
const char *svs_gate_first(servo_run_kind_t kind);
/**
 * @brief The first reason that refuses @p kind's hold: a servo node target
 *        this screen does not drive or an output the receiver feeds
 *        (servo_arm_refusal(); not for TEST on a servo node port, whose run
 *        is the node's own), then the checks less those the hold fixes.
 * @param kind the run
 * @param row  receives its row on the READY card; may be NULL
 * @return its text; NULL when the hold may begin
 */
const char *svs_gate_hold(servo_run_kind_t kind, int *row);
/** @brief What the gate says of one row of the READY card. */
typedef struct {
    const char *why;  /**< the row's text; NULL when it is met       */
    bool amber;       /**< the hold fixes it, or the steps' supply
                           still raises the rail                     */
    bool port_bad;    /**< the PORT row has a text: the rows that
                           wait on it mean nothing yet               */
} svs_gate_row_t;
/**
 * @brief The text of row @p row: its first one that refuses the hold, else
 *        its first one the hold fixes, so an amber text never hides a red
 *        one.  None while the run is under way.
 * @param kind the run  @param row the row  @param out receives it
 */
void svs_gate_row(servo_run_kind_t kind, int row, svs_gate_row_t *out);
/** @brief Whether @p kind's run is under way.  @param kind the run
 *  @return true then; for TEST the bench's own run */
bool svs_run_going(servo_run_kind_t kind);

/* The rows LIMIT RUN and RUDDER AUTO share. */
/** @brief The supply row's label: PROG 5V on the carrier's port, PD MINI
 *         where it feeds the servo, the node's rail, SUPPLY otherwise.
 *  @return the label */
const char *svs_row_supply_label(void);
/**
 * @brief The supply row's value where it is met: the run's 5.0V where the
 *        bench sets the supply, the rail as read else, SET A after it where
 *        the PD mini feeds the servo.
 * @param b where it goes  @param n its size
 * @param st receives RDY_LIVE while the output is on
 * @param none the value without a reading of the rail
 */
void svs_row_supply_value(char *b, size_t n, uint8_t *st, const char *none);
/**
 * @brief The rail's voltage as the INA3221's last window read it.
 * @param b where it goes  @param n its size
 * @param none the text without one
 */
void svs_row_rail_text(char *b, size_t n, const char *none);
/**
 * @brief The ARM row's value where it is met: the bench as it is.  A run
 *        under way goes SAFE for each session of the programmer.
 * @param b where it goes  @param n its size
 * @param st receives RDY_LIVE while ARMED
 */
void svs_row_arm_value(char *b, size_t n, uint8_t *st);
/**
 * @brief An amber row's value: START ARMS, ARMING, START SWITCHES IT ON,
 *        and with SET A on the supply row.
 * @param b where it goes  @param n its size
 * @param arm the ARM row  @param supply the supply row
 */
void svs_row_amber_value(char *b, size_t n, bool arm, bool supply);
/**
 * @brief Whether the supply row takes a tap: its caps leave out the run's
 *        5.0V, or it shows SET A and is neither red nor waiting on PORT.
 * @param st the row's state  @param why its text
 * @return true then
 */
bool svs_row_supply_fix(uint8_t st, const char *why);

/* --- the interface, servo_run.c ------------------------------------------- */

/** @brief The screen's reset(): no configuration, the settings their own. */
void svs_run_reset(void);
/** @brief A SERVO screen is entered: a configuration in force is released,
 *         and the function shown is the screen's from here on. */
void svs_run_entered(void);
/** @brief Whether a released configuration's values are still in force: no
 *         ARM until they are back.  @return true then */
bool svs_run_giving(void);
/** @brief The engine took the start: the result from here on is its. */
void svs_run_went(void);
/** @brief The panel's STOP: the hold noted counts no more, and a
 *         configuration's TEST on a servo node port ends. */
void svs_run_stopped(void);
/** @brief Every frame, whichever screen is up: a configuration nobody steps
 *         is released, and a released one gives its values back once
 *         nothing of the run is left. */
void svs_run_service(void);
/** @brief The steps switch PORT PWM on: saved as OUTPUTS' switch saves it,
 *         or lent under a configuration. */
void svs_run_port_pwm(void);

#ifdef __cplusplus
}
#endif
