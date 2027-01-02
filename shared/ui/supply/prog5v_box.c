/**
 * @file
 * @brief The PROG 5V box.  See prog5v_box.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "prog5v_box.h"
#include "prog5v_box_test.h"

#include <stdatomic.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "nobodys_off.h"
#include "off_press.h"
#include "on_clear.h"
#include "port_name.h"
#include "supply_own.h"
#include "ui_text.h"
#include "ui_theme.h"

/** @brief The published state's values (prog_supply_state_t). */
enum {
    ST_NONE = 0,    /**< the board switches no 5V: no box is shown */
    ST_UNKNOWN = 1, /**< it does, and the state is not read */
    ST_OFF = 2,     /**< the IOmcu reports it off */
    ST_ON = 3       /**< the IOmcu reports it on */
};

/** @brief The box's state, one instance per image. */
typedef struct {
    /** @brief state << 16 | pin << 8 | held port, as published */
    atomic_uint  state;
    /** @brief bit 31 a reading, mV in bits 16 to 30, mA as int16 in 0 to
     *         15 */
    atomic_uint  read;
    /** @brief The reading's window number, as published after the
     *         reading */
    atomic_uint  read_win;
    atomic_uint  cuts;       /**< the PROG_SUPPLY link's cuts, as published */
    /** @brief The PD mini's input, mV, as published; 0 for none */
    atomic_uint  input;
    atomic_uint  pack;       /**< 1: the input is a 4S pack, as published */
    char         in_why[96]; /**< prog5v_box_input_why()'s text.  app_main only */
    /** @brief What the boxes asked and not yet polled.  app_main only */
    prog5v_cmd_t cmd;
    /** @brief The screen the supply is: its box, its steps or its
     *         programmer switched it on.  app_main only */
    prog5v_by_t  owner;
    /** @brief The screen shown of those that own the supply
     *         (prog5v_box_entered()).  app_main only */
    prog5v_by_t  shown;
    /** @brief The owner's screen was left under a port's hold: its OFF
     *         goes when the port lets go, or in the gap of a power cycle.
     *         app_main only */
    bool         owed;
    /** @brief The OFF of a gap has gone out under this hold.  app_main
     *         only */
    bool         cut;
    /** @brief The session's CONNECT was given up: the OFF owed waits for
     *         no gap (prog5v_box_give_up()).  app_main only */
    bool         gave_up;
    /** @brief The supply has read ON since the owner was last let go.
     *         app_main only */
    bool         was_live;
    /** @brief A programmer's session of SERVO has a port, by
     *         prog5v_ses_t.  app_main only */
    bool         ses[PROG5V_SES_COUNT];
    /** @brief An ON polled and not reported yet
     *         (prog5v_box_set_on_coming()).  app_main only */
    bool         on_coming;
    /** @brief An OFF was asked while it read ON: it reads ON until the
     *         IOmcu has taken it.  app_main only */
    bool         off_told;
} p5_state_t;

/** @brief The box's one instance. */
static p5_state_t p5 = { .state = (unsigned)PROG5V_HELD_NONE };

void prog5v_box_publish(uint8_t state, uint8_t pin, uint8_t held_port)
{
    atomic_store(&p5.state, ((unsigned)state << 16) | ((unsigned)pin << 8)
                               | held_port);
}

void prog5v_box_publish_cuts(uint32_t cuts)
{
    atomic_store(&p5.cuts, cuts);
}

void prog5v_box_publish_input(uint16_t vin_mv)
{
    atomic_store(&p5.input, vin_mv);
}

void prog5v_box_publish_pack(bool pack)
{
    atomic_store(&p5.pack, pack ? 1u : 0u);
}

unsigned prog5v_box_input_need_v(void)
{
    return atomic_load(&p5.pack) != 0u ? PROG5V_PACK_NEED_V : PROG5V_NEED_V;
}

