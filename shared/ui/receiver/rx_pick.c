/**
 * @file
 * @brief OUTPUTS' list for a receiver output.  See rx_pick.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_pick.h"
#include "rx_pick_test.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_rx.h"
#include "rx_pass_map.h"
#include "ui_layout.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#define PAD     4                       /**< The box's margin, px. */
#define TITLE_H 28                      /**< The title's line, px. */
#define COLS    4                       /**< Channels to a row. */
#define ROW_W   92                      /**< A row's width, px. */
#define ROW_H   UI_TAP_MIN              /**< A row's height, px (48). */
#define BOX_W   (2 * PAD + COLS * ROW_W)        /**< 376px. */
/** @brief The title, four rows of channels and REVERSE with REMOVE: 276px. */
#define BOX_H   (2 * PAD + TITLE_H + 5 * ROW_H)
#define GAP     6                       /**< Anchor to box, px. */
#define ROW_NONE (-1)                   /**< No row pressed. */

/** @brief The list and its guard. */
static struct {
    bool       open;      /**< the list is up                       */
    gfx_rect_t rect;      /**< where it is                          */
    uint8_t    k;         /**< the bank channel                     */
    uint8_t    index;     /**< the pin's catalogue entry            */
    int        press;     /**< the row pressed, ROW_NONE            */
    uint8_t    press_id;  /**< the contact that pressed it          */
    float      guard_s;   /**< a closed list's box spends presses   */
    gfx_rect_t guard_rect;/**< the box                              */
    uint32_t   rev;       /**< bumped by every change drawn         */
} t = { .press = ROW_NONE };  /**< The list state. */

/** @brief Notes that what the list draws has changed. */
static void touched(void) { ++t.rev; }

uint32_t rx_pick_revision(void) { return t.rev; }

void rx_pick_close(void)
{
    if (t.open) {
        t.open = false;
        t.press = ROW_NONE;
        touched();
    }
}

void rx_pick_reset(void)
{
    rx_pick_close();
    t.guard_s = 0.0f;
}

/** @brief Closes the list: its box spends the next presses. */
static void close_spending(void)
{
    t.guard_s = (float)RX_PICK_GUARD_MS / 1000.0f;
    t.guard_rect = t.rect;
    rx_pick_close();
}

void rx_pick_tick(float dt_s)
{
    if (t.guard_s > 0.0f) {
        t.guard_s = (dt_s < t.guard_s) ? t.guard_s - dt_s : 0.0f;
    }
}

bool rx_pick_spends(const touch_event_t *evt)
{
    return evt != NULL && evt->type == TOUCH_EVENT_DOWN && t.guard_s > 0.0f
           && gfx_rect_contains(t.guard_rect, evt->point.x, evt->point.y);
}

bool rx_pick_is_open(void) { return t.open; }

int rx_pick_index(void) { return t.open ? (int)t.index : -1; }

void rx_pick_cancel(void)
{
    if (t.press != ROW_NONE) {
        t.press = ROW_NONE;
        touched();
    }
}

/**
 * @brief The box for an anchor: under it, else above it, else against the
 *        nearer edge of @p bounds, centered on it across and kept inside.
 * @param anchor The cell.
 * @param bounds Where the box may stand.
 * @return The box.
 */
