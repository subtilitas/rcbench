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

/**
 * @brief The deflection on show and whether a run may take it: a reading
 *        of the source, from a zero taken.
 * @param deg where it goes
 * @return false without one
 */
static bool defl_now(float *deg)
{
    /* rudder_defl() first: it drops a zero taken from another source. */
    return rudder_defl(deg) && s.rud.geo.zeroed;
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
        value_edge(ui_value_ask_leave(&s.gate), SERVO_TEST_AB_DISARMED);
        post(SERVO_CMD_DISARM, 0);
        ++s.arm_rev;
    }
    if (d->arm) {
        post(SERVO_CMD_ARM, 0);
        ++s.arm_rev;
    }
    const uint8_t fam = s.ra.run.cfg.family;
    bool taken = true;
    if (d->connect && lim_pd_feeds()
        && (!s.sup.output || !s.ra.sup_online)) {
        /* A PD mini the run did not start with, or one whose output is
         * off: the session would switch it on beside the rail's feed. */
        if (s.sup.output) {
            servo_rauto_supply_changed(&s.ra.run, test_now());
        } else {
            servo_rauto_abort(&s.ra.run, SERVO_TEST_AB_SUPPLY_OFF,
                              test_now());
        }
        again = true;
    } else if (d->connect) {
        /* 5.0V, whatever the programmers' own voltage reads; the PD
         * mini's current limit, or the programmers' without one. */
        lim_seam_turn(&s.ra.fam, fam);
        taken = lim_seam_connect(fam, SERVO_LIMRUN_SUPPLY_MV, rsup_ma());
    } else if (d->write) {
        taken = lim_seam_write(fam, d->value);
    } else if (d->pulses) {
        taken = lim_seam_pulses(fam, d->pulse_dus);
    } else if (d->leave) {
        taken = lim_seam_leave(fam);
        s.ra.leaving = taken && !servo_rauto_running(&s.ra.run);
    }
    if (!taken) {
        servo_rauto_refused(&s.ra.run, test_now());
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
    if (servo_rauto_drive_range(&s.ra.run, us)) {
        s.ra.drive_lo = us[0];
        s.ra.drive_hi = us[1];
    } else {
        s.ra.drive_lo = s.ra.drive_hi = 0u;
    }
}

/**
 * @brief How long the angle is still.  Which way the surface turns the angle
 *        node is not known in the first move: gravity has to stand still
 *        there, not the axis read alone.
 * @return ms
 */
static uint16_t still_now(void)
{
    const uint16_t ms = s.ra.still_ms;
    if (s.ra.run.phase != SERVO_RAUTO_PH_FIRST
        || svs_grav_now().state == (uint8_t)SERVO_GRAV_NONE) {
        return ms;
    }
    const uint16_t all = servo_line_still_ms(&s.nod_line);
    return all < ms ? all : ms;
}

/** @brief The run's step against the clock, and what it asks done: twice
 *         where a refusal ended it in the first. */
