/**
 * @file
 * @brief What the panel tells the SERVO screen and takes from it.
 *
 * What the panel tells the SERVO screen and takes from it: the bench's
 * arm and disarm, a stop, the command collected, the servo's feedback,
 * the output encoder, the servo rail's meter and the supply's samples,
 * the link, the drive target and the bound pins; and the readings the
 * panel and the tests ask of the screen.  The state and the seam are
 * servo_screen_int.h and servo_screen_core_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_end_ask.h"
#include "servo_screen.h"
#include "servo_screen_test.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "imu.h"
#include "out_bind.h"
#include "outputs.h"
#include "prog5v_box.h"
#include "servo_limrun.h"
#include "servo_node_drive.h"
#include "servo_node_target.h"
#include "ui_plot.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"
#include "servo_node_ready.h"

/** @brief What the panel told the screen last (svs_told()). */
static svs_told_t s_told;

/** @brief What this file makes of it. */
typedef struct {
    int       q_enc;    /**< the encoder's angle as drawn, in hundredths  */
    int       q_deg;    /**< the position as drawn, in tenths             */
    int32_t   cur_key;  /**< what the CURRENT row shows, as one number
                             (cur_key_of()), so a changed digit repaints its
                             value and not the card                       */
    uint32_t  node_wins; /**< the node channel packets plotted to,
                              servo_node_drive_wins()                     */
    uint16_t  node_period_ms; /**< the node stream's period the plot's
                              points are at, ms; 0 none                   */
    uint8_t   feed_node; /**< the node port the power plot's samples are of,
                              0 the local meter's                         */
    ui_plot_t power;    /**< the servo rail's power plot, from its meter
                             (svs_rail_now())                             */
    /** @brief The rbmod carrier's PROG 5V, from the channel that watches it
     *  (prog5v_box_last()): the plot of LIVE, SWEEP and RUDDER while the
     *  servo is on the carrier's programming port; the PROG 5V box s.p5
     *  adds its points as it ticks. */
    ui_plot_t p5_power;
    servo_node_line_t line; /**< the angle node's gravity, and the hinge line
                             a run measures about (servo_node_line.h)     */
} link_state_t;

/** @brief The one instance. */
static link_state_t s_link;

const svs_told_t *svs_told(void)
{
    return &s_told;
}

void svs_told_reset(void)
{
    memset(&s_told, 0, sizeof(s_told));
    memset(&s_link, 0, sizeof(s_link));
    s_told.drive_pin = SERVO_SCREEN_NO_PIN;
    s_told.surfaces  = true;
    s_told.link_up   = true;    /* until the panel says otherwise */
    s_told.source    = SERVO_SOURCE_MODEL;  /* likewise */
    s_link.cur_key   = CUR_KEY_NONE;
    /* The rail's plot and the PROG 5V's: the same series, time base and
     * scales (PS_*, servo_screen_core_int.h).  The box adds the PROG 5V's
     * points as it ticks. */
    _Static_assert(PS_COUNT == 3 && PROG5V_PLOT_COLS >= LCARD_W - 20,
                   "the rail's plot is the PROG 5V plots' V, A and W, "
                   "as wide as LIMIT RUN's column");
    prog5v_box_plot_init(&s_link.power);
    prog5v_box_plot_init(&s_link.p5_power);
}

ui_plot_t *svs_rail_plot(void)
{
    return &s_link.power;
}

ui_plot_t *svs_p5_plot(void)
{
    return &s_link.p5_power;
}

uint16_t svs_plot_period_ms(void)
{
    return s_link.node_period_ms;
}

servo_node_line_t *svs_node_line(void)
{
    return &s_link.line;
}

void svs_enc_drop(void)
{
    s_told.enc_valid = false;
}

