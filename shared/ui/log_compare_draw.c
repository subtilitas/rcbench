/**
 * @file log_compare_draw.c
 * @brief LOGS' comparison drawn: the files' chips, each file's line in its
 *        colour and pattern with its number at the line's right end, the
 *        cursor, the matched range, the quantity's scale and the x
 *        labels; QUANTITY and the cursor's line in the footer; the COMPARE
 *        panel and its choice list of files.  See log_compare_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "log_compare.h"
#include "log_sweep.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_compare_int.h"

/** @brief Per pixel column, a time file's lowest and highest row. */
static int16_t g_span[PV_W][2];
/** @brief Per pixel column, a gap or an empty cell ends there: the column
 *         does not reach the one before it. */
static bool g_break[PV_W];

/**
 * @brief The decimals a value of a scale from @p lo to @p hi needs.
 * @param lo  The scale's foot.
 * @param hi  Its top.
 * @return 0 to 3: 3 under a width of 1, none from 100 on.
 */
static int decimals_of(float lo, float hi)
{
    const float w = fabsf(hi - lo);
    return (w < 1.0f) ? 3 : (w < 10.0f) ? 2 : (w < 100.0f) ? 1 : 0;
}

/**
 * @brief The quantity's value and unit, in the decimals of its scale;
 *        "--" for no value.
 * @param out  Takes the text.
 * @param n    Bytes at @p out.
 * @param v    The value.
 */
static void value_text(char *out, size_t n, float v)
{
    if (!isfinite(v) || lc.qty < 0) {
        snprintf(out, n, "--");
        return;
    }
    char num[16];
    ui_fmt(num, sizeof(num), v, decimals_of(lc.ylo, lc.yhi));
    snprintf(out, n, "%s%s", num, s.data.field[lc.qty].unit);
}

/**
 * @brief Cut @p txt at its end until it is at most @p w px wide in
 *        @p font.
 * @param txt   The text; cut in place.
 * @param w     The width, px.
 * @param font  The face.
 */
static void cut_to(char *txt, int w, const gfx_font_t *font)
{
    size_t n = strlen(txt);
    while (n > 0u && gfx_text_width(font, txt, 1) > w) {
        txt[--n] = '\0';
    }
    while (n > 0u && txt[n - 1u] == ' ') {
        txt[--n] = '\0';
    }
}

/**
 * @brief File @p f's colour, faint while switched off.
 * @param f  The file.
 * @return the colour.
 */
static gfx_color_t file_col(int f)
{
    return lc.slot[f].off ? UI_TEXT_FAINT : lc_color(f);
}

/**
 * @brief A sample of file @p f's line, @p w px long from (@p x, @p y).
 * @param c  The canvas.
 * @param x  Its left.
 * @param y  Its row.
 * @param w  Its length.
 * @param f  The file.
 */
static void swatch(gfx_canvas_t *c, int x, int y, int w, int f)
{
    const gfx_color_t col = file_col(f);
    for (int i = 0; i < w; ++i) {
        if (lc_pattern_on(f, i)) {
            gfx_fill_rect(c, x + i, y, 1, (f == 0) ? 2 : 1, col);
        }
    }
}

/**
 * @brief File @p f's name in the legend: the servo's name and the run's
 *        note from its `info` cell, else the file's name.
 * @param f    The file.
 * @param out  Takes the text.
 * @param n    Bytes at @p out.
 * @return true when it is the `info` cell's, the file's name then on the
 *         chip's second line.
 */
static bool legend_name(int f, char *out, size_t n)
{
    const log_info_t *in = &lc.slot[f].info;
    if (lc.slot[f].has_info && (in->dut[0] != '\0' || in->note[0] != '\0')) {
        snprintf(out, n, "%s%s%s", in->dut,
                 (in->dut[0] != '\0' && in->note[0] != '\0') ? " " : "",
                 in->note);
        return true;
    }
    snprintf(out, n, "%s", lc.slot[f].name);
    return false;
}

/**
 * @brief A warning tag: "!" on the warning colour, LG_TAG_W x LG_TAG_H.
 * @param c  The canvas.
 * @param x  Its left.
 * @param y  Its top.
 */
