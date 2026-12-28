/**
 * @file
 * @brief KST's and HITEC's READY card and the footer's WRITE n VALUES.
 *
 * On KST and HITEC the READY card takes the output card's place
 * (servo_ready_int.h) with three rows on KST, four on HITEC, and the rail
 * line:
 *
 *   - PORT: what the tester drives.  Red with OUTPUTS, which no programmer
 *     works on; a bolt while the session holds the port.  A tap opens
 *     the PORT list, which a held port locks with its reason in the alert
 *     band.
 *   - SERIES, HITEC only: D SERIES or CLASSIC, the series the next CONNECT
 *     enters (SET_HITEC_SERIES).  A tap opens the two over the left column;
 *     while the page holds the port it shows the session's series and a
 *     tap names why it takes no pick.
 *   - the supply the session's CONNECT switches: PROG 5V on the rbmod
 *     carrier, PD MINI where one answers, SUPPLY otherwise.  `ON AT
 *     CONNECT` while it is off, `ON` with a bolt while it is on, and then a
 *     tap switches it off as OUTPUT OFF and PROG 5V OFF do (the ports' 5V
 *     not while a port holds it); KST with no supply the bench switches
 *     reads `OFF, ON BY HAND` in amber.  The carrier's input supply low
 *     (prog5v_box_input_low_mv()) reads `INPUT 5.1V < 15V` in red, on
 *     or off, and CONNECT is refused with it.
 *   - SERVO: the servo read, its model or type; amber while the port is
 *     the session's and nothing is read, grey before CONNECT, red with a
 *     reason against CONNECT that is neither the port's nor the supply's:
 *     STOP latched, ARMED, no IOmcu.
 *
 * A row is red if and only if CONNECT starts nothing: the reasons are the
 * session's (prog_session_t), which greys CONNECT with the same ones.
 *
 * Nothing on the card switches an output on: the session over the left
 * card does, with its own CONNECT, LEAVE and holds.  A tap on a row that
 * is not met names it in the alert band.
 *
 * The footer's middle slot is the session's WRITE n VALUES: the same label
 * and the same 2s hold as the session's own button, from any of its tabs.
 * The hold writes the edits; a shorter press shows the hold's hint.  Grey
 * while the session takes no write; a tap names why in the alert band.  Neither screen has ARM: programming
 * and an armed bench are exclusive.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "gfx_key.h"
#include "hitec_move.h"
#include "hitec_panel.h"
#include "hitec_prog.h"
#include "hitec_wire.h"
#include "kst_panel.h"
#include "off_press.h"
#include "prog5v_box.h"
#include "prog_node.h"
#include "prog_registry.h"
#include "settings.h"
#include "srvn_screen.h"
#include "supply_screen.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_widgets.h"

/* Last: its layout macros have short names (W, H, PAD), which no header
 * included after it may meet. */
#include "servo_screen_core_int.h"

/** @brief The footer's WRITE as a press holds it. */
typedef struct {
    bool      down;  /**< a contact is on it                         */
    uint8_t   id;    /**< its track id                               */
    bool      held;  /**< the press started the 2s hold              */
    ui_hold_t hold;  /**< the hold: it writes as it completes        */
} write_press_t;

/** @brief What the footer and the rows keep between calls. */
typedef struct {
    /** @brief The contact on the footer's WRITE, none while not pressed. */
    write_press_t write;
    /** @brief A why-text built from numbers, which the row points at. */
    char          why[96];
} prog_ready_t;

/** @brief The one instance. */
static prog_ready_t s_pr;

bool prog_ready_shown(void)
{
    return s.fn == SERVO_FN_KST || s.fn == SERVO_FN_HITEC;
}

/**
 * @brief The session of the screen shown.
 * @param out receives it; all zero on a screen with none
 */
static void session_now(prog_session_t *out)
{
    if (s.fn == SERVO_FN_KST) {
        kst_panel_session(out);
    } else if (s.fn == SERVO_FN_HITEC) {
        hitec_panel_session(out);
    } else {
        memset(out, 0, sizeof(*out));
    }
}

/** @brief Whether the PD mini's output is on, as OUTPUT OFF reads it.
 *  @return true when the PD mini's output is on, as OUTPUT OFF reads it */
