/**
 * @file supply_screen.c
 * @brief The SUPPLY screen.  See supply_screen.h.  This file holds the
 *        state, the commands and the screen's interface; supply_events.c
 *        takes the touch events and frames, supply_draw.c draws, and
 *        supply_screen_int.h is what the three share.
 *
 * MOTOR & ESC's frame and its rules for what repaints when: chrome once per
 * framebuffer, the numbers when a sample arrives, the plot when it moves,
 * and each control on its own counter.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdatomic.h>

#include "supply_screen.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "settings.h"
#include "on_clear.h"
#include "ui_keypad.h"
#include "ui_plot.h"
#include "ui_screen.h"
#include "ui_slider.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "ui_workbench.h"

#include "supply_screen_int.h"

const ui_plot_series_t sup_series[S_COUNT] = {
    { "VOLT", "V", 0, 2, 5.0f,  0 },
    { "CURR", "A", 0, 2, 1.0f,  0 },
    { "PWR",  "W", 0, 1, 10.0f, 0 },
    { "VSET", "V", 0, 2, 5.0f,  1 + S_VOLT },
    { "ISET", "A", 0, 2, 1.0f,  1 + S_CURR },
};

/** @brief the tabs' labels, PLOT then TABLE */
static const ui_text_id_t k_tab_labels[] = { TX_MO_TAB_PLOT,
                                              TX_MO_TAB_TABLE };
/* The screen's state; supply_screen_int.h names it s. */
sup_state_t sup_s;

/** @brief Marks every part of the screen to be drawn again. */
static void forget_drawn(void)
{
    s.drawn_mask = 0;
    for (int b = 0; b < 2; ++b) {
        s.drawn_push[b]  = UINT32_MAX;
        s.drawn_plot[b]  = UINT32_MAX;
        s.drawn_ctrl[b]  = UINT32_MAX;
        s.drawn_set[b]   = UINT32_MAX;
        s.drawn_out[b]   = UINT32_MAX;
        s.drawn_ov[b]    = UINT32_MAX;
        s.drawn_kp[b]    = UINT32_MAX;
        s.drawn_list[b]  = UINT32_MAX;
        s.drawn_p5[b]    = UINT32_MAX;
        s.drawn_title[b] = 0xFFu;
        s.drawn_online[b] = 0xFFu;
    }
}

void supply_invalidate(void)
{
    forget_drawn();
}

void sup_bind_colours(void)
{
    s.plot.series[S_VOLT].color  = ui_theme_color(UI_C_VOLT);
    s.plot.series[S_CURR].color  = ui_theme_color(UI_C_CURR);
    s.plot.series[S_POWER].color = ui_theme_color(UI_C_POWER);
    s.plot.series[S_VSET].color  = ui_theme_color(UI_C_VOLT);
    s.plot.series[S_ISET].color  = ui_theme_color(UI_C_CURR);
    /* The names follow the language as the colours follow the theme. */
    s.plot.series[S_VOLT].name  = TR(MO_VOLT);
    s.plot.series[S_CURR].name  = TR(MO_CURR);
    s.plot.series[S_POWER].name = TR(MO_PWR);
    s.v_slider.color = ui_theme_color(UI_C_VOLT);
    s.i_slider.color = ui_theme_color(UI_C_CURR);
}

/**
 * @brief The top of set point @p row's controls.
 * @param row 0 the voltage, 1 the current limit
 * @return their top, px
 */
static int16_t set_ctrl_y(int row)
{
    return (int16_t)(SET_Y0 + row * SET_ROW_H + SET_CTRL_DY);
}

/**
 * @brief Set point @p row's track, between its two step keys.
 * @param row 0 the voltage, 1 the current limit
 * @return the track
 */
static gfx_rect_t set_track(int row)
{
    return (gfx_rect_t){ SET_TRACK_X, set_ctrl_y(row), SET_TRACK_W,
                         SET_CTRL_H };
}

/**
 * @brief Set point @p row's fine step key, down at the track's left end or
 *        up at its right.
 * @param row 0 the voltage, 1 the current limit
 * @param up the step up
 * @return the key
 */
static gfx_rect_t nudge_rect(int row, bool up)
{
    return (gfx_rect_t){ (int16_t)(up ? SET_UP_X : LEFT_X + INNER),
                         set_ctrl_y(row), NUDGE_W, SET_CTRL_H };
}

/**
 * @brief A set point's value, at the right end of its controls: tapped, the
 *        keypad.
 * @param row 0 the voltage, 1 the current limit
 * @return the value's box
 */
gfx_rect_t sup_set_value_rect(int row)
{
    return (gfx_rect_t){ SET_VAL_X, set_ctrl_y(row), SET_VAL_W,
                         SET_CTRL_H };
}

gfx_rect_t sup_card_rect(int i)
{
    return (gfx_rect_t){ RIGHT_X, (int16_t)(RAIL_Y + i * (CARD_H + CARD_GAP)),
                         RIGHT_W, CARD_H };
}

bool sup_on_live(void)
{
    return !sup_list_shown();
}

bool sup_p5_shown(void)
{
    return sup_on_live() && !s.kp.open && !s.confirm_open
           && prog5v_box_shown();
}

gfx_rect_t sup_overlay_area(void)
{
    return (gfx_rect_t){ OV_X, OV_Y, OV_W, OV_H };
}

/**
 * @brief The sliders take the effective caps' ranges and steps; their values are
 * kept and snapped into them.
 */
