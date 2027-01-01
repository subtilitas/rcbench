/**
 * @file
 * @brief FORMAT CARD: the state, the requests, the touches and the row on
 *        SETUP > SD CARD.  See fmt_screen.h; fmt_draw.c draws it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "fmt_screen.h"

#include <stdio.h>
#include <string.h>

#include "fmt_int.h"
#include "log_viewer_screen.h"
#include "sbk_ctl.h"
#include "settings_nav.h"
#include "touch_types.h"
#include "ui_text.h"

fmt_view_t fmt_v;

/** @brief Short name for the screen's state in this file. */
#define v fmt_v

void fmt_screen_invalidate(void) { ui_cache_forget(&v.drawn); }

void fmt_screen_set_io(const fmt_io_t *io)
{
    memset(&v.io, 0, sizeof(v.io));
    v.have_io = io != NULL;
    if (io != NULL) {
        v.io = *io;
    }
}

gfx_rect_t fmt_screen_part(fmt_part_t part)
{
    switch (part) {
    case FMT_PART_HOLD:
        return gfx_rect_make(FMT_SX, FMT_HOLD_Y, FMT_SW, FMT_HOLD_H);
    case FMT_PART_BACK:
        return gfx_rect_make(FMT_SX, FMT_BACK_Y, FMT_SW, FMT_BTN_H);
    case FMT_PART_AUX:
        return gfx_rect_make(FMT_SX, FMT_AUX_Y, FMT_SW, FMT_BTN_H);
    default:
        return gfx_rect_make(0, 0, 0, 0);
    }
}

/** @brief The slot and the bench read for this frame. */
static void look(void)
{
    memset(&v.now, 0, sizeof(v.now));
    if (v.have_io) {
        v.io.now(&v.now, v.io.ctx);
    }
}

/**
 * @brief Whether the slot holds the card the counts are of.
 * @return false for another card, and for the same one mounted again: it can
 *         have been written to elsewhere
 */
static bool same_card(void)
{
    return v.now.key == v.shown.key && v.now.mount == v.shown.mount
           && v.now.state == v.shown.state;
}

bool fmt_aux_wifi(void)
{
    return v.at == FMT_READY && v.shown.state == CARD_STATE_MOUNTED;
}

bool fmt_hold_ready(void)
{
    return v.at == FMT_READY && v.have_io && !v.out && same_card()
           && card_fmt_why(v.now.state, v.now.key, &v.now.busy)
                  == CARD_FMT_WHY_NONE;
}

/** @brief Count the card anew. */
static void count_again(void)
{
    v.at = FMT_COUNTING;
    memset(&v.count, 0, sizeof(v.count));
    fmt_screen_invalidate();
}

/**
 * @brief Hand a request to the card's task.
 * @param ask what is asked
 * @return false when it takes none now; asked again next frame
 */
static bool submit(card_fmt_ask_t ask)
{
    memset(&v.req, 0, sizeof(v.req));
    v.req.ask = ask;
    v.req.key = v.shown.key;
    v.req.mount = v.shown.mount;
    (void)snprintf(v.req.user_logs, sizeof(v.req.user_logs), "%s",
                   log_viewer_tab_dir(LOG_TAB_USER));
    (void)snprintf(v.req.auto_logs, sizeof(v.req.auto_logs), "%s",
                   log_viewer_tab_dir(LOG_TAB_BENCH));
    if (v.keep_key == v.shown.key) {
        memcpy(v.req.keep, v.keep, sizeof(v.req.keep));
    }
    v.stale = false;
    v.out = v.io.submit(&v.req, v.io.ctx);
    return v.out;
}

/** @brief The count's answer: what is on the card shows. */
static void take_count(void)
{
    look();
    v.shown = v.now;
    v.count = v.req.count;
    if (v.req.key != v.now.key || v.req.mount != v.now.mount) {
        return;             /* another card meanwhile: counted again */
    }
    if (v.count.top[0] != '\0') {
        memcpy(v.keep, v.count.top, sizeof(v.keep));
        v.keep_key = v.now.key;
    }
    v.at = FMT_READY;
}

