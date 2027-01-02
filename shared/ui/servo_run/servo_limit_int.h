/**
 * @file
 * @brief LIMIT RUN as the other files of SERVO call it, with the parts it
 * shares with RUDDER AUTO and TEST: the run, its left card, the
 * programmer a run's session goes to, the servo's originals, the runs'
 * 5.0V and SET A, and a run on a port of the servo node.
 *
 * Each part names the file that holds it.  Nothing here reads the screen's
 * state.  What the runs' own files call of each other is in
 * servo_run_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ui_text.h"   /* before servo_run.h: ui_theme.h names UI_TEXT too */

#include "gfx.h"
#include "servo_ask.h"
#include "servo_limrun.h"
#include "servo_orig.h"
#include "servo_run.h"
#include "servo_source.h"
#include "servo_str.h"
#include "servo_test.h"
#include "touch_types.h"
#include "ui_setlist.h"
#include "ui_widgets.h"

/* --- servo_limit_panel.c and servo_limit_ready.c: LIMIT RUN -------------- */

/** @brief The limit run, for reading.  @return the run, to read */
const servo_limrun_t *svs_lim(void);
/** @brief Whether the run goes on.  @return true while it does */
bool svs_lim_running(void);
/** @brief The next line of the run's outbox.  @param text receives it
 *  @return the kind waiting, SERVO_TEST_OUT_NONE for none */
servo_test_out_t lim_outbox_peek(const char **text);
/** @brief The line last peeked has been taken. */
void lim_outbox_pop(void);
/** @brief A reading of the angle source.  @param e it */
void lim_feed_encoder(const servo_test_enc_t *e);
/** @brief The supply's reading.  @param r it */
void lim_feed_supply(const servo_test_reading_t *r);
/** @brief A window of the run's meter, the bench's or the node port's.
 *  @param w the window */
void lim_feed_window(const servo_test_win_t *w);

/* LIMIT RUN's state is static in servo_limit_panel.c: what the others read
 * of it and hand to it. */
/** @brief The screen's start: no run, both modes off, no hold. */
void lim_reset(void);
/** @brief No run's end to show: a run of another kind used it. */
void lim_run_clear(void);
/** @brief What the card shows is noted as seen (lim_signature()). */
void lim_looked(void);
/** @brief LIMIT RUN's mode, for the session.  @return true for SEARCH+PROG */
bool lim_mode_prog(void);
/** @brief SERVO PULSES, for the session.  @return true for 1000-2000 */
bool lim_mode_pulses(void);
/** @brief Both modes set.  @param prog SEARCH+PROG
 *  @param pulses SERVO PULSES at 1000-2000 */
void lim_modes_set(bool prog, bool pulses);
/** @brief The ended run's LEAVE is on its way.  @return true while it is */
bool lim_leaving(void);
/** @brief The programmer's run ends once the LEAVE has.
 *  @return true while it is owed */
bool lim_end_owed(void);
/** @brief SAFE waits for the ended run's last command to be taken.
 *  @return true while it is owed */
bool lim_safe_owed(void);
/** @brief Why the last START was refused.  @return the line, or NULL */
const char *lim_note(void);

/** @brief What a run drives, as its start read it: the card words it in the
 *         language of the moment (servo_target_line(), nr_port_line()), the
 *         report in the run's (servo_limrun_cfg_t's output). */
typedef struct {
    uint8_t  node;       /**< k on node port S<k>, else 0             */
    uint8_t  target;     /**< 0 the outputs, 1 + n programming port n */
    uint8_t  gpio;       /**< that port's GPIO, or SERVO_SCREEN_NO_PIN */
    bool     pwm;        /**< that port renders its pulse             */
    bool     known;      /**< a binding was read                      */
    uint64_t pins;       /**< the surface GPIOs, bit n = GPIO n       */
    uint8_t  proto;      /**< the protocol they are bound as          */
} lim_out_t;
/** @brief What the last run drives or drove.
 *  @return the output driven, to read */
const lim_out_t *lim_out(void);

