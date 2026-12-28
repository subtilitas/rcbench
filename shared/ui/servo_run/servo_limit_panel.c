/**
 * @file
 * @brief The SERVO screen's limit run: the supply and the programmer it
 *        reads, its start by ARM + START, its steps, and the programmer's
 *        sessions it asks for.
 *
 * The SERVO screen's limit run (servo_limrun.h).  LIMIT RUN's footer hold,
 * HOLD 2s: ARM + START, fires the start sequence (servo_ready.c): PORT PWM,
 * PROG 5V or the PD mini, the read-back, ARM; the run starts on its last
 * step, on the settings the hold fired on.  This file holds the checks the
 * gate (servo_limit_ready.c) asks of the supply, the meter and the
 * programmer, the run's steps done the way a finger does them (the servo's
 * position, ARM and DISARM, SUPPLY's output), and the programmer's
 * sessions with a KST, Chaservo or Hitec servo on the programming port,
 * through the seam servo_limit_seam.c picks by the LIMIT RUN list's SERVO
 * row.  The left card and the hold are servo_limit_card.c's.
 *
 * The screen is servo_screen.c; the state and the layout the files share
 * are servo_screen_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "prog5v_box.h"
#include "prog_choice.h"
#include "prog_registry.h"
#include "kst_port.h"
#include "log_name.h"
#include "rcbench_version.h"
#include "run_info.h"
#include "sense_map_link.h"
#include "sensors_rows.h"
#include "servo_end_ask.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "settings.h"
#include "settings_sensors.h"
#include "srvn_model.h"
#include "srvn_screen.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_value_gate.h"
#include "ui_widgets.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_screen_int.h"
#include "servo_run_int.h"
#include "servo_screen_test.h"
#include "servo_state_test.h"

bool servo_screen_limit_running(void)
{
    return svs_lim_running();
}

int servo_screen_limit_phase(void)
{
    return (int)s.lim.phase;
}

/* ------------------------------------------------------------ limit run */

/**
 * @brief A PD mini answers on the servo rail: the programmer's CONNECT asks it
 * for its set point as it stands.
 */
bool lim_pd_answers(void)
{
    return s.have_sup && s.sup.online && !supply_screen_model();
}

/* The rbmod carrier's port: the fixed 5V on the PROG 5V box, which the
 * programmer switches for its power cycles, whatever a PD mini on the
 * servo rails does. */
bool lim_fixed_supply(void)
{
    return !nr_on() && prog_choice_carrier() && s.drive_target >= 1u
           && s.drive_target <= LINK_PG_PORTS_MAX;
}

/**
 * @brief A PD mini that feeds the servo the run reads.
 * @return true when a PD mini answers and the port is not the carrier's
 */
bool lim_pd_feeds(void)
{
    return lim_pd_answers() && !lim_fixed_supply() && !nr_on();
}

/** @brief From a change of the meter's channel to a fault for certain, ms: the
 *         map rests before it is written, and a part that is not online so
 *         long after its set-up was taken is said not to answer. */
#define SERVO_METER_SET_MS (SENSE_MAP_LINK_SETTLE_MS + SENSE_LINK_GRACE_MS)

void lim_meter_note(void)
{
    const uint8_t fast = settings_sensors_fast();
    if (s.fast_known && fast != s.fast) {
        s.fast_new = true;
        s.fast_ms  = test_now();
    }
    s.fast_known = true;
    s.fast       = fast;
}

/** @brief The channel changed a moment ago, and what is missing of the meter
 *         is what a channel being set has not given yet.
 *  @return true while that is so */
static bool meter_being_set(void)
{
    lim_meter_note();
    if (s.fast_new && test_now() - s.fast_ms >= SERVO_METER_SET_MS) {
        s.fast_new = false;
    }
    return s.fast_new && s.link_up
           && (s.src_why == SERVO_SOURCE_WHY_NONE
               || s.src_why == SERVO_SOURCE_WHY_OFF     /* before it: none */
               || s.src_why == SERVO_SOURCE_WHY_NOT_HELD
               || s.src_why == SERVO_SOURCE_WHY_SILENT
               || s.src_why == SERVO_SOURCE_WHY_NO_WINDOW
               || s.src_why == SERVO_SOURCE_WHY_SETTLING);
}

