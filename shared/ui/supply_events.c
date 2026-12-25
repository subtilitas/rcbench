/**
 * @file supply_events.c
 * @brief The SUPPLY screen's events: a touch on the set points, the rail,
 *        the footer's OUTPUT and SETTINGS, the SETTINGS list, the keypad and
 *        the question, and the frame's tick.  supply_screen.c holds the state, the commands and the
 *        screen's interface (supply_screen.h); supply_screen_int.h is what it
 *        shares with this file and supply_draw.c.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>

#include "graph_key.h"
#include "off_press.h"
#include "prog_registry.h"
#include "settings.h"
#include "supply_screen.h"
#include "ui_hero.h"
#include "ui_keypad.h"
#include "ui_screen.h"
#include "ui_slider.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_footer.h"
#include "ui_widgets.h"
#include "ui_workbench.h"

#include "supply_screen_int.h"

/* ------------------------------------------------------------------ keypad */

/**
 * @brief Opens the keypad for a set point.
 * @param target KP_SET_V for the voltage; anything else opens it for the
 *               current limit
 */
static void open_keypad(int target)
{
    if (target == KP_SET_V) {
        ui_keypad_open(&s.kp, sup_overlay_area(), TR(SUP_VOLTAGE), "V", s.cv,
                       s.eff.v_min, s.eff.v_max, 2);
    } else {
        ui_keypad_open(&s.kp, sup_overlay_area(), TR(SUP_CURRENT_LIMIT), "A",
                       s.ci,
                       s.eff.i_min, s.eff.i_max, 2);
    }
    s.kp_target  = target;
    supply_invalidate();
}

/**
 * @brief Takes the keypad's result: applies the value OK handed back, and
 *        forgets the target once the keypad has shut.
 * @param r how it ended; UI_KEYPAD_NONE while it is open changes nothing
 * @param v the value typed, volts or amps; read on UI_KEYPAD_OK only
 */
static void keypad_done(ui_keypad_result_t r, float v)
{
    if (r == UI_KEYPAD_NONE) {
        if (s.kp.open) {
            return;
        }
    } else if (r == UI_KEYPAD_OK) {
        if (s.kp_target == KP_SET_V) {
            ui_slider_set(&s.v_slider, supply_snap(v, s.eff.v_min, s.eff.v_max,
                                                   s.eff.v_step));
            s.kp_target = KP_NONE;
            sup_propose(FROM_KEYPAD);
        } else if (s.kp_target == KP_SET_I) {
            ui_slider_set(&s.i_slider, supply_snap(v, s.eff.i_min, s.eff.i_max,
                                                   s.eff.i_step));
            s.kp_target = KP_NONE;
            sup_propose(FROM_KEYPAD);
        }
    }
    s.kp_target = KP_NONE;
    supply_invalidate();
}

/* ------------------------------------------------------------------ events */

/**
 * @brief A set point moved by @p dv volts and @p di amps, snapped to the caps.
 * @param dv the voltage's change, V; 0 leaves it
 * @param di the current limit's change, A; 0 leaves it
 */
static void nudge(float dv, float di)
{
    ui_slider_set(&s.v_slider, supply_snap(s.v_slider.value + dv, s.eff.v_min,
                                           s.eff.v_max, s.eff.v_step));
    ui_slider_set(&s.i_slider, supply_snap(s.i_slider.value + di, s.eff.i_min,
                                           s.eff.i_max, s.eff.i_step));
    ++s.set_rev;
    sup_propose(FROM_SLIDER);
}

void sup_take(const touch_event_t *evt, int code)
{
    s.have_press = true;
    s.press_id   = evt->point.id;
    s.pressed    = code;
    ++s.ctrl_rev;
    ++s.ov_rev;
}

/**
 * @brief A press on a control a programming port's hold locks: the alert
 *        band says why it takes none.
 */
static void held_refused(void)
{
    ui_router_set_alert(prog_reg_esc_holds() ? TR(SUP_HELD_REFUSED_ESC)
                                                     : TR(SUP_HELD_REFUSED));
}

