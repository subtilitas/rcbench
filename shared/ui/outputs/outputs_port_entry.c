/**
 * @file outputs_port_entry.c
 * @brief The OUTPUTS screen's PROG PORT entry: the left column when a
 *        programming port is picked, beside the board or the grid.  See
 *        outputs_screen.h.
 *
 * Every port's entry has the same rows:
 *
 *   PIN        the port's pin and its pad.  In the board view a tap on a
 *              key asks the IOmcu for that pin (picker_port.c); the grid
 *              view, of a board with no drawing or one that solders its
 *              pins, only names it.
 *   FUNCTION   a choice face with the port's FUNC (protocol 4.26); a tap
 *              opens the list over the rows under it: SERVO PWM, NONE,
 *              and from 4.28 DSHOT150, DSHOT300, DSHOT600.  A tap on an
 *              entry asks the IOmcu for it (port_view_ask()).
 *   WATCHED BY the INA3221 channel that watches the port, from the sensor
 *              map (outputs_screen_set_port_watch()), or none.
 *   SERVO TESTER  OUTPUTS | PORT n: SET_SERVO_TARGET, 0 or n.  On the
 *              rbmod carrier through prog_choice_pick(), which also sets
 *              the port's FUNC (prog_choice.h).
 *   PORT PWM   ON | OFF: SET_SERVO_PORT_PWM, the target port's pulse.  On
 *              the carrier ON is taken with the PROG 5V box off, and the
 *              pulse waits for the box to read ON (prog_choice_want_pwm()).
 *
 * and one amber line that says why a row takes no press, or how the last
 * ask for this port stands.  The pin and the function are the IOmcu's,
 * kept in its flash; the entry asks and never writes a page itself.  The
 * two tester settings are the panel's; the control task takes them to
 * the IOmcu on a bench at rest.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_screen.h"

#include <stdio.h>
#include <string.h>

#include "port_name.h"
#include "port_ref.h"
#include "prog_registry.h"
#include "hitec_panel.h"
#include "link_pages_prog.h"
#include "port_view.h"
#include "prog_choice.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_screen.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#include "outputs_screen_int.h"

/**
 * @brief The column under the dropdown, from body y 112 to OU_FOOT: the
 *        PIN button, each segment row under its label, the WATCHED BY
 *        line, and up to three lines of reason.
 *
 * The PIN button and the segment rows are 48px (UI_TAP_MIN) tall; a
 * label is 10 x 20 with its segment row 22px under its top.  The
 * FUNCTION list opens under its face: 5 rows of 48px with its 4px
 * margins end at body y 488, its shadow at OU_FOOT.
 */
#define PIN_Y        (DD_Y + DD_H + 4) /**< The PIN button's top. */
#define PIN_H        UI_TAP_MIN /**< Its height, px. */
#define FN_Y         (PIN_Y + PIN_H + 6) /**< FUNCTION's label. */
#define WATCH_Y      (FN_Y + SEG_DY + SEG_H + 8) /**< The WATCHED BY line. */
#define TESTER_Y     (WATCH_Y + 26) /**< SERVO TESTER's label. */
#define PWM_Y        (TESTER_Y + SEG_DY + SEG_H + 8) /**< PORT PWM's label. */
/** @brief The reason's first line. */
#define WHY_Y        (PWM_Y + SEG_DY + SEG_H + 8)
#define SEG_DY       22     /**< label to segment */
#define SEG_H        UI_TAP_MIN /**< A segment row's height, px. */
#define WATCH_LEN    24       /**< A watch label's bytes. */
/** @brief The FUNCTION list's rows under its face. */
#define FN_ROW_H     UI_TAP_MIN
#define FN_ROWS_MAX  5        /**< The functions the list can hold. */

_Static_assert(FN_Y + SEG_DY + SEG_H + 4 + FN_ROWS_MAX * FN_ROW_H + 8 + 4
                   <= OU_FOOT,
               "the FUNCTION list and its shadow end above the alert band");
_Static_assert(WHY_Y + 2 * OU_LINE + 20 <= OU_FOOT,
               "the reason's third line ends above the alert band");