/** @brief A finger is on ARM + START and its hold stands.
 *  @return true while the finger is down */
bool lim_hold_is_down(void);
/** @brief A press, or a part of a hold.  @return true for either */
bool lim_hold_begun(void);
/** @brief The hold, for ui_action_hold() alone.
 *  @return the hold, with its fill and flash */
ui_hold_t *lim_hold(void);
/** @brief The hold and its press are dropped. */
void lim_hold_drop(void);
/** @brief The moves and the release of the hold's press.
 *  @param evt the event  @param up it is the release
 *  @return false when no hold stands: a tap, whose release acts */
bool lim_hold_rest(const touch_event_t *evt, bool up);
/** @brief The hold's frame: it fires the start.  @param dt_s the frame, s */
void lim_hold_step(float dt_s);
/** @brief The flash of the hold that fired.  @param dt_s the frame, s */
void lim_hold_flash(float dt_s);

/**
 * @brief Why the programming is not offered, or NULL.
 *
 * @return the line; NULL when it is offered
 */
const char *lim_prog_why(void);
/**
 * @brief Why a run on the programming port writes nothing to the servo,
 *        neither SEARCH+PROG nor SERVO PULSES: without a PD mini the run
 *        cannot switch the servo off and on, and a written value acts only
 *        after that.
 * @return the line that says so, or NULL where the run may write
 */
const char *lim_write_why(void);
/**
 * @brief Why the target's pulse is off: a programmer session holding the
 *        port, PORT PWM off, or PORT PWM on and the pulse waiting.  A pulse
 *        comes on only on a bench at rest (servo_link_prog_service()); the
 *        carrier's panel asks for it only with the PROG 5V on, so a PROG
 *        5V switched on while ARMED leaves it off until a DISARM.
 * @return OUT_PORT_HELD's line while a programmer holds the port;
 *         with PORT PWM on, SERVO_STR_START_PROG_5V's while the carrier's
 *         PROG 5V box is off, else SV_LIM_PWM_SAFE's; with PORT PWM off,
 *         SV_LIM_PWM_OFF_ARMED's while ARMED (TARGET is locked), else
 *         SV_LIM_PWM_OFF's: TARGET opens the OUTPUTS entry that switches it
 */
const char *lim_pwm_why(void);
/**
 * @brief The run drives the rbmod carrier's programming port, fed from the
 *        PROG 5V box: a PD mini on the servo rails is not its supply, and
 *        the run neither asks nor watches it.
 * @return true on the carrier with a port as the drive's target
 */
bool lim_fixed_supply(void);
/**
 * @brief Why a limit run cannot start now, before any hold: the first of
 *        the gate's checks that is not met (servo_limit_ready.c).
 * @return the text; NULL when every check is met
 */
const char *lim_blocked(void);
/**
 * @brief Why the INA3221 is not the meter a run may start on.
 * @return the line, or NULL
 */
const char *lim_meter_why(void);
/**
 * @brief A PD mini feeds the servo a run reads: one answers, and the port
 *        is not the rbmod carrier's.
 * @return true when a PD mini feeds it
 */
bool lim_pd_feeds(void);
/** @brief Whether a PD mini answers.  @return true when a PD mini answers */
bool lim_pd_answers(void);
/**
 * @brief Ends a limit run now and does what that asks, the output off and the
 *         servo let go, before whatever ended it acts.
 *
 * @param why why the run ends
 */
void lim_end_now(servo_test_abort_t why);
/** @brief Begins a limit run once ARM + START's hold completed. */
void lim_begin(void);
/** @brief Whether the servo node waits for a 2s hold on its own screen before
 *         the run's pulse: its grant ends after 30000ms in SAFE, which the
 *         question on an end near the center can outlast.
 *  @return true when the servo node waits for a 2s hold on its own screen
 *          before the run's pulse */
bool lim_node_asks(void);
/** @brief Runs the limit run for one frame.
 *  @param dt_s The time since the last one, s. */
