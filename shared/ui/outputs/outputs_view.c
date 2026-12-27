/**
 * @file outputs_view.c
 * @brief The router's OUTPUTS: one screen with two views of one choice.
 *
 * With a servo node linked, the board switch (outputs_node.h) picks the
 * board: the bench's IOmcu in the views below, or the node's grid
 * (outputs_node_draw.c).  A press on the switch is taken before the view's.
 *
 * The board view (picker_screen.c) is what a board with a drawing or a shape
 * gets: the board is the pin control.  The grid view (outputs_screen.c) is
 * what a board with neither gets, and the rbmod carrier, whose pins are
 * soldered and have no pin to pick.  outputs_screen.c holds the selection,
 * the reading and the last write for both, so a view changes nothing when a
 * board answers or goes during a visit: only a press under way is dropped.
 *
 * See outputs_screen.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs_screen.h"

#include "outputs_node.h"
#include "picker_screen.h"
#include "ui_board.h"

#include <stdio.h>

#include "link_pages.h"
#include "ui_text.h"

#include "outputs_screen_int.h"

/** @brief The board view is the one drawn. */
static bool s_board;
/** @brief The node view is the one drawn. */
static bool s_node;

/**
 * @brief The view of the board picker_screen.c holds.
 * @return true for the board view: it can be drawn, and its pins are not
 *         soldered
 */
static bool board_view_wanted(void)
{
    const outbind_board_t *bd = outbind_board(picker_screen_binding()->board);
    return picker_screen_can_draw() && ui_board_roles() == NULL
           && (bd == NULL || !bd->fixed);
}

/**
 * @brief The view drawn.
 * @return its hooks
 */
static const ui_screen_t *view(void)
{
    return s_node ? outputs_node_screen()
                  : s_board ? picker_screen() : outputs_screen();
}

/** @brief ui_screen_t's invalidate: the three views. */
static void invalidate(void)
{
    outputs_node_invalidate();
    outputs_screen_invalidate();
    picker_screen_invalidate();
}

/** @brief Moves to the view wanted, dropping a press on the one left. */
static void view_sync(void)
{
    const bool node = outputs_node_shown();
    const bool want = board_view_wanted();
    if (node != s_node) {
        view()->cancel();
        s_node = node;
        invalidate();
    }
    if (want != s_board) {
        if (!s_node) {
            view()->cancel();
        }
        s_board = want;
        outputs_screen_set_board_view(want);
        outputs_screen_invalidate();
        picker_screen_invalidate();
    }
}

/** @brief Why the IOmcu refused the last write, a link_bind_why_t. */
static uint8_t s_why;

void outputs_screen_set_why(uint8_t why)
{
    if (why != s_why) {
        s_why = why;
        outputs_screen_invalidate();
        picker_screen_invalidate();
    }
}

bool outputs_why_line(outputs_result_t r, uint8_t why, char *buf, size_t cap)
{
    static const ui_text_id_t k_why[LINK_BW_COUNT] = {
        [LINK_BW_VALUE]    = TX_OUT_WHY_VALUE,
        [LINK_BW_PREPARED] = TX_OUT_WHY_PREPARED,
        [LINK_BW_ESC_WIRE] = TX_OUT_WHY_ESC_WIRE,
        [LINK_BW_ARMED]    = TX_OUT_WHY_ARMED,
        [LINK_BW_BOARD]    = TX_OUT_WHY_BOARD,
        [LINK_BW_PORT]     = TX_OUT_WHY_PORT,
        [LINK_BW_SUPPLY]   = TX_OUT_WHY_SUPPLY,
        [LINK_BW_SENSE]    = TX_OUT_WHY_SENSE,
        [LINK_BW_TONE]     = TX_OUT_WHY_TONE,
        [LINK_BW_RATE]     = TX_OUT_WHY_RATE,
        [LINK_BW_PULSE]    = TX_OUT_WHY_PULSE,
        [LINK_BW_SILICON]  = TX_OUT_WHY_SILICON,
        [LINK_BW_PD_UART]  = TX_OUT_WHY_PD_UART,
    };
    if (buf == NULL || cap == 0u) {
        return false;
    }
    buf[0] = '\0';
    if (r != OUTPUTS_REFUSED || why == (uint8_t)LINK_BW_NONE
        || why >= (uint8_t)LINK_BW_COUNT) {
        return false;
    }
    snprintf(buf, cap, "%s", ui_tr(k_why[why]));
    return true;
}