/** @brief The entry's state, one instance per image. */
typedef struct {
    int       port;         /**< the entry shown, or -1 for a protocol    */
    bool      fn_open;      /**< the FUNCTION list is open                */
    int       fn_hit;       /**< pressed: -1 none, 0 the face, 1 + row    */
    int       fn_id;        /**< the touch id of that press               */
    ui_tabs_t tester;       /**< SERVO TESTER: OUTPUTS | PORT n           */
    ui_tabs_t pwm;          /**< PORT PWM: ON | OFF                       */
    char      tester_out[16];    /**< J2 or OUTPUTS, its first tab */
    char      tester_port[16];   /**< J1-1 or PORT n, its second */
    bool      board;        /**< laid out for the board view              */
    uint32_t  sig;          /**< what the column last showed              */
    uint32_t  view_rev;     /**< port_view_revision() last drawn          */
    uint32_t  rev;          /**< bumped by every change it draws          */
    /** @brief The label of the channel that watches each port, "" for none */
    char      watch[LINK_PG_PORTS_MAX][WATCH_LEN];
} entry_state_t;

/** @brief The entry's one instance. */
static entry_state_t p = { .port = -1 };

void outputs_port_touched(void)
{
    ++p.rev;
}

uint32_t outputs_port_revision(void) { return p.rev; }

void outputs_screen_set_port_watch(uint8_t port, const char *label)
{
    if (port >= LINK_PG_PORTS_MAX) {
        return;
    }
    char next[WATCH_LEN];
    snprintf(next, sizeof(next), "%s", (label != NULL) ? label : "");
    if (strcmp(next, p.watch[port]) != 0) {
        memcpy(p.watch[port], next, sizeof(next));
        outputs_port_touched();
    }
}

/**
 * @brief Gives a segment row's rectangle.
 * @param label_y the top of the label over the row
 * @return the box, body pixels
 */
static gfx_rect_t seg_row(int label_y)
{
    return p.board ? gfx_rect_make(OB_COL_X, label_y + SEG_DY, OB_COL_W, SEG_H)
                   : gfx_rect_make(COL_X + 3, label_y + SEG_DY, COL_W - 6,
                                   SEG_H);
}

/**
 * @brief Gives the PIN button's rectangle.
 * @return the box, body pixels
 */
static gfx_rect_t pin_rect(void)
{
    return gfx_rect_make(COL_X, PIN_Y, COL_W, PIN_H);
}

/**
 * @brief FUNCTION's face in the view in force.
 * @return its rectangle
 */
static gfx_rect_t fn_face(void)
{
    return p.board ? gfx_rect_make(OB_FN_X, OB_FN_Y, OB_FN_W, UI_TAP_MIN)
                   : seg_row(FN_Y);
}

/**
 * @brief The functions the list offers: SERVO PWM and NONE, and the DShot rates
 * from an IOmcu of 4.28.
 * @return how many
 */
static int fn_rows(void)
{
    return port_view_get()->has_dshot ? (int)LINK_PG_FN_COUNT
                                      : (int)LINK_PG_FN_COUNT_V426;
}

/**
 * @brief Gives the open FUNCTION list's rectangle.
 * @return the box, body pixels
 */
static gfx_rect_t fn_list(void)
{
    const gfx_rect_t f = fn_face();
    return gfx_rect_make(p.board ? OB_COL_X : COL_X, f.y + f.h + 4,
                         p.board ? OB_LIST_W : COL_W, fn_rows() * FN_ROW_H + 8);
}

/**
 * @brief Gives the rectangle of row @p i of the FUNCTION list.
 * @param i the row, from 0
 * @return the box, body pixels
 */
static gfx_rect_t fn_row(int i)
{
    const gfx_rect_t l = fn_list();
    return gfx_rect_make(l.x + 4, l.y + 4 + i * FN_ROW_H, l.w - 8, FN_ROW_H);
}

_Static_assert(LINK_PG_FN_COUNT <= FN_ROWS_MAX,
               "the FUNCTION list holds every function");

/** @brief Shuts the FUNCTION list. */
static void fn_close(void)
{
    p.fn_open = false;
    p.fn_hit  = -1;
}

/** @brief Lays the two segment rows out for the view in force. */
static void lay_out_tabs(void)
{
    static const ui_text_id_t pwm[] = { TX_ON, TX_OFF };
    ui_tabs_init_text(&p.pwm, pwm, 2,
                      seg_row(p.board ? OB_PWM_Y : PWM_Y));
    static const ui_text_id_t tester[] = { TX_OUT_TESTER_OUTPUTS,
                                           TX_OUT_TESTER_OUTPUTS };
    ui_tabs_init_text(&p.tester, tester, 2,
                      seg_row(p.board ? OB_TESTER_Y : TESTER_Y));
    /* J2 or OUTPUTS, and the port of the entry shown: J1-1 or PORT n. */
    p.tester_out[0] = '\0';
    p.tester.text[0]  = -1;
    p.tester.label[0] = p.tester_out;
    p.tester_port[0] = '\0';
    p.tester.text[1]  = -1;
    p.tester.label[1] = p.tester_port;
}