void servo_screen_cancel_arm(void)
{
    /*
     * A stop latched, so a hold under way is abandoned and an arm it has
     * already produced is dropped.
     *
     * The command is dealt with first and on its own account.  A hold that
     * completed and whose finger has since lifted leaves nothing held and
     * nothing counting -- the release cleared both -- while its arm is still
     * waiting to be read, and that is precisely the one that would be
     * forwarded a frame later and clear the latch the stop had just set.
     */
    bool changed = false;
    /* Counted: a question about the live output stands only while this
     * count is the one it was asked under (ask_stands()). */
    ++s_told.stops;
    svs_run_stopped();
    /* The stop ends the arm on its way too, and an armed bench is on its
     * way down from here.  A run ends, and START TEST's hold with it; the
     * value shown stays where the run last drove the servo, as after any
     * disarm, rather than at the rest a run's end on a live bench releases
     * to. */
    svs_arm_leave(SERVO_TEST_AB_STOP);
    test_end_now(SERVO_TEST_AB_STOP);
    rauto_cancel();
    ea_cancel();
    if (test_hold_begun() || lim_hold_begun()) {
        test_hold_drop();
        lim_hold_drop();
        ++s.test_rev;
    }
    if (s.pending.kind == SERVO_CMD_ARM) {
        s.pending.kind = SERVO_CMD_NONE;
        changed = true;
    }
    if (svs_arm_stop()) {
        changed = true;
    }
    if (changed) {
        ++s.arm_rev;
    }
    /* PROG 5V ON's hold too: the stop cuts the ports' 5V as well. */
    if (s.p5.hold.held_s > 0.0f) {
        prog5v_box_cancel(&s.p5);
        ++s.power_rev;
    }
    /* And the two warnings' holds: a voltage past a standard servo's rating
     * or a profile that can destroy one is not applied by a hold the stop
     * interrupted.  The warnings stay open; a new hold applies them. */
    /* An APPLY being pressed -- a tap on the question as well as a hold --
     * is let go of: its release must not apply a set point after the stop. */
    if (s.ov_have && (s.ov_pressed == OP_ASK_APPLY
                      || s.ov_pressed == OP_WARN_APPLY
                      || s.ov_pressed == OP_TEST_START
                      || s.ov_pressed == OP_LIM_START)) {
        s.ov_have    = false;           /* the press is over, as ov_let_go() */
        s.ov_pressed = OP_NONE;
        ++s.ctrl_rev;
    }
    if (s.ask.down || s.warn.down) {
        ui_hold_reset(&s.ask.hold);
        ui_hold_reset(&s.warn.hold);
        s.ask.down  = false;
        s.warn.down = false;
        ++s.ask.rev;
        ++s.warn.rev;
    }
    /*
     * And nothing is being held any more.  The armed state need not have
     * moved -- a bench that was not armed is stopped just the same, and the
     * panel centers the surface either way -- so this cannot wait for that
     * edge: the rings would go on pulsing, and the next change of profile,
     * trim or travel would say the released position again.
     */
    if (s.driving) {
        s.driving = false;
        ++s.ctrl_rev;
    }
    /* Nor is what the knob found before the stop: a withdrawal after it
     * puts back no drive, while the screen still reads the bench as armed. */
    svs_knob_no_drive();
    /* A position not yet taken would be sent after the stop. */
    svs_drop_motion();
    svs_drag_end();
    stop_sweep();
}

bool servo_screen_take(servo_cmd_t *out)
{
    if (out == NULL || s.pending.kind == SERVO_CMD_NONE) {
        return false;
    }
    *out = s.pending;
    /* Every function's command names the S.BUS servo the screen drives. */
    out->sbus_id = svs_sbus_id();
    s.pending.kind = SERVO_CMD_NONE;
    svs_knob_taken();
    return true;
}

