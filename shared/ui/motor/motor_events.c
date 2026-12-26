/**
 * @file motor_events.c
 * @brief The MOTOR & ESC screen's events: a touch on the strip, the rail,
 *        LIVE's page and the pages of the other tasks, and the frame's tick.
 *        motor_screen.c holds the state, the commands and the screen's
 *        interface (motor_screen.h); motor_live_int.h is what it shares with
 *        this file and motor_draw.c.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdint.h>
#include <string.h>

#include "motor_screen.h"
#include "settings.h"
#include "ui_slider.h"
#include "ui_tabs.h"
#include "ui_value_gate.h"
#include "prog_registry.h"
#include "outputs_node.h"
#include "outputs_screen.h"
#include "port_view.h"
#include "ui_footer.h"
#include "ui_widgets.h"

#include "motor_balance.h"
#include "motor_live_int.h"

/* ------------------------------------------------------------------ events */

/**
 * @brief Another task is shown.  A press on the page that went goes with it: a
 *        drag on the throttle, a step button, PLOT or TABLE half pressed, a value
 *        on PROGRAM.  ARM is in the footer, which stays, and keeps its press.  The
 *        page is repainted whole.
 */
static void task_changed(void)
{
    mo_end_drag();
    ui_tabs_cancel(&s.tabs);
    msp_cancel();
    mpp_cancel_press();
    if (s.pressed == 3 || s.pressed == 4) {
        s.pressed    = 0;
        s.have_press = false;
    }
    motor_invalidate();
    ++s.ctrl_rev;
    ++s.thr_rev;
    ++s.arm_rev;
}

/**
 * @brief A session opened over the body: the presses the screen held go, as at a
 *        change of task -- a hold of ARM, a throttle drag, a step button, a tab --
 *        and the session's first frame is painted whole.  ARM and the throttle
 *        are out of sight under it, so a bench that is not SAFE switches to SAFE
 *        first: a DISARM held by another finger, whose release the session takes,
 *        is posted here, and no output drives under a session that hides DISARM.
 */
static void session_opened(void)
{
    if (!mo_bench_safe()) {
        mo_post(MOTOR_CMD_DISARM, 0.0f);
    }
    mo_end_drag();
    ui_tabs_cancel(&s.tabs);
    mwb_cancel();
    if (s.pressed == 1 && !s.gate.armed) {
        ui_hold_reset(&s.arm);
    }
    s.pressed    = 0;
    s.have_press = false;
    motor_invalidate();
    ++s.ctrl_rev;
    ++s.arm_rev;
}

bool motor_screen_open_program(const prog_page_set_t *ps)
{
    if (ui_router_current() != SCREEN_MOTOR || ps == NULL || !mwb_select(UI_WB_PROGRAM)) {
        return false;
    }
    task_changed();
    if (!mpp_open(ps)) {
        return false;
    }
    session_opened();
    return true;
}

/**
 * @brief The TARGET row tapped: OUTPUTS, where the throttle's pins are bound, on
 *        the protocol they are bound as; on the PROG PORT entry of a DShot
 *        programming port the throttle drives alone; on the overview while they
 *        are bound as several or none is known.  The router leaves this screen for it, which
 *        switches the bench to SAFE as any way out does (leave()); the row takes
 *        the tap only on a SAFE bench.  The home tag there comes back here
 *        (ui_router_parent()), on the task the row was tapped on.
 */
static void open_outputs(void)
{
    const uint8_t ports = motor_dshot_ports();
    /* Motors on the servo node alone: OUTPUTS on the node's board. */
    outputs_node_open_on(motor_node_mask() != 0u && s.thr_pins == 0u
                         && ports == 0u);
    if (s.thr_pins == 0u && ports != 0u && (ports & (ports - 1u)) == 0u) {
        /* One DShot programming port and no slot: its PROG PORT entry. */
        uint8_t k = 0u;
        while ((ports & (1u << k)) == 0u) {
            ++k;
        }
        outputs_screen_open_on_port(k);
    } else if (s.thr_proto != MOTOR_PROTO_MIXED
               && s.thr_proto < OUTBIND_PROTOS) {
        outputs_screen_open_on(s.thr_proto);
    }
    ui_router_goto(SCREEN_OUTPUTS);
    mwb_opened_outputs();
}

