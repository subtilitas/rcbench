/**
 * @file
 * @brief The SERVO screens' ARM: the one file that holds and changes its state.
 *
 * The state is static here: what the screen knows of the bench and of its
 * own asks (ui_value_gate.h), who asked the ARM, ARM's hold with its
 * contact, and the count of profile changes an ARM is answered with.  It
 * holds the edges of the value's state (value_edge()), the bench's report,
 * a refused ARM, the frame of the hold, and the ARM and DISARM the
 * RECEIVER screen leaves for the panel.  The other files read and move it
 * through servo_screen_arm_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "outputs.h"
#include "prog_registry.h"
#include "rx_cancel.h"
#include "rx_pass_map.h"
#include "servo_limrun.h"
#include "servo_node_target.h"
#include "ui_value_gate.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"

/** @brief ARM's state. */
typedef struct {
    /** @brief Whether the commanded value follows its controls: the bench's
     *  report, an ARM posted whose arm has not landed yet -- collected by
     *  the panel, which arms only once the release it owes has been
     *  written -- and a DISARM or STOP not yet answered.  gate.armed is
     *  what the ARM button reads. */
    ui_value_gate_t gate;
    /** @brief The bench is armed for any role, the motor's included: what
     *  keeps the programmer off the port while the motor is armed and this
     *  screen's surfaces are not (servo_screen_set_bench_armed()). */
    bool      bench;
    ui_hold_t hold;        /**< ARM's hold                               */
    bool      down;        /**< a press is on the ARM button             */
    int       id;          /**< which contact it is                      */
    bool      port_held;   /**< a programmer holds the port: ARM takes no
                                press                                    */
    uint32_t  profile_rev; /**< the changes to what a command carries: the
                                profile, the pulses, trim, travel        */
    uint32_t  said_rev;    /**< profile_rev as the bench's ARM, or the rest
                                after it, last said it                   */
    bool      own;         /**< the bench's ARM is one this screen asked:
                                not the RECEIVER screen's                */
    bool      rx;          /**< the RECEIVER screen asked the bench's ARM
                                (servo_screen_rx_post()) and has not ended
                                it: this screen's ARM-side effects (the
                                profile backstop, the rest said again)
                                leave it alone                           */
} svs_arm_t;

/** @brief The one instance. */
static svs_arm_t s_arm;

static void value_edge(ui_value_edge_t edge, servo_test_abort_t why);

void svs_arm_reset(void)
{
    memset(&s_arm, 0, sizeof(s_arm));
}

/* ------------------------------------------------------- what it is now */

bool svs_armed(void)
{
    return s_arm.gate.armed;
}

bool svs_arm_asked(void)
{
    return s_arm.gate.arm_asked;
}

bool value_live(void)
{
    return ui_value_live(&s_arm.gate);
}

bool svs_bench_armed(void)
{
    return s_arm.bench;
}

bool bench_arming(void)
{
    return svs_armed() || svs_arm_asked() || s_arm.down || s_arm.bench;
}

bool svs_arm_down(void)
{
    return s_arm.down;
}

ui_hold_t *svs_arm_hold(void)
{
    return &s_arm.hold;
}

/* ARM takes no press while the programmer holds the port: programming and
 * an armed bench are exclusive.  DISARM is always taken. */
bool svs_arm_locked(void)
{
    return (prog_holds() || servo_arm_refusal() != NULL || servo_limrun_running(&s.lim)
            || servo_rauto_running(&s.ra.run))
           && !s_arm.gate.armed;
}

/* ------------------------------------------------------- asked and dropped */

uint32_t svs_arm_posted(void)
{
    s_arm.said_rev = s_arm.profile_rev;
    const uint32_t ask = ui_value_new_ask();
    ui_value_ask_arm(&s_arm.gate, ask);
    s_arm.own = true;
    s_arm.rx  = false;
    return ask;
}

void svs_disarm_posted(void)
{
    ui_value_drop_arm(&s_arm.gate);
    s_arm.own = false;
}

void svs_arm_dropped(void)
{
    ui_value_drop_arm(&s_arm.gate);
}

void svs_arm_leave(servo_test_abort_t why)
{
    value_edge(ui_value_ask_leave(&s_arm.gate), why);
}

void svs_arm_left(void)
{
    (void)ui_value_hide(&s_arm.gate);
    svs_arm_hold_drop();
}

void svs_profile_moved(void)
{
    ++s_arm.profile_rev;
}

void svs_profile_said(void)
{
    s_arm.said_rev = s_arm.profile_rev;
}

bool svs_arm_rests(void)
{
    return (s_arm.gate.armed && !s_arm.rx) || s_arm.gate.arm_asked;
}

/* --------------------------------------------------------------- the hold */