const char *sup_on_why(void)
{
    if (supply_screen_port_held()) {
        return prog_reg_esc_holds() ? TR(SUP_HELD_REFUSED_ESC)
                                    : TR(SUP_HELD_REFUSED);
    }
    return s.sup.online ? NULL : TR(SUP_ON_NOT_ANSWERING);
}

/** @brief A press on the grey OUTPUT ON: its reason in the alert band, as an
 *         alert while a port holds the supply, else as a notice. */
static void sup_on_refused(void)
{
    if (supply_screen_port_held()) {
        held_refused();
    } else {
        ui_action_refused(sup_on_why());
    }
}

/**
 * @brief Where a press takes the SIMULATED line: its button, from the top of
 *        the body to the page, so the 40px button is a finger tall.
 * @return the area, px
 */
static gfx_rect_t model_line_hit(void)
{
    const gfx_rect_t r = sup_model_line_rect();
    return (gfx_rect_t){ r.x, 0, r.w, OV_Y };
}

/**
 * @brief A contact coming down: the control under it takes the press,
 *        the output and the peaks first, whatever covers the left column.
 * @param evt the DOWN event
 */
static void down(const touch_event_t *evt)
{
    const int x = evt->point.x, y = evt->point.y;

    /* No press is held, so a drag still latched on a track is a gesture
     * whose release went missing: it ends here. */
    ui_slider_release(&s.v_slider);
    ui_slider_release(&s.i_slider);

    /* The output and the peaks work whatever covers the left column. */
    if (gfx_rect_contains(s.out_rect, x, y)) {
        if (supply_screen_output_live()) {
            /* OUTPUT OFF acts on the press, whoever holds the supply: a
             * stop waits for no lift, and a finger that slides off or a
             * touch that is lost has switched off already.  An ON asked
             * and not reported counts as on: the press takes it back.
             * The press stays the contact's and its release asks
             * nothing. */
            off_press_note();
            sup_post_off();
            sup_take(evt, P_OUTPUT);
            s.press_on = true;
            ++s.out_rev;
            return;
        }
        /* The button is grey then, and a press on it names the reason. */
        if (sup_on_why() != NULL) {
            sup_on_refused();
            return;
        }
        sup_take(evt, P_OUTPUT);
        s.press_on = false;
        ui_hold_begin(&s.hold, TX_HOLD_HINT_OUTPUT_ON);
        ++s.out_rev;
        return;
    }
    if (gfx_rect_contains(s.reset_rect, x, y)) {
        sup_take(evt, P_RESET);
        return;
    }
    if (gfx_rect_contains(supply_screen_graph_rect(), x, y)) {
        sup_take(evt, P_GRAPH);
        return;
    }
    /* The PROG 5V box, on LIVE with nothing over it; locked while a port
     * holds the ports' 5V or it is not read, and the band says why. */
    if (sup_p5_shown()
        && gfx_rect_contains(prog5v_box_button(&s.p5), x, y)) {
        if (prog5v_box_press(&s.p5)) {
            sup_take(evt, P_PROG5V);
        } else {
            ui_router_set_alert(TR(P5_LOCKED));
        }
        return;
    }
    /* A question being asked is answered before anything else is opened. */
    if (s.confirm_open) {
        if (gfx_rect_contains(s.apply_btn, x, y)) {
            sup_take(evt, P_APPLY);
        } else if (gfx_rect_contains(s.discard_btn, x, y)) {
            sup_take(evt, P_DISCARD);
        }
        return;
    }
    /* SETTINGS, over the keypad too: the list covers OUTPUT OFF, so it
     * opens with the output off only, and the band says why it does not. */
    if (gfx_rect_contains(ui_footer_rect(UI_FOOTER_SETTINGS), x, y)) {
        if (supply_screen_output_live()) {
            ui_router_set_alert(TR(FOOT_SETTINGS_ON));
            return;
        }
        sup_take(evt, P_SETTINGS);
        return;
    }
    /* The SIMULATED line, over the keypad too: the list at PD MINI. */
    if (s.model && gfx_rect_contains(model_line_hit(), x, y)) {
        sup_take(evt, P_MODEL_LINE);
        return;
    }
    if (gfx_rect_contains(sup_card_rect(0), x, y)) {
        if (!supply_screen_port_held()) {
            sup_take(evt, P_CARD_V);
        } else {
            held_refused();
        }
        return;
    }
    if (gfx_rect_contains(sup_card_rect(1), x, y)) {
        if (!supply_screen_port_held()) {
            sup_take(evt, P_CARD_I);
        } else {
            held_refused();
        }
        return;
    }

    if (s.kp.open) {
        if (gfx_rect_contains(sup_overlay_area(), x, y)) {
            sup_take(evt, P_KEYPAD);
            (void)ui_keypad_event(&s.kp, evt, NULL);
        }
        return;
    }
    /* LIVE, nothing over the left column: its own controls. */
    if (gfx_rect_contains((gfx_rect_t){ TAB_X, TAB_Y, TAB_W, TAB_H }, x, y)) {
        sup_take(evt, P_TABS);
        (void)ui_tabs_event(&s.tabs, evt);
        return;
    }
    if (supply_screen_port_held()) {
        /* No set point moves, and the band says why. */
        if (gfx_rect_contains(s.v_slider.track, x, y)
            || gfx_rect_contains(s.i_slider.track, x, y)
            || gfx_rect_contains(s.v_down, x, y)
            || gfx_rect_contains(s.v_up, x, y)
            || gfx_rect_contains(s.i_down, x, y)
            || gfx_rect_contains(s.i_up, x, y)
            || gfx_rect_contains(sup_set_value_rect(0), x, y)
            || gfx_rect_contains(sup_set_value_rect(1), x, y)) {
            held_refused();
        }
        return;
    }
    if (gfx_rect_contains(s.v_slider.track, x, y)
        || gfx_rect_contains(s.i_slider.track, x, y)) {
        const bool v = gfx_rect_contains(s.v_slider.track, x, y);
        sup_take(evt, v ? P_V_SLIDER : P_I_SLIDER);
        if (ui_slider_event(v ? &s.v_slider : &s.i_slider, evt)) {
            ++s.set_rev;
            /* Live as it moves, unless the change needs a question: then
             * the release asks it. */
            if (!sup_confirm_needed(FROM_SLIDER)) {
                sup_propose(FROM_SLIDER);
            }
        }
        return;
    }
    const struct { gfx_rect_t r; int code; float dv, di; } k_steps[] = {
        { s.v_down, P_V_DOWN, -NUDGE_V, 0.0f },
        { s.v_up,   P_V_UP,    NUDGE_V, 0.0f },
        { s.i_down, P_I_DOWN,  0.0f, -NUDGE_I },
        { s.i_up,   P_I_UP,    0.0f,  NUDGE_I },
    };
    for (size_t k = 0; k < sizeof(k_steps) / sizeof(k_steps[0]); ++k) {
        if (gfx_rect_contains(k_steps[k].r, x, y)) {
            /* On the press: a fine step should feel immediate. */
            sup_take(evt, k_steps[k].code);
            nudge(k_steps[k].dv, k_steps[k].di);
            return;
        }
    }
    if (gfx_rect_contains(sup_set_value_rect(0), x, y)) {
        sup_take(evt, P_VALUE_V);
    } else if (gfx_rect_contains(sup_set_value_rect(1), x, y)) {
        sup_take(evt, P_VALUE_I);
    }
}

