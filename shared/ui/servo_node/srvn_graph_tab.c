/**
 * @file
 * @brief SERVO NODE's GRAPH tab, the traces it and the channel view draw,
 *        and where the GRAPH and LOG parts are (srvn_int.h).
 *
 * GRAPH: 9 tiles of 332x90px, 3 x 3, S1 top left; each the channel's
 * source, its value now, for current the peak since RESET PEAKS, and one
 * trace over the span.  Under them 10s and 60s, CURRENT, PULSE and VOLTAGE
 * as tabs, SCALE: OWN or SHARED, and RESET PEAKS.  One colour a quantity:
 * 9 colours on one plot cannot be told apart, so each channel has a tile.
 *
 * A trace joins two buckets only when the later is joined to the one
 * before it (srvn_graph.h): a lost window leaves a break.  A bucket with
 * no packet is time the stream skips (at 10 packets a second every other
 * 50ms bucket of the 10s span), and the line crosses it when the next is
 * joined; a bucket with a packet but no value of the quantity breaks the
 * line.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "ui_plot.h"
#include "ui_tabs.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

#define US_LO 800   /**< the pulse traces' bottom, µs */
#define US_HI 2200  /**< their top, µs */

/** @brief GRAPH's foot row. @{ */
#define G_SPAN_W  180  /**< 10s and 60s together, px */
#define G_QTY_X   196  /**< CURRENT, PULSE, VOLTAGE from here, px */
#define G_QTY_W   404  /**< the three together, px */
#define G_SCALE_X 608  /**< SCALE's left edge, px */
#define G_SCALE_W 192  /**< its width, px */
#define G_PEAKS_X 808  /**< RESET PEAKS' left edge, px */
/** @} */

/**
 * @brief Tab @p k of a row of @p n split 4px apart.
 * @param x The row's left.  @param w Its width.  @param n Its tabs.
 * @param k The tab.  @return Its box.
 */
static gfx_rect_t seg(int x, int w, int n, int k)
{
    const int tw = (w - (n - 1) * 4) / n;
    return gfx_rect_make(x + k * (tw + 4), SN_BTN_Y, tw, SN_BTN_H);
}

gfx_rect_t sn_gl_rect(srvn_part_t p, int k)
{
    switch (p) {
    case SRVN_P_SPAN:
        return (k >= 0 && k < (int)SRVN_SPANS)
            ? seg(SN_X0, G_SPAN_W, (int)SRVN_SPANS, k) : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_QTY:
        return (k >= 0 && k < (int)SRVN_GQS)
            ? seg(G_QTY_X, G_QTY_W, (int)SRVN_GQS, k) : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_SCALE:
        return gfx_rect_make(G_SCALE_X, SN_BTN_Y, G_SCALE_W, SN_BTN_H);
    case SRVN_P_G_PEAKS:
        return gfx_rect_make(G_PEAKS_X, SN_BTN_Y, SN_X1 - G_PEAKS_X, SN_BTN_H);
    case SRVN_P_TILE:
        return (k >= 0 && k < (int)RCNODE_SRV_CH)
            ? gfx_rect_make(SN_X0 + (k % 3) * (SN_GT_W + SN_GT_GAP),
                            SN_BODY_Y + (k / 3) * (SN_GT_H + SN_GT_GAP),
                            SN_GT_W, SN_GT_H)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_LOG_RUN:
        return gfx_rect_make(SN_X0 + 8, SN_BTN_Y, 236, SN_BTN_H);
    case SRVN_P_LOG_GRAPH:
        return gfx_rect_make(SN_X0 + 252, SN_BTN_Y, SN_LOG_W - 260, SN_BTN_H);
    case SRVN_P_LOG_PREV:
        return gfx_rect_make(SN_LOG_RX + 8, SN_BTN_Y, 150, SN_BTN_H);
    case SRVN_P_LOG_NEXT:
        return gfx_rect_make(SN_LOG_RX + 162, SN_BTN_Y, 150, SN_BTN_H);
    default:
        return sn_ext_rect(p, k);
    }
}

gfx_rect_t sn_card_key(srvn_part_t p)
{
    gfx_rect_t r = srvn_part_rect(p, 0);
    r.h = (int16_t)(r.h - SN_CARD_KEY_UP);
    return r;
}

void sn_draw_trace(gfx_canvas_t *c, gfx_rect_t r, srvn_span_t s, unsigned k,
                   srvn_q_t q, int lo, int hi, gfx_color_t ink)
{
    if (hi <= lo) {
        return;
    }
    int px = -1, py = 0;
    for (int i = 0; i < SRVN_GRAPH_N; ++i) {
        if (!srvn_graph_held(&sn.graph, s, i)) {
            continue;   /* time the stream skips, or a gap: join decides */
        }
        bool join = false;
        const int16_t v = srvn_graph_at(&sn.graph, s, k, q, i, &join);
        if (v == SRVN_GRAPH_NONE) {
            px = -1;
            continue;
        }
        const int val = v < lo ? lo : v > hi ? hi : v;
        const int x = r.x + i * (r.w - 1) / (SRVN_GRAPH_N - 1);
        const int y = r.y + r.h - UI_PLOT_LINE_W
                      - (val - lo) * (r.h - UI_PLOT_LINE_W) / (hi - lo);
        if (px >= 0 && join) {
            ui_plot_line(c, px, py, x, y, UI_PLOT_LINE_W, ink);
        } else {
            gfx_fill_rect(c, x, y, 2, 2, ink);   /* a point after a break */
        }
        px = x;
        py = y;
    }
}

