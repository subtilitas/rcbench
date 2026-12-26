/**
 * @file
 * @brief The servo bench screen.
 *
 * The horn is the control: dragging the drawn arm commands the servo, and
 * the arm is drawn at the measured position, so a servo that is slow, stuck
 * or fighting a linkage lags the finger by that much.
 *
 * The SERVO hub and its function screens share this state and these hooks
 * (servo_screen.h); servo_fn.c is their ui_screen_t tables, servo_hub.c the
 * hub's tiles, servo_footer.c the footer and the PORT button, and
 * servo_lists.c the SETTINGS lists.  The function screens draw on the
 * workbench's tasks (ui_workbench.h, the strip never drawn): the TEST page
 * is servo_workbench.c; the pages of rows and the panels they open are
 * servo_settings_panel.c; the state and the layout the files share are
 * servo_screen_int.h.  This file is the state, the profiles, the command
 * and the screen's hooks; the sweep and the frame step are
 * servo_screen_sweep.c, what the panel reports servo_screen_link.c, the
 * presses servo_screen_touch.c and the drawing servo_screen_draw.c, with
 * servo_screen_core_int.h between them.
 *
 * A type or a frame rate that can destroy a servo not made for it -- a
 * heli profile, anything above 60Hz -- is applied only after a warning
 * held for two seconds, and is never kept past a restart.
 *
 * START TEST, on TEST's AUTOMATIC TEST card, runs the automatic test
 * (servo_test.h): the screen hands it the supply's samples and the clock,
 * and does what it asks -- the servo's position, SUPPLY's set points and
 * output -- through the same paths a finger uses.  The run's code is
 * servo_test_panel.c.  HOLD 2s: ARM + START, in LIMIT RUN's footer, runs
 * the limit run (servo_limrun.h) the same way; its code is
 * servo_limit_panel.c.
 *
 * SPDX-License-Identifier: MIT
 */

#include "port_name.h"
#include "servo_end_ask.h"
#include "servo_screen.h"

#include <string.h>

#include "kst_panel.h"
#include "outputs.h"
#include "rx_cancel.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "servo_sweep.h"
#include "supply_screen.h"
#include "ui_keypad.h"
#include "ui_plot.h"
#include "ui_slider.h"
#include "ui_tabs.h"
#include "ui_textkey.h"
#include "ui_text.h"
#include "ui_value_gate.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run_int.h"

/*
 * The profiles the bench drives.  STANDARD PWM is the safe one and the one
 * every restart starts at.  The heli profiles are Rotorflight's for digital
 * cyclic and narrow-band tail servos: 1520us center, +/-700us, up to
 * 333Hz; and 760us center, +/-350us, up to 560Hz.
 */
/** @brief the frame rates of the STANDARD PWM, NARROW 760 and WIDE profiles, Hz */
static const uint16_t k_std_rates[]  = { 50, 60, 100, 150, 200, 250, 300, 333 };
/** @brief the frame rates of the HELI CYCLIC profile, Hz */
static const uint16_t k_cyc_rates[]  = { 50, 120, 200, 333 };
/** @brief the frame rates of the HELI TAIL 760 profile, Hz */
static const uint16_t k_tail_rates[] = { 200, 333, 560 };

/**
 * @brief Expands to the rate table and its length, the two members a profile
 *         starts with after its pulses.
 */
#define RATES(a) (a), (uint8_t)(sizeof(a) / sizeof((a)[0]))
const servo_type_t k_types[] = {
    { "STANDARD PWM",  1000, 1500, 2000, RATES(k_std_rates),  50,  0,   false },
    { "NARROW 760",    660,  760,  860,  RATES(k_std_rates),  50,  0,   false },
    { "WIDE",          800,  1500, 2200, RATES(k_std_rates),  50,  0,   false },
    { "HELI CYCLIC",   820,  1520, 2220, RATES(k_cyc_rates),  333, 333, true  },
    { "HELI TAIL 760", 410,  760,  1110, RATES(k_tail_rates), 560, 560, true  },
};
_Static_assert(sizeof(k_types) / sizeof(k_types[0]) == TYPE_COUNT,
               "TYPE_COUNT in servo_screen_int.h counts k_types");

/* The state, its type in servo_screen_int.h. */
servo_screen_state_t s;

/* ------------------------------------------------------------- conversions */

/**
 * @brief Each side of center runs to its own end: MIN, CENTER and MAX are set one
 * by one, so -90deg is MIN and +90deg is MAX however far each lies from
 * the center.
 * @param below true for the side from MIN to CENTER, false for CENTER to MAX
 * @return the pulse's change over that side's 90 degrees, us
 */