static bool pd_on(void)
{
    return supply_screen_output_on();
}

/** @brief A supply row whose output is on: a tap switches it off.
 *  @param r the row */
static void supply_on(rdy_row_t *r)
{
    r->on = true;
    r->taps_off = true;
}

/**
 * @brief The supply row on OUTPUTS, where no session runs: it waits on
 *        PORT, but an output that is on is named, and a tap switches it
 *        off as with a port chosen.
 * @param r the row
 */
static void no_port_supply_row(rdy_row_t *r)
{
    const bool pd = pd_on(), p5 = !pd && prog5v_box_on();
    r->label = pd ? "PD MINI" : p5 ? "PROG 5V" : TR(RDY_SUPPLY);
    r->st = (uint8_t)RDY_IDLE;
    snprintf(r->value, sizeof(r->value), "--");
    if (pd || p5) {
        supply_on(r);
    }
}

/**
 * @brief The supply row: what CONNECT switches, and whether it is on.
 * @param ps the session
 * @param r  the row, its label set here
 */
static void supply_row(const prog_session_t *ps, rdy_row_t *r)
{
    switch ((prog_ses_supply_t)ps->supply) {
    case PROG_SES_5V:
        r->label = "PROG 5V";
        if (prog5v_box_on()) {
            supply_on(r);
        } else {
            r->st = (uint8_t)RDY_SEQ;
            r->why = TR(PRR_5V_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_AT_CONNECT));
        }
        return;
    case PROG_SES_PD_MINI:
        r->label = "PD MINI";
        if (pd_on()) {
            supply_on(r);
        } else {
            r->st = (uint8_t)RDY_SEQ;
            snprintf(s_pr.why, sizeof(s_pr.why), TR(PRR_PD_WHY),
                     (unsigned)(ps->mv / 1000u),
                     (unsigned)(ps->mv % 1000u / 100u), (unsigned)ps->ma);
            r->why = s_pr.why;
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_AT_CONNECT));
        }
        return;
    default:
        r->label = TR(RDY_SUPPLY);
        if (ps->by_hand && !ps->held) {
            r->st = (uint8_t)RDY_WARN;      /* the operator's, by hand */
            r->why = TR(PRR_HAND_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_BY_HAND));
        } else {
            r->st = (uint8_t)RDY_OK;
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_AS_IS));
        }
        return;
    }
}

/**
 * @brief The PORT row's sign: the bolt while MOVE SERVO sends the servo pulses
 *        or positions through it, the amber sign while a session holds it and
 *        nothing moves.
 * @param ps the session
 * @return RDY_LIVE, RDY_HELD or RDY_OK
 */
static uint8_t port_sign(const prog_session_t *ps)
{
    if (s.fn == SERVO_FN_HITEC && hitec_prog_move_on(hitec_panel_model())) {
        return (uint8_t)RDY_LIVE;
    }
    return (uint8_t)(ps->held ? RDY_HELD : RDY_OK);
}

/**
 * @brief The PORT row on a servo node port: `NODE S3`, red with why CONNECT
 *        is refused there, else port_sign(): the voltage is the supply row's.
 * @param ps the session
 * @param r  the row, its label set
 */
static void node_port_row(const prog_session_t *ps, rdy_row_t *r)
{
    (void)prog_node_name(r->value, sizeof(r->value));
    r->st = port_sign(ps);
}

/**
 * @brief The supply row on a servo node port: the node's rail through the
 *        port's switch, which CONNECT switches on at the session's voltage;
 *        the SERVO NODE screen switches it off.
 * @param ps the session
 * @param r  the row
 */
static void node_supply_row(const prog_session_t *ps, rdy_row_t *r)
{
    r->label = TR(PNP_RAIL);
    if (prog_node_port_on()) {
        supply_on(r);
        return;
    }
    r->st = (uint8_t)RDY_SEQ;
    snprintf(s_pr.why, sizeof(s_pr.why), TR(PNP_RAIL_V),
             (unsigned)(ps->mv / 1000u), (unsigned)(ps->mv % 1000u / 10u));
    r->why = s_pr.why;
    snprintf(r->value, sizeof(r->value), "%s", TR(PRR_AT_CONNECT));
}