static void warn_tag(gfx_canvas_t *c, int x, int y)
{
    gfx_fill_rect(c, x, y, LG_TAG_W, LG_TAG_H, UI_WARN);
    gfx_text_in(c, gfx_rect_make(x, y + 1, LG_TAG_W, LG_TAG_H - 2), "!",
                LV_FONT_FINE, UI_BG, 1, GFX_ALIGN_CENTER);
}

/** @brief The 4 chips, a file each: its number, a sample of its line, its
 *         name, and the value at the cursor; a file switched off dim, an
 *         empty slot's chip NONE. */
static void draw_chips(gfx_canvas_t *c)
{
    char line[64];
    char num[12];
    const float cx = lc_cursor_x();
    for (int f = 0; f < lc_files(); ++f) {
        const gfx_rect_t chip = LG_SLOT(f);
        const lc_slot_t *sl = &lc.slot[f];
        gfx_fill_chamfer_rect(c, chip.x, chip.y, chip.w, chip.h,
                              UI_CHAMFER_SM, UI_PANEL);
        snprintf(num, sizeof(num), "%d", f + 1);
        if (!sl->used) {
            gfx_text(c, chip.x + 8, chip.y + 12, num, LV_FONT_LABEL,
                     UI_TEXT_FAINT, 1);
            gfx_text(c, chip.x + 32, chip.y + 12, TR(LOG_CMP_NONE),
                     LV_FONT_LABEL, UI_TEXT_FAINT, 1);
            continue;
        }
        const gfx_color_t col = file_col(f);
        gfx_fill_rect(c, chip.x, chip.y, 5, chip.h, col);
        gfx_text(c, chip.x + 10, chip.y + 2, num, LV_FONT_LABEL, col, 1);
        swatch(c, chip.x + 24, chip.y + 12, 24, f);
        const bool cell = legend_name(f, line, sizeof(line));
        /* The chip's top right stays free: the "!" tag, or the guide's
         * badge (help_logs.c). */
        cut_to(line, chip.w - 60 - LC_CHIP_FREE, LV_FONT_LABEL);
        gfx_text_in(c, gfx_rect_make(chip.x + 54, chip.y + 2,
                                     chip.w - 60 - LC_CHIP_FREE, 20),
                    line, LV_FONT_LABEL, sl->off ? UI_TEXT_FAINT : UI_TEXT, 1,
                    GFX_ALIGN_LEFT);
        if (sl->differ != 0u) {
            warn_tag(c, chip.x + chip.w - LG_TAG_W - 4, chip.y + 3);
        }
        if (cell) {
            snprintf(line, sizeof(line), "%s", sl->name);
            cut_to(line, 96, LV_FONT_FINE);
            gfx_text_in(c, gfx_rect_make(chip.x + 10, chip.y + 25, 96, 16),
                        line, LV_FONT_FINE, UI_TEXT_FAINT, 1,
                        GFX_ALIGN_LEFT);
        }
        /* File 1's value ends short of the guide's badge (help_logs.c). */
        const int vw = chip.w - 110 - ((f == 0) ? LC_CHIP_FREE : 8);
        const int row = (f == 0) ? s.cursor : lc_row_near(f, cx);
        value_text(line, sizeof(line), lc_value(f, row));
        cut_to(line, vw, LV_FONT_LABEL);
        gfx_text_in(c, gfx_rect_make(chip.x + 110, chip.y + 22, vw, 20),
                    line, LV_FONT_LABEL, col, 1, GFX_ALIGN_RIGHT);
    }
}

/**
 * @brief Plot a pixel of file @p f's line where its pattern is on: 2px
 *        tall for the reference.
 * @param c    The canvas.
 * @param f    The file.
 * @param x    The column.
 * @param y    The row.
 * @param col  Its colour.
 */
static void dot(gfx_canvas_t *c, int f, int x, int y, gfx_color_t col)
{
    if (!lc_pattern_on(f, x - PV_X)) {
        return;
    }
    gfx_fill_rect(c, x, y, 1, (f == 0 && y + 1 < PV_Y + PV_H) ? 2 : 1, col);
}

/**
 * @brief A step of file @p f's line from (@p x0, @p y0) to (@p x1, @p y1).
 * @param c    The canvas.
 * @param f    The file.
 * @param x0   Its start.
 * @param y0   Its start's row.
 * @param x1   Its end.
 * @param y1   Its end's row.
 * @param col  Its colour.
 */