static void apply_caps(void)
{
    /* Held by a programming port, the set points are the port's: they are
     * brought under the caps when it lets go. */
    if (!s.port_held) {
        s.cv = supply_snap(s.cv, s.eff.v_min, s.eff.v_max, s.eff.v_step);
        s.ci = supply_snap(s.ci, s.eff.i_min, s.eff.i_max, s.eff.i_step);
    }
    s.pend_v = supply_snap(s.pend_v, s.eff.v_min, s.eff.v_max, s.eff.v_step);
    s.pend_i = supply_snap(s.pend_i, s.eff.i_min, s.eff.i_max, s.eff.i_step);
    const float v = s.cv;
    const float i = s.ci;
    ui_slider_init(&s.v_slider, set_track(0), s.eff.v_min, s.eff.v_max,
                   ui_theme_color(UI_C_VOLT));
    ui_slider_init(&s.i_slider, set_track(1), s.eff.i_min, s.eff.i_max,
                   ui_theme_color(UI_C_CURR));
    /* A set point commands nothing until the output is on, and then only a
     * supply's own regulation: a tap that sets the value under it is safe
     * here where it is not on a throttle. */
    ui_slider_set_tap_to_set(&s.v_slider, true);
    ui_slider_set_tap_to_set(&s.i_slider, true);
    ui_slider_set_ticks(&s.v_slider, 4);
    ui_slider_set_ticks(&s.i_slider, 4);
    ui_slider_set(&s.v_slider, supply_snap(v, s.eff.v_min, s.eff.v_max,
                                           s.eff.v_step));
    ui_slider_set(&s.i_slider, supply_snap(i, s.eff.i_min, s.eff.i_max,
                                           s.eff.i_step));
    s.v_slider.dim = s.port_held;
    s.i_slider.dim = s.port_held;
}

/** @brief Reads the operator's limits from the settings. */
static supply_limits_t limits_from_settings(void)
{
    const supply_limits_t l = {
        settings_get(SET_SUPPLY_V_MAX),
        settings_get(SET_SUPPLY_I_MAX),
        settings_get(SET_SUPPLY_TRIP_I),
        settings_get(SET_SUPPLY_TRIP_V),
        settings_get(SET_SUPPLY_TRIP_MS) / 1000.0f,
    };
    return l;
}

/**
 * @brief Whether two set points are one: less than half a step apart.  A
 *        set point snapped again under other caps moves by less.
 * @param a    one set point
 * @param b    the other
 * @param step the step, V or A
 * @return true when they are one
 */
static bool same_point(float a, float b, float step)
{
    return fabsf(a - b) < step * 0.5f;
}

/**
 * @brief Whether a cap's value @p have is @p v: less than half the cap's
 *        step from it.  A value put back by settings_set() is rounded onto
 *        the step.
 * @param cap  the cap's setting
 * @param have the cap's value, in force or stored
 * @param v    the value
 * @return true when @p have is @p v
 */
static bool cap_at(setting_id_t cap, float have, float v)
{
    const setting_def_t *d = settings_def(cap);
    const float half = (d != NULL && d->step > 0.0f) ? d->step * 0.5f
                                                     : 1e-4f;

    return fabsf(have - v) < half;
}

/**
 * @brief Keeps a set point a lowered cap has just brought down, the first
 *        clamp of an edit of that cap that is not saved, with the value the
 *        clamp left and the cap's stored value.  A kept set point that the
 *        caps move again, lower or snapped anew, keeps its first value and
 *        notes where the caps left it.
 * @param b    the kept set point
 * @param was  the set point before the caps were applied
 * @param now  the set point after them
 * @param cap  the cap's setting
 * @param step the set point's step, V or A
 */
static void back_keep(sup_back_t *b, float was, float now, setting_id_t cap,
                      float step)
{
    if (s.port_held) {
        return;
    }
    if (b->on && same_point(was, b->clamp, step)) {
        b->clamp = now;
    } else if (!b->on && now < was && settings_differs(cap)) {
        b->on = true;
        b->back = was;
        b->clamp = now;
        b->cap = settings_stored(cap);
    }
}

/**
 * @brief Lets a kept set point go when the live one is written to another
 *        value: an operator's change, a port's, a restore or another
 *        screen's stands, and nothing is given back over it.
 * @param b    the kept set point
 * @param was  the set point before the write
 * @param now  the set point after it
 * @param step the set point's step, V or A
 */
static void back_seen(sup_back_t *b, float was, float now, float step)
{
    if (!same_point(was, now, step)) {
        b->on = false;
    }
}

/**
 * @brief Writes both live set points, and lets a kept one go where its
 *        value changes (back_seen()).
 * @param v the voltage set point, V
 * @param i the current limit, A
 */
static void backs_seen_to(float v, float i)
{
    back_seen(&s.back_v, s.cv, v, s.eff.v_step);
    back_seen(&s.back_i, s.ci, i, s.eff.i_step);
    s.cv = v;
    s.ci = i;
}

/** @brief How a kept set point stands at a look (back_give()). */
typedef enum {
    BACK_NONE = 0,  /**< nothing kept, or given back now               */
    BACK_ON,        /**< kept for the next OFF of the output that is on */
    BACK_WAIT,      /**< kept while an ON is on its way or a port holds
                         the supply                                    */
} back_t;

/**
 * @brief Gives a kept set point back once its cap is at the stored value
 *        it had at the clamp (DISCARD): never above the cap, and only with
 *        the output off.  A set point written since, or a cap saved at
 *        another value, lets it go.
 * @param b    the kept set point; let go once given or overtaken
 * @param sp   the live set point
 * @param cap  the cap's setting
 * @param lo   the set point's bottom, as the caps allow it
 * @param hi   its top
 * @param step its step
 * @return back_t
 */