static void ra_step(void)
{
    for (int k = 0; k < 2; ++k) {
        float deg = 0.0f;
        const bool have = defl_now(&deg);
        if (servo_rauto_running(&s.ra.run) && !s.rud.geo.zeroed) {
            /* Another ANGLE SOURCE, or the IMU's other AXIS or SIGN,
             * dropped the zero the run measures from. */
            servo_rauto_abort(&s.ra.run, SERVO_TEST_AB_SETTINGS, test_now());
        }
        const servo_rauto_in_t in = {
            .live        = value_live(),
            .safe        = !bench_arming() && !s.gate.armed
                         && nr_safe(),
            .angle_valid = have,
            .angle_deg   = deg,
            .still_ms    = have ? still_now() : 0u,
            .settle_ms   = (enc_src() == SERVO_ANGLE_IMU)    ? s.imu_settle_ms
                           : (enc_src() == SERVO_ANGLE_NODE) ? s.nod_settle_ms
                                                             : 0u,
            .grav        = svs_grav_now(),
        };
        servo_rauto_do_t d;
        servo_rauto_step(&s.ra.run, test_now(), &in, &d);
        d.connect = nr_connect(&s.ra.connect_due, d.connect,
                               servo_rauto_running(&s.ra.run));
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
    if (fam == SERVO_RAUTO_FAM_KST) {
        memcpy(sv->pulse_dus, l.pulse_dus, sizeof(sv->pulse_dus));
    }
}

/** @brief The programmer's answer to the step under way. */
static void ra_poll(void)
{
    if (!servo_rauto_programming(&s.ra.run)) {
        return;
    }
    const uint8_t fam = s.ra.run.cfg.family;
    bool ok = false;
    if (s.ra.run.phase == SERVO_RAUTO_PH_ASK_SERVO
        && !lim_seam_holds(fam)) {
        servo_rauto_refused(&s.ra.run, test_now());
        return;
    }
    if (!lim_seam_poll(fam, &ok)) {
        return;
    }
    servo_rauto_servo_t sv;
    memset(&sv, 0, sizeof(sv));
    switch (s.ra.run.phase) {
    case SERVO_RAUTO_PH_READ:
    case SERVO_RAUTO_PH_CONNECT:
        if (!ok) {
            if (lim_seam_no_servo(fam)) {
                servo_rauto_no_servo(&s.ra.run, test_now());
            } else {
                servo_rauto_refused(&s.ra.run, test_now());
            }
            break;
        }
        ra_servo(fam, &sv);
        servo_rauto_connected(&s.ra.run, &sv, test_now());
        break;
    case SERVO_RAUTO_PH_WRITE:
        if (ok) {
            ra_servo(fam, &sv);
        }
        /* The file saved before the run's first write. */
        servo_rauto_backup(&s.ra.run, lim_seam_backup(fam));
        if (s.ra.run.pulse_op) {
            servo_rauto_pulsed(&s.ra.run, ok, ok ? sv.pulse_dus : NULL,
                               test_now());
        } else {
            servo_rauto_written(&s.ra.run, ok, ok ? sv.value : NULL,
                                test_now());
        }
        break;
    case SERVO_RAUTO_PH_LEAVE:
        servo_rauto_left(&s.ra.run, ok, test_now());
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
    lim_seam_end(s.ra.fam);
    if (s.ra.off_due) {
        s.ra.off_due = false;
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
    if (!servo_rauto_widen(&s.ra.run, prof)) {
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
    if (!s.ra.seen || servo_rauto_running(&s.ra.run)) {
        return;
    }
    s.ra.seen = false;
    servo_line_clear(&s.nod_line);  /* the angle is the axis' again */
    ra_widen();
    s.ra.off_due = s.ra.run.verdict == SERVO_RAUTO_FAIL;
    nr_done(s.ra.run.verdict != SERVO_RAUTO_PASS || s.ra.run.return_cut,
            servo_rauto_why_error(s.ra.run.why, s.ra.run.test_why),
            servo_rauto_why_str(&s.ra.run));
    /* A run ended with its first write on its way: no answer handed the
     * file over, and the session's own backup, saved before that write,
     * holds the servo as the run found it. */
    if (servo_rauto_restore(&s.ra.run)) {
        servo_rauto_backup(&s.ra.run,
                           lim_seam_backup_kept(s.ra.run.cfg.family));
    }
    {
        const servo_rauto_t *r = &s.ra.run;
        const servo_limrun_base_run_t e = {
            .restore = servo_rauto_restore(r),
            .passed  = r->verdict == SERVO_RAUTO_PASS,
            .left    = { r->cur[0], r->cur[1] },
            .sent    = { r->want[0], r->want[1] },
            .side    = { r->reg_side[0], r->reg_side[1] },
            .backup  = r->servo.backup,
        };
        lim_seam_result(&e);
    }
    if (s.ra.leaving) {
        s.ra.end_due = true;
    } else {
        ra_seam_ended();
    }
    if (s.ra.run.verdict == SERVO_RAUTO_ABORTED) {
        prog_run_stopped();
    }
    test_tell();
    ++s.ctrl_rev;
}

void rauto_leave_follow(void)
{
    if (s.ra.leaving && !lim_seam_leaving(s.ra.run.cfg.family)) {
        s.ra.leaving = false;
    }
    if (s.ra.end_due && !s.ra.leaving) {
        s.ra.end_due = false;
        ra_seam_ended();
    }
}

void rauto_end_now(servo_test_abort_t why)
{
    if (!servo_rauto_running(&s.ra.run)) {
        return;
    }
    if (why == SERVO_TEST_AB_DISARMED && servo_rauto_switching(&s.ra.run)) {
        return;
    }
    servo_rauto_abort(&s.ra.run, why, test_now());
    ra_step();
    ra_ended();
}

bool rauto_answer(servo_ask_kind_t kind, bool go_on)
{
    if (!servo_rauto_answer(&s.ra.run, kind, go_on, test_now())) {
        return false;
    }
    ra_step();
    ra_ended();
    return true;
}

void rauto_meter_follow(servo_source_id_t id, uint32_t changes)
{
    if (!servo_rauto_running(&s.ra.run) || nr_on()
        || (id == SERVO_SOURCE_INA3221 && changes == s.ra.changes)) {
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_INA_METER;
    if (s.have_drop && (int32_t)(s.drop_at - s.ra.changes) > 0) {
        why = test_abort_of(s.drop_why);
    }
    rauto_end_now(why);
}

void rauto_angle(const servo_test_enc_t *e)
{
    if (e == NULL) {
        return;
    }
    s.ra.still_ms = e->valid ? e->still_ms : 0u;
    /* The run needs the angle: a part with no magnet gives none, as one
     * that does not answer. */
    const servo_angle_in_t a = { .valid = e->valid, .still_ms = e->still_ms,
                                 .taken_ms = e->taken_ms, .gap = e->gap };
    servo_rauto_angle(&s.ra.run, &a);
}

void rauto_supply(const servo_test_reading_t *r)
{
    if (r == NULL || !servo_rauto_running(&s.ra.run) || lim_no_pd()) {
        return;
    }
    /* The comparison's ask: the session is idle and switches nothing.  A
     * reading from before it may be of the session's own off and on. */
    const bool asks = s.ra.run.phase == SERVO_RAUTO_PH_ASK_SERVO;
    if (asks ? !s.ra.sup_watch || !s.ra.sup_online
                   || (int32_t)(r->taken_ms - s.ra.run.phase_ms) <= 0
             : servo_rauto_programming(&s.ra.run)) {
        return;
    }
    if (!s.ra.sup_watch) {
        s.ra.sup_watch  = true;
        s.ra.sup_online = r->online;
        s.ra.sup_out    = r->online && r->output;
        s.ra.sup_v      = r->set_v;
        s.ra.sup_i      = r->set_i;
        return;
    }
    servo_test_abort_t why = SERVO_TEST_AB_NONE;
    bool changed = false;
    if (!s.ra.sup_online) {
        changed = r->online;
    } else if (!r->online) {
        why = SERVO_TEST_AB_SUPPLY_LOST;
    } else if (s.ra.sup_out && r->trip != 0u) {
        why = SERVO_TEST_AB_TRIPPED;
    } else if (s.ra.sup_out && !r->output) {
        why = SERVO_TEST_AB_SUPPLY_OFF;
    } else if (asks) {
        return;                     /* its set points are the session's */
    } else if (r->output != s.ra.sup_out
               || fabsf(r->set_v - s.ra.sup_v) > 0.005f
               || fabsf(r->set_i - s.ra.sup_i) > 0.0005f) {
        changed = true;             /* switched on from off, or set anew */
    }
    if (changed) {
        servo_rauto_supply_changed(&s.ra.run, test_now());
        ra_step();
        ra_ended();
    } else if (why != SERVO_TEST_AB_NONE) {
        rauto_end_now(why);
    }
}

void rauto_begin(void)
{
    ui_hold_spend(&s.ra.hold);          /* its flash runs on */
    s.ra.down = false;
    s.ra.note = NULL;
    ++s.ctrl_rev;
    ++s.arm_rev;
    if (rauto_hold_blocked(NULL) != NULL) {
        return;
    }
    /* The PD mini to 5.0V before the steps switch it on. */
    if (!rsup_begin()) {
        s.ra.note = TR(SV_RUN_PD_SET);
        return;
    }
    /* The settings as they read now: the run starts on these whatever
     * changes while the steps take their time. */
    ra_cfg(&s.ra.cfg);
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
    const servo_run_cfg_t *c = svs_run_cfg();
    const servo_grav_t g = svs_grav_now();
    s.ra.lined = false;
    if (c == NULL || !c->angle.own || !c->ask_move
        || g.state != (uint8_t)SERVO_GRAV_OK
        || !servo_line_set(&s.nod_line, 90.0f * (float)s.nod_axis, g.g,
                           s.nod_neg)) {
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
    s.ra.note = rauto_blocked();
    if (s.ra.note != NULL) {
        return false;
    }
    /* The settings the hold fired on; the output's line as it reads now,
     * with the port's pulse the steps switched on. */
    servo_rauto_cfg_t c = s.ra.cfg;
    nr_run_lines(c.output, sizeof(c.output), NULL, 0u, NULL);
    c.from_us = svs_out_us();
    if (!servo_rauto_start(&s.ra.run, &c, test_now())) {
        s.ra.note = TR(RA_REFUSED);
        return false;
    }
    svs_run_went();
    s.ra.changes   = s.changes;
    s.ra.sup_watch = false;
    ra_line_begin();
    if (!nr_begin()) {      /* a node port without its stream */
        servo_rauto_abort(&s.ra.run, SERVO_TEST_AB_SNODE_LOST, test_now());
    }
    s.ra.fam = c.family;
    lim_seam_begin(c.family);
    if (!lim_no_pd()) {
        servo_test_reading_t r;
        memset(&r, 0, sizeof(r));
        if (s.have_sup) {
            r = test_reading_of(&s.sup);
        }
        rauto_supply(&r);
    }
    test_tell();
    stop_sweep();
    s.ra.seen   = true;
    s.ra.file   = 0;
    s.ra.report = false;
    s.ra.off    = !settings_get_bool(SET_LOG_USER);
    close_panels();
    lim_seam_close_pages();
    servo_invalidate();
    return true;
}

void rauto_frame(float dt_s)
{
    if (s.ra.down) {
        ++s.arm_rev;
        /* A row that turns red under the hold drops it: the hold fires
         * only on a bench that may start. */
        if (rauto_hold_blocked(NULL) != NULL && ui_hold_leave(&s.ra.hold)) {
            s.ra.down = false;
        } else if (ui_hold_tick(&s.ra.hold, dt_s)) {
            s.ra.down = false;      /* the press is spent, taken or not */
            (void)servo_run_start(&s.ra.hold);
        }
    }
    if (ui_hold_flashing(&s.ra.hold)) {
        ui_hold_flash_step(&s.ra.hold, dt_s);
        ++s.arm_rev;                    /* the frames of the flash */
    }
    if (s.fn == SERVO_FN_RAUTO && svs_seq_busy()
        && svs_seq_frame(rauto_hold_blocked(NULL))) {
        const bool ok = ra_start();
        svs_seq_started(ok, s.ra.note);
    }
    ra_poll();
    ra_step();
    ra_ended();
    if (servo_rauto_restore(&s.ra.run) && !s.ra.leaving) {
        /* The programmer's servo after the run: RESTORE goes once a read
         * shows the values before the run, or values the run did not
         * leave. */
        servo_rauto_servo_t sv;
        memset(&sv, 0, sizeof(sv));
        ra_servo(s.ra.run.cfg.family, &sv);
        servo_rauto_servo_seen(&s.ra.run, &sv);
    }
    const uint32_t sig = rauto_sig();
    if (sig != s.ra.sig) {
        s.ra.sig = sig;
        if (rauto_shown()) {
            ++s.ctrl_rev;
        }
    }
}