void lim_tick(float dt_s);
/** @brief Follows the LEAVE of an ended run, whichever screen is up. */
void lim_leave_follow(void);

/**
 * @brief Ends the run when the meter it reads changed under it.
 *
 * @param id the meter in force
 * @param changes the change count it was decided at
 */
void lim_meter_follow(servo_source_id_t id, uint32_t changes);
/**
 * @brief A DOWN on LIMIT RUN's ARM + START: STOP RUN and a sequence under
 *        way stop on it, else the hold begins where no row refuses it.
 * @param evt the DOWN
 * @return whether it landed on the hold
 */
bool lim_hold_down(const touch_event_t *evt);
/**
 * @brief What the left card shows of the run, as one number.
 *
 * @return the number
 */
uint32_t lim_signature(void);

/** @brief The configuration in force (servo_run.h) is a center run: the limit
 *         run brings the servo to PULSE CENTER and reads nothing first; FINE
 *         CENTER is one too.  @return true for a center run */
bool lim_center_only(void);
/** @brief The configuration in force reads no angle: a center run, or a LOAD
 *         RUN.  @return true for one of these */
bool lim_no_angle(void);

/* --- servo_limit_card.c: LIMIT RUN's left card and hold ------------------ */

/** @brief LIMIT RUN's left card whole.  @param c the canvas */
void lim_render(gfx_canvas_t *c);
/** @brief ARM + START, the step under way, or STOP RUN in the footer.
 *  @param c the canvas */
void lim_draw_hold(gfx_canvas_t *c);
/** @brief LOW END and HIGH END together.  @return their rectangle */
gfx_rect_t lim_ends_rect(void);
/** @brief The state lines' place: eight rows of 24px.
 *  @return its rectangle */
gfx_rect_t lim_lines_rect(void);

/* --- servo_limit_seam.c: the programmer a run's sessions go to ----------- */

/**
 * @brief The family a run started now takes on the screen in front: RUDDER
 *        AUTO's own SERVO (SET_RAUTO_FAMILY) on RUDDER AUTO, LIMIT RUN's
 *        (SET_LIMIT_FAMILY) elsewhere.  servo_pick.c.
 * @return servo_limrun_family_t
 */
uint8_t lim_family(void);
/** @brief The family of the run under way or last run, else lim_family().
 *  @return servo_limrun_family_t */
uint8_t lim_family_now(void);
/* Each lim_seam_*() call names the family of the run it serves
 * (servo_limrun_family_t): KST/CHASERVO goes to kst_panel.h's run seam,
 * either Hitec one to hitec_panel_run.h's. */
/** @brief The programmer can take a run's CONNECT.
 *  @param fam the family
 *  @return true when its port is in PWM with nothing under way */
bool lim_seam_ready(uint8_t fam);
/** @brief A run with a read begins on its family's programmer.
 *  @param fam the family */
void lim_seam_begin(uint8_t fam);
/** @brief CONNECT on the run's programmer, its session's supply @p mv and
 *         @p ma whether or not a PD mini feeds the servo.
 *  @param fam the family
 *  @param mv the programming voltage, mV: SERVO_LIMRUN_SUPPLY_MV
 *  @param ma the current limit, mA
 *  @param probe another family is tried when no servo answers this one
 *         (servo_limrun_probes(), servo_rauto_probes())
 *  @return true when it started */
bool lim_seam_connect(uint8_t fam, uint16_t mv, uint16_t ma, bool probe);
/** @brief Why a programmer CONNECT of a run gets no supply: the rbmod
 *         carrier's input under 13.5V, or on a node port the node's rail
 *         outside 4.90 to 5.10V (nr_rail_5v_why()) and never the local
 *         input.  @return the line, NULL */
const char *lim_seam_supply_why(void);

/** @brief The two travel values, in the family's units.
 *  @param fam the family
 *  @param v LEFT and RIGHT
 *  @return true when the write started */