/** @brief The entry's state laid out for the grid and dropped: none shown. */
void outputs_port_reset(void)
{
    p.port = -1;
    p.board = false;
    fn_close();
    lay_out_tabs();
    outputs_port_touched();
}

void outputs_port_set_view(bool board)
{
    if (board != p.board) {
        p.board = board;
        fn_close();
        lay_out_tabs();
        outputs_port_touched();
    }
}

void outputs_port_cancel(void)
{
    fn_close();
    ui_tabs_cancel(&p.tester);
    ui_tabs_cancel(&p.pwm);
    outputs_port_touched();
}

void outputs_port_hide(void)
{
    p.port = -1;
    outputs_port_cancel();
}

/* A PROG PORT entry picked: the pins as the overview shows them, the
 * port's own lit, and no pin takes a tick.  OFF underneath, picked, so a
 * reading keeps it. */
void outputs_screen_select_port(uint8_t port)
{
    if (port >= outputs_screen_port_entries()) {
        return;
    }
    outputs_screen_select(0u);
    p.port = (int)port;
}

int outputs_screen_port_shown(void) { return p.port; }

void outputs_port_name(uint8_t port, char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return;
    }
    if (outputs_screen_port_entries() == 1u && ui_board_roles() == NULL) {
        snprintf(buf, cap, "%s", TR(OUT_PROG_PORT));
    } else {
        port_name_bench_port((unsigned)port + 1u, PORT_NAME_NO_PIN, PORT_NAME_PORT,
                       buf, cap);
    }
}

/* ------------------------------------------------------------- the rules */

/**
 * @brief Gives the SERVO TARGET setting.
 * @return 0 for OUTPUTS, else the port's number from 1
 */
static int target(void) { return settings_get_int(SET_SERVO_TARGET); }

/**
 * @brief A board that solders its pins (the rbmod carrier): each port is on
 *        its own pin, so PIN and FUNCTION are shown and not offered.  The
 *        tester's rows are drawn from protocol 4.36 (carrier_tester()).
 * @return true on a board with soldered roles
 */
static bool soldered(void) { return ui_board_roles() != NULL; }

/**
 * @brief The carrier with an IOmcu of 4.36 or later: the tester's rows are
 *        drawn, and a port is chosen through prog_choice_pick(), which
 *        asks the port's FUNC itself.
 * @return true when the carrier offers the choice
 */
static bool carrier_tester(void) { return soldered() && prog_choice_offered(); }

/**
 * @brief Whether the entry's port is known.
 * @return true once the IOmcu has reported it
 */
static bool known(void) { return port_view_has((uint8_t)p.port); }

/**
 * @brief Whether a programmer holds the target or the port PWM setting.
 * @return true while one does
 */
static bool held(void)
{
    return settings_held(SET_SERVO_TARGET)
           || settings_held(SET_SERVO_PORT_PWM);
}

/**
 * @brief The port's function is the servo pulse, or not known yet: an IOmcu
 * older than 4.26 runs every port's pin as SERVO PWM, and the tester's
 * rows take their settings before the ports are read, as they did before
 * there was a function.
 * @return true for either
 */
static bool fn_pwm(void)
{
    return port_view_pwm((uint8_t)p.port);
}

/**
 * @brief Whether FUNCTION takes no press: before the ports are read, on an
 *        IOmcu without FUNC, while the programmer holds a port, the bench is
 *        ARMED or a test or sweep runs, and while the tester drives this port.
 *        A board with soldered pins never offers it.
 * @return true while it is locked
 */
static bool fn_locked(void)
{
    return soldered() || !known() || !port_view_get()->has_func || held()
           || servo_screen_tester_target_locked()
           || target() == p.port + 1;
}

/**
 * @brief Whether SERVO TESTER takes no press: the SERVO screen's rules, and
 *        PORT n only on a SERVO PWM port.
 * @return true while it is locked
 */
static bool tester_locked(void)
{
    if (carrier_tester()) {
        return prog_choice_locked()
               || prog_choice_refusal((uint8_t)(p.port + 1), NULL, 0u);
    }
    return servo_screen_tester_target_locked()
           || (!fn_pwm() && target() != p.port + 1);
}

/**
 * @brief Whether PORT PWM takes no press: it is the target port's, so only
 *        that port's entry has it.
 * @return true while it is locked
 */
