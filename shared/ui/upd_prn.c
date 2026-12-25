/**
 * @file upd_prn.c
 * @brief The PRINTER FILES row of UPDATES' devices' page. See upd_prn.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "upd_prn.h"

#include <stdio.h>
#include <string.h>

#include "fw_version.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "upd_screen.h"

/** @brief The row's face: the device rows'. */
#define PRN_FONT (&gfx_font_10x20)

_Static_assert(UPD_PRN_Y + UPD_DEV_BTN_H + 16 <= UPD_DEVP_NOTE_Y,
               "the row ends 16px over the page's note");

/** @brief The row's state. */
typedef struct {
    upd_prn_view_t v;     /**< what the row shows */
    bool           req;   /**< the hold completed, not yet taken */
    bool           have;  /**< a press is on the hold */
    uint8_t        id;    /**< its contact */
    bool           live;  /**< it began on a live hold */
    ui_hold_t      hold;  /**< the 2s hold */
} prn_row_t;

/** @brief The row. */
static prn_row_t s;

/**
 * @brief Whether a fetch runs.
 * @return true while the bundle downloads or is checked
 */
static bool running(void)
{
    return s.v.phase == UPD_PRN_FETCH || s.v.phase == UPD_PRN_CHECK;
}

bool upd_prn_live(void)
{
    return !running() && !s.v.other && !s.v.no_wifi;
}

void upd_prn_set(const upd_prn_view_t *v)
{
    /* As upd_dev_set(): padding costs a repaint at most. */
    /* NOLINTNEXTLINE(bugprone-suspicious-memory-comparison) */
    if (v == NULL || memcmp(v, &s.v, sizeof(s.v)) == 0) {
        return;
    }
    s.v = *v;
    if (!upd_prn_live() && s.have && s.live) {
        (void)ui_hold_left(&s.hold);
        s.have = false;
    }
    upd_screen_invalidate();
}

const upd_prn_view_t *upd_prn_view(void) { return &s.v; }

bool upd_prn_take(void)
{
    const bool was = s.req;
    s.req = false;
    return was;
}

const char *upd_prn_reason(void)
{
    if (running()) {
        return TR(UPD_PRN_WHY_RUNNING);
    }
    if (s.v.no_wifi) {
        return TR(UPD_PRN_WHY_NO_WIFI);
    }
    if (s.v.other) {
        return TR(UPD_PRN_WHY_BUSY);
    }
    return NULL;
}

const char *upd_prn_refusal(const upd_prn_ask_t *a)
{
    if (a->running) {
        return TR(UPD_PRN_WHY_RUNNING);
    }
    if (!a->wifi) {
        return TR(UPD_PRN_WHY_NO_WIFI);
    }
    if (a->other) {
        return TR(UPD_PRN_WHY_BUSY);
    }
    if (!a->card) {
        return TR(UPD_PRN_NO_CARD);
    }
    return a->name ? NULL : TR(UPD_PRN_NO_NAME);
}

bool upd_prn_line(char *out, size_t n)
{
    char rel[FW_VERSION_TEXT_MAX];
    (void)fw_version_format(s.v.rel, rel, sizeof(rel));
    switch (s.v.phase) {
    case UPD_PRN_DONE:
        snprintf(out, n, TR(UPD_PRN_DONE), rel, (unsigned)s.v.written,
                 (unsigned)s.v.kept, (unsigned)s.v.failed);
        return s.v.failed > 0u;
    case UPD_PRN_FAILED:
        snprintf(out, n, TR(UPD_PRN_FAILED), s.v.code, s.v.why);
        return true;
    case UPD_PRN_IDLE:
    case UPD_PRN_FETCH:
    case UPD_PRN_CHECK:
    default:
        snprintf(out, n, TR(UPD_PRN_LINE), rel);
        return false;
    }
}