/**
 * @brief The release of the press, over the control it began on.
 * @param was the control the press began on, P_*
 * @param x the release's column, body pixels
 * @param y its line, body pixels
 */
static void released(int was, int x, int y)
{
    switch (was) {
    case P_RESET:
        if (gfx_rect_contains(s.reset_rect, x, y)) {
            supply_own_ask_reset(&s.own);
        }
        break;
    case P_GRAPH:
        /* LOGS on the last SUPPL log, or why not in the band. */
        if (gfx_rect_contains(s.graph_rect, x, y)
            && !graph_key_tap(GRAPH_KEY_SUPPLY)) {
            ui_action_refused(graph_key_note(GRAPH_KEY_SUPPLY));
        }
        break;
    case P_CARD_V:
        if (gfx_rect_contains(sup_card_rect(0), x, y)) {
            open_keypad(KP_SET_V);
        }
        break;
    case P_CARD_I:
        if (gfx_rect_contains(sup_card_rect(1), x, y)) {
            open_keypad(KP_SET_I);
        }
        break;
    case P_VALUE_V:
        if (gfx_rect_contains(sup_set_value_rect(0), x, y)) {
            open_keypad(KP_SET_V);
        }
        break;
    case P_VALUE_I:
        if (gfx_rect_contains(sup_set_value_rect(1), x, y)) {
            open_keypad(KP_SET_I);
        }
        break;
    case P_SETTINGS:
        if (gfx_rect_contains(ui_footer_rect(UI_FOOTER_SETTINGS), x, y)
            && !supply_screen_output_live()) {
            ui_keypad_close(&s.kp);
            s.kp_target = KP_NONE;
            ui_tabs_cancel(&s.tabs);
            sup_list_open(false);
        }
        break;
    case P_MODEL_LINE:
        if (gfx_rect_contains(model_line_hit(), x, y)) {
            ui_keypad_close(&s.kp);
            s.kp_target = KP_NONE;
            ui_tabs_cancel(&s.tabs);
            supply_screen_open_pdmini();
        }
        break;
    case P_APPLY:
        /* Only while the question still stands: a release drained in the
         * frame that dropped the ON it was about, or of a stop, must not
         * apply it. */
        if (gfx_rect_contains(s.apply_btn, x, y) && s.confirm_open
            && sup_confirm_stands()) {
            sup_confirm_close(true);
        }
        break;
    case P_DISCARD:
        if (gfx_rect_contains(s.discard_btn, x, y)) {
            sup_confirm_close(false);
        }
        break;
    default:
        break;
    }
}