/**
 * @brief The voltage scale: the range rounded out to 0.5V, at least 1V.
 * @param mask The channels it is taken over.
 * @param lo Receives its bottom, mV.  @param hi Receives its top, mV.
 */
static void volt_scale(uint16_t mask, int *lo, int *hi)
{
    int a = 0, b = 0;
    if (!srvn_graph_range(&sn.graph, sn.span, mask, SRVN_Q_VOLT, &a, &b)) {
        *lo = 0;
        *hi = 6000;
        return;
    }
    a = (a - 100) < 0 ? 0 : ((a - 100) / 500) * 500;
    b = ((b + 100 + 499) / 500) * 500;
    if (b - a < 1000) {
        b = a + 1000;
    }
    *lo = a;
    *hi = b;
}

/**
 * @brief A tile's scale for the quantity shown.
 * @param k The channel.  @param lo Receives the bottom.
 * @param hi Receives the top.  @param label Receives its words.
 * @param n The label's size.
 */
static void scale(unsigned k, int *lo, int *hi, char *label, size_t n)
{
    const uint16_t mask = sn.shared ? (uint16_t)RCNODE_SPT_PORTS
                                    : (uint16_t)(1u << k);
    if (sn.gq == SRVN_GQ_PULSE) {
        *lo = US_LO;
        *hi = US_HI;
        snprintf(label, n, "800-2200us");
    } else if (sn.gq == SRVN_GQ_VOLT) {
        volt_scale(mask, lo, hi);
        snprintf(label, n, "%d.%d-%d.%dV", *lo / 1000, (*lo % 1000) / 100,
                 *hi / 1000, (*hi % 1000) / 100);
    } else {
        int a = 0, b = 0;
        if (!srvn_graph_range(&sn.graph, sn.span, mask, SRVN_Q_CURRENT, &a, &b)) {
            b = 0;
        }
        *lo = 0;
        *hi = srvn_graph_top_ma(b);
        snprintf(label, n, "%dA", *hi / 1000);
    }
}

/**
 * @brief A tile's head: channel, source, value now, peak.
 * @param c The canvas.  @param r The tile.  @param k The channel.
 */
static void tile_head(gfx_canvas_t *c, gfx_rect_t r, unsigned k)
{
    const srv_view_t *v = &sn.view;
    const bool win = srvn_win(v);
    const rcnode_srv_ch_t *ch = &v->w.win.ch[k];
    char t[48], u[16], w[16];
    snprintf(t, sizeof(t), "S%u", k + 1u);
    sn_text(c, gfx_rect_make(r.x + 8, r.y + 2, 30, 22), t, &gfx_font_10x20, UI_TEXT,
            GFX_ALIGN_LEFT);
    const uint8_t s = srvn_src(v, k);
    sn_text(c, gfx_rect_make(r.x + 40, r.y + 2, 60, 22),
            s == RCNODE_SSRC_PASS ? "PASS" : s == RCNODE_SSRC_BENCH ? "BENCH"
            : s == RCNODE_SSRC_OFF ? TR(OFF) : "--", UI_FONT_LABEL,
            s == RCNODE_SSRC_PASS ? UI_ACCENT : s == RCNODE_SSRC_BENCH ? UI_WARN
            : UI_TEXT_DIM, GFX_ALIGN_LEFT);
    const bool hi = win && (v->w.win.have_i & (1u << k)) != 0u;
    const bool hv = win && (v->w.win.have_v & (1u << k)) != 0u;
    gfx_color_t ink = UI_TEXT;
    if (sn.gq == SRVN_GQ_CURRENT) {
        snprintf(t, sizeof(t), TR(SVN_G_NOW_PEAK),
                 hi ? srvn_fmt_a(ch->mean_ma, u, sizeof(u)) : "--",
                 hi ? srvn_fmt_a(v->w.peak_ma[k], w, sizeof(w)) : "--");
        ink = UI_CURR;
    } else if (sn.gq == SRVN_GQ_VOLT) {
        snprintf(t, sizeof(t), "%s", hv ? srvn_fmt_v(ch->mean_mv, u, sizeof(u)) : "--");
        ink = UI_VOLT;
    } else {
        snprintf(u, sizeof(u), "%u", win ? (unsigned)ch->in_us : 0u);
        snprintf(w, sizeof(w), "%u", win ? (unsigned)ch->out_us : 0u);
        snprintf(t, sizeof(t), TR(SVN_G_IN_OUT),
                 win && ch->in_us != 0u ? u : "--", win && ch->out_us != 0u ? w : "--");
    }
    sn_text(c, gfx_rect_make(r.x + 100, r.y + 2, r.w - 108, 22), t, UI_FONT_LABEL,
            ink, GFX_ALIGN_RIGHT);
}

