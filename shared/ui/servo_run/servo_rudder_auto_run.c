/**
 * @file
 * @brief RUDDER AUTO's run (servo_rudder_auto.h) behind its card and behind
 *        servo_run.h: on a KST, Chaservo or Hitec servo on the programming
 *        port, its steps done the way a finger does them.
 *
 * rauto_begin() is what a completed hold starts: the ARM + START sequence
 * (servo_ready.c); the run starts on its last step, on the settings the
 * hold fired on.  The run takes the angle the screen takes in
 * (servo_screen_encoder()), as RUDDER's readout shows it: the deflection
 * from ZERO.  Its sessions with the programmer are the limit run's, through
 * the seam servo_limit_seam.c picks by the family: RUDDER AUTO's SERVO row,
 * and for HITEC the Hitec programmer's series.
 *
 * The card is servo_rudder_auto_panel.c's.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "rcbench_version.h"
#include "run_info.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_value_gate.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_state_test.h"

/* The families are the limit run's, value for value: one SERVO row and one
 * seam serve both runs. */
_Static_assert((int)SERVO_RAUTO_FAM_KST == (int)SERVO_LIMRUN_FAM_KST
                   && (int)SERVO_RAUTO_FAM_HITEC_D
                          == (int)SERVO_LIMRUN_FAM_HITEC_D
                   && (int)SERVO_RAUTO_FAM_HITEC_C
                          == (int)SERVO_LIMRUN_FAM_HITEC_C,
               "AUTO's families are the limit run's");

/* --------------------------------------------------- what a run reads */

uint8_t rauto_margin_now(void)
{
    return svs_family_of(SERVO_FN_RAUTO) == SERVO_RAUTO_FAM_KST
               ? (uint8_t)settings_get_int(SET_RUDDER_MARGIN) : 0u;
}

/** @brief RUDDER AUTO's run and what goes with it. */
typedef struct {
    servo_rauto_t run;      /**< the run                                */
    servo_rauto_cfg_t cfg;  /**< the run's settings as the hold fired:
                                 what RUN starts with                  */
    bool      seen;         /**< the run was running when last looked   */
    bool      leaving;      /**< the ended run's LEAVE is on its way    */
    bool      connect_due;  /**< a node port: the CONNECT waits
                                 (nr_connect())                         */
    bool      end_due;      /**< the programmer's run ends after it     */
    uint8_t   fam;          /**< the family the programmer's run began as */
    bool      off_due;      /**< a FAIL: the supplies off after that    */
    const char *note;       /**< why the last START was refused, or NULL */
    uint32_t  changes;      /**< the meter's change count at the start  */
    uint16_t  still_ms;     /**< the angle's still time, last reading   */
    uint32_t  sig;          /**< rauto_sig() when last looked           */
    bool      lined;        /**< the run took its hinge line
                                 (servo_run_about_line())               */
    /* The supply as at the run's first reading (servo_limrun_supply()'s
     * rule). */
    bool      sup_watch;    /**< the first reading was taken            */
    bool      sup_online;   /**< the supply answered then               */
    bool      sup_out;      /**< its output was on                      */
    float     sup_v,        /**< its voltage set point, V               */
              sup_i;        /**< its current limit, A                   */
    /* The range the run's own commands carry (servo_rauto_drive_range()),
     * 0 and 0 while none: cmd_range() takes it in beside PULSE MIN and
     * PULSE MAX, which stay as they are. */
    uint16_t  drive_lo,     /**< its lower end, us                      */
              drive_hi;     /**< its upper end, us                      */
} rauto_state_t;

/** @brief The one instance. */
static rauto_state_t s_ra;

void rauto_reset(void)
{
    memset(&s_ra, 0, sizeof(s_ra));
    servo_rauto_init(&s_ra.run);
}

bool rauto_leaving(void)
{
    return s_ra.leaving;
}

bool rauto_end_owed(void)
{
    return s_ra.end_due;
}