/*
 * The controls whose press stops what the bench drives, where mo_event() hands
 * a DOWN at (x, y) to them now: a session's own (a stick run's ABORT), or
 * DISARM on the rail while the button reads DISARM (mo_arm_stops()).  The router hands a
 * press on one through the alert band and the band's help bubble
 * (ui_screen_t's safe_at); ARM is none.
 */
bool mo_safe_at(int x, int y)
{
    const prog_page_set_t *ps = mpp_shown();
    if (ps != NULL) {
        return prog_ps_safe_at(ps, x, y);
    }
    if (msp_shown() || mln_shown() || mbal_kp_shown()) {
        return false;           /* the list or a keypad covers DISARM */
    }
    return mo_arm_stops() && gfx_rect_contains(s.arm_rect, x, y);
}

void mo_close_covers(void)
{
    if (mo_bench_safe()) {
        return;
    }
    /* The list hides DISARM: a bench that leaves SAFE under it, by a report
     * or an ask from elsewhere, closes it, and the screen with DISARM shows
     * again.  RENAME LOG's keyboard and the blade count's keypad the same:
     * each repaints the body whole as it closes. */
    if (msp_shown()) {
        msp_close();
        motor_invalidate();
        ++s.ctrl_rev;
        ++s.arm_rev;
    }
    if (mln_shown()) {
        mln_close();
    }
    if (mbal_kp_shown()) {
        mbal_kp_close();
    }
}