static float half_travel_us(bool below)
{
    return below ? (float)s.center_us - (float)s.min_us
                 : (float)s.max_us - (float)s.center_us;
}

float svs_deg_to_us_f(float deg)
{
    const float d = s.reverse ? -deg : deg;
    float us = (float)s.center_us + (float)s.trim_us
               + d / 90.0f * half_travel_us(d < 0.0f);
    if (us < (float)s.min_us) { us = (float)s.min_us; }
    if (us > (float)s.max_us) { us = (float)s.max_us; }
    return us;
}

uint16_t svs_deg_to_us(float deg)
{
    return (uint16_t)(svs_deg_to_us_f(deg) + 0.5f);
}

float us_to_deg_f(float us)
{
    const float off = us - (float)s.center_us - (float)s.trim_us;
    const float half = half_travel_us(off < 0.0f);
    if (half <= 0.0f) {
        return 0.0f;
    }
    const float d = off * 90.0f / half;
    return s.reverse ? -d : d;
}

/* The mapping in force now. */
servo_map_t svs_map_now(void)
{
    const servo_map_t m = { s.min_us, s.center_us, s.max_us, s.trim_us,
                            s.reverse, s.travel_deg };
    return m;
}

/* A command of @p m's range as a pulse, and a pulse as @p m's angle: what
 * svs_cmd_to_us() and us_to_deg_f() are for the mapping in force. */
float svs_map_cmd_to_us(const servo_map_t *m, float cmd)
{
    const unsigned below = (unsigned)m->center_us - (unsigned)m->min_us;
    const unsigned above = (unsigned)m->max_us - (unsigned)m->center_us;
    const float half = (float)((below > above) ? below : above);
    return (float)m->center_us - half + 2.0f * half * cmd / (float)OUT_SPAN;
}

float svs_map_us_to_deg(const servo_map_t *m, float us)
{
    const float off = us - (float)m->center_us - (float)m->trim_us;
    const float half = (off < 0.0f)
                       ? (float)m->center_us - (float)m->min_us
                       : (float)m->max_us - (float)m->center_us;
    if (half <= 0.0f) {
        return 0.0f;
    }
    float d = off * 90.0f / half;
    if (m->reverse) {
        d = -d;
    }
    if (d < -m->travel_deg) { d = -m->travel_deg; }
    if (d >  m->travel_deg) { d =  m->travel_deg; }
    return d;
}

/* A pulse as the far end's command, 0..OUT_SPAN of the range a command
 * carries, and back: the units it slews in. */
float svs_us_to_cmd(float us)
{
    uint16_t lo, hi;
    cmd_range(&lo, &hi);
    return (hi > lo) ? (us - (float)lo) * (float)OUT_SPAN / (float)(hi - lo)
                     : (float)OUT_SPAN / 2.0f;
}

float svs_cmd_to_us(float cmd)
{
    uint16_t lo, hi;
    cmd_range(&lo, &hi);
    return (float)lo + (float)(hi - lo) * cmd / (float)OUT_SPAN;
}

uint16_t svs_out_us(void)
{
    return s.have_feedback ? svs_deg_to_us(s.commanded_deg)
                           : (uint16_t)lroundf(svs_cmd_to_us(s.shown_cmd));
}

/*
 * The angle the pin drives on an armed bench while nothing commands it: the
 * outputs layer's rest for a surface, in the range a command carries.  The
 * midpoint of that range, so PULSE CENTER without the trim: 1500us for
 * STANDARD PWM, 760us for NARROW 760.
 */
float svs_rest_deg(void)
{
    return us_to_deg_f(
        svs_cmd_to_us((float)outputs_role_rest(OUT_ROLE_SURFACE)));
}


/*
 * RELEASE posted.  On an armed bench the pins go to every surface's rest,
 * so the value shown is that rest, as at an arm: a drag under way ends, the
 * value follows the rest through a change of profile (at_rest), and the
 * next input starts from it.  The horn is drawn towards it at SPEED.  While
 * the value is not live, and behind an arm or a disarm waiting to be taken,
 * which the release does not replace (post()), the value stays.
 */
void release(void)
{
    post(SERVO_CMD_RELEASE, 0);
    if (value_live() && s.pending.kind == SERVO_CMD_RELEASE) {
        s.dragging      = false;
        s.commanded_deg = svs_rest_deg();
        s.at_rest       = true;
    }
    ++s.ctrl_rev;
}

uint16_t svs_slew_of(int pct)
{
    if (pct >= 100) {
        return 0u;
    }
    if (pct < 1) {
        pct = 1;
    }
    return (uint16_t)((unsigned)SPEED_FULL_SPAN_S * (unsigned)pct / 100u);
}