bool lim_seam_write(uint8_t fam, const uint16_t v[2]);
/** @brief KST's PULSE LOWER and PULSE UPPER, 0.1us.
 *  @param fam the family
 *  @param p the two pulses
 *  @return true when the write started; false for a Hitec family */
bool lim_seam_pulses(uint8_t fam, const uint16_t p[2]);
/** @brief FINE CENTER's write: KST's NEUTRAL, its record first.
 *  @param dus NEUTRAL, 0.1us
 *  @return true when the write started */
bool lim_seam_center(uint16_t dus);
/** @brief The three pulses the KST servo holds, by a read that stands.
 *  @param dus receives NEUTRAL, PULSE LOWER and PULSE UPPER, 0.1us
 *  @return false where they are not known, after a cut write too */
bool lim_seam_center_now(uint16_t dus[3]);
/** @brief LEAVE on the run's programmer.
 *  @param fam the family
 *  @return true when it started */
bool lim_seam_leave(uint8_t fam);
/** @brief The run's programmer is still leaving.
 *  @param fam the family
 *  @return true while its LEAVE runs */
bool lim_seam_leaving(uint8_t fam);
/** @brief The step under way, polled.
 *  @param fam the family
 *  @param ok receives whether it ended well
 *  @return true once it has ended, false while none runs or it runs */
bool lim_seam_poll(uint8_t fam, bool *ok);
/** @brief The CONNECT found no servo answering.
 *  @param fam the family
 *  @return true for none */
bool lim_seam_no_servo(uint8_t fam);
/** @brief The servo the programmer holds, as the limit run takes it:
 *         travel values, the hard rules' range, and the pulses (a Hitec
 *         servo the family's model, its DIRECTION CCW as REVERSION).
 *  @param fam the family
 *  @param sv receives it
 *  @return sv->ok: for a Hitec family, a servo of its series */
bool lim_seam_servo(uint8_t fam, servo_limrun_servo_t *sv);
/** @brief A run is over: the record of the values before it stays or closes
 *         (servo_orig_end()).
 *  @param passed it passed
 *  @param open its RESTORE is offered
 *  @param side the side each end register limits, -1 not known
 *  @param left what they hold now */
void lim_seam_result(bool passed, bool open, const int8_t side[2],
                     const uint16_t left[2]);
/** @brief The model and the serial number the Hitec servo read tells: the
 *         model's name, a D series one not known by name its number; the serial
 *         number of a classic one.
 *  @param id receives both; as it was without a servo */
void lim_seam_hitec_ident(servo_ident_t *id);

/** @brief The two values the last run found in the servo, before its first
 *         write.  @param value receives them  @return false for a run that
 *         read none */
bool lim_seam_found(uint16_t value[2]);
/** @brief The values the last run that read a servo left in it, without its
 *         pulses.  @param out receives them, on false for none */
void lim_seam_held(servo_run_held_t *out);
/** @brief A KST servo's end pulses before and now into @p h.
 *  @param h       receives them
 *  @param changed the run changed them
 *  @param was     NEUTRAL, PULSE LOWER, PULSE UPPER before, 0.1us
 *  @param now     and now */
void svs_held_pulses(servo_run_held_t *h, bool changed, const uint16_t was[3],
                     const uint16_t now[3]);
/** @brief The run's backup file.
 *  @param fam the family
 *  @return its name, "" for none */
const char *lim_seam_backup(uint8_t fam);
/** @brief The file that holds the servo as a run found it, for a run that
 *         ended with a write on its way: the run's backup, or with none
 *         handed over yet the session's own file saved before that write.
 *  @param fam the family
 *  @return its name, "" or NULL for none */
const char *lim_seam_backup_kept(uint8_t fam);
/** @brief The run is over on its programmer.
 *  @param fam the family */
void lim_seam_end(uint8_t fam);
/** @brief A programmer page open and not holding its port closes as a run
 *         starts. */
void lim_seam_close_pages(void);

/* --- servo_orig_keep.c: the servo's originals, for the runs ------------- */

