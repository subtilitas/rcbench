/**
 * @file
 * @brief The question IS THE MODULE ON THE RBMOD CARRIER? (board_ask.h).
 *
 * A box of 860 x 388px from body y 40: the question in the heading face, X
 * at its top right, five lines in the body face, YES and NO side by side,
 * 398 x 72px, at its foot.
 *
 * SPDX-License-Identifier: MIT
 */
#include "board_ask.h"
#include "board_ask_test.h"

#include <stddef.h>
#include <string.h>

#include "fw_carrier.h"
#include "mstime.h"
#include "settings.h"
#include "shot_hold.h"
#include "ui_cache.h"
#include "ui_layout.h"
#include "ui_shot.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_press.h"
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
    ui_press_t      press;      /**< the press, on a board_ask_part_t       */
    bool            routed;     /**< left by the driver or an answer: not
                                     a close                                */
    bool            again;      /**< it stands for ASK AGAIN                */
    bool            closed;     /**< closed without an answer               */
    bool            put;        /**< it was open in this start              */
    bool            yes_new;    /**< YES not taken yet                      */
    bool            settling;   /**< since_ms holds                         */
    bool            stands;     /**< it may stand, as the last frame said   */
    bool            live;       /**< its buttons take a press               */
    uint32_t        since_ms;   /**< when the IOmcu became one to ask about */
    uint32_t        touch_ms;   /**< the last frame with a press or contact */
    uint32_t        presses;    /**< shot_hold_presses() at that frame      */
    ui_screen_id_t  from;       /**< the screen it opened over              */
    board_ask_row_t row;        /**< SETUP > IOMCU's row                    */
    bool            ready;      /**< ASK AGAIN takes a press                */
    bool            holds;      /**< the IOmcu's offer waits                */
    ui_cache_t      drawn;      /**< the picture                            */
} board_ask_t;

/** @brief The question's one instance. */
static board_ask_t a;

/** @brief Draw the question whole at its next render. */
static void board_ask_invalidate(void) { ui_cache_forget(&a.drawn); }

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
 * @param f the frame's feed
 * @return true when it is, with the link up
 */
static bool generic(const board_ask_feed_t *f)
{
    return f->link_up && f->board == FW_CARRIER_GENERIC_BOARD && !f->la_image
           && f->carried;
}

board_ask_said_t board_ask_said(void)
{
    const int v = settings_get_int(SET_RBMOD_SAID);
    return (v == (int)BOARD_ASK_SAID_NO || v == (int)BOARD_ASK_SAID_YES)
               ? (board_ask_said_t)v : BOARD_ASK_SAID_NONE;
}

/**
 * @brief Store @p said, when it is another answer.
 * @param said the answer; the same one asks for no save
 */
static void say(board_ask_said_t said)
{
    if (board_ask_said() != said) {
        settings_set(SET_RBMOD_SAID, (float)said);
        settings_request_save();
    }
}

/**
 * @brief Whether the question may be put about @p f's IOmcu: generic(), no
 *        update run on, and its build check ended with an image the panel
 *        can send after.  A carrier the panel sees by itself
 *        (CU_CHECK_RBMOD without a YES) needs no question.  ASK AGAIN's
 *        question also stands while the build is checked again after the
 *        YES it took back.
 * @param f the frame's feed
 * @return true when it may
 */
static bool askable(const board_ask_feed_t *f)
{
    if (!generic(f) || f->update_run) {
        return false;
    }
    switch (f->check) {
    case CU_CHECK_SAME:
    case CU_CHECK_DIFFERENT: return true;
    case CU_CHECK_RBMOD:
        return a.again || board_ask_said() == BOARD_ASK_SAID_YES;
    case CU_CHECK_RUNNING:   return a.again;
    default:                 return false;
    }
}

/**
 * @brief SETUP > IOMCU's row for @p f.
 * @param f the frame's feed
 * @return the row's state
 */