static bool pwm_locked(void)
{
    return servo_screen_port_pwm_locked() || target() != p.port + 1;
}

/**
 * @brief The segments follow the view and the settings, whoever set them.
 */
static void sync_tabs(void)
{
    port_name_outputs_short(p.tester_out, sizeof(p.tester_out));
    port_name_bench_port((unsigned)p.port + 1u, PORT_NAME_NO_PIN, PORT_NAME_SHORT,
                   p.tester_port, sizeof(p.tester_port));
    p.tester.selected = (target() == 0)            ? 0
                        : (target() == p.port + 1) ? 1 : -1;
    p.pwm.selected = settings_get_bool(SET_SERVO_PORT_PWM) ? 0 : 1;
}

/**
 * @brief The line that names the port the tester drives.
 * @param buf takes it
 * @param cap its size
 */
static void tester_on(char *buf, size_t cap)
{
    char name[24] = "";
    port_ref_t r;
    if (port_ref_from_target(target(), &r)) {
        (void)port_ref_compact(&r, name, sizeof(name));
    }
    snprintf(buf, cap, TR(OUT_PORT_TESTER_ON), name);
}

/**
 * @brief The carrier's line under the tester's rows: who holds the port, the
 *        lock, a slice an output holds, PORT PWM ON waiting for the PROG 5V
 *        that ARM on SERVO switches on, the port the tester drives, or why
 *        PORT PWM is locked.
 * @param buf takes the line, empty for none
 * @param cap its size
 */
static void carrier_reason(char *buf, size_t cap)
{
    const uint8_t port = (uint8_t)(p.port + 1);
    if (prog_reg_esc_holds()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_HELD_ESC));
    } else if (hitec_panel_holds_port()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_HELD_HITEC));
    } else if (prog_choice_lock_line(buf, cap)
               || prog_choice_refusal(port, buf, cap)) {
        /* The lock's line, or the output on the port's slice by name. */
    } else if (target() == port && prog_choice_needs_5v()
               && settings_get_bool(SET_SERVO_PORT_PWM)) {
        /* The box is on SUPPLY, not here, and leaving SUPPLY switches off
         * what it switched on: ARM on SERVO is the switch named. */
        snprintf(buf, cap, "%s", TR(PC_PWM_WAITS_5V));
    } else if (target() > 0 && target() != port) {
        tester_on(buf, cap);
    } else if (pwm_locked()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_PWM_NEEDS));
    }
}

bool outputs_screen_port_reason(char *buf, size_t cap)
{
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (p.port < 0) {
        return false;
    }
    if (held()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_HELD));
        return true;
    }
    if (port_view_ask_line((uint8_t)p.port, buf, cap)) {
        return true;
    }
    if (!known()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_NOT_READ));
    } else if (soldered() && !carrier_tester()) {
        snprintf(buf, cap, "%s", prog_choice_rbmod()
                                     ? TR(OUT_PORT_SOLDERED_RBMOD)
                                     : TR(OUT_PORT_SOLDERED));
    } else if (carrier_tester()) {
        carrier_reason(buf, cap);
    } else if (prog_reg_esc_holds()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_HELD_ESC));
    } else if (hitec_panel_holds_port()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_HELD_HITEC));
    } else if (servo_screen_tester_target_locked()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_LOCKED));
    } else if (target() > 0
               && (target() != p.port + 1
                   || (fn_pwm() && port_view_get()->has_func))) {
        /* Another port, or this one when neither reason below holds. */
        tester_on(buf, cap);
    } else if (!fn_pwm()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_TESTER_PWM));
    } else if (!port_view_get()->has_func) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_FN_OLD));
    } else if (pwm_locked()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_PWM_NEEDS));
    }
    return buf[0] != '\0';
}

/**
 * @brief What the column shows that the settings, the view or the SERVO screen
 * can change from outside: a change repaints it.
 * @return the parts as bits; 0 with no entry shown
 */
static uint32_t signature(void)
{
    if (p.port < 0) {
        return 0u;
    }
    return 1u | ((uint32_t)(target() & 7) << 1)
           | (settings_get_bool(SET_SERVO_PORT_PWM) ? 16u : 0u)
           | (prog_choice_locked() ? 32u : 0u)
           | (servo_screen_port_pwm_locked() ? 64u : 0u)
           | (held() ? 128u : 0u)
           | (fn_locked() ? 256u : 0u)
           | (soldered() ? 512u : 0u)
           | (carrier_tester() ? 1024u : 0u)
           | (prog_choice_needs_5v() ? 2048u : 0u);
}