void post(servo_cmd_kind_t kind, uint16_t us)
{
    /*
     * A pending disarm survives everything.  One command is held at a time,
     * so a position landing on top of a disarm would drive a bench somebody
     * has just asked to stop.
     */
    if (s.pending.kind == SERVO_CMD_DISARM && kind != SERVO_CMD_DISARM) {
        return;
    }
    /*
     * And an arm that has completed survives everything but a disarm.  The
     * application drains these between frames, so a hold that finishes in
     * tick() waits a frame to be read; a touch landing in that gap would
     * throw away two seconds of gesture and leave the bench unarmed with
     * nothing on screen to say why.
     */
    if (s.pending.kind == SERVO_CMD_ARM && kind != SERVO_CMD_DISARM
        && kind != SERVO_CMD_ARM) {
        return;
    }
    /* No ARM on a node target this screen does not drive, nor on an output
     * the receiver feeds, whatever mode asks: the local
     * outputs never stand in for it (servo_node_target.h). */
    if (kind == SERVO_CMD_ARM) {
        const char *node = servo_arm_refusal();
        if (node != NULL) {
            ui_router_set_alert(node);
            return;
        }
    }
    /* Any other command takes the horn from the drag's filter. */
    svs_drag_on_post(kind, us);
    /* A resume not yet taken stays one when the sweep is said again. */
    const bool resume = kind == SERVO_CMD_SWEEP
                        && s.pending.kind == SERVO_CMD_SWEEP
                        && s.pending.resume;
    /* And a start not yet taken stays the start, as it will be sent. */
    const bool carry = kind == SERVO_CMD_SWEEP
                       && s.pending.kind == SERVO_CMD_SWEEP
                       && s.start_rec.live
                       && s.pending.start_seq == s.start_rec.seq;
    /* Any command but the HOLD replaces the curve at the far end: what is
     * drawn stops being drawn on. */
    if (kind != SERVO_CMD_HOLD) {
        s.dr.on = false;
    }
    s.pending.kind       = kind;
    s.pending.value_us   = us;
    s.pending.resume     = resume;
    s.pending.from_pause = s.lineage;
    ++s.post_count;
    if (kind == SERVO_CMD_SWEEP) {
        ++s.start_seq;
        s.pending.start_seq = s.start_seq;
        s.sent_speed[s.start_seq % 8u].seq       = s.start_seq;
        s.sent_speed[s.start_seq % 8u].speed_pct = (int16_t)s.speed_pct;
        if (carry) {
            s.start_rec.seq       = s.start_seq;
            s.start_rec.cfg       = s.sw.cfg;
            s.start_rec.speed_pct = s.speed_pct;
        }
        s.posted_map = svs_map_now();
    }
    s.pending.at = svs_order_at();
    s.pending.ask = 0u;
    if (kind == SERVO_CMD_ARM) {
        s.arm_profile_rev = s.profile_rev;
        s.pending.ask = ui_value_new_ask();
        ui_value_ask_arm(&s.gate, s.pending.ask);
        s.arm_own = true;
        s.rx_arm = false;
    } else if (kind == SERVO_CMD_DISARM) {
        ui_value_drop_arm(&s.gate);
        s.arm_own = false;
    }
    /* The range travels with the pulse: the panel configures the channel
     * from it, and a narrow servo's 760us center is below a standard
     * servo's floor.  The frame rate goes with it. */
    cmd_range(&s.pending.min_us, &s.pending.max_us);
    s.pending.frame_hz = s.frame_hz;
    s.pending.slew_per_s = svs_slew_of(s.speed_pct);
    /* The grip only breathes while something is actually being held, so this
     * has to follow the command rather than the screen being open. */
    s.driving = (kind == SERVO_CMD_POSITION || kind == SERVO_CMD_CENTER
                 || kind == SERVO_CMD_SWEEP || kind == SERVO_CMD_HOLD);
    if (s.driving) {
        s.at_rest = false;
    }
    /* Paused while the hold is the command in force: anything sent after it
     * replaces it at the far end, and the button goes with it. */
    if (s.paused != (kind == SERVO_CMD_HOLD)) {
        s.paused = (kind == SERVO_CMD_HOLD);
        ++s.ctrl_rev;
    }
    const bool sw = kind == SERVO_CMD_SWEEP;
    s.pending.ends_sweep     = s.sweep_ended && !sw;
    if (!sw) {
        s.sweep_ended = false;
    }
    s.pending.sweep_kind     = sw ? (uint16_t)s.sw.cfg.kind : 0u;
    s.pending.sweep_mhz      = sw ? s.sw.cfg.mhz : 0u;
    s.pending.sweep_span     = sw ? s.sw.cfg.amplitude : 0u;
    s.pending.sweep_dwell_ms = sw ? s.sw.cfg.dwell_ms : 0u;
}

