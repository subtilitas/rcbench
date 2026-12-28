/**
 * @file
 * @brief The SERVO screen's presses, dial and knob.
 *
 * The SERVO screen's presses: the controls a DOWN that stops what the
 * bench drives reaches first, the dial, the knob, and every press, move
 * and release on the screen's own controls.  The state and the seam are
 * servo_screen_int.h and servo_screen_core_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog_registry.h"
#include "servo_end_ask.h"
#include "servo_screen.h"

#include <math.h>

#include "servo_limrun.h"
#include "servo_node_target.h"
#include "ui_screen.h"
#include "ui_slider.h"
#include "ui_widgets.h"

/* Last: the layout macros of the headers it includes have short names
 * (W, H, PAD), which no header included after it may meet. */
#include "servo_screen_core_int.h"

/**
 * @brief The drag's time constant, ms: the dial's target follows the finger
 *        through a one-pole filter this slow.
 *
 * The GT911 is read every 10.5ms and the panel draws every 16.6ms, so a
 * finger moving at a steady 90deg a second reaches the screen as 0.5
 * to 2.1deg a frame where 1.5 is right; the servo is sent the same
 * beat.  20ms is about one touch read and one frame: the steps even out,
 * and the command lags a steady drag by 20ms, 1.8deg at 90deg
 * a second.
 */
#define SV_DRAG_TAU_MS 20.0f

/** @brief How close the filtered target comes to the finger's before it
 *         is set to it, degrees: well under a pulse's microsecond. */
#define SV_DRAG_SNAP_DEG 0.01f

/**
 * @brief The drag's filtered target (svs_drag_tick()).
 *
 * On from the press on the dial while the value is live, through the drag
 * and after the finger lifts until the target has reached the finger's
 * last angle.  Any other command, a stop, a disarm or a value that is no
 * longer live ends it at once: it never outlasts an arm cycle.
 */
typedef struct {
    bool  on;      /**< the filter commands the dial               */
    bool  posting; /**< the filter's own post is under way          */
    bool  restating; /**< reissue() says the held position again    */
    float goal;    /**< the finger's angle, held to TRAVEL, degrees  */
    float out;     /**< the filtered target last commanded, degrees  */
} drag_filter_t;

/** @brief The finger on the dial and the knob, which command the horn. */
typedef struct {
    bool          dragging; /**< a finger drags the dial */
    int           drag_id;  /**< the contact that drags it */
    drag_filter_t df;       /**< the drag's filtered target */
    /* The knob's position command waiting in s.pending: valid while
     * s.post_count is still knob_post, with what to put back if it is
     * withdrawn -- the commanded angle before the knob, and whether a
     * position was pending before it. */
    bool     knob_live;  /**< the knob's command is waiting in s.pending */
    bool     knob_had_cmd;  /**< a command was pending before the knob's */
    bool     knob_had_driving;  /**< the output was being driven before it */
    uint32_t knob_post;  /**< the post count at which it was posted */
    float    knob_prev_deg;  /**< the commanded angle before it, degrees */
    /** @brief A finger owned the dial at some point since
     * servo_screen_knob_frame(). */
    bool     knob_finger;
    /** @brief The settings, a sweep or a test owned the horn at some point since
     * servo_screen_knob_frame(), even if it let go again before the turn is
     * applied. */
    bool     knob_owned;
} dial_input_t;

/** @brief The one instance. */
static dial_input_t s_dial;

void svs_touch_reset(void)
{
    s_dial = (dial_input_t){ 0 };
}

bool svs_dragging(void)
{
    return s_dial.dragging;
}

void svs_drag_release(void)
{
    s_dial.dragging = false;
}

void svs_drag_restate(bool on)
{
    s_dial.df.restating = on;
}

void svs_knob_taken(void)
{
    s_dial.knob_live = false;
}

void svs_knob_no_drive(void)
{
    s_dial.knob_had_driving = false;
}