/** @brief HITEC's rows in the card's order: SERIES under PORT. */
static const uint8_t k_hitec_rows[] = { PRR_PORT, PRR_SERIES, PRR_SUPPLY,
                                        PRR_SERVO };

int prog_ready_count(void)
{
    if (!prog_ready_shown()) {
        return 0;
    }
    return s.fn == SERVO_FN_HITEC ? (int)sizeof(k_hitec_rows) : PRR_SERIES;
}

int prog_ready_at(prog_ready_row_t kind)
{
    for (int i = 0; i < prog_ready_count(); ++i) {
        if ((s.fn == SERVO_FN_HITEC ? (int)k_hitec_rows[i] : i) == (int)kind) {
            return i;
        }
    }
    return -1;
}

/**
 * @brief The kind of row @p i on the card shown.
 * @param i the row, inside prog_ready_count()
 * @return a prog_ready_row_t
 */
static prog_ready_row_t kind_at(int i)
{
    return s.fn == SERVO_FN_HITEC ? (prog_ready_row_t)k_hitec_rows[i]
                                  : (prog_ready_row_t)i;
}

/**
 * @brief HITEC's SERIES: the series the next CONNECT enters, or the
 *        session's while the page holds the port, when a tap names why.
 * @param ps the session
 * @param r  the row
 */
static void series_row(const prog_session_t *ps, rdy_row_t *r)
{
    r->label = TR(HP_SERIES);
    r->st = (uint8_t)RDY_OK;
    const bool held = ps->held || ps->busy;
    const int series = held ? (int)hitec_prog_series(hitec_panel_model())
                            : settings_get_int(SET_HITEC_SERIES);
    snprintf(r->value, sizeof(r->value), "%s",
             ui_setting_option(SET_HITEC_SERIES,
                               series == (int)HITEC_CLASSIC ? 0 : 1));
    r->fix = !held;
    r->why = held ? TR(PRR_SERIES_HELD) : NULL;
}

/**
 * @brief A row with its part of why CONNECT starts nothing: red with it.
 * @param r the row, filled in
 * @param why the row's part; NULL leaves the row as it is
 */
static void row_refused(rdy_row_t *r, const char *why)
{
    if (why != NULL) {
        r->st = (uint8_t)RDY_BAD;
        ready_set_why(r, why);
    }
}

const char *prog_ready_why(void)
{
    prog_session_t ps;
    session_now(&ps);
    return ps.why;
}

bool prog_ready_busy(void)
{
    prog_session_t ps;
    session_now(&ps);
    return ps.busy;
}

bool prog_ready_row(int i, rdy_row_t *r)
{
    if (r == NULL || i < 0 || i >= prog_ready_count()) {
        return false;
    }
    memset(r, 0, sizeof(*r));
    prog_session_t ps;
    session_now(&ps);
    switch (kind_at(i)) {
    case PRR_PORT:
        r->label = TR(SVH_PORT);
        r->fix = true;
        if (prog_node_k() != 0u) {
            node_port_row(&ps, r);
        } else if (svs_told()->drive_target == 0u) {
            r->st = (uint8_t)RDY_IDLE;
            ready_set_why(r, TR(KP_NEED_TARGET_2));      /* NO PROG PORT */
        } else {
            r->st = port_sign(&ps);
            (void)ready_port_line(r->value, sizeof(r->value));
        }
        row_refused(r, ps.port_why);
        r->fix = ps.port_why == NULL || ready_port_fix(ps.port_why);
        return true;
    case PRR_SERIES:
        series_row(&ps, r);
        return true;
    case PRR_SUPPLY:
        if (prog_node_k() != 0u) {
            node_supply_row(&ps, r);
        } else if (svs_told()->drive_target == 0u) {
            no_port_supply_row(r);
        } else {
            supply_row(&ps, r);
        }
        row_refused(r, ps.supply_why);
        if (r->on) {
            ready_say_on(r, ui_on_off(1), NULL);
        }
        return true;
    default:
        r->label = TR(SVH_SERVO);
        if (ps.read) {
            r->st = (uint8_t)RDY_OK;
            snprintf(r->value, sizeof(r->value), "%s",
                     ps.servo[0] != '\0' ? ps.servo : TR(PRR_READ));
        } else if (ps.busy) {
            r->st = (uint8_t)RDY_SEQ;
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_BUSY));
        } else if (ps.held) {
            r->st = (uint8_t)RDY_WARN;      /* READ ALL is a tap to come */
            r->why = TR(PRR_READ_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_NOT_READ));
        } else {
            r->st = (uint8_t)RDY_IDLE;
            /* A tap for a servo the operator powers, else a hold. */
            r->why = ps.supply == (uint8_t)PROG_SES_AS_IS
                         ? TR(PRR_CONN_WHY) : TR(PRR_CONN_HOLD_WHY);
            snprintf(r->value, sizeof(r->value), "%s", TR(PRR_NOT_CONN));
        }
        row_refused(r, ps.servo_why);
        return true;
    }
}

