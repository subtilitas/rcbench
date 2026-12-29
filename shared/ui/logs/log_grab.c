/**
 * @file
 * @brief LOGS' cursors under a finger: which one a press takes, where a
 *        cursor dragged stands, what a zoom's second finger puts back, the
 *        window that follows at the plot's edge, the CURSOR key and the
 *        room the cards leave the plot.  See log_cursors.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdlib.h>

#include "log_cursors.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_graph_int.h"
#include "log_table_int.h"

/** @brief The plot's last pixel column. */
#define PV_LAST (PV_X + PV_W - 1)

int lv_traces_h(void)
{
    return lg_time_on() ? lg.plot_h : PV_H;
}

void lv_layout(void)
{
    const int h = (lv_two_cursors() && !lt_shown()) ? CARD_H : CHIP_H;
    if (s.chip_h == h) {
        return;
    }
    s.chip_h = h;
    if (!s.have_data) {
        return;
    }
    if (lg_on()) {
        lg.plot_h = PV_H - (lg.time ? lg.mk.n_strips * LG_STRIP_ROW : 0);
    }
    if (lg_on() && !lg.time) {
        lg_scale();
    } else {
        lv_compute_spans();
    }
}

void lv_swap_cursors(void)
{
    const int t = s.cursor;
    s.cursor = s.cursor_alt;
    s.cursor_alt = t;
    s.cursor_b = !s.cursor_b;
}

/**
 * @brief How far a press is from a cursor: from its line on the plot, 0 on
 *        the tag of one off the plot.
 * @param moved  The cursor moved, else the one at rest.
 * @param x      The press' column.
 * @param y      Its row.
 * @return px; -1 out of reach.
 */
static int reach_of(bool moved, int x, int y)
{
    int beyond = 0;
    const gfx_rect_t tag = lv_tag_rect(moved, lv_traces_h(), &beyond);
    if (beyond != 0) {
        return gfx_rect_contains(tag, x, y) ? 0 : -1;
    }
    const int d = abs(x - lv_row_x(moved ? s.cursor : s.cursor_alt));
    return (d <= PV_REACH) ? d : -1;
}

bool lv_press_begin(const touch_event_t *e)
{
    s.slid = false;
    s.grab = false;
    s.edge_s = 0.0f;
    s.down_x = e->point.x;
    s.press_x = e->point.x;
    s.down_cursor = s.cursor;
    s.down_alt = s.cursor_alt;
    s.down_b = s.cursor_b;
    if (!lv_two_cursors()) {
        return false;
    }
    const int m = reach_of(true, e->point.x, e->point.y);
    const int r = reach_of(false, e->point.x, e->point.y);
    if (m < 0 && r < 0) {
        return false;
    }
    if (m < 0 || (r >= 0 && r < m)) {
        lv_swap_cursors();
    }
    if (lv_row_x(s.cursor) < 0) {
        /* Its tag at the plot's edge: the window goes there. */
        lv_follow();
    }
    s.grab = true;
    s.grab_dx = (int16_t)(e->point.x - lv_row_x(s.cursor));
    if (abs(s.grab_dx) > PV_REACH) {
        s.grab_dx = 0;   /* the window moved under the finger */
    }
    return true;
}

int lv_press_col(int x)
{
    s.press_x = (int16_t)x;
    const int slop = s.grab ? PV_GRAB_SLOP : 0;
    if (!s.slid && abs(x - s.down_x) > slop) {
        s.slid = true;
        /* From where it left the slop, so the cursor does not jump. */
        s.grab_dx = (int16_t)(s.grab_dx
                              + ((x > s.down_x) ? slop : -slop));
    }
    if (!s.slid) {
        return s.grab ? -1 : x;
    }
    if (!s.grab || x <= PV_X || x >= PV_LAST) {
        return x;
    }
    const int at = x - s.grab_dx;
    return (at < PV_X) ? PV_X : (at > PV_LAST) ? PV_LAST : at;
}

void lv_press_drop(void)
{
    if (abs(s.press_x - s.down_x) <= PV_PAN_SLOP && s.down_cursor >= 0) {
        s.cursor = s.down_cursor;
        s.cursor_alt = s.down_alt;
        s.cursor_b = s.down_b;
    }
    s.grab = false;
    s.slid = false;
}

void lv_edge_tick(float dt_s)
{
    const bool held = s.view == VIEW_PLOT && s.have_data && s.pressing
                      && s.slid && !s.panning && !s.pinch && !lt_shown()
                      && s.win_n < s.data.count;
    const int dir = (s.press_x <= PV_X + PV_EDGE)       ? -1
                    : (s.press_x >= PV_LAST - PV_EDGE)  ? 1
                                                        : 0;
    if (!held || dir == 0) {
        s.edge_s = 0.0f;
        return;
    }
    const int n = ui_key_repeat(&s.edge_s, dt_s);
    if (n <= 0) {
        return;
    }
    const int step = (s.win_n > 64) ? s.win_n / 64 : 1;
    const int last = s.data.count - 1;
    int row = s.cursor + dir * n * step;
    row = (row < 0) ? 0 : (row > last) ? last : row;
    if (row != s.cursor) {
        s.cursor = row;
        lv_follow();
        log_viewer_invalidate();
    }
}

bool lv_cursor_room(void)
{
    if (!s.have_data) {
        return false;
    }
    if (!lg_on() || lg.time) {
        return s.data.count > 1;
    }
    int n = 0;
    for (int i = 0; i < s.data.count && n < 2; ++i) {
        n += lg_drawn(i) ? 1 : 0;
    }
    return n > 1;
}

/**
 * @brief The row at pixel column @p x of the plot showing.
 * @param x  The column.
 * @return a row.
 */
static int row_at(int x)
{
    if (lg_on() && !lg.time) {
        const int row = lg_row_at(x, PV_Y + PV_H / 2);
        return (row >= 0) ? row : s.cursor;
    }
    if (lg_time_on()) {
        return lg_time_row_at(x);
    }
    return s.win0 + (int)(((long)(x - PV_X) * (s.win_n - 1)) / (PV_W - 1));
}

/**
 * @brief The row beside the cursor's: the one after it, at the plot's end
 *        the one before.
 * @return a row of the plot, not the cursor's.
 */
static int row_beside(void)
{
    const int was = s.cursor;
    int row = was;
    for (int dir = 1; dir >= -1 && row == was; dir -= 2) {
        if (lg_step(dir)) {
            row = s.cursor;      /* an XY graph's next row drawn */
            s.cursor = was;
        } else if (lv_row_x(was + dir) >= 0) {
            row = was + dir;
        }
    }
    if (row == was) {
        row = (was > 0) ? was - 1 : was + 1;
    }
    return row;
}

void lv_cursor_key(void)
{
    if (lv_two_cursors()) {
        if (s.cursor_b) {
            lv_swap_cursors();
        }
        s.cursor_alt = -1;
        s.cursor_b = false;
        lv_layout();
        lv_follow();
        return;
    }
    if (!lv_cursor_room() || s.cursor < 0) {
        return;
    }
    lv_follow();
    const int xa = lv_row_x(s.cursor);
    const int off = PV_W / 4;
    int row = row_at((xa + off <= PV_LAST) ? xa + off : xa - off);
    if (row == s.cursor) {
        row = row_beside();
    }
    s.cursor_alt = s.cursor;
    s.cursor = row;
    s.cursor_b = true;
    lv_layout();
    lv_follow();
}