/** @brief The format's answer.  The settings go onto the new card. */
static void take_format(void)
{
    memcpy(v.keep, v.req.keep, sizeof(v.keep));
    v.keep_key = v.req.key;
    v.at = FMT_RESULT;
    if (v.req.code == CARD_FMT_OK) {
        sbk_ask_save();
    }
}

/** @brief A request answered, taken in. */
static void take_answer(void)
{
    if (!v.out || !v.io.idle(v.io.ctx)) {
        return;
    }
    v.out = false;
    if (v.req.ask == CARD_FMT_FORMAT) {
        take_format();
    } else if (v.at == FMT_COUNTING && !v.stale) {
        take_count();
    }
    fmt_screen_invalidate();
}

/** @brief The bar, redrawn at each percent. */
static void follow_bar(void)
{
    uint32_t done = 0u;
    uint32_t total = 0u;
    v.io.progress(&done, &total, v.io.ctx);
    const unsigned p = (total > 0u)
                           ? (unsigned)((uint64_t)done * 100u / total) : 0u;
    if (p != v.percent) {
        v.percent = p;
        fmt_screen_invalidate();
    }
}

/**
 * @brief A frame of the hold: it ends where the card or the bench took it
 *        away, and at 2s the format is asked for.
 * @param dt_s the frame's time, s
 */
static void tick_hold(float dt_s)
{
    if (v.hold.down || v.hold.flash_ms > 0) {
        fmt_screen_invalidate();
    }
    ui_hold_flash_step(&v.hold, dt_s);
    if (!fmt_hold_ready()) {
        if (v.press.hit == FMT_HIT_HOLD && ui_hold_left(&v.hold)) {
            ui_press_drop(&v.press);
            fmt_screen_invalidate();
        }
        return;
    }
    if (ui_hold_tick(&v.hold, dt_s)) {
        if (submit(CARD_FMT_FORMAT)) {
            v.at = FMT_RUNNING;
            v.percent = 0u;
        }
        ui_hold_reached(&v.hold);
        fmt_screen_invalidate();
    }
}

/**
 * @brief A frame.
 * @param dt_s its time, s
 */
static void tick(float dt_s)
{
    look();
    if (v.have_io) {
        take_answer();
        if (v.at == FMT_READY && !same_card()) {
            count_again();
        }
        if (v.at == FMT_COUNTING && !v.out) {
            (void)submit(CARD_FMT_COUNT);
        }
        if (v.at == FMT_RUNNING) {
            follow_bar();
        }
    } else if (v.at == FMT_COUNTING) {
        v.shown = v.now;                /* no task, no card */
        v.at = FMT_READY;
        fmt_screen_invalidate();
    }
    (void)ui_cache_key(&v.drawn,
                       (uint32_t)card_fmt_why(v.now.state, v.now.key,
                                              &v.now.busy));
    tick_hold(dt_s);
}

/**
 * @brief The control at a point of the body.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return an FMT_HIT_*
 */
static int hit_at(int x, int y)
{
    if (v.at == FMT_RUNNING) {
        return FMT_HIT_NONE;
    }
    if (gfx_rect_contains(fmt_screen_part(FMT_PART_BACK), x, y)) {
        return FMT_HIT_BACK;
    }
    if (v.at != FMT_COUNTING
        && gfx_rect_contains(fmt_screen_part(FMT_PART_AUX), x, y)) {
        return FMT_HIT_AUX;
    }
    if (fmt_hold_ready()
        && gfx_rect_contains(fmt_screen_part(FMT_PART_HOLD), x, y)) {
        return FMT_HIT_HOLD;
    }
    return FMT_HIT_NONE;
}