bool outputs_write_reason(char *buf, size_t cap)
{
    return outputs_why_line(outputs_screen_result(), s_why, buf, cap);
}

bool outputs_view_is_board(void)
{
    view_sync();
    return s_board && !s_node;
}

/** @brief Forgets both views; the board view selects through the grid's. */
static void reset(void)
{
    outputs_screen()->reset();
    picker_screen()->reset();
    picker_screen_set_select(outputs_screen_select);
    outputs_node_reset();
    s_board = false;
    s_node = false;
}

/**
 * @brief A visit begins, on the overview or on what a TARGET row asked for
 *        (outputs_screen_open_on()), in the view the board wants.
 *
 * Every visit opens on the bench's board unless the screen that sent the
 * operator here asked for the node's (outputs_node_open_on()); the switch
 * picks the node.
 * The board view's enter selects OFF, so the grid's comes after it and
 * applies what was asked; the board view follows it before the first frame,
 * so that frame and the cat picked on it show the entry opened on.
 */
static void enter(void)
{
    /* Every visit opens on the bench's IOmcu, or on the node's where the
     * screen that sent the operator here asked for it. */
    outputs_node_show(outputs_node_take_open());
    picker_screen_set_binding(outputs_screen_binding());
    picker_screen()->enter();
    outputs_screen()->enter();
    picker_screen_follow(outputs_screen_binding()->proto,
                         outputs_screen_editable());
    view_sync();
    outputs_screen_invalidate();
}

/** @brief The screen is left: no press and no list in either view. */
static void leave(void)
{
    picker_screen()->leave();
    outputs_screen()->leave();
    outputs_node_screen()->leave();
}

/**
 * @brief Once a frame: the view, the board view's selection, the hold on
 *        UNBIND ALL PINS and the entry's locks.
 * @param dt_s seconds since the last tick
 */
static void tick(float dt_s)
{
    view_sync();
    picker_screen_follow(outputs_screen_binding()->proto,
                         outputs_screen_editable());
    outputs_screen()->tick(dt_s);
}

/**
 * @brief A touch event, for the view drawn.
 * @param evt the event
 */
static void event(const touch_event_t *evt)
{
    view_sync();
    /* The switch first, while nothing covers it; the node view takes its
     * own, under its list. */
    if (!s_node && !view()->covered()
        && outputs_node_sw_event(evt, s_board)) {
        view_sync();
        return;
    }
    view()->event(evt);
    view_sync();
}

/** @brief Touch events were lost: every view forgets the press under way. */
static void cancel(void)
{
    picker_screen()->cancel();
    outputs_screen()->cancel();
    outputs_node_screen()->cancel();
}

/**
 * @brief Draws the view wanted.
 * @param c the screen's canvas
 * @param buffer_index the frame buffer
 */
static void render(gfx_canvas_t *c, int buffer_index)
{
    view_sync();
    view()->render(c, buffer_index);
}

/**
 * @brief The home tag: the view drawn closes what it opened.
 * @return true when it closed something, false to leave the screen
 */
static bool back(void)
{
    return view()->back();
}

/**
 * @brief ui_screen_t's covered: what the view drawn has up.
 * @return true while one is up
 */
static bool covered(void)
{
    return view()->covered();
}

/** @brief The screen's hooks for the router. */
static const ui_screen_t s_screen = {
    .covered = covered,
    .title  = "OUTPUTS",
    .reset  = reset,
    .enter  = enter,
    .leave  = leave,
    .tick   = tick,
    .event  = event,
    .cancel = cancel,
    .render = render,
    .back   = back,
    .help_count = outputs_help_count,
    .help_page  = outputs_help_page,
    .invalidate = invalidate,
    .parent = SCREEN_SETUP,
};

const ui_screen_t *outputs_view_screen(void) { return &s_screen; }