static gfx_rect_t place(gfx_rect_t anchor, gfx_rect_t bounds)
{
    int x = anchor.x + anchor.w / 2 - BOX_W / 2;
    int y = anchor.y + anchor.h + GAP;

    if (x + BOX_W > bounds.x + bounds.w) {
        x = bounds.x + bounds.w - BOX_W;
    }
    if (x < bounds.x) {
        x = bounds.x;
    }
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

bool rx_pick_open(unsigned k, uint8_t index, gfx_rect_t anchor,
                  gfx_rect_t bounds)
{
    if (k >= RXP_UI_CHANNELS) {
        return false;
    }
    t.open = true;
    t.rect = place(anchor, bounds);
    t.k = (uint8_t)k;
    t.index = index;
    t.press = ROW_NONE;
    touched();
    return true;
}

gfx_rect_t rx_pick_rect(void)
{
    return t.open ? t.rect : gfx_rect_make(0, 0, 0, 0);
}

gfx_rect_t rx_pick_row(unsigned row)
{
    if (!t.open || row >= RX_PICK_ROWS) {
        return gfx_rect_make(0, 0, 0, 0);
    }
    const int top = t.rect.y + PAD + TITLE_H;
    if (row == RX_PICK_REVERSE) {
        return gfx_rect_make(t.rect.x + PAD, top + 4 * ROW_H,
                             COLS * ROW_W / 2, ROW_H);
    }
    if (row == RX_PICK_REMOVE) {
        return gfx_rect_make(t.rect.x + PAD + COLS * ROW_W / 2, top + 4 * ROW_H,
                             COLS * ROW_W / 2, ROW_H);
    }
    return gfx_rect_make(t.rect.x + PAD + (int)(row % COLS) * ROW_W,
                         top + (int)(row / COLS) * ROW_H, ROW_W, ROW_H);
}

/**
 * @brief Whether row @p row takes a press: only while the bench is SAFE, and
 *        REVERSE only for a mapped output.
 * @param row The row.
 * @return true when row @p row takes a press.
 */
static bool row_free(unsigned row)
{
    if (rxp_map_locked() != NULL) {
        return false;
    }
    if (row == RX_PICK_REVERSE) {
        return (rxp_map_get(t.k) & LINK_RP_MAP_CH) != 0u;
    }
    return true;
}

/**
 * @brief The row under a point, or ROW_NONE.
 * @param x the column, body pixels
 * @param y the line, body pixels
 * @return the row, 0 to RX_PICK_ROWS - 1, or ROW_NONE
 */
static int row_at(int x, int y)
{
    for (unsigned k = 0; k < RX_PICK_ROWS; ++k) {
        if (gfx_rect_contains(rx_pick_row(k), x, y)) {
            return (int)k;
        }
    }
    return ROW_NONE;
}

rx_pick_act_t rx_pick_event(const touch_event_t *evt)
{
    if (!t.open || evt == NULL) {
        return RX_PICK_PASS;
    }
    const int x = evt->point.x, y = evt->point.y;
    if (evt->type == TOUCH_EVENT_DOWN) {
        if (!gfx_rect_contains(t.rect, x, y)) {
            close_spending();
            return RX_PICK_TAKEN;
        }
        const int row = row_at(x, y);
        t.press = (row != ROW_NONE && row_free((unsigned)row)) ? row : ROW_NONE;
        t.press_id = evt->point.id;
        touched();
        return RX_PICK_TAKEN;
    }
    if (evt->type != TOUCH_EVENT_UP || t.press == ROW_NONE
        || evt->point.id != t.press_id) {
        return RX_PICK_TAKEN;
    }
    const int was = t.press;
    t.press = ROW_NONE;
    touched();
    if (!touch_event_is_tap_up(evt) || row_at(x, y) != was) {
        return RX_PICK_TAKEN;       /* the finger left the row */
    }
    /* ARMED since the press: the row no longer takes it. */
    if (!row_free((unsigned)was)) {
        if (rxp_map_locked() != NULL) {
            ui_action_refused(rxp_map_locked());
        }
        return RX_PICK_TAKEN;
    }
    const uint16_t now = rxp_map_get(t.k);
    uint16_t next;
    if (was == (int)RX_PICK_REMOVE) {
        next = 0u;
    } else if (was == (int)RX_PICK_REVERSE) {
        next = (uint16_t)(now ^ LINK_RP_MAP_REVERSE);
    } else {
        next = (uint16_t)((unsigned)(was + 1)
                          | (now & LINK_RP_MAP_REVERSE));
    }
    const bool write = next != now && rxp_map_set(t.k, next);
    close_spending();
    return write ? RX_PICK_WRITE : RX_PICK_TAKEN;
}

void rx_pick_draw(gfx_canvas_t *c)
{
    if (!t.open) {
        return;
    }
    char text[40];
    char name[8];
    const uint16_t now = rxp_map_get(t.k);
    const char *locked = rxp_map_locked();

    ui_choice_list(c, t.rect);
    rxp_out_name(t.k, name, sizeof(name));
    if (locked == NULL) {
        snprintf(text, sizeof(text), TR(RXP_PICK_TITLE), name);
    } else {
        snprintf(text, sizeof(text), "%s", locked);
    }
    gfx_text(c, t.rect.x + PAD + 8, t.rect.y + PAD + 4, text,
             &gfx_font_10x20,
             locked == NULL ? UI_TEXT_DIM : UI_WARN, 1);
    for (unsigned k = 0; k < RX_PICK_ROWS; ++k) {
        const gfx_rect_t r = rx_pick_row(k);
        bool chosen = false;

        if (k == RX_PICK_REMOVE) {
            snprintf(text, sizeof(text), "%s", TR(RXP_PICK_REMOVE));
        } else if (k == RX_PICK_REVERSE) {
            snprintf(text, sizeof(text), "%s", TR(RXP_PICK_REVERSE));
            chosen = (now & LINK_RP_MAP_REVERSE) != 0u;
        } else {
            snprintf(text, sizeof(text), TR(RXP_PICK_CH), k + 1u);
            chosen = (now & LINK_RP_MAP_CH) == k + 1u;
        }
        if (row_free(k)) {
            ui_choice_row(c, r, text, chosen, t.press == (int)k);
        } else {
            const gfx_font_t *f = ui_choice_text_font(r.h, r.w - 24, text);
            gfx_text(c, r.x + 12, r.y + (r.h - gfx_text_height(f, 1)) / 2,
                     text, f, UI_TEXT_FAINT, 1);
        }
    }
}
