/**
 * @file
 * @brief SETUP > UPDATES' C6 RADIO row. See upd_c6.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "upd_c6.h"
#include "upd_c6_test.h"

#include <stdio.h>
#include <string.h>

#include "supply_refusal.h"
#include "ui_footer.h"
#include "ui_layout.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_screen.h"

/** @brief The row's face: UPDATES' buttons and the IOmcu section's. */
#define C6_FONT (&gfx_font_10x20)
/** @brief The two lines' face while Bluetooth is off: 2 x 16px between
 *         the versions' line and the hold. */
#define C6_FONT_BT (&gfx_font_8x16)
_Static_assert(UPD_C6_LINE_Y + 2 * 16 <= UPD_C6_BTN_Y,
               "the versions and Bluetooth's reason end over the hold");

_Static_assert(UPD_C6_BTN_H >= UI_TAP_MIN, "the C6 hold is a finger tall");
_Static_assert(UPD_C6_LINE_Y + 20 + 8 <= UPD_C6_BTN_Y,
               "the versions' line ends over the hold");
_Static_assert(UPD_C6_BTN_Y + UPD_C6_BTN_H <= UI_FOOTER_FLOOR,
               "the C6 hold ends over the footer");
_Static_assert(UPD_C6_X + UPD_C6_W <= UI_PANEL_W - UI_MARGIN,
               "the C6 row keeps the margin");

/** @brief The row's one press. */
typedef struct {
    bool      have;     /**< a press is on the row */
    uint8_t   id;       /**< its contact */
    bool      live;     /**< it began on a live hold */
    ui_hold_t hold;     /**< the 2s hold */
} c6_press_t;

/** @brief The C6 RADIO row's state, one instance per image. */
typedef struct {
    upd_c6_view_t v;        /**< what the row shows */
    bool          req;      /**< the hold completed, not yet taken */
    c6_press_t    p;        /**< the row's one press */
} c6_state_t;

/** @brief The row's one instance. */
static c6_state_t c6;

/** @brief Whether the hold may run now.
 *  @return true while READY or REINSTALL */
static bool live(void)
{
    return c6.v.row == FW_C6_ROW_READY || c6.v.row == FW_C6_ROW_REINSTALL;
}

gfx_rect_t upd_c6_rect(void)
{
    return gfx_rect_make(UPD_C6_X, UPD_C6_BTN_Y, UPD_C6_W, UPD_C6_BTN_H);
}

void upd_c6_set(const upd_c6_view_t *v)
{
    /* As upd_screen_set(): padding costs a repaint at most. */
    /* NOLINTNEXTLINE(bugprone-suspicious-memory-comparison) */
    if (v == NULL || memcmp(v, &c6.v, sizeof(c6.v)) == 0) {
        return;
    }
    c6.v = *v;
    if (!live() && c6.p.have && c6.p.live) {
        (void)ui_hold_left(&c6.p.hold);
        c6.p.have = false;
    }
    upd_screen_invalidate();
}

const upd_c6_view_t *upd_c6_view(void) { return &c6.v; }

bool upd_c6_take(void)
{
    const bool was = c6.req;
    c6.req = false;
    return was;
}

void upd_c6_fire(void) { c6.req = true; }

const char *upd_c6_reason(const upd_c6_view_t *v)
{
    if (v == NULL) {
        return NULL;
    }
    switch (v->row) {
    case FW_C6_ROW_NO_IMAGE:    return TR(C6_WHY_NO_IMAGE);
    case FW_C6_ROW_BAD_IMAGE:   return TR(C6_WHY_BAD_IMAGE);
    case FW_C6_ROW_UPDATING:    return TR(C6_WHY_UPDATING);
    case FW_C6_ROW_LINK_FAILED:
        return v->no_ram ? TR(C6_WHY_NO_RAM) : TR(C6_WHY_LINK);
    case FW_C6_ROW_BLOCKED:
        switch (v->why) {
        case FW_C6_WHY_ARMED:   return TR(C6_WHY_ARMED);
        case FW_C6_WHY_SUPPLY:  return supply_refusal_gate(SUPPLY_GATE_C6);
        case FW_C6_WHY_RUN:     return TR(C6_WHY_RUN);
        case FW_C6_WHY_DRAWING: return TR(C6_WHY_DRAWING);
        case FW_C6_WHY_IOMCU:   return TR(C6_WHY_IOMCU);
        case FW_C6_WHY_INSTALL: return TR(C6_WHY_INSTALL);
        case FW_C6_WHY_RADIO:   return TR(C6_WHY_RADIO);
        case FW_C6_WHY_BLE:     return TR(C6_WHY_BLE);
        case FW_C6_WHY_DEVICE:  return TR(C6_WHY_DEVICE);
        case FW_C6_WHY_PROG:    return TR(C6_WHY_PROG);
        case FW_C6_WHY_RESTART: return TR(C6_WHY_RESTART);
        case FW_C6_WHY_ENDING:
        case FW_C6_WHY_NONE:
        default:                return TR(C6_WHY_ENDING);
        }
    case FW_C6_ROW_READY:
    case FW_C6_ROW_REINSTALL:
    default:
        return NULL;
    }
}