static void join(gfx_canvas_t *c, int f, int x0, int y0, int x1, int y1,
                 gfx_color_t col)
{
    const int dx = (x1 > x0) ? x1 - x0 : x0 - x1;
    const int dy = (y1 > y0) ? y0 - y1 : y1 - y0;
    const int sx = (x0 < x1) ? 1 : -1;
    const int sy = (y0 < y1) ? 1 : -1;
    int err = dx + dy;
    for (;;) {
        dot(c, f, x0, y0, col);
        if (x0 == x1 && y0 == y1) {
            break;
        }
        const int e2 = 2 * err;
        if (e2 >= dy) {
            err += dy;
            x0 += sx;
        }
        if (e2 <= dx) {
            err += dx;
            y0 += sy;
        }
    }
}

/** @brief The rightmost point a file's line reached, for its number. */
typedef struct {
    int x;   /**< its column, -1 for none */
    int y;   /**< its row                 */
} lc_end_t;

/**
 * @brief Keep (@p x, @p y) when it lies right of @p end.
 * @param end  The rightmost point so far.
 * @param x    The column.
 * @param y    The row.
 */
static void reach(lc_end_t *end, int x, int y)
{
    if (x > end->x) {
        end->x = x;
        end->y = y;
    }
}

/**
 * @brief An XY file's lines: each trace's rows joined in the file's order
 *        by the single file's rule (log_link_step()), a row that turns
 *        (LOG_ROW_TURN) from the row before it; a trace of points (STEPS'
 *        verifies) and every point of STEPS as points.
 * @param c    The canvas.
 * @param f    The file.
 * @param end  Takes the rightmost point.
 */
static void draw_xy(gfx_canvas_t *c, int f, lc_end_t *end)
{
    const gfx_color_t col = file_col(f);
    const log_data_t *d = lc_data(f);
    const log_trace_t *traces = (f == 0) ? lg.mk.trace : lc.slot[f].trace;
    const bool dots = s.preset == LOG_PRESET_RUDDR_STEPS;
    log_link_t lk;
    log_link_start(&lk);
    for (int i = 0; i < d->count; ++i) {
        const int t = lc_trace_of(f, i);
        const float v = lc_value(f, i);
        const bool value = isfinite(v) && isfinite(lc_x(f, i));
        const int from = log_link_step(&lk, i, lc_row_bits(f, i), value);
        if (t == (int)LOG_TRACE_NONE || t >= LOG_TRACES_MAX || !value) {
            continue;
        }
        const int x = lc_x_px(lc_x(f, i));
        const int y = lc_y_px(v);
        if (dots || traces[t].points) {
            gfx_fill_rect(c, x - LG_DOT / 2, y - LG_DOT / 2, LG_DOT, LG_DOT,
                          col);
        } else if (from >= 0) {
            join(c, f, lc_x_px(lc_x(f, from)), lc_y_px(lc_value(f, from)), x,
                 y, col);
        } else {
            dot(c, f, x, y, col);
        }
        reach(end, x, y);
    }
}

/**
 * @brief Widen pixel column @p x's span to take row @p y.
 * @param x  The column, from the plot's left.
 * @param y  The row.
 */
static void span_take(int x, int y)
{
    if (x < 0 || x >= PV_W) {
        return;
    }
    if (g_span[x][0] == PV_EMPTY) {
        g_span[x][0] = (int16_t)y;
        g_span[x][1] = (int16_t)y;
    } else if (y < g_span[x][0]) {
        g_span[x][0] = (int16_t)y;
    } else if (y > g_span[x][1]) {
        g_span[x][1] = (int16_t)y;
    }
}

/**
 * @brief Whether the step in time to row @p i of file @p f breaks its
 *        line: longer than the larger of 3 median row intervals and 0.5s.
 * @param f  The file.
 * @param i  The row, 1 on.
 * @return true for a gap.
 */
static bool gap_before(int f, int i)
{
    const log_data_t *d = lc_data(f);
    return lg_gap_in(d, lg_gap_ms(d), i);
}