/**
 * @brief A touch event.
 * @param evt the event, body pixels; NULL is ignored
 */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (ui_press_down(&v.press, evt, hit_at(x, y))) {
            if (v.press.hit == FMT_HIT_HOLD) {
                ui_hold_begin(&v.hold, TX_HOLD_HINT_FMT);
            }
            fmt_screen_invalidate();
        }
        return;
    }
    if (!ui_press_mine(&v.press, evt)) {
        return;
    }
    const gfx_rect_t hold = fmt_screen_part(FMT_PART_HOLD);
    if (evt->type == TOUCH_EVENT_MOVE) {
        if (v.press.hit == FMT_HIT_HOLD
            && ui_press_slid(&v.press, &v.hold, evt, hold)) {
            fmt_screen_invalidate();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP) {
        return;
    }
    const int hit = ui_press_up(&v.press);
    fmt_screen_invalidate();
    if (hit == FMT_HIT_HOLD) {
        (void)ui_hold_end(&v.hold, evt, hold);
        return;
    }
    if (!touch_event_is_tap_up(evt) || hit_at(x, y) != hit) {
        return;
    }
    if (hit == FMT_HIT_BACK) {
        ui_router_goto(ui_router_parent(SCREEN_SET_FMT));
    } else if (fmt_aux_wifi()) {
        ui_router_goto(SCREEN_WIFI);
    } else {
        count_again();
    }
}

/** @brief Touch events were lost: the press goes. */
static void cancel(void)
{
    ui_press_lost(&v.press, &v.hold, FMT_HIT_HOLD);
    fmt_screen_invalidate();
}

/** @brief At start: nothing read, nothing held; the io stays. */
static void reset(void)
{
    const fmt_io_t io = v.io;
    const bool have = v.have_io;
    memset(&v, 0, sizeof(v));
    v.io = io;
    v.have_io = have;
    ui_press_drop(&v.press);
    ui_hold_reset(&v.hold);
}

/** @brief Shown: the card counted anew; a format still running shows on. */
static void enter(void)
{
    ui_press_drop(&v.press);
    ui_hold_reset(&v.hold);
    look();
    if (!(v.out && v.req.ask == CARD_FMT_FORMAT)) {
        count_again();
    }
    fmt_screen_invalidate();
}

/** @brief Left: a count ends; SETUP shows SD CARD as it was left. */
static void leave(void)
{
    ui_press_drop(&v.press);
    ui_hold_reset(&v.hold);
    if (v.out && v.req.ask == CARD_FMT_COUNT) {
        v.io.cancel(v.io.ctx);
        v.stale = true;
    }
    if (ui_router_leaving_to() == SCREEN_SETUP) {
        settings_screen_resume();
    }
}

/** @brief The screenshot's popup waits while the card is erased.
 *  @return true while the format runs */
static bool covered(void) { return v.at == FMT_RUNNING; }

/**
 * @brief The home tag does not leave the screen while the format runs.
 * @param to unused
 * @return true while it runs
 */
static bool stay(ui_screen_id_t to)
{
    (void)to;
    return v.at == FMT_RUNNING;
}

/** @brief The title in the language showing. @return FMT_TITLE's text */
static const char *fmt_title(void) { return TR(FMT_TITLE); }

/** @brief The screen, for the router. */
static const ui_screen_t k_screen = {
    .title   = "FORMAT CARD",
    .title_now = fmt_title,
    .covered = covered,
    .hold    = stay,
    .reset   = reset,
    .enter   = enter,
    .leave   = leave,
    .tick    = tick,
    .event   = event,
    .cancel  = cancel,
    .render  = fmt_render,
    .invalidate = fmt_screen_invalidate,
    .la_ok = true,
};

const ui_screen_t *fmt_screen(void) { return &k_screen; }

/** @brief The row tapped: the screen opens in every state and says itself
 *         why nothing can be formatted. */
static void row_tap(void) { ui_router_goto(SCREEN_SET_FMT); }

const ui_setlist_custom_t *fmt_setup_row(void)
{
    static const ui_setlist_custom_t k_row = {
        .label = TX_FMT_ROW, .help = TX_FMT_ROW_HELP, .tap = row_tap,
    };
    return &k_row;
}