void svs_arm_hold_begin(int id, int hint)
{
    s_arm.down = true;
    s_arm.id   = id;
    ui_hold_begin(&s_arm.hold, hint);
    ++s.arm_rev;
}

void svs_arm_hold_spend(void)
{
    ui_hold_spend(&s_arm.hold);
    s_arm.down = false;
}

void svs_arm_hold_drop(void)
{
    ui_hold_reset(&s_arm.hold);
    s_arm.down = false;
}

bool svs_arm_hold_leave(void)
{
    if (!ui_hold_leave(&s_arm.hold)) {
        return false;
    }
    s_arm.down = false;
    return true;
}

bool svs_arm_stop(void)
{
    if (!s_arm.down && !(s_arm.hold.held_s > 0.0f)) {
        return false;
    }
    svs_arm_hold_drop();
    return true;
}

void svs_arm_touch_lost(void)
{
    /* DISARM acts on its press and takes no hold.  A press of ARM still
     * down on a bench that reads armed without its hold having fired is a
     * finger on DISARM all the same, and switches to SAFE.  Arming has
     * already sent its command by the time the finger lifts, so cancelling
     * one part way asks for nothing, which is correct. */
    if (s_arm.gate.armed && s_arm.down && !s_arm.hold.fired) {
        svs_ask_disarm();
    }
}

bool svs_arm_event(const touch_event_t *evt)
{
    if (!s_arm.down || evt->point.id != s_arm.id) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /* A finger that leaves ARM abandons the hold -- see
         * ui_hold_leave(). */
        if (!s_arm.gate.armed
            && !gfx_rect_contains(svs_arm_rect(), evt->point.x, evt->point.y)
            && svs_arm_hold_leave()) {
            ++s.arm_rev;
        }
        return true;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        /* Arming is a hold that has already sent its command by the
         * time the finger lifts; disarming acted on its press. */
        (void)ui_hold_end(&s_arm.hold, evt, svs_arm_rect());
        s_arm.down = false;
        ++s.arm_rev;
        return true;
    }
    return false;
}

/* -------------------------------------------------------------- the frame */

void svs_arm_follow(void)
{
    /* An output the receiver feeds while an ARM of this screen is asked
     * (ENABLE is taken in SAFE only, so this should not happen): the ARM
     * ends, all outputs off, and the alert names the output.  A bench the
     * RECEIVER screen armed for the pass-through (servo_screen_rx_post()) is
     * not this screen's ARM and stays. */
    if (!s_arm.gate.armed && !s_arm.gate.arm_asked) {
        s_arm.own = false;
    }
    if (s_arm.own) {
        const char *fed = rxp_servo_refusal();
        if (fed != NULL) {
            svs_ask_disarm();
            ui_router_set_alert(fed);
        }
    }
    /* An ARM asked as a programmer took a pin: the IOmcu refuses it, and no
     * answer comes to wait for. */
    if (s_arm.gate.arm_asked && !s_arm.gate.armed && prog_holds()) {
        ui_value_drop_arm(&s_arm.gate);
        /* The drop says why: the refusal may not reach this screen. */
        ui_router_set_alert(prog_reg_hold_alert());
    }
    if (prog_holds() != s_arm.port_held) {
        s_arm.port_held = prog_holds();
        ++s.arm_rev;
    }
}

void svs_arm_frame(float dt_s)
{
    if (s_arm.down && svs_arm_locked() && svs_arm_hold_leave()) {
        /* The port was found held under a hold of ARM: no arm is sent, and the
         * alert says why. */
        if (prog_holds()) {
            ui_router_set_alert(prog_reg_hold_alert());
        }
        ++s.arm_rev;
    }
    if (s_arm.down && !s_arm.gate.armed) {
        ++s.arm_rev;
        if (ui_hold_tick(&s_arm.hold, dt_s) && !drive_arm_fired()) {
            post(SERVO_CMD_ARM, 0);
        }
    }
    if (s_arm.hold.flash_ms > 0) {
        ui_hold_flash_step(&s_arm.hold, dt_s);
        ++s.arm_rev;   /* keep the frames coming while it flashes */
    }
}

/* ------------------------------------------------- the edges and the bench */

/**
 * @brief What an edge of the value's state does, in one place.
 *
 * Into LIVE: the value is the rest.
 *
 * Out of LIVE, to LEAVING or to OFF: everything that drives the servo by
 * itself ends -- a run, ended as @p why, a sweep, a pause, a drag, and a
 * held position, which a change of SPEED or of the profile would otherwise
 * say again -- and a motion command not yet taken is not sent.  The value
 * shown stays where it was last driven: the release a run ends with moves
 * none, because the value is no longer live (release()).
 * @param edge the edge of the value's state
 * @param why why a run ended, when one does
 */