void prog_ready_tap(int i)
{
    rdy_row_t r;
    if (!prog_ready_row(i, &r)) {
        return;
    }
    const prog_ready_row_t kind = kind_at(i);
    if (kind == PRR_PORT) {
        /* The list, or the lock's reason while the session holds it. */
        port_list_open();
        return;
    }
    if (kind == PRR_SERIES && r.fix) {
        /* D SERIES and CLASSIC over the left column (servo_pick.c). */
        svs_series_open();
        return;
    }
    if (kind == PRR_SUPPLY && r.taps_off) {
        /* An output that is on: a tap switches it off, as OUTPUT OFF and
         * PROG 5V OFF do; the ports' 5V not while a port holds it. */
        prog_session_t ps;
        session_now(&ps);
        /* On OUTPUTS no session names its supply: the one the row names. */
        const bool p5 = (svs_told()->drive_target == 0u)
                            ? !pd_on() : ps.supply == (uint8_t)PROG_SES_5V;
        if (prog_node_k() != 0u) {
            /* The node's port, as the SERVO NODE screen's OFF. */
            off_press_note();
            srvn_screen_port_off(prog_node_k());
        } else if (!p5) {
            off_press_note();
            supply_screen_ask_off();
        } else if (prog5v_box_live()) {
            off_press_note();
            prog5v_box_ask_off(PROG5V_BY_SERVO);
        } else {
            ui_router_set_alert(prog5v_box_locked_why());
        }
        ++s.power_rev;
        return;
    }
    if ((r.st == (uint8_t)RDY_OK || r.st == (uint8_t)RDY_LIVE
         || r.st == (uint8_t)RDY_HELD) && r.why == NULL) {
        return;
    }
    char line[128];
    snprintf(line, sizeof(line), TR(RDY_BAND), r.label,
             r.why != NULL ? r.why : r.value);
    ui_router_set_alert(line);
}

bool prog_ready_stops_at(int x, int y)
{
    rdy_row_t r;
    const int i = prog_ready_at(PRR_SUPPLY);
    return prog_ready_row(i, &r) && r.taps_off
           && gfx_rect_contains(ready_row_rect(i), x, y);
}

/* ---------------------------------------------------------- the footer */

/**
 * @brief Why the footer's WRITE takes no tap now.
 * @param ps the session
 * @return the reason; NULL while it takes one
 */
static const char *write_why(const prog_session_t *ps)
{
    const int editor = (s.fn == SERVO_FN_KST) ? kst_panel_editor()
                                              : hitec_panel_editor();
    if (editor != 0 || modal_open() || rows_page() >= 0) {
        return TR(PRR_W_PAGE);
    }
    if (ps->write_live) {
        return NULL;
    }
    if (ps->busy) {
        return TR(PRR_W_BUSY);
    }
    return ps->read ? TR(PRR_W_NONE) : TR(PRR_W_CONNECT);
}

void prog_draw_write(gfx_canvas_t *c)
{
    prog_session_t ps;
    session_now(&ps);
    const bool live = write_why(&ps) == NULL;
    /* A 2s hold: green fading to the amber of the write's steps, flashing
     * as it fires. */
    ui_action_hold(c, svs_arm_rect(), ps.write[0] != '\0' ? ps.write : "--",
                   live ? UI_ACTION_AVAILABLE : UI_ACTION_REFUSED,
                   UI_ACTION_WAITING, &s_pr.write.hold, s_pr.write.down, live,
                   SV_FONT_LABEL);
}