/** @brief A run begins: what it reads first is a servo not read before. */
void servo_orig_keep_begin(void);
/** @brief The run's first read of its servo: sv->base, base_side and record
 *         from the servo's own record, wide from those it fits.
 *  @param fam the run's family
 *  @param sv receives them
 *  @return false where the programmer holds no servo */
bool servo_orig_keep_first(uint8_t fam, servo_limrun_servo_t *sv);
/** @brief The run is about to write: the servo's record in the memory that a
 *         restart leaves, then the write.
 *  @param fam the run's family
 *  @param v the two values: the ends, or PULSE LOWER and UPPER in 0.1us
 *  @param pulses which of the two
 *  @return false: nothing is to be written */
bool servo_orig_keep_write(uint8_t fam, const uint16_t v[2], bool pulses);
/** @brief The same for FINE CENTER's write of a KST servo's NEUTRAL.
 *  @param dus NEUTRAL, 0.1us
 *  @return false without a servo read; the write is refused then */
bool servo_orig_keep_center(uint16_t dus);
/** @brief FINE CENTER is over; see servo_orig_end_center().
 *  @param accepted the surface stands straight
 *  @param open a write of it may be in the servo */
void servo_orig_keep_end_center(bool accepted, bool open);
/** @brief The write ended: what the servo holds now, where it was read.
 *  @param fam the run's family */
void servo_orig_keep_landed(uint8_t fam);
/** @brief The file that holds the originals: the one saved before this run's
 *         first write, or a failed run's before it.
 *  @param name the programmer's of this run; NULL or "" for none
 *  @return the file's name */
const char *servo_orig_keep_file(const char *name);
/** @brief The record of the run's servo by its name: its file, or its values.
 *         The card, the report and a batch say this one.
 *  @param buf receives it, "" for none  @param n its size */
void servo_orig_keep_name(char *buf, size_t n);
/** @brief The record of the run's servo: the run's, or the servo's own.
 *  @param out receives it  @return false for none */
bool servo_orig_keep_held(servo_orig_t *out);
/** @brief The run is over: servo_orig_end().
 *  @param passed it passed
 *  @param open its RESTORE is offered
 *  @param side the side each end register limits, -1 not known */
void servo_orig_keep_end(bool passed, bool open, const int8_t side[2]);
/** @brief Every frame: a person's session on the KST or the HITEC page tells
 *         its servo's record. */
void servo_orig_keep_follow(void);

/* --- servo_run_supply.c: the runs' 5.0V ---------------------------------- */

/** @brief Whether a PD mini feeds the servo for the run: one answers, on
 *         or off on a rail that reads under 3.0V (svs_seq_need()).
 *  @return true then; false on the carrier's PROG 5V or another feed */
bool rsup_pd_used(void);
/** @brief Why the PD mini feeding the servo cannot take the run's 5.0V:
 *         SUPPLY's caps leave it out.  @return the reason, NULL with no
 *         PD mini or one that takes it */
const char *rsup_why(void);
/** @brief START: the PD mini feeding the servo to 5.0V, its current limit
 *         kept; it stays there after the run.  @return false when SUPPLY
 *         did not take 5.0V; true with no PD mini */
bool rsup_begin(void);
/** @brief The start sequence's read-back of the PD mini: on LIMIT RUN and
 *         RUDDER AUTO its reading must hold the run's 5.0V as well as the
 *         output on.
 *  @param set_v the set point the PD mini's reading holds, V
 *  @return true where it does, and on every other SERVO function */
bool rsup_read_back(float set_v);
/** @brief A run session's current limit: the PD mini's set point where it
 *         feeds the servo, else SET_SERVO_PROG_I.  @return mA */
uint16_t rsup_ma(void);
/** @brief The run's supply as the READY cards show it, `5.0V`.
 *  @param b where it goes @param n its size */
void rsup_text(char *b, size_t n);

/** @brief Whether a run of the function shown runs at SUPPLY's SET A: on
 *         TEST always, on LIMIT RUN and RUDDER AUTO where a PD mini feeds
 *         the servo (rsup_pd_used()).  Without one a session's limit is
 *         stored and not applied, and the servo's own supply limits it.
 *  @return true then; false on every other function */
