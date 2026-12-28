/**
 * @file
 * @brief LOGS' two cursors: their rows, the figures of each series between
 *        them, the line under the plot that names them, the chips' lines
 *        with two cursors, and the other cursor and both tags on the plot.
 *        See log_cursors.h.
 *
 * The figures are kept for the pair of rows they were taken for and taken
 * again when a cursor moves or the data changes (lv_cursors_reset()), so a
 * frame that draws the same pair reads no row.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "log_cursors.h"
#include "log_cursors_test.h"
#include "log_span.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_graph_int.h"
#include "log_table_int.h"
#include "log_compare_int.h"

/** @brief The figures between the cursors, kept for one pair of rows. */
static struct span_cache {
    bool       ok;                        /**< taken for a and b      */
    int        a;                         /**< cursor A's row         */
    int        b;                         /**< cursor B's row         */
    bool       have[LOG_MAX_SERIES];      /**< a value was taken      */
    log_span_t sp[LOG_MAX_SERIES];        /**< per series             */
} g_span;  /**< the figures of the pair drawn last */

void lv_cursors_reset(void)
{
    s.cursor_alt = -1;
    s.cursor_b = false;
    s.knob_acc = 0;
    g_span.ok = false;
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
 * @brief Whether an XY graph draws row @p row: the figures take its rows
 *        only.
 * @param row  The row.
 * @param ctx  Unused.
 * @return true for a row of a trace.
 */
static bool drawn_row(int row, void *ctx)
{
    (void)ctx;
    return lg_drawn(row);
}

/** @brief Take the figures again when the pair of rows has changed. */
static void refresh(void)
{
    const int a = log_viewer_cursor_a();
    const int b = log_viewer_cursor_b();
    if (g_span.ok && g_span.a == a && g_span.b == b) {
        return;
    }
    const bool xy = lg_on() && !lg.time;
    for (int k = 0; k < LOG_MAX_SERIES; ++k) {
        g_span.have[k] = k < s.data.n_fields
                         && log_span_stats(s.data.value[k], a, b,
                                           xy ? drawn_row : NULL, NULL,
                                           &g_span.sp[k]);
    }
    g_span.a = a;
    g_span.b = b;
    g_span.ok = true;
}

bool log_viewer_span(int k, log_span_t *out)
{
    if (out == NULL) {
        return false;
    }
    *out = (log_span_t){ 0 };
    if (!lv_two_cursors() || k < 0 || k >= s.data.n_fields) {
        return false;
    }
    refresh();
    *out = g_span.sp[k];
    return g_span.have[k];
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

bool lv_chip_lines(int k, int decimals, char *top, size_t nt, char *low,
                   size_t nl)
{
    if (!lv_two_cursors() || k < 0 || k >= s.data.n_fields) {
        return false;
    }
    refresh();
    const char *unit = s.data.field[k].unit;
    char v[3][16];
    char t[3][64];
    const float f[3] = { g_span.sp[k].mean, g_span.sp[k].min,
                         g_span.sp[k].max };
    for (int i = 0; i < 3; ++i) {
        if (g_span.have[k]) {
            ui_fmt(v[i], sizeof(v[i]), f[i], decimals);
            snprintf(t[i], sizeof(t[i]), "%s%s", v[i], unit);
        } else {
            snprintf(t[i], sizeof(t[i]), "--");
        }
    }
    snprintf(top, nt, TR(LOG_SPAN_MEAN), t[0]);
    snprintf(low, nl, TR(LOG_SPAN_MINMAX), t[1], t[2]);
    return true;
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

/**
 * @brief A cursor's tag at the traces' foot: its letter on a box, filled
 *        in the accent colour for the cursor moved.
 * @param c       The canvas.
 * @param x       The cursor's column.
 * @param foot    The traces' last pixel row.
 * @param letter  "A" or "B".
 * @param moved   The cursor the finger moves.
 */
static void cursor_tag(gfx_canvas_t *c, int x, int foot, const char *letter,
                       bool moved)
{
    int tx = x - LG_TAG_W / 2;
    tx = (tx < PV_X) ? PV_X : (tx > PV_X + PV_W - LG_TAG_W)
                                  ? PV_X + PV_W - LG_TAG_W : tx;
    const int ty = foot - LG_TAG_H - LG_TICK_H - 2;
    const gfx_color_t fill = moved ? UI_ACCENT : UI_TEXT_DIM;
    gfx_fill_rect(c, tx, ty, LG_TAG_W, LG_TAG_H, fill);
    gfx_text_in(c, gfx_rect_make(tx, ty + 1, LG_TAG_W, LG_TAG_H - 2), letter,
                LV_FONT_FINE, ui_fill_ink(fill), 1, GFX_ALIGN_CENTER);
}

void lv_draw_cursor_pair(gfx_canvas_t *c, int plot_h)
{
    if (!lv_two_cursors()) {
        return;
    }
    const int foot = PV_Y + plot_h - 1;
    const int xo = lv_row_x(s.cursor_alt);
    if (xo >= 0) {
        /* Dashed, so it reads apart from the grid and the cursor moved. */
        for (int y = PV_Y; y < PV_Y + plot_h; y += LG_DASH + LG_GAP) {
            const int h = (y + LG_DASH > PV_Y + plot_h) ? PV_Y + plot_h - y
                                                        : LG_DASH;
            gfx_vline(c, xo, y, h, LV_CURSOR_COL);
        }
        cursor_tag(c, xo, foot, s.cursor_b ? "A" : "B", false);
    }
    const int xm = lv_row_x(s.cursor);
    if (xm >= 0) {
        cursor_tag(c, xm, foot, s.cursor_b ? "B" : "A", true);
    }
}
