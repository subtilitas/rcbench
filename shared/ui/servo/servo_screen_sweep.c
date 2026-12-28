/**
 * @file
 * @brief The SERVO screen's sweep core and frame step.
 *
 * The SERVO screen's sweep core: the curve the IOmcu runs, drawn on the
 * screen's own clock; SWEEP and PAUSE and their acknowledgements; the far
 * end's curve drawn on after the screen stopped drawing it as its own;
 * and the frame step, which runs the holds, follows the supply and moves
 * the drawn output towards the command at SPEED.  The state and the seam
 * are servo_screen_int.h and servo_screen_core_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog_registry.h"
#include "servo_screen.h"
#include "servo_screen_test.h"

#include <math.h>
#include <string.h>

#include "kst_panel.h"
#include "outputs.h"
#include "servo_angle_pick.h"
#include "servo_limrun.h"
#include "servo_sweep.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"
#include "servo_run.h"

/* ------------------------------------------------------------------- sweep */

/** @brief A curve the far end runs and this screen no longer does. */
typedef struct {
    bool        on;  /**< the curve is drawn */
    sweep_t     sw;  /**< the curve */
    uint32_t    from_ms;  /**< where on the curve the far end stands, ms */
    int         speed_pct;  /**< SPEED when it was sent, percent */
    servo_map_t map;  /**< the mapping its commands were sent under */
    float       out;  /**< the output in that mapping's command units */
} sweep_drain_t;

/** @brief The newest start or resume sent, as sent. */
typedef struct {
    bool        live;  /**< the record holds a start not yet superseded */
    uint16_t    seq;  /**< the command's number */
    sweep_cfg_t cfg;  /**< the curve sent */
    int         speed_pct;  /**< SPEED sent with it, percent */
} start_rec_t;

/** @brief The sweep, its pause and its resume: what a second tap in the
 *         same pass puts back whole (svs_toggle_sweep()). */
typedef struct {
    sweep_t     sw;  /**< the sweep curve */
    bool        sweeping;  /**< a sweep runs on this screen's clock */
    bool        paused;          /**< a sweep held by PAUSE: HOLD posted   */
    /*
     * A start or a resume asked for and not yet acknowledged: the far end
     * is not known to move yet, so the curve is not drawn; the output goes
     * on as it was (servo_screen_sweep_started()).  The phase the curve
     * would begin moving from: 0 for a start, the kept one for a resume.
     */
    bool        awaiting;  /**< a start or resume was asked for and not acknowledged */
    uint32_t    await_phase_ms;  /**< the phase the curve begins moving from, ms */
    bool        ended;     /**< the next command ends it             */
    /*
     * The far end runs a curve this screen has stopped drawing as its own:
     * a PAUSE whose HOLD is not yet acknowledged, or a curve replaced by a
     * start not yet acknowledged.  It is drawn on as the far end runs it --
     * its curve, SPEED and the pulse mapping its commands were sent under
     * -- for at most OUT_DEFAULT_TIMEOUT_MS, the longest the far end runs a
     * sweep it has not heard.  out is the output in that mapping's command
     * units, chased as the far end slews it.
     */
    sweep_drain_t dr;  /**< the sweep the far end still runs */
    /*
     * Sweep commands are numbered; the newest start or resume is kept with
     * the curve it was sent with, and the wait for it is ended by its own
     * acknowledgement or a later repeat's (servo_screen_sweep_started()).
     */
    start_rec_t start_rec;  /**< the newest start or resume as sent */
    /*
     * The pause whose HOLD what the screen expects of the far end rests on,
     * or 0.  Set by a PAUSE of a sweep the far end is known to run.  Kept
     * by everything that carries that pause on: its resume and the resume
     * said again, a position said again under a changed profile, and a
     * further PAUSE before the resume is acknowledged -- that HOLD holds
     * what the first pause left.  Ended by the acknowledgement of a start
     * or a resume (the far end then moves on its own), and by anything
     * that sets a new origin: stop_sweep() -- a drag, CENTER, RELEASE, a
     * curve restarted, a disarm, leaving, the link going -- and
     * start_sweep() -- SWEEP, or a PAUSED that starts a changed curve.
     * Every command carries it (from_pause); the panel drops those of a
     * pause it lets go of, and the screen takes that let-go exactly while
     * it is still set to that pause (servo_screen_released()).
     */
    uint16_t    lineage;  /**< the pause whose HOLD the screen expects of the far end, 0 for none */
    /** @brief Which pause stands, so an acknowledgement is applied to its own. */
    uint16_t    pause_seq;
    /* The tap's phase of the pause in force, and for a resume asked before
     * that pause's HOLD was acknowledged, where its replay starts: the
     * output the far end held, once that acknowledgement says it. */
    uint32_t    pause_tap_ms;  /**< the tap's phase of the pause in force, ms */
    /** @brief SPEED as the sweep ran when PAUSE was tapped: the far end slews at it
     * until the HOLD reaches it, whatever the slider says meanwhile, since
     * a paused slider sends nothing. */
    int         pause_speed_pct;
    /* And where the output was drawn at the tap, which the replay of the
     * acknowledgement interval starts from. */
    float       pause_from_cmd;  /**< where the output was drawn at the tap, degrees */
    /** @brief the resume's origin is set, before its pause's HOLD is acknowledged */
    bool        resume_from_set;
    uint16_t    resume_pause_seq;  /**< the pause the resume was asked for */
    /** @brief the output the far end held, the resume's replay origin, degrees */
    float       resume_from_cmd;
} sweep_core_t;

/** @brief The sweep's state: the same curve the IOmcu runs, on this
 *         screen's own clock, to draw the horn by. */