/*
 * The controls whose press stops what the bench drives, where svs_event_body()
 * hands a DOWN at (x, y) to them now: DISARM while the button reads DISARM,
 * STOP TEST in TEST's result box while its run is under way, ARM + START
 * on RUDDER AUTO, TEST and LIMIT RUN while its sequence or its run is
 * under way (a tap there stops it), ARM on LIVE, SWEEP and RUDDER while
 * its steps run, the supply row of KST's and HITEC's READY card while
 * it reads ON, and HITEC's MOVE SERVO while it reads ON and its FIND STOP
 * key whose side searches.
 * The router hands a press on one of them through the alert band and the
 * band's help bubble (ui_screen_t's safe_at); everything else under those
 * stays theirs, ARM included.  The order of the checks is svs_event_body()'s.
 */
bool svs_safe_at(int x, int y)
{
    if (s.fn == SERVO_FN_HUB || svs_list_shown()) {
        return false;           /* the bench is SAFE under both */
    }
    if (ready_shown()) {
        /* ARM + START stops a sequence or a run on its press; the READY
         * card drives nothing. */
        if (gfx_rect_contains(ready_hold_rect(), x, y)) {
            return ready_hold_stops();
        }
        if (gfx_rect_contains(ready_card_rect(), x, y)) {
            return false;
        }
    }
    if (drive_shown()) {
        /* ARM's steps stop on a press of the button; the rows drive
         * nothing. */
        if (svs_seq_busy() && gfx_rect_contains(svs_arm_rect(), x, y)) {
            return true;
        }
        if (gfx_rect_contains(ready_card_rect(), x, y)) {
            return false;
        }
    }
    if (prog_ready_shown()) {
        /* KST's and HITEC's supply row while it reads ON switches it off;
         * the rest of the card drives nothing. */
        if (prog_ready_stops_at(x, y)) {
            return true;
        }
        if (gfx_rect_contains(ready_card_rect(), x, y)) {
            return false;
        }
    }
    if (svs_arm_stops() && gfx_rect_contains(svs_arm_rect(), x, y)) {
        return true;
    }
    if (modal_open()) {
        return false;
    }
    if (prog_shown_set() != NULL) {
        /* The session's own stops: HITEC's MOVE SERVO while it reads ON
         * and the FIND STOP key whose side searches.  A page of rows
         * covers the session. */
        return rows_page() < 0
               && gfx_rect_contains(overlay_area(), x, y)
               && prog_ps_safe_at(prog_shown_set(), x, y);
    }
    if (!drive_shown() && prog5v_box_shown() && prog5v_box_on()
        && gfx_rect_contains(prog5v_box_button(&s.p5), x, y)) {
        return true;
    }
    if (run_box_shown() && gfx_rect_contains(test_btn_rect(), x, y)) {
        return svs_test_running();
    }
    return false;
}

/* ------------------------------------------------------------------ events */

/**
 * @brief Whether a touch is close enough to the horn's sweep to mean the horn.
 * @param px the column, body pixels
 * @param py the line, body pixels
 * @param deg receives the angle from the horn's center, degrees, up positive;
 *            not written on false
 * @return true from 30px off the shaft to 34px past the arc, within 104
 *         degrees of the center and not over the case
 */
static bool on_the_dial(int px, int py, float *deg)
{
    const float dx = (float)(px - SHAFT_X);
    const float dy = (float)(SHAFT_Y - py);
    const float r  = sqrtf(dx * dx + dy * dy);
    /* Generous inside, bounded outside: a finger landing short of the horn
     * still means the horn, and one landing well past the arc means the
     * card behind it. */
    if (r < 30.0f || r > (float)ARC_R + 34.0f) {
        return false;
    }
    if (dx < -30.0f) {
        return false;      /* left of the shaft is the case, not the sweep */
    }
    const float phi = atan2f(dy, dx) * 180.0f / 3.14159265358979f;
    if (phi < -104.0f || phi > 104.0f) {
        return false;
    }
    *deg = phi;
    return true;
}

/* Latches that something other than the knob holds the horn: the knob
 * moves it on LIVE and on RUDDER only, and never under the automatic
 * test, a LIMIT RUN (to the end of its session's leave) or AUTO's run. */
