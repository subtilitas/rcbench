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

#include "servo_limrun.h"
#include "servo_rudder_auto.h"
#include "servo_run.h"
#include "servo_start_seq.h"
#include "srvn_test_run.h"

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
 *         are taken only then.
 *  @return true while SAFE with no ARM on its way */
bool svs_bench_safe(void);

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
    bool no_node;     /**< and it is that the node is not there: the
                           meter, the node's own, waits on it too    */
    bool waits;       /**< the ARM row, SAFE, while another reason
                           refuses the hold: the row shows a dash,
                           not START ARMS                            */
} svs_gate_row_t;
/** @brief Why the target's programming port gives no servo pulse:
 *         servo_run_port_refusal() of the port the tester drives.  The age of
 *         the IOmcu counts for a configuration (servo_run.h) alone: SERVO's
 *         own page names the outputs an older one drives.
 *  @return the text; NULL for none, and for a servo node's port */
const char *svs_port_refusal(void);
/**
 * @brief The text of row @p row: its first one that refuses the hold, else
 *        its first one the hold fixes, so an amber text never hides a red
 *        one.  None while the run is under way.
 * @param kind the run  @param row the row  @param out receives it
 */
void svs_gate_row(servo_run_kind_t kind, int row, svs_gate_row_t *out);
/** @brief The first reason that refuses @p kind's hold and belongs to no row
 *         of its card: RUDDER AUTO's targets inside the tolerance.
 *  @param kind the run  @return its text; NULL for none */
const char *svs_gate_loose(servo_run_kind_t kind);
/** @brief Whether the INA3221 reads the servo's rail now: it is the meter,
 *         its last window holds a voltage, and nothing says it went silent
 *         (lim_meter_why()).
 *  @return true when the INA3221 reads the servo's rail now */
bool svs_rail_read(void);
/** @brief Whether @p kind's run is under way.  @param kind the run
 *  @return true then; for TEST the bench's own run */
bool svs_run_going(servo_run_kind_t kind);

/** @brief The meter's channel looked at: a change of it, by the target or in
 *         SETUP > SENSORS, starts SERVO_METER_SET_MS.  Called before a
 *         configuration changes the target, and by lim_meter_why(). */
void lim_meter_note(void);
/** @brief Whether @p why is lim_meter_why()'s text of a channel that is being
 *         set.  @param why a gate text, or NULL
 *  @return true when @p why is lim_meter_why()'s text of a channel that is
 *          being set */
bool lim_meter_settles(const char *why);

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
 * @param st receives RDY_WARN without a reading of the rail
 */
void svs_row_supply_value(char *b, size_t n, uint8_t *st);
/**
 * @brief The rail's voltage as the INA3221's last window read it.
 * @param b where it goes  @param n its size
 * @param st receives RDY_WARN where the meter does not read the rail now:
 *        `NO READING`, and what feeds it may be live
 */
void svs_row_rail_text(char *b, size_t n, uint8_t *st);
/**
 * @brief The ARM row's value where it is met: the bench as it is.  A run
 *        under way goes SAFE for each session of the programmer.
 * @param b where it goes  @param n its size
 * @param st receives RDY_LIVE while ARMED
 */
void svs_row_arm_value(char *b, size_t n, uint8_t *st);
/**
 * @brief An amber row's value: START ARMS, or the holds here and on the node
 *        where its card asks too (srn_card_here()), ARMING, START SWITCHES IT
 *        ON, and with SET A on the supply row.
 * @param b where it goes  @param n its size
 * @param arm the ARM row  @param supply the supply row
 */
void svs_row_amber_value(char *b, size_t n, bool arm, bool supply);
/**
 * @brief Whether the supply row takes a tap: its caps leave out the run's
 *        5.0V, or it shows SET A and is neither red nor waiting on PORT.
 * @param st the row's state  @param why its text
 * @return true when the supply row takes a tap
 */
bool svs_row_supply_fix(uint8_t st, const char *why);

/* --- the settings lent, servo_run_lend.c ------------------------------------ */

