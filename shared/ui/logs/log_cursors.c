/**
 * @file
 * @brief LOGS' two cursors: their rows, the line under the plot that names
 *        them, and the other cursor and both tags on the plot.  log_cards.c
 *        draws the figures, log_grab.c takes the finger.  See log_cursors.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "log_cursors.h"
#include "log_cursors_test.h"
#include "log_meas.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_graph_int.h"
#include "log_table_int.h"
#include "log_compare_int.h"

void lv_cursors_reset(void)
{
    s.cursor_alt = -1;
    s.cursor_b = false;
    s.knob_acc = 0;
    s.analysis = false;
    s.grab = false;
    lv_cards_reset();
    lv_layout();
}

bool lv_two_cursors(void)
{
    /* A comparison has one cursor, on the reference's rows. */
    return s.have_data && s.cursor_alt >= 0 && s.cursor >= 0
           && !(lc_shown() && !lt_shown());
}

int log_viewer_cursor_a(void)
{
    if (!s.have_data) {
        return -1;
    }
    return (s.cursor_b && s.cursor_alt >= 0) ? s.cursor_alt : s.cursor;
}

int log_viewer_cursor_b(void)
{
    if (!lv_two_cursors()) {
        return -1;
    }
    return s.cursor_b ? s.cursor : s.cursor_alt;
}

bool log_viewer_moves_b(void)
{
    return lv_two_cursors() && s.cursor_b;
}

/**
 * @brief Row @p row's place on the x axis, in words: the x column's value
 *        and unit on an XY graph, the time on a file with a time column.
 * @param row  The row.
 * @param out  Takes the words.
 * @param n    Bytes at @p out.
 */
static void x_text(int row, char *out, size_t n)
{
    char num[16];
    if (lg_on() && !lg.time) {
        ui_fmt(num, sizeof(num), s.data.value[0][row], 0);
        snprintf(out, n, "%s%s", num, s.data.field[0].unit);
    } else {
        ui_fmt(num, sizeof(num), s.data.time[row], 3);
        snprintf(out, n, "%ss", num);
    }
}

/**
 * @brief The distance B less A in words, in x_text()'s unit and decimals.
 * @param a    Cursor A's row.
 * @param b    Cursor B's row.
 * @param out  Takes the words.
 * @param n    Bytes at @p out.
 */
static void dx_text(int a, int b, char *out, size_t n)
{
    char num[16];
    if (lg_on() && !lg.time) {
        ui_fmt(num, sizeof(num), s.data.value[0][b] - s.data.value[0][a], 0);
        snprintf(out, n, "%s%s", num, s.data.field[0].unit);
    } else {
        ui_fmt(num, sizeof(num), s.data.time[b] - s.data.time[a], 3);
        snprintf(out, n, "%ss", num);
    }
}

/**
 * @brief The cursors' line of a graph or plot: one cursor's x and row, or
 *        A, B and B-A.  The table's line is lt_footer_line()'s.
 * @param out  Takes the line; not NULL.
 * @param n    Bytes at @p out, 1 or more.
 */
static void cursors_line(char *out, size_t n)
{
    out[0] = '\0';
    if (!s.have_data) {
        return;
    }
    const int ci = (s.cursor >= 0 && s.cursor < s.data.count) ? s.cursor : 0;
    if (lc_shown() && !lt_shown()) {
        /* A comparison: the x of its one cursor (lc_cursor_text()). */
        lc_cursor_text(out, n);
        return;
    }
    if (!lv_two_cursors()) {
        if (lg_cursor_line(out, n)) {
            /* The graph's x and row. */
        } else if (s.data.time_name[0] != '\0') {
            snprintf(out, n, TR(LOG_AT_TIME), (double)s.data.time[ci],
                     ci + 1, s.data.count);
        } else {
            /* No time column, so the x axis is the row number.  Say that
             * rather than printing a seconds value that is really an
             * index. */
            snprintf(out, n, TR(LOG_AT_ROW), ci + 1, s.data.count);
        }
        return;
    }
    const int a = log_viewer_cursor_a();
    const int b = log_viewer_cursor_b();
    if (!(lg_on() && !lg.time) && s.data.time_name[0] == '\0') {
        snprintf(out, n, TR(LOG_CURSORS_ROWS), a + 1, b + 1, b - a);
        return;
    }
    char ta[40];
    char tb[40];
    char td[40];
    x_text(a, ta, sizeof(ta));
    x_text(b, tb, sizeof(tb));
    dx_text(a, b, td, sizeof(td));
    double hz = 0.0;
    if (!(lg_on() && !lg.time) && log_meas_time(&s.data, a, b, NULL, &hz)) {
        char f[24];
        log_meas_text(f, sizeof(f), hz, "Hz");
        snprintf(out, n, TR(LOG_CURSORS_HZ), ta, tb, td, f);
        return;
    }
    snprintf(out, n, TR(LOG_CURSORS), ta, tb, td);
}

void log_viewer_readout(char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return;
    }
    out[0] = '\0';
    if (s.have_data && !lt_footer_line(out, n)) {
        cursors_line(out, n);
    }
}

/** @brief The line under the plot of the frame being drawn, and its left
 *         end: kept out of the stack of the draw, which the table's line
 *         reaches through its build. */
static char g_line[160];
static int g_line_left = PV_X + PV_W;  /**< g_line's left end, px */

void lv_readout_prepare(void)
{
    g_line[0] = '\0';
    if (s.have_data && !lt_footer_line(g_line, sizeof(g_line))) {
        cursors_line(g_line, sizeof(g_line));
    }
    g_line_left = PV_X + PV_W - gfx_text_width(LV_FONT_FINE, g_line, 1);
}