bool lim_meter_settles(const char *why)
{
    return why != NULL && why == TR(SV_LIM_INA_SETTLES);
}

/* Why the INA3221 is not the meter a run may start on, or NULL.  The limit
 * run reads the INA3221 and nothing else: the PD mini's readings and the
 * model are refused.  No channel of a fitted part watching the tester's
 * target is no INA3221 set up for it (SETUP > SENSORS).  The callers name
 * a target with nothing to watch first: on the rbmod carrier a channel
 * watches a rail, and the bench's outputs are on a rail only once one is
 * bound as SERVO PWM (settings_sensors_set_tester_rail()). */
const char *lim_meter_why(void)
{
    if (nr_on()) {
        return nr_meter_why();      /* the node's channel stream */
    }
    const bool wait = meter_being_set()
                      && settings_sensors_fast() != LINK_SM_FAST_NONE;
    if (wait && (s.source != SERVO_SOURCE_INA3221 || !s.have_win
                 || s.src_why != SERVO_SOURCE_WHY_NONE)) {
        return TR(SV_LIM_INA_SETTLES);
    }
    if (settings_sensors_fast() == LINK_SM_FAST_NONE
        || s.src_why == SERVO_SOURCE_WHY_OFF
        || s.src_why == SERVO_SOURCE_WHY_OLD
        || s.src_why == SERVO_SOURCE_WHY_NOT_HELD) {
        return TR(SV_LIM_INA_SETUP);
    }
    if (!s.link_up || s.src_why == SERVO_SOURCE_WHY_NO_LINK
        || s.src_why == SERVO_SOURCE_WHY_SILENT
        || s.src_why == SERVO_SOURCE_WHY_RESET) {
        return TR(SV_LIM_INA_OFFLINE);
    }
    if (s.source != SERVO_SOURCE_INA3221 || !s.have_win) {
        return TR(SV_LIM_INA_NO_WIN);
    }
    return NULL;
}

const char *lim_pwm_why(void)
{
    /* A programmer holding the port renders no pulse either: that is no
     * PORT PWM to switch and no wait for SAFE. */
    if (prog_reg_servo_holds()) {
        return TR(OUT_PORT_HELD);
    }
    if (settings_get_bool(SET_SERVO_PORT_PWM)) {
        /* On the carrier the pulse waits for the PROG 5V as well. */
        return prog_choice_needs_5v() ? ui_servo_str(SERVO_STR_START_PROG_5V)
                                      : TR(SV_LIM_PWM_SAFE);
    }
    /* Off: TARGET opens the port's entry on OUTPUTS, which switches it
     * on, and takes the tap only on a bench that is not ARMED
     * (target_locked_for()). */
    return (svs_armed() || svs_bench_armed()) ? TR(SV_LIM_PWM_OFF_ARMED)
                                           : TR(SV_LIM_PWM_OFF);
}

/* Why the programming is not offered, or NULL: only a servo on the
 * programming port, with the port in PWM, and a PD mini on and set where a
 * session can run, or without one a servo rail read at 4.8V or more.  On
 * the rbmod carrier's port the PROG 5V box on stands for the PD mini. */