uint8_t prog5v_box_held_port(int kst_port, int hitec_port, bool some)
{
    if (kst_port >= 0 && kst_port < 4) {
        return (uint8_t)kst_port;
    }
    if (hitec_port >= 0 && hitec_port < 4) {
        return (uint8_t)hitec_port;
    }
    return (some || kst_port >= 4 || hitec_port >= 4)
               ? (uint8_t)PROG5V_HELD_SOME : (uint8_t)PROG5V_HELD_NONE;
}

void prog5v_box_reading(bool ok, uint16_t mv, int16_t ma, uint16_t window)
{
    atomic_store(&p5.read, ok ? (0x80000000u | ((unsigned)(mv & 0x7FFFu) << 16)
                                | (uint16_t)ma)
                             : 0u);
    /* After the reading: a reader that sees the number sees a reading at
     * least as new. */
    atomic_store(&p5.read_win, ok ? window : 0u);
}

bool prog5v_box_last(uint16_t *mv, int16_t *ma, uint16_t *window)
{
    const unsigned n = atomic_load(&p5.read_win);
    const unsigned rd = atomic_load(&p5.read);
    const bool ok = (rd & 0x80000000u) != 0u;
    if (mv != NULL) {
        *mv = ok ? (uint16_t)((rd >> 16) & 0x7FFFu) : 0u;
    }
    if (ma != NULL) {
        *ma = ok ? (int16_t)(uint16_t)(rd & 0xFFFFu) : 0;
    }
    if (window != NULL) {
        *window = ok ? (uint16_t)n : 0u;
    }
    return ok;
}

/**
 * @brief The published state, ST_*.
 * @return an ST_* value; ST_NONE on a board that switches no 5V
 */
static unsigned st(void) { return (atomic_load(&p5.state) >> 16) & 0xFFu; }
/**
 * @brief The published pin.
 * @return the GPIO that switches the 5V
 */
static unsigned pin(void) { return (atomic_load(&p5.state) >> 8) & 0xFFu; }
/**
 * @brief The published holding port, or PROG5V_HELD_NONE.
 * @return the programming port, or PROG5V_HELD_NONE
 */
static unsigned held(void) { return atomic_load(&p5.state) & 0xFFu; }

bool prog5v_box_shown(void) { return st() != ST_NONE; }

bool prog5v_box_on(void) { return st() == ST_ON; }

bool prog5v_box_stops(void)
{
    return prog5v_box_shown() && (prog5v_box_on() || p5.cmd.on
                                  || p5.on_coming);
}

uint16_t prog5v_box_input_low_mv(void)
{
    const unsigned vin = atomic_load(&p5.input);
    const unsigned min = atomic_load(&p5.pack) != 0u ? PROG5V_PACK_MIN_MV
                                                     : PROG5V_INPUT_MIN_MV;
    return (prog5v_box_shown() && vin != 0u && vin < min) ? (uint16_t)vin : 0u;
}

const char *prog5v_box_input_why(void)
{
    const unsigned vin = prog5v_box_input_low_mv();
    if (vin == 0u) {
        return NULL;
    }
    /* Tenths, rounded down: 13.49V reads 13.4V, under the 13.5V. */
    snprintf(p5.in_why, sizeof(p5.in_why), TR(P5_IN_WHY), vin / 1000u,
             (vin % 1000u) / 100u, prog5v_box_input_need_v());
    return p5.in_why;
}

bool prog5v_box_input_is(const char *why)
{
    return why != NULL && why == p5.in_why;
}

const char *prog5v_box_input_tag(char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const unsigned vin = prog5v_box_input_low_mv();
    if (vin != 0u) {
        snprintf(buf, n, TR(P5_IN_TAG), vin / 1000u, (vin % 1000u) / 100u,
                 prog5v_box_input_need_v());
    }
    return buf;
}

bool prog5v_box_live(void)
{
    return (st() == ST_ON || st() == ST_OFF) && held() == PROG5V_HELD_NONE;
}

const char *prog5v_box_on_why(void)
{
    if (!prog5v_box_live()) {
        return prog5v_box_locked_why();
    }
    /* OFF is a stop: the input refuses the ON alone. */
    return prog5v_box_stops() ? NULL : prog5v_box_input_why();
}