bool rcur_set_a(void);
/** @brief A current limit as a row shows it: `2.00A`, `0.125A` where
 *         the mA need three digits.
 *  @param b where it goes @param n its size @param a the limit, A */
void rcur_amps(char *b, size_t n, float a);
/** @brief A row's value with SET A after it, `5.0V 2.00A`; @p head alone
 *         without @p set_a.
 *  @param b where it goes @param n its size
 *  @param head what the row shows before it, "" for none
 *  @param set_a whether the run takes SET A (rcur_set_a()) */
void rcur_join(char *b, size_t n, const char *head, bool set_a);
/** @brief An amber supply row's value with SET A: `ON AT START 2.00A`;
 *         RDY_SEQ_ON's text without @p set_a.
 *  @param b where it goes @param n its size
 *  @param set_a whether the run takes SET A (rcur_set_a()) */
void rcur_seq(char *b, size_t n, bool set_a);
/** @brief Why SET A takes no edit from the function shown now: a run or
 *         its start steps under way, no PD mini feeding the servo, or a
 *         programming port holding the supply.
 *  @return the reason, NULL while it takes one */
const char *rcur_why(void);
/** @brief SET A edited from a READY card or a list: the SET row's keypad
 *         (svs_set_point_open(KT_SUP_I)); rcur_why() in the alert band
 *         instead while it refuses. */
void rcur_edit(void);
/** @brief The CURRENT row of LIMIT RUN's and RUDDER AUTO's lists: SET A
 *         where a PD mini feeds the servo, a tap its keypad; `--`, locked
 *         with the reason, where none does. */
extern const ui_setlist_custom_t rcur_row;

/* --- servo_node_runs.c: a run on a port of the servo node ---------------- */

/** @brief The rows a node port's gate texts belong to. */
typedef enum {
    NR_ROW_NONE = 0, /**< not a node text */
    NR_ROW_PORT,     /**< the port's programming port, source, the reading */
    NR_ROW_METER,    /**< the node's channel stream */
    NR_ROW_RAIL,     /**< the node's rail and the port's switch */
    NR_ROW_PROG,     /**< the programmer on the node port */
} nr_row_t;
/** @brief SERVO's target is a servo node port.
 *  @return true when the target is a node port */
bool nr_on(void);
/** @brief The target's node reads SAFE in its own frame, and its pages were
 *         read after the run's pulse let the tunnel go: both take the link's
 *         time, and the node's programming port starts no session before.
 *  @return true too for a local target */
bool nr_safe(void);
/** @brief A run's CONNECT, held back until nr_safe(): each frame after the
 *         run's step.  @param due the run's own memory of one held back
 *  @param asked the step asks for it now  @param running the run goes on
 *  @return true when it is to be sent now */
bool nr_connect(bool *due, bool asked, bool running);
/** @brief No PD mini feeds the run: a node port, or the carrier's port.
 *  @return true when no PD mini feeds the run */
bool lim_no_pd(void);
/** @brief A run's OFF: on a node port SAFE, the port and the rail off; on
 *         the carrier's port its PROG 5V; else the PD mini's output. */
void svs_run_off(void);
/**
 * @brief A run's bench switch time and meter silence on the target: a
 *        node port's SNR_BENCH_MS and SNR_STALE_MS, else 0 (the run's own).
 * @param bench_ms Receives the first, ms.  @param stale_ms The second, ms.
 */
void nr_times(uint32_t *bench_ms, uint32_t *stale_ms);
/** @brief A run started on a node port: its guard starts (the node's stall
 *         rule asked).  @return false when it refused: the run ends */
bool nr_begin(void);
/** @brief Every frame: the node's windows to the run, the guard's watch,
 *         and the run ended on the guard's end. */