void servo_screen_feedback(uint16_t position_us, float current_a, bool valid)
{
    const float deg = us_to_deg(position_us);

    /*
     * A reading counts as new only if it is drawn differently: compare at
     * the precision shown, tenths of a degree.  Feedback arrives at the
     * poll rate whether or not the servo moved, and a revision bump per
     * reading would repaint the 488x418 card at that rate and never reach
     * the grip's clipped repaint.  The current is not drawn from here: the
     * CURRENT row reads what feeds the servo (svs_feed_rail()).
     */
    (void)current_a;
    const int q_deg = (int)(deg * 10.0f + (deg >= 0.0f ? 0.5f : -0.5f));
    const bool same = valid && s_told.have_feedback && q_deg == s_link.q_deg;

    s_told.measured_deg  = deg;
    s_told.have_feedback = valid;
    /*
     * The arm is drawn where the servo reports it, with no easing: easing
     * would add the screen's lag to the servo's, and the two are
     * indistinguishable when drawn.  The smoothing in tick() applies only
     * while nothing is reporting.
     */
    if (valid) {
        s.shown_deg = deg;
        /*
         * Paused, the servo is held where it is, and it goes on moving while
         * the HOLD is on its way and while it settles on the output held:
         * the angle a changed profile says again (reissue()) is the one it
         * reports, not the one it had at the tap.
         */
        if (svs_paused()) {
            const uint16_t was = svs_deg_to_us(s.commanded_deg);
            s.commanded_deg = clamp_travel(deg);
            if (svs_deg_to_us(s.commanded_deg) != was) {
                ++s.dial_rev;       /* COMMANDED shows it */
            }
        }
    }
    if (!same) {
        s_link.q_deg = q_deg;
        ++s.dial_rev;
    }
}

void servo_screen_encoder(const servo_test_enc_t *e)
{
    if (e == NULL) {
        return;
    }
    /* A reading that was queued before the link went down is not the
     * angle now. */
    const servo_test_enc_t none = { .valid = false, .taken_ms = test_now() };
    if (!s_told.link_up) {
        e = &none;
    }
    servo_test_enc_t about;
    if (enc_src() == SERVO_ANGLE_NODE) {
        servo_line_reading(&s_link.line, e);
        if (s_link.line.on) {
            servo_line_enc(&s_link.line, e, &about);
            e = &about;
        }
    }
    s_told.enc_valid     = e->valid;
    s_told.enc_no_magnet = !e->valid && e->no_magnet;
    if (e->valid) {
        s_told.enc_raw   = e->raw;
        s_told.enc_exact = e->exact;
        s_told.enc_deg   = e->deg;
    }
    rudder_angle();
    test_feed_encoder(e);
    lim_feed_encoder(e);
    rauto_angle(e);
    test_tell();
    /* Redrawn only when the digits change: hundredths of a degree. */
    const int q = e->valid ? (int)lroundf(enc_deg_now() * 100.0f) : 0x7FFF;
    if (q != s_link.q_enc) {
        s_link.q_enc = q;
        ++s.dial_rev;           /* MEASURED shows it */
    }
}

/* @p x in units of 1/@p per, rounded half away from zero, for the digits of
 * a reading; held to +-10^8 so the count fits whatever the float holds. */
int32_t svs_fixed_of(float x, float per)
{
    const float q = x * per;
    if (!(q > -1.0e8f)) {
        return -100000000;
    }
    if (!(q < 1.0e8f)) {
        return 100000000;
    }
    return (int32_t)lroundf(q);
}

/*
 * The servo rail as its meter reads it.  With the INA3221 as the meter, its
 * last CH1 window: the mean bus voltage at the load side of the shunt, the
 * mean current and their product.  Otherwise the supply's last sample, which
 * is the PD mini's reading or the model's.  Only what arrived: a quantity
 * with no reading is not ok and is drawn as dashes and as a gap.
 */