void outputs_port_tick(void)
{
    const uint32_t sig = signature();
    const uint32_t rev = port_view_revision();
    if (sig != p.sig || rev != p.view_rev) {
        p.sig = sig;
        p.view_rev = rev;
        /* A list opened on a row that has locked since shuts. */
        if (p.fn_open && fn_locked()) {
            fn_close();
        }
        outputs_port_touched();
    }
}

/* ----------------------------------------------------------------- input */

/**
 * @brief A press on a segment: taken whether or not the row is locked, so
 *        nothing under it sees it, and acted on only while it is not.  A row
 *        that locks under a press under way drops it.
 * @param t the row
 * @param evt the event
 * @param locked true while the row takes no tap
 * @param took set when the event was the row's, else cleared
 * @return the segment tapped, from 0; -1 for none
 */
static int seg_event(ui_tabs_t *t, const touch_event_t *evt, bool locked,
                     bool *took)
{
    *took = false;
    if (evt->type == TOUCH_EVENT_DOWN) {
        bool on = false;
        for (int i = 0; i < t->count; ++i) {
            on = on || gfx_rect_contains(t->rect[i], evt->point.x,
                                         evt->point.y);
        }
        if (!on) {
            return -1;
        }
        if (!locked && t->pressed < 0) {
            (void)ui_tabs_event(t, evt);
        }
        *took = true;
        outputs_port_touched();
        return -1;
    }
    if (t->pressed < 0 || evt->point.id != t->press_id) {
        return -1;
    }
    *took = true;
    outputs_port_touched();
    if (locked) {
        ui_tabs_cancel(t);
        return -1;
    }
    const int was = t->selected;
    /* A tab already selected is tapped as well: none may be selected. */
    t->selected = -1;
    const bool tapped = ui_tabs_event(t, evt);
    const int i = t->selected;
    t->selected = was;
    return tapped ? i : -1;
}

/**
 * @brief FUNCTION: a tap on the face opens the list, a tap on an entry asks for
 * that function and shuts it, and a press anywhere else while it is open
 * shuts it and is taken, so nothing under the list sees it.
 * @param evt the event
 * @return true when it was FUNCTION's
 */
static bool fn_event(const touch_event_t *evt)
{
    const int16_t x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (p.fn_open) {
            p.fn_hit = -1;
            for (int i = 0; i < fn_rows(); ++i) {
                if (gfx_rect_contains(fn_row(i), x, y)) {
                    p.fn_hit = 1 + i;
                }
            }
            if (p.fn_hit < 0 && !gfx_rect_contains(fn_face(), x, y)) {
                fn_close();
            } else if (p.fn_hit < 0) {
                p.fn_hit = 0;
            }
            p.fn_id = evt->point.id;
            outputs_port_touched();
            return true;
        }
        if (!gfx_rect_contains(fn_face(), x, y)) {
            return false;
        }
        if (!fn_locked()) {
            p.fn_hit = 0;
            p.fn_id  = evt->point.id;
        }
        outputs_port_touched();
        return true;
    }
    if (p.fn_hit < 0 || evt->point.id != p.fn_id) {
        return false;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    const int hit = p.fn_hit;
    p.fn_hit = -1;
    outputs_port_touched();
    if (!touch_event_is_tap_up(evt) || fn_locked()) {
        if (fn_locked()) {
            fn_close();
        }
        return true;
    }
    if (hit == 0 && gfx_rect_contains(fn_face(), x, y)) {
        p.fn_open = !p.fn_open;
    } else if (hit > 0 && gfx_rect_contains(fn_row(hit - 1), x, y)) {
        const uint8_t fn = (uint8_t)(hit - 1);
        if (fn != port_view_func((uint8_t)p.port)) {
            (void)port_view_ask((uint8_t)p.port, PROG_LINK_ASK_FUNC, fn);
        }
        fn_close();
    }
    return true;
}

/**
 * @brief Whether @p evt is a press on PORT PWM OFF with the pulse on and
 *        the segment free: the press that ends the port's pulse.
 * @param evt the touch event
 * @return true for that press
 */
static bool pwm_off_press(const touch_event_t *evt)
{
    return evt->type == TOUCH_EVENT_DOWN && !pwm_locked()
           && settings_get_bool(SET_SERVO_PORT_PWM)
           && gfx_rect_contains(p.pwm.rect[1], evt->point.x, evt->point.y);
}