const char *prog5v_box_locked_why(void)
{
    return held() != PROG5V_HELD_NONE ? TR(P5_LOCKED) : TR(P5_NOT_READ);
}

void prog5v_box_plot_init(ui_plot_t *p)
{
    /* SERVO's rail plot's series: a reading's colours are set as it is
     * drawn. */
    static const ui_plot_series_t k_series[3] = {
        { "V", "V", 0, 2, 5.0f, 0 },
        { "A", "A", 0, 2, 0.5f, 0 },
        { "W", "W", 0, 1, 5.0f, 0 },
    };
    if (p != NULL) {
        ui_plot_init(p, k_series, 3, (float)PROG5V_PLOT_COLS / 20.0f);
    }
}

void prog5v_box_set_plot(prog5v_box_t *b, ui_plot_t *p)
{
    if (b != NULL) {
        b->plot = p;
        (void)prog5v_box_last(NULL, NULL, &b->seen_win);
    }
}

bool prog5v_box_follow(ui_plot_t *p, uint16_t *seen)
{
    uint16_t mv = 0u, n = 0u;
    int16_t ma = 0;
    if (seen == NULL || !prog5v_box_last(&mv, &ma, &n) || n == *seen) {
        return false;
    }
    *seen = n;
    if (p != NULL) {
        const float v = (float)mv / 1000.0f;
        const float i = (float)ma / 1000.0f;
        const float pt[3] = { v, i, v * i };
        ui_plot_push(p, pt);
        ui_plot_update_scales(p, PROG5V_PLOT_COLS);
    }
    return true;
}

void prog5v_box_init(prog5v_box_t *b, gfx_rect_t r, prog5v_by_t by)
{
    if (b == NULL) {
        return;
    }
    memset(b, 0, sizeof(*b));
    b->r      = r;
    b->by     = by;
    b->was_on = prog5v_box_on();
    b->seen   = atomic_load(&p5.state);
    b->seen_read = atomic_load(&p5.read);
    b->seen_in   = prog5v_box_input_low_mv();
    ui_hold_reset(&b->hold);
}

gfx_rect_t prog5v_box_button(const prog5v_box_t *b)
{
    if (b == NULL) {
        return (gfx_rect_t){ 0, 0, 0, 0 };
    }
    return (gfx_rect_t){ (int16_t)(b->r.x + b->r.w - PROG5V_BOX_BTN_W), b->r.y,
                         PROG5V_BOX_BTN_W, PROG5V_BOX_H };
}

/**
 * @brief Ask for the supply @p on, from screen @p by: an OFF already asked
 *        stands over an ON in the same poll.
 * @param on   whether ON
 * @param by   the screen
 * @param cuts for an ON, the cuts its hold began under
 */
static void post(bool on, prog5v_by_t by, uint32_t cuts)
{
    if (on) {
        if (!p5.cmd.off) {
            p5.cmd.on   = true;
            p5.cmd.by   = by;
            p5.cmd.cuts = cuts;
            p5.owner  = by;
            p5.owed   = false;
            p5.off_told = false;
        }
        return;
    }
    p5.off_told = st() == ST_ON;
    p5.cmd.off = true;
    p5.cmd.on  = false;
    p5.cmd.by  = by;
    p5.owner   = PROG5V_BY_NONE;
    p5.owed    = false;
    /* The ON on its way is taken back with this OFF. */
    p5.on_coming = false;
}

/**
 * @brief Whether a session of SERVO's programmers has a port.
 * @return true while KST's or HITEC's session has one
 */
static bool in_session(void)
{
    return p5.ses[PROG5V_SES_KST] || p5.ses[PROG5V_SES_HITEC];
}

/**
 * @brief The owner kept to the supply.
 *
 * A session of SERVO's programmers that switched the supply on makes it
 * SERVO's.  The owner goes only with an OFF read outside a port's hold: the
 * OFF of a power cycle is followed by an ON.  An OFF owed goes when the
 * port lets go; while the port holds a supply that reads OFF it goes at
 * once, and the IOmcu then refuses the cycle's ON until the port lets go
 * (prog_supply.h).  So does the OFF of a CONNECT given up, read OFF or not:
 * nothing but reads has run.
 */
