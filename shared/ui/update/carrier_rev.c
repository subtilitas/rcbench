/**
 * @file
 * @brief CARRIER, V1 or V2.  See carrier_rev.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "carrier_rev.h"
#include "carrier_rev_test.h"

#include <stdatomic.h>
#include <stddef.h>
#include <stdio.h>

#include "band_supply.h"
#include "out_bind.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_screen.h"
#include "ui_tabs.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#define SEG_X  92    /**< from the row's left edge to the segment, px */
#define SEG_W  148   /**< both tabs and the gap between them */
#define TEXT_X 260   /**< from the row's left edge to the two lines */
#define LINE_P 26    /**< the second line under the first */

/** @brief The row's state, the UI task's alone. */
static struct {
    board_rev_view_t v;        /**< the page as last fed                  */
    bool             live;     /**< the bench is not at rest              */
    bool           (*ask)(uint8_t rev); /**< who takes the choice         */
    ui_tabs_t        tabs;     /**< V1 and V2 as last drawn               */
    bool             placed;   /**< tabs holds rectangles                 */
    uint8_t          asked;    /**< the version tapped and not settled, or 0 */
    uint32_t         left;     /**< the number of the notice about the count
                                    from the left, 0 none shown yet */
} s = { .live = true };     /**< the one row, on LAYOUT             */

/** @brief carrier_rev_known(): the UI task writes it, any task reads it. */
static atomic_bool s_known;

void carrier_rev_feed(board_rev_view_t v, bool live)
{
    s.v = v;
    s.live = live;
    atomic_store(&s_known, v.told);
}

bool carrier_rev_known(void)
{
    return atomic_load(&s_known);
}

/**
 * @brief Whether the bench is at rest: nothing drives, no voltage is on, no
 *        fault stands and no STOP is latched.  The notice covers the foot of a screen, where
 *        DISARM stands, only then.
 * @return true at rest
 */
static bool at_rest(void)
{
    const ui_bench_status_t *st = ui_router_status();
    return st->faults == 0u && !st->armed && !st->stop_latched && !st->prog_moving
           && st->node == UI_NODE_NONE
           && !band_supply_on(st->supply);
}

/**
 * @brief Say on the carrier that J1 and J2 count from the left: on a panel
 *        whose settings an older image kept (SET_RBMOD_LEFT).
 *
 * Told once it stood its whole time or was tapped away.  A notice that an
 * alert, a STOP or a run ended shows again when the band is free and the
 * bench at rest, or after the next start.
 */
static void say_from_left(void)
{
    if (settings_get_int(SET_RBMOD_LEFT) != 0) {
        return;
    }
    if (ui_router_alert_was_read(s.left)) {
        settings_set(SET_RBMOD_LEFT, 1.0f);
        settings_request_save();
        return;
    }
    if (!at_rest()) {
        (void)ui_router_withdraw_alert(s.left);
        return;
    }
    if (ui_board() != (uint16_t)OUTBIND_BOARD_RBMOD
        || ui_router_current() == SCREEN_SPLASH || ui_router_alert() != NULL) {
        return;
    }
    ui_router_set_notice(TR(CREV_FROM_LEFT));
    s.left = ui_router_alert_number();
}

bool carrier_rev_follow(ui_board_changed_fn changed)
{
    const int kept = settings_get_int(SET_RBMOD_REV);
    const bool moved = ui_board_rev_step(s.v.rev, changed);
    const int now = settings_get_int(SET_RBMOD_REV);
    if (now != kept && s.asked != (uint8_t)now) {
        char line[128];
        (void)snprintf(line, sizeof(line), TR(CREV_FOLLOWED), (unsigned)now);
        ui_router_set_notice(line);
    }
    if (s.v.state == BOARD_REV_READY || s.v.state == BOARD_REV_BUSY
        || s.v.state == BOARD_REV_REFUSED) {
        s.asked = 0u;                   /* settled, one way or the other */
    }
    say_from_left();
    return moved;
}

void carrier_rev_set_ask(bool (*ask)(uint8_t rev))
{
    s.ask = ask;
}

/**
 * @brief Whether no version has been read from the IOmcu: the one shown is
 *        what the panel kept or, before link 4.61, V2.
 * @return true when no version has been read from the IOmcu
 */
static bool unread(void)
{
    return s.v.rev == 0u || s.v.state == BOARD_REV_NONE
           || s.v.state == BOARD_REV_OLD;
}

/**
 * @brief Why the row takes no tap now.
 * @return the reason, or NULL when it takes one
 */