void svs_knob_note_owner(void)
{
    if ((!live_shown() && !rudder_shown()) || svs_test_running()
        || svs_lim_running() || lim_leaving()
        || svs_rauto_running() || svs_sweeping() || svs_paused()) {
        s_dial.knob_owned = true;
    }
}

void servo_screen_knob_frame(void)
{
    s_dial.knob_finger = false;
    s_dial.knob_owned  = false;
    svs_knob_note_owner();
}

void svs_knob_withdraw(void)
{
    if (!s_dial.knob_live) {
        return;
    }
    s_dial.knob_live = false;
    if (s.post_count != s_dial.knob_post
        || s.pending.kind != SERVO_CMD_POSITION) {
        return;     /* something else was posted over it since */
    }
    s.commanded_deg = s_dial.knob_prev_deg;
    /* Held as before the knob only on an armed bench: a stop or a disarm
     * since the knob's post holds nothing, and a screen that read itself as
     * driving would say the position again on the next change of SPEED. */
    s.driving       = s_dial.knob_had_driving && value_live();
    ++s.ctrl_rev;
    if (s_dial.knob_had_cmd) {
        s.pending.value_us = svs_deg_to_us(s.commanded_deg);
    } else {
        s.pending.kind = SERVO_CMD_NONE;
    }
}

/* ------------------------------------------------------------ the drag */

/**
 * @brief The finger moved on the dial to @p deg: the filter's new goal,
 *        held to TRAVEL.  A drag whose filter another command ended starts
 *        it again from the commanded angle, so the horn moves on from where
 *        it is.  The frame commands it, and only while the value is live
 *        (svs_drag_tick()).
 * @param deg the finger's angle, degrees
 */
static void drag_follow(float deg)
{
    if (!s_dial.df.on) {
        s_dial.df.on  = true;
        s_dial.df.out = s.commanded_deg;
    }
    s_dial.df.goal = clamp_travel(deg);
}

void svs_drag_filter_end(void)
{
    s_dial.df.on = false;
}

void svs_drag_end(void)
{
    s_dial.dragging = false;
    svs_drag_filter_end();
}

void svs_drag_on_post(servo_cmd_kind_t kind, uint16_t us)
{
    (void)kind;
    (void)us;
    /* Only the filter's own post and reissue()'s restatement leave it
     * running.  Every other command ends it, the knob's included, even one
     * that comes to the pulse the filter last sent. */
    if (!s_dial.df.on || s_dial.df.posting || s_dial.df.restating) {
        return;
    }
    svs_drag_filter_end();
}

void svs_drag_tick(float dt_s)
{
    if (!s_dial.df.on) {
        return;
    }
    /* A disarm, a stop or SAFE: nothing more is commanded. */
    if (!value_live()) {
        svs_drag_filter_end();
        return;
    }
    if (!(dt_s > 0.0f)) {
        return;
    }
    /* By the frame's own length, so the target follows the finger at the
     * same pace at 30, 60 or 120 frames a second. */
    const float share = 1.0f - expf(-dt_s * 1000.0f / SV_DRAG_TAU_MS);
    float next = s_dial.df.out + (s_dial.df.goal - s_dial.df.out) * share;
    if (fabsf(s_dial.df.goal - next) < SV_DRAG_SNAP_DEG) {
        next = s_dial.df.goal;
    }
    if (next != s_dial.df.out) {
        s_dial.df.out     = next;
        s_dial.df.posting = true;
        (void)svs_command(next);
        s_dial.df.posting = false;
    }
    if (!s_dial.dragging && s_dial.df.out == s_dial.df.goal) {
        svs_drag_filter_end();  /* there: the finger's last angle */
    }
}

void servo_screen_knob_cancel(void)
{
    svs_knob_withdraw();
}

static void end_dial_drag(void);

bool servo_screen_knob_shown(void)
{
    return (live_shown() || rudder_shown()) && !svs_test_running()
           && !svs_lim_running() && !lim_leaving()
           && !svs_rauto_running() && !svs_sweeping() && !svs_paused();
}

float servo_screen_travel_deg(void)
{
    return s.travel_deg;
}