/**
 * @brief A time file's line, by the rule of the single file's graph
 *        (log_graph_time.c, spans_of()): each row's value in its column,
 *        the columns between two rows on the line that joins them, unless
 *        a gap or a cell without a number lies between; then each column
 *        reaches the one before it, but across such a break, so a rise
 *        steeper than its run is a line and not a row of dots.
 * @param c    The canvas.
 * @param f    The file.
 * @param end  Takes the rightmost point.
 */
static void draw_time(gfx_canvas_t *c, int f, lc_end_t *end)
{
    const gfx_color_t col = file_col(f);
    const log_data_t *d = lc_data(f);
    for (int x = 0; x < PV_W; ++x) {
        g_span[x][0] = PV_EMPTY;
        g_span[x][1] = PV_EMPTY;
        g_break[x] = false;
    }
    int px0 = -1;
    int py0 = 0;
    bool broken = false;
    for (int i = 0; i < d->count; ++i) {
        const float v = lc_value(f, i);
        if (!isfinite(v)) {
            px0 = -1;
            broken = true;
            continue;
        }
        const int x = lc_x_px(lc_x(f, i)) - PV_X;
        const int y = lc_y_px(v);
        const bool joined = px0 >= 0 && !gap_before(f, i);
        if (joined && x > px0 + 1) {
            /* The columns between two rows take the line between them. */
            for (int k = px0 + 1; k < x; ++k) {
                span_take(k, py0 + (y - py0) * (k - px0) / (x - px0));
            }
        } else if (!joined && (px0 >= 0 || broken) && x != px0) {
            /* A gap or an empty cell: the column of this row joins none
             * before it. */
            g_break[x] = true;
        }
        span_take(x, y);
        broken = false;
        px0 = x;
        py0 = y;
        reach(end, PV_X + x, y);
    }
    for (int x = 1; x < PV_W; ++x) {
        int16_t *sp = g_span[x];
        const int16_t *pv = g_span[x - 1];
        if (sp[0] == PV_EMPTY || pv[0] == PV_EMPTY || g_break[x]) {
            continue;
        }
        if (sp[0] > pv[1]) {
            sp[0] = pv[1];
        } else if (sp[1] < pv[0]) {
            sp[1] = pv[0];
        }
    }
    const int thick = (f == 0) ? 2 : 1;
    for (int x = 0; x < PV_W; ++x) {
        if (g_span[x][0] == PV_EMPTY || !lc_pattern_on(f, x)) {
            continue;
        }
        for (int t = 0; t < thick && x + t < PV_W; ++t) {
            gfx_vline(c, PV_X + x + t, g_span[x][0],
                      g_span[x][1] - g_span[x][0] + 1, col);
        }
    }
}

/**
 * @brief Whether a number's box at (@p x, @p y) meets one placed before.
 * @param box  The boxes placed: their left and top.
 * @param n    How many.
 * @param x    The box's left.
 * @param y    Its top.
 * @return true when they overlap.
 */
static bool meets(const int box[LC_FILES][2], int n, int x, int y)
{
    for (int i = 0; i < n; ++i) {
        if (x < box[i][0] + LC_NUM_W && box[i][0] < x + LC_NUM_W
            && y < box[i][1] + LC_NUM_H && box[i][1] < y + LC_NUM_H) {
            return true;
        }
    }
    return false;
}

/**
 * @brief File @p f's number on a box of its colour at its line's right
 *        end, inside the plot; moved down, or up at the plot's foot, a box
 *        at a time while it meets a number placed before.
 * @param c    The canvas.
 * @param f    The file.
 * @param end  The line's rightmost point.
 * @param box  The boxes placed; this one is added.
 * @param n    How many; counted up.
 */