rail_t svs_rail_now(void)
{
    rail_t r;
    memset(&r, 0, sizeof(r));
    /* A node target: the port's own readings from the node. */
    if (node_ready_rail(&r)) {
        return r;
    }
    if (s_told.source == SERVO_SOURCE_INA3221) {
        if (!s_told.have_win || !s_told.link_up) {
            return r;
        }
        r.v_ok    = s_told.win.voltage;
        r.i_ok    = s_told.win.current;
        r.v       = (float)s_told.win.mean_mv / 1000.0f;
        r.i       = (float)s_told.win.mean_ma / 1000.0f;
        r.p       = r.v * r.i;
        r.clipped = r.i_ok && (s_told.win.clip_hi || s_told.win.clip_lo);
        const int32_t ma = s_told.win.mean_ma;
        r.q_a     = (ma >= 0) ? (ma + 5) / 10 : -((5 - ma) / 10);
        return r;
    }
    if (!s_told.have_sup || !s_told.sup.online) {
        return r;
    }
    /* A reading that is not a number is no reading. */
    r.v_ok = (s_told.sup.ok & SUPPLY_OK_VOLTAGE) != 0u
             && isfinite(s_told.sup.v);
    r.i_ok = (s_told.sup.ok & SUPPLY_OK_CURRENT) != 0u
             && isfinite(s_told.sup.i);
    r.v    = s_told.sup.v;
    r.i    = s_told.sup.i;
    r.p    = s_told.sup.p;
    r.q_a  = r.i_ok ? svs_fixed_of(s_told.sup.i, 100.0f) : 0;
    return r;
}

/**
 * @brief The CURRENT row's key, compared from frame to frame so the row is
 *        drawn again only when its text changes.
 * @param r the rail's reading
 * @return twice the current in hundredths of an amp, plus 1 when clipped;
 *         CUR_KEY_NONE without a current
 */
static int32_t cur_key_of(const rail_t *r)
{
    return r->i_ok ? r->q_a * 2 + (r->clipped ? 1 : 0) : CUR_KEY_NONE;
}

void svs_cur_follow(void)
{
    const rail_t r = svs_feed_rail();
    const int32_t key = cur_key_of(&r);
    if (key != s_link.cur_key) {
        s_link.cur_key = key;
        ++s.cur_rev;
    }
}

/**
 * @brief One point of the plot from the meter's reading: a quantity that did not
 *        arrive is a gap, not a zero.
 */
/**
 * @brief The plot follows the target's meter: a change between the local
 *        meter and a node port, or from one node port to another, starts
 *        the trace again, so no servo's history holds another's samples.
 */
static void feed_follow(void)
{
    const uint8_t k = (uint8_t)servo_node_target();
    if (k != s_link.feed_node) {
        s_link.feed_node = k;
        ui_plot_clear(&s_link.power);
        ++s.power_rev;
    }
}

/**
 * @brief Adds one sample of the target's rail (voltage, current, power) to
 *        the power plot, after starting it again on a change of meter.
 *        A node target's samples come with the node's channel packets
 *        alone (servo_screen_node_frame()), never at a local meter's pace.
 * @param node The sample is a new node channel packet's.
 */
static void rail_plot(bool node)
{
    feed_follow();
    if ((servo_node_target() != 0u) != node) {
        return;
    }
    const rail_t r = svs_rail_now();
    const float v[PS_COUNT] = {
        r.v_ok ? r.v : NAN,
        r.i_ok ? r.i : NAN,
        (r.v_ok && r.i_ok) ? r.p : NAN,
    };
    ui_plot_push(&s_link.power, v);
    ui_plot_update_scales(&s_link.power, PROG5V_PLOT_COLS);
    ++s.power_rev;
}

/**
 * @brief Gives the servo test the supply's reading.
 * @param st the supply's state
 * @return the reading
 */