const char *lim_prog_why(void)
{
    if (nr_on()) {
        /* A node port: the programmer free, and the node's half of it
         * (prog_node.h); the port's switch cycles the servo's supply. */
        if (svs_lim_running()) {
            return NULL;
        }
        return (prog_reg_servo_holds() || !lim_seam_ready(lim_family()))
                   ? TR(SV_LIM_PROG_BUSY) : nr_prog_why();
    }
    if (s.drive_target == 0u || s.drive_target == SERVO_SCREEN_TARGET_UNKNOWN
        || s.drive_target == SERVO_SCREEN_TARGET_NO_LINK) {
        return TR(SV_LIM_PROG_PORT);
    }
    if (!svs_lim_running()
        && (prog_reg_servo_holds() || !lim_seam_ready(lim_family()))) {
        return TR(SV_LIM_PROG_BUSY);
    }
    /* A classic Hitec servo enters programming mode only at power-up: even
     * the read needs a supply the bench switches. */
    if (lim_family_now() == SERVO_LIMRUN_FAM_HITEC_C && !lim_pd_feeds()
        && !lim_fixed_supply()) {
        return TR(HP_NEED_PD_C);
    }
    /* The carrier's port: its supply is the PROG 5V box's. */
    if (lim_fixed_supply() && !prog5v_box_on()) {
        return ui_servo_str(SERVO_STR_START_PROG_5V);
    }
    /* A PD mini that answers with its output off, on a rail fed from
     * elsewhere: the read session's ENTER would switch it on beside that
     * supply, and the run ends on an output switched on. */
    if (!svs_lim_running() && lim_pd_feeds() && !s.sup.output) {
        return TR(SV_LIM_PROG_PD_OFF);
    }
    /* No PD mini to set: an external supply, or the model.  The servo
     * rail as the INA3221's last window read it holds the same 4.8V the
     * IOmcu asks of a PD mini, which it cannot check here.  At the
     * start only: the rail is the run's to watch after it. */
    if (!svs_lim_running() && !lim_pd_feeds()
        && (!s.win.voltage || s.win.mean_mv < KST_PORT_SUPPLY_MIN_MV)) {
        return TR(SV_LIM_PROG_RAIL);
    }
    return NULL;
}

/**
 * @brief Why the run writes nothing to the servo.
 *
 * A KST or Chaservo servo, and a classic Hitec servo, takes a written
 * value only from its next power-up (docs/ServoProgrammer.md, "The power
 * cycle"): with a PD mini,
 * or on the rbmod carrier's port with the PROG 5V box on, every session's
 * CONNECT and the LEAVE after a write switch it off and on; on a rail fed
 * from elsewhere nothing does, and the check after the write would search
 * the servo as it was.  A Hitec D series servo saves and restarts inside
 * the write itself (hitec_prog.h) and needs no power cycle.  Asked before a
 * start only.
 *
 * @return on the carrier's port with the PROG 5V box off, the line that
 *         asks it on; SV_LIM_PROG_NO_PD's line on the programming port
 *         without a PD mini; else NULL
 */
const char *lim_write_why(void)
{
    /* A node port's switch cycles the servo for each session. */
    if (nr_on() || !lim_reads() || svs_lim_running() || lim_pd_feeds()
        || lim_family() == SERVO_LIMRUN_FAM_HITEC_D) {
        return NULL;
    }
    /* The carrier's port has no PD mini to name: the box is its switch. */
    if (lim_fixed_supply()) {
        return prog5v_box_on() ? NULL : ui_servo_str(SERVO_STR_START_PROG_5V);
    }
    return TR(SV_LIM_PROG_NO_PD);
}

/**
 * @brief The configuration of a run the hold fires now: the settings as
 *        they read, the mode and SERVO PULSES as chosen.  What the bench
 *        offers of them is judged at the start (lim_start()), after the
 *        steps switched the supply on.
 * @param c receives it
 */
static void lim_cfg(servo_limrun_cfg_t *c)
{
    memset(c, 0, sizeof(*c));
    c->center_us = s.center_us;
    c->min_us    = s.min_us;
    c->max_us    = s.max_us;
    c->fine        = lim_fine();
    c->fine_sign   = c->fine ? svs_run_cfg()->fine_sign : 0u;
    c->center_only = lim_center_only() && !c->fine;
    c->read       = lim_reads();
    c->program    = c->read && s.lim_prog;
    c->set_pulses = c->read && s.lim_pulses
                    && lim_family() == SERVO_LIMRUN_FAM_KST;
    c->family     = c->read ? lim_family() : (uint8_t)SERVO_LIMRUN_FAM_KST;
    svs_run_asks(lim_center_only() ? NULL : svs_run_cfg(), &c->ask);
    snprintf(c->dut, sizeof(c->dut), "%s", settings_text(SET_TEXT_DUT_NAME));
    svs_servo_id(c->servo_id, sizeof(c->servo_id));
    snprintf(c->type, sizeof(c->type), "%s", type()->name);
    c->frame_hz = nr_rate_hz(s.frame_hz);
    nr_run_lines(c->output, sizeof(c->output), c->meter, sizeof(c->meter),
                 &c->shunt_dmohm);
    c->enc_on = enc_on_now() && !lim_center_only();
    (void)enc_name(c->source, sizeof(c->source));
    c->enc_imu = enc_wireless();
    c->enc_node = (enc_src() == SERVO_ANGLE_NODE);
    snprintf(c->firmware, sizeof(c->firmware), "%s", RCBENCH_VERSION_STRING);
    run_info_servo(c->info, sizeof(c->info), c->type, c->meter,
                   c->enc_on ? (c->source[0] != '\0' ? c->source : "AS5600")
                             : NULL,
                   c->servo_id);
    c->text = ui_servo_table();
    nr_times(&c->bench_ms, &c->win_stale_ms);
}