void servo_screen_pulse_ends(uint16_t *min_us, uint16_t *max_us)
{
    if (min_us != NULL) {
        *min_us = s.min_us;
    }
    if (max_us != NULL) {
        *max_us = s.max_us;
    }
}

float servo_screen_commanded_deg(void)
{
    return s.commanded_deg;
}

bool servo_screen_dial_press(void)
{
    /* As CENTER's press, a sweep included: it stops.  A test, a limit run
     * and an AUTO run keep the horn, and so does a command the knob may
     * not overwrite. */
    if (!value_live() || (!live_shown() && !rudder_shown())
        || svs_test_running() || svs_lim_running()
        || lim_leaving() || svs_rauto_running()
        || (s.pending.kind != SERVO_CMD_NONE
            && s.pending.kind != SERVO_CMD_POSITION)) {
        return false;
    }
    end_dial_drag();
    stop_sweep();
    s.commanded_deg = 0.0f;
    post(SERVO_CMD_CENTER, svs_deg_to_us(0.0f));
    ++s.ctrl_rev;
    return true;
}

void servo_screen_knob(float span_fraction)
{
    svs_knob_note_owner();
    if (span_fraction == 0.0f || s_dial.dragging || s_dial.knob_finger
        || s_dial.knob_owned) {
        return;
    }
    /* A turn while the value is not live moves nothing and is not kept:
     * the next turn after an arm starts from the value the arm set. */
    if (!value_live()) {
        return;
    }
    /*
     * Posts only into an empty slot or over a position, which it may replace
     * as a drag does.  A release, an arm, a disarm, a hold or a sweep waiting
     * to be taken is not the knob's to overwrite; its delta is dropped.
     */
    if (s.pending.kind != SERVO_CMD_NONE
        && s.pending.kind != SERVO_CMD_POSITION) {
        return;
    }
    const float before = s.commanded_deg;
    const bool  was_knob = s_dial.knob_live && s.post_count == s_dial.knob_post;
    const bool  had_cmd  = s.pending.kind == SERVO_CMD_POSITION;
    const bool  was_driving = s.driving;
    const uint32_t posts = s.post_count;
    (void)svs_command(before + span_fraction * 2.0f * s.travel_deg);
    if (s.post_count != posts) {
        if (!was_knob) {
            s_dial.knob_prev_deg = before;
            s_dial.knob_had_cmd  = had_cmd;
            s_dial.knob_had_driving = was_driving;
        }
        s_dial.knob_live = true;
        s_dial.knob_post = s.post_count;
    }
}

/**
 * @brief Ends a drag on the dial that is still running.  Its filter ends
 *        with it, where it has got to: no command follows (svs_drag_tick()).
 *        A finger that was on the dial still owned it in this frame, so the
 *        knob stays out of the frame.
 */
static void end_dial_drag(void)
{
    if (s_dial.dragging) {
        s_dial.knob_finger = true;
        svs_drag_end();
    }
}