/** @brief The RECEIVER screen's ARM or DISARM, not yet taken. */
static servo_cmd_t s_rx_cmd;

bool servo_screen_holds_surface_role(void)
{
    return s.gate.arm_asked || s.pending.kind == SERVO_CMD_ARM
           || (s.gate.armed && s.arm_own) || svs_seq_busy()
           || servo_limrun_running(&s.lim) || servo_rauto_running(&s.ra.run);
}

bool servo_screen_rx_post(servo_cmd_kind_t kind, uint32_t ask)
{
    if (kind != SERVO_CMD_ARM && kind != SERVO_CMD_DISARM) {
        return false;
    }
    /* One owner of the surface role at a time. */
    if (kind == SERVO_CMD_ARM && servo_screen_holds_surface_role()) {
        return false;
    }
    if (kind == SERVO_CMD_ARM) {
        s.rx_arm = true;
        rx_cancel_posted(ask);
    } else {
        rx_cancel_end();    /* every ARM posted so far is cancelled, durably */
    }
    memset(&s_rx_cmd, 0, sizeof(s_rx_cmd));
    s_rx_cmd.kind = kind;
    s_rx_cmd.bank = true;
    s_rx_cmd.ask = kind == SERVO_CMD_ARM ? ask : 0u;
    /* The surfaces' range and rate are the SERVO profile's: the
     * pass-through scales the receiver's pulse over these endpoints. */
    cmd_range(&s_rx_cmd.min_us, &s_rx_cmd.max_us);
    s_rx_cmd.frame_hz = s.frame_hz;
    s_rx_cmd.slew_per_s = svs_slew_of(s.speed_pct);
    return true;
}

void servo_screen_rx_owner_end(void)
{
    s.rx_arm = false;
}

bool servo_screen_rx_cancel(void)
{
    if (s_rx_cmd.kind == SERVO_CMD_ARM) {
        s_rx_cmd.kind = SERVO_CMD_NONE;
        rx_cancel_end();
        return true;
    }
    return false;
}

bool servo_screen_rx_take(servo_cmd_t *out)
{
    if (out == NULL || s_rx_cmd.kind == SERVO_CMD_NONE) {
        return false;
    }
    *out = s_rx_cmd;
    s_rx_cmd.kind = SERVO_CMD_NONE;
    return true;
}

/*
 * Say the position again under a mapping that has just changed.
 *
 * The pulse a command carries is the angle put through the profile, the
 * trim, the reverse and the travel; change any of them while an output is
 * held and the pulse on the pin belongs to the old one.  Switching a held
 * servo from STANDARD PWM to NARROW 760 would otherwise leave 1500us on a
 * servo whose maximum is 860 while the screen shows the new range.
 */

void reissue(void)
{
    /* A run times a servo driven as it was when it started. */
    test_end_now(SERVO_TEST_AB_SETTINGS);
    ++s.profile_rev;
    if (s.pending.kind == SERVO_CMD_ARM) {
        /*
         * An arm asked for and not yet collected carries the profile it was
         * asked under, and the panel centers the surfaces under it before it
         * arms: it carries the one in force instead.  One already collected
         * is answered when the arm lands; see servo_screen_set_armed().
         */
        cmd_range(&s.pending.min_us, &s.pending.max_us);
        s.pending.frame_hz   = s.frame_hz;
        s.pending.slew_per_s = svs_slew_of(s.speed_pct);
        s.arm_profile_rev    = s.profile_rev;
        return;
    }
    if (!value_live()) {
        /* Nothing that drives is said again while the value is not live.
         * An arm on its way is answered with the rest, as below, and so is
         * a bench on its way down. */
        if ((s.gate.armed && !s.rx_arm) || s.gate.arm_asked) {
            release();
            s.arm_profile_rev = s.profile_rev;
        }
        return;
    }
    if (s.sweeping) {
        /*
         * Said again under the profile now in force -- its range and its
         * frame rate, which a changed type or rate moves even where the
         * curve in command units stays the same.  A curve that did change
         * is started over by tick(); one that did not carries on, here and
         * at the far end.
         */
        const sweep_cfg_t now = sweep_cfg_now();
        if (svs_same_sweep(&now, &s.sw.cfg)) {
            post(SERVO_CMD_SWEEP, 0);
        } else {
            /* The curve changed with the range -- MIN, CENTER, MAX or
             * TRAVEL move its amplitude -- so it starts over now, rather
             * than going out once with the old amplitude under the new
             * range before tick() catches it. */
            svs_restart_sweep();
        }
        return;
    }
    if (s.driving) {
        /* Paused with the curve still drawn on: held where it is drawn. */
        if (s.dr.on) {
            s.dr.on = false;
            s.commanded_deg = clamp_travel(s.shown_deg);
        }
        /* The held position said again under the new rate or range: the
         * drag's filter, settling, goes on (svs_drag_on_post()). */
        s.df.restating = true;
        post(SERVO_CMD_POSITION, svs_deg_to_us(s.commanded_deg));
        s.df.restating = false;
    } else if ((s.gate.armed && !s.rx_arm) || s.gate.arm_asked) {
        /*
         * Resting on an armed bench: the rest restated under the profile now
         * in force, its range and its frame rate, which the panel orders so
         * a faster rate never meets wider pulses.  Left alone, a narrow
         * servo would rest at a standard servo's center, past its stop, and
         * a servo would go on running at a heli rate after STANDARD PWM was
         * chosen.
         *
         * An arm on its way is answered the same way, at once: the panel
         * takes commands in order and arms only once the release it owes is
         * written, so a release that reaches it before the arm lands is the
         * profile the pins arm under.
         */
        release();
        s.arm_profile_rev = s.profile_rev;
    }
}