static back_t back_give(sup_back_t *b, float *sp, setting_id_t cap,
                        float lo, float hi, float step)
{
    if (!b->on) {
        return BACK_NONE;
    }
    if (!same_point(*sp, b->clamp, step)
        || !cap_at(cap, settings_stored(cap), b->cap)) {
        b->on = false;
        return BACK_NONE;
    }
    if (!cap_at(cap, settings_get(cap), b->cap)) {
        return BACK_NONE;          /* the cap's edit stands */
    }
    const float to = supply_snap(b->back, lo, hi, step);
    if (!(to > *sp)) {
        b->on = false;
        return BACK_NONE;
    }
    if (s.on) {
        return BACK_ON;
    }
    if (s.on_asked || s.pending.on || s.port_held) {
        return BACK_WAIT;
    }
    *sp = to;
    b->on = false;
    return BACK_NONE;
}

/**
 * @brief The set points a lowered cap brought down, given back where their
 *        caps are at the stored values again (sup_refresh_limits()).
 * @param say true to say in the band which set point waits for the
 *            output that is on to go off.  An ON on its way or a port's
 *            hold says nothing: the output is not on, and a port's set
 *            point is not the operator's.
 */
static void back_follow(bool say)
{
    const float was_v = s.cv;
    const float was_i = s.ci;
    const bool on_v = back_give(&s.back_v, &s.cv, SET_SUPPLY_V_MAX,
                                s.eff.v_min, s.eff.v_max,
                                s.eff.v_step) == BACK_ON;
    const bool on_i = back_give(&s.back_i, &s.ci, SET_SUPPLY_I_MAX,
                                s.eff.i_min, s.eff.i_max,
                                s.eff.i_step) == BACK_ON;
    char line[96];

    if (s.cv != was_v) {
        ui_slider_set(&s.v_slider, s.cv);
    }
    if (s.ci != was_i) {
        ui_slider_set(&s.i_slider, s.ci);
    }
    if (!say || (!on_v && !on_i)) {
        return;
    }
    if (on_v && on_i) {
        snprintf(line, sizeof(line), TR(SUP_BACK_VI), (double)s.cv,
                 (double)s.ci);
    } else if (on_v) {
        snprintf(line, sizeof(line), TR(SUP_BACK_V), (double)s.cv);
    } else {
        snprintf(line, sizeof(line), TR(SUP_BACK_I), (double)s.ci);
    }
    ui_router_set_notice(line);
}

/* The limits as the settings hold them now, applied to the sliders.  A set
 * point a lowered cap brings down is kept, and given back when the cap is
 * at its stored value again: at once with the output off, at the next OFF
 * while it is on, and the band says so. */
void sup_refresh_limits(bool persist)
{
    const float was_v = s.cv;
    const float was_i = s.ci;

    s.lim = limits_from_settings();
    s.eff = supply_caps_limited(&s.caps, &s.lim);
    /* A start value over a cap that was lowered under it comes down with
     * it, so the overlay never shows one the restart would not use -- and
     * is kept, or a pair read back that way (a save that reached one key
     * and not the other) would be corrected again at every restart.  An
     * edit in the SETTINGS list keeps it pending with the edit itself. */
    bool corrected = false;
    if (settings_get(SET_SUPPLY_V_START) > s.eff.v_max) {
        settings_set(SET_SUPPLY_V_START, s.eff.v_max);
        corrected = true;
    }
    if (settings_get(SET_SUPPLY_I_START) > s.eff.i_max) {
        settings_set(SET_SUPPLY_I_START, s.eff.i_max);
        corrected = true;
    }
    if (corrected && persist) {
        settings_request_save();
    }
    apply_caps();
    back_keep(&s.back_v, was_v, s.cv, SET_SUPPLY_V_MAX, s.eff.v_step);
    back_keep(&s.back_i, was_i, s.ci, SET_SUPPLY_I_MAX, s.eff.i_step);
    back_follow(true);
    ++s.set_rev;
    ++s.ctrl_rev;
    ++s.ov_rev;
}

/** @brief The screen at its start: the state cleared, every control laid
 *         out, the model's set points. */
static void reset(void)
{
    memset(&s, 0, sizeof(s));
    forget_drawn();
    prog5v_box_init(&s.p5, (gfx_rect_t){ P5_X, P5_Y, P5_W, PROG5V_BOX_H },
                    PROG5V_BY_SUPPLY);
    /* The box's plot of the 5V, SERVO's series and scales. */
    prog5v_box_plot_init(&s.p5_plot);
    prog5v_box_set_plot(&s.p5, &s.p5_plot);
    const supply_caps_t caps = SUPPLY_CAPS_PPS_DEFAULT;
    s.caps = caps;
    /* Nothing limited and no trip until the settings are read, which is
     * the settings' own default. */
    s.lim = (supply_limits_t){ caps.v_max, caps.i_max, 0.0f, 0.0f, 0.1f };
    s.eff = supply_caps_limited(&s.caps, &s.lim);
    ui_plot_init(&s.plot, sup_series, S_COUNT, (float)PLOT_W / SAMPLE_HZ);
    ui_plot_set_running(&s.plot, false);
    sup_list_reset();
    ui_tabs_init_text(&s.tabs, k_tab_labels, SUPPLY_PANE_COUNT,
                      (gfx_rect_t){ TAB_X, TAB_Y, TAB_W, TAB_H });
    /* Where the panel's model starts, so a screen and its model agree before
     * anything has been set. */
    s.cv = 6.0f;
    s.ci = 2.0f;
    apply_caps();
    s.v_down = nudge_rect(0, false);
    s.v_up   = nudge_rect(0, true);
    s.i_down = nudge_rect(1, false);
    s.i_up   = nudge_rect(1, true);
    s.out_rect   = ui_footer_rect(UI_FOOTER_HOLD);
    s.reset_rect = (gfx_rect_t){ RC_X, RESET_Y, RC_W - GRAPH_W - 8, BTN_H };
    s.graph_rect = (gfx_rect_t){ RC_X + RC_W - GRAPH_W, RESET_Y, GRAPH_W,
                                 BTN_H };
    /* The question's buttons stand clear of its last lines, which end 4px
     * above the alert band. */
    s.apply_btn   = (gfx_rect_t){ (int16_t)(OV_X + 40), ASK_BTN_Y,
                                  ASK_BTN_W, ASK_BTN_H };
    s.discard_btn = (gfx_rect_t){ (int16_t)(OV_X + OV_W - 40 - ASK_BTN_W),
                                  ASK_BTN_Y, ASK_BTN_W, ASK_BTN_H };
    s.pressed = P_NONE;
    s.kp.pressed = -1;
    sup_bind_colours();
}