/** @brief The settings a configuration lends. */
typedef struct {
    setting_id_t id[SETTINGS_LEND_MAX];   /**< the settings   */
    float        v[SETTINGS_LEND_MAX];    /**< their values   */
    unsigned     n;                       /**< how many       */
} svs_run_lends_t;

/**
 * @brief The settings @p c lends, PORT PWM left out: the start's steps lend
 *        it (svs_run_port_pwm()).
 * @param c the configuration, checked
 * @param l receives them
 */
void svs_run_lends_of(const servo_run_cfg_t *c, svs_run_lends_t *l);

/* --- the asks, servo_run_ask.c --------------------------------------------- */

/** @brief The family a run of @p c connects as first.
 *  @param c the configuration  @return servo_limrun_family_t */
uint8_t svs_run_family_first(const servo_run_cfg_t *c);
/** @brief What a run of @p c asks, and the families it tries.
 *  @param c the configuration; NULL for a run without one
 *  @param a receives it */
void svs_run_asks(const servo_run_cfg_t *c, servo_ask_cfg_t *a);
/** @brief RUDDER AUTO's answer, acted on now.  @param kind the ask
 *  @param go_on false ends the run  @return whether it was waiting */
bool rauto_answer(servo_ask_kind_t kind, bool go_on);
/** @brief LIMIT RUN's, as rauto_answer().  @param kind the ask
 *  @param go_on false ends the run  @return whether it was waiting */
bool lim_answer(servo_ask_kind_t kind, bool go_on);
/** @brief A person's answer for an end near the center, with what it asks
 *         done (servo_limrun_answer_end()).
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI
 *  @param write_held true from a completed 2s hold alone
 *  @return whether that side was waiting */
bool lim_answer_end(uint8_t side, bool write_held);
/** @brief The completed 2s hold that goes on after a last answer without one
 *         (servo_limrun_go()).  @return whether the run waited for it */
bool lim_go_on(void);

/* --- the servo as the run left it, servo_limit_seam.c ---------------------- */

/** @brief The programmer goes over to family @p fam where a run tries the
 *         next one: the one before it ends, the next begins.
 *  @param had the family begun; becomes the run's  @param fam the run's now */
void lim_seam_turn(uint8_t *had, uint8_t fam);
/** @brief Whether the programmer of family @p fam holds the port: an idle
 *         session that lost it shows no error of its own.  True on a servo
 *         node port, whose guard watches the session.
 *  @param fam servo_limrun_family_t  @return true while it does */
bool lim_seam_holds(uint8_t fam);
/** @brief The warning before a LIMIT RUN that reads the family: PULSE MIN
 *         and MAX leave out the pulses of a family it tries after the
 *         first, and a servo of it ends the run after its read.  No refusal:
 *         the servo may be of the first.  servo_run_ask.c.
 *  @return the text, valid until the next call; NULL for none */
const char *svs_run_warn_family(void);
/** @brief Whether the servo has power, for a run that ended well,
 *         servo_run_power.c.
 *  @param end_ms when it ended, ms, on test_now()'s clock
 *  @param col receives the line's colour; NULL for none
 *  @return the line, in the language shown */
const char *svs_run_power(uint32_t end_ms, ui_color_id_t *col);
/** @brief Whether that line says ON: a bolt goes before it.
 *  @param end_ms when the run ended, ms, on test_now()'s clock
 *  @return true while the servo has power and no OFF is on its way */
bool svs_run_powered(uint32_t end_ms);

/** @brief Whether the comparison's ask of LIMIT RUN or RUDDER AUTO waits, or
 *         LIMIT RUN's on an end near the center, servo_run_ask.c.  @return true while it does */
bool svs_asks_servo(void);
/** @brief A run starts: no servo is read yet, whether or not it reads
 *         one. */
void lim_seam_fresh(void);
/** @brief The servo the last run started read, or read back, last.
 *  @param out receives it; its values not known after a write no read-back
 *         answered */
void lim_seam_ident(servo_ident_t *out);

/* --- the result, servo_run_result.c ---------------------------------------- */

/** @brief The code of an end servo_test_abort_t names.
 *  @param why it  @param by_person a STOP was pressed, not raised
 *  @return the code */