/*
 * The press this screen holds ends without its release.  Every gesture is
 * dropped, which asks for nothing.  A press on OUTPUT OFF asked its OFF as
 * it came down (down()), so a release that never came loses none.  An ON
 * this screen has posted and the application has not
 * collected is dropped: the hold that posted it may have completed on a
 * contact that had gone.  An ON already collected stays asked, with its
 * owner, until the application reports what became of it; a leave switches
 * off an ON reported on.  A key held on the keypad is let go of; what was
 * typed stays.
 */
void sup_drop_press(void)
{
    (void)supply_own_drop_on(&s.own);
    supply_own_settle(&s.own);
    ui_slider_release(&s.v_slider);
    ui_slider_release(&s.i_slider);
    /* A drag whose release went missing changes nothing: the slider goes
     * back to the set point the supply has. */
    if (s.pressed == P_V_SLIDER || s.pressed == P_I_SLIDER) {
        ui_slider_set(&s.v_slider, s.cv);
        ui_slider_set(&s.i_slider, s.ci);
        ++s.set_rev;
    }
    ui_hold_reset(&s.hold);
    prog5v_box_cancel(&s.p5);
    ui_tabs_cancel(&s.tabs);
    ui_keypad_cancel_press(&s.kp);
    sup_let_go();
    ++s.ctrl_rev;
    ++s.out_rev;
}

/**
 * @brief A DOWN while another contact holds the press: OUTPUT OFF and
 *        PROG 5V OFF switch off at once, as the first contact's press does
 *        (down()): a stop counts on the press whatever other fingers hold.  The press held stays its contact's,
 *        and any other DOWN takes nothing.  A drag on a V or A track under
 *        OUTPUT OFF ends there, as sup_drop_press() ends one: the set point
 *        keeps what the drag gave the supply live, and the drag's later
 *        moves and its lift change nothing.  Its contact still holds the
 *        press until it lifts.
 * @param evt the DOWN event
 */