const char *rauto_note(void)
{
    return s_ra.note;
}

void rauto_note_clear(void)
{
    s_ra.note = NULL;
}

uint16_t rauto_still_ms(void)
{
    return s_ra.still_ms;
}

bool rauto_drives(uint16_t us[2])
{
    us[0] = s_ra.drive_lo;
    us[1] = s_ra.drive_hi;
    return us[1] > us[0];
}

bool rauto_lined(void)
{
    return s_ra.lined;
}

void servo_state_rauto_lined(bool lined)
{
    s_ra.lined = lined;
}

bool rauto_retarget(const float goal_deg[2])
{
    return servo_rauto_retarget(&s_ra.run, goal_deg);
}

/**
 * @brief The deflection on show and whether a run may take it: a reading
 *        of the source, from a zero taken.
 * @param deg where it goes
 * @return false without one
 */
static bool defl_now(float *deg)
{
    /* rudder_defl() first: it drops a zero taken from another source. */
    return rudder_defl(deg) && rudder_zeroed();
}

/**
 * @brief The configuration a run started now takes.
 * @param c receives it
 */
static void ra_cfg(servo_rauto_cfg_t *c)
{
    memset(c, 0, sizeof(*c));
    c->target_deg[0] = settings_get(SET_RUDDER_DEFL_LO);
    c->target_deg[1] = settings_get(SET_RUDDER_DEFL_HI);
    c->margin_pct    = rauto_margin_now();
    c->tol_ddeg = (uint16_t)lroundf(settings_get(SET_RUDDER_TOL) * 10.0f);
    c->family    = svs_family_of(SERVO_FN_RAUTO);
    c->full_travel = (uint16_t)settings_get_int(SET_RUDDER_FULL);
    svs_run_asks(svs_run_cfg(), &c->ask);
    c->center_us = s.center_us;
    c->min_us    = s.min_us;
    c->max_us    = s.max_us;
    const float len = settings_get(SET_RUDDER_LEN_MM);
    c->len_mm = (len >= SERVO_RUDDER_LEN_MIN_MM) ? len : 0.0f;
    if (enc_src() == SERVO_ANGLE_IMU) {
        /* The IMU's settle rule: SETTLING TIME and PRECISION. */
        c->settle_win_ms =
            (uint16_t)lroundf(settings_get(SET_IMU_SETTLE) * 1000.0f);
        c->settle_band_deg = settings_get(SET_IMU_PREC);
    } else if (enc_src() == SERVO_ANGLE_NODE) {
        /* The angle node's own: NODE SETTLING TIME and NODE PRECISION. */
        c->settle_win_ms =
            (uint16_t)lroundf(settings_get(SET_NOD_SETTLE) * 1000.0f);
        c->settle_band_deg = settings_get(SET_NOD_PREC);
    }
    snprintf(c->dut, sizeof(c->dut), "%s", settings_text(SET_TEXT_DUT_NAME));
    svs_servo_id(c->servo_id, sizeof(c->servo_id));
    snprintf(c->type, sizeof(c->type), "%s", type()->name);
    nr_run_lines(c->output, sizeof(c->output), c->meter, sizeof(c->meter),
                 NULL);
    nr_report_gpio(c->output, sizeof(c->output));
    (void)enc_name(c->source, sizeof(c->source));
    snprintf(c->firmware, sizeof(c->firmware), "%s", RCBENCH_VERSION_STRING);
    run_info_servo(c->info, sizeof(c->info), c->type, c->meter, c->source,
                   c->servo_id);
    c->text = ui_servo_table();
    nr_times(&c->bench_ms, &c->win_stale_ms);
}

/* ----------------------------------------------------------- the run */

/**
 * @brief What the run asked for, done the way a finger does it: the
 *        screen's commands, SUPPLY's OFF, the programmer's steps.
 * @param d what it asked
 * @return false when the programmer refused a step: the run has ended
 */