/* ---------------------------------------------------------------- commands */

/** @brief Whether a session of SERVO's programmers holds the output, and
 *         not only the page's word, which an ESC session sets too. */
static bool servo_session(void)
{
    return !s.ports_own && (s.held_kst || s.held_hitec);
}

/** @brief Nobody owns an output that is off with no ON on its way, and no
 *         OFF is owed.  One that read off as a port let go may be on: a
 *         session's ON comes before its end, and the reading after it. */
static void owner_drop(void)
{
    if (!s.on && !s.on_asked && !s.pending.on && !s.unsure) {
        s.owner    = SUPPLY_BY_NONE;
        s.off_owed = false;
        s.for_good = false;
    }
}

/*
 * The output's owner goes with the output (owner_drop()), but not while a
 * servo programmer's session holds it: the OFF of its power cycle is
 * followed by an ON.  An OFF owed then goes at once, and the IOmcu refuses
 * the cycle's ON until the port lets go (supply_page.h); under a CONNECT
 * given up it goes with the output on too: nothing but reads has run.
 */
void sup_owner_settle(void)
{
    if (!servo_session()) {
        owner_drop();
        return;
    }
    if (s.off_owed && !s.off_cut
        && ((!s.on && !s.on_asked) || s.gave_up)) {
        const supply_by_t by = s.owner;
        const bool good = s.for_good;
        sup_post_off();
        s.owner    = by;
        s.off_owed = true;
        s.for_good = good;
        s.off_cut  = true;
    }
}

void sup_post_on(supply_by_t by)
{
    /* An OFF already asked for stands: two touches in one frame must not
     * let an ON land on top of it.  And none while a programming port
     * holds the supply. */
    if (!s.pending.off && !s.port_held) {
        s.pending.on = true;
        s.on_asked   = true;
        s.owner      = by;
        s.off_owed   = false;
        /* The screens whose hold is the supply's own ON.  SERVO's steps and
         * a stick run have their own start; the model has no IOmcu. */
        if (!s.model
            && (by == SUPPLY_BY_SUPPLY || by == SUPPLY_BY_RECEIVER)) {
            on_clear_ask(ON_CLEAR_PD);
        }
    }
}

void sup_post_off(void)
{
    s.pending.off = true;
    s.pending.on  = false;
    ++s.off_asks;
    s.on_asked    = false;
    s.off_owed    = false;
    s.for_good    = false;
    s.unsure      = false;
    /* Nor is it the live output a port left: no set points are offered
     * back onto it (supply_screen_restore_offer()). */
    s.offer       = false;
    /* The OFF is asked: an output still reported on is nobody's to switch
     * off again on a leave. */
    s.owner       = SUPPLY_BY_NONE;
}

bool supply_screen_poll_cmd(supply_cmd_t *out)
{
    /* An ON that waits for the failsafe's CLEAR stays here. */
    const bool wait = s.pending.on && on_clear_waits(ON_CLEAR_PD);
    supply_cmd_t c = s.pending;
    c.on = c.on && !wait;
    if (!(c.on || c.off || c.reset || c.module_reset)) {
        return false;
    }
    if (out != NULL) {
        *out = c;
    }
    memset(&s.pending, 0, sizeof(s.pending));
    s.pending.on = wait;
    return true;
}

bool supply_screen_on_waits(void) { return s.pending.on; }

void supply_screen_on_drop(void)
{
    if (s.pending.on) {
        s.pending.on = false;
        s.on_asked   = false;
        ++s.out_rev;
        ++s.ctrl_rev;
        sup_owner_settle();
    }
}

/* -------------------------------------------------------------- from outside */

void supply_screen_push(const supply_state_t *st)
{
    if (st == NULL) {
        return;
    }
    s.sup = *st;
    /* Only what arrived: a reading that did not is not drawn as the last
     * one that did, which would hide the gap.  The plot draws it at 0. */
    const bool v_ok = st->online && (st->ok & SUPPLY_OK_VOLTAGE) != 0u;
    const bool i_ok = st->online && (st->ok & SUPPLY_OK_CURRENT) != 0u;
    const float v[S_COUNT] = {
        v_ok ? st->v : NAN,
        i_ok ? st->i : NAN,
        (v_ok && i_ok) ? st->p : NAN,
        st->online ? st->set_v : s.cv,
        st->online ? st->set_i : s.ci,
    };
    ui_plot_push(&s.plot, v);
    ui_plot_update_scales(&s.plot, PLOT_W);
}

const supply_state_t *supply_screen_reading(void)
{
    return &s.sup;
}

/* The press is over, whatever it was on. */
void sup_let_go(void)
{
    if (s.have_press || s.pressed != P_NONE) {
        s.have_press = false;
        s.pressed    = P_NONE;
        ++s.ctrl_rev;
        ++s.ov_rev;
    }
}

