/**
 * @file board_ask.c
 * @brief The question IS THE MODULE ON THE RBMOD CARRIER? (board_ask.h).
 *
 * A box of 860 x 388px from body y 40: the question in the heading face, X
 * at its top right, five lines in the body face, YES and NO side by side,
 * 398 x 72px, at its foot.
 *
 * SPDX-License-Identifier: MIT
 */
#include "board_ask.h"

#include <stddef.h>
#include <string.h>

#include "fw_carrier.h"
#include "mstime.h"
#include "settings.h"
#include "ui_layout.h"
#include "ui_shot.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#define BA_X      82   /**< the box's left edge, px        */
#define BA_Y      40   /**< its top, px                    */
#define BA_W      860  /**< its width, px                  */
#define BA_H      388  /**< its height, px                 */
#define BA_PAD    24   /**< the box's inner margin, px     */
#define BA_HEAD_Y 64   /**< the question's top, px         */
#define BA_LINE_Y 124  /**< the first line's top, px       */
#define BA_PITCH  32   /**< the lines' pitch, px           */
#define BA_BTN_Y  332  /**< YES's and NO's top, px         */
#define BA_BTN_W  398  /**< their width, px                */
#define BA_BTN_H  72   /**< their height, px               */
#define BA_X_SIDE 56   /**< X's side, px                   */

_Static_assert(BA_BTN_Y + BA_BTN_H + BA_PAD <= BA_Y + BA_H,
               "the buttons end inside the box");
_Static_assert(BA_Y + BA_H <= UI_ALERT_Y - UI_BAND_H - 4,
               "the box ends over the alert band");
_Static_assert(BA_X_SIDE >= UI_TAP_MIN, "X is a tap target");

/** @brief The question's state, from one start of the panel to the next. */
typedef struct {
    int             hit;        /**< the control pressed, or -1             */
    uint8_t         press_id;   /**< the press's contact                    */
    bool            routed;     /**< left by the driver or an answer: not
                                     a close                                */
    bool            want;       /**< ASK AGAIN, until an answer or a close  */
    bool            closed;     /**< closed without an answer               */
    bool            yes;        /**< YES                                    */
    bool            yes_new;    /**< YES not taken yet                      */
    bool            settling;   /**< since_ms holds                         */
    uint32_t        since_ms;   /**< when the IOmcu became one to ask about */
    ui_screen_id_t  from;       /**< the screen it opened over              */
    board_ask_row_t row;        /**< SETUP > IOMCU's row                    */
    bool            ready;      /**< ASK AGAIN takes a press                */
    bool            holds;      /**< the IOmcu's offer waits                */
    unsigned        drawn_mask; /**< the buffers that hold the frame        */
} board_ask_t;

/** @brief The question's one instance. */
static board_ask_t a;

void board_ask_invalidate(void) { a.drawn_mask = 0u; }

gfx_rect_t board_ask_part(board_ask_part_t part)
{
    switch (part) {
    case BOARD_ASK_YES:
        return gfx_rect_make(BA_X + BA_PAD, BA_BTN_Y, BA_BTN_W, BA_BTN_H);
    case BOARD_ASK_NO:
        return gfx_rect_make(BA_X + BA_W - BA_PAD - BA_BTN_W, BA_BTN_Y,
                             BA_BTN_W, BA_BTN_H);
    case BOARD_ASK_CLOSE:
        return gfx_rect_make(BA_X + BA_W - BA_PAD - BA_X_SIDE, BA_Y + 12,
                             BA_X_SIDE, BA_X_SIDE);
    case BOARD_ASK_PARTS:
    default:
        return gfx_rect_make(0, 0, 0, 0);
    }
}

/* =========================================================== the driver */

/**
 * @brief Whether @p f's IOmcu is the generic board on its normal image, on
 *        a build that carries the image YES leads to.
 */
static bool generic(const board_ask_feed_t *f)
{
    return f->link_up && f->board == FW_CARRIER_GENERIC_BOARD && !f->la_image
           && f->carried;
}

/**
 * @brief Whether the question may be put about @p f's IOmcu: generic(), its
 *        build check ended with an image the panel can send after, and no
 *        update run on.  A carrier the panel sees by itself
 *        (CU_CHECK_RBMOD) needs no question.
 */
static bool askable(const board_ask_feed_t *f)
{
    return generic(f) && !f->update_run
           && (f->check == CU_CHECK_SAME || f->check == CU_CHECK_DIFFERENT);
}

/** @brief SETUP > IOMCU's row for @p f. */
static board_ask_row_t row_of(const board_ask_feed_t *f)
{
    if (generic(f) && f->check == CU_CHECK_RBMOD) {
        return BOARD_ASK_ROW_OFFERED;
    }
    if (!askable(f)) {
        return BOARD_ASK_ROW_NONE;
    }
    return a.yes ? BOARD_ASK_ROW_OFFERED
           : settings_get_bool(SET_RBMOD_NONE) ? BOARD_ASK_ROW_NO
                                               : BOARD_ASK_ROW_OPEN;
}

/** @brief An alert is on the band: neither a notice nor a success. */
static bool alert_up(void)
{
    return ui_router_alert() != NULL && !ui_router_alert_is_notice()
           && !ui_router_alert_is_success();
}

/** @brief Leave the question for @p to; not a close. */
static void route(ui_screen_id_t to)
{
    a.routed = true;
    ui_router_goto(to);
    a.routed = false;
}