static bool ra_apply(const servo_rauto_do_t *d)
{
    bool again = false;
    if (d->command && value_live() && nr_cmd_ok(d->cmd_us)) {
        s.commanded_deg = us_to_deg(d->cmd_us);
        post(SERVO_CMD_POSITION, d->cmd_us);
        s.pending.slew_per_s = 0u;
    }
    if (d->off) {
        svs_run_off();      /* PROG 5V, a node port's rail, or the PD mini */
    }
    if (d->release) {
        release();
    }
    if (d->disarm) {
        svs_arm_leave(SERVO_TEST_AB_DISARMED);
        post(SERVO_CMD_DISARM, 0);
        ++s.arm_rev;
    }
    if (d->arm) {
        post(SERVO_CMD_ARM, 0);
        ++s.arm_rev;
    }
    const uint8_t fam = s_ra.run.cfg.family;
    bool taken = true;
    if (d->connect && lim_pd_feeds()
        && (!svs_told()->sup.output || !s_ra.sup_online)) {
        /* A PD mini the run did not start with, or one whose output is
         * off: the session would switch it on beside the rail's feed. */
        if (svs_told()->sup.output) {
            servo_rauto_supply_changed(&s_ra.run, test_now());
        } else {
            servo_rauto_abort(&s_ra.run, SERVO_TEST_AB_SUPPLY_OFF,
                              test_now());
        }
        again = true;
    } else if (d->connect) {
        /* 5.0V, whatever the programmers' own voltage reads; the PD
         * mini's current limit, or the programmers' without one. */
        lim_seam_turn(&s_ra.fam, fam);
        taken = lim_seam_connect(fam, SERVO_LIMRUN_SUPPLY_MV, rsup_ma(),
                                 servo_rauto_probes(&s_ra.run));
    } else if (d->write) {
        taken = lim_seam_write(fam, d->value);
    } else if (d->pulses) {
        taken = lim_seam_pulses(fam, d->pulse_dus);
    } else if (d->leave) {
        taken = lim_seam_leave(fam);
        s_ra.leaving = taken && !svs_rauto_running();
    }
    if (!taken) {
        servo_rauto_refused(&s_ra.run, test_now());
        again = true;
    }
    return !again;
}

/** @brief The range the run's commands carry, from its search's start to
 *         its end; none once it ended, early or not, so the bench's own
 *         range is in force again. */
static void ra_drive_range(void)
{
    uint16_t us[2];
    if (servo_rauto_drive_range(&s_ra.run, us)) {
        s_ra.drive_lo = us[0];
        s_ra.drive_hi = us[1];
    } else {
        s_ra.drive_lo = s_ra.drive_hi = 0u;
    }
}

/** @brief The run's step against the clock, and what it asks done: twice
 *         where a refusal ended it in the first. */
static void ra_step(void)
{
    const svs_told_t *told = svs_told();
    for (int k = 0; k < 2; ++k) {
        float deg = 0.0f;
        const bool have = defl_now(&deg);
        if (svs_rauto_running() && !rudder_zeroed()) {
            /* Another ANGLE SOURCE, or the IMU's other AXIS or SIGN,
             * dropped the zero the run measures from. */
            servo_rauto_abort(&s_ra.run, SERVO_TEST_AB_SETTINGS, test_now());
        }
        const servo_rauto_in_t in = {
            .live        = value_live(),
            .safe        = !bench_arming() && !svs_armed()
                         && nr_safe(),
            .angle_valid = have,
            .angle_deg   = deg,
            .still_ms    = have ? s_ra.still_ms : 0u,
            .settle_ms   = (enc_src() == SERVO_ANGLE_IMU)
                           ? told->imu_settle_ms
                           : (enc_src() == SERVO_ANGLE_NODE)
                             ? told->nod_settle_ms : 0u,
            .grav        = svs_grav_now(),
        };
        servo_rauto_do_t d;
        servo_rauto_step(&s_ra.run, test_now(), &in, &d);
        srn_go_word();
        d.connect = nr_connect(&s_ra.connect_due, d.connect,
                               svs_rauto_running());
        test_tell();
        ra_drive_range();
        if (ra_apply(&d)) {
            break;
        }
    }
}