static void settle(void)
{
    const unsigned now   = atomic_load(&p5.state);
    const unsigned state = (now >> 16) & 0xFFu;
    const bool     port  = (now & 0xFFu) != PROG5V_HELD_NONE;

    if (state == ST_OFF) {
        p5.off_told = false;
        nobodys_reads_off(NOBODYS_PROG5V);
    }
    if (state == ST_ON) {
        p5.was_live = true;
        if (p5.owner == PROG5V_BY_NONE && in_session()) {
            p5.owner = PROG5V_BY_SERVO;
            p5.owed  = p5.shown != PROG5V_BY_SERVO;
        }
    }
    if (!port) {
        p5.cut = false;
    }
    if (port || in_session()) {
        if (p5.owed && port && !p5.cut && (state == ST_OFF || p5.gave_up)) {
            const prog5v_by_t by = p5.owner;
            post(false, by, 0u);
            p5.owner = by;
            p5.owed  = true;
            p5.cut   = true;
        }
        return;
    }
    p5.gave_up = false;
    if (p5.owed) {
        post(false, p5.owner, 0u);
    }
    if (state == ST_OFF && p5.was_live && !p5.cmd.on && !p5.on_coming) {
        p5.owner    = PROG5V_BY_NONE;      /* off, whoever switched it */
        p5.was_live = false;
    }
}

void prog5v_box_set_on_coming(bool coming)
{
    p5.on_coming = coming;
    settle();
}

void prog5v_box_set_session(prog5v_ses_t ses, bool held)
{
    if (ses < PROG5V_SES_COUNT) {
        if (held && !in_session()) {
            p5.cut = false;     /* a hold of its own, read as one or not */
        }
        p5.ses[ses] = held;
    }
}

bool prog5v_box_press(prog5v_box_t *b)
{
    if (b == NULL || !prog5v_box_live()) {
        return false;
    }
    const char *why = prog5v_box_on_why();
    if (why != NULL) {
        /* M7 makes no 5V from a low input: no hold, the reason said. */
        ui_action_refused(why);
        return true;
    }
    b->pressed  = true;
    b->press_on = prog5v_box_stops();
    b->cuts     = atomic_load(&p5.cuts);
    if (b->press_on) {
        /* PROG 5V OFF acts on the press: a stop waits for no lift, so a
         * finger that slides off or a touch that is lost has asked it.
         * An ON asked and not reported counts as on: the press takes it
         * back. */
        off_press_note();
        post(false, b->by, 0u);
    } else {
        ui_hold_begin(&b->hold, TX_HOLD_HINT_PROG5V);
    }
    ++b->rev;
    return true;
}

bool prog5v_box_drag(prog5v_box_t *b, int x, int y)
{
    if (b == NULL || !b->pressed) {
        return false;
    }
    if (!gfx_rect_contains(prog5v_box_button(b), x, y)
        && ui_hold_leave(&b->hold)) {
        b->pressed = false;
        ++b->rev;
        return true;
    }
    return false;
}

void prog5v_box_release(prog5v_box_t *b, const touch_event_t *up)
{
    if (b == NULL || !b->pressed) {
        return;
    }
    const gfx_rect_t btn = prog5v_box_button(b);
    /* A hold let go early shows its hint on the band. */
    (void)ui_hold_end(&b->hold, up, btn);
    /* Off asked on its press (prog5v_box_press()); on is a hold that has
     * sent its command by the time the finger lifts.  The release asks
     * nothing: an ON reported during a hold does not make its release an
     * OFF. */
    b->pressed = false;
    ++b->rev;
}

