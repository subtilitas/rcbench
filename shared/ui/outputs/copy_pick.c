/**
 * @file
 * @brief OUTPUTS' channel list for a COPY S.BUS pin.  See copy_pick.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "copy_pick.h"
#include "copy_pick_test.h"

#include <stdio.h>
#include <string.h>

#include "ui_layout.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#define PAD     4                       /**< The box's margin, px. */
#define TITLE_H 28                      /**< The title's line, px. */
#define COLS    4                       /**< Channels to a row. */
#define ROW_W   92                      /**< A row's width, px. */
#define ROW_H   UI_TAP_MIN              /**< A row's height, px (48). */
/** @brief The box's width: 376px. */
#define BOX_W   (2 * PAD + COLS * ROW_W)
/** @brief Its height: the title, two rows of channels and REMOVE: 180px. */
#define BOX_H   (2 * PAD + TITLE_H + 3 * ROW_H)
/** @brief The distance between the anchor and the box, px. */
#define GAP     6

/** @brief No row pressed. */
#define ROW_NONE (-1)

/** @brief The list and the guard: one list is open at most. */
static struct {
    bool       open;      /**< the list is up                       */
    copy_pick_view_t view;/**< the view that opened it              */
    gfx_rect_t rect;      /**< where it is                          */
    uint8_t    index;     /**< the pin's catalogue entry            */
    uint16_t   board;     /**< the board it is on                   */
    uint8_t    proto;     /**< the protocol selected when it opened */
    uint8_t    ch;        /**< the channel the pin had              */
    int        press;     /**< the row pressed, ROW_NONE            */
    uint8_t    press_id;  /**< the contact that pressed it          */
    float      guard_s;   /**< a closed list's box spends presses   */
    copy_pick_view_t guard_view; /**< in that view                  */
    gfx_rect_t guard_rect;/**< the box                              */
    uint32_t   rev;       /**< bumped by every change drawn         */
    uint32_t   opened;    /**< lists opened, for the Dial's list    */
} t = { .press = ROW_NONE };  /**< The list state. */

/** @brief Marks the list's picture changed. */
static void touched(void) { ++t.rev; }

uint32_t copy_pick_revision(void) { return t.rev; }

void copy_pick_close(void)
{
    if (t.open) {
        t.open  = false;
        t.press = ROW_NONE;
        touched();
    }
}

void copy_pick_reset(void)
{
    copy_pick_close();
    t.guard_s = 0.0f;
}

/** @brief Closes the list after a press on a row or off it: its box spends
 *         the next presses. */
static void close_spending(void)
{
    t.guard_s    = (float)COPY_PICK_GUARD_MS / 1000.0f;
    t.guard_view = t.view;
    t.guard_rect = t.rect;
    copy_pick_close();
}

void copy_pick_tick(float dt_s)
{
    if (t.guard_s > 0.0f) {
        t.guard_s = (dt_s < t.guard_s) ? t.guard_s - dt_s : 0.0f;
    }
}

bool copy_pick_spends(copy_pick_view_t view, const touch_event_t *evt)
{
    return evt != NULL && evt->type == TOUCH_EVENT_DOWN && t.guard_s > 0.0f
           && t.guard_view == view
           && gfx_rect_contains(t.guard_rect, evt->point.x, evt->point.y);
}

bool copy_pick_open_in(copy_pick_view_t view)
{
    return t.open && t.view == view;
}

int copy_pick_index(void) { return t.open ? (int)t.index : -1; }

void copy_pick_cancel(void)
{
    if (t.press != ROW_NONE) {
        t.press = ROW_NONE;
        touched();
    }
}

/**
 * @brief The box for an anchor: under it, else above it, else against the
 *        nearer edge of @p bounds, centered on it across and kept inside.
 * @param anchor The cell or key.
 * @param bounds Where the box may stand.
 * @return The box.
 */
static gfx_rect_t place(gfx_rect_t anchor, gfx_rect_t bounds)
{
    int x = anchor.x + anchor.w / 2 - BOX_W / 2;
    if (x + BOX_W > bounds.x + bounds.w) {
        x = bounds.x + bounds.w - BOX_W;
    }
    if (x < bounds.x) {
        x = bounds.x;
    }
    int y = anchor.y + anchor.h + GAP;
    if (y + BOX_H > bounds.y + bounds.h) {
        y = anchor.y - GAP - BOX_H;
    }
    if (y < bounds.y) {
        y = bounds.y;
    }
    if (y + BOX_H > bounds.y + bounds.h) {
        y = bounds.y + bounds.h - BOX_H;
    }
    return gfx_rect_make(x, y, BOX_W, BOX_H);
}

bool copy_pick_open(copy_pick_view_t view, const outbind_t *b, uint8_t index,
                    gfx_rect_t anchor, gfx_rect_t bounds)
{
    if (b == NULL || outbind_copy_ch(b, index) == 0u) {
        return false;
    }
    t.open  = true;
    t.view  = view;
    t.rect  = place(anchor, bounds);
    t.index = index;
    t.board = b->board;
    t.proto = b->proto;
    t.ch    = outbind_copy_ch(b, index);
    t.press = ROW_NONE;
    ++t.opened;
    touched();
    return true;
}

void copy_pick_follow(copy_pick_view_t view, const outbind_t *b, bool read)
{
    if (b == NULL || !copy_pick_open_in(view)) {
        return;
    }
    if (!read || b->board != t.board || b->proto != t.proto
        || outbind_copy_ch(b, t.index) != t.ch) {
        copy_pick_close();
    }
}

gfx_rect_t copy_pick_rect(void)
{
    return t.open ? t.rect : gfx_rect_make(0, 0, 0, 0);
}