static void draw_number(gfx_canvas_t *c, int f, const lc_end_t *end,
                        int box[LC_FILES][2], int *n)
{
    if (end->x < 0) {
        return;
    }
    char num[12];
    snprintf(num, sizeof(num), "%d", f + 1);
    int x = end->x + 3;
    int y = end->y - LC_NUM_H / 2;
    x = (x > PV_X + PV_W - LC_NUM_W) ? end->x - 3 - LC_NUM_W : x;
    y = (y < PV_Y) ? PV_Y : (y > PV_Y + PV_H - LC_NUM_H) ? PV_Y + PV_H
                                                             - LC_NUM_H : y;
    const int step = (y + 2 * (LC_NUM_H + 2) > PV_Y + PV_H) ? -(LC_NUM_H + 2)
                                                            : LC_NUM_H + 2;
    for (int k = 0; k < LC_FILES && meets(box, *n, x, y); ++k) {
        y += step;
    }
    box[*n][0] = x;
    box[*n][1] = y;
    ++*n;
    gfx_fill_rect(c, x, y, LC_NUM_W, LC_NUM_H, file_col(f));
    gfx_text_in(c, gfx_rect_make(x, y + 1, LC_NUM_W, LC_NUM_H - 2), num,
                LV_FONT_FINE, UI_BG, 1, GFX_ALIGN_CENTER);
}

/**
 * @brief A figure at the plot's left edge on a box of the plot's
 *        background.
 * @param c    The canvas.
 * @param y    Its top.
 * @param txt  The figure.
 */
static void edge_label(gfx_canvas_t *c, int y, const char *txt)
{
    const int w = gfx_text_width(LV_FONT_FINE, txt, 1);
    gfx_fill_rect(c, PV_X, y - 1, w + 6, 18, UI_PANEL_SUNK);
    gfx_text(c, PV_X + 3, y, txt, LV_FONT_FINE, UI_TEXT_DIM, 1);
}

/** @brief The quantity's name and its scale's top at the plot's top left,
 *         its foot at the bottom left. */
static void draw_scale(gfx_canvas_t *c)
{
    char v[24];
    char txt[64];
    if (lc.qty < 0 || lc.qty >= s.data.n_fields || lc.qty >= LOG_MAX_SERIES) {
        return;
    }
    value_text(v, sizeof(v), lc.yhi);
    snprintf(txt, sizeof(txt), "%s %s", s.data.field[lc.qty].name, v);
    edge_label(c, PV_Y + 2, txt);
    value_text(v, sizeof(v), lc.ylo);
    edge_label(c, PV_Y + PV_H - 18, v);
}

/** @brief The x labels under the plot: the x column's unit on an XY
 *         file, seconds from the first row on a time file. */
static void draw_x_labels(gfx_canvas_t *c)
{
    char t[16 + LOG_UNIT_MAX];
    char num[16];
    const float step = (lc.xhi - lc.xlo) / PV_DIV_X;
    const int d = (step >= 10.0f) ? 0 : (step >= 1.0f) ? (lg.time ? 1 : 0)
                  : (step >= 0.1f) ? 2 : 3;
    for (int i = 0; i <= PV_DIV_X; ++i) {
        ui_fmt(num, sizeof(num), lc.xlo + (lc.xhi - lc.xlo) * (float)i
                                              / PV_DIV_X, d);
        snprintf(t, sizeof(t), "%s%s", num,
                 lg.time ? (lg_has_time(&s.data) ? "s" : "")
                         : s.data.field[0].unit);
        const int x = PV_X + (PV_W - 1) * i / PV_DIV_X;
        const int w = gfx_text_width(LV_FONT_FINE, t, 1);
        int tx = x - w / 2;
        tx = (tx < PV_X) ? PV_X : (tx + w > PV_X + PV_W) ? PV_X + PV_W - w : tx;
        gfx_text(c, tx, PV_PANEL.y + PV_PANEL.h + 4, t, LV_FONT_FINE,
                 UI_TEXT_FAINT, 1);
    }
}

/** @brief The matched range as a bar under the plot; with no range every
 *         file covers, the words at the plot's foot. */
static void draw_matched(gfx_canvas_t *c)
{
    if (lc.matched) {
        const int a = lc_x_px(lc.mlo);
        const int b = lc_x_px(lc.mhi);
        gfx_fill_rect(c, a, PV_POS_Y, b - a + 1, PV_POS_H, UI_ACCENT);
        return;
    }
    const char *txt = TR(LOG_CMP_NO_COMMON);
    const int w = gfx_text_width(LV_FONT_FINE, txt, 1);
    const int x = PV_X + PV_W - w - 6;
    const int y = PV_Y + PV_H - 18;
    gfx_fill_rect(c, x - 3, y - 1, w + 6, 18, UI_PANEL_SUNK);
    gfx_text(c, x, y, txt, LV_FONT_FINE, UI_WARN, 1);
}