/**
 * @brief The servo the programmer holds, in AUTO's terms: a Hitec servo
 *        with no pulses (servo_rauto_servo_t), its DIRECTION CCW as
 *        REVERSION.
 * @param fam the run's family
 * @param sv receives it
 */
static void ra_servo(uint8_t fam, servo_rauto_servo_t *sv)
{
    servo_limrun_servo_t l;
    sv->ok = lim_seam_servo(fam, &l);
    sv->value[0] = l.angle[0];
    sv->value[1] = l.angle[1];
    sv->lo = l.lo_raw;
    sv->hi = l.hi_raw;
    sv->reversion = l.reversion;
    sv->mid = l.mid;
    sv->ident = l.ident;
    memcpy(sv->record, l.record, sizeof(sv->record));
    if (fam == SERVO_RAUTO_FAM_KST) {
        memcpy(sv->pulse_dus, l.pulse_dus, sizeof(sv->pulse_dus));
    }
}

/** @brief The programmer's answer to the step under way. */
static void ra_poll(void)
{
    if (!servo_rauto_programming(&s_ra.run)) {
        return;
    }
    const uint8_t fam = s_ra.run.cfg.family;
    bool ok = false;
    if (s_ra.run.phase == SERVO_RAUTO_PH_ASK_SERVO
        && !lim_seam_holds(fam)) {
        servo_rauto_refused(&s_ra.run, test_now());
        return;
    }
    if (!lim_seam_poll(fam, &ok)) {
        return;
    }
    servo_rauto_servo_t sv;
    memset(&sv, 0, sizeof(sv));
    switch (s_ra.run.phase) {
    case SERVO_RAUTO_PH_READ:
    case SERVO_RAUTO_PH_CONNECT:
        if (!ok) {
            if (lim_seam_no_servo(fam)) {
                servo_rauto_no_servo(&s_ra.run, test_now());
            } else {
                servo_rauto_refused(&s_ra.run, test_now());
            }
            break;
        }
        ra_servo(fam, &sv);
        servo_rauto_connected(&s_ra.run, &sv, test_now());
        break;
    case SERVO_RAUTO_PH_WRITE:
        if (ok) {
            ra_servo(fam, &sv);
        }
        /* The file saved before the run's first write. */
        servo_rauto_backup(&s_ra.run, lim_seam_backup(fam));
        servo_orig_keep_name(s_ra.run.servo.record,
                             sizeof(s_ra.run.servo.record));
        if (s_ra.run.pulse_op) {
            servo_rauto_pulsed(&s_ra.run, ok, ok ? sv.pulse_dus : NULL,
                               test_now());
        } else {
            servo_rauto_written(&s_ra.run, ok, ok ? sv.value : NULL,
                                test_now());
        }
        break;
    case SERVO_RAUTO_PH_LEAVE:
        servo_rauto_left(&s_ra.run, ok, test_now());
        break;
    default:
        break;
    }
    ++s.ctrl_rev;
}

/** @brief The programmer's run is over: its own supply values come back.
 *         A FAIL in the read session switches the supplies off now, after
 *         its LEAVE gave the port back: an error leaves no output on. */
static void ra_seam_ended(void)
{
    lim_seam_end(s_ra.fam);
    if (s_ra.off_due) {
        s_ra.off_due = false;
        svs_supplies_off();
        ++s.sup_rev;
        ++s.power_rev;
    }
}

/** @brief The bench's PULSE MIN and PULSE MAX widened to the margin's
 *         range where the run left a KST servo holding its pulses and they
 *         are narrower (servo_rauto_widen()); never narrowed.  Applied
 *         once the run has ended, with SAFE asked: no drive takes the
 *         wider range under the run. */