static const char *why_locked(void)
{
    if (s.v.state == BOARD_REV_OLD) {
        return TR(CREV_WHY_OLD);
    }
    if (unread()) {
        return TR(CREV_WHY_LINK);
    }
    if (s.live) {
        return TR(CREV_WHY_LOCKED);
    }
    return (s.v.state == BOARD_REV_WAITING) ? TR(CREV_WAITING) : NULL;
}

/**
 * @brief The second line: how the last ask went, else V1's manual changes.
 * @param color takes its colour
 * @return the text, "" for none
 */
static const char *second_line(gfx_color_t *color)
{
    *color = UI_WARN;
    switch (s.v.state) {
    case BOARD_REV_WAITING:
        *color = UI_TEXT_DIM;
        return TR(CREV_WAITING);
    case BOARD_REV_BUSY:    return TR(CREV_BUSY);
    case BOARD_REV_REFUSED: return TR(CREV_REFUSED);
    case BOARD_REV_SILENT:  return TR(CREV_SILENT);
    case BOARD_REV_NONE:    return TR(CREV_UNREAD);
    case BOARD_REV_OLD:     return TR(CREV_UNREAD_OLD);
    case BOARD_REV_READY:
        break;
    }
    *color = UI_TEXT_DIM;
    return (outbind_rbmod_rev() == OUTBIND_RBMOD_V1) ? TR(CREV_REWORK) : "";
}

void carrier_rev_draw(gfx_canvas_t *c, int x, int y)
{
    static const ui_text_id_t k_ids[2] = { TX_CREV_V1, TX_CREV_V2 };
    const gfx_font_t *f = &gfx_font_10x20;
    const int press = s.placed ? s.tabs.pressed : -1;
    const uint8_t id = s.tabs.press_id;

    ui_tabs_init_text(&s.tabs, k_ids, 2,
                      (gfx_rect_t){ (int16_t)(x + SEG_X), (int16_t)y, SEG_W,
                                    CARRIER_REV_H });
    s.tabs.pressed = press;            /* a press under way stays its own */
    s.tabs.press_id = id;
    s.placed = true;
    const bool v1 = outbind_rbmod_rev() == OUTBIND_RBMOD_V1;
    s.tabs.selected = v1 ? 0 : 1;
    (void)gfx_text(c, x, y + (CARRIER_REV_H - 20) / 2, TR(CREV_LABEL), f,
                   UI_TEXT_FAINT, 1);
    ui_tabs_render_locked(&s.tabs, c, why_locked() != NULL);
    gfx_color_t color;
    const char *second = second_line(&color);
    (void)gfx_text(c, x + TEXT_X, y + 1,
                   v1 ? TR(CREV_ROWS_V1) : TR(CREV_ROWS_V2), f,
                   unread() ? UI_TEXT_DIM : UI_TEXT, 1);
    (void)gfx_text(c, x + TEXT_X, y + 1 + LINE_P, second, f, color, 1);
}

bool carrier_rev_event(const touch_event_t *evt)
{
    if (evt == NULL || !s.placed) {
        return false;
    }
    const bool mine = s.tabs.pressed >= 0 && evt->point.id == s.tabs.press_id;
    const int shown = s.tabs.selected;
    /* None selected, so a tap on either tab is told. */
    s.tabs.selected = -1;
    const bool tapped = ui_tabs_event(&s.tabs, evt);
    const int i = s.tabs.selected;
    s.tabs.selected = shown;
    if (tapped && i != shown) {
        const char *why = why_locked();
        if (why != NULL) {
            ui_action_refused(why);
        } else {
            const uint8_t rev = (i == 0) ? OUTBIND_RBMOD_V1 : OUTBIND_RBMOD_V2;
            if (s.ask != NULL && s.ask(rev)) {
                s.asked = rev;
            } else {
                ui_action_refused(TR(CREV_WHY_LINK));
            }
        }
    }
    return mine || s.tabs.pressed >= 0;
}

void carrier_rev_cancel(void)
{
    ui_tabs_cancel(&s.tabs);
    if (!s.placed) {
        s.tabs.pressed = -1;
    }
}

unsigned carrier_rev_look(void)
{
    return ((unsigned)s.v.state << 8) | ((unsigned)outbind_rbmod_rev() << 4)
           | (why_locked() != NULL ? 1u : 0u) | (unread() ? 64u : 0u)
           | ((unsigned)(s.placed ? s.tabs.pressed + 1 : 0) << 1);
}

gfx_rect_t carrier_rev_rect(uint8_t rev)
{
    return s.tabs.rect[(rev == OUTBIND_RBMOD_V1) ? 0 : 1];
}