/** @brief The cursor: a line at its x and a point on each file shown at
 *         its row nearest that x. */
static void draw_cursor(gfx_canvas_t *c)
{
    const float cx = lc_cursor_x();
    if (!isfinite(cx)) {
        return;
    }
    const int x = lc_x_px(cx);
    gfx_vline(c, x, PV_Y, PV_H, UI_TEXT_DIM);
    for (int f = LC_FILES - 1; f >= 0; --f) {
        if (!lc.slot[f].used || lc.slot[f].off) {
            continue;
        }
        const int row = (f == 0) ? s.cursor : lc_row_near(f, cx);
        const float v = lc_value(f, row);
        if (isfinite(v)) {
            gfx_fill_circle(c, lc_x_px(lc_x(f, row)), lc_y_px(v), 4,
                            lc_color(f));
        }
    }
}

void lc_render(gfx_canvas_t *c)
{
    draw_chips(c);
    if (lg.tabbed) {
        ui_tabs_render(&lg.tabs, c);
    }
    ui_panel(c, PV_PANEL, NULL, UI_ACCENT);
    gfx_canvas_t band;
    for (int by = 0; by < PV_H; by += PV_BAND) {
        const int rows = (PV_H - by > PV_BAND) ? PV_BAND : PV_H - by;
        gfx_canvas_init(&band, lv_plot.band, PV_W, rows, PV_W);
        gfx_clear(&band, UI_PANEL_SUNK);
        lv_grid_band(&band, PV_Y + by, rows);
        gfx_blit(c, PV_X, PV_Y + by, lv_plot.band, PV_W, rows, PV_W);
    }
    lc_end_t ends[LC_FILES];
    /* The reference last, on top. */
    for (int f = LC_FILES - 1; f >= 0; --f) {
        ends[f].x = -1;
        ends[f].y = 0;
        if (!lc.slot[f].used || lc.slot[f].off || lc_data(f) == NULL) {
            continue;
        }
        if (lg.time) {
            draw_time(c, f, &ends[f]);
        } else {
            draw_xy(c, f, &ends[f]);
        }
    }
    draw_cursor(c);
    int box[LC_FILES][2];
    int placed = 0;
    for (int f = 0; f < LC_FILES; ++f) {
        draw_number(c, f, &ends[f], box, &placed);
    }
    draw_matched(c);
    draw_scale(c);
    draw_x_labels(c);
}

void lc_cursor_text(char *line, size_t n)
{
    const float x = lc_cursor_x();
    if (lg.time && !lg_has_time(&s.data)) {
        /* No time column: the x is the row's number. */
        snprintf(line, n, TR(LOG_CMP_AT_ROW), s.cursor + 1);
        return;
    }
    const int d = lg.time ? 2 : decimals_of(lc.xlo, lc.xhi) > 0 ? 1 : 0;
    char num[16];
    char v[16 + LOG_UNIT_MAX];
    ui_fmt(num, sizeof(num), x, d);
    snprintf(v, sizeof(v), "%s%s", num,
             lg.time ? "s" : s.data.field[0].unit);
    snprintf(line, n, "%s %s",
             lg.time ? s.data.time_name : s.data.field[0].name, v);
}

bool lc_unreadable_text(char *line, size_t n)
{
    for (int f = 0; f < LC_FILES; ++f) {
        const log_data_t *d = lc_data(f);
        if (d != NULL && d->unparsed_cells > 0) {
            snprintf(line, n, TR(LOG_CMP_UNREADABLE), f + 1,
                     d->unparsed_cells);
            return true;
        }
    }
    return false;
}

void lc_render_footer(gfx_canvas_t *c)
{
    ui_button_font(c, LC_QTY, TR(LOG_QUANTITY), UI_PANEL_HI,
                   lc.press == LC_PRESS_QTY, true, LV_FONT_LABEL);
    char line[96];
    char warn[64];
    /* One line in the footer's middle, or two of 24px with the cells that
     * did not read under it, as the single file's footer. */
    const bool two = lc_unreadable_text(warn, sizeof(warn));
    const int w = LV_R - 140 - 8 - LC_LINE_X;
    lc_cursor_text(line, sizeof(line));
    gfx_text_in(c, gfx_rect_make(LC_LINE_X, FOOT_Y + (two ? 4 : (FOOT_H - 20)
                                                              / 2), w, 20),
                line, LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);
    if (two) {
        gfx_text_in(c, gfx_rect_make(LC_LINE_X, FOOT_Y + 28, w, 20), warn,
                    LV_FONT_LABEL, UI_WARN, 1, GFX_ALIGN_LEFT);
    }
}