servo_run_code_t svs_code_abort(servo_test_abort_t why, bool by_person);
/** @brief The code of LIMIT RUN's reason.
 *  @param why it  @param test its servo_test_abort_t
 *  @param by_person as svs_code_abort()  @return the code */
servo_run_code_t svs_code_limit(servo_limrun_why_t why,
                                servo_test_abort_t test, bool by_person);
/** @brief An ended LIMIT RUN's reason after the error behind it,
 *         servo_run_error.c: `ERROR LIMIT` for a STOP that no person
 *         pressed.  After nr_done(), which judges the engine's own reason.
 *  @param r the run */
void svs_error_limit(servo_limrun_t *r);
/** @brief RUDDER AUTO's, as svs_error_limit().  @param r the run */
void svs_error_rauto(servo_rauto_t *r);
/** @brief A run takes the bench or a node's port: its first STOP or error is
 *         noted from here on (servo_screen_error_from()'s @c began). */
void svs_error_begin(void);
/** @brief What ended the start's steps, for the failure's line: the error's
 *         site, what of the bench or the node it was, else STOP.
 *  @return the text */
const char *svs_error_cause(void);
/** @brief Whether the steps' failure on show names an error's site.
 *  @return true when the steps' failure on show names an error's site */
bool svs_error_start(void);

/** @brief The code of RUDDER AUTO's reason.
 *  @param why it  @param test its servo_test_abort_t
 *  @param by_person as svs_code_abort()  @return the code */
servo_run_code_t svs_code_rauto(servo_rauto_why_t why,
                                servo_test_abort_t test, bool by_person);
/** @brief The code of SERVO NODE > TEST's end.
 *  @param end it  @param by_person as svs_code_abort()
 *  @return the code */
servo_run_code_t svs_code_node(snt_end_t end, bool by_person);
/** @brief The code of a start that came to no run.
 *  @param q the start's steps  @param stop what ended them where they were
 *         stopped  @param by_person as svs_code_abort()
 *  @return the code */
servo_run_code_t svs_code_start(const servo_seq_t *q, servo_test_abort_t stop,
                                bool by_person);
/**
 * @brief The result of a run that went: verdict, reason, code, values, servo
 *        and files.
 * @param kind the run  @param node_test it is TEST on a servo node port
 * @param by_person its STOP was pressed  @param o receives it, cleared
 */
void svs_result_fill(servo_run_kind_t kind, bool node_test, bool by_person,
                     servo_run_result_t *o);

/* --- a node port set up and given back, servo_run_node.c ------------------- */

/** @brief A run's hold is complete.  On a node port: its number, port and set
 *         points for the node's grant, while the node takes one.  They are the
 *         configuration's; for LIMIT RUN and RUDDER AUTO of a SERVO screen its
 *         target's and the set point the person left, and there is no grant
 *         where srn_card_here(). */
void srn_go_begin(void);
/** @brief Whether the hold on a SERVO screen's READY card is not the only one:
 *         the run on the node port shown asks the node's RUN card.  So it does
 *         without RCNODE_SF_RUN_FREE, with the node ARMED or another of its
 *         ports on, or with a set point not read or not 5.0V: a grant would be
 *         refused there and end the run.
 *  @return true then; false for TEST, a bench port and a configuration. */
bool srn_card_here(void);
/** @brief The run goes on, or it is over and its grant with it.
 *  @param on it goes on */
void srn_go_follow(bool on);
/** @brief A step of the run, whichever: its word to the node. */
void srn_go_word(void);

/** @brief Why the port cannot be set up for @p c now.
 *  @param c the configuration, with node_prep  @return the line; NULL when it
 *         can */
const char *srn_refusal(const servo_run_cfg_t *c);
/** @brief The hold is complete: the preparation goes.
 *  @param c the configuration  @return NULL when it goes, else why not */
const char *srn_begin(const servo_run_cfg_t *c);
/** @brief The run is over or none comes: SAFE, everything off, the way back.
 *  @param stopped a STOP or the caller ended it before the run */