void prog5v_box_cancel(prog5v_box_t *b)
{
    if (b == NULL) {
        return;
    }
    if (b->pressed || b->hold.down) {
        ++b->rev;
    }
    b->pressed = false;
    ui_hold_reset(&b->hold);
    /* An ON this screen's hold asked and nobody collected goes with the
     * gesture: a touch loss found before the poll must not send it.  An
     * OFF asked stays. */
    if (p5.cmd.on && p5.cmd.by == b->by) {
        p5.cmd.on = false;
    }
}

void prog5v_box_tick(prog5v_box_t *b, float dt_s)
{
    if (b == NULL) {
        return;
    }
    const uint32_t now = atomic_load(&p5.state);
    const uint32_t rd  = atomic_load(&p5.read);
    const uint32_t in  = prog5v_box_input_low_mv();
    /* A new window: a point of the box's plot, and a repaint. */
    if (prog5v_box_follow(b->plot, &b->seen_win)) {
        ++b->rev;
    }
    if (now != b->seen || rd != b->seen_read || in != b->seen_in) {
        b->seen      = now;
        b->seen_read = rd;
        b->seen_in   = in;
        ++b->rev;
    }
    /* An ON asked and then dropped turns the button from PROG 5V OFF back
     * to ON without a change of the published state. */
    const bool stops = prog5v_box_stops();
    if (stops != b->was_stops) {
        b->was_stops = stops;
        ++b->rev;
    }
    const bool on = prog5v_box_on();
    if (on != b->was_on) {
        b->was_on = on;
        if (on) {
            ui_hold_reached(&b->hold);
        } else {
            if (ui_hold_left(&b->hold)) {
                b->pressed = false;
            }
        }
        ++b->rev;
    }
    settle();
    /* A port taking the supply ends a press the box has. */
    if (b->pressed && !prog5v_box_live()) {
        prog5v_box_cancel(b);
    }
    /* The input gone low under PROG 5V ON's hold: the hold ends, the
     * reason said, as at the press. */
    if (b->pressed && !b->press_on && in != 0u) {
        prog5v_box_cancel(b);
        ui_action_refused(prog5v_box_input_why());
    }
    if (b->pressed && !b->press_on && !on) {
        ++b->rev;
        if (ui_hold_tick(&b->hold, dt_s)) {
            post(true, b->by, b->cuts);
            /* SERVO shows no box: its steps have their own CLEAR. */
            if (b->by != PROG5V_BY_SERVO && prog5v_box_on_waits()) {
                on_clear_ask(ON_CLEAR_P5);
            }
        }
    }
    if (b->hold.flash_ms > 0) {
        ui_hold_flash_step(&b->hold, dt_s);
        ++b->rev;
    }
}

/** @brief The word of a published state.
 *  @param s ST_ON, ST_OFF; any other is UNKNOWN
 *  @return the word in the language showing */
static const char *state_word(unsigned s)
{
    return (s == ST_ON)  ? TR(SUP_PROG5V_ON)
         : (s == ST_OFF) ? TR(SUP_PROG5V_OFF)
                         : TR(SUP_PROG5V_UNKNOWN);
}

const char *prog5v_box_text(int line, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return "";
    }
    buf[0] = '\0';
    const unsigned s = st();
    if (s == ST_NONE) {
        return buf;
    }
    if (line == 0) {
        snprintf(buf, n, TR(SUP_PROG5V_LINE), pin(), state_word(s));
        return buf;
    }
    const unsigned vin = prog5v_box_input_low_mv();
    if (vin != 0u) {
        snprintf(buf, n, TR(P5_IN_LINE), vin / 1000u, (vin % 1000u) / 100u,
                 prog5v_box_input_need_v());
        return buf;
    }
    const unsigned h = held();
    if (h != PROG5V_HELD_NONE) {
        if (h < 4u) {
            char port[24];
            port_name_bench_port(h + 1u, PORT_NAME_NO_PIN, PORT_NAME_PORT, port,
                           sizeof(port));
            snprintf(buf, n, TR(P5_HELD), port);
        } else {
            snprintf(buf, n, "%s", TR(P5_HELD_SOME));
        }
        return buf;
    }
    const uint32_t rd = atomic_load(&p5.read);
    if ((rd & 0x80000000u) == 0u) {
        snprintf(buf, n, "--V  --A");
        return buf;
    }
    /* Hundredths of a volt, rounded; mA as thousandths of an amp; the
     * product in hundredths of a watt, rounded. */
    const unsigned mv = (rd >> 16) & 0x7FFFu;
    const unsigned cv = (mv + 5u) / 10u;
    const int ma = (int16_t)(uint16_t)(rd & 0xFFFFu);
    const unsigned a = (unsigned)abs(ma);
    const unsigned cw = (unsigned)(((unsigned long)mv * a / 1000u + 5u)
                                   / 10u);
    snprintf(buf, n, "%u.%02uV  %s%u.%03uA  %s%u.%02uW", cv / 100u,
             cv % 100u, (ma < 0) ? "-" : "", a / 1000u, a % 1000u,
             (ma < 0 && cw != 0u) ? "-" : "", cw / 100u, cw % 100u);
    return buf;
}