typedef struct {
    sweep_core_t c;  /**< the sweep, its pause and its resume */
    bool        able;      /**< the IOmcu speaks 4.2 or later  */
    uint32_t    clock_ms;  /**< the screen's clock, ms */
    float       clock_frac_ms;  /**< the fraction of a millisecond not yet in clock_ms */
    /* Without feedback: the last second and a half of where the output
     * has been drawn, to start from where the far end's output starts. */
    struct {
        uint32_t t;    /**< the clock when the output was drawn, ms */
        float    cmd;  /**< the output as drawn, as the far end's command */
    } trail[64];       /**< the output as drawn lately, a ring, trail_head the next slot */
    uint8_t     trail_head,      /**< the trail's next slot */
                trail_n;         /**< the points the trail holds */
    /** @brief The mapping the last sweep command was sent under. */
    servo_map_t posted_map;
    uint16_t    start_seq;  /**< the number of the newest sweep command */
    struct {
        uint16_t seq;        /**< the command's number */
        int16_t  speed_pct;  /**< the SPEED it was sent with, percent */
    } sent_speed[8];         /**< the last 8 sweep commands' SPEED, by
                                  number, for the one acknowledged */
    /*
     * The sweep button's last tap and the screen as it was before it, while
     * its command has not left: a second tap in the same pass undoes both,
     * since the far end never heard the first.  s.post_count counts
     * commands posted, so another command posted since makes the tap's
     * command gone.
     */
    struct {
        servo_cmd_t  pending;  /**< the command waiting before the tap */
        sweep_core_t c;        /**< the sweep before the tap */
        bool         driving;  /**< driving before the tap */
        float        commanded_deg;  /**< commanded_deg before the tap */
    }           undo;  /**< The sweep button's last tap and the screen as it was before it. */
    bool        toggle_live;  /**< the sweep button's command is live */
    servo_cmd_kind_t toggle_kind;  /**< the kind of the sweep button's command */
    uint32_t    toggle_post;  /**< the post count at which the sweep button's command was posted */
} sweep_state_t;

/** @brief The one instance. */
static sweep_state_t s_sw;

/** @brief What the frame compares with, to repaint what moved. */
typedef struct {
    bool  session;  /**< a session had the left column            */
    bool  sup_held; /**< the port holds the supply: SET is dim    */
    bool  model;    /**< the supply was the panel's model when the
                         line was drawn: the pill                 */
    bool  out_on;   /**< the output as last drawn                 */
    float v,        /**< the voltage set point as last seen, V    */
          i;        /**< the current set point as last seen, A    */
} frame_seen_t;

/** @brief The one instance. */
static frame_seen_t s_seen;

void svs_sweep_reset(void)
{
    memset(&s_sw, 0, sizeof(s_sw));
    memset(&s_seen, 0, sizeof(s_seen));
}

bool svs_sweeping(void)
{
    return s_sw.c.sweeping;
}

bool svs_paused(void)
{
    return s_sw.c.paused;
}

bool svs_sweep_able(void)
{
    return s_sw.able;
}

uint32_t svs_clock_ms(void)
{
    return s_sw.clock_ms;
}

/* ------------------------------------------------ what a command does to it */

void svs_sweep_posted(servo_cmd_kind_t kind, bool was_sweep)
{
    const bool sw = kind == SERVO_CMD_SWEEP;
    /* A start not yet taken stays the start, as it will be sent. */
    const bool carry = sw && was_sweep && s_sw.c.start_rec.live
                       && s.pending.start_seq == s_sw.c.start_rec.seq;
    /* Any command but the HOLD replaces the curve at the far end: what is
     * drawn stops being drawn on. */
    if (kind != SERVO_CMD_HOLD) {
        s_sw.c.dr.on = false;
    }
    s.pending.from_pause = s_sw.c.lineage;
    if (sw) {
        ++s_sw.start_seq;
        s.pending.start_seq = s_sw.start_seq;
        s_sw.sent_speed[s_sw.start_seq % 8u].seq       = s_sw.start_seq;
        s_sw.sent_speed[s_sw.start_seq % 8u].speed_pct = (int16_t)s.speed_pct;
        if (carry) {
            s_sw.c.start_rec.seq       = s_sw.start_seq;
            s_sw.c.start_rec.cfg       = s_sw.c.sw.cfg;
            s_sw.c.start_rec.speed_pct = s.speed_pct;
        }
        s_sw.posted_map = svs_map_now();
    }
    /* Paused while the hold is the command in force: anything sent after it
     * replaces it at the far end, and the button goes with it. */
    if (s_sw.c.paused != (kind == SERVO_CMD_HOLD)) {
        s_sw.c.paused = (kind == SERVO_CMD_HOLD);
        ++s.ctrl_rev;
    }
    s.pending.ends_sweep     = s_sw.c.ended && !sw;
    if (!sw) {
        s_sw.c.ended = false;
    }
    s.pending.sweep_kind     = sw ? (uint16_t)s_sw.c.sw.cfg.kind : 0u;
    s.pending.sweep_mhz      = sw ? s_sw.c.sw.cfg.mhz : 0u;
    s.pending.sweep_span     = sw ? s_sw.c.sw.cfg.amplitude : 0u;
    s.pending.sweep_dwell_ms = sw ? s_sw.c.sw.cfg.dwell_ms : 0u;
}

void svs_sweep_dropped(bool ends)
{
    s_sw.c.ended = s_sw.c.ended || ends;
}

void svs_sweep_no_undo(void)
{
    s_sw.toggle_live = false;
}

void svs_sweep_reissue(void)
{
    /*
     * Said again under the profile now in force -- its range and its
     * frame rate, which a changed type or rate moves even where the
     * curve in command units stays the same.  A curve that did change
     * is started over by tick(); one that did not carries on, here and
     * at the far end.
     */
    const sweep_cfg_t now = sweep_cfg_now();
    if (svs_same_sweep(&now, &s_sw.c.sw.cfg)) {
        post(SERVO_CMD_SWEEP, 0);
    } else {
        /* The curve changed with the range -- MIN, CENTER, MAX or
         * TRAVEL move its amplitude -- so it starts over now, rather
         * than going out once with the old amplitude under the new
         * range before tick() catches it. */
        svs_restart_sweep();
    }
}

void svs_sweep_hold_drawn(void)
{
    if (s_sw.c.dr.on) {
        s_sw.c.dr.on = false;
        s.commanded_deg = clamp_travel(s.shown_deg);
    }
}

void svs_sweep_forget(void)
{
    stop_sweep();
    s_sw.toggle_live  = false;
    s_sw.c.sw.running = false;
    s_sw.c.sw.paused  = false;
}

bool svs_sweep_under_way(void)
{
    return s_sw.c.sweeping || s_sw.c.paused || s_sw.c.awaiting
           || s_sw.c.dr.on;
}

void svs_trail_clear(void)
{
    s_sw.trail_n = 0u;
}

/**
 * @brief The sweep the SWEEP page describes, under the profile in force: CURVE,
 *        SPEED and DWELL as they are, and RANGE as a share of the travel the
 *        servo may make -- TRAVEL, and the nearer of PULSE MIN and MAX, so a sweep
 *        about the center reaches neither end it may not.  In the command units of
 *        the range a command carries (cmd_range()), centered on PULSE CENTER.  Trim
 *        is not applied: the sweep turns about the center a release rests at.
 * @return the curve
 */