static board_ask_row_t row_of(const board_ask_feed_t *f)
{
    if (!askable(f)) {
        return (generic(f) && f->check == CU_CHECK_RBMOD)
                   ? BOARD_ASK_ROW_OFFERED : BOARD_ASK_ROW_NONE;
    }
    switch (board_ask_said()) {
    case BOARD_ASK_SAID_YES: return BOARD_ASK_ROW_YES;
    case BOARD_ASK_SAID_NO:  return BOARD_ASK_ROW_NO;
    default:                 return BOARD_ASK_ROW_OPEN;
    }
}

/**
 * @brief An alert is on the band: neither a notice nor a success.
 * @return true when one is
 */
static bool alert_up(void)
{
    return ui_router_alert() != NULL && !ui_router_alert_is_notice()
           && !ui_router_alert_is_success();
}

/**
 * @brief Leave the question for @p to; not a close.
 * @param to the screen to open
 */
static void route(ui_screen_id_t to)
{
    a.routed = true;
    ui_router_goto(to);
    a.routed = false;
}

/**
 * @brief The question on top, a frame on: when it may no longer stand its
 *        buttons take no press, and
 *        it goes once nothing touches the glass.
 */
static void drive_open(void)
{
    if (a.stands != a.live) {
        a.live = a.stands;
        ui_press_drop(&a.press);
        board_ask_invalidate();
    }
    if (!a.stands) {
        a.routed = true;
        (void)ui_router_goto_self(a.from, UI_SELF_FOLLOW);
        a.routed = false;
    }
}