static void value_edge(ui_value_edge_t edge, servo_test_abort_t why)
{
    if (edge == UI_VALUE_EDGE_LEFT) {
        test_end_now(why);
        svs_drop_motion();
        stop_sweep();
        s.dragging         = false;
        s.driving          = false;
        s.knob_had_driving = false;
        ++s.ctrl_rev;
    }
    if (edge == UI_VALUE_EDGE_LIVE) {
        /*
         * The bench armed: the pins drive every surface at its rest, the
         * release the arm pays having put them there, whatever this screen
         * commanded before.  The value shown is that rest, and the first
         * input starts from it.  Without feedback the horn is drawn there
         * at once, as the output is: nothing slews to a rest it is
         * already at.
         */
        s.commanded_deg = svs_rest_deg();
        if (!s.have_feedback) {
            s.shown_cmd = (float)outputs_role_rest(OUT_ROLE_SURFACE);
            s.shown_deg = s.commanded_deg;
            /* And where it was drawn before the arm is no part of where
             * a sweep started after it begins. */
            s.trail_n = 0u;
        }
        ++s.ctrl_rev;
    }
}

void servo_screen_set_armed(bool armed)
{
    const bool was = s_arm.gate.armed;
    value_edge(ui_value_report(&s_arm.gate, armed), SERVO_TEST_AB_DISARMED);
    if (was == armed) {
        return;
    }
    /* A finger on the dial does not carry its drag across the edge: after
     * an arm the first input is a new press, and a disarmed dial takes
     * none. */
    svs_drag_end();
    /*
     * Nothing is being held across this edge, in either direction.  An arm
     * starts from nothing -- the panel drops the position and the slot on the
     * way through -- and a disarm holds nothing by definition.  A screen that
     * went on believing it was driving would say a discarded position again
     * on the next change of profile, trim or travel, onto a bench that is
     * now armed.
     */
    s.driving = false;
    /* Nor is what the knob found before the edge: a withdrawal after it
     * puts back no drive from the other side. */
    s.knob_had_driving = false;
    stop_sweep();
    if (armed) {
        ui_hold_reached(&s_arm.hold);
        /*
         * The profile changed after ARM was asked for and nothing answered
         * it yet: the rest is restated under the profile in force, its
         * range and rate in the panel's order.  reissue() answers a change
         * while the arm is on its way, so this is the backstop.
         */
        if (!s_arm.rx && s_arm.profile_rev != s_arm.said_rev) {
            post(SERVO_CMD_RELEASE, 0);
            s_arm.said_rev = s_arm.profile_rev;
        }
    } else {
        /*
         * Disarmed, however it happened -- this screen's button, a STOP, a
         * dead touch, or the far end.  Nothing is being held any more: the
         * rings must stop pulsing, and a change to the profile, the trim or
         * the travel must not say a position again and rebuild a command
         * the stop had just released.
         */
        s_arm.rx = false;
        svs_drop_motion();
        /* The flash says the bench armed; disarmed, it is over, so both
         * buffers end on ARM's own colour. */
        s_arm.hold.flash_ms = 0;
        if (ui_hold_left(&s_arm.hold)) {
            /* The bench disarmed under a finger still down on the button, and
             * the hold ended with it; see ui_hold_left(). */
            s_arm.down = false;
        }
    }
    ++s.arm_rev;
    ++s.ctrl_rev;
}

void servo_screen_arm_refused(uint32_t ask)
{
    if (!ui_value_refused(&s_arm.gate, ask)) {
        return;
    }
    /* A finger still on ARM after its hold posted is no press any more:
     * the button draws released and the programmer may take its port. */
    svs_arm_hold_drop();
    ++s.arm_rev;
    ++s.ctrl_rev;
}

void servo_screen_set_bench_armed(bool armed)
{
    s_arm.bench = armed;
}

/*
 * DISARM asked of an armed bench: the value leaves LIVE here and not at the
 * bench's answer (value_edge()).  The release a run ends with is replaced
 * by the disarm, which lets go of the output.
 */
void svs_ask_disarm(void)
{
    svs_arm_leave(SERVO_TEST_AB_DISARMED);
    post(SERVO_CMD_DISARM, 0);
}

/* --------------------------------------------------- the RECEIVER's ARM */

/** @brief The RECEIVER screen's ARM or DISARM, not yet taken. */
static servo_cmd_t s_rx_cmd;

bool servo_screen_holds_surface_role(void)
{
    return s_arm.gate.arm_asked || s.pending.kind == SERVO_CMD_ARM
           || (s_arm.gate.armed && s_arm.own) || svs_seq_busy()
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
        s_arm.rx = true;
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
    s_arm.rx = false;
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