sweep_cfg_t sweep_cfg_now(void)
{
    sweep_cfg_t c;
    c.kind = (sweep_kind_t)(settings_get_int(SET_SERVO_CURVE) + 1);
    float mhz = settings_get(SET_SERVO_TEST_HZ) * 1000.0f;
    if (mhz < (float)SWEEP_MHZ_MIN) { mhz = (float)SWEEP_MHZ_MIN; }
    if (mhz > (float)SWEEP_MHZ_MAX) { mhz = (float)SWEEP_MHZ_MAX; }
    c.mhz = (uint16_t)(mhz + 0.5f);
    uint16_t lo, hi;
    cmd_range(&lo, &hi);
    const float half = (float)(hi - lo) * 0.5f;
    const float below = (float)s.center_us - (float)s.min_us;
    const float above = (float)s.max_us - (float)s.center_us;
    const float nearer = (below < above) ? below : above;
    float amp = 0.0f;
    if (half > 0.0f) {
        amp = settings_get(SET_SERVO_TEST_RANGE) / 100.0f
              * (s.travel_deg / 90.0f) * (nearer / half)
              * (float)SWEEP_AMPLITUDE_MAX;
    }
    if (amp > (float)SWEEP_AMPLITUDE_MAX) { amp = (float)SWEEP_AMPLITUDE_MAX; }
    c.amplitude = (uint16_t)(amp + 0.5f);
    int dwell = settings_get_int(SET_SERVO_DWELL_MS);
    if (dwell > (int)SWEEP_DWELL_MAX_MS) { dwell = (int)SWEEP_DWELL_MAX_MS; }
    c.dwell_ms = (uint16_t)((dwell > 0) ? dwell : 0);
    c.moves = 0u;     /* until it is stopped */
    return c;
}

/**
 * @brief A command of the sweep, as the angle it puts the horn at.
 * @param cmd the command, 0 to 2 * SWEEP_CENTER over the sweep's range
 * @return the angle, degrees, not held to TRAVEL
 */
static float sweep_deg(uint16_t cmd)
{
    uint16_t lo, hi;
    cmd_range(&lo, &hi);
    const float us = (float)lo + (float)(hi - lo) * (float)cmd
                                 / (float)(2u * SWEEP_CENTER);
    return us_to_deg((uint16_t)(us + 0.5f));
}

/**
 * @brief The sweep ended, running or paused.  A pause is ended by the command
 *        that follows; the button reads SWEEP from now.
 */
void stop_sweep(void)
{
    s_sw.c.lineage         = 0u;
    s_sw.c.resume_from_set = false;
    s_sw.c.awaiting       = false;
    s_sw.c.dr.on          = false;
    s_sw.c.start_rec.live = false;
    if (s_sw.c.sweeping) {
        s_sw.c.sweeping    = false;
        s_sw.c.ended = true;
        ++s.ctrl_rev;
    }
    if (s_sw.c.paused) {
        s_sw.c.paused = false;
        ++s.ctrl_rev;
    }
}

/*
 * PAUSE: the sweep stops and every surface stays where its output had got
 * to, by the link's HOLD.  The IOmcu holds it there, because only it
 * knows where that is: SPEED can leave the output well behind the curve, and
 * without feedback the horn drawn here is an estimate.  The drawing stops
 * where it was.  The phase is kept, here and at the far end, for
 * resume_sweep().
 */
void svs_hold_sweep(void)
{
    /* A PAUSE before the resume of an earlier pause is acknowledged holds
     * what that pause left, and stays on it. */
    const uint16_t root = s_sw.c.lineage;
    const bool moving = !s_sw.c.awaiting;
    if (!moving) {
        /* Not yet moving at the far end as far as is known here: paused
         * where it would have begun, and the HOLD's acknowledgement says
         * how far it got. */
        s_sw.c.sw.running   = false;
        s_sw.c.sw.paused    = true;
        s_sw.c.sw.paused_ms = s_sw.c.await_phase_ms;
    } else {
        s_sw.c.dr.sw = s_sw.c.sw;
        sweep_pause(&s_sw.c.sw, s_sw.clock_ms);
    }
    s_sw.c.pause_tap_ms = s_sw.c.sw.paused_ms;
    s_sw.c.pause_speed_pct = s.speed_pct;
    s_sw.c.dr.speed_pct    = s.speed_pct;
    s_sw.c.dr.map          = svs_map_now();
    s_sw.c.dr.out          = s.shown_cmd;
    /* With feedback the reading itself: tick() turns it into a command
     * only on its next pass. */
    s_sw.c.pause_from_cmd  = s.have_feedback
                        ? svs_us_to_cmd(svs_deg_to_us_f(s.shown_deg))
                        : s.shown_cmd;
    stop_sweep();
    /* Drawn on along the curve until the HOLD is acknowledged, as the far
     * end runs it; held where it is if it was not yet moving. */
    s_sw.c.dr.on      = moving;
    s_sw.c.dr.from_ms = s_sw.clock_ms;
    s.commanded_deg = clamp_travel(s.shown_deg);
    ++s_sw.c.pause_seq;
    if (s_sw.c.pause_seq == 0u) {
        s_sw.c.pause_seq = 1u;       /* 0 is no pause */
    }
    s_sw.c.lineage = root;
    post(SERVO_CMD_HOLD, 0);
    if (s.pending.kind == SERVO_CMD_HOLD) {
        s.pending.pause_seq = s_sw.c.pause_seq;
    }
    s_sw.c.lineage = (root != 0u) ? root : s_sw.c.pause_seq;
    ++s.ctrl_rev;
}

/** @brief The start or resume just posted, as it will be sent. */
static void record_start(void)
{
    if (s.pending.kind != SERVO_CMD_SWEEP) {
        return;
    }
    s_sw.c.start_rec.live      = true;
    s_sw.c.start_rec.seq       = s.pending.start_seq;
    s_sw.c.start_rec.cfg       = s_sw.c.sw.cfg;
    s_sw.c.start_rec.speed_pct = s.speed_pct;
}

/**
 * @brief Start the sweep, or carry on with a changed one from its beginning, as the
 *        IOmcu does.  Only while the value is live (value_live()) and on an
 *        IOmcu that sweeps: the far end refuses one otherwise.  Drawn once
 *        the start is acknowledged (servo_screen_sweep_started()).
 */