/* A position from an input.  Refused, with nothing changed and nothing
 * posted, while the value is not live (value_live()). */
bool svs_command(float deg)
{
    if (!value_live()) {
        return false;
    }
    s.commanded_deg = clamp_travel(deg);
    post(SERVO_CMD_POSITION, svs_deg_to_us(s.commanded_deg));
    ++s.dial_rev;
    return true;
}

/*
 * A motion command still waiting to be taken as the bench stops driving --
 * a disarm, or a stop -- is not sent: the pins carry no pulse, and a
 * position written to a disarmed far end is a value nobody watches change.
 * The knob's is withdrawn with the value it replaced; any other is dropped.
 * A release, an arm and a disarm stay.
 */
void svs_drop_motion(void)
{
    svs_knob_withdraw();
    svs_drag_filter_end();      /* and the drag's filter commands no more */
    const servo_cmd_kind_t k = s.pending.kind;
    if (k == SERVO_CMD_POSITION || k == SERVO_CMD_CENTER
        || k == SERVO_CMD_SWEEP || k == SERVO_CMD_HOLD) {
        /* What it was to end at the far end, the next command still ends. */
        s.sweep_ended  = s.sweep_ended || s.pending.ends_sweep;
        s.pending.kind = SERVO_CMD_NONE;
    }
    /* And no undo of a tap whose command went with it. */
    s.toggle_live = false;
}

/* ------------------------------------------------------------- the profile */

/**
 * @brief A profile goes into force: a type with its own pulse widths when it is a
 *        different type, and a frame rate no faster than its pulses allow.
 * @param t the profile's index in k_types
 * @param hz the frame rate asked for
 */
void apply_profile(int t, uint16_t hz)
{
    if (t != s.type) {
        s.type      = t;
        s.min_us    = k_types[t].min_us;
        s.center_us = k_types[t].center_us;
        s.max_us    = k_types[t].max_us;
    }
    const uint16_t top = max_rate_for(s.type, cmd_top());
    s.frame_hz = (hz > top) ? top : hz;
    reissue();
    ++s.ctrl_rev;
}

/**
 * @brief A profile asked for: one that can destroy a servo not made for it opens
 *        the warning, and goes into force only once that has been held; any other
 *        goes into force at once.
 * @param t the profile's index in k_types
 * @param hz the frame rate asked for
 */
void ask_profile(int t, uint16_t hz)
{
    const uint16_t pulses = (t != s.type) ? k_types[t].max_us : cmd_top();
    const uint16_t top = max_rate_for(t, pulses);
    if (hz > top) {
        hz = top;
    }
    if (dangerous(t, hz)) {
        s.warn.open = true;
        s.warn.type = t;
        s.warn.hz   = hz;
        s.warn.down = false;
        ui_hold_reset(&s.warn.hold);
        ++s.warn.rev;
        ++s.ctrl_rev;
        return;
    }
    apply_profile(t, hz);
}

/* ------------------------------------------------------------------ layout */

void servo_invalidate(void)
{
    s.drawn_mask = 0;
    for (int b = 0; b < 2; ++b) {
        s.drawn_ctrl[b]  = UINT32_MAX;
        s.drawn_arm[b]   = UINT32_MAX;
        s.drawn_power[b] = UINT32_MAX;
        s.drawn_cur[b]   = UINT32_MAX;
        s.drawn_sup[b]   = UINT32_MAX;
        s.drawn_warn[b]  = UINT32_MAX;
        s.drawn_ask[b]   = UINT32_MAX;
        s.drawn_test[b]  = UINT32_MAX;
        s.drawn_hub[b]   = UINT32_MAX;
        s.drawn_save[b]  = 0xFFu;
        /* No step the arm can be drawn at, so the next frame draws it. */
        s.drawn_pulse[b] = -1;
    }
}