servo_test_reading_t test_reading_of(const supply_state_t *st)
{
    servo_test_reading_t r;
    memset(&r, 0, sizeof(r));
    r.v        = st->v;
    r.i        = st->i;
    r.set_v    = st->set_v;
    r.set_i    = st->set_i;
    r.mode     = (uint8_t)st->mode;
    r.output   = st->output;
    r.online   = st->online;
    r.ok       = (st->ok & (SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT))
                 == (SUPPLY_OK_VOLTAGE | SUPPLY_OK_CURRENT);
    r.trip     = st->trip;
    r.samples  = st->samples;
    /* Stamped where the panel had it; a sample without a stamp at its
     * arrival. */
    r.taken_ms = st->stamped ? st->taken_ms : test_now();
    return r;
}

/**
 * @brief One sample of the supply: for a restore that waits for the output's
 *        OFF, for the runs, and for the plot and the CURRENT row while the
 *        supply is the rail's meter.
 * @param st the sample; not NULL
 * @param in_force it was taken under the meter in force, and not under one
 *                 replaced since
 */
static void supply_sample(const supply_state_t *st, bool in_force)
{
    s_told.sup = *st;
    s_told.have_sup = true;
    /* The run's reading; the supply's state alone in a run on the
     * INA3221. */
    const servo_test_reading_t r = test_reading_of(st);
    test_feed_supply(st, &r);
    /* The carrier's port runs from the PROG 5V: the servo rails' PD mini
     * is no supply of the run there. */
    if (!lim_no_pd()) {
        lim_feed_supply(&r);
        rauto_supply(&r);
    }
    test_tell();
    /* The line, the plot and the CURRENT row are the supply's while it is
     * the rail's meter; with the INA3221 as the meter they are fed by its
     * windows (servo_screen_window()). */
    if (s_told.source == SERVO_SOURCE_INA3221) {
        return;
    }
    if (in_force) {
        rail_plot(false);
    } else {
        /* The supply's last reading all the same, on the line and in the
         * row; no point of a trace that began after it was taken. */
        ++s.power_rev;
    }
    svs_cur_follow();
}

/**
 * @brief The meter @p id as decided at change count @p changes, unless the
 *        meter in force was decided at a later one: the snapshot, the windows
 *        and the supply's samples reach the render task on three paths, and
 *        each can be the oldest.
 * @param id the meter
 * @param changes how many times the meter had changed when it was decided; it
 *                wraps
 * @return whether @p id is the meter in force
 */
static bool source_take(servo_source_id_t id, uint32_t changes)
{
    const int32_t ahead = s_told.have_changes
                              ? (int32_t)(changes - s_told.changes) : 0;
    if (ahead < 0) {
        return false;
    }
    test_meter_follow(id, changes);
    lim_meter_follow(id, changes);
    rauto_meter_follow(id, changes);
    s_told.have_changes = true;
    s_told.changes      = changes;
    /* More than one change ahead: changes went by unseen, and another meter
     * may have been the rail's in between, whatever the meter is called on
     * both sides of them. */
    const bool skipped = ahead > 1;
    if (id == s_told.source && !skipped) {
        return true;
    }
    const bool was_ina = (s_told.source == SERVO_SOURCE_INA3221);
    const bool now_ina = (id == SERVO_SOURCE_INA3221);
    s_told.source = id;
    if (was_ina != now_ina && wb_task() != UI_WB_LIVE) {
        ++s.ctrl_rev;           /* the Stall threshold line names a range */
    }
    if (was_ina != now_ina || skipped) {
        /* The two meters do not agree, and the label names one of them:
         * the trace starts again with the meter it is labelled with. */
        ui_plot_clear(&s_link.power);
        ++s.power_rev;
    }
    if (skipped) {
        /* And a window kept from before them is not this meter's. */
        s_told.have_win = false;
    }
    svs_cur_follow();
    return true;
}

void servo_screen_source(servo_source_id_t id, uint32_t changes)
{
    (void)source_take(id, changes);
}

void servo_screen_source_why(servo_source_why_t why)
{
    s_told.src_why = why;
}

