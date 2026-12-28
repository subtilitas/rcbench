/**
 * @file
 * @brief ESC STICK as a page set (prog_registry.h): the session's frame.
 *
 * ESC STICK as a page set (prog_registry.h): the session MOTOR & ESC opens
 * from the STICK MENU row of PROGRAM's list, full width.
 *
 * This file is the session's frame: the state the pages share (pg), the
 * controls in their places, the tap walk every control but three acts
 * through, the way back one level at a time, and the hooks the host calls.
 * The pages themselves are esc_stick_panel.c's; the layout and the walk's
 * rules are esc_stick_pages_int.h's.
 *
 * The session draws from PROG_FULL_Y down; the host draws the output strip
 * above it.  It holds no programming port, so it never holds the host's
 * way out: leaving MOTOR & ESC ends a run, switches the bench to SAFE and
 * closes the session.
 *
 * SPDX-License-Identifier: MIT
 */

#include "esc_stick_panel.h"

#include <string.h>

#include "esc_stick_pages_int.h"
#include "gfx_key.h"
#include "ui_text.h"
#include "ui_theme.h"

/* The part esc_stick_panel.c reads and writes as well. */
stick_shared_t pg;

int esc_stick_panel_stage(void) { return (int)pg.stage; }

/* ------------------------------------------------------------ the layout */

/**
 * @brief Start over: closed, nothing held, every control in its place.
 * @param area The body under the output strip; the pages' layout is fixed
 *        to it (esc_stick_pages_int.h).
 */
static void esc_stick_ps_init(gfx_rect_t area)
{
    (void)area;
    memset(&pg, 0, sizeof(pg));
    pg.stage = STAGE_CLOSED;
    pg.back      = (gfx_rect_t){ (int16_t)(PAD + 12), CRUMB_Y, BACK_W,
                                 CRUMB_H };
    pg.write_btn = ui_footer_rect(UI_FOOTER_HOLD);
    pg.page_dn   = (gfx_rect_t){ (int16_t)(W - PAD - 12 - PAGE_KEY_W), PAGE_Y,
                                 PAGE_KEY_W, UI_TAP_MIN };
    pg.page_up   = (gfx_rect_t){ (int16_t)(pg.page_dn.x - 8 - PAGE_KEY_W),
                                 PAGE_Y, PAGE_KEY_W, UI_TAP_MIN };
    for (int i = 0; i < ROWS_MAX; ++i) {
        const int y = ROW_Y0 + i * ROW_P;
        pg.row[i]  = (gfx_rect_t){ ROW_X, (int16_t)y,
                                   (int16_t)(CTRL_X - 8 - ROW_X), ROW_H };
        pg.down[i] = (gfx_rect_t){ STEP_DN_X, (int16_t)y, STEP_W, ROW_H };
        pg.up[i]   = (gfx_rect_t){ STEP_UP_X, (int16_t)y, STEP_W, ROW_H };
    }
    esc_stick_panel_reset();
}

/* ------------------------------------------------------------- the walk */

/**
 * @brief What decides which control lies under a point.  A press and its release
 * with a different answer are not a tap: the control has changed under the
 * finger.
 * @return a hash of the stage and of what the panel shows
 */
static uint32_t showing(void)
{
    const uint32_t h = gfx_key_word(GFX_KEY_SEED, (uint32_t)pg.stage);
    return esc_stick_panel_showing(h);
}

/**
 * @brief The controls under the point of @p evt (see hit()).  BACK climbs one
 * level, as the band's home tag does; the pages take the rest.
 * @param evt the DOWN
 */
static void press_at(const touch_event_t *evt)
{
    if (pg.stage != STAGE_CLOSED) {
        (void)esc_stick_panel_down(evt);
    }
}

/**
 * @brief The rest of the press that may become a tap: its moves and its
 *   release.
 * @param evt a MOVE or an UP; one of another contact is ignored
 */
static void tap_follow(const touch_event_t *evt)
{
    if (!pg.tap.live || evt->point.id != pg.tap.id) {
        return;
    }
    int dx = evt->point.x - pg.tap.x, dy = evt->point.y - pg.tap.y;
    if (dx < 0) { dx = -dx; }
    if (dy < 0) { dy = -dy; }
    const bool on = dx <= TAP_SLOP && dy <= TAP_SLOP
                    && gfx_rect_contains(pg.tap.rect, evt->point.x,
                                         evt->point.y);
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (!on) {
            pg.tap.live = false;     /* moved off: the press ends */
        }
        return;
    }
    pg.tap.live = false;
    if (!on || !touch_event_is_tap_up(evt) || showing() != pg.tap.showing) {
        return;
    }
    touch_event_t press = *evt;
    press.type    = TOUCH_EVENT_DOWN;
    press.point.x = pg.tap.x;
    press.point.y = pg.tap.y;
    pg.pass = PASS_TAP;
    press_at(&press);
    pg.pass = PASS_PRESS;
}

/**
 * @brief Takes a touch event of the session.
 * @param evt the event; NULL is ignored
 */
static void esc_stick_ps_event(const touch_event_t *evt)
{
    if (evt == NULL || pg.stage == STAGE_CLOSED) {
        return;
    }
    if (sp_set_shown()) {
        /* The SETTINGS list covers the session and follows its own
         * presses. */
        pg.tap.live = false;
        sp_set_event(evt);
        return;
    }
    if (evt->type != TOUCH_EVENT_DOWN) {
        /* The search's keys, the warning's hold and a press that may
         * become a tap follow a finger. */
        esc_stick_panel_follow(evt);
        tap_follow(evt);
        return;
    }
    /* A DOWN with the id of the press held says that contact has gone and
     * its release with it. */
    if (pg.tap.live && evt->point.id == pg.tap.id) {
        pg.tap.live = false;
    }
    pg.pass  = PASS_PRESS;
    pg.found = false;
    press_at(evt);
    /* One press at a time: a second contact arms nothing.  The controls
     * that act on the press have acted above, whichever contact it is. */
    if (pg.found && !pg.tap.live) {
        pg.tap.live    = true;
        pg.tap.id      = evt->point.id;
        pg.tap.x       = evt->point.x;
        pg.tap.y       = evt->point.y;
        pg.tap.rect    = pg.found_rect;
        pg.tap.showing = showing();
    }
}