/**
 * @brief The screen at its start: the state cleared, STANDARD PWM at 50Hz,
 *        LIVE the function shown, and the output card's controls, the
 *        footer's ARM, the sessions and the plot laid out.
 */
void svs_reset(void)
{
    svs_run_reset();
    if (s.lim_end_due) {
        kst_panel_run_end();
    }
    memset(&s, 0, sizeof(s));
    s.drive_pin   = SERVO_SCREEN_NO_PIN;
    servo_test_init(&s.test);
    test_tell();                /* a run the reset took with it is over */
    s.test_sig = test_signature();
    servo_invalidate();
    s.drawn_mask    = 0;
    s.travel_deg    = 90.0f;
    s.speed_pct     = 100;
    s.surfaces      = true;
    s.link_up       = true;     /* until the panel says otherwise */
    s.source        = SERVO_SOURCE_MODEL;   /* likewise */
    prog5v_box_init(&s.p5, (gfx_rect_t){ RC_X, P5_Y, RC_W, PROG5V_BOX_H },
                    PROG5V_BY_SERVO);
    s.cur_key       = CUR_KEY_NONE;
    s.shown_cmd     = (float)OUT_SPAN / 2.0f;
    /* STANDARD PWM at 50Hz: what every restart starts at, whatever the
     * session before it used. */
    s.type      = 0;
    s.min_us    = k_types[0].min_us;
    s.center_us = k_types[0].center_us;
    s.max_us    = k_types[0].max_us;
    s.frame_hz  = k_types[0].default_hz;

    ui_slider_init(&s.speed, (gfx_rect_t){ RC_X, SLIDER_Y, RC_W, SLIDER_H },
                   10.0f, 100.0f, 0);
    s.speed.value = 100.0f;
    ui_slider_set_ticks(&s.speed, 0);
    /* A sweep speed commands nothing on its own: a tap is how it is used.
     * The throttle's rule is the throttle's. */
    ui_slider_set_tap_to_set(&s.speed, true);

    /* The footer's middle slot: the one control that decides whether
     * anything is driven at all, on every function screen. */
    s.arm_btn     = ui_footer_rect(UI_FOOTER_HOLD);
    wb_init();
    prog_init();
    servo_limrun_init(&s.lim);
    s.lim_sig = lim_signature();
    rauto_init();

    /* The rail's plot and the PROG 5V's: the same series, time base and
     * scales (PS_*, servo_screen_core_int.h).  The box adds the PROG 5V's
     * points as it ticks. */
    _Static_assert(PS_COUNT == 3 && PROG5V_PLOT_COLS >= LCARD_W - 20,
                   "the rail's plot is the PROG 5V plots' V, A and W, "
                   "as wide as LIMIT RUN's column");
    prog5v_box_plot_init(&s.power);
    prog5v_box_plot_init(&s.p5_power);
    prog5v_box_set_plot(&s.p5, &s.p5_power);
    svs_lists_init();
    s.fn = (uint8_t)SERVO_FN_LIVE;
    (void)ui_wb_strip_select(&s.wb, UI_WB_LIVE);
    /* CENTER, SWEEP, RELEASE, SPEED and OUTPUT ON where LIVE has them. */
    drive_layout();
    s.fp_tile = -1;
    s.kp.pressed = -1;
    s.tk.pressed = -1;
    s.ch.pressed = -1;
}

/* --------------------------------------------------------- the automatic test */

/* The run is servo_test_panel.c.  What both runs and the screen use stays
 * here: the panel told whether a run is under way, and DISARM asked. */

/**
 * @brief Whether a run is under way, told to the panel where it changes
 *        (servo_screen_on_testing()): after every call that can start or end
 *        the engine's run.  Kept outside the screen's state, which a reset
 *        clears.  And whether a run holds the bench (servo_screen_on_held()).
 */
typedef struct {
    void (*told)(bool running); /**< servo_screen_on_testing()'s, or NULL */
    bool last;                  /**< what it was told last               */
} testing_tell_t;

/** @brief The one instance. */
static testing_tell_t s_tell;
/** @brief servo_screen_on_held()'s. */
static testing_tell_t s_held;
/** @brief A run, its steps or its LEAVE are under way. */
static bool s_takes;
/** @brief It is on a servo node's port: the bench stays a person's. */
static bool s_on_node;

/** @brief @p is told where it differs from the last.  @param t Whom to tell.
 *         @param is What is so now. */
static void tell(testing_tell_t *t, bool is)
{
    if (is != t->last) {
        t->last = is;
        if (t->told != NULL) {
            t->told(is);
        }
    }
}