static void start_sweep(void)
{
    if (!value_live() || !s_sw.able || !s.surfaces || !s.link_up) {
        return;
    }
    const sweep_cfg_t cfg = sweep_cfg_now();
    if (!sweep_start(&s_sw.c.sw, &cfg, s_sw.clock_ms)) {
        return;
    }
    s_sw.c.sweeping       = true;
    s_sw.c.awaiting       = true;
    s_sw.c.await_phase_ms = 0u;
    s_sw.c.lineage        = 0u;      /* a new origin */
    post(SERVO_CMD_SWEEP, 0);
    s.pending.resume = false;   /* a start, whatever it replaced */
    record_start();
    ++s.ctrl_rev;
}

/*
 * A running sweep's curve changed: the new one from its beginning, as the
 * IOmcu starts it when it is written.  Until that start is
 * acknowledged the far end runs the old curve, so the old curve is drawn on
 * (the drain, as for a PAUSE on its way) at the SPEED it ran at, for at
 * most OUT_DEFAULT_TIMEOUT_MS.
 */
void svs_restart_sweep(void)
{
    const bool was_drawn = s_sw.c.sweeping && !s_sw.c.awaiting;
    const sweep_drain_t old = {
        .on = true, .sw = s_sw.c.sw, .from_ms = s_sw.clock_ms,
        .speed_pct = s.speed_pct, .map = s_sw.posted_map, .out = s.shown_cmd,
    };
    stop_sweep();
    start_sweep();
    if (s_sw.c.sweeping && was_drawn) {
        s_sw.c.dr = old;
    }
}

/*
 * Whether SPEED is slower than the fastest change the TEST page's curve asks
 * for, so the slew and not the curve shapes the sweep.  From the settings,
 * so it shows before SWEEP is pressed as well as while one runs: a running
 * sweep is this curve, started over when a setting changes.  The sweep's
 * amplitude and SPEED's slew are in the same units, the command across the
 * range a command carries.
 */
bool svs_speed_limits_sweep(void)
{
    const sweep_cfg_t cfg = sweep_cfg_now();
    return sweep_slew_limited(&cfg, svs_slew_of(s.speed_pct));
}

bool svs_same_sweep(const sweep_cfg_t *a, const sweep_cfg_t *b)
{
    return a->kind == b->kind && a->mhz == b->mhz
           && a->amplitude == b->amplitude && a->dwell_ms == b->dwell_ms;
}

/**
 * @brief A tap on PAUSED: the paused sweep carried on from where it was paused.
 *        The command asks the panel for a resume; an IOmcu older than 4.6, or
 *        one that refuses, starts the curve over instead.  Either way the far end
 *        stays held until then, so the horn does too, and the acknowledgement
 *        (servo_screen_sweep_started()) draws it from there.  A curve changed on
 *        the TEST page since the pause is a new sweep.
 */
static void resume_sweep(void)
{
    const sweep_cfg_t now = sweep_cfg_now();
    if (!value_live() || !s_sw.able || !svs_same_sweep(&now, &s_sw.c.sw.cfg)
        || !sweep_resume(&s_sw.c.sw, s_sw.clock_ms)) {
        start_sweep();
        return;
    }
    s_sw.c.sweeping       = true;
    s_sw.c.awaiting       = true;
    s_sw.c.await_phase_ms = s_sw.c.sw.paused_ms;
    /* A HOLD not yet acknowledged: the curve stops being drawn on here, and
     * the resume's acknowledgement times it from the far end's phase. */
    s_sw.c.dr.on       = false;
    s.commanded_deg  = clamp_travel(s.shown_deg);
    s_sw.c.resume_from_set  = true;
    s_sw.c.resume_from_cmd  = s.shown_cmd;
    s_sw.c.resume_pause_seq = s_sw.c.pause_seq;
    post(SERVO_CMD_SWEEP, 0);
    record_start();
    s.pending.resume = s.pending.kind == SERVO_CMD_SWEEP;
    ++s.ctrl_rev;
}

/*
 * The sweep button: PAUSE pauses a running sweep, PAUSED carries it on, and
 * SWEEP starts the curve.  A tap whose own command has not left yet -- two
 * taps drained in one pass after a late frame -- is undone with it instead:
 * the far end heard neither, so nothing is sent and nothing here moves,
 * the curve's clock included.
 */
void svs_toggle_sweep(void)
{
    if (s_sw.toggle_live && s.post_count == s_sw.toggle_post
        && s.pending.kind == s_sw.toggle_kind) {
        s.pending       = s_sw.undo.pending;
        s_sw.c          = s_sw.undo.c;
        s.driving       = s_sw.undo.driving;
        s.commanded_deg = s_sw.undo.commanded_deg;
        s_sw.toggle_live = false;
        ++s.ctrl_rev;
        return;
    }
    s_sw.undo.pending       = s.pending;
    s_sw.undo.c             = s_sw.c;
    s_sw.undo.driving       = s.driving;
    s_sw.undo.commanded_deg = s.commanded_deg;
    const uint32_t before = s.post_count;
    if (s_sw.c.sweeping) {
        svs_hold_sweep();
    } else if (s_sw.c.paused) {
        resume_sweep();
    } else {
        start_sweep();
    }
    s_sw.toggle_live = s.post_count != before;
    s_sw.toggle_kind = s.pending.kind;
    s_sw.toggle_post = s.post_count;
}

bool servo_screen_sweeping(void) { return s_sw.c.sweeping; }

bool servo_screen_output_held(void)
{
    return (s.out_down && !s.out_press_on) || s.ask.open;
}

bool servo_screen_asks_restore(void)
{
    return s.ask.open && s.ask.purpose == ASK_RESTORE;
}

bool servo_screen_paused(void) { return s_sw.c.paused; }

uint32_t servo_screen_curve_ms(void)
{
    return s_sw.clock_ms - s_sw.c.sw.start_ms;
}

void servo_screen_released(uint16_t pause_seq)
{
    /*
     * Nothing held any more, and the horn goes to the center the surfaces
     * were released to -- while the screen is still on that pause.  The
     * panel dropped everything it asked since (its lineage), so the
     * surfaces are at rest.  Left since, by a drag, CENTER, a new pause or
     * a new start, the screen's newer command was sent and is what the
     * surfaces do, so this changes nothing.
     */
    s_sw.toggle_live = false;      /* no undo across a notification */
    if (pause_seq == 0u || pause_seq != s_sw.c.lineage) {
        return;
    }
    stop_sweep();
    s.driving       = false;
    s_sw.c.paused        = false;
    s_sw.c.dr.on      = false;
    /* Where the pins follow; behind a disarm the value last driven stays. */
    if (value_live()) {
        s.commanded_deg = svs_rest_deg();
    }
    ++s.ctrl_rev;
}