/* ------------------------------------------------------------ the hooks */

/** @brief Enters the session. */
static void esc_stick_ps_entry(void)
{
    esc_stick_panel_enter();
}

/** @brief Opens the session. */
static void esc_stick_ps_open(void)
{
    esc_stick_panel_open();
}

/**
 * @brief Whether the session is open.
 * @return true while it is
 */
static bool esc_stick_ps_is_open(void)
{
    return pg.stage != STAGE_CLOSED;
}

/**
 * @brief One level up, BACK's and the home tag's: what covers the page closes, a
 * run ends, or the session climbs; from the makers it closes.
 */
static void esc_stick_ps_back(void)
{
    if (pg.stage != STAGE_CLOSED) {
        pg.tap.live = false;
        (void)esc_stick_panel_back();
    }
}

/**
 * @brief Whether the session holds a programming port: never, a run holds the
 *        bench instead, and leaving ends it.
 * @return true when the session holds a programming port
 */
static bool esc_stick_ps_holds(void)
{
    return false;
}

/**
 * @brief The bench's arm reaches the panel from the application
 * (esc_stick_panel_bench()).
 * @param armed the bench's state; not used
 */
static void esc_stick_ps_armed(bool armed)
{
    (void)armed;
}

/**
 * @brief Runs the session for one frame.
 * @param dt_s the frame's time, s
 */
static void esc_stick_ps_tick(float dt_s)
{
    esc_stick_panel_tick(dt_s);
}

/**
 * @brief Whether the session holds the press of contact @p id.
 * @param id the contact
 * @return true when the session holds the press of contact @p id
 */
static bool esc_stick_ps_has_press(uint8_t id)
{
    return (pg.tap.live && pg.tap.id == id) || esc_stick_panel_holds_press(id)
           || sp_set_holds(id);
}

/**
 * @brief The body under the output strip, cleared, then the page; the SETTINGS
 * list over the whole body.
 * @param c the canvas, the host screen's
 */
static void esc_stick_ps_render(gfx_canvas_t *c)
{
    if (pg.stage != STAGE_CLOSED && sp_set_shown()) {
        sp_set_render(c);
        return;
    }
    gfx_fill_rect(c, 0, PROG_FULL_Y, W, H - PROG_FULL_Y,
                  ui_theme_color(UI_C_BG));
    if (pg.stage != STAGE_CLOSED) {
        esc_stick_panel_render(c);
    }
}

/**
 * @brief The count a render follows.
 * @return the count
 */
static uint32_t esc_stick_ps_revision(void)
{
    return pg.rev;
}

/**
 * @brief A hold's fill moves the revision itself: the warning's HOLD TO RUN is
 * the page's.
 * @return 0, always
 */
static uint32_t esc_stick_ps_hold_revision(void)
{
    return 0u;
}

/**
 * @brief The rectangle of a hold's fill; none, the session has no such hold.
 * @return an empty rectangle
 */
static gfx_rect_t esc_stick_ps_hold_rect(void)
{
    return (gfx_rect_t){ 0, 0, 0, 0 };
}

/**
 * @brief The host is left: a run ends, the supply it switched on goes off, and
 * the session closes; the search keeps what was typed.
 */
static void esc_stick_ps_leave(void)
{
    esc_stick_panel_leave();
    pg.stage = STAGE_CLOSED;
    ++pg.rev;
}

/** @brief Cancels what the session holds. */
static void esc_stick_ps_cancel(void)
{
    esc_stick_panel_cancel();
}

/**
 * @brief The GPIO of the port the session works on; none, it drives no port.
 * @return PROG_REG_NO_PIN
 */
static uint8_t esc_stick_ps_pin(void)
{
    return PROG_REG_NO_PIN;
}

/**
 * @brief Whether a press lands on a run's ABORT, which stops a motor
 *        (esc_stick_panel_safe_at()).
 * @param x the column, the host screen's coordinates
 * @param y the line
 * @return true when a press lands on a run's ABORT, which stops a motor
 *         (esc_stick_panel_safe_at())
 */
static bool esc_stick_ps_safe_at(int x, int y)
{
    return pg.stage != STAGE_CLOSED && esc_stick_panel_safe_at(x, y);
}

const prog_page_set_t esc_stick_pages = {
    .init          = esc_stick_ps_init,
    .entry         = esc_stick_ps_entry,
    .open          = esc_stick_ps_open,
    .is_open       = esc_stick_ps_is_open,
    .back          = esc_stick_ps_back,
    .holds_port    = esc_stick_ps_holds,
    .armed         = esc_stick_ps_armed,
    .tick          = esc_stick_ps_tick,
    .has_press     = esc_stick_ps_has_press,
    .event         = esc_stick_ps_event,
    .render        = esc_stick_ps_render,
    .revision      = esc_stick_ps_revision,
    .hold_revision = esc_stick_ps_hold_revision,
    .hold_rect     = esc_stick_ps_hold_rect,
    .leave         = esc_stick_ps_leave,
    .cancel        = esc_stick_ps_cancel,
    .pin           = esc_stick_ps_pin,
    .safe_at       = esc_stick_ps_safe_at,
};