void test_tell(void)
{
    const bool running = servo_test_running(&s.test)
                         || servo_limrun_running(&s.lim)
                         || servo_rauto_running(&s.ra.run);
    tell(&s_tell, running);
    const bool takes = running || s.lim_leaving || s.ra.leaving
                       || (svs_seq_busy() && !drive_shown());
    if (takes && !s_takes) {
        s_on_node = nr_on();
        svs_error_begin();
    }
    s_takes = takes;
    tell(&s_held, takes && !s_on_node);
}

void servo_screen_on_testing(void (*told)(bool running))
{
    s_tell.told = told;
}

void servo_screen_on_held(void (*told)(bool held))
{
    s_held.told = told;
}

/*
 * DISARM asked of an armed bench: the value leaves LIVE here and not at the
 * bench's answer (value_edge()).  The release a run ends with is replaced
 * by the disarm, which lets go of the output.
 */
void svs_ask_disarm(void)
{
    value_edge(ui_value_ask_leave(&s.gate), SERVO_TEST_AB_DISARMED);
    post(SERVO_CMD_DISARM, 0);
}

void servo_screen_service(void)
{
    svs_order_follow();
    lim_leave_follow();
    rauto_leave_follow();
    test_tell();    /* a LEAVE over; no window need come after it */
    test_ended();
    test_restore_service();
    servo_orig_keep_follow();
    svs_run_service();
}

void servo_screen_clock(uint32_t now_ms)
{
    s.now_ms   = now_ms;
    s.have_now = true;
}

/*
 * Leaving releases the output: a screen that is not visible must not hold
 * the servo somewhere, the same rule as the motor bench's disarm on leave.
 * The overlay closes with it, and a warning not held is a profile not
 * applied.  A supply this screen switched on -- OUTPUT ON, a test, the
 * programmer's CONNECT -- goes off with it, and a CONNECT on its way ends
 * where the screen entered is none of SERVO's; the programmer's overlay, the
 * keypads and the questions are this screen's own and are no leave.  The
 * ports' 5V this screen switched on stays on for the hub and its function
 * screens and goes off for any other (ui_router_leaving_to()).
 */
void svs_leave(void)
{
    /* No release arrives for a finger on the speed slider or on the dial as
     * the screen changes, and a latched drag outlives the gesture. */
    ui_slider_release(&s.speed);
    svs_drag_end();
    /* Disarm rather than release: navigating away from an armed bench must
     * not leave it armed behind a screen that is not visible, and the
     * disarm lets go of the output on its way. */
    value_edge(ui_value_ask_leave(&s.gate), SERVO_TEST_AB_LEFT);
    test_end_now(SERVO_TEST_AB_LEFT);
    ui_hold_reset(&s.test_hold);
    s.test_down = false;
    ui_hold_reset(&s.lim_hold);
    s.lim_down = false;
    ea_cancel();
    rauto_cancel();
    post(SERVO_CMD_DISARM, 0);
    /* The button reads ARM when the screen comes back; a DISARM asked of an
     * armed bench stands until the bench answers it. */
    (void)ui_value_hide(&s.gate);
    s.at_rest = false;
    ui_hold_reset(&s.arm);
    s.arm_down = false;
    /* A press on OUTPUT OFF as the screen goes is the OFF being made. */
    if (s.out_down && s.out_press_on) {
        supply_screen_ask_off();
    }
    ui_hold_reset(&s.out_hold);
    s.out_down = false;
    ++s.sup_rev;
    /* The ports' 5V this screen switched on goes with it when the screen
     * entered is none of SERVO's, as SUPPLY's output goes with SUPPLY; a
     * hold on PROG 5V ON is dropped. */
    prog5v_box_cancel(&s.p5);
    if (!servo_screen_owns(ui_router_leaving_to())) {
        const bool connecting = prog_servo_left();
        prog5v_box_left(PROG5V_BY_SERVO);
        if (connecting) {
            prog5v_box_give_up();
            supply_screen_give_up();
        }
    }
    ++s.power_rev;
    /* The sweep and everything kept about it: a reopened screen draws no
     * curve, drain or acknowledgement of this one. */
    stop_sweep();
    s.paused      = false;
    s.toggle_live = false;
    s.sw.running  = false;
    s.sw.paused   = false;
    close_panels();
    svs_list_close();
    wb_leave();
    s.ov_have = false;
    s.ov_pressed = OP_NONE;
    /* The sessions' presses and pages go; a port stays as it is, and the
     * screen shows its session again while it holds the port. */
    prog_leave();
    /* And a supply this screen switched on goes off.  While the port holds
     * it, the OFF waits for the port to let go: an OFF now would end the
     * session and cut a write on the wire. */
    supply_screen_left(SUPPLY_BY_SERVO);
    ++s.arm_rev;
    ++s.ctrl_rev;
}