/**
 * @brief The drawn output's slew at @p speed_pct, command units a millisecond, as
 *        the far end's: SPEED_FULL_SPAN_S times the share, and at 100% none --
 *        the command goes straight through (svs_slew_of()), which is negative here.
 * @param speed_pct SPEED, percent
 * @return command units a millisecond; -1 for no slew
 */
static float slew_per_ms(int speed_pct)
{
    if (speed_pct >= 100) {
        return -1.0f;
    }
    return (float)svs_slew_of(speed_pct) / 1000.0f;
}

/**
 * @brief One step of the drawn output towards @p want, at most @p step command
 *        units: the slew the far end applies, as the drawing models it.  A
 *        negative step is no slew: there at once.
 * @param from the output drawn now, command units
 * @param want the command it follows
 * @param step the most it moves, command units
 * @return the output drawn next
 */
static float chase_cmd(float from, float want, float step)
{
    const float d = want - from;
    if (step < 0.0f || fabsf(d) <= step) {
        return want;
    }
    return from + ((d > 0.0f) ? step : -step);
}

/**
 * @brief Where the horn was drawn @p ago_ms ago, from the trail; the oldest kept
 *        for anything older.
 * @param ago_ms how long ago, ms
 * @return the output drawn then, command units; the one drawn now without a
 *         trail
 */
static float shown_cmd_ago(uint32_t ago_ms)
{
    const uint32_t when = s_sw.clock_ms - ago_ms;
    float best = s.shown_cmd;
    for (unsigned k = 0; k < s_sw.trail_n; ++k) {
        const unsigned i = (s_sw.trail_head + 64u - 1u - k) % 64u;
        best = s_sw.trail[i].cmd;
        if ((int32_t)(s_sw.trail[i].t - when) <= 0) {
            break;
        }
    }
    return best;
}

static float drawn_after(const sweep_t *w, uint32_t phase_ms, uint32_t ms,
                         float from, int speed_pct);

void servo_screen_sweep_started(uint16_t start_seq, uint32_t age_ms,
                                servo_sweep_from_t from, uint32_t since_ms)
{
    s_sw.toggle_live = false;      /* no undo across a notification */
    /*
     * The far end's curve has phase 0 age_ms ago: this one is timed from
     * then, rather than from the tap that asked for it a queue and a few
     * transactions earlier.  Until now the far end was not known to move,
     * so the drawn output went on as it was; with nothing measuring it, it
     * is now worked on from where it was drawn when the far end began to
     * move -- age_ms ago, or since_ms ago for a resume -- along the curve
     * at SPEED, which the sweep's command carries.  For a sweep that froze
     * unrepeated, from where it froze, since_ms ago.
     */
    if (!s_sw.c.sweeping) {
        return;
    }
    /*
     * Waiting for a start or a resume, the wait ends with the
     * acknowledgement of that command or of any sweep command posted after
     * it: a write of the start can fail and a later repeat start the sweep
     * at the far end instead.  A repeat never changes the curve -- a changed
     * curve is a new start (svs_restart_sweep()) -- so the start's curve
     * stands, at the SPEED of the command acknowledged.  An earlier start's
     * acknowledgement describes a curve since replaced and is not taken.
     * A sweep already drawn takes any start the far end makes -- one that
     * froze unrepeated, or a link that came back -- at the SPEED in force.
     */
    int speed = s.speed_pct;
    if (s_sw.c.awaiting) {
        const uint16_t after  = (uint16_t)(start_seq - s_sw.c.start_rec.seq);
        const uint16_t posted = (uint16_t)(s_sw.start_seq
                                           - s_sw.c.start_rec.seq);
        if (!s_sw.c.start_rec.live || after > posted) {
            return;
        }
        s_sw.c.sw.cfg = s_sw.c.start_rec.cfg;
        speed    = s_sw.c.start_rec.speed_pct;
        if (s_sw.sent_speed[start_seq % 8u].seq == start_seq) {
            speed = s_sw.sent_speed[start_seq % 8u].speed_pct;
        }
    }
    s_sw.c.start_rec.live = false;
    const uint32_t moving = (from == SERVO_SWEEP_RESUMED && since_ms < age_ms)
                            ? since_ms : age_ms;
    s_sw.c.sw.start_ms = s_sw.clock_ms - age_ms;
    s_sw.c.sw.running  = true;
    s_sw.c.sw.paused   = false;
    s_sw.c.awaiting    = false;
    s_sw.c.lineage     = 0u;         /* the far end moves on its own now */
    s_sw.c.dr.on    = false;
    ++s.ctrl_rev;
    /* A resume's origin is for this acknowledgement only. */
    const bool from_resume = from == SERVO_SWEEP_RESUMED
                             && s_sw.c.resume_from_set;
    s_sw.c.resume_from_set = false;
    if (s.have_feedback) {
        return;
    }
    /* A resume from where the far end held the output, which a late HOLD
     * acknowledgement can have said since the tap. */
    const float from_cmd = (from == SERVO_SWEEP_FROM_FROZEN)
                           ? shown_cmd_ago(since_ms)
                           : from_resume ? s_sw.c.resume_from_cmd
                                         : shown_cmd_ago(moving);
    const uint32_t ms = (moving > 5000u) ? 5000u : moving;
    s.shown_cmd = drawn_after(&s_sw.c.sw, age_ms - moving, ms, from_cmd, speed);
    s.shown_deg = us_to_deg_f(svs_cmd_to_us(s.shown_cmd));
}

/**
 * @brief The drawn output after @p ms more of the sweep @p w from @p phase_ms in,
 *        starting at @p from: each step the curve's command, chased as tick()
 *        chases it at @p speed_pct -- for a pause, the SPEED in force at the tap,
 *        the far end's slew until the HOLD reached it.  Steps of 4ms, under a
 *        frame, so a turn of the curve is followed as the drawing follows it.
 * @param w the sweep; it is copied, not moved on
 * @param phase_ms how far into the sweep it starts, ms
 * @param ms the time worked through, ms; the callers hold it to 5000
 * @param from the output drawn at the start, command units
 * @param speed_pct SPEED, percent
 * @return the output drawn at the end, command units
 */