static void ra_widen(void)
{
    uint16_t prof[2];
    if (!servo_rauto_widen(&s_ra.run, prof)) {
        return;
    }
    if (prof[0] < s.min_us) {
        s.min_us = prof[0];
    }
    if (prof[1] > s.max_us) {
        s.max_us = prof[1];
    }
    /* A frame rate the wider pulse no longer fits comes down. */
    apply_profile(s.type, s.frame_hz);
}

/** @brief A run that was running is over: the programmer's own supply
 *         values come back once its port is. */
static void ra_ended(void)
{
    if (!s_ra.seen || svs_rauto_running()) {
        return;
    }
    s_ra.seen = false;
    servo_line_clear(svs_node_line());  /* the angle is the axis' again */
    ra_widen();
    s_ra.off_due = s_ra.run.verdict == SERVO_RAUTO_FAIL;
    nr_done(s_ra.run.verdict != SERVO_RAUTO_PASS || s_ra.run.return_cut,
            servo_rauto_why_error(s_ra.run.why, s_ra.run.test_why),
            servo_rauto_why_str(&s_ra.run));
    svs_error_rauto(&s_ra.run);
    /* A run ended with its first write on its way: no answer handed the
     * file over, and the session's own backup, saved before that write,
     * holds the servo as the run found it. */
    if (servo_rauto_restore(&s_ra.run)) {
        servo_rauto_backup(&s_ra.run,
                           lim_seam_backup_kept(s_ra.run.cfg.family));
        servo_orig_keep_name(s_ra.run.servo.record,
                             sizeof(s_ra.run.servo.record));
    }
    {
        const servo_rauto_t *r = &s_ra.run;
        lim_seam_result(r->verdict == SERVO_RAUTO_PASS,
                        servo_rauto_restore(r), r->reg_side, r->cur);
    }
    if (s_ra.leaving) {
        s_ra.end_due = true;
    } else {
        ra_seam_ended();
    }
    if (s_ra.run.verdict == SERVO_RAUTO_ABORTED) {
        prog_run_stopped();
    }
    lk_run_ended();
    test_tell();
    ++s.ctrl_rev;
}

void rauto_leave_follow(void)
{
    if (s_ra.leaving && !lim_seam_leaving(s_ra.run.cfg.family)) {
        s_ra.leaving = false;
    }
    if (s_ra.end_due && !s_ra.leaving) {
        s_ra.end_due = false;
        ra_seam_ended();
    }
}

void rauto_end_now(servo_test_abort_t why)
{
    if (!svs_rauto_running()) {
        return;
    }
    if (why == SERVO_TEST_AB_DISARMED && servo_rauto_switching(&s_ra.run)) {
        return;
    }
    servo_rauto_abort(&s_ra.run, why, test_now());
    ra_step();
    ra_ended();
}

bool rauto_answer(servo_ask_kind_t kind, bool go_on)
{
    if (!servo_rauto_answer(&s_ra.run, kind, go_on, test_now())) {
        return false;
    }
    ra_step();
    ra_ended();
    return true;
}

