/**
 * @file
 * @brief The display node's graph screen without hardware (node_gview.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_gview.h"

#include "node_temp.h"
#include "node_text.h"
#include "node_ui.h"
#include "nui.h"
#include "ui_theme.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

/** @brief The colours, those of the rpn mock-up. @{ */
#define C_BG    NUI_C_BG               /**< the screen */
#define C_BAND  NUI_C_BAND             /**< the top bar */
#define C_CARD  NUI_C_CARD             /**< cards, graph, empty tiles */
#define C_EDGE  NUI_C_EDGE             /**< their edges */
#define C_TEXT  NUI_C_TEXT             /**< text */
#define C_WARN  NUI_C_WARN             /**< what cannot be read */
#define C_DIM   NUI_C_DIM              /**< second texts */
#define C_GRID  NUI_C_LINE             /**< gridlines */
#define C_VOLT  nui_color(UI_C_VOLT)   /**< volts */
#define C_AMP   nui_color(UI_C_CURR)   /**< amperes */
#define C_WATT  nui_color(UI_C_POWER)  /**< watts */
#define C_TEMP  nui_color(UI_C_TEMP)   /**< a temperature */
#define C_OK    nui_color(UI_C_OK)     /**< a panel is linked */
#define C_FILL  gfx_lerp(C_CARD, C_AMP, 44)  /**< the current's fill */
/** @} */

/** @brief The cards' colours, NV_Q_* order. */
static const uint8_t k_q_color[NV_Q_N] = { UI_C_VOLT, UI_C_CURR, UI_C_POWER };
/** @brief The cards' units, NV_Q_* order. */
static const char *const k_unit[NV_Q_N] = { "V", "A", "W" };

/** @brief A colour stop of the tiles. */
typedef struct {
    int32_t mdeg;  /**< the stop, m°C */
    uint8_t role;  /**< its colour, ui_color_id_t */
} heat_stop_t;

/** @brief The tiles' colour stops, by the panel's roles: blue 24C, green
 *  35C, amber 50C, red 70C. */
static const heat_stop_t k_heat[4] = {
    { 24000, UI_C_POWER },
    { 35000, UI_C_OK },
    { 50000, UI_C_WARN },
    { 70000, UI_C_DANGER },
};

/**
 * @brief @p num / @p den rounded half away from zero.
 * @param num The numerator.  @param den The denominator, above 0.
 * @return The quotient.
 */
static int64_t div_round(int64_t num, int64_t den)
{
    return num >= 0 ? (num + den / 2) / den : -((-num + den / 2) / den);
}

/**
 * @brief @p v clamped to @p lo .. @p hi.
 * @param v The value.  @param lo The lowest.  @param hi The highest.
 * @return The clamped value.
 */
static int64_t clamp64(int64_t v, int64_t lo, int64_t hi)
{
    return v < lo ? lo : v > hi ? hi : v;
}

void ngv_fill(ngv_model_t *m, const ng_t *g)
{
    if (m == NULL || g == NULL) {
        return;
    }
    (void)ng_columns(g, NGV_COLS, m->col);
    ng_axes(g, &m->ax);
    m->peak = ng_peak(g, NGV_COLS, &m->peak_ma, &m->peak_col);
    m->clock_ds = ng_clock_ds(g);
    m->cells = ng_cells(g);
    m->totals = ng_totals(g, &m->mwh, &m->mah);
}