bool upd_c6_no_ram(void) { return c6.v.no_ram; }

bool upd_c6_holds(const upd_c6_view_t *v)
{
    return v != NULL
           && (v->row == FW_C6_ROW_UPDATING
               || (v->row == FW_C6_ROW_BLOCKED
                   && (v->why == FW_C6_WHY_ENDING
                       || v->why == FW_C6_WHY_RESTART)));
}

bool upd_refusal_line(char *out, size_t n, fw_upd_t running,
                      fw_c6_ask_t ask)
{
    if (out == NULL || n == 0u) {
        return false;
    }
    out[0] = '\0';
    const char *name = NULL;
    switch (running) {
    case FW_UPD_C6:    name = TR(UPD_RUNS_C6);    break;
    case FW_UPD_IOMCU: name = TR(UPD_RUNS_IOMCU); break;
    case FW_UPD_DIAL:  name = TR(UPD_RUNS_DIAL);  break;
    case FW_UPD_PNODE: name = TR(UPD_RUNS_PNODE); break;
    case FW_UPD_BAL:   name = TR(UPD_RUNS_BAL);   break;
    case FW_UPD_NONE:
    default:           return false;
    }
    /* Each format at its call, so tools/check_formats.py holds it. */
    switch (ask) {
    case FW_C6_ASK_SUPPLY_ON:
        (void)snprintf(out, n, TR(ALERT_SUPPLY_UPD), name);
        return true;
    case FW_C6_ASK_PROG5V_ON:
        (void)snprintf(out, n, TR(ALERT_P5_UPD), name);
        return true;
    case FW_C6_ASK_SESSION:
        (void)snprintf(out, n, TR(ALERT_PROG_UPD), name);
        return true;
    case FW_C6_ASK_ARM:
        /* A device's names no device. */
        (void)snprintf(out, n, "%s",
                       running == FW_UPD_C6      ? TR(ALERT_ARM_C6)
                       : running == FW_UPD_IOMCU ? TR(ALERT_ARM_CU)
                                                 : TR(ALERT_ARM_DEVUPD));
        return true;
    case FW_C6_ASK_OFF:
    default:
        return false;
    }
}

/**
 * @brief A version as text, or @p none's text.
 * @param out  the text
 * @param n    bytes of @p out
 * @param have whether there is a version
 * @param v    the version
 * @param none the text for none
 */
static void ver_text(char *out, size_t n, bool have, fw_version_t v,
                     const char *none)
{
    if (have) {
        snprintf(out, n, "%u.%u.%u", (unsigned)v.major, (unsigned)v.minor,
                 (unsigned)v.patch);
    } else {
        snprintf(out, n, "%s", none);
    }
}

/**
 * @brief "bN" after a version text that has one: the build.
 * @param out   the version text, extended in place
 * @param n     bytes of @p out
 * @param build the build; -1 and 0 add nothing
 */
static void build_text(char *out, size_t n, int32_t build)
{
    const size_t k = strlen(out);
    if (build > 0 && k < n) {
        snprintf(out + k, n - k, "b%ld", (long)build);
    }
}

void upd_c6_line(const upd_c6_view_t *v, char *out, size_t n)
{
    char run[32], car[32];
    ver_text(run, sizeof(run), v->known, v->running,
             v->no_ram ? TR(UPD_C6_NO_RAM) : TR(UPD_C6_NOT_REPORTED));
    if (v->known) {
        build_text(run, sizeof(run), v->build);
    }
    ver_text(car, sizeof(car), v->have_image, v->carried, TR(UPD_C6_NONE));
    if (v->have_image) {
        build_text(car, sizeof(car), FW_C6_BUILD);
    }
    snprintf(out, n, TR(UPD_C6_LINE), run, car);
}