void servo_screen_source_dropped(servo_source_why_t why, uint32_t at)
{
    if (why == SERVO_SOURCE_WHY_NONE) {
        return;
    }
    if (!s_told.have_drop || (int32_t)(at - s_told.drop_at) > 0) {
        s_told.have_drop = true;
        s_told.drop_why  = why;
        s_told.drop_at   = at;
    }
}

void servo_screen_supply(const supply_state_t *st)
{
    if (st != NULL) {
        supply_sample(st, true);
    }
}

void servo_screen_supply_at(const supply_state_t *st, servo_source_id_t id,
                            uint32_t changes)
{
    if (st != NULL) {
        supply_sample(st, source_take(id, changes));
    }
}

void servo_screen_window(const sense_link_win_t *w, servo_source_id_t id,
                         uint32_t changes)
{
    /* A window that was queued before the link went down is not the rail's
     * reading now, and neither is one taken under a meter that has been
     * replaced since. */
    if (w == NULL || !s_told.link_up || !source_take(id, changes)) {
        return;
    }
    s_told.win      = *w;
    s_told.have_win = true;
    if (s_told.source != SERVO_SOURCE_INA3221) {
        return;
    }
    {
        /* The runs' reading, stamped where the panel had it. */
        const servo_test_win_t tw = {
            .number   = w->number,
            .current  = w->current,
            .voltage  = w->voltage,
            .clipped  = w->clipped,
            .mean_ma  = w->mean_ma,
            .max_ma   = w->max_ma,
            .min_ma   = w->min_ma,
            .mean_mv  = w->mean_mv,
            .min_mv   = w->min_mv,
            .taken_ms = w->stamped ? w->taken_ms : test_now(),
        };
        test_feed_window(&tw);
        /* A node port's runs read the node's windows (nr_frame()). */
        if (!nr_on()) {
            lim_feed_window(&tw);
            rauto_feed_window(&tw);
        }
        test_tell();
    }
    rail_plot(false);
    svs_cur_follow();
}

int servo_screen_power_points(void) { return s_link.power.filled; }

/**
 * @brief Returns a sample of the power plot.
 * @param series the series
 * @param back samples back from the newest
 * @return the sample in the series' unit
 */
float servo_screen_power_sample(int series, int back)
{
    return ui_plot_sample(&s_link.power, series, back);
}

uint16_t servo_screen_commanded(void)
{
    return svs_deg_to_us(s.commanded_deg);
}

bool servo_screen_log_pulse(uint16_t *us)
{
    if (us == NULL || prog_holds()) {
        return false;   /* a session holds the port: no pulse is on it */
    }
    *us = svs_deg_to_us(s.commanded_deg);
    return true;
}

bool servo_screen_log_angle(float *deg)
{
    if (deg == NULL || !enc_shown()) {
        return false;
    }
    *deg = enc_deg_now();
    return true;
}

const ui_keypad_t *servo_screen_keypad(void)
{
    return &s.kp;
}

const char *servo_screen_commanded_text(void)
{
    static char text[16];

    if (prog_holds()) {
        /* A session holds the port: no pulse is on it. */
        return "---";
    }
    snprintf(text, sizeof(text), "%uus",
             (unsigned)svs_deg_to_us(s.commanded_deg));
    return text;
}

uint16_t servo_screen_drawn(void) { return svs_deg_to_us(s.shown_deg); }

uint16_t servo_screen_frame_hz(void) { return s.frame_hz; }

/**
 * @brief Returns the name of the servo type in force.
 * @return the name
 */
const char *servo_screen_type_name(void) { return type()->name; }

void servo_screen_rate(servo_rate_state_t st, uint16_t hz)
{
    if (st == s_told.rate_st && hz == s_told.rate_hz) {
        return;
    }
    s_told.rate_st = st;
    s_told.rate_hz = hz;
    ++s.sl_rev;         /* the hub list's OUTPUT heading says it */
}