void srn_end(bool stopped);
/** @brief Every frame. */
void srn_service(void);
/** @brief Whether the way there goes.  @return true before READY */
bool srn_preparing(void);
/** @brief Whether the run may start.  @return true at READY */
bool srn_ready(void);
/** @brief Whether anything of it is under way.
 *  @return true when anything of it is under way */
bool srn_working(void);
/** @brief Why SERVO's own TEST, LIMIT RUN and RUDDER AUTO wait: a batch's port
 *         is on its way back.  @return the line; NULL when none is */
const char *srn_busy_why(void);
/** @brief Whether the last end was read off.
 *  @return true when the last end was read off */
bool srn_proven(void);
/** @brief Why the last preparation ended.  @return the line; NULL for a run
 *         that had its turn */
const char *srn_failure(void);
/** @brief The code of that end.  @param by_person a person pressed STOP
 *  @return a servo_run_code_t */
servo_run_code_t srn_code(bool by_person);
/** @brief Rails and ports that did not come on, counted: an error each.
 *  @return the count */
uint32_t srn_errors(void);
/** @brief The step by name.  @param b where it goes  @param n its size */
void srn_phase(char *b, size_t n);
/** @brief Whether the preparation mends what @p why names.
 *  @param why a gate text
 *  @return true when the preparation mends what @p why names */
bool srn_mends(const char *why);
/** @brief Whether the node's link, its stream and its IOmcu are there.
 *  @return true when the node's link, its stream and its IOmcu are there */
bool srn_streams(void);
/** @brief A hold starts on a node's port: what the node reads now is none of
 *         srn_halt()'s. */
void srn_halt_hold(void);
/** @brief What stopped the node there since the hold, where the panel's own
 *         stop did not: its STOP, PANEL LOST or an error, short as it may be.
 *  @return SERVO_RUN_C_NODE_STOP, _NODE_ERROR or _NONE */
servo_run_code_t srn_halt(void);
/** @brief What of the node cuts a row between two of its ports.
 *  @return srn_halt()'s, SERVO_RUN_C_NODE_LOST without its link, on a new one or without
 *          its IOmcu, else 0 */
servo_run_code_t srn_row_cut(void);
/** @brief The band's line of an error srn_errors() counted, once.
 *  @param buf where it goes  @param n its size  @return false for none */
bool srn_alert(char *buf, size_t n);
/** @brief TEST's reason of a servo node port, as test_check() gave it last.
 *  @return the line's place */
const char *test_node_line(void);

/* --- the interface, servo_run.c ------------------------------------------- */

/** @brief The configuration in force.
 *  @return it; NULL without one, and once it is released */
const servo_run_cfg_t *svs_run_cfg(void);

/** @brief The screen's reset(): no configuration, the settings their own. */
void svs_run_reset(void);
/** @brief A SERVO screen is entered: a configuration in force is released,
 *         and the function shown is the screen's from here on. */
void svs_run_entered(void);
/** @brief Whether a released configuration's values are still in force: no
 *         ARM until they are back.
 *  @return true when a released configuration's values are still in force */
bool svs_run_giving(void);
/** @brief The engine took the start: the result from here on is its. */
void svs_run_went(void);
/** @brief Whether CENTER goes from port to port of a servo node: one card on
 *         the node covers it.
 *  @return true when CENTER goes from port to port of a servo node */
bool svs_row_on_node(void);
/** @brief The panel's STOP: the hold noted counts no more, and a
 *         configuration's TEST on a servo node port ends. */
void svs_run_stopped(void);
/** @brief The hold is complete: the bench as it stands now is what the start
 *         went on. */
void svs_watch_hold(void);
/** @brief What went since the hold.  @param node the servo node, its stream
 *         and its IOmcu count too
 *  @return SERVO_RUN_C_LINK, _NODE_LOST or _FAULT; SERVO_RUN_C_NONE */
servo_run_code_t svs_watch_code(bool node);
/** @brief The hold on SERVO NODE > TEST's own START is complete and its run
 *         began: svs_watch_hold() for svs_watch_tab(). */