bool log_compare_unreadable_line(char *out, size_t n)
{
    return out != NULL && n > 0u && lc_shown()
           && lc_unreadable_text(out, n);
}

bool log_compare_cursor_line(char *out, size_t n)
{
    if (out == NULL || n == 0u || !lc_shown()) {
        return false;
    }
    lc_cursor_text(out, n);
    return true;
}

/* ------------------------------------------------------------ the panel */

/**
 * @brief The words of the conditions slot @p f does not share with the
 *        reference.
 * @param f    The slot.
 * @param out  Takes them, "" for none.
 * @param n    Bytes at @p out.
 */
static void differ_text(int f, char *out, size_t n)
{
    out[0] = '\0';
    const unsigned d = lc.slot[f].differ;
    if (d == 0u) {
        return;
    }
    snprintf(out, n, "%s %s%s%s%s%s", TR(LOG_CMP_UNLIKE),
             (d & LC_DIFF_METER) ? TR(LOG_CMP_DIFF_METER) : "",
             ((d & LC_DIFF_METER) && (d & (LC_DIFF_ANGLE | LC_DIFF_VOLT)))
                 ? ", " : "",
             (d & LC_DIFF_ANGLE) ? TR(LOG_CMP_DIFF_ANGLE) : "",
             ((d & LC_DIFF_ANGLE) && (d & LC_DIFF_VOLT)) ? ", " : "",
             (d & LC_DIFF_VOLT) ? TR(LOG_CMP_DIFF_VOLT) : "");
}

/**
 * @brief A row of the panel: the file's number, a sample of its line, its
 *        name and date on the first line, the servo's name, the note and
 *        the conditions it does not share with the reference on the
 *        second; REFERENCE on row 1, NONE on an empty row.
 * @param c  The canvas.
 * @param f  The row's slot.
 */