void supply_screen_set_output(bool on)
{
    if (s.out_reported != on) {
        s.out_reported = on;
        if (on) {
            /* A run's trace is that run's, kept after it until the next. */
            ui_plot_clear(&s.plot);
        }
        ui_plot_set_running(&s.plot, on);
    }
    if (on) {
        s.on_asked = false;   /* seen applied */
        s.unsure   = false;
    }
    if (s.on != on) {
        s.on = on;
        if (!on) {
            ++s.off_count;
        }
        if (on) {
            ui_hold_reached(&s.hold);
        } else if (ui_hold_left(&s.hold) && s.pressed == P_OUTPUT) {
            sup_let_go();
        }
        if (!on && s.confirm_open) {
            /* The question was about a live output and there is none: it
             * would go on saying OUTPUT IS ON beside a switch that says off.
             * The change it held is dropped, unanswered. */
            s.confirm_open = false;
            ++s.set_rev;
            supply_invalidate();
        }
        ++s.out_rev;
        ++s.ctrl_rev;
    }
    if (!on && (s.back_v.on || s.back_i.on)) {
        /* A set point a cap's DISCARD gives back waited for this OFF. */
        back_follow(false);
        ++s.set_rev;
        ++s.ctrl_rev;
    }
    sup_owner_settle();
}

void supply_screen_set_caps(const supply_caps_t *caps)
{
    if (caps == NULL) {
        return;
    }
    s.caps = *caps;
    s.eff  = supply_caps_limited(&s.caps, &s.lim);
    apply_caps();
    ++s.set_rev;
    ++s.ctrl_rev;
    ++s.ov_rev;      /* a question open shows the change as snapped now */
}

void supply_screen_set_baud(uint32_t baud)
{
    if (s.baud != baud) {
        s.baud = baud;
        ++s.ctrl_rev;                   /* the header says it */
    }
}

void supply_screen_set_pins(int tx, int rx)
{
    /* One pin for both is a wiring the page is written disabled with
     * (supply_link.c): no pins, as the header says. */
    const bool none = tx < 0 || rx < 0 || tx == rx;
    const int t1 = none ? 0 : tx + 1;
    const int r1 = none ? 0 : rx + 1;
    if (s.tx1 != t1 || s.rx1 != r1) {
        s.tx1 = t1;
        s.rx1 = r1;
        ++s.ctrl_rev;                   /* the header says it */
    }
}

/** @brief The ports' own supply as the control task last published it:
 *         state << 8 | pin. */
static atomic_uint s_prog_5v;

void supply_screen_set_prog_5v(uint8_t state, uint8_t pin)
{
    atomic_store(&s_prog_5v, ((unsigned)state << 8) | pin);
}

uint32_t sup_prog_5v(void)
{
    return (uint32_t)atomic_load(&s_prog_5v);
}

void supply_screen_set_model(bool model)
{
    if (s.model != model) {
        s.model = model;
        ++s.ctrl_rev;
    }
}

bool supply_screen_model(void) { return s.model; }

float supply_screen_set_v(void) { return s.cv; }
float supply_screen_set_i(void) { return s.ci; }

void supply_screen_settings_loaded(void)
{
    sup_refresh_limits(true);
    backs_seen_to(supply_snap(settings_get(SET_SUPPLY_V_START), s.eff.v_min,
                              s.eff.v_max, s.eff.v_step),
                  supply_snap(settings_get(SET_SUPPLY_I_START), s.eff.i_min,
                              s.eff.i_max, s.eff.i_step));
    ui_slider_set(&s.v_slider, s.cv);
    ui_slider_set(&s.i_slider, s.ci);
    ++s.set_rev;
}

/*
 * Whether a change from @p from waits for a confirmation: only while the
 * output is on, and only as the operator's settings ask.
 */
bool sup_confirm_needed(int from)
{
    /* Live from the moment an ON is asked for: the first sample to show it
     * can be 50ms behind, and a step button acts on its press. */
    if (!s.on && !s.on_asked) {
        return false;
    }
    return settings_get_bool((from == FROM_KEYPAD) ? SET_SUPPLY_CONFIRM_KEYS
                                                   : SET_SUPPLY_CONFIRM_SLIDE);
}

/*
 * The sliders' values become the set points, or wait for a confirmation.
 * While one is asked, the sliders go back to the set points the supply has,
 * and the change is held in pend_v and pend_i.
 */
void sup_propose(int from)
{
    /* Snapped here and not on the slider: a slider written during a drag
     * re-anchors the drag on the written value while the press point stays
     * where it was, and every move then adds the whole distance again. */
    const float v = supply_snap(s.v_slider.value, s.eff.v_min, s.eff.v_max,
                                s.eff.v_step);
    const float i = supply_snap(s.i_slider.value, s.eff.i_min, s.eff.i_max,
                                s.eff.i_step);
    if (s.port_held) {
        /* Nothing moves under a programming port: the sliders go back. */
        ui_slider_set(&s.v_slider, s.cv);
        ui_slider_set(&s.i_slider, s.ci);
        ++s.set_rev;
        return;
    }
    if (v == s.cv && i == s.ci) {
        return;
    }
    if (sup_confirm_needed(from)) {
        s.pend_v = v;
        s.pend_i = i;
        ui_slider_set(&s.v_slider, s.cv);
        ui_slider_set(&s.i_slider, s.ci);
        s.confirm_open  = true;
        s.confirm_stops = s.stops;
        ++s.set_rev;
        ++s.ov_rev;
        supply_invalidate();
        return;
    }
    backs_seen_to(v, i);
    ++s.set_rev;
}

/*
 * Whether the question about a live output still stands: the output on or
 * an ON on its way, and no stop since it was asked.  A stop switches the
 * output off, but the supply reports that a sample later; an APPLY drained
 * in the frame of the stop finds the output still on and is refused by the
 * count.
 */