const char *prog5v_box_head(const prog5v_box_t *b, char *buf, size_t n)
{
    (void)prog5v_box_text(0, buf, n);
    const unsigned s = st();
    const int bolt = s == ST_ON ? UI_BOLT_W : 0;
    const int room = prog5v_box_button(b).x - 4 - b->r.x;
    if (s != ST_NONE && bolt + gfx_text_width(UI_FONT_FINE, buf, 1) > room) {
        snprintf(buf, n, TR(SUP_PROG5V_SHORT), state_word(s));
    }
    return buf;
}

void prog5v_box_render(const prog5v_box_t *b, gfx_canvas_t *c)
{
    if (b == NULL || c == NULL) {
        return;
    }
    gfx_fill_rect(c, b->r.x, b->r.y, b->r.w, b->r.h,
                  ui_theme_color(UI_C_PANEL));
    const unsigned s = st();
    if (s == ST_NONE) {
        return;
    }
    char line[48];
    const int y1 = b->r.y + 6;
    (void)prog5v_box_head(b, line, sizeof(line));
    if (s == ST_ON) {
        (void)ui_text_on(c, b->r.x, y1, line, UI_FONT_FINE);
    } else {
        gfx_text(c, b->r.x, y1, line, UI_FONT_FINE, ui_theme_color(UI_C_TEXT),
                 1);
    }
    const int w2 = gfx_text(c, b->r.x, y1 + 20,
                            prog5v_box_text(1, line, sizeof(line)),
                            UI_FONT_FINE, (prog5v_box_input_low_mv() != 0u)
                                              ? ui_theme_color(UI_C_DANGER)
                                          : (held() != PROG5V_HELD_NONE)
                                              ? ui_theme_color(UI_C_WARN)
                                              : ui_theme_color(UI_C_TEXT_DIM),
                            1);
    /* The plot of the same windows, 8px right of the line and no nearer
     * than 22 cells in, where 48px of it fit before the button: a longer
     * line, the input's warning or the holding port, leaves none. */
    const gfx_rect_t btn = prog5v_box_button(b);
    const int px = b->r.x + ((w2 + 8 > PROG5V_BOX_PLOT_DX) ? w2 + 8
                                                            : PROG5V_BOX_PLOT_DX);
    if (b->plot != NULL && btn.x - 8 - px >= 48) {
        b->plot->series[0].color = ui_theme_color(UI_C_VOLT);
        b->plot->series[1].color = ui_theme_color(UI_C_CURR);
        b->plot->series[2].color = ui_theme_color(UI_C_POWER);
        ui_plot_render(b->plot, c,
                       (gfx_rect_t){ (int16_t)px, (int16_t)(b->r.y + 26),
                                     (int16_t)(btn.x - 8 - px), 20 });
    }
    /* OUTPUT ON's colours: green when off, fading to the red of on under
     * the hold.  The box stays where its host puts it, so a copy of the
     * hold draws it: nothing is kept for a ghost. */
    ui_hold_t hold = b->hold;
    ui_action_hold(c, prog5v_box_button(b),
                   prog5v_box_stops() ? TR(P5_OFF) : TR(P5_ON),
                   prog5v_box_stops() ? UI_ACTION_ACTIVE : UI_ACTION_AVAILABLE,
                   UI_ACTION_ACTIVE, &hold, b->pressed,
                   prog5v_box_on_why() == NULL, &gfx_font_10x20);
}