size_t ngv_fmt_card(int q, int32_t v, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    int len = 0;
    if (q == NV_Q_V) {
        const int64_t c = clamp64(div_round(v, 10), 0, 9999);
        len = snprintf(buf, n, "%d.%02d", (int)(c / 100), (int)(c % 100));
    } else if (q == NV_Q_A) {
        const int64_t d = div_round(v, 100);    /* 0.1A */
        if (d > -1000 && d < 1000) {
            const int64_t a = d < 0 ? -d : d;
            len = snprintf(buf, n, "%s%d.%d", d < 0 ? "-" : "", (int)(a / 10),
                           (int)(a % 10));
        } else {
            len = snprintf(buf, n, "%d", (int)clamp64(div_round(v, 1000), -9999, 9999));
        }
    } else if (q == NV_Q_W) {
        len = snprintf(buf, n, "%d", (int)clamp64(div_round(v, 1000), -9999, 99999));
    } else {
        return 0u;
    }
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

size_t ngv_fmt_wh(int64_t mwh, char *buf, size_t n)
{
    if (buf == NULL || n < 12u) {
        return 0u;
    }
    const int64_t c = div_round(clamp64(mwh, 0, 9999990), 10);   /* 0.01Wh */
    const int len = snprintf(buf, n, "%d.%02dWh", (int)(c / 100), (int)(c % 100));
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

size_t ngv_fmt_ah(int64_t mah, char *buf, size_t n)
{
    if (buf == NULL || n < 12u) {
        return 0u;
    }
    const int64_t c = clamp64(mah, -999999, 999999);
    const int64_t a = c < 0 ? -c : c;
    const int len = snprintf(buf, n, "%s%d.%03dAh", c < 0 ? "-" : "",
                             (int)(a / 1000), (int)(a % 1000));
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

/**
 * @brief One channel between two stops, truncated.
 * @param a  The lower stop's, 0 to 255.
 * @param b  The upper stop's, 0 to 255.
 * @param u  How far from the lower, m°C.
 * @param span  The stops' distance, m°C.
 * @return The channel: 0 or more, so the division rounds down.
 */
static int between(uint32_t a, uint32_t b, int64_t u, int64_t span)
{
    return (int)(((int64_t)a * (span - u) + (int64_t)b * u) / span);
}

gfx_color_t ngv_heat(int32_t mdeg)
{
    int k = 1;
    while (k < 3 && mdeg > k_heat[k].mdeg) {
        ++k;
    }
    const heat_stop_t *lo = &k_heat[k - 1];
    const heat_stop_t *hi = &k_heat[k];
    const int64_t span = hi->mdeg - lo->mdeg;
    const int64_t u = clamp64((int64_t)mdeg - lo->mdeg, 0, span);
    const uint32_t a = ui_theme_rgb24(UI_THEME_DARK, (ui_color_id_t)lo->role);
    const uint32_t b = ui_theme_rgb24(UI_THEME_DARK, (ui_color_id_t)hi->role);
    return GFX_RGB(between(a >> 16, b >> 16, u, span),
                   between((a >> 8) & 0xFFu, (b >> 8) & 0xFFu, u, span),
                   between(a & 0xFFu, b & 0xFFu, u, span));
}

size_t ngv_fmt_temp(int32_t mdeg, char *buf, size_t n)
{
    if (buf == NULL || n < 8u) {
        return 0u;
    }
    const int c = (int)clamp64(div_round(mdeg, 1000), -999, 999);
    const int len = snprintf(buf, n, "%dC", c);
    return len > 0 && (size_t)len < n ? (size_t)len : 0u;
}

const gfx_font_t *ngv_tile_font(const char *t)
{
    if (gfx_text_width(&gfx_font_10x20, t, 1) <= NGV_TILE_W - 4) {
        return &gfx_font_10x20;
    }
    if (gfx_text_width(&gfx_font_8x16, t, 1) <= NGV_TILE_W - 4) {
        return &gfx_font_8x16;
    }
    return &gfx_font_6x12;
}

const char *ngv_title(const ngv_model_t *m)
{
    return m != NULL && m->name[0] != '\0' ? m->name : "RPN";
}

int32_t ngv_grid_step(int32_t a_top)
{
    if (a_top <= 50000) {
        return 10000;
    }
    if (a_top <= 100000) {
        return 25000;
    }
    if (a_top <= 200000) {
        return 50000;
    }
    return 100000;
}

void ngv_view_init(ngv_view_t *v)
{
    if (v != NULL) {
        memset(v, 0, sizeof *v);
        v->link = -1;
    }
}

/* ------------------------------------------------------------ top bar */

/**
 * @brief The name, at 8 x 16 or, when wider than its room, 6 x 12.
 * @param c The canvas.  @param m The model.
 */
static void draw_name(gfx_canvas_t *c, const ngv_model_t *m)
{
    const char *no = ns_text_unread(m->lang, m->unread);
    const char *t = no != NULL ? no : ngv_title(m);
    gfx_fill_rect(c, 0, 0, NGV_CHIP_X - 2, NGV_BAR_H, C_BAND);
    const gfx_font_t *f = gfx_text_width(&gfx_font_8x16, t, 1) <= NGV_NAME_W
                          ? &gfx_font_8x16 : &gfx_font_6x12;
    gfx_text_in(c, gfx_rect_make(NGV_NAME_X, 2, NGV_NAME_W, 16), t, f,
                no != NULL ? C_WARN : C_TEXT, 1, GFX_ALIGN_LEFT);
}

/**
 * @brief The LIGHT chip's place: the chip when the model has one, else
 *        the bar's own colour.
 * @param c The canvas.  @param ch The chip.
 */
static void draw_chip(gfx_canvas_t *c, const ngv_chip_t *ch)
{
    gfx_fill_rect(c, NGV_CHIP_X - 2, 0, NGV_CLOCK_X - NGV_CHIP_X, NGV_BAR_H,
                  C_BAND);
    if (!ch->show) {
        return;
    }
    gfx_fill_round_rect(c, NGV_CHIP_X, NGV_CHIP_Y, NGV_CHIP_W, NGV_CHIP_H, 3,
                        ch->face);
    gfx_text_in(c, gfx_rect_make(NGV_CHIP_X, NGV_CHIP_Y, NGV_CHIP_W, NGV_CHIP_H),
                ch->text, &gfx_font_6x12, ch->ink, 1, GFX_ALIGN_CENTER);
}

/**
 * @brief The run clock.
 * @param c The canvas.  @param t Its text.
 */
static void draw_clock(gfx_canvas_t *c, const char *t)
{
    gfx_fill_rect(c, NGV_CLOCK_X, 0, NGV_LINK_X - NGV_CLOCK_X, NGV_BAR_H, C_BAND);
    (void)gfx_text(c, NGV_CLOCK_X, 2, t, &gfx_font_8x16, C_TEXT, 1);
}

/**
 * @brief The link mark and the cells.
 * @param c The canvas.  @param linked A panel is linked.
 * @param cells The cells' text, "" none.
 */
static void draw_link_cells(gfx_canvas_t *c, bool linked, const char *cells)
{
    gfx_fill_rect(c, NGV_LINK_X, 0, 320 - NGV_LINK_X, NGV_BAR_H, C_BAND);
    if (linked) {
        gfx_fill_circle(c, NGV_LINK_X + 4, 10, 4, C_OK);
    } else {
        gfx_draw_circle(c, NGV_LINK_X + 4, 10, 4, C_DIM);
    }
    gfx_text_in(c, gfx_rect_make(NGV_LINK_X + 12, 2, NGV_CELLS_R - NGV_LINK_X - 12,
                                 16), cells, &gfx_font_8x16, C_DIM, 1,
                GFX_ALIGN_RIGHT);
}

/* -------------------------------------------------------------- cards */

/**
 * @brief A value card: its box, the value right-aligned, the unit.
 * @param c The canvas.  @param q NV_Q_*.  @param t The value's text.
 */
static void draw_card(gfx_canvas_t *c, int q, const char *t)
{
    const int y = NGV_CARD_Y + q * NGV_CARD_P;
    nui_card(c, gfx_rect_make(NGV_CARD_X, y, NGV_CARD_W, NGV_CARD_H), C_CARD, C_EDGE);
    gfx_text_in(c, gfx_rect_make(NGV_CARD_X + 2, y + 3, NGV_VAL_R - NGV_CARD_X - 2,
                                 28), t, &gfx_font_16x28, nui_color(k_q_color[q]), 1,
                GFX_ALIGN_RIGHT);
    (void)gfx_text(c, NGV_VAL_R + 2, y + 5, k_unit[q], &gfx_font_12x24,
                   nui_color(k_q_color[q]), 1);
}

/* -------------------------------------------------------------- graph */

/**
 * @brief A current on the plot's height.
 * @param ax The axes.  @param ma The current, mA.
 * @return The row, NGV_PY0 to NGV_PY1.
 */
static int y_of_a(const ng_axes_t *ax, int64_t ma)
{
    const int64_t span = (int64_t)ax->a_top - ax->a_bot;
    const int64_t y = NGV_PY1 - div_round((ma - ax->a_bot) * (NGV_PY1 - NGV_PY0),
                                          span > 0 ? span : 1);
    return (int)clamp64(y, NGV_PY0, NGV_PY1);
}

/**
 * @brief A power on the plot's height: the current axis scaled by
 *        a_top / w_top.
 * @param ax The axes.  @param w The power, W.
 * @return The row.
 */
static int y_of_w(const ng_axes_t *ax, int32_t w)
{
    if (ax->w_top <= 0) {
        return y_of_a(ax, 0);
    }
    return y_of_a(ax, (int64_t)w * ax->a_top / ax->w_top);
}

/**
 * @brief A voltage on its own scale.
 * @param ax The axes.  @param mv The voltage, mV.
 * @return The row.
 */
static int y_of_v(const ng_axes_t *ax, int32_t mv)
{
    const int64_t span = (int64_t)ax->v_top - ax->v_bot;
    const int64_t y = NGV_PY0 + div_round(((int64_t)ax->v_top - mv) * (NGV_PY1 - NGV_PY0),
                                          span > 0 ? span : 1);
    return (int)clamp64(y, NGV_PY0, NGV_PY1);
}

/**
 * @brief A checksum of what the graph shows (FNV-1a over its values).
 * @param m The model.
 * @return The checksum.
 */
static uint32_t graph_sum(const ngv_model_t *m)
{
    uint32_t h = 2166136261u;
    const int32_t head[8] = { m->ax.a_top, m->ax.a_bot, m->ax.v_top, m->ax.v_bot,
                              m->ax.w_top, m->peak ? 1 : 0, m->peak_ma,
                              m->peak_col };
    const uint8_t *p = (const uint8_t *)head;
    for (size_t i = 0; i < sizeof head; ++i) {
        h = (h ^ p[i]) * 16777619u;
    }
    p = (const uint8_t *)m->col;
    for (size_t i = 0; i < sizeof m->col; ++i) {
        h = (h ^ p[i]) * 16777619u;
    }
    return h;
}

/**
 * @brief A series as a line from column to column, over its gaps.
 * @param c The canvas.  @param m The model.  @param which 0 current,
 *        1 power, 2 voltage.  @param col The colour.  @param thick Two
 *        rows instead of one.
 */
static void series(gfx_canvas_t *c, const ngv_model_t *m, int which,
                   gfx_color_t col, bool thick)
{
    int px = -1;
    int py = 0;
    for (int k = 0; k < NGV_COLS; ++k) {
        const ng_col_t *e = &m->col[k];
        const int32_t v = which == 0 ? e->a : which == 1 ? e->w : e->v;
        if (v == NG_NONE) {
            px = -1;
            continue;
        }
        const int y = which == 0 ? y_of_a(&m->ax, v)
                    : which == 1 ? y_of_w(&m->ax, v) : y_of_v(&m->ax, v);
        const int x = NGV_PX0 + k;
        if (px >= 0) {
            gfx_line(c, px, py, x, y, col);
            if (thick) {
                gfx_line(c, px, py - 1, x, y - 1, col);
            }
        } else {
            gfx_pixel(c, x, y, col);
        }
        px = x;
        py = y;
    }
}

/**
 * @brief The PEAK: a down triangle on the column's height and its text
 *        above, kept inside the box.
 * @param c The canvas.  @param m The model.
 */
static void draw_peak(gfx_canvas_t *c, const ngv_model_t *m)
{
    const int x = NGV_PX0 + m->peak_col;
    const int y = y_of_a(&m->ax, m->peak_ma);
    for (int r = 0; r < 4; ++r) {
        gfx_hline(c, x - 3 + r, y - 5 + r, 7 - 2 * r, C_TEXT);
    }
    char t[16];
    (void)snprintf(t, sizeof t, ns_text(m->lang, NS_TX_PEAK), (int)div_round(m->peak_ma, 1000));
    const int tw = gfx_text_width(&gfx_font_6x12, t, 1);
    int tx = x - tw + 6;
    tx = (int)clamp64(tx, NGV_GX + 46, NGV_GX + NGV_GW - 2 - tw);
    int ty = y - 18;
    ty = ty < NGV_GY + 2 ? NGV_GY + 2 : ty;
    (void)gfx_text(c, tx, ty, t, &gfx_font_6x12, C_TEXT, 1);
}

/**
 * @brief The graph: box, grid, fill, the three lines, PEAK, legend.
 * @param c The canvas.  @param m The model.
 */
static void draw_graph(gfx_canvas_t *c, const ngv_model_t *m)
{
    nui_card(c, gfx_rect_make(NGV_GX, NGV_GY, NGV_GW, NGV_GH), C_CARD, C_EDGE);
    const ng_axes_t *ax = &m->ax;
    const int32_t step = ngv_grid_step(ax->a_top);
    for (int32_t a = 0; a <= ax->a_top; a += step) {
        const int y = y_of_a(ax, a);
        gfx_hline(c, NGV_GX + 1, y, NGV_GW - 2, C_GRID);
        char t[12];
        (void)snprintf(t, sizeof t, "%d", (int)(a / 1000));
        (void)gfx_text(c, NGV_GX + 3, y + 1, t, &gfx_font_6x12, C_DIM, 1);
    }
    const int zero = y_of_a(ax, 0);
    for (int k = 0; k < NGV_COLS; ++k) {
        if (m->col[k].a == NG_NONE) {
            continue;
        }
        const int y = y_of_a(ax, m->col[k].a);
        const int top = y < zero ? y : zero;
        const int h = (y < zero ? zero - y : y - zero) + 1;
        gfx_vline(c, NGV_PX0 + k, top, h, C_FILL);
    }
    series(c, m, 0, C_AMP, true);
    series(c, m, 1, C_WATT, false);
    if (ax->v_top > 0) {
        series(c, m, 2, C_VOLT, false);
    }
    if (m->peak && m->peak_ma >= NGV_PEAK_MIN_MA) {
        draw_peak(c, m);
    }
    (void)gfx_text(c, NGV_GX + 4, NGV_GY + 3, "5s", &gfx_font_6x12, C_DIM, 1);
    (void)gfx_text(c, NGV_GX + 22, NGV_GY + 3, "A", &gfx_font_6x12, C_AMP, 1);
    (void)gfx_text(c, NGV_GX + 32, NGV_GY + 3, "V", &gfx_font_6x12, C_VOLT, 1);
    (void)gfx_text(c, NGV_GX + 42, NGV_GY + 3, "W", &gfx_font_6x12, C_WATT, 1);
}

/* -------------------------------------------------- tiles and totals */

/**
 * @brief A temperature tile: its name and its reading on its heat colour,
 *        or "--" on the card colour without one.  The reading's digits end
 *        2px or more above the tile's foot, 2px or more under the name.
 * @param c The canvas.  @param k The tile.  @param tp Its reading.
 * @param t Its text.  @param lang RCNODE_LANG_*.
 */
static void draw_tile(gfx_canvas_t *c, int k, const ngv_temp_t *tp,
                      const char *t, uint8_t lang)
{
    const int x = NGV_TILE_X + k * NGV_TILE_P;
    if (tp->ok) {
        gfx_fill_rect(c, x, NGV_TILE_Y, NGV_TILE_W, NGV_TILE_H, ngv_heat(tp->mdeg));
    } else {
        gfx_fill_rect(c, x, NGV_TILE_Y, NGV_TILE_W, NGV_TILE_H, C_CARD);
        gfx_draw_rect(c, x, NGV_TILE_Y, NGV_TILE_W, NGV_TILE_H, C_EDGE);
    }
    const gfx_color_t ink = tp->ok ? C_BG : C_DIM;
    (void)gfx_text(c, x + 3, NGV_TILE_Y + 2, nt_name(lang, k), &gfx_font_6x12, ink, 1);
    const gfx_font_t *f = ngv_tile_font(t);
    (void)gfx_text(c, x + 3, NGV_TILE_Y + 11 + (20 - f->height) / 2, t, f, ink, 1);
}

/**
 * @brief The totals: Wh and Ah on the first line, MAX under them.
 * @param c The canvas.  @param t The three texts.
 */
static void draw_totals(gfx_canvas_t *c, char t[3][16])
{
    gfx_fill_rect(c, 0, NGV_TOT_Y, NGV_TOT_W, NGV_TOT_H, C_BG);
    (void)gfx_text(c, NGV_WH_X, NGV_TOT_Y + 2, t[0], &gfx_font_10x20, C_WATT, 1);
    (void)gfx_text(c, NGV_AH_X, NGV_TOT_Y + 2, t[1], &gfx_font_10x20, C_AMP, 1);
    (void)gfx_text(c, NGV_MAX_X, NGV_TOT_Y + 28, t[2], &gfx_font_10x20, C_TEMP, 1);
}

/**
 * @brief RESET, the foot row's right button.
 * @param c The canvas.  @param t Its label.
 */
static void draw_reset(gfx_canvas_t *c, const char *t)
{
    nui_button(c, nv_reset_rect(), t, &gfx_font_10x20, NUI_C_KEY, C_TEXT);
}

/* ------------------------------------------------------------- render */

/**
 * @brief Copy a text into a part's memory when it differs.
 * @param dst The memory.  @param n Its size.  @param src The text.
 * @return true when it differed: the part is drawn.
 */
static bool changed(char *dst, size_t n, const char *src)
{
    if (strncmp(dst, src, n) == 0) {
        return false;
    }
    const size_t len = strnlen(src, n - 1u);
    memcpy(dst, src, len);
    dst[len] = '\0';
    return true;
}

int ngv_render(ngv_view_t *v, gfx_canvas_t *c, const ngv_model_t *m)
{
    if (v == NULL || c == NULL || m == NULL) {
        return 0;
    }
    int parts = 0;
    const bool all = !v->drawn;
    if (all) {
        gfx_fill_rect(c, 0, 0, 320, 240, C_BG);
        gfx_fill_rect(c, 0, 0, 320, NGV_BAR_H, C_BAND);
        v->drawn = true;
    }
    const char *no = ns_text_unread(m->lang, m->unread);
    if (changed(v->name, sizeof v->name, no != NULL ? no : ngv_title(m)) || all) {
        draw_name(c, m);
        ++parts;
    }
    if (all || memcmp(&v->chip, &m->chip, sizeof v->chip) != 0) {
        v->chip = m->chip;
        draw_chip(c, &m->chip);
        ++parts;
    }
    char t[16];
    (void)ng_fmt_clock(m->clock_ds, t, sizeof t);
    if (changed(v->clock, sizeof v->clock, t) || all) {
        draw_clock(c, t);
        ++parts;
    }
    t[0] = '\0';
    if (m->cells > 0) {
        (void)snprintf(t, sizeof t, "%dS", m->cells);
    }
    const int8_t link = m->linked ? 1 : 0;
    if (changed(v->cells, sizeof v->cells, t) || link != v->link || all) {
        v->link = link;
        draw_link_cells(c, m->linked, t);
        ++parts;
    }
    if (changed(v->reset, sizeof v->reset, nv_text_reset(m->lang, m->linked))
        || all) {
        draw_reset(c, v->reset);
        ++parts;
    }
    for (int q = 0; q < NV_Q_N; ++q) {
        if (m->f.ok) {
            (void)ngv_fmt_card(q, m->f.val[q], t, sizeof t);
        } else {
            (void)snprintf(t, sizeof t, "--");
        }
        if (changed(v->card[q], sizeof v->card[q], t) || all) {
            draw_card(c, q, t);
            ++parts;
        }
    }
    const uint32_t sum = graph_sum(m);
    if (sum != v->graph || all) {
        v->graph = sum;
        draw_graph(c, m);
        ++parts;
    }
    bool tiles = false;
    bool have_max = false;
    int32_t max = 0;
    for (int k = 0; k < NGV_TILES; ++k) {
        const ngv_temp_t *tp = &m->temp[k];
        if (tp->ok) {
            (void)ngv_fmt_temp(tp->mdeg, t, sizeof t);
            if (!have_max || tp->mdeg > max) {
                max = tp->mdeg;
                have_max = true;
            }
        } else {
            (void)snprintf(t, sizeof t, "--");
        }
        /* The heat colour moves within a whole degree: the tile's memory
         * holds its face too. */
        const gfx_color_t face = tp->ok ? ngv_heat(tp->mdeg) : C_CARD;
        const bool new_face = face != v->tile_face[k];
        v->tile_face[k] = face;
        if (changed(v->tile[k], sizeof v->tile[k], t) || new_face || all) {
            draw_tile(c, k, tp, t, m->lang);
            tiles = true;
        }
    }
    parts += tiles ? 1 : 0;
    char tot[3][16];
    (void)ngv_fmt_wh(m->totals ? m->mwh : 0, tot[0], sizeof tot[0]);
    (void)ngv_fmt_ah(m->totals ? m->mah : 0, tot[1], sizeof tot[1]);
    char mx[12];
    if (have_max) {
        (void)ngv_fmt_temp(max, mx, sizeof mx);
    } else {
        (void)snprintf(mx, sizeof mx, "--");
    }
    (void)snprintf(tot[2], sizeof tot[2], ns_text(m->lang, NS_TX_MAX_TEMP), mx);
    bool tot_ch = all;
    for (int k = 0; k < 3; ++k) {
        tot_ch = changed(v->tot[k], sizeof v->tot[k], tot[k]) || tot_ch;
    }
    if (tot_ch) {
        draw_totals(c, tot);
        ++parts;
    }
    return parts;
}