static void stop_down(const touch_event_t *evt)
{
    const int x = evt->point.x, y = evt->point.y;

    if (supply_screen_output_live()
        && gfx_rect_contains(s.out_rect, x, y)) {
        off_press_note();
        sup_post_off();
        if (s.pressed == P_OUTPUT && !s.press_on) {
            /* A hold on OUTPUT ON another contact began ends with the
             * stop: it would complete after it and ask ON again.  The
             * contact keeps the press, which now asks nothing. */
            ui_hold_reset(&s.hold);
            s.press_on = true;
        }
        if (s.pressed == P_V_SLIDER || s.pressed == P_I_SLIDER) {
            ui_slider_release(&s.v_slider);
            ui_slider_release(&s.i_slider);
            ui_slider_set(&s.v_slider, s.cv);
            ui_slider_set(&s.i_slider, s.ci);
            ++s.set_rev;
            /* The contact keeps the press, as a press held does, so its
             * moves and its release reach no control. */
            s.pressed = P_NONE;
        }
        ++s.out_rev;
        ++s.ctrl_rev;
    } else if (sup_p5_shown() && prog5v_box_live() && prog5v_box_stops()
               && gfx_rect_contains(prog5v_box_button(&s.p5), x, y)) {
        /* A hold on PROG 5V ON another contact began ends with the stop:
         * it would complete after it and ask ON again. */
        prog5v_box_cancel(&s.p5);
        off_press_note();
        prog5v_box_ask_off(PROG5V_BY_SUPPLY);
        ++s.p5.rev;
    }
}

/* OUTPUT OFF and PROG 5V OFF, the controls here whose press stops what
 * the bench drives: the router hands a press on one through the alert
 * band and the band's help bubble (ui_screen_t's safe_at).  OUTPUT ON and
 * PROG 5V ON are none. */
bool sup_safe_at(int x, int y)
{
    if (supply_screen_output_live()
        && gfx_rect_contains(s.out_rect, x, y)) {
        return true;
    }
    return sup_p5_shown() && prog5v_box_stops()
           && gfx_rect_contains(prog5v_box_button(&s.p5), x, y);
}

void sup_event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    /* The SETTINGS list covers the body: every press is the list's. */
    if (sup_list_shown()) {
        sup_list_event(evt);
        if (!sup_list_shown()) {
            supply_invalidate();
        }
        return;
    }
    /*
     * One contact holds the screen at a time, and that is decided before
     * any widget sees the event: a second finger on a track while the first
     * holds OUTPUT OFF would otherwise move the set point of a live output,
     * and on a button it would take over the record of the first press and
     * lose its release.  A stop is the exception: OUTPUT OFF and PROG 5V
     * OFF act on every contact's DOWN, the first's in down() and a
     * further one's in stop_down().
     */
    if (evt->type == TOUCH_EVENT_DOWN) {
        /* A contact comes down once between two releases, so a DOWN with
         * the id of the press held says that contact has gone and its
         * release with it.  Kept, the press would refuse every later touch
         * and take this contact's release for its own. */
        if (s.have_press && evt->point.id == s.press_id) {
            sup_drop_press();
        }
        if (!s.have_press) {
            down(evt);
        } else {
            stop_down(evt);
        }
        return;
    }
    if (!s.have_press || evt->point.id != s.press_id) {
        return;
    }
    const int x = evt->point.x, y = evt->point.y;
    const bool up = (evt->type == TOUCH_EVENT_UP);
    switch (s.pressed) {
    case P_KEYPAD: {
        float v = 0.0f;
        const ui_keypad_result_t r = ui_keypad_event(&s.kp, evt, &v);
        if (up) {
            sup_let_go();
        }
        keypad_done(r, v);
        return;
    }
    case P_V_SLIDER:
    case P_I_SLIDER: {
        ui_slider_t *sl = (s.pressed == P_V_SLIDER) ? &s.v_slider : &s.i_slider;
        if (ui_slider_event(sl, evt)) {
            ++s.set_rev;
            if (!sup_confirm_needed(FROM_SLIDER)) {
                sup_propose(FROM_SLIDER);
            }
        }
        if (up) {
            sup_let_go();
            /* A release the finger did not make -- the router's, at the
             * home tag or a change of screen, or the tracker's for a jump
             * -- asks no question: the drag ends as sup_drop_press() ends one,
             * with what it already gave the supply live and nothing more. */
            if (touch_event_is_tap_up(evt)) {
                sup_propose(FROM_SLIDER);
            }
            /* The drag is over, so the slider can be written: it shows the
             * set point it was snapped to, or, while a question is open,
             * the one the supply keeps until it is answered. */
            ui_slider_set(&s.v_slider, s.cv);
            ui_slider_set(&s.i_slider, s.ci);
            ++s.set_rev;
        }
        return;
    }
    case P_PROG5V:
        if (!up) {
            if (prog5v_box_drag(&s.p5, x, y)) {
                sup_let_go();
            }
            return;
        }
        prog5v_box_release(&s.p5, evt);
        sup_let_go();
        return;
    case P_TABS:
        if (ui_tabs_event(&s.tabs, evt)) {
            supply_invalidate();
        }
        if (up) {
            sup_let_go();
        }
        return;
    case P_OUTPUT:
        if (!up) {
            /* A finger that leaves the switch abandons the hold. */
            if (!s.press_on && !gfx_rect_contains(s.out_rect, x, y)
                && ui_hold_leave(&s.hold)) {
                sup_let_go();
                ++s.out_rev;
            }
            return;
        }
        {
            (void)ui_hold_end(&s.hold, evt, s.out_rect);
            ++s.out_rev;
            /* Off acted on its press (down()); on is a hold that has
             * already sent its command by the time the finger lifts.  The
             * release asks nothing: an ON reported during a hold does not
             * make its release an OFF. */
            sup_let_go();
        }
        return;
    default:
        if (up) {
            const int was = s.pressed;
            sup_let_go();
            /* A release the finger did not make ends the press and
             * activates nothing. */
            if (touch_event_is_tap_up(evt)) {
                released(was, x, y);
            }
        }
        return;
    }
}