void prog5v_box_entered(prog5v_by_t by)
{
    p5.shown = by;
    if (p5.owner == by) {
        p5.owed = false;
    }
    if (by == PROG5V_BY_SERVO) {
        p5.gave_up = false;   /* the next session's CONNECT is its own */
    }
}

void prog5v_box_give_up(void)
{
    p5.gave_up = true;
    settle();
}

/** @brief A screen of the 5V is left: one on that nobody owns goes off, as
 *         the PD mini's output does. */
static void left_nobodys(void)
{
    const supply_left_t l = {
        .on = st() == ST_ON,
        .owned = p5.owner != PROG5V_BY_NONE,
        .held = held() != PROG5V_HELD_NONE || in_session(),
        .busy = nobodys_in_use(),
        .told = p5.off_told,
    };
    if (supply_own_nobodys(&l)) {
        post(false, PROG5V_BY_NONE, 0u);
        nobodys_off_asked(NOBODYS_PROG5V);
    }
}

void prog5v_box_left(prog5v_by_t by)
{
    if (p5.shown == by) {
        p5.shown = PROG5V_BY_NONE;
    }
    if (by == PROG5V_BY_SERVO && p5.owner == PROG5V_BY_NONE
        && in_session()) {
        /* A CONNECT whose ON is still to come. */
        p5.owner = by;
    }
    if (by == PROG5V_BY_NONE) {
        return;
    }
    if (p5.owner != by) {
        left_nobodys();
        return;
    }
    if (held() != PROG5V_HELD_NONE || in_session()) {
        /* An OFF of a supply that is on would end the port's session. */
        p5.owed = true;
        settle();
        return;
    }
    /* Whether or not the ON has been read back yet: one collected and on
     * its way reads OFF until the control task has written it, and an OFF
     * after an ON that did not take costs nothing. */
    post(false, by, 0u);
}

void prog5v_box_ask_off(prog5v_by_t by)
{
    post(false, by, 0u);
}

void prog5v_box_ask_on(prog5v_by_t by)
{
    /* Not from a low input: the sequence that asks names it itself
     * (svs_seq_frame()). */
    if (prog5v_box_input_low_mv() != 0u) {
        return;
    }
    post(true, by, atomic_load(&p5.cuts));
}

bool prog5v_box_poll_cmd(prog5v_cmd_t *out)
{
    /* An ON that waits for the failsafe's CLEAR stays here. */
    if ((!p5.cmd.on || on_clear_waits(ON_CLEAR_P5)) && !p5.cmd.off) {
        return false;
    }
    if (out != NULL) {
        *out = p5.cmd;
    }
    memset(&p5.cmd, 0, sizeof(p5.cmd));
    return true;
}

bool prog5v_box_on_waits(void) { return p5.cmd.on; }

void prog5v_box_on_drop(void)
{
    if (p5.cmd.on) {
        p5.cmd.on = false;
        p5.owner  = PROG5V_BY_NONE;
    }
}

void prog5v_box_reset(void)
{
    memset(&p5.cmd, 0, sizeof(p5.cmd));
    p5.owner = PROG5V_BY_NONE;
    p5.shown = PROG5V_BY_NONE;
    p5.owed = p5.cut = p5.gave_up = p5.was_live = false;
    memset(p5.ses, 0, sizeof(p5.ses));
    p5.on_coming = p5.off_told = false;
    nobodys_off_forget();
    prog5v_box_publish(0u, 0u, (uint8_t)PROG5V_HELD_NONE);
    prog5v_box_reading(false, 0u, 0, 0u);
    prog5v_box_publish_cuts(0u);
    prog5v_box_publish_input(0u);
    prog5v_box_publish_pack(false);
}
