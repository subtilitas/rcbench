/**
 * @file
 * @brief The supplies of the RECEIVER screen.  See analyser_supply_int.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_supply_int.h"

#include <stdio.h>
#include <string.h>

#include "off_press.h"
#include "prog5v_box.h"
#include "rx_pass_map.h"
#include "supply_screen.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

_Static_assert(ANS_BOX_W >= PROG5V_BOX_MIN_W, "a box holds its lines");
_Static_assert(ANS_ROW_X + 2 * ANS_BOX_W + ANS_GAP
                   <= UI_MARGIN + ANL_LCARD_W - 8,
               "two boxes fit the left card");

/** @brief What a press holds. */
enum {
    ON_NONE = 0,  /**< nothing */
    ON_P5,        /**< PROG 5V's button */
    ON_SERVO      /**< the servo supply's ON, held for its 2s */
};

/** @brief The servo supply box as last drawn, to see a change. */
typedef struct {
    char line[3][64]; /**< analyser_supply_text()'s three                  */
    bool live;        /**< the output is on or an ON is on its way         */
    bool port;        /**< a programming port holds the supply             */
    bool lone;        /**< the box stands alone in the row                 */
    bool button;      /**< it has its button                               */
} look_t;

static struct {
    prog5v_box_t p5;       /**< the PROG 5V box                             */
    uint32_t     p5_rev;   /**< its rev as last seen                        */
    int          press;    /**< what the press holds, ON_*                  */
    ui_hold_t    hold;     /**< the servo supply ON's hold                  */
    bool         was_on;   /**< the output as last seen                     */
    uint32_t     stops;    /**< supply_screen_stops() as the hold began     */
    float        v;        /**< the voltage set point as the hold began, V  */
    float        i;        /**< the current limit as the hold began, A      */
    look_t       look;     /**< the box as last seen                        */
    bool         unserved; /**< the IOmcu has no receiver pages             */
} s; /**< The row's state. */

/**
 * @brief Whether the output is on or an ON is on its way: OFF shows.
 * @return true when the output is on or an ON is on its way
 */
static bool live(void) { return supply_screen_output_live(); }

/**
 * @brief Whether a PD mini answers: not the panel's model.
 * @return true when one does
 */
static bool answers(void)
{
    return !supply_screen_model() && supply_screen_reading()->online;
}

/**
 * @brief Whether the pass-through is on with an output mapped and the bench
 *        feeds the servo outputs nothing.
 * @return true when both hold: the outputs then run from a supply of their own
 */
static bool own_supply(void)
{
    const rx_pass_feed_t *f = rxp_ui_state();
    rxp_row_t rows[16];

    return (f->want_on || f->enabled) && !live() && rxp_rows(rows) != 0u;
}

gfx_rect_t analyser_supply_box(void)
{
    if (s.unserved && !live()) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    /* Alone on a board whose ports have no supply of their own. */
    if (!prog5v_box_shown()) {
        return (gfx_rect_t){ ANS_ROW_X, ANR_P5_Y, ANS_ROW_W, PROG5V_BOX_H };
    }
    return (gfx_rect_t){ ANS_ROW_X + ANS_BOX_W + ANS_GAP, ANR_P5_Y, ANS_BOX_W,
                         PROG5V_BOX_H };
}

gfx_rect_t analyser_supply_button(void)
{
    const gfx_rect_t r = analyser_supply_box();

    if (r.w == 0 || (!live() && !answers())) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(r.x + r.w - PROG5V_BOX_BTN_W), r.y,
                         PROG5V_BOX_BTN_W, PROG5V_BOX_H };
}

/**
 * @brief The reading, or `--` for a value that did not arrive.
 * @param buf Takes it: `6.01V  0.120A  0.72W`.
 * @param n   Its size, bytes.
 */