void mo_event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    /* An arm from elsewhere closes what covers DISARM before the press is
     * routed, so a DOWN on DISARM in that frame is DISARM's. */
    mo_close_covers();
    /* RENAME LOG's keyboard covers the body, ARM with it: every press is
     * the keyboard's. */
    if (mln_shown()) {
        (void)mln_event(evt);
        return;
    }
    /* So does BALANCE's blade count keypad, opened only while SAFE. */
    if (mbal_kp_shown()) {
        mbal_kp_event(evt);
        return;
    }
    /* A session on PROGRAM covers the body, the strip row and the rail with
     * it: every press is the session's.  ARM is the session's too, through
     * its own warning and hold. */
    const prog_page_set_t *ps = mpp_shown();
    if (ps != NULL) {
        prog_ps_event(ps, evt);
        return;
    }
    /* The SETTINGS list covers the body: every press is the list's.  Its
     * way out closes it, and the screen is painted whole again. */
    if (msp_shown()) {
        msp_event(evt, mo_endpoints_free());
        if (!msp_shown()) {
            motor_invalidate();
            ++s.ctrl_rev;
            ++s.arm_rev;
        }
        return;
    }
    /* RENAME LOG in the strip row, on LIVE and PROGRAM's list: a press on
     * it is its own, dimmed or live. */
    if (mln_event(evt)) {
        if (mln_shown()) {
            mo_end_drag();
            ui_tabs_cancel(&s.tabs);
            mwb_cancel();
            mpp_cancel_press();
        }
        return;
    }
    /* The strip and the TARGET row first: a press of theirs is theirs. */
    const mwb_ev_t wb = mwb_event(evt, true, mo_target_locked());
    if (wb == MWB_TASK) {
        task_changed();
        return;
    }
    if (wb == MWB_TARGET) {
        open_outputs();
        return;
    }
    if (wb == MWB_TAKEN) {
        ++s.ctrl_rev;           /* the TARGET row draws its press */
        return;
    }
    /* PROGRAM's list has the left column; the rail and the footer stay
     * this file's.  A row's tap may open a session over all of it. */
    const bool on_live = mwb_task() == UI_WB_LIVE;
    if (mwb_task() == UI_WB_PROGRAM && mpp_event(evt)) {
        if (mpp_shown() != NULL) {
            session_opened();
        }
        return;
    }
    /*
     * Each control bumps its own counter, rather than every touch bumping
     * one.  A drag delivers a move per frame, and repainting the buttons
     * with the throttle is what put the drag over two panel frames.
     */
    if (on_live && ui_tabs_event(&s.tabs, evt)) {
        /* The other pane paints over this one's region, so the record of
         * what was drawn there is void -- not merely the chrome's. */
        motor_invalidate();
    } else if (on_live && s.tabs.selected == MOTOR_PANE_BAL) {
        /* TAKE, the method, CLEAR, the blades, the rotor: a measurement,
         * no output moves.  The count's keypad covers DISARM: SAFE only. */
        const ui_screen_id_t was = ui_router_current();
        (void)mbal_event(evt, mo_bal_area(), mo_endpoints_free());
        /* BALANCE NODE opened SETUP: nothing below is this screen's. */
        if (ui_router_current() != was) {
            return;
        }
    }
    /* Refused while the value is not live: the track takes no press, so a
     * bench armed under a finger resting on it moves nothing until the next
     * press, and a drag under way ends.  Out of sight on PROGRAM, it takes
     * none either. */
    const bool live = mo_value_live();
    if (!live || !on_live) {
        mo_end_drag();
    } else {
        const bool was_dragging = s.slider.dragging;
        const bool slider_moved = ui_slider_event(&s.slider, evt);
        if (was_dragging || s.slider.dragging) {
            s.knob_finger = true;
        }
        if (slider_moved) {
            mo_post(MOTOR_CMD_THROTTLE, s.slider.value);
            ++s.thr_rev;
        }
    }

    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        /* One percentage point, on the press rather than the release: this
         * is a fine adjustment and it should feel immediate. */
        if (on_live && (gfx_rect_contains(s.down_rect, x, y)
                        || gfx_rect_contains(s.up_rect, x, y))) {
            /* A throttle like any other, and refused like one: nothing
             * is pressed, moved or posted. */
            if (!live) {
                return;
            }
            const bool up = gfx_rect_contains(s.up_rect, x, y);
            motor_screen_set_throttle(s.slider.value + (up ? 1.0f : -1.0f));
            mo_post(MOTOR_CMD_THROTTLE, s.slider.value);
            s.have_press = true;
            s.press_id   = evt->point.id;
            s.pressed    = up ? 4 : 3;
            /* The button's own fill changes, so the row repaints; the value
             * it moved is on the throttle's counter. */
            ++s.ctrl_rev;
            ++s.thr_rev;
            return;
        }
        if (gfx_rect_contains(s.arm_rect, x, y)) {
            if (mo_arm_stops()) {
                /* DISARM acts on the press: a stop never waits for a lift
                 * that may not come.  An ARM asked and not answered counts
                 * as armed: the press takes it back.  The press takes no
                 * hold, so a finger left on the button arms nothing when
                 * it reads ARM again. */
                mo_post(MOTOR_CMD_DISARM, 0.0f);
                ++s.arm_rev;
                ++s.ctrl_rev;
                return;
            }
            if (s.pressed == 1) {
                return;   /* the hold belongs to the contact that began it */
            }
            if (mo_arm_locked()) {
                /* Programming and an armed bench are exclusive; an arm
                 * with no motor pin drives nothing, and says so. */
                if (mo_no_motor_pin()) {
                    ui_router_set_alert(TR(ALERT_ARM_NO_PIN));
                } else {
                    ui_router_set_alert(prog_reg_hold_alert());
                }
                return;
            }
            s.have_press = true; s.press_id = evt->point.id; s.pressed = 1;
            s.arm_target = motor_node_target();
            s.arm_node_mask = motor_node_mask();
            ui_hold_begin(&s.arm, TX_HOLD_HINT_ARM);
            ++s.arm_rev;
            ++s.ctrl_rev;
        } else if (gfx_rect_contains(s.reset_rect, x, y)) {
            s.have_press = true; s.press_id = evt->point.id; s.pressed = 2;
            ++s.ctrl_rev;
        } else if (gfx_rect_contains(ui_footer_rect(UI_FOOTER_SETTINGS), x,
                                     y)) {
            /* The list covers DISARM and the throttle: it opens on a SAFE
             * bench with ARM not held, and says why it does not. */
            if (!mo_endpoints_free()) {
                ui_router_set_alert(TR(FOOT_SETTINGS_SAFE));
                return;
            }
            s.have_press = true; s.press_id = evt->point.id; s.pressed = 5;
            ++s.ctrl_rev;
        }
        return;
    }
    if (!s.have_press || evt->point.id != s.press_id) {
        return;   /* a second finger cannot steal the first one's release */
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /*
         * A finger that leaves ARM abandons the hold -- see ui_hold_leave().
         * A press that starts on ARM and slides onto the plot would otherwise
         * arm the bench two seconds later.
         */
        if (s.pressed == 1 && !s.gate.armed && !gfx_rect_contains(s.arm_rect, x, y)
            && ui_hold_leave(&s.arm)) {
            s.pressed = 0;
            ++s.arm_rev;
            ++s.ctrl_rev;
        }
        return;
    }
    if (evt->type == TOUCH_EVENT_UP) {
        const int was = s.pressed;
        s.have_press = false;
        s.pressed = 0;
        if (was != 0) {
            ++s.ctrl_rev;   /* the button comes back up */
        }
        if (was == 1) {
            /* Whatever was held is abandoned: the fade goes back to green,
             * and an arm that had not completed does not complete later. */
            /* Arming is a hold that has already sent its command by the
             * time the finger lifts; a release that armed nothing sends
             * nothing.  DISARM acted on its press. */
            (void)ui_hold_end(&s.arm, evt, s.arm_rect);
            ++s.arm_rev;
        }
        if (was == 5 && touch_event_is_tap_up(evt)
            && gfx_rect_contains(ui_footer_rect(UI_FOOTER_SETTINGS), x, y)
            && mo_endpoints_free()) {
            mo_end_drag();
            ui_tabs_cancel(&s.tabs);
            mwb_cancel();
            msp_open();
            motor_invalidate();
            ++s.ctrl_rev;
            return;
        }
        if (was == 2 && touch_event_is_tap_up(evt)
            && gfx_rect_contains(s.reset_rect, x, y)) {
            mo_post(MOTOR_CMD_RESET_PEAKS, 0.0f);
            /* The peaks start again from the live reading: a measurement
             * only once one is. */
            memset(s.pk_ok, 0, sizeof(s.pk_ok));
        }
    }
}