bool sup_confirm_stands(void)
{
    return (s.on || s.on_asked) && s.stops == s.confirm_stops;
}

/* The question answered: APPLY gives the supply the change, CANCEL drops it. */
void sup_confirm_close(bool apply)
{
    if (apply && !s.port_held) {
        backs_seen_to(s.pend_v, s.pend_i);
        ui_slider_set(&s.v_slider, s.cv);
        ui_slider_set(&s.i_slider, s.ci);
    }
    s.confirm_open = false;
    ++s.set_rev;
    supply_invalidate();
}

supply_limits_t supply_screen_limits(void)
{
    return s.lim;
}

supply_caps_t supply_screen_caps(void) { return s.eff; }

const ui_keypad_t *supply_screen_keypad(void) { return &s.kp; }

bool supply_screen_typed_asks(void) { return sup_confirm_needed(FROM_KEYPAD); }

/**
 * @brief The operator's set points as the caps take them now.
 * @param v takes the voltage, V
 * @param i takes the current limit, A
 */
static void own_snapped(float *v, float *i)
{
    *v = supply_snap(s.own_v, s.eff.v_min, s.eff.v_max, s.eff.v_step);
    *i = supply_snap(s.own_i, s.eff.i_min, s.eff.i_max, s.eff.i_step);
}

/**
 * @brief Whether the operator's set points can be offered back now: the
 *        port's stand unchanged on an output reported on, no port holds
 *        the supply, no OFF is on its way or owed, and the operator's
 *        differ from the port's.
 * @return true when they can
 */
static bool offer_fits(void)
{
    float v;
    float i;

    if (!s.lent || s.port_held || !s.on || s.pending.off || s.off_owed
        || s.cv != s.lent_v || s.ci != s.lent_i) {
        return false;
    }
    own_snapped(&v, &i);
    return v != s.cv || i != s.ci;
}

/**
 * @brief The supply's lock as the two programmers' words make it: held while
 *        either holds a port.
 * @param held whether a programming port holds the supply
 */
static void port_held_apply(bool held)
{
    if (s.port_held == held) {
        return;
    }
    s.port_held = held;
    s.off_cut   = false;
    if (!held) {
        s.gave_up = false;
    }
    if (held) {
        s.unsure = false;
        /* What was under way and would change the supply ends here: a
         * hold on OUTPUT ON, an ON not collected, a drag, a set point
         * being typed, a question about one.  An ON already collected is
         * on the wire: it stays asked, and its owner with it, until it
         * lands or the application drops it (supply_screen_set_on_coming()). */
        if (s.pressed == P_V_SLIDER || s.pressed == P_I_SLIDER
            || (s.pressed == P_OUTPUT && !s.press_on)
            || s.pressed == P_APPLY || s.pressed == P_CARD_V
            || s.pressed == P_CARD_I || s.pressed == P_VALUE_V
            || s.pressed == P_VALUE_I) {
            sup_let_go();
        }
        ui_slider_release(&s.v_slider);
        ui_slider_release(&s.i_slider);
        ui_hold_reset(&s.hold);
        if (s.pending.on) {
            s.pending.on = false;
            s.on_asked   = false;
        }
        if (s.kp.open && (s.kp_target == KP_SET_V
                          || s.kp_target == KP_SET_I)) {
            if (s.pressed == P_KEYPAD) {
                sup_let_go();
            }
            ui_keypad_close(&s.kp);
            s.kp_target = KP_NONE;
        }
        s.confirm_open = false;
        s.offer = false;
        ui_slider_set(&s.v_slider, s.cv);
        ui_slider_set(&s.i_slider, s.ci);
        owner_drop();
    } else if (s.off_owed) {
        /* The screen that switched the output on was left while the port
         * held it: the OFF it owed goes now. */
        sup_post_off();
    } else {
        s.unsure = s.owner != SUPPLY_BY_NONE && !s.on;
    }
    /* Let go, the set points come under the caps again. */
    apply_caps();
    /* And a LEAVE that let go of an output it left on, at the port's set
     * points: the operator's are offered back onto it, once.  Any other
     * end of the hold offers nothing. */
    if (!held) {
        s.offer       = s.leave_end && offer_fits();
        s.leave_end   = false;
        s.offer_stops = s.stops;
        s.offer_offs  = s.off_count;
    }
    ++s.set_rev;
    ++s.out_rev;
    ++s.ctrl_rev;
    supply_invalidate();
}

/**
 * @brief The hold as the programmers' words, the SUPPLY page's and the board
 *        make it.  The programmers' two count on a board whose ports run from the
 *        PD mini.  The page's counts on every board: on the carrier the IOmcu sets it
 *        for an ESC session only, and that session holds the PD mini there too.
 * @return true while a port holds this screen.
 */
static bool port_held_now(void)
{
    return s.held_page || (!s.ports_own && (s.held_kst || s.held_hitec));
}

/**
 * @brief One programmer's word on the hold.  A word that lets go says
 *        whether its LEAVE ended it (sup_state_t::leave_end).
 * @param held the programmer's word as this screen has it
 * @param left whether its LEAVE ended since the word last changed
 * @param now the word now
 */
static void port_word(bool *held, bool *left, bool now)
{
    if (*held && !now) {
        s.leave_end = *left;
    }
    /* A LEAVE counts for the end of the hold it ends: a hold that begins
     * or ends drops it either way. */
    if (*held != now) {
        *left = false;
    }
    *held = now;
}

void supply_screen_set_port_held(bool held)
{
    port_word(&s.held_kst, &s.left_kst, held);
    port_held_apply(port_held_now());
}