void svs_watch_tab_hold(void);
/** @brief Each frame, and before each of that run's steps: a link lost or a
 *         fault since its hold ends it until its rail and ports are on. */
void svs_watch_tab(void);
/** @brief Whether a person pressed an OFF (off_press.h) since the run under
 *         way started, or, in a batch, since the run before it: its next
 *         CONNECT or ON would switch the output on again.  SERVO NODE >
 *         TEST's run is ended here, as by its STOP TEST.
 *  @param waits a node port is being set up for a run
 *  @return SERVO_RUN_C_SUPPLY_OFF, once for each, for a run that is to end by
 *          it; SERVO_RUN_C_NONE */
servo_run_code_t svs_watch_off(bool waits);
/** @brief Whether the INA3221 is the meter and its last window is older than
 *         120ms.
 *  @return true when the INA3221 is the meter and its last window is older
 *          than 120ms */
bool svs_watch_silent(void);
/** @brief Whether TEST on a node port has not switched its rail and ports on
 *         yet.
 *  @return true when TEST on a node port has not switched its rail and ports
 *          on yet */
bool svs_watch_test_starts(void);
/** @brief That end, or SERVO_RUN_C_METER_STALE, as an engine's.
 *  @param code the end  @return the abort */
servo_test_abort_t svs_watch_abort(servo_run_code_t code);
/** @brief And as SERVO NODE > TEST's.  @param code the end
 *  @return an snt_end_t */
snt_end_t svs_watch_test_end(servo_run_code_t code);
/** @brief The bench under a start and CENTER's row, before each frame's steps
 *         and in each frame: a link lost or a fault since the hold ends them,
 *         every output off. */
void svs_run_watch(void);
/* --- LOAD RUN in LIMIT RUN's shell (servo_run_load.c) --------------------- */

/** @brief Why a configuration's LOAD RUN is none.
 *  @param c the configuration, its target and its profile found good
 *  @return SERVO_RUN_CFG_OK for one the run takes and without one */
servo_run_cfg_err_t svs_cfg_load_why(const servo_run_cfg_t *c);
/** @brief What the run in force takes of a LOAD RUN.
 *  @param c receives it; unchanged for another run */
void svs_run_load_cfg(servo_limrun_cfg_t *c);

/* --- FINE CENTER in LIMIT RUN's shell (servo_run_fine.c) ------------------ */

/** @brief It is FINE CENTER, one of the two lim_center_only() is.
 *  @return true for FINE CENTER */
bool lim_fine(void);
/** @brief CENTER and FINE CENTER: a write of the servo on this port was
 *         interrupted, and its record is neither restored nor discarded.  The
 *         port is the run's own, the bench's or a servo node's.
 *  @return why it does not start; NULL for none */
const char *lim_journal_why(void);
/** @brief FINE CENTER on a supply that the bench does not switch.
 *  @return why it cannot start; NULL */
const char *lim_fine_supply_why(void);
/** @brief FINE CENTER: how old the last pulse is that the IOmcu took; 0 on a
 *         servo node's port, whose pulse rio_pulse.h watches.
 *  @return it, ms */
uint32_t lim_fine_ack_age(void);
/** @brief FINE CENTER: the programmer's step ended.
 *  @param r the run  @param ok well */
void lim_fine_poll(servo_limrun_t *r, bool ok);
/** @brief FINE CENTER's write.  @param r the run  @param dus NEUTRAL, 0.1us
 *  @return false for one refused before it went out */
bool lim_fine_write(servo_limrun_t *r, uint16_t dus);
/** @brief The run is over: FINE CENTER's record of the old center. */
void lim_fine_ended(void);
/** @brief A person's ask of FINE CENTER, and what it asks done.
 *  @param ask it  @return whether it was taken */
bool lim_fine_do(servo_fine_ask_t ask);

/* --- the frames ------------------------------------------------------------ */

/** @brief A configuration's supply and HV SERVO.  @param c the configuration
 *  @return SERVO_RUN_CFG_OK or the reason */
servo_run_cfg_err_t svs_cfg_supply_why(const servo_run_cfg_t *c);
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