void nr_frame(void);
/** @brief The run ended: the guard ends with it.
 *  @param all_off It ended on an error or a FAIL: every output off.
 *  @param error It ended on an error of the bench (the engine's
 *         servo_limrun_why_error() or servo_rauto_why_error()): counted
 *         as a run error, the panel latches STOP.
 *  @param why The engine's reason, for the alert. */
void nr_done(bool all_off, bool error, servo_str_t why);
/** @brief A node port's programming port, source or reading not ready.
 *  @return the line; NULL when ready, or on a local target */
const char *nr_port_why(void);

/**
 * @brief Why TEST takes no node channel that slews: the node's IOmcu
 *        applies CHAN_CFG SLEW itself, so TEST needs SLEW 0 on the
 *        target's node channel.  LIMIT RUN and RUDDER AUTO set their
 *        programming port's to 0.
 * @return the refusal in nr's buffer, NODE S3: CHANNEL SLEW 0.1%/s, THE
 *         RUN NEEDS 0: SET CHAN_CFG ON OUTPUTS; NULL for SLEW 0, a local
 *         target or a channel not read
 */
const char *nr_slew_why(void);
/** @brief A run's command on a node port within its port's range; past
 *         it the run ends (SERVO_TEST_AB_SNODE_RANGE).
 *  @param us the pulse, us  @return true when it goes */
bool nr_cmd_ok(uint16_t us);
/** @brief The node's channel stream not running.  @return the line, NULL */
const char *nr_meter_why(void);
/** @brief The node's rail off, the port off, or the rail not at 5.00V.
 *  @return the line, NULL */
const char *nr_rail_why(void);

/**
 * @brief The node rail's 5.00V alone (SNR_RAIL_MV within SNR_RAIL_TOL_MV),
 *        the check a node run's programmer CONNECT makes in place of the
 *        local PROG 5V input's (lim_seam_connect()).
 * @return The rail's line, or NULL while it reads 4.90 to 5.10V.
 */
const char *nr_rail_5v_why(void);
/** @brief The row a gate text belongs to.  @param why the text
 *  @return its row; NR_ROW_NONE for any other text */
nr_row_t nr_row(const char *why);
/** @brief Why the programmer takes no session on the node port.
 *  @return the line, NULL */
const char *nr_prog_why(void);
/**
 * @brief Node port S@p k as a run names it: `NODE S3 GPIO 18`, `MODUL S3
 *        GPIO 18`.
 * @param k The port, 1 to 9.  @param out The line.  @param on Its size.
 */
void nr_port_line(unsigned k, char *out, size_t on);
/**
 * @brief The run's OUTPUT and meter lines and its shunt: the local ones
 *        (servo_target_line(), sensors_rows_meter()), or on a node port
 *        `NODE S3 GPIO 18`, `NODE S3 0x40 CH3` and the port's 20mOhm.
 * @param out The output line.  @param on Its size.
 * @param meter The meter's name, or NULL.  @param mn Its size.
 * @param shunt The shunt, 0.1mOhm, or NULL.
 */
void nr_run_lines(char *out, size_t on, char *meter, size_t mn,
                  uint16_t *shunt);
/**
 * @brief The GPIO beside a programming port named by its position, for a
 *        report: `J1-4 PROG PORT, GPIO 0`.  A report then says which wire it
 *        was whatever the position is called.
 *
 * A line that names its GPIO, and one with no room for it, stays.
 * @param out nr_run_lines()'s output line; follows.  @param on Its size.
 */
void nr_report_gpio(char *out, size_t on);
/**
 * @brief The pulse rate a run records: on a node port the programming
 *        port's 50Hz, which the node runs whatever the local profile's
 *        rate; else @p local_hz.
 * @param local_hz The local profile's rate, Hz.
 * @return The rate, Hz.
 */
uint16_t nr_rate_hz(uint16_t local_hz);

/**
 * @brief A met row's value on a node port: METER the port's name, RAIL
 *        the rail's reading.
 * @param row The row.  @param b Receives it.  @param n Its size.
 * @return false on a local target.
 */
bool nr_value(nr_row_t row, char *b, size_t n);