gfx_rect_t supply_screen_graph_rect(void)
{
    return (graph_key_state(GRAPH_KEY_SUPPLY) != GRAPH_KEY_HIDDEN)
               ? s.graph_rect : (gfx_rect_t){ 0, 0, 0, 0 };
}

void sup_tick(float dt_s)
{
    /* GRAPH's look: the last SUPPL log, ARMED, a log open. */
    const uint32_t gsig = graph_key_sig(GRAPH_KEY_SUPPLY);
    if (gsig != s.graph_sig) {
        s.graph_sig = gsig;
        ++s.ctrl_rev;
    }
    sup_pd_tick();
    sup_list_tick(dt_s);
    /* The list hides OUTPUT OFF: an output that goes on under it, from a
     * programming port or the link, closes it, and OUTPUT OFF shows. */
    if (sup_list_shown() && supply_screen_output_live()) {
        sup_list_close();
    }
    /* A question about a live output goes once there is none: off, and no
     * ON on its way -- a STOP or a lost touch can drop one that was -- or
     * once a stop has come since it was asked. */
    if (s.confirm_open && !sup_confirm_stands()) {
        s.confirm_open = false;
        if (s.pressed == P_APPLY || s.pressed == P_DISCARD) {
            sup_let_go();                   /* its buttons have gone with it */
        }
        ++s.set_rev;
        supply_invalidate();
    }
    if (s.pressed == P_OUTPUT && !s.press_on && !s.own.on
        && !supply_screen_port_held()) {
        ++s.out_rev;
        if (sup_on_why() != NULL) {
            /* The PD mini went quiet under the hold: no ON is asked. */
            ui_hold_reset(&s.hold);
            sup_let_go();
            sup_on_refused();
        } else if (ui_hold_tick(&s.hold, dt_s)) {
            sup_post_on(SUPPLY_BY_SUPPLY);
        }
    }
    if (s.hold.flash_ms > 0) {
        ui_hold_flash_step(&s.hold, dt_s);
        ++s.out_rev;
    }
    /* The PROG 5V box: its hold; a press it dropped (a port took the
     * supply) is over here too. */
    prog5v_box_tick(&s.p5, dt_s);
    if (s.pressed == P_PROG5V && !s.p5.pressed) {
        sup_let_go();
    }
    /* The box coming or going (a board change, the link) repaints the
     * card it sits in. */
    if (sup_p5_shown() != s.p5_shown) {
        s.p5_shown = sup_p5_shown();
        supply_invalidate();
    }
}