void board_ask_drive(const board_ask_feed_t *f)
{
    if (f == NULL) {
        return;
    }
    const bool can = askable(f) && !a.yes;
    if (!can) {
        a.settling = false;
        a.want = false;
    } else if (!a.settling) {
        a.settling = true;
        a.since_ms = f->now_ms;
    }
    const bool first = !a.closed && !settings_get_bool(SET_RBMOD_NONE);
    const bool due = can && f->idle && (first || a.want);
    a.row = row_of(f);
    a.ready = can && f->idle;
    /* An alert that no time clears would hold the offer for good: it does
     * not hold it. */
    a.holds = due && !(alert_up() && ui_router_alert_number() == 0u);

    const bool stands = due && !alert_up();
    const ui_screen_id_t cur = ui_router_current();
    if (cur == SCREEN_BOARD_ASK) {
        if (!stands) {
            route(a.from);
        }
        return;
    }
    if (!stands || ui_shot_open() || ui_router_guide_open()) {
        return;
    }
    const bool settled =
        mstime_elapsed(f->now_ms, a.since_ms, BOARD_ASK_SETTLE_MS);
    if ((cur == SCREEN_OVERVIEW && (a.want || settled))
        || (cur == SCREEN_IOMCU && a.want)) {
        a.from = cur;
        ui_router_goto(SCREEN_BOARD_ASK);
    }
}

bool board_ask_holds_offer(void) { return a.holds; }

bool board_ask_take_yes(void)
{
    const bool y = a.yes_new;
    a.yes_new = false;
    return y;
}

board_ask_row_t board_ask_row(void) { return a.row; }

bool board_ask_ready(void) { return a.ready; }

void board_ask_again(void) { a.want = true; }

/* =========================================================== the screen */

/** @brief The control at a point of the body, or -1. */
static int hit_at(int x, int y)
{
    for (int p = 0; p < (int)BOARD_ASK_PARTS; ++p) {
        if (gfx_rect_contains(board_ask_part((board_ask_part_t)p), x, y)) {
            return p;
        }
    }
    return -1;
}

/** @brief An answer, or X. */
static void answer(board_ask_part_t part)
{
    a.want = false;
    a.holds = false;
    if (part == BOARD_ASK_YES) {
        a.yes = true;
        a.yes_new = true;
        settings_set(SET_RBMOD_NONE, 0.0f);
        settings_request_save();
        route(SCREEN_UPDATES);
        return;
    }
    if (part == BOARD_ASK_NO) {
        settings_set(SET_RBMOD_NONE, 1.0f);
        settings_request_save();
        ui_router_set_success(TR(BA_SAID_NO));
    } else {
        a.closed = true;
    }
    route(a.from);
}

/** @brief Drops the press under way. */
static void cancel(void)
{
    a.hit = -1;
    board_ask_invalidate();
}

/** @brief Takes a touch event: a tap on a control answers. */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    const int at = hit_at(evt->point.x, evt->point.y);
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (a.hit < 0 && at >= 0) {
            a.hit = at;
            a.press_id = evt->point.id;
            board_ask_invalidate();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP || a.hit < 0
        || evt->point.id != a.press_id) {
        return;
    }
    const int hit = a.hit;
    cancel();
    if (touch_event_is_tap_up(evt) && at == hit) {
        answer((board_ask_part_t)hit);
    }
}

/** @brief The state at the panel's start. */
static void reset(void)
{
    memset(&a, 0, sizeof(a));
    a.hit = -1;
    a.from = SCREEN_OVERVIEW;
}

/** @brief Left by the home tag or the menu: closed without an answer. */
static void leave(void)
{
    if (!a.routed) {
        a.closed = true;
        a.want = false;
        a.holds = false;
    }
    cancel();
}

/** @brief Drawn whole once per framebuffer and after every change. */
static void render(gfx_canvas_t *c, int buffer_index)
{
    const unsigned bit = 1u << (buffer_index & 1);
    if ((a.drawn_mask & bit) != 0u) {
        return;
    }
    gfx_clear(c, UI_BG);
    ui_panel(c, gfx_rect_make(BA_X, BA_Y, BA_W, BA_H), NULL, UI_ACCENT);
    const int x = BA_X + BA_PAD, w = BA_W - 2 * BA_PAD;
    gfx_text_in(c, gfx_rect_make(x, BA_HEAD_Y, w - BA_X_SIDE - 12,
                                 gfx_text_height(UI_FONT_HEAD, 1)),
                TR(BA_QUESTION), UI_FONT_HEAD, UI_ACCENT, 1, GFX_ALIGN_LEFT);
    const char *const lines[] = {
        TR(BA_WHAT_1), TR(BA_WHAT_2), TR(BA_YES_DOES), TR(BA_NO_DOES),
        TR(BA_X_DOES),
    };
    for (int i = 0; i < (int)(sizeof(lines) / sizeof(lines[0])); ++i) {
        gfx_text_in(c, gfx_rect_make(x, BA_LINE_Y + i * BA_PITCH, w,
                                     gfx_text_height(UI_FONT_BODY, 1)),
                    lines[i], UI_FONT_BODY, i < 2 ? UI_TEXT : UI_TEXT_DIM, 1,
                    GFX_ALIGN_LEFT);
    }
    const char *const labels[BOARD_ASK_PARTS] = { TR(BA_YES), TR(BA_NO),
                                                  "X" };
    for (int p = 0; p < (int)BOARD_ASK_PARTS; ++p) {
        ui_button_font(c, board_ask_part((board_ask_part_t)p), labels[p],
                       UI_PANEL_HI, a.hit == p, true, UI_FONT_BODY);
    }
    a.drawn_mask |= bit;
}

/** @brief The question, for the router. */
static const ui_screen_t k_screen = {
    .title  = "IOMCU",
    .reset  = reset,
    .enter  = cancel,
    .leave  = leave,
    .event  = event,
    .cancel = cancel,
    .render = render,
};

const ui_screen_t *board_ask_screen(void) { return &k_screen; }