/**
 * @brief What the run asked for, done the way a finger does it here.  False
 * when the programmer refused a step or the PD mini's feed was refused: the
 * run has ended and asks again.
 * @param d What the run's step asks for.
 * @return true when every step asked was taken; false when one was refused
 */
static bool lim_apply(const servo_limrun_do_t *d)
{
    bool again = false;
    if (d->command && value_live() && nr_cmd_ok(d->cmd_us)) {
        s.commanded_deg = us_to_deg(d->cmd_us);
        post(SERVO_CMD_POSITION, d->cmd_us);
        /* A pulse of the run's ramp (servo_ramp.h), not SPEED's. */
        s.pending.slew_per_s = 0u;
    }
    if (d->off) {
        /* The supply that feeds the servo: on the carrier's port the PROG
         * 5V, on a node port its rail and the port, else the PD mini. */
        svs_run_off();
    }
    if (d->pause && !nr_on() && (lim_fixed_supply() || s.lim.own_off)) {
        /* An end's question: the supply off, where a session switches it
         * on again.  A node port's rail is the node's to keep: its run has
         * no way to switch it, so the port is SAFE alone. */
        svs_run_off();
    }
    if (d->release) {
        release();
    }
    if (d->disarm) {
        /* The run's own SAFE, as DISARM does it: not the operator's, so
         * the run goes on (lim_end_now()). */
        svs_arm_leave(SERVO_TEST_AB_DISARMED);
        post(SERVO_CMD_DISARM, 0);
        ++s.arm_rev;
    }
    if (d->arm) {
        post(SERVO_CMD_ARM, 0);
        ++s.arm_rev;
    }
    const uint8_t fam = s.lim.cfg.family;
    bool taken = true;
    if (d->connect && lim_pd_feeds()
        && ((!s.sup.output && !s.lim.own_off) || !s.lim.sup_online)) {
        /* A PD mini the run did not start with, or one whose output is
         * off: the session would switch it on beside the rail's feed.
         * The run ends as a reading outside a session ends it. */
        servo_limrun_supply_refused(&s.lim, s.sup.output, test_now());
        again = true;
    } else if (d->connect) {
        /* 5.0V, whatever the programmers' own voltage reads; the PD
         * mini's current limit, or the programmers' without one. */
        lim_seam_turn(&s.lim_fam, fam);
        taken = lim_seam_connect(fam, SERVO_LIMRUN_SUPPLY_MV, rsup_ma(),
                                 servo_limrun_probes(&s.lim));
    } else if (d->write) {
        taken = lim_seam_write(fam, d->angle);
    } else if (d->pulses) {
        taken = lim_seam_pulses(fam, d->pulse_dus);
    } else if (d->center) {
        taken = lim_fine_write(d->center_dus);
    } else if (d->leave) {
        taken = lim_seam_leave(fam);
        s.lim_leaving = taken && !svs_lim_running();
    }
    if (!taken) {
        servo_limrun_refused(&s.lim, test_now());
        again = true;
    }
    return !again;
}

/**
 * @brief The run's step against the clock, and what it asks done: twice where a
 * refusal ended it in the first.
 */
static void lim_step(void)
{
    for (int k = 0; k < 2; ++k) {
        const servo_limrun_in_t in = {
            .live      = value_live(),
            .safe      = !bench_arming() && !svs_armed()
                         && nr_safe(),
            .enc_valid = enc_shown()
                         && (enc_wireless() || s.enc_held),
            .enc_deg   = enc_deg_now(),
            .still_ms  = s.ra.still_ms,
            .grav      = svs_grav_now(),
            .ack_age_ms = lim_fine_ack_age(),
        };
        servo_limrun_do_t d;
        servo_limrun_step(&s.lim, test_now(), &in, &d);
        srn_go_word();
        d.connect = nr_connect(&s.lim_connect_due, d.connect,
                               svs_lim_running());
        test_tell();
        if (lim_apply(&d)) {
            break;
        }
    }
}