void supply_screen_set_hitec_held(bool held)
{
    port_word(&s.held_hitec, &s.left_hitec, held);
    port_held_apply(port_held_now());
}

void supply_screen_set_page_held(bool held)
{
    /* No programmer's word: its end, which may come after the
     * programmer's, keeps what the programmer's end said. */
    s.held_page = held;
    port_held_apply(port_held_now());
}

void supply_screen_set_ports_own(bool own)
{
    /* The ports on their own supply let go of this screen with the words
     * still held: no LEAVE ends that. */
    if (own != s.ports_own) {
        s.leave_end = false;
    }
    s.ports_own = own;
    port_held_apply(port_held_now());
}

bool supply_screen_ports_own(void) { return s.ports_own; }

void supply_screen_kst_leave_done(void)
{
    s.left_kst = true;
}

void supply_screen_hitec_leave_done(void)
{
    s.left_hitec = true;
}

bool supply_screen_port_held(void) { return s.port_held; }

void supply_screen_adopt(float v, float i)
{
    /* The operator's: the set points before the first port's, or after a
     * change made since the last port's were taken. */
    if (!s.lent || s.cv != s.lent_v || s.ci != s.lent_i) {
        s.own_v = s.cv;
        s.own_i = s.ci;
        s.lent  = true;
    }
    backs_seen_to(supply_snap(v, s.eff.v_min, s.eff.v_max, s.eff.v_step),
                  supply_snap(i, s.eff.i_min, s.eff.i_max, s.eff.i_step));
    s.lent_v = s.cv;
    s.lent_i = s.ci;
    ui_slider_set(&s.v_slider, s.cv);
    ui_slider_set(&s.i_slider, s.ci);
    ++s.set_rev;
}

void supply_screen_port_done(bool free_off)
{
    /* Not under OUTPUT ON's hold either: an ON lands at the set points the
     * hold began on. */
    if (!s.lent || !free_off || s.port_held || s.on || s.on_asked
        || supply_screen_output_held()) {
        return;
    }
    s.lent = false;
    s.offer = false;
    /* Changed since the port's were taken: the change stands. */
    if (s.cv != s.lent_v || s.ci != s.lent_i) {
        return;
    }
    {
        float v = s.cv;
        float i = s.ci;

        own_snapped(&v, &i);
        backs_seen_to(v, i);
    }
    ui_slider_set(&s.v_slider, s.cv);
    ui_slider_set(&s.i_slider, s.ci);
    ++s.set_rev;
}

bool supply_screen_restore_offer(float *v, float *i)
{
    /* Only for the run the port left on: an OFF or a stop since ends it,
     * and so does a change of a set point. */
    if (s.offer && (s.stops != s.offer_stops || s.off_count != s.offer_offs
                    || !offer_fits())) {
        s.offer = false;
    }
    if (!s.offer) {
        return false;
    }
    if (v != NULL && i != NULL) {
        own_snapped(v, i);
    }
    return true;
}

void supply_screen_restore_taken(void) { s.offer = false; }

void supply_screen_put(float v, float i)
{
    if (s.port_held) {
        return;
    }
    backs_seen_to(supply_snap(v, s.eff.v_min, s.eff.v_max, s.eff.v_step),
                  supply_snap(i, s.eff.i_min, s.eff.i_max, s.eff.i_step));
    /* The sliders show the set points.  This screen's own question is
     * closed whenever it is left, so none is open while another types. */
    ui_slider_set(&s.v_slider, s.cv);
    ui_slider_set(&s.i_slider, s.ci);
    ++s.set_rev;
}

bool supply_screen_output_on(void) { return s.on; }

bool supply_screen_output_live(void) { return s.on || s.on_asked; }

uint32_t supply_screen_off_count(void) { return s.off_count; }

uint32_t supply_screen_off_asks(void) { return s.off_asks; }

void supply_screen_ask_on(supply_by_t by) { sup_post_on(by); }

supply_by_t supply_screen_owner(void) { return s.owner; }

bool supply_screen_off_owed(void) { return s.off_owed; }

void supply_screen_claim(supply_by_t by)
{
    if (s.owner == SUPPLY_BY_NONE && s.on && !s.pending.off) {
        s.owner = by;
    }
}

void supply_screen_entered(supply_by_t by)
{
    if (s.for_good) {
        return;              /* a stop's OFF is nobody's to take back */
    }
    if (s.owner == by) {
        s.off_owed = false;
    }
    if (by == SUPPLY_BY_SERVO) {
        s.gave_up = false;   /* the next session's CONNECT is its own */
    }
}

void supply_screen_give_up(void) { s.gave_up = true; }

void supply_screen_left(supply_by_t by)
{
    if (by == SUPPLY_BY_SERVO && s.owner == SUPPLY_BY_NONE
        && servo_session()) {
        /* A CONNECT whose ON is still to come, or not yet claimed. */
        s.owner = by;
    }
    if (by == SUPPLY_BY_NONE || s.owner != by) {
        return;
    }
    if (s.port_held) {
        /* An OFF now would end the port's session and cut a write on the
         * wire: owed until the port lets go, for an output on, for an
         * ON collected before the port held the supply, which may land
         * after this leave, and for a servo session's power cycle, whose
         * ON the next frame's settling cuts: a screen of the same owner
         * entered in this one takes the OFF back. */
        s.off_owed = s.on || s.on_asked || s.pending.on || servo_session();
        return;
    }
    if (s.on || s.on_asked || s.pending.on || s.unsure) {
        sup_post_off();
    }
}

void supply_screen_off_for_good(supply_by_t by)
{
    supply_screen_left(by);
    s.for_good = s.off_owed;
}

void supply_screen_ask_off(void) { sup_post_off(); }