void rauto_meter_follow(servo_source_id_t id, uint32_t changes)
{
    const svs_told_t *told = svs_told();
    if (!svs_rauto_running() || nr_on()
        || (id == SERVO_SOURCE_INA3221 && changes == s_ra.changes)) {
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_INA_METER;
    if (told->have_drop && (int32_t)(told->drop_at - s_ra.changes) > 0) {
        why = test_abort_of(told->drop_why);
    }
    rauto_end_now(why);
}

void rauto_angle(const servo_test_enc_t *e)
{
    if (e == NULL) {
        return;
    }
    s_ra.still_ms = e->valid ? e->still_ms : 0u;
    /* The run needs the angle: a part with no magnet gives none, as one
     * that does not answer. */
    const servo_angle_in_t a = { .valid = e->valid, .still_ms = e->still_ms,
                                 .taken_ms = e->taken_ms, .gap = e->gap };
    servo_rauto_angle(&s_ra.run, &a);
}

void rauto_supply(const servo_test_reading_t *r)
{
    if (r == NULL || !svs_rauto_running() || lim_no_pd()) {
        return;
    }
    /* The comparison's ask: the session is idle and switches nothing.  A
     * reading from before it may be of the session's own off and on. */
    const bool asks = s_ra.run.phase == SERVO_RAUTO_PH_ASK_SERVO;
    if (asks ? !s_ra.sup_watch || !s_ra.sup_online
                   || (int32_t)(r->taken_ms - s_ra.run.phase_ms) <= 0
             : servo_rauto_programming(&s_ra.run)) {
        return;
    }
    if (!s_ra.sup_watch) {
        s_ra.sup_watch  = true;
        s_ra.sup_online = r->online;
        s_ra.sup_out    = r->online && r->output;
        s_ra.sup_v      = r->set_v;
        s_ra.sup_i      = r->set_i;
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_NONE;
    bool changed = false;
    if (!s_ra.sup_online) {
        changed = r->online;
    } else if (!r->online) {
        why = SERVO_TEST_AB_SUPPLY_LOST;
    } else if (s_ra.sup_out && r->trip != 0u) {
        why = SERVO_TEST_AB_TRIPPED;
    } else if (s_ra.sup_out && !r->output) {
        why = SERVO_TEST_AB_SUPPLY_OFF;
    } else if (asks) {
        return;                     /* its set points are the session's */
    } else if (r->output != s_ra.sup_out
               || fabsf(r->set_v - s_ra.sup_v) > 0.005f
               || fabsf(r->set_i - s_ra.sup_i) > 0.0005f) {
        changed = true;             /* switched on from off, or set anew */
    }
    if (changed) {
        servo_rauto_supply_changed(&s_ra.run, test_now());
        ra_step();
        ra_ended();
    } else if (why != SERVO_TEST_AB_NONE) {
        rauto_end_now(why);
    }
}

void rauto_begin(void)
{
    rauto_hold_spend();                 /* its flash runs on */
    lk_close();                         /* READY shows the steps */
    s_ra.note = NULL;
    ++s.ctrl_rev;
    ++s.arm_rev;
    if (rauto_hold_blocked(NULL) != NULL) {
        return;
    }
    /* The PD mini to 5.0V before the steps switch it on. */
    if (!rsup_begin()) {
        s_ra.note = TR(SV_RUN_PD_SET);
        return;
    }
    /* The settings as they read now: the run starts on these whatever
     * changes while the steps take their time. */
    ra_cfg(&s_ra.cfg);
    (void)svs_seq_begin();
}

/**
 * @brief The angle of a run whose first move is to show the hinge line: until
 *        then the one about the node's axis, taken from gravity as the later
 *        one is, so that the noise of one reading does not hold the first
 *        move back.
 */
static void ra_line_begin(void)
{
    const svs_told_t *told = svs_told();
    const servo_run_cfg_t *c = svs_run_cfg();
    const servo_grav_t g = svs_grav_now();
    s_ra.lined = false;
    if (c == NULL || !c->angle.own || !c->ask_move
        || g.state != (uint8_t)SERVO_GRAV_OK
        || !servo_line_set(svs_node_line(), 90.0f * (float)told->nod_axis, g.g,
                           told->nod_neg)) {
        return;
    }
    rudder_zero_at(0.0f);
}

/**
 * @brief The sequence's last step: the run starts on the bench it left,
 *        ARMED, every part switched on.
 * @return false when the gate or the run refused it
 */
static bool ra_start(void)
{
    const svs_told_t *told = svs_told();
    s_ra.note = rauto_blocked();
    if (s_ra.note != NULL) {
        return false;
    }
    /* The settings the hold fired on; the output's line as it reads now,
     * with the port's pulse the steps switched on. */
    servo_rauto_cfg_t c = s_ra.cfg;
    nr_run_lines(c.output, sizeof(c.output), NULL, 0u, NULL);
    nr_report_gpio(c.output, sizeof(c.output));
    c.from_us = svs_out_us();
    if (!servo_rauto_start(&s_ra.run, &c, test_now())) {
        s_ra.note = TR(RA_REFUSED);
        return false;
    }
    svs_run_went();
    s_ra.changes   = told->changes;
    s_ra.sup_watch = false;
    ra_line_begin();
    if (!nr_begin()) {      /* a node port without its stream */
        servo_rauto_abort(&s_ra.run, SERVO_TEST_AB_SNODE_LOST, test_now());
    }
    s_ra.fam = c.family;
    lim_seam_begin(c.family);
    if (!lim_no_pd()) {
        servo_test_reading_t r;
        memset(&r, 0, sizeof(r));
        if (told->have_sup) {
            r = test_reading_of(&told->sup);
        }
        rauto_supply(&r);
    }
    test_tell();
    stop_sweep();
    s_ra.seen   = true;
    svs_run_file_begin(PEEK_RAUTO);
    close_panels();
    lim_seam_close_pages();
    servo_invalidate();
    return true;
}

void rauto_frame(float dt_s)
{
    rauto_hold_step(dt_s);
    if (s.fn == SERVO_FN_RAUTO && svs_seq_busy()
        && svs_seq_frame(rauto_hold_blocked(NULL))) {
        const bool ok = ra_start();
        svs_seq_started(ok, s_ra.note);
    }
    ra_poll();
    ra_step();
    ra_ended();
    if (servo_rauto_restore(&s_ra.run) && !s_ra.leaving) {
        /* The programmer's servo after the run: RESTORE goes once a read
         * shows the values before the run, or values the run did not
         * leave. */
        servo_rauto_servo_t sv;
        memset(&sv, 0, sizeof(sv));
        ra_servo(s_ra.run.cfg.family, &sv);
        servo_rauto_servo_seen(&s_ra.run, &sv);
    }
    const uint32_t sig = rauto_sig();
    if (sig != s_ra.sig) {
        s_ra.sig = sig;
        if (rauto_shown()) {
            ++s.ctrl_rev;
        }
    }
}

/* ------------------------------------------- what reaches it, and its state */

const servo_rauto_t *svs_rauto(void)
{
    return &s_ra.run;
}

bool svs_rauto_running(void)
{
    return servo_rauto_running(&s_ra.run);
}

servo_rauto_t *servo_state_rauto(void)
{
    return &s_ra.run;
}

servo_test_out_t rauto_outbox_peek(const char **text)
{
    return servo_rauto_peek(&s_ra.run, text);
}

void rauto_outbox_pop(void)
{
    servo_rauto_pop(&s_ra.run);
}

void rauto_feed_window(const servo_test_win_t *w)
{
    servo_rauto_window(&s_ra.run, w);
}

void rauto_line_taken(uint8_t axis, float off_deg, float turned_deg,
                      const float room[2])
{
    const svs_told_t *told = svs_told();
    s_ra.lined = true;
    (void)servo_ask_line(&s_ra.run.ask,
                         told->nod_neg ? -turned_deg : turned_deg);
    const float as_read[2] = { told->nod_neg ? -room[1] : room[0],
                               told->nod_neg ? -room[0] : room[1] };
    (void)servo_rauto_room(&s_ra.run, as_read);
    /* The angle on show is the axis' until the next reading. */
    svs_enc_drop();
    rudder_zero_at(0.0f);
    servo_rauto_cfg_t *r = &s_ra.run.cfg;
    (void)servo_angle_name(SERVO_ANGLE_NODE, axis, told->nod_neg, r->source,
                           sizeof(r->source));
    (void)snprintf(r->line, sizeof(r->line), "%.1f",
                   (double)(off_deg - 90.0f * (float)axis));
    run_info_line(r->info, sizeof(r->info), r->source, r->line);
}