void svs_event_body(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    prog_armed(bench_arming());
    if (s.fn == SERVO_FN_HUB) {
        hub_event(evt);
        return;
    }
    /* LIMIT RUN's question over the left column. */
    if (s.fn == SERVO_FN_LIMRUN && !modal_open() && ea_event(evt, page_area())) {
        return;
    }
    const int px = evt->point.x, py = evt->point.y;
    /* A page of rows covers the session on KST. */
    const prog_page_set_t *ps = (rows_page() < 0) ? prog_shown_set() : NULL;

    /* The SETTINGS list takes every event while it shows; a panel it
     * opened takes them over it. */
    if (svs_list_shown() && !modal_open()) {
        ui_setlist_event(&s.sl, evt);
        return;
    }
    /* RUDDER's, AUTO's, the footer's and the PORT button's own presses,
     * the session's, then the pages' and the panels'. */
    if (evt->type != TOUCH_EVENT_DOWN && wb_rest(evt)) {
        return;
    }
    if (ps != NULL && prog_ps_has_press(ps, evt->point.id)
        && evt->type != TOUCH_EVENT_DOWN) {
        prog_ps_event(ps, evt);
        return;
    }
    /* The overlay's own press: its moves and its release are its. */
    if (s.ov_have && evt->point.id == s.ov_id
        && evt->type != TOUCH_EVENT_DOWN) {
        ov_rest(evt);
        return;
    }

    if (evt->type == TOUCH_EVENT_DOWN) {
        /*
         * A press with the id of a drag on the dial or on SPEED that is
         * still latched ends it, wherever the press lands;
         * ui_slider_event() gives the reason.  A release can go missing, and
         * a later contact reusing the track id would command a position, or
         * a rate, with no press on the control.  A press of another
         * contact is a second finger and leaves both drags running: one
         * finger on the dial, another on SPEED.
         */
        if (s_dial.dragging && evt->point.id == s_dial.drag_id) {
            end_dial_drag();
        }
        ui_slider_release_contact(&s.speed, evt->point.id);
        if (foot_down(evt)) {
            return;
        }
        /* KST and HITEC: WRITE in the footer's middle, no ARM, and the
         * READY card in the output card's place.  The supply row that
         * reads ON stops an output: it takes its press under a panel too,
         * as svs_safe_at() names it. */
        if (prog_ready_shown()) {
            if (prog_write_down(evt)) {
                return;
            }
            if (gfx_rect_contains(ready_card_rect(), px, py)) {
                if (!modal_open() || prog_ready_stops_at(px, py)) {
                    (void)ready_down(evt);
                }
                return;
            }
        }
        /* RUDDER AUTO, TEST and LIMIT RUN: the footer's ARM + START and
         * the READY card in the output card's place; nothing of the
         * output card is there to press. */
        if (ready_shown()
            && (gfx_rect_contains(ready_hold_rect(), px, py)
                || gfx_rect_contains(ready_card_rect(), px, py))) {
            /* A press on the hold during the steps or the run ends them,
             * whatever is open over the screen. */
            const bool stops =
                gfx_rect_contains(ready_hold_rect(), px, py)
                && ready_hold_stops();
            if (stops) {
                close_panels();
                (void)ready_hold_down(evt);
            } else if (!modal_open() && !ready_hold_down(evt)) {
                (void)ready_down(evt);
            }
            return;
        }
        /* LIVE, SWEEP and RUDDER: the READY rows over the output card's
         * controls; a row's fix opens nothing over a panel. */
        if (drive_shown() && gfx_rect_contains(ready_card_rect(), px, py)) {
            if (!modal_open()) {
                (void)ready_down(evt);
            }
            return;
        }
        /* Their SET row: SET V and SET A open the keypad on release, over
         * a panel as well, which the keypad replaces. */
        if (drive_set_down(evt)) {
            return;
        }
        /* The type pill under them: its tap opens the profile. */
        if (drive_shown() && gfx_rect_contains(drive_tag_rect(), px, py)) {
            if (!modal_open()) {
                (void)drive_tag_down(evt);
            }
            return;
        }
        if (modal_open() && gfx_rect_contains(overlay_area(), px, py)) {
            /* One press at a time in the panels and the pages. */
            if (!s.ov_have) {
                ov_down(evt);
            }
            return;
        }
        if (ps != NULL && gfx_rect_contains(overlay_area(), px, py)) {
            /* A stop of the session acts on the press, whatever other
             * fingers hold: WRITE's hold and a press held on a panel
             * refuse every other press here, not this one. */
            const bool stop = prog_ps_safe_at(ps, px, py);
            if (!stop && prog_write_pressed()) {
                /* The footer's WRITE writes the draft its hold began
                 * with: nothing in the session changes under it. */
                ui_action_refused(TR(FOOT_PRESS_HELD));
            } else if (stop || !s.ov_have) {
                prog_ps_event(ps, evt);
            }
            return;
        }
        if (run_box_shown() && gfx_rect_contains(test_btn_rect(), px, py)) {
            /* STOP TEST ends the run on the press, as a stop does; CLOSE
             * puts the result away. */
            if (svs_test_running()) {
                test_end_now(SERVO_TEST_AB_OPERATOR);
            } else {
                test_box_set(false);
            }
            ++s.ctrl_rev;
            return;
        }
        if (ps == NULL && wb_task() != UI_WB_LIVE
            && gfx_rect_contains(page_area(), px, py)) {
            if (!s.ov_have) {
                if (rows_page() >= 0) {
                    ov_down(evt);
                } else if (wb_task() == UI_WB_PROGRAM) {
                    /* KST or HITEC whose session closed: nothing here. */
                } else if (wb_task() == UI_WB_RUDDER) {
                    rudder_down(evt);
                } else {
                    test_page_down(evt);
                }
            }
            return;
        }
        float deg;
        if (live_shown() && on_the_dial(px, py, &deg)) {
            /* Refused while the value is not live: the press is the dial's
             * and takes no drag, so a bench armed under it moves nothing
             * until the next press. */
            if (!value_live()) {
                return;
            }
            /* The drag is the contact's that began it: a second finger on
             * the dial takes nothing from it. */
            if (s_dial.dragging) {
                return;
            }
            /* A finger on the dial takes the horn from a sweep, and from a
             * run. */
            test_end_now(SERVO_TEST_AB_OPERATOR);
            stop_sweep();
            s_dial.dragging = true;
            s_dial.knob_finger = true;
            s_dial.drag_id  = evt->point.id;
            /* The press is commanded at once, as a tap; the drag after it
             * through the filter, from here. */
            if (svs_command(deg)) {
                s_dial.df = (drag_filter_t){ .on = true,
                                            .goal = s.commanded_deg,
                                            .out = s.commanded_deg };
            }
            return;
        }
        if (gfx_rect_contains(drive_act_rect(SERVO_FN_LIVE), px, py)) {
            /* A position like any other, and refused like one. */
            if (!value_live()) {
                return;
            }
            /* CENTER takes the horn from a drag a second finger makes, as
             * SWEEP and RELEASE do. */
            end_dial_drag();
            test_end_now(SERVO_TEST_AB_OPERATOR);
            stop_sweep();
            s.commanded_deg = 0.0f;
            post(SERVO_CMD_CENTER, svs_deg_to_us(0.0f));
            ++s.ctrl_rev;
        } else if (gfx_rect_contains(drive_act_rect(SERVO_FN_SWEEP), px, py)) {
            end_dial_drag();
            test_end_now(SERVO_TEST_AB_OPERATOR);
            svs_toggle_sweep();
        } else if (gfx_rect_contains(drive_release_rect(), px, py)) {
            test_end_now(SERVO_TEST_AB_OPERATOR);
            stop_sweep();
            release();
        } else if (gfx_rect_contains(svs_arm_rect(), px, py)) {
            /* LIVE, SWEEP and RUDDER: KST's and HITEC's WRITE and the
             * ARM + START of RUDDER AUTO, TEST and LIMIT RUN take their
             * presses above. */
            (void)drive_arm_press(evt);
        }
    }

    if (svs_arm_event(evt)) {
        return;
    }

    if (s_dial.dragging && evt->point.id == s_dial.drag_id) {
        s_dial.knob_finger = true;
        if (evt->type == TOUCH_EVENT_MOVE) {
            float deg;
            if (on_the_dial(px, py, &deg)) {
                drag_follow(deg);
            }
            return;
        }
        if (evt->type == TOUCH_EVENT_UP) {
            /* The target goes on to the last angle the finger gave, when
             * the finger lifted.  A release the router or the tracker made
             * (TOUCH_FLAG_NO_TAP) is no lift: the filter stops where it is,
             * and nothing is commanded after it. */
            if (touch_event_is_tap_up(evt)) {
                s_dial.dragging = false;
            } else {
                svs_drag_end();
            }
            return;
        }
    }

    if (ui_slider_event(&s.speed, evt)) {
        s.speed_pct = (int)(s.speed.value + 0.5f);
        /* The rate is part of the command, so a held output takes the new
         * one rather than waiting for the next drag.  Not a paused sweep:
         * the hold moves nothing, and the resume carries the new rate. */
        if (!svs_paused()) {
            reissue();
        }
        ++s.ctrl_rev;
    }
}