void servo_screen_set_commanded(float deg)
{
    (void)svs_command(deg);
}

void servo_screen_set_link(bool up)
{
    if (s_told.link_up && !up) {
        test_end_now(SERVO_TEST_AB_LINK);
        /* The encoder's last angle is not the horn's now: the dashes, and
         * no ENC CENTER from it, until a reading arrives with the link. */
        const servo_test_enc_t none = { .valid = false,
                                        .taken_ms = test_now() };
        s_told.enc_valid     = false;
        s_told.enc_no_magnet = false;
        test_feed_encoder(&none);
        if (s_link.q_enc != 0x7FFF) {
            s_link.q_enc = 0x7FFF;
            ++s.ctrl_rev;
        }
        /* And the INA3221's last window is not the rail's reading now: the
         * dashes in the row and on the line while it is the meter. */
        s_told.have_win = false;
        if (s_told.source == SERVO_SOURCE_INA3221) {
            ++s.power_rev;
        }
        svs_cur_follow();
        /*
         * A sweep or a pause: the far end stops a sweep and lets a hold go
         * 500ms after the last write it heard, and the surfaces rest.  The
         * screen ends them as well and draws the output at rest, so nothing
         * stays PAUSED over an output that has gone, and the next tap starts
         * a sweep rather than resuming one.
         */
        /* And one not yet taken is not sent once the link is back. */
        if (!servo_cmd_survives_link_loss(&s.pending)) {
            s.pending.kind = SERVO_CMD_NONE;
            svs_sweep_no_undo();
        }
        if (svs_sweep_under_way()) {
            svs_sweep_forget();
            s.driving       = false;
            if (!s_told.have_feedback) {
                s.shown_cmd = (float)OUT_SPAN / 2.0f;
                s.shown_deg = us_to_deg_f(svs_cmd_to_us(s.shown_cmd));
            }
            s.commanded_deg = clamp_travel(s.shown_deg);
            ++s.ctrl_rev;
        }
        /* A node port's run steps on without the local IOmcu, while the
         * screen above has ended its sweep and drive: it ends with them,
         * SAFE to the node, so the node never moves behind a screen that
         * shows it stopped. */
        if (servo_node_target() != 0u
            && svs_arm_stops()) {
            svs_ask_disarm();
        }
    }
    s_told.link_up = up;
}

void servo_screen_set_enc_held(bool held)
{
    s_told.enc_held = held;
}

void servo_screen_set_imu_axis(uint8_t axis, bool neg)
{
    s_told.imu_axis = axis;
    s_told.imu_neg  = neg;
}

void servo_screen_set_imu_zero(uint32_t gen)
{
    s_told.imu_zero_gen = gen;
}

void servo_screen_set_imu_settle(uint32_t ms)
{
    s_told.imu_settle_ms = ms;
}

void servo_screen_set_node_axis(uint8_t axis, bool neg)
{
    s_told.nod_axis = axis;
    s_told.nod_neg  = neg;
}

void servo_screen_set_node_zero(uint32_t gen)
{
    s_told.nod_zero_gen = gen;
}

void servo_screen_set_node_settle(uint32_t ms)
{
    s_told.nod_settle_ms = ms;
}

const char *svs_angle_text(char *buf, size_t n, float deg, bool plus)
{
    if (enc_wireless()) {
        return imu_deg_text(buf, n, deg, plus);
    }
    if (buf != NULL && n > 0u) {
        snprintf(buf, n, plus ? "%+.1f" : "%.1f", (double)deg);
    }
    return buf;
}

void servo_screen_set_drive(uint8_t target, uint8_t gpio, bool pwm)
{
    if (target == 0u || target == SERVO_SCREEN_TARGET_UNKNOWN
        || target == SERVO_SCREEN_TARGET_NO_LINK) {
        gpio = SERVO_SCREEN_NO_PIN;
        pwm  = false;
    }
    if (target != s_told.drive_target || gpio != s_told.drive_pin
        || pwm != s_told.drive_pwm) {
        s_told.drive_target = target;
        s_told.drive_pin    = gpio;
        s_told.drive_pwm    = pwm;
        ++s.ctrl_rev;
    }
}