/**
 * @brief The programmer's answer to the step under way.
 */
static void lim_poll(void)
{
    if (!servo_limrun_programming(&s.lim)) {
        return;
    }
    const uint8_t fam = s.lim.cfg.family;
    bool ok = false;
    if (s.lim.phase == SERVO_LIMRUN_PH_ASK_SERVO && !lim_seam_holds(fam)) {
        servo_limrun_refused(&s.lim, test_now());
        return;
    }
    if (!lim_seam_poll(fam, &ok)) {
        return;
    }
    if (s.lim.cfg.fine) {
        lim_fine_poll(ok);
        ++s.ctrl_rev;
        return;
    }
    servo_limrun_servo_t sv;
    memset(&sv, 0, sizeof(sv));
    switch (s.lim.phase) {
    case SERVO_LIMRUN_PH_CONNECT:
        if (!ok) {
            /* The CONNECT failed.  One that no servo answered is the first
             * read's NOT_KST; the port is held in programming mode then,
             * and the LEAVE the run asks gives it back.  Any other end is
             * a failed session. */
            if (lim_seam_no_servo(fam)) {
                servo_limrun_no_servo(&s.lim, test_now());
            } else {
                servo_limrun_refused(&s.lim, test_now());
            }
            break;
        }
        (void)lim_seam_servo(fam, &sv);
        /* No backup at a CONNECT: the programmer's is an earlier run's
         * until this run's first write (servo_limrun_backup()). */
        servo_limrun_connected(&s.lim, &sv, test_now());
        break;
    case SERVO_LIMRUN_PH_WRITE:
        if (ok) {
            (void)lim_seam_servo(fam, &sv);
        }
        /* The file saved before the run's first write, sent whether it
         * ended well or not. */
        servo_limrun_backup(&s.lim, lim_seam_backup(fam));
        servo_orig_keep_name(s.lim.servo.record, sizeof(s.lim.servo.record));
        if (s.lim.pulse_op) {
            servo_limrun_pulsed(&s.lim, ok, ok ? sv.pulse_dus : NULL,
                                test_now());
        } else {
            servo_limrun_written(&s.lim, ok, ok ? sv.angle : NULL,
                                 test_now());
        }
        break;
    case SERVO_LIMRUN_PH_LEAVE:
        servo_limrun_left(&s.lim, ok, test_now());
        break;
    default:
        break;
    }
    ++s.ctrl_rev;
}

/**
 * @brief The programmer's run is over: its own supply values come back.  A
 *        run that ended as FAIL switches the supplies off, after its LEAVE
 *        gave the port back: an error leaves no output on.  Every other run
 *        asked its OFF at its end.
 */
static void lim_seam_ended(void)
{
    lim_seam_end(s.lim_fam);
    if (s.lim_off_due) {
        s.lim_off_due = false;
        svs_supplies_off();
        ++s.sup_rev;
        ++s.power_rev;
    }
}

/**
 * @brief A run that was running is over: the programmer's own supply values come
 * back, the left card says how it ended, and the bench goes SAFE once the
 * run's last command is taken (lim_safe_follow()).
 */