static void draw_row(gfx_canvas_t *c, int f)
{
    const gfx_rect_t r = LC_ROW(f);
    const lc_slot_t *sl = &lc.slot[f];
    if (f >= lc_files()) {
        /* RUDDER AUTO's tabs hold the fourth chip's place. */
        ui_choice_face_locked(c, r, "");
        return;
    }
    if (f == 0) {
        gfx_fill_chamfer_rect(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM,
                              UI_PANEL_HI);
    } else {
        ui_choice_face(c, r, "", lc.press == LC_PRESS_ROW && lc.press_at == f,
                       lc.picking == f);
    }
    char num[12];
    snprintf(num, sizeof(num), "%d", f + 1);
    gfx_text(c, r.x + 12, r.y + 6, num, LV_FONT_LABEL, lc_color(f), 1);
    swatch(c, r.x + 32, r.y + 16, 32, f);
    if (!sl->used) {
        gfx_text(c, r.x + 80, r.y + 6, TR(LOG_CMP_NONE), LV_FONT_LABEL,
                 UI_TEXT_FAINT, 1);
        return;
    }
    char line[96];
    snprintf(line, sizeof(line), "%s   %s", sl->name, sl->date);
    cut_to(line, 560, LV_FONT_LABEL);
    gfx_text_in(c, gfx_rect_make(r.x + 80, r.y + 6, 560, 20), line,
                LV_FONT_LABEL, UI_TEXT, 1, GFX_ALIGN_LEFT);
    if (f == 0) {
        gfx_text_in(c, gfx_rect_make(r.x + r.w - 212, r.y + 6, 200, 20),
                    TR(LOG_CMP_REF), LV_FONT_LABEL, UI_TEXT_DIM, 1,
                    GFX_ALIGN_RIGHT);
    }
    snprintf(line, sizeof(line), "%s   %s", sl->info.dut, sl->info.note);
    cut_to(line, 520, LV_FONT_LABEL);
    gfx_text_in(c, gfx_rect_make(r.x + 80, r.y + 30, 520, 20), line,
                LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);
    differ_text(f, line, sizeof(line));
    gfx_text_in(c, gfx_rect_make(r.x + 608, r.y + 30, r.w - 608 - 44, 20),
                line, LV_FONT_LABEL, UI_WARN, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief The choice list's row @p i on screen.
 * @param c  The canvas.
 * @param i  The row on screen.
 */
static void draw_pick_row(gfx_canvas_t *c, int i)
{
    const int r = lc.pick_scroll + i;
    if (r >= lc.n_pick) {
        return;
    }
    const gfx_rect_t box = LC_PICK_ROW(i);
    const bool pressed = lc.press == LC_PRESS_PICK && lc.press_at == r
                         && !lc.dragged;
    const lc_pick_t p = lc.pick[r];
    const lc_slot_t *sl = &lc.slot[lc.picking];
    switch (p.kind) {
    case LC_PICK_NONE:
        ui_choice_row(c, box, TR(LOG_CMP_NONE), !sl->used, pressed);
        return;
    case LC_PICK_NEWER:
        ui_choice_row(c, box, TR(LOG_CMP_NEWER), false, pressed);
        return;
    case LC_PICK_OLDER:
        ui_choice_row(c, box, TR(LOG_CMP_OLDER), false, pressed);
        return;
    default:
        break;
    }
    const log_viewer_file_t *e = &lc.files[p.index];
    const bool chosen = sl->used && strcmp(sl->name, e->name) == 0;
    ui_choice_row(c, box, "", chosen, pressed);
    log_viewer_row_t t;
    log_viewer_row_text(e, &t);
    gfx_text_in(c, gfx_rect_make(box.x + 12, box.y + (box.h - 28) / 2,
                                 box.w - 24 - 176, 28),
                e->name, UI_FONT_HEAD, chosen ? UI_ACCENT : UI_TEXT, 1,
                GFX_ALIGN_LEFT);
    gfx_text_in(c, gfx_rect_make(box.x + box.w - 12 - 160,
                                 box.y + (box.h - 20) / 2, 160, 20),
                t.date, LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_RIGHT);
}

/** @brief The choice list over the panel; a line under NONE when the
 *         folder holds no other file of the kind. */
static void draw_pick(gfx_canvas_t *c)
{
    const gfx_rect_t list = lc_pick_box();
    if (lc.n_pick == 1) {
        /* NONE alone, and a line under it that says why. */
        ui_choice_list(c, gfx_rect_make(list.x, list.y, list.w,
                                        list.h + UI_CHOICE_ROW_H));
        const gfx_rect_t box = LC_PICK_ROW(1);
        gfx_text_in(c, gfx_rect_make(box.x + 12, box.y + 18, box.w - 24, 20),
                    TR(LOG_CMP_NO_FILES), LV_FONT_LABEL, UI_TEXT_DIM, 1,
                    GFX_ALIGN_LEFT);
    } else {
        ui_choice_list(c, list);
    }
    for (int i = 0; i < LC_PICK_ROWS; ++i) {
        draw_pick_row(c, i);
    }
}

void lc_render_panel(gfx_canvas_t *c)
{
    if (!lc.panel || !lg_on()) {
        return;
    }
    const gfx_rect_t p = LC_PANEL;
    gfx_fill_rect(c, p.x, p.y, p.w, p.h, UI_BG);
    ui_panel(c, p, TR(LOG_CMP_TITLE), UI_ACCENT);
    for (int f = 0; f < LC_FILES; ++f) {
        draw_row(c, f);
    }
    char msg[LV_MSG_MAX];
    (void)log_compare_message(msg, sizeof(msg));
    gfx_text_in(c, gfx_rect_make(LC_MSG_X, LC_MSG_Y, LC_DONE.x - 8 - LC_MSG_X,
                                 24),
                msg, LV_FONT_BODY, UI_WARN, 1, GFX_ALIGN_LEFT);
    ui_button_font(c, LC_DONE, TR(LOG_CMP_DONE), UI_PANEL_HI,
                   lc.press == LC_PRESS_DONE, true, LV_FONT_LABEL);
    if (lc.picking >= 0) {
        draw_pick(c);
    }
}