void servo_screen_set_pins(uint64_t gpio_mask, bool known)
{
    if (gpio_mask != s_told.pins || known != s_told.pins_known) {
        s_told.pins = gpio_mask;
        s_told.pins_known = known;
        ++s.ctrl_rev;
    }
}

void servo_screen_set_pin_protocol(uint8_t proto)
{
    if (proto != s_told.pin_proto) {
        s_told.pin_proto = proto;
        ++s.ctrl_rev;
    }
}

void servo_screen_set_sbus_counts(bool known, uint16_t frames,
                                  uint16_t not_sent)
{
    if (known != s_told.sbus_known
        || (known && (frames != s_told.sbus_frames
                      || not_sent != s_told.sbus_not_sent))) {
        s_told.sbus_known    = known;
        s_told.sbus_frames   = known ? frames : 0u;
        s_told.sbus_not_sent = known ? not_sent : 0u;
        ++s.ctrl_rev;
    }
}

void servo_screen_set_sbus_scale_old(bool old)
{
    if (old != s_told.sbus_scale_old) {
        s_told.sbus_scale_old = old;
        ++s.ctrl_rev;
    }
}

bool svs_sbus_bound(void)
{
    return settings_get_int(SET_SERVO_TARGET) == 0 && s_told.pins_known
           && s_told.pin_proto < OUTBIND_PROTOS
           && outbind_protos()[s_told.pin_proto].driver == OUT_DRIVER_SBUS;
}

uint8_t svs_sbus_id(void)
{
    return svs_sbus_bound() ? (uint8_t)(settings_get_int(SET_SBUS_ID) + 1)
                            : 0u;
}

void servo_screen_set_surfaces(bool any)
{
    if (any == s_told.surfaces) {
        return;
    }
    s_told.surfaces = any;
    ++s.ctrl_rev;                       /* SWEEP greys or comes back */
}

void servo_screen_sweep_refused(void)
{
    svs_sweep_no_undo();        /* no undo across a notification */
    /* Nothing bound to sweep: no start comes, nothing moves, and nothing
     * is driven for a change of profile to say again. */
    if (svs_sweeping() || svs_paused()) {
        servo_screen_drive_refused();
    }
}

void servo_screen_drive_refused(void)
{
    svs_sweep_no_undo();
    stop_sweep();
    s.driving = false;
    s.commanded_deg = clamp_travel(s.shown_deg);
    ++s.ctrl_rev;
}

void servo_screen_set_knob(bool answers)
{
    if (answers != s_told.knob_answers) {
        s_told.knob_answers = answers;
        ++s.ctrl_rev;                   /* RUDDER's step keys go or come */
    }
}

void servo_screen_node_frame(void)
{
    /* The node's readings move with its stream, not with a supply sample
     * or a window of the local IOmcu. */
    feed_follow();
    if (servo_node_target() != 0u) {
        /* One point a channel packet, none twice for the same packet.  The
         * plot's time base is the stream's period: a change of it (20 or
         * 10 packets a second) starts the trace again, so no trace mixes
         * two time bases. */
        const uint32_t wins = servo_node_drive_wins();
        if (wins != 0u && wins != s_link.node_wins) {
            s_link.node_wins = wins;
            const uint16_t per = servo_node_drive_period_ms();
            if (per != s_link.node_period_ms) {
                s_link.node_period_ms = per;
                ui_plot_clear(&s_link.power);
            }
            rail_plot(true);
        }
        svs_cur_follow();
    }
}

void servo_screen_clock(uint32_t now_ms)
{
    s_told.now_ms   = now_ms;
    s_told.have_now = true;
}