static void lim_ended(void)
{
    if (!s.lim_seen || svs_lim_running()) {
        return;
    }
    s.lim_seen = false;
    s.lim_safe_due = true;
    s.lim_off_due = s.lim.verdict == SERVO_LIMRUN_FAIL;
    /* The center run asked SAFE and the node's OFFs by itself already
     * (svs_run_off()); asked here again they change nothing. */
    nr_done(s.lim.verdict == SERVO_LIMRUN_FAIL
            || s.lim.verdict == SERVO_LIMRUN_ABORTED || s.lim.return_cut
            || s.lim.cfg.center_only || s.lim.cfg.fine,
            servo_limrun_why_error(s.lim.why, s.lim.test_why),
            servo_limrun_why_str(&s.lim));
    svs_error_limit();
    /* A run ended with a write on its way: no answer handed the file over,
     * and the session's own backup, saved before that write, holds the
     * servo as the run found it. */
    if (servo_limrun_restore(&s.lim)) {
        servo_limrun_backup(&s.lim, lim_seam_backup_kept(s.lim.cfg.family));
        servo_orig_keep_name(s.lim.servo.record, sizeof(s.lim.servo.record));
    }
    if (s.lim.cfg.read) {
        const servo_limrun_t *r = &s.lim;
        const int8_t side[2] = { r->mapped ? r->reg_side[0] : (int8_t)-1,
                                 r->mapped ? r->reg_side[1] : (int8_t)-1 };
        lim_seam_result(r->verdict == SERVO_LIMRUN_PASS,
                        servo_limrun_restore(r), side, r->cur);
    }
    lim_fine_ended();
    /* A LEAVE on its way is the run's to the end: the programmer's run, and
     * the supply values it keeps, end when the port is back. */
    if (s.lim_leaving) {
        s.lim_end_due = true;
    } else {
        lim_seam_ended();
    }
    if (s.lim.verdict == SERVO_LIMRUN_ABORTED) {
        prog_run_stopped();
    }
    test_tell();
    ++s.test_rev;
    ++s.ctrl_rev;
}

/* The ended run's LEAVE: over once the port has left LEAVING, back in PWM
 * or, refused, still in programming.  Whichever screen is up. */
void lim_leave_follow(void)
{
    if (s.lim_leaving && !lim_seam_leaving(s.lim.cfg.family)) {
        s.lim_leaving = false;
    }
    if (s.lim_end_due && !s.lim_leaving) {
        s.lim_end_due = false;
        lim_seam_ended();
    }
}

/* End the run now and do what that asks -- the output off, the servo let
 * go -- before whatever ended it acts.  A disarm while the run switches the
 * bench or holds the programmer is the run's own and ends nothing. */
void lim_end_now(servo_test_abort_t why)
{
    if (!svs_lim_running()) {
        return;
    }
    if (why == SERVO_TEST_AB_DISARMED && servo_limrun_switching(&s.lim)) {
        return;
    }
    servo_limrun_abort(&s.lim, why, test_now());
    lim_step();
    lim_ended();
}

bool lim_answer(servo_ask_kind_t kind, bool go_on)
{
    if (!servo_limrun_answer(&s.lim, kind, go_on, test_now())) {
        return false;
    }
    lim_step();
    lim_ended();
    return true;
}

bool lim_answer_end(uint8_t side, bool write_held)
{
    if (!servo_limrun_answer_end(&s.lim, side, write_held, test_now())) {
        return false;
    }
    lim_step();
    lim_ended();
    return true;
}

bool lim_fine_do(servo_fine_ask_t ask)
{
    if (!servo_limrun_fine_do(&s.lim, ask, test_now())) {
        return false;
    }
    lim_step();
    lim_ended();
    return true;
}

bool lim_go_on(void)
{
    if (!servo_limrun_go(&s.lim, test_now())) {
        return false;
    }
    lim_step();
    lim_ended();
    return true;
}

bool lim_center_only(void)
{
    const servo_run_cfg_t *c = svs_run_cfg();
    return c != NULL && (c->kind == SERVO_RUN_CENTER
                         || c->kind == SERVO_RUN_FINE);
}

/* The meter changed under the run: it reads the INA3221 decided at its
 * start and nothing else. */