void upd_prn_label(char *out, size_t n)
{
    if (s.v.phase == UPD_PRN_FETCH) {
        snprintf(out, n, TR(UPD_FETCH_NET),
                 s.v.percent > 100u ? 100u : (unsigned)s.v.percent);
    } else if (s.v.phase == UPD_PRN_CHECK) {
        snprintf(out, n, "%s", TR(UPD_PRN_CHECKING));
    } else {
        snprintf(out, n, "%s", TR(UPD_PRN_HOLD));
    }
}

gfx_rect_t upd_prn_rect(void)
{
    return gfx_rect_make(UPD_DEVP_HOLD_X, UPD_PRN_Y, UPD_DEVP_HOLD_W,
                         UPD_DEV_BTN_H);
}

bool upd_prn_pressed(void) { return s.have; }

bool upd_prn_event(const touch_event_t *evt, bool other)
{
    if (evt == NULL) {
        return false;
    }
    const int x = evt->point.x, y = evt->point.y;
    const gfx_rect_t rect = upd_prn_rect();
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (other || s.have || !gfx_rect_contains(rect, x, y)) {
            return false;
        }
        s.have = true;
        s.id = evt->point.id;
        s.live = upd_prn_live();
        if (s.live) {
            ui_hold_begin(&s.hold, TX_HOLD_HINT_PRN_FETCH);
        }
        upd_screen_invalidate();
        return true;
    }
    if (!s.have || evt->point.id != s.id) {
        return false;
    }
    if (evt->type == TOUCH_EVENT_MOVE) {
        /* Sliding off abandons it, as on every held control. */
        if (!gfx_rect_contains(rect, x, y)) {
            if (s.live) {
                (void)ui_hold_leave(&s.hold);
            }
            s.have = false;
            upd_screen_invalidate();
        }
        return true;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return true;
    }
    s.have = false;
    upd_screen_invalidate();
    if (s.live) {
        /* The hold acts when it completes; the release only ends it. */
        (void)ui_hold_end(&s.hold, evt, rect);
        return true;
    }
    if (touch_event_is_tap_up(evt) && gfx_rect_contains(rect, x, y)) {
        ui_router_set_notice(upd_prn_reason());
    }
    return true;
}

bool upd_prn_tick(float dt_s)
{
    const bool moving = s.hold.down || s.hold.flash_ms > 0;
    ui_hold_flash_step(&s.hold, dt_s);
    if (s.have && s.live && upd_prn_live() && ui_hold_tick(&s.hold, dt_s)) {
        s.req = true;
        ui_hold_reached(&s.hold);
    }
    return moving;
}

bool upd_prn_flashing(void) { return s.hold.flash_ms > 0; }

void upd_prn_drop(void)
{
    if (s.have && s.live) {
        (void)ui_hold_left(&s.hold);
    }
    s.have = false;
    ui_hold_reset(&s.hold);
}

void upd_prn_render(gfx_canvas_t *c)
{
    char line[128];
    const int h = gfx_text_height(PRN_FONT, 1);
    gfx_text_in(c, gfx_rect_make(UPD_DEVP_TEXT_X, UPD_PRN_Y, UPD_DEVP_TEXT_W,
                                 h),
                TR(UPD_PRN_HEAD), PRN_FONT, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);
    const bool warn = upd_prn_line(line, sizeof(line));
    gfx_text_in(c, gfx_rect_make(UPD_DEVP_TEXT_X, UPD_PRN_Y + UPD_DEVP_LINE_DY,
                                 UPD_DEVP_TEXT_W, h),
                line, PRN_FONT, warn ? UI_WARN : UI_TEXT, 1, GFX_ALIGN_LEFT);
    upd_prn_label(line, sizeof(line));
    const bool live = upd_prn_live();
    const gfx_color_t fill = live ? ui_hold_button_fill(UI_PANEL_HI, UI_OK,
                                                        &s.hold)
                                  : UI_PANEL_HI;
    /* A running fetch's label reads bright: it says what runs. */
    ui_button_font(c, upd_prn_rect(), line, fill, false, live || running(),
                   PRN_FONT);
}