static void tile_plot(gfx_canvas_t *c, gfx_rect_t pr, unsigned k, int lo, int hi);

/**
 * @brief One channel's tile.
 * @param c The canvas.  @param k The channel.
 */
static void tile(gfx_canvas_t *c, unsigned k)
{
    const gfx_rect_t r = srvn_part_rect(SRVN_P_TILE, (int)k);
    ui_key_face(c, r, UI_PANEL, sn_pressed(SRVN_P_TILE, (int)k) ? UI_ACCENT : UI_EDGE);
    tile_head(c, r, k);
    const gfx_rect_t pr = gfx_rect_make(r.x + 6, r.y + 26, r.w - 12, r.h - 32);
    gfx_fill_rect(c, pr.x, pr.y, pr.w, pr.h, UI_PANEL_SUNK);
    gfx_hline(c, pr.x, pr.y + pr.h / 2, pr.w, UI_GRID);
    int lo = 0, hi = 1;
    char label[24];
    scale(k, &lo, &hi, label, sizeof(label));
    tile_plot(c, pr, k, lo, hi);
    /* The scale's words last: over the trace, never under it. */
    sn_text(c, gfx_rect_make(pr.x + 4, pr.y, pr.w / 2, 16), label, UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
}

/**
 * @brief A tile's trace or its word for none.
 * @param c The canvas.  @param pr The plot's box.  @param k The channel.
 * @param lo The scale's bottom.  @param hi Its top.
 */
static void tile_plot(gfx_canvas_t *c, gfx_rect_t pr, unsigned k, int lo, int hi)
{
    const srvn_q_t q = sn.gq == SRVN_GQ_VOLT ? SRVN_Q_VOLT : SRVN_Q_CURRENT;
    const uint16_t bit = (uint16_t)(1u << k);
    if (sn.gq == SRVN_GQ_PULSE) {
        sn_draw_trace(c, pr, sn.span, k, SRVN_Q_IN, lo, hi, UI_TEXT);
        sn_draw_trace(c, pr, sn.span, k, SRVN_Q_OUT, lo, hi, UI_ACCENT);
        if (srvn_win(&sn.view) && (sn.view.w.win.lost & bit) != 0u) {
            sn_text(c, gfx_rect_make(pr.x + pr.w - 100, pr.y + pr.h - 18, 96, 18),
                    TR(SVN_RX_LOST), UI_FONT_LABEL, UI_WARN, GFX_ALIGN_RIGHT);
        }
        return;
    }
    int a = 0, b = 0;
    if (!srvn_graph_range(&sn.graph, sn.span, bit, q, &a, &b)) {
        const bool powered = (srvn_powered(&sn.view) & bit) != 0u;
        sn_text(c, pr, powered ? "--" : TR(SVN_PORT_OFF), UI_FONT_LABEL,
                UI_TEXT_DIM, GFX_ALIGN_CENTER);
        return;
    }
    sn_draw_trace(c, pr, sn.span, k, q, lo, hi, q == SRVN_Q_VOLT ? UI_VOLT : UI_CURR);
}

/**
 * @brief A row of tabs at the foot.
 * @param c The canvas.  @param ids Their texts.  @param n Their count.
 * @param p Their part.  @param sel The one selected.
 */
static void foot_tabs(gfx_canvas_t *c, const ui_text_id_t *ids, int n,
                      srvn_part_t p, int sel)
{
    const gfx_rect_t a = srvn_part_rect(p, 0);
    const gfx_rect_t z = srvn_part_rect(p, n - 1);
    ui_tabs_t t;
    ui_tabs_init_text(&t, ids, n, gfx_rect_make(a.x, a.y, z.x + z.w - a.x, a.h));
    t.selected = sel;
    t.pressed = sn.have_press && sn.press == p ? sn.press_k : -1;
    ui_tabs_render(&t, c);
}

void sn_draw_graph(gfx_canvas_t *c)
{
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        tile(c, k);
    }
    static const ui_text_id_t k_span[SRVN_SPANS] = { TX_SVN_G_10S, TX_SVN_G_60S };
    static const ui_text_id_t k_qty[SRVN_GQS] = {
        TX_SVN_H_CURRENT, TX_SVN_G_PULSE, TX_SVN_CV_VOLT,
    };
    foot_tabs(c, k_span, (int)SRVN_SPANS, SRVN_P_SPAN, (int)sn.span);
    foot_tabs(c, k_qty, (int)SRVN_GQS, SRVN_P_QTY, (int)sn.gq);
    ui_button_font(c, srvn_part_rect(SRVN_P_SCALE, 0),
                   sn.shared ? TR(SVN_G_SHARED) : TR(SVN_G_OWN), UI_PANEL_HI,
                   sn_pressed(SRVN_P_SCALE, 0), true, UI_FONT_LABEL);
    ui_button_font(c, srvn_part_rect(SRVN_P_G_PEAKS, 0), TR(SVN_RESET_PEAKS),
                   UI_PANEL_HI, sn_pressed(SRVN_P_G_PEAKS, 0),
                   sn_why(SRVN_P_G_PEAKS, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
}