bool outputs_port_stop_press(const touch_event_t *evt)
{
    if (evt == NULL || p.port < 0 || p.fn_open
        || (soldered() && !carrier_tester())) {
        return false;
    }
    sync_tabs();
    return pwm_off_press(evt);
}

bool outputs_port_event(const touch_event_t *evt)
{
    if (evt == NULL || p.port < 0) {
        return false;
    }
    sync_tabs();
    if (fn_event(evt)) {
        return true;
    }
    if (soldered() && !carrier_tester()) {
        return false;            /* no tester rows before 4.36 */
    }
    bool took;
    int i = seg_event(&p.tester, evt, tester_locked(), &took);
    if (took) {
        if (i >= 0 && i != p.tester.selected) {
            if (carrier_tester()) {
                /* The FUNC follows the choice (prog_choice_tick()). */
                (void)prog_choice_pick((i == 0) ? 0u : (uint8_t)(p.port + 1));
            } else {
                settings_set(SET_SERVO_TARGET,
                             (i == 0) ? 0.0f : (float)(p.port + 1));
                settings_request_save();
            }
        }
        return true;
    }
    /* PORT PWM OFF ends the port's pulse: it acts on the press, whatever
     * other fingers hold, so a finger that slides off the segment or a
     * touch that is lost has switched off.  A press another contact holds
     * on the row ends here: its release on ON would switch the pulse on
     * again with no new gesture.  The segment then takes this press below;
     * its release finds OFF selected and sets nothing. */
    if (pwm_off_press(evt)) {
        settings_set(SET_SERVO_PORT_PWM, 0.0f);
        settings_request_save();
        ui_tabs_cancel(&p.pwm);
        sync_tabs();
        outputs_port_touched();
    }
    i = seg_event(&p.pwm, evt, pwm_locked(), &took);
    if (took) {
        /* On the carrier ON is taken with the PROG 5V box off: the pulse
         * waits for the box (prog_choice_want_pwm()), and the line under
         * the rows says so.  The box is not on this screen. */
        if (i >= 0 && i != p.pwm.selected) {
            settings_set(SET_SERVO_PORT_PWM, (i == 0) ? 1.0f : 0.0f);
            settings_request_save();
        }
        return true;
    }
    return false;
}

/* --------------------------------------------------------------- drawing */

/**
 * @brief The PIN button's label: the pin, the pin refused, none, or not
 *   known.
 * @param buf takes the text
 * @param cap the size of @p buf, bytes
 */
static void pin_label(char *buf, size_t cap)
{
    const port_view_t *v = port_view_get();
    const uint8_t port = (uint8_t)p.port;
    if (!known()) {
        snprintf(buf, cap, "%s", TR(OUT_PORT_NO_PIN));
    } else if (v->pin[port] == PORT_VIEW_NO_PIN) {
        /* Only the board's keys set one. */
        snprintf(buf, cap, "%s",
                 p.board ? TR(OUT_PORT_PIN_SET) : TR(OUT_PORT_NO_PIN));
    } else if ((v->refused & (1u << port)) != 0u) {
        snprintf(buf, cap, TR(OUT_PORT_PIN_REFUSED), (unsigned)v->pin[port]);
    } else if (soldered()) {
        char role[8];
        if (port_name_place(ui_board(), (uint8_t)v->pin[port], role,
                            sizeof(role))) {
            snprintf(buf, cap, TR(OUT_PORT_PIN_ROLE), role,
                     (unsigned)v->pin[port]);
        } else {
            snprintf(buf, cap, TR(OUT_PORT_PIN), (unsigned)v->pin[port]);
        }
    } else {
        snprintf(buf, cap, TR(OUT_PORT_PIN), (unsigned)v->pin[port]);
    }
}

/*
 * The column: the PIN button, FUNCTION, WATCHED BY, SERVO TESTER and PORT
 * PWM, the segments drawn locked under their rules, and the reason under
 * them.  No last write: the entry writes no binding.
 */