gfx_rect_t copy_pick_row(unsigned row)
{
    if (!t.open || row >= COPY_PICK_ROWS) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    const int top = t.rect.y + PAD + TITLE_H;
    if (row == COPY_PICK_REMOVE) {
        return gfx_rect_make(t.rect.x + PAD, top + 2 * ROW_H,
                             COLS * ROW_W, ROW_H);
    }
    return gfx_rect_make(t.rect.x + PAD + (int)(row % COLS) * ROW_W,
                         top + (int)(row / COLS) * ROW_H, ROW_W, ROW_H);
}

/**
 * @brief Whether row @p row takes a press: REMOVE, the pin's own channel
 *        and every channel no other copy has.
 * @param b   The binding.
 * @param row The row.
 * @return true when row @p row takes a press
 */
static bool row_free(const outbind_t *b, unsigned row)
{
    if (row == COPY_PICK_REMOVE) {
        return true;
    }
    const uint8_t user = outbind_copy_user(b, (uint8_t)(row + 1u));
    return user == OUTBIND_PINS || user == t.index;
}

/**
 * @brief The row under a point.
 * @param x The point's column.
 * @param y Its row.
 * @return The row, or ROW_NONE
 */
static int row_at(int x, int y)
{
    for (unsigned k = 0; k < COPY_PICK_ROWS; ++k) {
        if (gfx_rect_contains(copy_pick_row(k), x, y)) {
            return (int)k;
        }
    }
    return ROW_NONE;
}

copy_pick_act_t copy_pick_event(const touch_event_t *evt, const outbind_t *b,
                                outbind_t *out)
{
    if (!t.open || evt == NULL) {
        return COPY_PICK_PASS;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!gfx_rect_contains(t.rect, x, y)) {
            /* A press off the list closes it and is spent on that. */
            close_spending();
            return COPY_PICK_TAKEN;
        }
        const int row = row_at(x, y);
        t.press = (row != ROW_NONE && b != NULL && row_free(b, (unsigned)row))
                      ? row : ROW_NONE;
        t.press_id = evt->point.id;
        touched();
        return COPY_PICK_TAKEN;
    }
    if (evt->type != TOUCH_EVENT_UP || t.press == ROW_NONE
        || evt->point.id != t.press_id) {
        return COPY_PICK_TAKEN;
    }
    const int was = t.press;
    t.press = ROW_NONE;
    touched();
    if (!touch_event_is_tap_up(evt) || row_at(x, y) != was) {
        return COPY_PICK_TAKEN;     /* the finger left the row */
    }
    const uint8_t index = t.index;
    bool write = false;
    if (b != NULL && out != NULL && b->board == t.board
        && outbind_copy_ch(b, index) != 0u) {
        *out = *b;
        if (was == (int)COPY_PICK_REMOVE) {
            out->pins[OUTBIND_PROTO_COPY] &= ~((uint32_t)1u << index);
            outbind_copy_settle(out);
            write = true;
        } else if ((uint8_t)(was + 1) != outbind_copy_ch(b, index)) {
            write = outbind_set_copy_ch(out, index, (uint8_t)(was + 1));
        }
    }
    close_spending();
    return write ? COPY_PICK_WRITE : COPY_PICK_TAKEN;
}

void copy_pick_draw(gfx_canvas_t *c, const outbind_t *b)
{
    if (!t.open || b == NULL) {
        return;
    }
    ui_choice_list(c, t.rect);
    char text[32];
    const outbind_pin_t *pins = outbind_pins(b->board);
    snprintf(text, sizeof(text), TR(OUT_COPY_TITLE),
             (pins != NULL) ? (unsigned)pins[t.index].gpio : 0u);
    gfx_text(c, t.rect.x + PAD + 8, t.rect.y + PAD + 4, text,
             &gfx_font_10x20, UI_TEXT_DIM, 1);
    const uint8_t now = outbind_copy_ch(b, t.index);
    for (unsigned k = 0; k < COPY_PICK_ROWS; ++k) {
        const gfx_rect_t r = copy_pick_row(k);
        if (k == COPY_PICK_REMOVE) {
            snprintf(text, sizeof(text), "%s", TR(OUT_COPY_REMOVE));
        } else {
            snprintf(text, sizeof(text), TR(OUT_COPY_CH), (unsigned)k + 1u);
        }
        if (row_free(b, k)) {
            ui_choice_row(c, r, text, k != COPY_PICK_REMOVE && now == k + 1u,
                          t.press == (int)k);
        } else {
            /* Another pin copies it: shown, and not offered. */
            const gfx_font_t *f = ui_choice_text_font(r.h, r.w - 24, text);
            gfx_text(c, r.x + 12, r.y + (r.h - gfx_text_height(f, 1)) / 2,
                     text, f, UI_TEXT_FAINT, 1);
        }
    }
}

bool copy_pick_focus(ui_focus_list_t *out, const outbind_t *b)
{
    if (out == NULL || b == NULL || !t.open) {
        return false;
    }
    /* A list of its own at every opening: the Dial focus starts on the pin
     * channel, not on the row the last list ended on. */
    out->list = 0x43500000u + (t.opened & 0xFFFFu);
    for (unsigned k = 0; k < COPY_PICK_ROWS; ++k) {
        if (!row_free(b, k)) {
            continue;
        }
        char name[16];
        if (k == COPY_PICK_REMOVE) {
            snprintf(name, sizeof(name), "%s", TR(OUT_COPY_REMOVE));
        } else {
            snprintf(name, sizeof(name), TR(OUT_COPY_CH), (unsigned)k + 1u);
        }
        if (k + 1u == outbind_copy_ch(b, t.index)) {
            out->start = out->count;
        }
        (void)ui_focus_add(out, copy_pick_row(k), name);
    }
    return true;
}