/* The programmers' write gate shuts whenever the screen is entered, and an
 * OFF owed for leaving with the port held is dropped: the supply is this
 * screen's again. */
void svs_enter(void)
{
    wb_enter();
    prog_entry();
    supply_screen_entered(SUPPLY_BY_SERVO);
    prog5v_box_entered(PROG5V_BY_SERVO);
    kst_panel_servo_entered();
}

/*
 * Touch events were lost between two frames, so this screen's record of what
 * is on the glass cannot be trusted.  Drop the gesture rather than let a
 * hold that completes on a timer finish on a contact that may have gone.
 * Nothing is commanded here: a gesture abandoned part way asks for nothing,
 * which is what letting go early already does.
 */
void svs_cancel(void)
{
    /* DISARM acts on its press and takes no hold.  A press of ARM still
     * down on a bench that reads armed without its hold having fired is a
     * finger on DISARM all the same, and switches to SAFE.  Arming has
     * already sent its command by the time the finger lifts, so cancelling
     * one part way asks for nothing, which is correct. */
    if (s.gate.armed && s.arm_down && !s.arm.fired) {
        svs_ask_disarm();
    }
    /* And an arm posted but not yet collected: a command is forwarded on the
     * frame after the one that posted it, and the frame that observes a loss
     * cancels before that forwarding.  A disarm is kept. */
    if (s.pending.kind == SERVO_CMD_ARM) {
        s.pending.kind  = SERVO_CMD_NONE;
        ui_value_drop_arm(&s.gate);
    }
    /* And a sweep: the event that went missing may be the PAUSE that was to
     * stop it, and the panel would go on repeating it.  Paused where the
     * output has got to, as PAUSE pauses it. */
    if (s.sweeping) {
        svs_hold_sweep();
    }
    /* And a run, for the same reason: the lost event may be STOP TEST.
     * START TEST's hold goes with the other holds. */
    test_end_now(SERVO_TEST_AB_TOUCH);
    ui_hold_reset(&s.test_hold);
    s.test_down = false;
    ui_hold_reset(&s.lim_hold);
    s.lim_down = false;
    ea_cancel();
    rauto_cancel();
    ++s.test_rev;
    ui_slider_release(&s.speed);
    ui_hold_reset(&s.arm);
    s.arm_down = false;
    /* OUTPUT OFF is a press too, and its lost release an OFF made; OUTPUT
     * ON's hold is dropped, and SUPPLY drops an ON not yet collected. */
    if (s.out_down && s.out_press_on) {
        supply_screen_ask_off();
    }
    ui_hold_reset(&s.out_hold);
    s.out_down = false;
    ++s.sup_rev;
    /* PROG 5V ON's hold the same; a lost release of PROG 5V OFF asks
     * nothing: the box's OFF is a tap that lifts on it. */
    prog5v_box_cancel(&s.p5);
    ++s.power_rev;
    /*
     * And the dial.  A drag left latched owns its track id, and the GT911
     * reuses ids: a later contact that began somewhere else would satisfy
     * the drag path and command a position with no press on the dial, which
     * on an armed bench moves the servo.  Its filter stops where it has
     * got to: the target it was settling on is the abandoned gesture's.
     */
    svs_drag_end();
    /* And the overlay's press: the warning's hold above all, which must not
     * complete on a contact that may have gone. */
    prog_cancel();
    ui_keypad_cancel_press(&s.kp);
    ui_textkey_cancel_press(&s.tk);
    ui_setlist_cancel(&s.sl);
    wb_cancel();
    ui_hold_reset(&s.warn.hold);
    s.warn.down = false;
    ++s.warn.rev;
    ui_hold_reset(&s.ask.hold);
    s.ask.down = false;
    ++s.ask.rev;
    s.ov_have = false;
    s.ov_pressed = OP_NONE;
    ++s.arm_rev;
    ++s.ctrl_rev;
}

/* The owners the knob yields to can end inside a frame: each tick and each
 * event latches them, so a turn applied after the frame sees them. */
void svs_tick(float dt_s)
{
    svs_order_follow();     /* a hold begun since servo_screen_service() */
    svs_run_watch();
    if (port_name_moved(&s.ch.names) && s.ch.open
        && s.ch.target == CH_PORT) {
        s.ch.open = false;      /* its labels name other ports now */
        s.ch.count = 0;         /* a finger on it chooses nothing */
        ++s.ctrl_rev;
    }
    svs_tick_body(dt_s);
    svs_knob_note_owner();
}

void svs_event(const touch_event_t *evt)
{
    svs_event_body(evt);
    svs_knob_note_owner();
}