void outputs_port_draw(gfx_canvas_t *c, gfx_rect_t dd, bool pressed,
                       bool open)
{
    if (c == NULL || p.port < 0) {
        return;
    }
    char buf[96];
    gfx_text(c, COL_X, COL_Y, TR(OUT_PROTOCOL), OU_FONT_LABEL, UI_TEXT_FAINT,
             1);
    outputs_port_name((uint8_t)p.port, buf, sizeof(buf));
    ui_choice_face(c, dd, buf, pressed, open);
    sync_tabs();

    pin_label(buf, sizeof(buf));
    ui_button_font(c, pin_rect(), buf, UI_PANEL_HI, false, false,
                   OU_FONT_LABEL);

    gfx_text(c, COL_X, FN_Y, TR(OUT_PORT_FUNCTION), OU_FONT_LABEL,
             UI_TEXT_FAINT, 1);
    const uint8_t fn = port_view_func((uint8_t)p.port);
    const char *fn_name =
        (soldered() && fn != (uint8_t)LINK_PG_FN_SERVO_PWM)
            ? TR(OUT_PORT_FN_PROG)
            : known() ? port_view_fn_name(fn) : "?";
    if (fn_locked()) {
        ui_choice_face_locked(c, fn_face(), fn_name);
    } else {
        ui_choice_face(c, fn_face(), fn_name, p.fn_hit == 0, p.fn_open);
    }

    if (p.watch[p.port][0] != '\0') {
        snprintf(buf, sizeof(buf), TR(OUT_PORT_WATCHED), p.watch[p.port]);
    } else {
        snprintf(buf, sizeof(buf), "%s", TR(OUT_PORT_WATCH_NONE));
    }
    /* In the label face where it fits the column, else in 8 x 16: "VON
     * KEINEM STROMKANAL ÜBERWACHT" is 31 cells. */
    const gfx_font_t *wf = (gfx_text_width(OU_FONT_LABEL, buf, 1) <= COL_W)
                               ? OU_FONT_LABEL : OU_FONT_FINE;
    gfx_text(c, COL_X, WATCH_Y + ((wf == OU_FONT_LABEL) ? 0 : 2), buf, wf,
             UI_TEXT_DIM, 1);

    if (!soldered() || carrier_tester()) {
        gfx_text(c, COL_X, TESTER_Y, TR(OUT_PORT_TESTER), OU_FONT_LABEL,
                 UI_TEXT_FAINT, 1);
        ui_tabs_render_locked(&p.tester, c, tester_locked());
        gfx_text(c, COL_X, PWM_Y, TR(OUT_PORT_PWM), OU_FONT_LABEL,
                 UI_TEXT_FAINT, 1);
        ui_tabs_render_locked(&p.pwm, c, pwm_locked());
    }
    if (outputs_screen_port_reason(buf, sizeof(buf))) {
        /* Three lines where it needs them: "GESPERRT: DER
         * SERVO-PROGRAMMIERER BELEGT DEN PORT" breaks into three of 30
         * cells. */
        (void)outputs_wrap(c, gfx_rect_make(COL_X, WHY_Y, COL_W, 20),
                           OU_LINE, buf, 3, OU_FONT_LABEL, UI_WARN, false);
    }
    /* Last: the open list lies over the rows under the face. */
    outputs_port_draw_list(c);
}

void outputs_port_draw_list(gfx_canvas_t *c)
{
    if (c == NULL || p.port < 0 || !p.fn_open || fn_locked()) {
        return;
    }
    const uint8_t fn = port_view_func((uint8_t)p.port);
    ui_choice_list(c, fn_list());
    for (int i = 0; i < fn_rows(); ++i) {
        ui_choice_row(c, fn_row(i), port_view_fn_name((uint8_t)i),
                      (uint8_t)i == fn, p.fn_hit == 1 + i);
    }
}

/**
 * @brief The cells of the longest word in @p text.
 * @param text the text
 * @return its length in cells
 */
static int longest_word(const char *text)
{
    int most = 0;
    for (const char *at = text; *at != '\0';) {
        const char *end = strchr(at, ' ');
        const size_t len = (end != NULL) ? (size_t)(end - at) : strlen(at);
        char word[64];
        snprintf(word, sizeof(word), "%.*s", (int)len, at);
        const int cells = (int)gfx_text_cells(word);
        most = (cells > most) ? cells : most;
        at += len;
        while (*at == ' ') {
            ++at;
        }
    }
    return most;
}

/**
 * @brief The amber line under the rows: up to four lines of the label face,
 *        or five of 8 x 16 where a word is wider than the column in the
 *        label face or four lines do not hold it.
 * @param c canvas drawn on
 * @param why the line
 */
static void draw_why(gfx_canvas_t *c, const char *why)
{
    const gfx_rect_t box = gfx_rect_make(OB_COL_X, OB_WHY_Y, OB_COL_W, 20);
    const bool label = longest_word(why) <= OB_COL_W / OU_CELL
                       && outputs_wrap(NULL, box, OU_LINE, why, 9,
                                       OU_FONT_LABEL, UI_WARN, false) <= 4;
    if (label) {
        (void)outputs_wrap(c, box, OU_LINE, why, 4, OU_FONT_LABEL, UI_WARN,
                           false);
    } else {
        (void)outputs_wrap(c, box, OB_WHY_FINE, why, 5, OU_FONT_FINE, UI_WARN,
                           false);
    }
}