static void reading_text(char *buf, size_t n)
{
    const supply_state_t *r = supply_screen_reading();
    const bool v = r->online && (r->ok & SUPPLY_OK_VOLTAGE) != 0u;
    const bool i = r->online && (r->ok & SUPPLY_OK_CURRENT) != 0u;
    char t[3][16];

    (void)snprintf(t[0], sizeof(t[0]), v ? "%.2fV" : "--V", (double)r->v);
    (void)snprintf(t[1], sizeof(t[1]), i ? "%.3fA" : "--A", (double)r->i);
    (void)snprintf(t[2], sizeof(t[2]), v && i ? "%.2fW" : "--W",
                   (double)r->p);
    (void)snprintf(buf, n, "%s  %s  %s", t[0], t[1], t[2]);
}

/**
 * @brief Whether the PD mini feeds the servo outputs alone, J2 of the rbmod
 *        carrier.  Without a supply of their own the programming ports run
 *        from it as well.
 * @return true when the PD mini feeds the servo outputs alone, J2 of the rbmod
 *         carrier
 */
static bool j2_alone(void)
{
    return prog5v_box_shown() || supply_screen_ports_own();
}

const char *analyser_supply_text(int line, char *buf, size_t n)
{
    const double v = (double)supply_screen_set_v();
    const double i = (double)supply_screen_set_i();
    const bool on = live();

    if (line == 2) {
        (void)snprintf(buf, n, on ? TR(RXS_BTN_OFF) : TR(RXS_BTN_ON), v);
    } else if (line == 1) {
        if (on) {
            reading_text(buf, n);
        } else if (answers()) {
            (void)snprintf(buf, n, TR(RXS_SET), v, i);
        } else {
            (void)snprintf(buf, n, "%s", supply_screen_model()
                                             ? TR(RXS_NO_PDMINI)
                                             : TR(RXS_NO_ANSWER));
        }
    } else if (own_supply()) {
        (void)snprintf(buf, n, "%s", !answers() ? TR(RXS_OWN)
                                     : j2_alone() ? TR(RXS_OFF_J2)
                                                  : TR(RXS_OFF));
    } else {
        (void)snprintf(buf, n, j2_alone() ? TR(RXS_TITLE_J2) : TR(RXS_TITLE),
                       on ? TR(SUP_PROG5V_ON) : TR(SUP_PROG5V_OFF));
    }
    return buf;
}

/**
 * @brief The box as it reads now.
 * @return the look, its padding cleared, so two compare with memcmp()
 */
static look_t look_now(void)
{
    look_t k;

    memset(&k, 0, sizeof(k));
    for (int l = 0; l < 3; ++l) {
        (void)analyser_supply_text(l, k.line[l], sizeof(k.line[l]));
    }
    k.live   = live();
    k.port   = supply_screen_port_held();
    k.lone   = analyser_supply_box().x == ANS_ROW_X;
    k.button = analyser_supply_button().w != 0;
    return k;
}

/** @brief The hold on the servo supply's ON ends, asking nothing. */
static void hold_drop(void)
{
    ui_hold_reset(&s.hold);
    if (s.press == ON_SERVO) {
        s.press = ON_NONE;
    }
}

void analyser_supply_reset(void)
{
    memset(&s, 0, sizeof(s));
    prog5v_box_init(&s.p5, (gfx_rect_t){ ANS_ROW_X, ANR_P5_Y, ANS_BOX_W,
                                         PROG5V_BOX_H },
                    PROG5V_BY_RECEIVER);
}

void analyser_supply_enter(void)
{
    supply_screen_entered(SUPPLY_BY_RECEIVER);
    s.was_on = supply_screen_output_on();   /* no flash for one that is on */
    /* The entry draws the row as it is: only a change from here repaints. */
    s.look = look_now();
    s.p5_rev = s.p5.rev;
}

void analyser_supply_leave(void)
{
    supply_screen_left(SUPPLY_BY_RECEIVER);
    prog5v_box_left(PROG5V_BY_RECEIVER);
    hold_drop();
    prog5v_box_cancel(&s.p5);
    s.press = ON_NONE;
}