bool supply_screen_off_pending(void) { return s.pending.off; }

bool supply_screen_output_held(void)
{
    return s.pressed == P_OUTPUT && !s.press_on;
}

void supply_screen_limits_changed(void)
{
    sup_refresh_limits(false);
}

void supply_screen_set_on_coming(bool coming)
{
    if (!coming && !s.pending.on && s.on_asked) {
        /* The button read OUTPUT OFF for the ON; it reads ON again. */
        s.on_asked = false;
        ++s.out_rev;
    }
    sup_owner_settle();
}

uint32_t supply_screen_stops(void) { return s.stops; }

void supply_screen_cancel_on(void)
{
    bool changed = false;
    /* Counted: the question about a live output does not outlive it. */
    ++s.stops;
    /* A stop drops an ON wherever it is, so none is waiting any more. */
    s.on_asked = false;
    if (s.pending.on) {
        s.pending.on = false;
        changed = true;
    }
    if (s.pressed == P_OUTPUT && !s.on) {
        sup_let_go();
        changed = true;
    }
    /* And an APPLY being pressed on the question: its release must not
     * change a set point after the stop. */
    if (s.pressed == P_APPLY) {
        sup_let_go();
        changed = true;
    }
    if (s.hold.down || s.hold.held_s > 0.0f) {
        changed = true;
    }
    /* PROG 5V ON's hold: the stop cuts the ports' 5V as well. */
    if (s.pressed == P_PROG5V || s.p5.hold.held_s > 0.0f) {
        prog5v_box_cancel(&s.p5);
        if (s.pressed == P_PROG5V) {
            sup_let_go();
        }
        changed = true;
    }
    if (changed) {
        ui_hold_reset(&s.hold);
        ++s.out_rev;
        ++s.ctrl_rev;
    }
    sup_owner_settle();
}

/**
 * @brief Leaving switches off an output this screen switched on: a screen that is
 * not visible must not hold a supply live that no other screen names.  An
 * output another screen switched on stays as it is.  The keypads, the
 * question and a switch of task are this screen's own and are no leave.  The
 * press this screen was routing goes, for the reason MOTOR & ESC's leave()
 * gives, and so do the keypad and the question; the screen is entered on
 * LIVE (enter()).
 */
static void leave(void)
{
    supply_screen_left(SUPPLY_BY_SUPPLY);
    /* And the ports' 5V switched on here; a hold on PROG 5V ON drops. */
    prog5v_box_cancel(&s.p5);
    prog5v_box_left(PROG5V_BY_SUPPLY);
    /* A press on OUTPUT OFF when the screen is left -- a second finger on
     * HOME, which the band handles without asking this screen -- is the OFF
     * the operator was making, and it is sent, as cancel() sends one. */
    if (s.on && s.pressed == P_OUTPUT && s.press_on) {
        sup_post_off();
    }
    ui_slider_release(&s.v_slider);
    ui_slider_release(&s.i_slider);
    ui_hold_reset(&s.hold);
    ui_tabs_cancel(&s.tabs);
    /* The SETTINGS list closes, what its keypad held typed with it. */
    sup_list_close();
    ui_keypad_close(&s.kp);
    s.kp_target     = KP_NONE;
    /* A change waiting for its question is dropped: nobody is there to
     * answer it. */
    s.confirm_open  = false;
    ui_slider_set(&s.v_slider, s.cv);
    ui_slider_set(&s.i_slider, s.ci);
    sup_let_go();
    ++s.ctrl_rev;
    ++s.out_rev;
    ++s.set_rev;
    supply_invalidate();
}

/**
 * @brief The menu's tile opens LIVE, as on every workbench.  Back on the screen
 * whose output it is, no OFF is owed for the leave.
 */
static void enter(void)
{
    supply_invalidate();
    supply_screen_entered(SUPPLY_BY_SUPPLY);
    prog5v_box_entered(PROG5V_BY_SUPPLY);
}

int supply_screen_task(void)
{
    return sup_list_shown() ? (int)UI_WB_SETTINGS : (int)UI_WB_LIVE;
}

/**
 * @brief Touch events were lost.  The press is dropped as sup_drop_press() drops it:
 * every gesture asks for nothing, except a tap on OUTPUT OFF, which is sent,
 * and an ON not yet collected is dropped; one collected stays asked.
 */
static void cancel(void)
{
    sup_drop_press();
    sup_list_cancel();
}

/**
 * @brief The home tag climbs one level: over the SETTINGS list what covers it,
 * then the list, through the leave warning while something is unsaved;
 * on LIVE the question first, answered CANCEL, then a keypad, closed with
 * nothing typed kept; with neither open the screen is left.  Nothing here
 * touches the output.
 */
static bool back(void)
{
    if (sup_list_back()) {
        supply_invalidate();
        return true;
    }
    if (s.confirm_open) {
        sup_confirm_close(false);
    } else if (s.kp.open) {
        ui_keypad_close(&s.kp);
        s.kp_target = KP_NONE;
    } else {
        return false;
    }
    supply_invalidate();
    return true;
}

/**
 * @brief ui_screen_t's covered: the SETTINGS list, the question or a keypad.
 * @return true while one is up
 */
static bool covered(void)
{
    return sup_list_shown() || s.confirm_open || s.kp.open;
}

/** @brief The screen's table. */
static const ui_screen_t k_screen = {
    .covered = covered,
    .title  = "SUPPLY",
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .tick   = sup_tick,
    .event  = sup_event,
    .cancel = cancel,
    .render = sup_render,
    .back   = back,
    .safe_at = sup_safe_at,
    .help_count = supply_help_count,
    .help_page  = supply_help_page,
};

const ui_screen_t *supply_screen(void) { return &k_screen; }