void outputs_port_draw_board(gfx_canvas_t *c, const char *why)
{
    if (c == NULL || p.port < 0) {
        return;
    }
    char buf[96];
    sync_tabs();

    gfx_text(c, OB_COL_X, OB_FN_Y + (UI_TAP_MIN - 20) / 2,
             TR(OUT_PORT_FUNCTION), OU_FONT_LABEL, UI_TEXT_FAINT, 1);
    const uint8_t fn = port_view_func((uint8_t)p.port);
    const char *fn_name = known() ? port_view_fn_name(fn) : "?";
    if (fn_locked()) {
        ui_choice_face_locked(c, fn_face(), fn_name);
    } else {
        ui_choice_face(c, fn_face(), fn_name, p.fn_hit == 0, p.fn_open);
    }

    /* The pin this entry drives, and where it is on the board; amber while
     * it drives none. */
    const port_view_t *v = port_view_get();
    const bool holds_pin = known() && v->pin[p.port] != PORT_VIEW_NO_PIN
                           && (v->refused & (1u << p.port)) == 0u;
    pin_label(buf, sizeof(buf));
    const int pin_lines = outputs_wrap(
        c, gfx_rect_make(OB_COL_X, OB_PIN_Y, OB_COL_W, 24), OB_PIN_PITCH, buf,
        2, UI_FONT_BODY, holds_pin ? UI_ACCENT : UI_WARN, false);
    const uint16_t board = outputs_screen_binding()->board;
    const uint8_t gpio = v->pin[p.port];
    const uint8_t index = outbind_index_of(board, gpio);
    if (pin_lines == 1 && known() && gpio != PORT_VIEW_NO_PIN
        && index < outbind_pin_count(board)) {
        snprintf(buf, sizeof(buf), "%s %u", TR(PK_PAD),
                 (unsigned)outbind_pins(board)[index].pad);
        gfx_text(c, OB_COL_X, OB_PIN_Y + OB_PIN_PITCH, buf, OU_FONT_LABEL,
                 UI_TEXT_FAINT, 1);
    }

    if (p.watch[p.port][0] != '\0') {
        snprintf(buf, sizeof(buf), TR(OUT_PORT_WATCHED), p.watch[p.port]);
    } else {
        snprintf(buf, sizeof(buf), "%s", TR(OUT_PORT_WATCH_NONE));
    }
    (void)outputs_wrap(c, gfx_rect_make(OB_COL_X, OB_WATCH_Y, OB_COL_W, 20),
                       OU_LINE, buf, 3, OU_FONT_LABEL, UI_TEXT_DIM, false);

    gfx_text(c, OB_COL_X, OB_TESTER_Y, TR(OUT_PORT_TESTER), OU_FONT_LABEL,
             UI_TEXT_FAINT, 1);
    ui_tabs_render_locked(&p.tester, c, tester_locked());
    gfx_text(c, OB_COL_X, OB_PWM_Y, TR(OUT_PORT_PWM), OU_FONT_LABEL,
             UI_TEXT_FAINT, 1);
    ui_tabs_render_locked(&p.pwm, c, pwm_locked());

    if (why != NULL && why[0] != '\0') {
        draw_why(c, why);
    }
}

bool outputs_port_rects(outputs_port_rects_t *out)
{
    if (out == NULL || p.port < 0) {
        return false;
    }
    out->pin = p.board ? gfx_rect_make(OB_COL_X, OB_PIN_Y, OB_COL_W,
                                       OB_WATCH_Y - OB_PIN_Y - 4)
                       : pin_rect();
    out->fn = fn_face();
    /* The grid view of a soldered board draws the tester's rows only for a
     * carrier whose port the tester can take (outputs_port_draw()). */
    const bool rows = p.board || !soldered() || carrier_tester();
    out->tester = rows ? seg_row(p.board ? OB_TESTER_Y : TESTER_Y)
                       : gfx_rect_make(0, 0, 0, 0);
    out->pwm = rows ? seg_row(p.board ? OB_PWM_Y : PWM_Y)
                    : gfx_rect_make(0, 0, 0, 0);
    return true;
}

bool outputs_port_fn_open(void) { return p.fn_open; }

bool outputs_port_back(void)
{
    if (!p.fn_open) {
        return false;
    }
    fn_close();
    outputs_port_touched();
    return true;
}