static float drawn_after(const sweep_t *w, uint32_t phase_ms, uint32_t ms,
                         float from, int speed_pct)
{
    sweep_t run = *w;
    run.running  = true;
    run.paused   = false;
    run.start_ms = 0u;
    const float per_ms = slew_per_ms(speed_pct);
    float shown = from;
    for (uint32_t done = 0u; done < ms;) {
        const uint32_t dt = (ms - done < 4u) ? ms - done : 4u;
        done += dt;
        uint16_t cmd = (uint16_t)SWEEP_CENTER;
        (void)sweep_step(&run, phase_ms + done, &cmd);
        const float want =
            svs_us_to_cmd(svs_deg_to_us_f(clamp_travel(sweep_deg(cmd))));
        shown = chase_cmd(shown, want, per_ms * (float)dt);
    }
    return shown;
}

void servo_screen_sweep_held(uint16_t pause_seq, uint32_t kept_ms)
{
    s_sw.toggle_live = false;      /* no undo across a notification */
    /*
     * The far end ran its curve on until the HOLD reached it, a queue and an
     * exchange after the tap; at 5Hz that is a visible share of a cycle.
     * The panel times the phase it kept from the acknowledgements, as it
     * times a start, so the two errors are the same and cancel.
     *
     * Without feedback the horn is the drawing's estimate of the output, so
     * it moves on to where the output had got by then: the curve from the
     * tap's phase to the acknowledged one, slewed at SPEED as the drawing
     * slews.  Worked out here rather than by drawing the curve on until the
     * acknowledgement, which would need an end for a HOLD that is never
     * acknowledged; without one, the tap's estimate stands.  At most 5s is
     * worked through, 1250 steps.
     */
    if (pause_seq != s_sw.c.pause_seq) {
        return;
    }
    if (!s_sw.c.paused && s_sw.c.awaiting && s_sw.c.resume_from_set
        && s_sw.c.resume_pause_seq == pause_seq) {
        /*
         * PAUSED was tapped before this arrived: the far end ran on from
         * the tap and froze here, and stays frozen until the RESUME reaches
         * it.  Without feedback the output is drawn there now, and the
         * resume's acknowledgement replays from it rather than from the
         * tap's estimate.
         */
        if (s.have_feedback) {
            /* The reading, kept for the resume's replay in case feedback
             * goes before the resume is acknowledged. */
            s_sw.c.resume_from_cmd =
                svs_us_to_cmd(svs_deg_to_us_f(s.shown_deg));
        } else {
            const uint32_t late = kept_ms - s_sw.c.pause_tap_ms;
            const uint32_t ms = ((int32_t)late <= 0) ? 0u
                                : (late > 5000u) ? 5000u : late;
            s_sw.c.resume_from_cmd =
                drawn_after(&s_sw.c.sw, s_sw.c.pause_tap_ms, ms,
                            s_sw.c.pause_from_cmd, s_sw.c.pause_speed_pct);
            s.shown_cmd = s_sw.c.resume_from_cmd;
            s.shown_deg = us_to_deg_f(svs_cmd_to_us(s.shown_cmd));
            s.commanded_deg = clamp_travel(s.shown_deg);
            ++s.ctrl_rev;
        }
        return;
    }
    if (!s_sw.c.paused || !s_sw.c.sw.paused) {
        return;
    }
    /* Behind the tap's phase by this screen's own timing error: nothing to
     * replay, and the kept phase stands. */
    const uint32_t extra = kept_ms - s_sw.c.sw.paused_ms;
    if (s.have_feedback) {
        /* The servo is where it reports, and is held there. */
        s.shown_cmd = svs_us_to_cmd(svs_deg_to_us_f(s.shown_deg));
    } else {
        const uint32_t ms = ((int32_t)extra <= 0) ? 0u
                            : (extra > 5000u) ? 5000u : extra;
        s.shown_cmd = drawn_after(&s_sw.c.sw, s_sw.c.sw.paused_ms, ms,
                                  s_sw.c.pause_from_cmd,
                                  s_sw.c.pause_speed_pct);
        s.shown_deg = us_to_deg_f(svs_cmd_to_us(s.shown_cmd));
    }
    /* Either way the held angle is the one a changed profile says again
     * (reissue()), and the curve is no longer drawn on. */
    s_sw.c.dr.on = false;
    s.commanded_deg = clamp_travel(s.shown_deg);
    s_sw.c.sw.paused_ms = kept_ms;
    ++s.ctrl_rev;
}

void servo_screen_set_sweep(bool able)
{
    if (able == s_sw.able) {
        return;
    }
    s_sw.able = able;
    if (!able && (s_sw.c.sweeping || s_sw.c.paused)) {
        /* The panel would go on repeating a sweep the IOmcu no longer
         * takes: what it holds is ended, and the surfaces rest. */
        stop_sweep();
        release();
    }
    stop_sweep();
    ++s.ctrl_rev;
}

/**
 * @brief The trail servo_screen_sweep_started() reads where a frozen output was.
 */
static void remember_shown(void)
{
    s_sw.trail[s_sw.trail_head].t   = s_sw.clock_ms;
    s_sw.trail[s_sw.trail_head].cmd = s.shown_cmd;
    s_sw.trail_head = (uint8_t)((s_sw.trail_head + 1u) % 64u);
    if (s_sw.trail_n < 64u) {
        ++s_sw.trail_n;
    }
}

/**
 * @brief One frame of a hold's flash: stepped, and @p rev moved so the
 *        button is drawn again, while it runs.
 * @param h    the hold
 * @param dt_s the frame's time, in seconds
 * @param rev  the revision of what draws the button
 */
static void flash_frame(ui_hold_t *h, float dt_s, uint32_t *rev)
{
    if (ui_hold_flashing(h)) {
        ui_hold_flash_step(h, dt_s);
        ++*rev;
    }
}

/**
 * @brief flash_frame() for a warning's hold: a warning that closed as it
 *        fired has its button drawn over the screen while the flash runs
 *        (svs_render()), and the screen repaints whole as it ends.
 * @param h    the hold
 * @param open whether its warning is still up
 * @param dt_s the frame's time, in seconds
 * @param rev  the revision of what draws the button
 */
static void ghost_frame(ui_hold_t *h, bool open, float dt_s, uint32_t *rev)
{
    if (!ui_hold_flashing(h)) {
        return;
    }
    flash_frame(h, dt_s, rev);
    if (!open && !ui_hold_flashing(h)) {
        servo_invalidate();
    }
}