void lim_meter_follow(servo_source_id_t id, uint32_t changes)
{
    if (!svs_lim_running() || nr_on()
        || (id == SERVO_SOURCE_INA3221 && changes == s.lim_changes)) {
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_INA_METER;
    if (s.have_drop && (int32_t)(s.drop_at - s.lim_changes) > 0) {
        why = test_abort_of(s.drop_why);
    }
    lim_end_now(why);
}

/* ARM + START's hold completed: the sequence begins, and the run on its
 * last step (lim_start()).  The settings as they read now: the run starts
 * on these whatever changes while the steps take their time. */
void lim_begin(void)
{
    ui_hold_spend(&s.lim_hold);         /* its flash runs on */
    s.lim_down = false;
    s.lim_note = NULL;
    ++s.test_rev;
    ++s.ctrl_rev;
    ++s.arm_rev;
    if (lim_hold_blocked(NULL) != NULL) {
        return;
    }
    /* The PD mini to 5.0V before the steps switch it on. */
    if (!rsup_begin()) {
        s.lim_note = TR(SV_RUN_PD_SET);
        return;
    }
    lim_cfg(&s.lim_cfg);
    (void)svs_seq_begin();
}

/**
 * @brief The sequence's last step: the run starts on the bench it left,
 *        ARMED, every part switched on.  SEARCH+PROG and SERVO PULSES as
 *        chosen when the hold fired, where the bench offers them now.
 * @return false when the gate or the run refused it
 */
static bool lim_start(void)
{
    s.lim_note = lim_blocked();
    if (s.lim_note != NULL) {
        return false;
    }
    servo_limrun_cfg_t c = s.lim_cfg;
    const bool writes = c.read && lim_prog_why() == NULL
                        && lim_write_why() == NULL;
    c.program    = c.program && writes;
    c.set_pulses = c.set_pulses && writes;
    /* The output's line as it reads now, with the pulse the steps
     * switched on. */
    nr_run_lines(c.output, sizeof(c.output), NULL, 0u, NULL);
    c.from_us = svs_out_us();
    if (!servo_limrun_start(&s.lim, &c, test_now())) {
        s.lim_note = TR(SV_LIM_REFUSED);
        return false;
    }
    svs_run_went();
    /* The same output for the card, which words it at each draw. */
    s.lim_out.node   = (uint8_t)servo_node_target();
    s.lim_out.target = s.drive_target;
    s.lim_out.gpio   = s.drive_pin;
    s.lim_out.pwm    = s.drive_pwm;
    s.lim_out.known  = s.pins_known;
    s.lim_out.pins   = s.pins;
    s.lim_out.proto  = s.pin_proto;
    s.lim_changes = s.changes;
    s.lim_safe_due = false;
    if (!nr_begin()) {
        /* A node port without its stream: ended before anything moves. */
        servo_limrun_abort(&s.lim, SERVO_TEST_AB_SNODE_LOST, test_now());
    }
    if (c.read || c.fine) {
        s.lim_fam = c.family;
        lim_seam_begin(c.family);
    }
    if (!lim_no_pd()) {
        /* The supply as the run starts: with none read yet, one that does
         * not answer, so a PD mini that comes with its output on ends the
         * run.  Not on the carrier's port, whose supply is the PROG 5V. */
        servo_test_reading_t r;
        memset(&r, 0, sizeof(r));
        if (s.have_sup) {
            r = test_reading_of(&s.sup);
        }
        servo_limrun_supply(&s.lim, &r, test_now());
    }
    if (!s.enc_valid && !s.enc_no_magnet) {
        /* An encoder not answering as the run starts: a gap from here,
         * ridden through for SERVO_GAP_MAX_MS (servo_limrun_encoder()). */
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = test_now() };
        servo_limrun_encoder(&s.lim, &none);
    }
    test_tell();
    stop_sweep();
    s.lim_seen   = true;
    svs_run_file_begin(PEEK_LIM);
    close_panels();
    lim_seam_close_pages();
    servo_invalidate();
    ++s.ctrl_rev;
    return true;
}

/* A DOWN on ARM + START: STOP RUN and a sequence under way stop on it;
 * else the hold begins where no row refuses it, and a tap on a grey one
 * names the first that does on its release (ov_rest()). */
bool lim_hold_down(const touch_event_t *evt)
{
    if (evt == NULL || s.fn != SERVO_FN_LIMRUN
        || !gfx_rect_contains(ready_hold_rect(), evt->point.x,
                              evt->point.y)) {
        return false;
    }
    if (servo_run_stop()) {
        return true;
    }
    if (s.ov_have) {
        return true;                /* one press at a time */
    }
    ov_take(evt, OP_LIM_START, -1);
    s.lim_note = NULL;
    if (lim_hold_blocked(NULL) == NULL) {
        s.lim_down = true;
        servo_run_press(&s.lim_hold, TX_HOLD_HINT_LIMIT_RUN, false);
    }
    ++s.arm_rev;
    return true;
}

/** @brief The hold under its finger and the sequence, each frame: a row
 *         that turns red under the hold drops it; the run starts on the
 *         sequence's last step. */