uint32_t prog_write_sig(void)
{
    if (!prog_ready_shown()) {
        return 0u;
    }
    prog_session_t ps;
    session_now(&ps);
    uint32_t h = GFX_KEY_SEED;
    h = gfx_key_text(h, ps.write);
    h = gfx_key_word(h, (write_why(&ps) == NULL ? 1u : 0u)
         ^ (s_pr.write.down ? 2u : 0u));
    return h;
}

bool prog_write_pressed(void) { return s_pr.write.down; }

bool prog_write_down(const touch_event_t *evt)
{
    if (evt == NULL || !prog_ready_shown()
        || !gfx_rect_contains(svs_arm_rect(), evt->point.x, evt->point.y)) {
        return false;
    }
    /* One contact owns the button, from its DOWN to its UP. */
    if (s_pr.write.down) {
        return true;
    }
    /* Another finger on the glass, before this press counts as one. */
    const bool other = svs_press_held();
    s_pr.write.down = true;
    s_pr.write.id = evt->point.id;
    s_pr.write.held = false;
    ++s.fp_rev;
    prog_session_t ps;
    session_now(&ps);
    /* The hold starts where the session takes the write and nothing else
     * holds the glass; every other press names why on its release.  A
     * write the session refuses says why at once. */
    if (write_why(&ps) != NULL || other) {
        return true;
    }
    const bool refused = (s.fn == SERVO_FN_KST) ? kst_panel_write_refused()
                                                : hitec_panel_write_refused();
    if (!refused) {
        s_pr.write.held = true;
        ui_hold_reset(&s_pr.write.hold);
        ui_hold_begin(&s_pr.write.hold, TX_HOLD_HINT_WRITE);
        ++s.arm_rev;
    }
    return true;
}

bool prog_write_rest(const touch_event_t *evt)
{
    if (evt == NULL || !s_pr.write.down || evt->point.id != s_pr.write.id) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        /* A finger that leaves WRITE abandons its hold. */
        if (s_pr.write.held
            && !gfx_rect_contains(svs_arm_rect(), evt->point.x, evt->point.y)
            && ui_hold_leave(&s_pr.write.hold)) {
            s_pr.write.held = false;
            ++s.arm_rev;
        }
        return true;
    }
    s_pr.write.down = false;
    ++s.fp_rev;
    ++s.arm_rev;
    if (s_pr.write.held) {
        /* The hold has written, or a short release shows its hint. */
        s_pr.write.held = false;
        (void)ui_hold_end(&s_pr.write.hold, evt, svs_arm_rect());
        return true;
    }
    if (!touch_event_is_tap_up(evt) || !prog_ready_shown()
        || !gfx_rect_contains(svs_arm_rect(), evt->point.x, evt->point.y)) {
        return true;
    }
    if (svs_press_held()) {
        ui_action_refused(TR(FOOT_PRESS_HELD));
        return true;
    }
    prog_session_t ps;
    session_now(&ps);
    const char *why = write_why(&ps);
    if (why != NULL) {
        ui_action_refused(why);
    }
    return true;
}

void prog_write_tick(float dt_s)
{
    write_press_t *w = &s_pr.write;

    if (w->held && w->down && !w->hold.fired) {
        prog_session_t ps;
        session_now(&ps);
        if (!prog_ready_shown() || write_why(&ps) != NULL) {
            /* The session took the write away under the finger. */
            (void)ui_hold_left(&w->hold);
            w->held = false;
        } else if (ui_hold_tick(&w->hold, dt_s)) {
            const bool took = (s.fn == SERVO_FN_KST) ? kst_panel_write_go()
                                                     : hitec_panel_write_go();
            if (!took) {
                ui_action_refused(TR(PRR_W_PAGE));
            }
            ++s.ctrl_rev;
            servo_invalidate();
        }
        ++s.arm_rev;
    }
    if (ui_hold_flashing(&s_pr.write.hold)) {
        ui_hold_flash_step(&s_pr.write.hold, dt_s);
        ++s.arm_rev;
    }
}

void prog_ready_reset(void)
{
    if (s_pr.write.down) {
        s_pr.write.down = false;
        ++s.fp_rev;
    }
    s_pr.write.held = false;
    ui_hold_reset(&s_pr.write.hold);
}