void lv_draw_readout(gfx_canvas_t *c)
{
    gfx_text(c, g_line_left, PV_LABEL_Y, g_line, LV_FONT_FINE, UI_TEXT_DIM,
             1);
}

bool lv_label_fits(int tx, int w)
{
    return tx + w + 8 <= g_line_left;
}

int lv_readout_left(void)
{
    return g_line_left;
}

int lv_row_x(int row)
{
    if (!s.have_data || row < 0 || row >= s.data.count) {
        return -1;
    }
    if (lg_on() && !lg.time) {
        return lg_drawn(row) ? lg.px[row] : -1;
    }
    if (lg_time_on()) {
        const int col = lg_time_col(row);
        return (col >= 0) ? PV_X + col : -1;
    }
    if (s.win_n <= 1 || row < s.win0 || row >= s.win0 + s.win_n) {
        return -1;
    }
    return PV_X + (int)(((long)(row - s.win0) * (PV_W - 1)) / (s.win_n - 1));
}

void lv_cursor_box(gfx_canvas_t *c, gfx_rect_t r, const char *word,
                   bool moved)
{
    gfx_color_t ink = UI_TEXT;
    if (moved) {
        const gfx_color_t fill = ui_fill_of(UI_ACCENT);
        gfx_fill_rect(c, r.x, r.y, r.w, r.h, fill);
        ink = ui_fill_ink(fill);
    } else {
        gfx_fill_rect(c, r.x, r.y, r.w, r.h, UI_PANEL_SUNK);
        gfx_draw_rect(c, r.x, r.y, r.w, r.h, UI_TEXT_DIM);
    }
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 1, r.w, r.h - 2), word,
                LV_FONT_FINE, ink, 1, GFX_ALIGN_CENTER);
}

/**
 * @brief The side of the plot a row lies beyond.
 * @param row  The row.
 * @return -1 left of the plot, 1 right of it, 0 on it.
 */
static int beyond_plot(int row)
{
    if (lv_row_x(row) >= 0) {
        return 0;
    }
    const bool left = lg_time_on() ? lg_time_colf(row) < 0.0f : row < s.win0;
    return left ? -1 : 1;
}

gfx_rect_t lv_tag_rect(bool moved, int plot_h, int *beyond)
{
    const int foot = PV_Y + plot_h;
    const int off = beyond_plot(moved ? s.cursor : s.cursor_alt);
    if (beyond != NULL) {
        *beyond = off;
    }
    if (off != 0) {
        /* Two beyond one edge: the one at rest over the one moved. */
        const int up = (!moved && beyond_plot(s.cursor) == off) ? 2 : 1;
        return gfx_rect_make((off < 0) ? PV_X : PV_X + PV_W - UI_TAP_MIN,
                             foot - up * UI_TAP_MIN, UI_TAP_MIN, UI_TAP_MIN);
    }
    const int w = moved ? LV_TAG_MOVED_W : LG_TAG_W;
    int x = lv_row_x(moved ? s.cursor : s.cursor_alt) - w / 2;
    x = (x < PV_X) ? PV_X : (x > PV_X + PV_W - w) ? PV_X + PV_W - w : x;
    return gfx_rect_make(x, foot - 1 - LG_TAG_H - LG_TICK_H - 2, w, LG_TAG_H);
}

/**
 * @brief Draw a cursor's tag: `<A>` for the one moved, `A` for the one at
 *        rest; at the plot's edge `<A` or `A>`.
 * @param c       The canvas.
 * @param moved   The cursor moved, else the one at rest.
 * @param plot_h  The traces' height, px.
 */
static void draw_tag(gfx_canvas_t *c, bool moved, int plot_h)
{
    int beyond = 0;
    gfx_rect_t r = lv_tag_rect(moved, plot_h, &beyond);
    const char letter = (moved == s.cursor_b) ? 'B' : 'A';
    char word[4] = { letter, '\0', '\0', '\0' };
    if (beyond != 0) {
        /* Centered in the 48 x 48px that take a press for it. */
        r = gfx_rect_make((beyond < 0) ? r.x : r.x + r.w - LV_TAG_EDGE_W,
                          r.y + (r.h - LG_TAG_H) / 2, LV_TAG_EDGE_W,
                          LG_TAG_H);
        word[0] = (beyond < 0) ? '<' : letter;
        word[1] = (beyond < 0) ? letter : '>';
    } else if (moved) {
        word[0] = '<';
        word[1] = letter;
        word[2] = '>';
    }
    if (!moved && beyond == 0) {
        /* Under the other's tag it stands over it. */
        int other = 0;
        const gfx_rect_t m = lv_tag_rect(true, plot_h, &other);
        if (other == 0 && r.x < m.x + m.w + 2 && m.x < r.x + r.w + 2) {
            r.y = (int16_t)(r.y - LG_TAG_H - 2);
        }
    }
    lv_cursor_box(c, r, word, moved);
}

void lv_draw_cursor_pair(gfx_canvas_t *c, int plot_h)
{
    if (!lv_two_cursors()) {
        return;
    }
    const int xo = lv_row_x(s.cursor_alt);
    if (xo >= 0) {
        /* Dashed, so it reads apart from the grid and the cursor moved. */
        for (int y = PV_Y; y < PV_Y + plot_h; y += LG_DASH + LG_GAP) {
            const int h = (y + LG_DASH > PV_Y + plot_h) ? PV_Y + plot_h - y
                                                        : LG_DASH;
            gfx_vline(c, xo, y, h, LV_CURSOR_COL);
        }
    }
    draw_tag(c, false, plot_h);
    draw_tag(c, true, plot_h);
}