void upd_c6_label(const upd_c6_view_t *v, char *out, size_t n)
{
    if (upd_fetch_label(&v->fetch, out, n)) {
        return;
    }
    if (v->row == FW_C6_ROW_UPDATING) {
        snprintf(out, n, TR(UPD_C6_PROGRESS),
                 v->percent > 100u ? 100u : v->percent);
    } else if (v->row == FW_C6_ROW_REINSTALL) {
        snprintf(out, n, "%s", TR(UPD_C6_REINSTALL));
    } else {
        snprintf(out, n, "%s", TR(UPD_C6_HOLD));
    }
}

bool upd_c6_pressed(void) { return c6.p.have; }

bool upd_c6_event(const touch_event_t *evt, bool other)
{
    if (evt == NULL) {
        return false;
    }
    const int x = evt->point.x, y = evt->point.y;
    const gfx_rect_t r = upd_c6_rect();
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (other || c6.p.have || !gfx_rect_contains(r, x, y)) {
            return false;
        }
        c6.p.have = true;
        c6.p.id = evt->point.id;
        c6.p.live = live();
        if (c6.p.live) {
            ui_hold_begin(&c6.p.hold, c6.v.row == FW_C6_ROW_REINSTALL
                                          ? TX_HOLD_HINT_C6_REINSTALL
                                          : TX_HOLD_HINT_C6_UPDATE);
        }
        upd_screen_invalidate();
        return true;
    }
    if (!c6.p.have || evt->point.id != c6.p.id) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /* Sliding off abandons it, as on every held control. */
        if (!gfx_rect_contains(r, x, y)) {
            if (c6.p.live) {
                (void)ui_hold_leave(&c6.p.hold);
            }
            c6.p.have = false;
            upd_screen_invalidate();
        }
        return true;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    c6.p.have = false;
    upd_screen_invalidate();
    if (c6.p.live) {
        /* The hold acts when it completes; the release only ends it. */
        (void)ui_hold_end(&c6.p.hold, evt, r);
        return true;
    }
    /* A tap on a grey hold: why, on the band. */
    if (touch_event_is_tap_up(evt) && gfx_rect_contains(r, x, y)) {
        ui_router_set_notice(upd_c6_reason(&c6.v));
    }
    return true;
}

bool upd_c6_tick(float dt_s)
{
    const bool moving = c6.p.hold.down || c6.p.hold.flash_ms > 0;
    ui_hold_flash_step(&c6.p.hold, dt_s);
    if (c6.p.have && c6.p.live && live() && ui_hold_tick(&c6.p.hold, dt_s)) {
        c6.req = true;
        ui_hold_reached(&c6.p.hold);
    }
    return moving;
}

bool upd_c6_flashing(void) { return c6.p.hold.flash_ms > 0; }

void upd_c6_drop(void)
{
    if (c6.p.have && c6.p.live) {
        (void)ui_hold_left(&c6.p.hold);
    }
    c6.p.have = false;
    ui_hold_reset(&c6.p.hold);
}

void upd_c6_render(gfx_canvas_t *c)
{
    char line[96];
    upd_c6_line(&c6.v, line, sizeof(line));
    /* Bluetooth off: two lines in the smaller face, the reason under the
     * versions, both over the hold.  A line too wide for the larger face,
     * NOT ENOUGH INTERNAL RAM in English, takes the smaller one too. */
    const gfx_font_t *f =
        (c6.v.bt_off || gfx_text_width(C6_FONT, line, 1) > UPD_C6_W)
            ? C6_FONT_BT : C6_FONT;
    const int h = gfx_text_height(f, 1);
    gfx_text_in(c, gfx_rect_make(UPD_C6_X, UPD_C6_LINE_Y, UPD_C6_W, h),
                line, f,
                (c6.v.row == FW_C6_ROW_LINK_FAILED) ? UI_WARN : UI_TEXT, 1,
                GFX_ALIGN_LEFT);
    if (c6.v.bt_off) {
        gfx_text_in(c, gfx_rect_make(UPD_C6_X, UPD_C6_LINE_Y + h, UPD_C6_W,
                                     h),
                    TR(UPD_C6_BT_OFF), f, UI_WARN, 1, GFX_ALIGN_LEFT);
    }
    upd_c6_label(&c6.v, line, sizeof(line));
    gfx_color_t fill = UI_PANEL_HI;
    if (live()) {
        fill = ui_hold_button_fill(UI_PANEL_HI, UI_OK, &c6.p.hold);
    }
    ui_button_font(c, upd_c6_rect(), line, fill, false, live(), C6_FONT);
}