void analyser_supply_cancel(void)
{
    /* An ON a hold asked and nobody has collected is withdrawn by SUPPLY,
     * which the router cancels with every screen (sup_drop_press()). */
    hold_drop();
    prog5v_box_cancel(&s.p5);
    s.press = ON_NONE;
}

/**
 * @brief The hold on the servo supply's ON: it ends with a stop, a port that
 *        takes the supply, a PD mini that stops answering, an output that
 *        comes on, or a set point that moves from the one the button named
 *        as the press came down.
 * @param dt_s The frame's time, s.
 */
static void hold_step(float dt_s)
{
    if (s.press != ON_SERVO) {
        return;
    }
    if (supply_screen_stops() != s.stops || supply_screen_port_held()
        || !answers() || live() || supply_screen_set_v() != s.v
        || supply_screen_set_i() != s.i) {
        if (!s.hold.fired) {
            hold_drop();
        }
        return;
    }
    if (ui_hold_tick(&s.hold, dt_s)) {
        supply_screen_ask_on(SUPPLY_BY_RECEIVER);
    }
}

bool analyser_supply_tick(float dt_s, bool served)
{
    bool moved = s.press == ON_SERVO || s.hold.flash_ms > 0
                 || s.unserved == served;
    const bool on = supply_screen_output_on();

    s.unserved = !served;
    prog5v_box_tick(&s.p5, dt_s);
    if (s.press == ON_P5 && !s.p5.pressed) {
        s.press = ON_NONE;
    }
    if (s.p5.rev != s.p5_rev) {     /* its coming and going included */
        s.p5_rev = s.p5.rev;
        moved = true;
    }
    hold_step(dt_s);
    if (on != s.was_on) {
        s.was_on = on;
        if (on) {
            ui_hold_reached(&s.hold);
        } else if (ui_hold_left(&s.hold)) {
            s.press = ON_NONE;
        }
        moved = true;
    }
    if (s.hold.flash_ms > 0) {
        ui_hold_flash_step(&s.hold, dt_s);
    }
    const look_t k = look_now();

    if (memcmp(&k, &s.look, sizeof(k)) != 0) {
        s.look = k;
        moved = true;
    }
    return moved;
}

/**
 * @brief The box whose OFF stands at a point.
 * @param x       The point, px.
 * @param y       The point, px.
 * @param covered A list over the row, or NULL.
 * @return ON_P5, ON_SERVO or ON_NONE.
 */
static int off_at(int x, int y, const gfx_rect_t *covered)
{
    if ((covered == NULL || !gfx_rect_contains(*covered, x, y))
        && prog5v_box_live() && prog5v_box_stops()
        && gfx_rect_contains(prog5v_box_button(&s.p5), x, y)) {
        return ON_P5;
    }
    return (live() && gfx_rect_contains(analyser_supply_button(), x, y))
               ? ON_SERVO : ON_NONE;
}

bool analyser_supply_safe_at(int x, int y, const gfx_rect_t *covered)
{
    return off_at(x, y, covered) != ON_NONE;
}

bool analyser_supply_stop_press(const touch_event_t *evt,
                                const gfx_rect_t *covered)
{
    if (evt->type != TOUCH_EVENT_DOWN) {
        return false;
    }
    switch (off_at(evt->point.x, evt->point.y, covered)) {
    case ON_P5:
        /* A hold another contact began on ON ends with the stop: it would
         * complete after it and ask ON again. */
        prog5v_box_cancel(&s.p5);
        off_press_note();
        prog5v_box_ask_off(PROG5V_BY_RECEIVER);
        ++s.p5.rev;
        break;
    case ON_SERVO:
        hold_drop();
        off_press_note();
        supply_screen_ask_off();
        break;
    default:
        return false;
    }
    return true;
}