/*
 * The two animations ARM carries.  Each advances its own counter, so a frame
 * of either repaints the button's 180 x 28px and nothing else: the control
 * row is 800 x 90, and an animation that asked for the row would put the
 * screen back where the throttle drag was.
 */
void mo_tick(float dt_s)
{
    if (prog_reg_servo_holds() != s.kst_held
        || mo_no_motor_pin() != s.no_pin) {
        s.kst_held = prog_reg_servo_holds();
        s.no_pin   = mo_no_motor_pin();
        ++s.arm_rev;
        ++s.ctrl_rev;
    }
    /* An ARM asked as a programmer took a pin: the IOmcu refuses it, and no
     * answer comes to wait for. */
    if (s.gate.arm_asked && !s.gate.armed && prog_reg_servo_holds()) {
        ui_value_drop_arm(&s.gate);
        /* The drop says why: the refusal may not reach this screen. */
        ui_router_set_alert(prog_reg_hold_alert());
        ++s.arm_rev;
        ++s.ctrl_rev;
    }
    if (s.pressed == 1 && mo_arm_locked()) {
        /* The port was taken under a hold of ARM: the hold ends, and says why. */
        s.pressed = 0;
        ui_hold_reset(&s.arm);
        if (prog_reg_servo_holds()) {
            ui_router_set_alert(prog_reg_hold_alert());
        }
        ++s.arm_rev;
        ++s.ctrl_rev;
    }
    if (s.pressed == 1 && !s.gate.armed) {
        ++s.arm_rev;
        if (ui_hold_tick(&s.arm, dt_s)) {
            /* From the ask, not only from the bench's answer: the bench
             * arms between two frames, and a step button pressed in a frame
             * that still reads it as disarmed posts from this value onto a
             * bench that is armed by the time the command lands. */
            mo_throttle_from_zero();
            mo_post(MOTOR_CMD_ARM, 0.0f);
            /* Asked only when it is posted: a DISARM still waiting to be
             * taken keeps the slot, and no answer comes to an ARM it
             * kept out. */
            if (s.pending.kind == MOTOR_CMD_ARM) {
                ui_value_ask_arm(&s.gate, s.pending.ask);
            }
        }
    }
    if (s.arm.flash_ms > 0) {
        ui_hold_flash_step(&s.arm, dt_s);
        ++s.arm_rev;   /* keep the frames coming while it flashes */
    }
    /* The TARGET row follows the bench and the hold: drawn locked, or
     * taking a press again. */
    if (mo_target_locked() != s.target_locked) {
        s.target_locked = mo_target_locked();
        ++s.ctrl_rev;
    }
    /* And names the DShot ports the throttle drives as they are read. */
    if (port_view_revision() != s.thr_ports_rev) {
        s.thr_ports_rev = port_view_revision();
        ++s.ctrl_rev;
    }
    msp_tick(dt_s, mo_endpoints_free());
    mo_close_covers();
    mln_tick();
    mpp_armed(!mo_bench_safe());
    mpp_tick(dt_s);
}