void svs_tick_body(float dt_s)
{
    /* PROGRAM's sessions: their holds and repeats, and the left column
     * while a port is in programming.  PWM and programming are exclusive
     * states of that port, so the way back is asked for there and nowhere
     * else.  The KST session's voltage follows HV SERVO. */
    kst_panel_set_hv(s.test_hv);
    prog_armed(bench_arming());
    prog_tick(dt_s);
    prog_write_tick(dt_s);     /* KST's and HITEC's footer WRITE */
    /* Not while a limit run or AUTO holds the port: its box stays on the
     * left card, and the run gives the port back itself. */
    lim_leave_follow();
    rauto_leave_follow();
    if (!svs_lim_running() && !lim_leaving()
        && !svs_rauto_running() && !rauto_leaving()) {
        prog_follow_hold();
    }
    svs_arm_follow();
    /* KST or HITEC whose session closed under the screen: the screen goes
     * back to the hub, as the home tag that closes it does. */
    if (svs_session_gone()
        && ui_router_current() == servo_fn_screen_id((servo_fn_t)s.fn)) {
        ui_router_goto(SCREEN_SERVO);
        return;
    }
    /* The SETTINGS list: its keys' repeats, its SAVE; a bench that goes
     * live under it closes it. */
    svs_list_tick(dt_s);
    /* The ANGLE SOURCE list follows the IMU's scan. */
    angle_pick_follow();
    /* A PD mini the programmer's CONNECT switched on, through the
     * IOmcu rather than through SUPPLY, is this screen's. */
    if (supply_screen_port_held()) {
        supply_screen_claim(SUPPLY_BY_SERVO);
    }
    if (supply_screen_port_held() != s_seen.sup_held) {
        s_seen.sup_held = supply_screen_port_held();
        /* A hold on OUTPUT ON that was under way ends with nothing asked. */
        if (s_seen.sup_held && s.out_down && !s.out_press_on) {
            ui_hold_reset(&s.out_hold);
            s.out_down = false;
        }
        ++s.sup_rev;
    }
    /* The supply's model switched on or off: the pill on the plot. */
    if (supply_screen_model() != s_seen.model) {
        s_seen.model = supply_screen_model();
        ++s.power_rev;
    }
    if (prog_shown() != s_seen.session) {
        s_seen.session = prog_shown();
        servo_invalidate();
        ++s.ctrl_rev;
    }
    /* The screen's own clock, for the sweep it draws. */
    if (dt_s > 0.0f) {
        s_sw.clock_frac_ms += dt_s * 1000.0f;
        const uint32_t whole = (uint32_t)s_sw.clock_frac_ms;
        s_sw.clock_ms += whole;
        s_sw.clock_frac_ms -= (float)whole;
    }
    /* The drag's filtered target, before the horn is moved towards it. */
    svs_drag_tick(dt_s);
    if (s_sw.c.sweeping) {
        /* A sweep whose curve a setting or the profile changed starts over,
         * as the IOmcu's does when it is written. */
        const sweep_cfg_t now = sweep_cfg_now();
        if (!svs_same_sweep(&now, &s_sw.c.sw.cfg)) {
            svs_restart_sweep();
        }
        uint16_t cmd = (uint16_t)SWEEP_CENTER;
        if (s_sw.c.sweeping && !s_sw.c.awaiting
            && sweep_step(&s_sw.c.sw, s_sw.clock_ms, &cmd)) {
            s.commanded_deg = clamp_travel(sweep_deg(cmd));
            ++s.dial_rev;
        }
    }
    if (s_sw.c.dr.on) {
        uint16_t cmd = (uint16_t)SWEEP_CENTER;
        const uint32_t unheard = s_sw.clock_ms - s_sw.c.dr.from_ms;
        if (unheard > OUT_DEFAULT_TIMEOUT_MS
            || !sweep_step(&s_sw.c.dr.sw, s_sw.clock_ms, &cmd)) {
            /* Unheard for that long the far end has stopped too. */
            s_sw.c.dr.on = false;
            s.commanded_deg = clamp_travel(s.shown_deg);
        } else {
            /*
             * In the mapping it was sent under, and slewed in its units at
             * its SPEED, as the far end renders it.  The curve's target
             * stays here: the held angle (commanded_deg) is what is drawn,
             * the reading or the estimate, which a change of profile while
             * paused says again (reissue()) -- never a point the curve was
             * still heading for.
             */
            const servo_map_t *m = &s_sw.c.dr.map;
            if (!s.have_feedback) {
                const float per_ms = slew_per_ms(s_sw.c.dr.speed_pct);
                s_sw.c.dr.out = chase_cmd(s_sw.c.dr.out, (float)cmd,
                                     (per_ms < 0.0f) ? -1.0f
                                                     : per_ms * dt_s * 1000.0f);
                const float us = svs_map_cmd_to_us(m, s_sw.c.dr.out);
                s.shown_deg = svs_map_us_to_deg(m, us);
                s.shown_cmd = svs_us_to_cmd(us);
            }
            s.commanded_deg = clamp_travel(s.shown_deg);
        }
        ++s.dial_rev;
    }
    /* LIVE, SWEEP and RUDDER: ARM's hold dropped by a red row, and the
     * steps that switch the supply before ARM. */
    drive_frame(dt_s);
    svs_arm_frame(dt_s);

    /* The supply as SUPPLY holds it: its output and its set points. */
    const bool on = supply_screen_output_on();
    if (on != s_seen.out_on) {
        s_seen.out_on = on;
        if (on) {
            ui_hold_reached(&s.out_hold);
        } else {
            /* The flash says the output came on; off, it is over, so both
             * buffers end on OUTPUT ON's own colour. */
            s.out_hold.flash_ms = 0;
            if (ui_hold_left(&s.out_hold) && s.out_down) {
                s.out_down = false;
            }
        }
        if (s.ask.open && s.ask.hv) {
            ++s.ctrl_rev;   /* the warning says whether the output is on */
        }
        ++s.sup_rev;
    }
    /* The question is about a live output: once there is none -- off, and
     * no ON on its way, which a STOP or a lost touch can drop -- it goes,
     * unanswered, with the change it held, as on SUPPLY.  The HV warning
     * is about the servo, and stays. */
    /* A cap that came down while the question stands takes the waiting
     * value down with it, for good, as SUPPLY does with its own: one that
     * recovers before APPLY does not bring the old value back. */
    /* Not the run's warning: it names the run's top step, which the run
     * either reaches or refuses, never a value snapped under it. */
    if (s.ask.open && s.ask.purpose != ASK_TEST) {
        const supply_caps_t caps = supply_screen_caps();
        const float v = supply_snap(s.ask.v, caps.v_min, caps.v_max,
                                    caps.v_step);
        const float i = supply_snap(s.ask.i, caps.i_min, caps.i_max,
                                    caps.i_step);
        if (v != s.ask.v || i != s.ask.i) {
            s.ask.v = v;
            s.ask.i = i;
            ++s.ctrl_rev;               /* the question shows the value */
        }
    }
    if (s.ask.open && !s.ask.hv && !ask_stands()) {
        s.ask.open = false;
        if (s.ov_pressed == OP_ASK_APPLY || s.ov_pressed == OP_ASK_CANCEL) {
            ov_let_go();                /* its buttons have gone with it */
        }
        close_alone();
        servo_invalidate();
    }
    /* A programming port that let go of a live output: the operator's set
     * points offered back onto it. */
    ask_restore_follow();
    if (s.out_down && !s.out_press_on && !on) {
        ++s.sup_rev;
        if (ui_hold_tick(&s.out_hold, dt_s)) {
            /* The set point is looked at again as the hold completes: it
             * can have risen past a standard servo's rating since the press
             * -- a run's end putting it back, or SUPPLY -- and then the ON
             * goes through the HV warning instead. */
            if (hv_set_point()) {
                ui_hold_reset(&s.out_hold);
                s.out_down = false;
                if (!s.ov_have) {
                    ask_hv_on();
                }
            } else {
                supply_screen_ask_on(SUPPLY_BY_SERVO);
            }
        }
    }
    if (s.out_hold.flash_ms > 0) {
        ui_hold_flash_step(&s.out_hold, dt_s);
        ++s.sup_rev;
    }
    /* The PROG 5V box: its hold, and what it shows moving. */
    {
        const uint32_t rev = s.p5.rev;
        prog5v_box_tick(&s.p5, dt_s);
        if (s.p5.rev != rev) {
            ++s.power_rev;
            svs_cur_follow();       /* the PROG 5V's current, where it feeds */
        }
    }
    if (supply_screen_set_v() != s_seen.v
        || supply_screen_set_i() != s_seen.i) {
        s_seen.v = supply_screen_set_v();
        s_seen.i = supply_screen_set_i();
        ++s.sup_rev;
    }

    /* The HV warning's hold: the voltage goes to the supply when it
     * completes. */
    const char *ask_no = s.ask.open && s.ask.hv ? ask_hold_why() : NULL;
    if ((ask_no != NULL) != s.ask.grey) {
        s.ask.grey = ask_no != NULL;
        ++s.ask.rev;
    }
    if (s.ask.open && s.ask.down) {
        ++s.ask.rev;
        if (ask_no != NULL) {
            /* The PD mini went quiet under the hold: no ON is asked. */
            ui_hold_reset(&s.ask.hold);
            s.ask.down = false;
            ov_let_go();
            ui_action_refused(ask_no);
        } else if (ui_hold_tick(&s.ask.hold, dt_s)) {
            ov_let_go();
            ask_apply();
            ui_hold_spend(&s.ask.hold);     /* the press goes with it */
        }
    }

    /* The warning's hold: the profile goes into force when it completes. */
    if (s.warn.open && s.warn.down) {
        ++s.warn.rev;
        if (ui_hold_tick(&s.warn.hold, dt_s)) {
            ui_hold_spend(&s.warn.hold);    /* the press goes with it */
            s.warn.open = false;
            s.warn.down = false;
            ov_let_go();
            if (!svs_profile_refused()) {
                apply_profile(s.warn.type, s.warn.hz);
            }
        }
    }

    /* KST EXPERT MODE's hold on DUT: the mode turns ON when it completes. */
    kx_tick(dt_s);

    /* TEST's ARM + START: its hold, its steps, then the run. */
    test_frame(dt_s);

    /* LIMIT RUN's ARM + START, then its sequence and the run. */
    lim_hold_step(dt_s);
    lim_tick(dt_s);
    /* The flashes of the holds that fired: the frames keep coming while
     * one runs. */
    lim_hold_flash(dt_s);
    ghost_frame(&s.ask.hold, s.ask.open, dt_s, &s.ask.rev);
    ghost_frame(&s.warn.hold, s.warn.open, dt_s, &s.warn.rev);
    flash_frame(&s.kx_hold, dt_s, &s.kx_rev);
    /* AUTO on RUDDER: START's hold, then the run. */
    rauto_frame(dt_s);
    test_tell();                /* a LEAVE after a run's end is over */
    /* RUDDER's -10us or +10us held: its repeats. */
    rudder_tick(dt_s);

    if (s.driving) {
        s.pulse += dt_s * 3.6f;         /* a little under two seconds a cycle */
        if (s.pulse > 6.28318f) {
            s.pulse -= 6.28318f;
        }
    }

    /*
     * With nothing reporting, the arm still must not arrive before a servo
     * could: it chases the command at the configured speed instead of
     * snapping to it, which is the only thing standing in for travel time
     * when there is no hardware to measure.  With feedback this does nothing,
     * because the measurement has already placed the arm.
     */
    if (s.have_feedback) {
        s.shown_cmd = svs_us_to_cmd(svs_deg_to_us_f(s.shown_deg));
        remember_shown();
        return;
    }
    /*
     * In the units the far end slews in -- its command across the range a
     * command carries -- and at its rate, svs_slew_of(); at 100% there is none
     * and the output is drawn at the command at once.  An angle a second
     * would not be: with CENTER off the middle a degree is a different share
     * of the command on either side, and PAUSE, which keeps the servo where
     * the horn is drawn, would keep it somewhere else.
     */
    if (s_sw.c.dr.on) {
        remember_shown();       /* drawn above, in its own mapping */
        return;
    }
    const float per_ms = slew_per_ms(s.speed_pct);
    const float step = (per_ms < 0.0f) ? -1.0f : per_ms * dt_s * 1000.0f;
    const float want = svs_us_to_cmd(svs_deg_to_us_f(s.commanded_deg));
    const float next = chase_cmd(s.shown_cmd, want, step);

    if (next == want) {
        s.shown_cmd = want;
        if (s.shown_deg != s.commanded_deg) {
            s.shown_deg = s.commanded_deg;
            ++s.dial_rev;
        }
        remember_shown();
        return;
    }
    s.shown_cmd = next;
    s.shown_deg = us_to_deg_f(svs_cmd_to_us(s.shown_cmd));
    ++s.dial_rev;
    remember_shown();
}