void analyser_supply_all_off(void)
{
    const bool p5 = prog5v_box_stops();

    /* A hold on either ON would complete after the OFF and ask ON again. */
    hold_drop();
    prog5v_box_cancel(&s.p5);
    s.press = ON_NONE;
    if (p5) {
        prog5v_box_ask_off(PROG5V_BY_RECEIVER);
        ++s.p5.rev;
    }
    if (live()) {
        supply_screen_ask_off();
    }
}

bool analyser_supply_press(int x, int y)
{
    if (prog5v_box_shown()
        && gfx_rect_contains(prog5v_box_button(&s.p5), x, y)) {
        if (!prog5v_box_press(&s.p5)) {
            ui_router_set_alert(prog5v_box_locked_why());
        } else if (s.p5.pressed) {
            s.press = ON_P5;
        }
        return true;
    }
    if (!gfx_rect_contains(analyser_supply_button(), x, y)) {
        return false;
    }
    if (supply_screen_port_held()) {
        ui_action_refused(TR(SUP_HELD_REFUSED));
        return true;
    }
    s.stops = supply_screen_stops();
    s.v = supply_screen_set_v();
    s.i = supply_screen_set_i();
    s.was_on = false;       /* an OFF just reported does not end this hold */
    ui_hold_begin(&s.hold, (int)TX_HOLD_HINT_OUTPUT_ON);
    s.press = ON_SERVO;
    return true;
}

void analyser_supply_move(const touch_event_t *evt)
{
    const bool up = evt->type == TOUCH_EVENT_UP;
    const gfx_rect_t btn = analyser_supply_button();

    if (s.press == ON_P5) {
        if (up) {
            prog5v_box_release(&s.p5, evt);
            s.press = ON_NONE;
        } else if (prog5v_box_drag(&s.p5, evt->point.x, evt->point.y)) {
            s.press = ON_NONE;
        }
    } else if (up) {
        /* A hold let go early shows its hint on the band. */
        (void)ui_hold_end(&s.hold, evt, btn);
        s.press = ON_NONE;
    } else if (!gfx_rect_contains(btn, evt->point.x, evt->point.y)
               && ui_hold_leave(&s.hold)) {
        s.press = ON_NONE;
    }
}

bool analyser_supply_held(void) { return s.press != ON_NONE; }

void analyser_supply_draw(gfx_canvas_t *c)
{
    const gfx_rect_t r = analyser_supply_box();
    const bool on = live();
    char line[64];

    if (prog5v_box_shown()) {
        prog5v_box_render(&s.p5, c);
    }
    if (r.w == 0) {
        return;
    }
    (void)analyser_supply_text(0, line, sizeof(line));
    if (on) {
        ui_text_on_in(c, gfx_rect_make(r.x, r.y + 6, r.w, UI_FONT_FINE->height),
                      line, UI_FONT_FINE, GFX_ALIGN_LEFT);
    } else {
        gfx_text(c, r.x, r.y + 6, line, UI_FONT_FINE,
                 ui_theme_color(own_supply() ? UI_C_WARN : UI_C_TEXT), 1);
    }
    gfx_text(c, r.x, r.y + 26, analyser_supply_text(1, line, sizeof(line)),
             UI_FONT_FINE, ui_theme_color(UI_C_TEXT_DIM), 1);
}

void analyser_supply_draw_button(gfx_canvas_t *c, const gfx_rect_t *covered)
{
    const gfx_rect_t btn = analyser_supply_button();
    const bool on = live();
    char line[64];

    if (btn.w == 0) {
        return;
    }
    if (!on && covered != NULL && gfx_rect_intersect(btn, *covered, NULL)) {
        return;
    }
    /* OUTPUT ON's colours: green when off, fading to the red of on under
     * the hold. */
    ui_action_hold(c, btn, analyser_supply_text(2, line, sizeof(line)),
                   on ? UI_ACTION_ACTIVE : UI_ACTION_AVAILABLE,
                   UI_ACTION_ACTIVE, &s.hold, s.press == ON_SERVO,
                   on || !supply_screen_port_held(), &gfx_font_10x20);
}