void board_ask_drive(const board_ask_feed_t *f)
{
    if (f == NULL) {
        return;
    }
    if (f->link_up && f->board == FW_CARRIER_RBMOD_BOARD
        && board_ask_said() == BOARD_ASK_SAID_YES) {
        say(BOARD_ASK_SAID_NONE);       /* the carrier's image runs */
    }
    if (!shot_hold_glass_free() || shot_hold_presses() != a.presses) {
        a.touch_ms = f->now_ms;
        a.presses = shot_hold_presses();
    }
    const bool can = askable(f);
    if (!can) {
        a.settling = false;
    } else if (!a.settling) {
        a.settling = true;
        a.since_ms = f->now_ms;
    }
    const bool due = can && (a.again
                             || (!a.closed
                                 && board_ask_said() == BOARD_ASK_SAID_NONE));
    const bool calm = f->idle && !ui_router_status()->stop_latched
                      && !alert_up();
    a.row = row_of(f);
    a.ready = can && calm;
    a.stands = due && calm;
    /* An alert that no time clears would hold the offer for good: it does
     * not hold it.  Nor does a bench at work, unless the question was open
     * already: it comes back, and the generic offer would take its place. */
    a.holds = due && (f->idle || a.put)
              && !(alert_up() && ui_router_alert_number() == 0u);
    if (ui_router_current() == SCREEN_BOARD_ASK) {
        drive_open();
        return;
    }
    if (a.stands && ui_router_current() == SCREEN_OVERVIEW
        && !ui_shot_open() && !ui_router_guide_open()
        && mstime_elapsed(f->now_ms, a.since_ms, BOARD_ASK_SETTLE_MS)
        && mstime_elapsed(f->now_ms, a.touch_ms, BOARD_ASK_QUIET_MS)) {
        a.from = SCREEN_OVERVIEW;
        (void)ui_router_goto_self(SCREEN_BOARD_ASK, UI_SELF_OFFER);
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

void board_ask_again(void)
{
    if (!a.ready || alert_up() || !shot_hold_glass_free()) {
        ui_router_set_notice(TR(IOM_RB_WAIT));
        return;
    }
    if (board_ask_said() == BOARD_ASK_SAID_YES) {
        say(BOARD_ASK_SAID_NONE);
    }
    a.again = true;
    a.from = ui_router_current();
    ui_router_goto(SCREEN_BOARD_ASK);
    ui_router_guard();
}

/* =========================================================== the screen */

/**
 * @brief The control at a point of the body, or -1.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return a board_ask_part_t
 */
static int hit_at(int x, int y)
{
    for (int p = 0; p < (int)BOARD_ASK_PARTS; ++p) {
        if (gfx_rect_contains(board_ask_part((board_ask_part_t)p), x, y)) {
            return p;
        }
    }
    return -1;
}

/**
 * @brief An answer, or X.
 * @param part the control tapped; BOARD_ASK_CLOSE stores no answer
 */
static void answer(board_ask_part_t part)
{
    switch (part) {
    case BOARD_ASK_YES:
        a.yes_new = true;
        say(BOARD_ASK_SAID_YES);
        route(SCREEN_UPDATES);
        return;
    case BOARD_ASK_NO:
        say(BOARD_ASK_SAID_NO);
        ui_router_set_success(TR(BA_SAID_NO));
        break;
    default:
        a.closed = true;
        break;
    }
    route(a.from);
}

/** @brief Drops the press under way. */
static void cancel(void)
{
    ui_press_drop(&a.press);
    board_ask_invalidate();
}

/**
 * @brief Takes a touch event: a tap on a control answers, while the
 *        question may stand and no other contact is on the glass.
 * @param evt the event; NULL is ignored
 */
static void event(const touch_event_t *evt)
{
    if (evt == NULL) {
        return;
    }
    const int at = hit_at(evt->point.x, evt->point.y);
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (a.live && at >= 0 && ui_press_down(&a.press, evt, at)) {
            board_ask_invalidate();
        }
        return;
    }
    if (evt->type != TOUCH_EVENT_UP || !ui_press_mine(&a.press, evt)) {
        return;
    }
    const int hit = a.press.hit;
    cancel();
    if (touch_event_is_tap_up(evt) && at >= 0 && at == hit
        && shot_hold_glass_free()) {
        answer((board_ask_part_t)hit);
    }
}

/** @brief The state at the panel's start. */
static void reset(void)
{
    memset(&a, 0, sizeof(a));
    ui_press_drop(&a.press);
    a.from = SCREEN_OVERVIEW;
}

/** @brief Shown. */
static void enter(void)
{
    a.put = true;
    a.live = false;
    cancel();
}

/** @brief Left by the home tag or the menu: closed without an answer.  Left
 *         while it could not stand, it comes back. */
static void leave(void)
{
    if (!a.routed && a.stands) {
        a.closed = true;
    }
    a.again = false;
    a.live = false;
    cancel();
}

/**
 * @brief Drawn whole once per framebuffer and after every change.
 * @param c the canvas
 * @param buffer_index the framebuffer drawn into, 0 or 1
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    if (ui_cache_holds(&a.drawn, buffer_index)) {
        return;
    }
    gfx_clear(c, UI_BG);
    ui_panel(c, gfx_rect_make(BA_X, BA_Y, BA_W, BA_H), NULL, UI_ACCENT);
    const int x = BA_X + BA_PAD, w = BA_W - 2 * BA_PAD;
    gfx_text_in(c, gfx_rect_make(x, BA_HEAD_Y, w - BA_X_SIDE - 12,
                                 gfx_text_height(UI_FONT_HEAD, 1)),
                TR(BA_QUESTION), UI_FONT_HEAD, UI_TEXT, 1, GFX_ALIGN_LEFT);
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
                       UI_PANEL_HI, ui_press_on(&a.press, p), a.live,
                       UI_FONT_BODY);
    }
    ui_cache_drew(&a.drawn, buffer_index, false);
}

/** @brief The question, for the router. */
static const ui_screen_t k_screen = {
    .title  = "IOMCU",
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .event  = event,
    .cancel = cancel,
    .render = render,
    .invalidate = board_ask_invalidate,
    .la_ok = true,
};

const ui_screen_t *board_ask_screen(void) { return &k_screen; }