static void lim_hold_frame(void)
{
    if (s.lim_down) {
        ++s.arm_rev;
        if (lim_hold_blocked(NULL) != NULL && ui_hold_leave(&s.lim_hold)) {
            s.lim_down = false;
            ov_let_go();
        }
    }
    if (s.fn == SERVO_FN_LIMRUN && svs_seq_busy()
        && svs_seq_frame(lim_hold_blocked(NULL))) {
        const bool ok = lim_start();
        svs_seq_started(ok, s.lim_note);
    }
}

bool lim_node_asks(void)
{
    return svs_lim_running()
           && s.lim.phase == SERVO_LIMRUN_PH_ARM && nr_on()
           && srvn_asking(srvn_screen_view());
}

/* What the left card shows of the run and the gate, as one number. */
uint32_t lim_signature(void)
{
    const servo_limrun_t *r = &s.lim;
    const svs_run_file_t *lf = svs_run_file(PEEK_LIM);
    const uint32_t f[] = {
        (uint32_t)r->state, (uint32_t)r->phase, (uint32_t)r->side,
        (uint32_t)r->cmd_us, (uint32_t)r->writes, (uint32_t)(lf->number + 2),
        lf->report ? 1u : 0u, lf->off ? 1u : 0u,
        (uint32_t)(uintptr_t)lim_blocked(),
        (uint32_t)(uintptr_t)lim_hold_blocked(NULL),
        (uint32_t)(uintptr_t)lim_prog_why(),
        (uint32_t)(uintptr_t)lim_write_note(),
        (uint32_t)(uintptr_t)s.lim_note,
        (uint32_t)(uintptr_t)svs_seq_failure(),
        (uint32_t)servo_seq_step_now(svs_seq()),
        (s.lim_prog ? 1u : 0u) | (s.lim_pulses ? 2u : 0u)
            | ((uint32_t)lim_family() << 2),
        svs_gk_sig(GRAPH_KEY_LIMIT), ea_signature(),
        (lim_node_asks() ? 1u : 0u) | (srn_card_here() ? 2u : 0u),
        r->state == SERVO_LIMRUN_DONE
            ? (uint32_t)(uintptr_t)svs_run_power(r->end_ms, NULL) : 0u,
    };
    uint32_t h = GFX_KEY_SEED;
    h = gfx_key_words(h, f, sizeof(f) / sizeof(f[0]));
    return h;
}

/** @brief The run that ended leaves the bench SAFE: ARM + START armed it,
 *         and the footer holds no DISARM.  After the run's own last
 *         command (its RELEASE), which the one command slot would lose
 *         under a DISARM; an abort and a FAIL asked SAFE in the same step. */
static void lim_safe_follow(void)
{
    if (!s.lim_safe_due || svs_lim_running()
        || s.pending.kind != SERVO_CMD_NONE) {
        return;
    }
    s.lim_safe_due = false;
    if (value_live() || svs_arm_asked()) {
        svs_ask_disarm();
        ++s.arm_rev;
    }
}

void lim_tick(float dt_s)
{
    /* A node port's windows and its guard: LIMIT RUN's and RUDDER
     * AUTO's, whichever runs. */
    nr_frame();
    lim_hold_frame();
    ea_tick(dt_s);
    lim_poll();
    lim_step();
    lim_ended();
    lim_safe_follow();
    /* LIMIT RUN's left card and READY card, where they show. */
    const uint32_t sig = lim_signature();
    if (sig != s.lim_sig) {
        s.lim_sig = sig;
        ++s.test_rev;
        if (s.fn == SERVO_FN_LIMRUN) {
            ++s.ctrl_rev;
        }
    }
}

/* ------------------------------------------- what reaches it, and its state */

const servo_limrun_t *svs_lim(void)
{
    return &s.lim;
}

bool svs_lim_running(void)
{
    return servo_limrun_running(&s.lim);
}

servo_limrun_t *servo_state_lim(void)
{
    return &s.lim;
}

servo_test_out_t lim_outbox_peek(const char **text)
{
    return servo_limrun_peek(&s.lim, text);
}

void lim_outbox_pop(void)
{
    servo_limrun_pop(&s.lim);
}
