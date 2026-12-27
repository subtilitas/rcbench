/**
 * @file
 * @brief SERVO NODE's tabs: CHANNELS, PASS, POWER and the channel view,
 *        and every part's box on the glass (srvn_part_rect(), srvn_int.h).
 *
 * CHANNELS, a row a channel, 35px apart: the channel, its source tag, its
 * port (ON, PWR OFF, NO SWITCH, BEC, CRIT and the port's limit after a trip), pulse in and
 * out in µs with a bar from 800 to 2200µs (in an outline, out filled), the
 * window's mean current with a bar to the 4.00A critical limit and the
 * peak's mark, the peak since the last reset, and the port's mean voltage.
 * PASS: the same channels, 29px apart, pulse in against out, their
 * difference, the two on one bar, the input's frame rate from its period,
 * missed frames and frames since RESET COUNTS; under them the glitches of
 * all inputs and the capture's flags.  POWER: the rail's card left, 9 port
 * tiles right.  The channel view: one channel's figures left, its last 10s
 * of current and pulse right (srvn_graph_tab.c draws the traces).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_power.h"
#include "ui_footer.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

#define US_LO 800   /**< the pulse bars' left end, µs */
#define US_HI 2200  /**< their right end, µs */

/* CHANNELS' and PASS's columns, x and width. */
#define C_CH_X 16 /**< the ch column's left edge, px */
#define C_PORT_X 216 /**< the port column's left edge, px */
#define C_PORT_W 96 /**< the port column's width, px */
#define C_IN_X 316 /**< the in column's left edge, px */
#define C_OUT_X 384 /**< the out column's left edge, px */
#define C_NUM_W 64 /**< the num column's width, px */
#define C_BAR_X 460 /**< the bar column's left edge, px */
#define C_BAR_W 200 /**< the bar column's width, px */
#define C_IBAR_X 672 /**< the ibar column's left edge, px */
#define C_IBAR_W 60 /**< the ibar column's width, px */
#define C_I_X 736 /**< the i column's left edge, px */
#define C_I_W 72 /**< the i column's width, px */
#define C_PEAK_X 812 /**< the peak column's left edge, px */
#define C_PEAK_W 88 /**< the peak column's width, px */
#define C_V_X 904 /**< the v column's left edge, px */
#define C_V_W 108 /**< the v column's width, px */
#define P_IN_X 216 /**< the in column's left edge, px */
#define P_OUT_X 284 /**< the out column's left edge, px */
#define P_DIFF_X 352 /**< the diff column's left edge, px */
#define P_DIFF_W 48 /**< the diff column's width, px */
#define P_BAR_X 410 /**< the bar column's left edge, px */
#define P_BAR_W 230 /**< the bar column's width, px */
#define P_RATE_X 648 /**< the rate column's left edge, px */
#define P_RATE_W 100 /**< the rate column's width, px */
#define P_MISS_X 752 /**< the miss column's left edge, px */
#define P_MISS_W 100 /**< the miss column's width, px */
#define P_FR_X 856 /**< the fr column's left edge, px */
#define P_FR_W 156 /**< the fr column's width, px */

/** @brief "--" for a figure not current. */
static const char k_none[] = "--";

/**
 * @brief A cell: a text in a column of a row.
 * @param c The canvas.  @param x Its left.  @param w Its width.
 * @param y The row's top.  @param h Its height.  @param t The text.
 * @param f The face.  @param ink Its colour.  @param al Its alignment.
 */
static void cell(gfx_canvas_t *c, int x, int w, int y, int h, const char *t,
                 const gfx_font_t *f, gfx_color_t ink, gfx_align_t al)
{
    sn_text(c, gfx_rect_make(x, y, w, h), t, f, ink, al);
}

/**
 * @brief The x of a pulse on a bar.
 * @param x The bar's left.  @param w Its width.  @param us The pulse.
 * @return The x, held to the bar.
 */
static int bar_x(int x, int w, int us)
{
    const int u = us < US_LO ? US_LO : us > US_HI ? US_HI : us;
    return x + (u - US_LO) * (w - 1) / (US_HI - US_LO);
}

/**
 * @brief A pulse bar: its track, its center and ends, the pulses.
 * @param c The canvas.  @param x Its left.  @param w Its width.
 * @param y The row's top.  @param h Its height.  @param in Pulse in, 0 none.
 * @param out Pulse out, 0 none.  @param out_ink Out's colour.
 */
static void pulse_bar(gfx_canvas_t *c, int x, int w, int y, int h, unsigned in,
                      unsigned out, gfx_color_t out_ink)
{
    const int mid = y + h / 2;
    gfx_hline(c, x, mid, w, UI_GRID_STRONG);
    gfx_vline(c, x, mid - 5, 11, UI_GRID_STRONG);
    gfx_vline(c, x + w / 2, mid - 5, 11, UI_GRID_STRONG);
    gfx_vline(c, x + w - 1, mid - 5, 11, UI_GRID_STRONG);
    if (in != 0u) {
        gfx_draw_rect(c, bar_x(x, w, (int)in) - 3, mid - 9, 7, 9, UI_TEXT);
    }
    if (out != 0u) {
        gfx_fill_rect(c, bar_x(x, w, (int)out) - 3, mid + 1, 7, 9, out_ink);
    }
}

/**
 * @brief Port @p k's word and colour.
 * @param k The port.  @param ink Receives the colour.  @return The word.
 */
static const char *port_word(unsigned k, gfx_color_t *ink)
{
    return srvn_port_tag(&sn.view, k, ink);
}

/**
 * @brief Whether port @p k is on: its word takes a bolt.
 * @param k The port.
 * @return true while it is on and has not tripped
 */
static bool port_on(unsigned k)
{
    const uint16_t bit = (uint16_t)(1u << k);
    return srvn_up(&sn.view) && (sn.view.f.port_on & bit) != 0u
           && (sn.view.f.tripped & bit) == 0u;
}

/**
 * @brief The column heads.
 * @param c The canvas.  @param pass PASS's, else CHANNELS'.
 */
static void heads(gfx_canvas_t *c, bool pass)
{
    const int y = SN_BODY_Y;
    const gfx_color_t d = UI_TEXT_DIM;
    const gfx_font_t *f = UI_FONT_LABEL;
    cell(c, C_CH_X, 40, y, SN_HEAD_H, "CH", f, d, GFX_ALIGN_LEFT);
    cell(c, SN_SRC_X + 8, SN_SRC_W, y, SN_HEAD_H, TR(SVN_H_SOURCE), f, d, GFX_ALIGN_LEFT);
    if (pass) {
        cell(c, P_IN_X, C_NUM_W, y, SN_HEAD_H, TR(SVN_H_IN), f, d, GFX_ALIGN_RIGHT);
        cell(c, P_OUT_X, C_NUM_W, y, SN_HEAD_H, TR(SVN_H_OUT), f, d, GFX_ALIGN_RIGHT);
        cell(c, P_DIFF_X, P_DIFF_W, y, SN_HEAD_H, "DIFF", f, d, GFX_ALIGN_RIGHT);
        cell(c, P_BAR_X, P_BAR_W, y, SN_HEAD_H, TR(SVN_H_BAR), f, d, GFX_ALIGN_LEFT);
        cell(c, P_RATE_X, P_RATE_W, y, SN_HEAD_H, TR(SVN_H_RATE), f, d, GFX_ALIGN_RIGHT);
        cell(c, P_MISS_X, P_MISS_W, y, SN_HEAD_H, TR(SVN_H_MISSED), f, d, GFX_ALIGN_RIGHT);
        cell(c, P_FR_X, P_FR_W, y, SN_HEAD_H, "FRAMES", f, d, GFX_ALIGN_RIGHT);
        return;
    }
    cell(c, C_PORT_X, C_PORT_W, y, SN_HEAD_H, "PORT", f, d, GFX_ALIGN_LEFT);
    cell(c, C_IN_X, C_NUM_W, y, SN_HEAD_H, TR(SVN_H_IN), f, d, GFX_ALIGN_RIGHT);
    cell(c, C_OUT_X, C_NUM_W, y, SN_HEAD_H, TR(SVN_H_OUT), f, d, GFX_ALIGN_RIGHT);
    cell(c, C_BAR_X, 40, y, SN_HEAD_H, "800", f, d, GFX_ALIGN_LEFT);
    cell(c, C_BAR_X + C_BAR_W / 2 - 20, 40, y, SN_HEAD_H, "1500", f, d, GFX_ALIGN_CENTER);
    cell(c, C_BAR_X + C_BAR_W - 40, 40, y, SN_HEAD_H, "2200", f, d, GFX_ALIGN_RIGHT);
    cell(c, C_IBAR_X, C_IBAR_W + C_I_W, y, SN_HEAD_H, TR(SVN_H_CURRENT), f, d,
         GFX_ALIGN_RIGHT);
    cell(c, C_PEAK_X, C_PEAK_W, y, SN_HEAD_H, TR(SVN_H_PEAK), f, d, GFX_ALIGN_RIGHT);
    cell(c, C_V_X, C_V_W, y, SN_HEAD_H, TR(SVN_H_VOLT), f, d, GFX_ALIGN_RIGHT);
}

/**
 * @brief A pulse as text: its µs, RX LOST, "--".
 * @param us The pulse; 0 none.  @param lost The input is lost.
 * @param buf The text.  @param n Its size.  @return buf.
 */
static const char *pulse_text(unsigned us, bool lost, char *buf, size_t n)
{
    if (lost) {
        snprintf(buf, n, "%s", TR(SVN_RX_LOST));
    } else if (us == 0u) {
        snprintf(buf, n, "%s", k_none);
    } else {
        snprintf(buf, n, "%u", us);
    }
    return buf;
}

/**
 * @brief A row's ground and its channel.
 * @param c The canvas.  @param y Its top.  @param h Its height.
 * @param k The channel.  @param f The channel's face.
 */
static void row_ground(gfx_canvas_t *c, int y, int h, unsigned k, const gfx_font_t *f)
{
    const bool down = sn_pressed(SRVN_P_ROW, (int)k);
    gfx_fill_round_rect(c, SN_X0, y, SN_X1 - SN_X0, h, UI_R_CHIP,
                        down ? UI_PANEL_HI : UI_PANEL);
    if ((sn.view.f.tripped & (1u << k)) != 0u && srvn_up(&sn.view)) {
        gfx_draw_round_rect(c, SN_X0, y, SN_X1 - SN_X0, h, UI_R_CHIP, UI_DANGER);
    }
    char t[4];
    snprintf(t, sizeof(t), "S%u", k + 1u);
    cell(c, C_CH_X, 40, y, h, t, f, UI_TEXT, GFX_ALIGN_LEFT);
}

void sn_draw_channels(gfx_canvas_t *c)
{
    const srv_view_t *v = &sn.view;
    const bool win = srvn_win(v);
    const bool tap_src = sn_why(SRVN_P_SRC, 0) == SRVN_WHY_OK;
    heads(c, false);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const int y = SN_ROW_Y + (int)k * SN_ROW_P;
        const int h = SN_ROW_H;
        row_ground(c, y, h, k, &gfx_font_12x24);
        sn_draw_src(c, gfx_rect_make(SN_SRC_X, y + 3, SN_SRC_W, h - 6), k, tap_src);
        gfx_color_t ink;
        const char *pw = port_word(k, &ink);
        const int in = port_on(k) ? UI_BOLT_W : 0;
        if (in != 0) {
            ui_bolt(c, C_PORT_X + 5, y + h / 2, ink);
        }
        cell(c, C_PORT_X + in, C_PORT_W - in, y, h, pw, UI_FONT_LABEL, ink,
             GFX_ALIGN_LEFT);
        const rcnode_srv_ch_t *ch = &v->w.win.ch[k];
        const bool lost = win && (v->w.win.lost & (1u << k)) != 0u;
        char t[24];
        (void)pulse_text(win ? ch->in_us : 0u, lost, t, sizeof(t));
        cell(c, C_IN_X, C_NUM_W, y, h, t, lost ? UI_FONT_LABEL : &gfx_font_10x20,
             lost ? UI_WARN : UI_TEXT, GFX_ALIGN_RIGHT);
        (void)pulse_text(win ? ch->out_us : 0u, false, t, sizeof(t));
        cell(c, C_OUT_X, C_NUM_W, y, h, t, &gfx_font_10x20,
             srvn_src(v, k) == RCNODE_SSRC_BENCH ? UI_WARN : UI_ACCENT, GFX_ALIGN_RIGHT);
        pulse_bar(c, C_BAR_X, C_BAR_W, y, h, win && !lost ? ch->in_us : 0u,
                  win ? ch->out_us : 0u,
                  srvn_src(v, k) == RCNODE_SSRC_BENCH ? UI_WARN : UI_ACCENT);
        const bool have_i = win && (v->w.win.have_i & (1u << k)) != 0u;
        const bool have_v = win && (v->w.win.have_v & (1u << k)) != 0u;
        if (have_i) {
            const int32_t ma = ch->mean_ma < 0 ? 0 : ch->mean_ma;
            const int full = C_IBAR_W - 2;
            const int32_t crit = srvn_crit_ma(v, k);   /* the bar's end */
            const int fw = (int)(ma >= crit ? full : ma * full / crit);
            gfx_fill_rect(c, C_IBAR_X, y + h / 2 - 5, C_IBAR_W, 10, UI_PANEL_SUNK);
            gfx_fill_rect(c, C_IBAR_X + 1, y + h / 2 - 4, fw, 8, UI_CURR);
            const int32_t pk = v->w.peak_ma[k] > crit ? crit
                               : v->w.peak_ma[k] < 0 ? 0 : v->w.peak_ma[k];
            gfx_vline(c, C_IBAR_X + 1 + (int)(pk * full / crit), y + h / 2 - 7,
                      15, UI_TEXT);
        }
        cell(c, C_I_X, C_I_W, y, h, have_i ? srvn_fmt_a(ch->mean_ma, t, sizeof(t))
                                           : k_none,
             &gfx_font_10x20, have_i ? UI_CURR : UI_TEXT_DIM, GFX_ALIGN_RIGHT);
        cell(c, C_PEAK_X, C_PEAK_W, y, h,
             have_i ? srvn_fmt_a(v->w.peak_ma[k], t, sizeof(t)) : k_none,
             UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_RIGHT);
        cell(c, C_V_X, C_V_W, y, h, have_v ? srvn_fmt_v(ch->mean_mv, t, sizeof(t))
                                           : k_none,
             &gfx_font_10x20, have_v ? UI_VOLT : UI_TEXT_DIM, GFX_ALIGN_RIGHT);
    }
}

/**
 * @brief An input's frame rate from its period: 50.0Hz.
 * @param period_us The period, us; 0 not known.
 * @param buf The text.  @param n Its size.  @return buf.
 */
static const char *rate_text(unsigned period_us, char *buf, size_t n)
{
    if (period_us == 0u) {
        snprintf(buf, n, "%s", k_none);
    } else {
        const unsigned dhz = (10000000u + period_us / 2u) / period_us;
        snprintf(buf, n, "%u.%uHz", dhz / 10u, dhz % 10u);
    }
    return buf;
}

/** @brief PASS's line under the rows: glitches, the capture's flags.
 *  @param c The canvas.  @param counts The pass counts are current. */
static void pass_flags(gfx_canvas_t *c, bool counts)
{
    const srv_view_t *v = &sn.view;
    char t[64];
    if (counts) {
        snprintf(t, sizeof(t), TR(SVN_GLITCHES), (unsigned)v->w.pst.glitches);
    } else {
        snprintf(t, sizeof(t), "%s", TR(SVN_GLITCHES_NONE));
    }
    cell(c, C_CH_X, 280, SN_BTN_Y, 22, t, UI_FONT_LABEL,
         counts && v->w.pst.glitches != 0u ? UI_WARN : UI_TEXT_DIM, GFX_ALIGN_LEFT);
    const uint8_t fl = srvn_win(v) ? v->w.win.flags : 0u;
    const char *what = !srvn_win(v) ? k_none
                       : (fl & RCNODE_SWF_PASS) == 0u       ? TR(SVN_CAP_NO_PASS)
                       : (fl & RCNODE_SWF_NO_CAPTURE) != 0u ? TR(SVN_CAP_NONE)
                       : (fl & RCNODE_SWF_SESSION) != 0u    ? TR(SVN_CAP_SESSION)
                       : (fl & RCNODE_SWF_STALL) != 0u      ? TR(SVN_CAP_STALL)
                       : (fl & RCNODE_SWF_LAPPED) != 0u     ? TR(SVN_CAP_LAPPED)
                                                            : TR(SVN_CAP_RUNS);
    const bool bad = srvn_win(v) && (fl & (RCNODE_SWF_NO_CAPTURE | RCNODE_SWF_SESSION
                                           | RCNODE_SWF_STALL | RCNODE_SWF_LAPPED)) != 0u;
    cell(c, C_CH_X, 280, SN_BTN_Y + 24, 22, what, UI_FONT_LABEL,
         bad ? UI_WARN : UI_TEXT_DIM, GFX_ALIGN_LEFT);
}

/**
 * @brief A plain button that is grey while its gate refuses.
 * @param c The canvas.  @param p The part.  @param label Its label.
 */
static void tap_button(gfx_canvas_t *c, srvn_part_t p, const char *label)
{
    ui_button_font(c, srvn_part_rect(p, 0), label, UI_PANEL_HI, sn_pressed(p, 0),
                   sn_why(p, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
}

void sn_draw_pass(gfx_canvas_t *c)
{
    const srv_view_t *v = &sn.view;
    const bool win = srvn_win(v);
    const bool counts = srvn_pass(v, sn.view_ms);
    const bool tap_src = sn_why(SRVN_P_SRC, 0) == SRVN_WHY_OK;
    heads(c, true);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const int y = SN_ROW_Y + (int)k * SN_PROW_P;
        const int h = SN_PROW_H;
        row_ground(c, y, h, k, &gfx_font_10x20);
        sn_draw_src(c, gfx_rect_make(SN_SRC_X, y, SN_SRC_W, h), k, tap_src);
        const rcnode_srv_ch_t *ch = &v->w.win.ch[k];
        const bool lost = win && (v->w.win.lost & (1u << k)) != 0u;
        const uint8_t src = srvn_src(v, k);
        /* A BENCH channel shows OUT alone, an OFF one IN alone. */
        const unsigned in = win && !lost && src != RCNODE_SSRC_BENCH ? ch->in_us : 0u;
        const unsigned out = win && src != RCNODE_SSRC_OFF ? ch->out_us : 0u;
        char t[24];
        (void)pulse_text(in, lost && src != RCNODE_SSRC_BENCH, t, sizeof(t));
        cell(c, P_IN_X, C_NUM_W, y, h, t, lost ? UI_FONT_LABEL : &gfx_font_10x20,
             lost ? UI_WARN : UI_TEXT, GFX_ALIGN_RIGHT);
        (void)pulse_text(out, false, t, sizeof(t));
        cell(c, P_OUT_X, C_NUM_W, y, h, t, &gfx_font_10x20,
             src == RCNODE_SSRC_BENCH ? UI_WARN : UI_ACCENT, GFX_ALIGN_RIGHT);
        if (in != 0u && out != 0u) {
            snprintf(t, sizeof(t), "%+d", (int)out - (int)in);
        } else {
            snprintf(t, sizeof(t), "%s", k_none);
        }
        cell(c, P_DIFF_X, P_DIFF_W, y, h, t, UI_FONT_LABEL,
             in != 0u && out != 0u && out != in ? UI_WARN : UI_TEXT_DIM, GFX_ALIGN_RIGHT);
        pulse_bar(c, P_BAR_X, P_BAR_W, y, h, in, out,
                  src == RCNODE_SSRC_BENCH ? UI_WARN : UI_ACCENT);
        const rcnode_srv_in_t *pi = &v->w.pst.in[k];
        cell(c, P_RATE_X, P_RATE_W, y, h,
             counts ? rate_text(pi->period_us, t, sizeof(t)) : k_none, UI_FONT_LABEL,
             UI_TEXT, GFX_ALIGN_RIGHT);
        snprintf(t, sizeof(t), "%u", (unsigned)pi->missed);
        cell(c, P_MISS_X, P_MISS_W, y, h, counts ? t : k_none, UI_FONT_LABEL,
             counts && pi->missed != 0u ? UI_WARN : UI_TEXT, GFX_ALIGN_RIGHT);
        snprintf(t, sizeof(t), "%u", (unsigned)pi->frames);
        cell(c, P_FR_X, P_FR_W, y, h, counts ? t : k_none, UI_FONT_LABEL,
             UI_TEXT_DIM, GFX_ALIGN_RIGHT);
    }
    pass_flags(c, counts);
    tap_button(c, SRVN_P_ALL_PASS, TR(SVN_ALL_PASS));
    tap_button(c, SRVN_P_ALL_BENCH, TR(SVN_ALL_BENCH));
    tap_button(c, SRVN_P_RESET_COUNTS, TR(SVN_RESET_COUNTS));
}

/**
 * @brief A line of the rail card: a label left, a value right.
 * @param c The canvas.  @param y Its top.  @param l The label.
 * @param val The value.  @param ink The value's colour.
 */
static void card_line(gfx_canvas_t *c, int y, const char *l, const char *val,
                      gfx_color_t ink)
{
    cell(c, SN_X0 + 12, 170, y, 20, l, UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
    cell(c, SN_X0 + 180, SN_CARD_W - 192, y, 20, val, UI_FONT_LABEL, ink,
         GFX_ALIGN_RIGHT);
}

/** @brief POWER's rail card.  @param c The canvas. */
static void rail_card(gfx_canvas_t *c)
{
    const srv_view_t *v = &sn.view;
    const bool up = srvn_up(v);
    gfx_fill_round_rect(c, SN_X0, SN_BODY_Y, SN_CARD_W, SN_FLOOR - SN_BODY_Y, UI_R_CARD,
                        UI_PANEL);
    cell(c, SN_X0 + 12, 200, SN_BODY_Y + 4, 20, TR(SVN_RAIL_CARD), UI_FONT_LABEL,
         UI_ACCENT, GFX_ALIGN_LEFT);
    char t[48], u[16];
    /* The number in the numbers' face, which holds no letters; its unit
     * beside it in the body face. */
    const gfx_color_t vink = srvn_rail(v) == SRVN_RAIL_ON ? UI_VOLT : UI_TEXT_DIM;
    if (up) {
        (void)srvn_fmt_v(v->f.rail_mv, t, sizeof(t));
        t[strlen(t) - 1u] = '\0';
    } else {
        snprintf(t, sizeof(t), "%s", k_none);
    }
    const int nw = gfx_text_width(&gfx_font_num_32x44, t, 1);
    cell(c, SN_X0 + 12, nw + 2, SN_BODY_Y + 28, 46, t, &gfx_font_num_32x44, vink,
         GFX_ALIGN_LEFT);
    cell(c, SN_X0 + 18 + nw, 16, SN_BODY_Y + 46, 26, "V", &gfx_font_12x24, vink,
         GFX_ALIGN_LEFT);
    snprintf(t, sizeof(t), "VIN %s", up ? srvn_fmt_v(v->f.vin_mv, u, sizeof(u)) : k_none);
    cell(c, SN_X0 + 212, SN_CARD_W - 224, SN_BODY_Y + 30, 20, t, UI_FONT_LABEL,
         UI_TEXT_DIM, GFX_ALIGN_RIGHT);
    int32_t total = 0;
    for (unsigned k = 0; k < RCNODE_SRV_CH && srvn_win(v); ++k) {
        total += v->w.win.ch[k].mean_ma;
    }
    snprintf(t, sizeof(t), TR(SVN_TOTAL), srvn_win(v) ? srvn_fmt_a(total, u, sizeof(u))
                                                      : k_none);
    cell(c, SN_X0 + 212, SN_CARD_W - 224, SN_BODY_Y + 54, 20, t, UI_FONT_LABEL,
         UI_CURR, GFX_ALIGN_RIGHT);
    cell(c, SN_X0 + 12, SN_CARD_W - 24, SN_KEYS_Y - 26, 20, TR(SVN_SETPOINT),
         UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
    tap_button(c, SRVN_P_MV_DOWN, "-0.1");
    tap_button(c, SRVN_P_MV_UP, "+0.1");
    if (sn.mv_raise) {
        snprintf(t, sizeof(t), TR(SVN_MV_HOLD), srvn_fmt_v(sn.mv, u, sizeof(u)));
        sn_draw_hold(c, SRVN_P_MV_SET, 0, t, UI_ACTION_ACTIVE);
    } else {
        const gfx_rect_t r = srvn_part_rect(SRVN_P_MV_SET, 0);
        gfx_fill_chamfer_rect(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM, UI_PANEL_SUNK);
        cell(c, r.x + 10, r.w - 20, r.y, r.h, sn.mv != 0u ? srvn_fmt_v(sn.mv, u, sizeof(u))
                                                         : k_none,
             &gfx_font_12x24, UI_VOLT, GFX_ALIGN_LEFT);
    }
    const int y0 = SN_KEYS_Y + SN_BTN_H + 6;
    if (up && srvn_rail(v) != SRVN_RAIL_OFF && srvn_rail(v) != SRVN_RAIL_FAULT) {
        cell(c, SN_X0 + 12, SN_CARD_W - 24, y0, 20, TR(SVN_MV_NOTE), UI_FONT_LABEL,
             UI_WARN, GFX_ALIGN_LEFT);
    }
    const bool pw = up && v->pw_fresh && v->pw.state != RCNODE_SPS_NONE;
    card_line(c, y0 + 26, TR(SVN_L_STATE), pw ? srvn_state_name(v->pw.state) : k_none,
              pw && v->pw.state == LINK_PW_STATE_FAULT ? UI_DANGER : UI_TEXT);
    if (pw && (v->pw.check & LINK_PW_CK_CHECKED) != 0u) {
        unsigned n = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            n += (v->pw.check >> k) & 1u;
        }
        snprintf(t, sizeof(t), (v->pw.check & LINK_PW_CK_TESTED) != 0u ? TR(SVN_CHECK_TESTED)
                                                              : TR(SVN_CHECK_FOUND), n);
    } else {
        snprintf(t, sizeof(t), "%s", pw ? TR(SVN_CHECK_NOT) : k_none);
    }
    card_line(c, y0 + 48, TR(SVN_L_CHECK), t, UI_TEXT);
    if (srvn_crit_same(v)) {
        char a[16];
        snprintf(t, sizeof(t), TR(SVN_CRIT_EACH), srvn_fmt_a(srvn_crit_ma(v, 0u), a, sizeof(a)));
    } else {
        snprintf(t, sizeof(t), "%s", TR(SVN_CRIT_PORTS));
    }
    card_line(c, y0 + 70, TR(SVN_L_CRIT), t, UI_TEXT);
    const uint16_t bec = v->pw_fresh ? (uint16_t)(v->pw.bec & RCNODE_SPT_PORTS) : 0u;
    card_line(c, y0 + 92, TR(SVN_L_BEC),
              !v->pw_fresh ? k_none : bec != 0u ? srvn_ranges(bec, t, sizeof(t))
                                                : TR(SVN_NONE),
              bec != 0u ? UI_WARN : UI_TEXT);
}

/**
 * @brief A port tile.
 * @param c The canvas.  @param k The port.
 */
static void port_tile(gfx_canvas_t *c, unsigned k)
{
    const srv_view_t *v = &sn.view;
    const gfx_rect_t b = srvn_part_rect(SRVN_P_PORT, (int)k);
    const gfx_rect_t r = gfx_rect_make(b.x - 92, b.y - 34, SN_TILE_W, SN_TILE_H);
    const uint16_t bit = (uint16_t)(1u << k);
    const bool on = (v->f.port_on & bit) != 0u && srvn_up(v);
    const bool bec = v->pw_fresh && (v->pw.bec & bit) != 0u;
    gfx_fill_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP, UI_PANEL);
    gfx_draw_round_rect(c, r.x, r.y, r.w, r.h, UI_R_CHIP,
                        on ? UI_DANGER : bec ? UI_WARN : UI_EDGE);
    char t[24];
    snprintf(t, sizeof(t), "S%u", k + 1u);
    cell(c, r.x + 8, 40, r.y + 4, 26, t, &gfx_font_12x24, UI_TEXT, GFX_ALIGN_LEFT);
    if (port_on(k)) {
        ui_bolt(c, r.x + 44, r.y + 17, UI_DANGER);
    }
    const uint8_t s = srvn_src(v, k);
    cell(c, r.x + 60, r.w - 68, r.y + 4, 26,
         s == RCNODE_SSRC_PASS ? "PASS" : s == RCNODE_SSRC_BENCH ? "BENCH"
         : s == RCNODE_SSRC_OFF ? TR(OFF) : k_none,
         UI_FONT_LABEL, s == RCNODE_SSRC_PASS ? UI_ACCENT : s == RCNODE_SSRC_BENCH
                                                ? UI_WARN : UI_TEXT_DIM,
         GFX_ALIGN_RIGHT);
    const bool win = srvn_win(v);
    const bool hi = win && (v->w.win.have_i & bit) != 0u;
    const bool hv = win && (v->w.win.have_v & bit) != 0u;
    cell(c, r.x + 8, 84, r.y + 36, 22, hi ? srvn_fmt_a(v->w.win.ch[k].mean_ma, t, sizeof(t))
                                          : k_none,
         &gfx_font_10x20, hi ? UI_CURR : UI_TEXT_DIM, GFX_ALIGN_LEFT);
    cell(c, r.x + 8, 84, r.y + 60, 20, hv ? srvn_fmt_v(v->w.win.ch[k].mean_mv, t, sizeof(t))
                                          : k_none,
         UI_FONT_LABEL, hv ? UI_VOLT : UI_TEXT_DIM, GFX_ALIGN_LEFT);
    const srvn_why_t why = sn_why(SRVN_P_PORT, (int)k);
    if (sn_is_off(SRVN_P_PORT, (int)k)) {
        /* An outline: ALL PORTS OFF and RAIL OFF are the full reds. */
        ui_button_outline(c, b, TR(SVN_PORT_OFF_BTN), UI_DANGER, false, true,
                          UI_FONT_LABEL);
    } else if (why == SRVN_WHY_NO_SWITCH || why == SRVN_WHY_BEC) {
        cell(c, b.x, b.w, b.y, b.h, why == SRVN_WHY_BEC ? "BEC" : TR(SVN_PORT_NOSW),
             UI_FONT_LABEL, why == SRVN_WHY_BEC ? UI_WARN : UI_TEXT_DIM,
             GFX_ALIGN_CENTER);
    } else {
        sn_draw_hold(c, SRVN_P_PORT, (int)k, TR(SVN_PORT_ON_HOLD), UI_ACTION_ACTIVE);
    }
}

void sn_draw_power(gfx_canvas_t *c)
{
    rail_card(c);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        port_tile(c, k);
    }
    ui_button_font(c, srvn_part_rect(SRVN_P_ALL_OFF, 0), TR(SVN_ALL_OFF),
                   ui_action_fill(UI_ACTION_ACTIVE), false, srvn_up(&sn.view),
                   UI_FONT_LABEL);
    sn_draw_hold(c, SRVN_P_ACTIVE_ON, 0, TR(SVN_ACTIVE_ON), UI_ACTION_ACTIVE);
}

/**
 * @brief A figure's box on the channel view: its name, its value.
 * @param c The canvas.  @param x Its left.  @param y Its top.
 * @param name Its name.  @param val Its value.  @param ink The value's colour.
 */
static void figure(gfx_canvas_t *c, int x, int y, const char *name, const char *val,
                   gfx_color_t ink)
{
    gfx_fill_round_rect(c, x, y, 236, 52, UI_R_CHIP, UI_PANEL_SUNK);
    cell(c, x + 8, 120, y + 2, 18, name, UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
    /* The numbers' face holds digits, the point and the signs only: a unit
     * after the number goes in the body face, a word whole. */
    const size_t nd = strspn(val, "0123456789.-+");
    if (nd == 0u) {
        cell(c, x + 8, 220, y + 18, 32, val, &gfx_font_12x24, ink, GFX_ALIGN_RIGHT);
        return;
    }
    char num[16];
    snprintf(num, sizeof(num), "%.*s", (int)(nd < sizeof(num) ? nd : sizeof(num) - 1u),
             val);
    const char *unit = val + nd;
    const int uw = gfx_text_width(&gfx_font_12x24, unit, 1);
    cell(c, x + 8, 220 - uw - 2, y + 18, 32, num, UI_FONT_NUM, ink, GFX_ALIGN_RIGHT);
    if (uw > 0) {
        cell(c, x + 228 - uw, uw, y + 24, 26, unit, &gfx_font_12x24, ink,
             GFX_ALIGN_LEFT);
    }
}

/** @brief The channel view's right card: the last 10s.
 *  @param c The canvas.  @param k The channel. */
static void traces(gfx_canvas_t *c, unsigned k)
{
    const int x = SN_CV_RX + 8, w = SN_X1 - SN_CV_RX - 16;
    gfx_fill_round_rect(c, SN_CV_RX, SN_BODY_Y, SN_X1 - SN_CV_RX, SN_FLOOR - SN_BODY_Y,
                        UI_R_CARD, UI_PANEL);
    cell(c, x, 200, SN_BODY_Y + 4, 20, TR(SVN_CV_LAST), UI_FONT_LABEL, UI_ACCENT,
         GFX_ALIGN_LEFT);
    int lo = 0, hi = 0;
    const int top = srvn_graph_top_ma(
        srvn_graph_range(&sn.graph, SRVN_SPAN_10S, (uint16_t)(1u << k),
                         SRVN_Q_CURRENT, &lo, &hi) ? hi : 0);
    const gfx_rect_t ri = gfx_rect_make(x, SN_BODY_Y + 50, w, 100);
    const gfx_rect_t rp = gfx_rect_make(x, SN_BODY_Y + 176, w, 96);
    char t[24];
    cell(c, x, 200, SN_BODY_Y + 26, 20, TR(SVN_H_CURRENT), UI_FONT_LABEL, UI_CURR,
         GFX_ALIGN_LEFT);
    snprintf(t, sizeof(t), "%dA", top / 1000);
    cell(c, x + w - 80, 80, SN_BODY_Y + 26, 20, t, UI_FONT_LABEL, UI_TEXT_DIM,
         GFX_ALIGN_RIGHT);
    cell(c, x, 300, SN_BODY_Y + 152, 20, TR(SVN_CV_PULSE), UI_FONT_LABEL, UI_ACCENT,
         GFX_ALIGN_LEFT);
    cell(c, x + w - 120, 120, SN_BODY_Y + 152, 20, "800-2200us", UI_FONT_LABEL,
         UI_TEXT_DIM, GFX_ALIGN_RIGHT);
    gfx_fill_rect(c, ri.x, ri.y, ri.w, ri.h, UI_PANEL_SUNK);
    gfx_fill_rect(c, rp.x, rp.y, rp.w, rp.h, UI_PANEL_SUNK);
    gfx_hline(c, rp.x, rp.y + rp.h / 2, rp.w, UI_GRID);
    sn_draw_trace(c, ri, SRVN_SPAN_10S, k, SRVN_Q_CURRENT, 0, top, UI_CURR);
    sn_draw_trace(c, rp, SRVN_SPAN_10S, k, SRVN_Q_IN, US_LO, US_HI, UI_TEXT);
    sn_draw_trace(c, rp, SRVN_SPAN_10S, k, SRVN_Q_OUT, US_LO, US_HI, UI_ACCENT);
    tap_button(c, SRVN_P_CH_BACK, TR(SVN_CV_BACK));
}

void sn_draw_channel(gfx_canvas_t *c)
{
    const srv_view_t *v = &sn.view;
    const unsigned k = (unsigned)sn.chan;
    const bool win = srvn_win(v);
    const rcnode_srv_ch_t *ch = &v->w.win.ch[k];
    gfx_fill_round_rect(c, SN_X0, SN_BODY_Y, SN_CV_W, SN_FLOOR - SN_BODY_Y, UI_R_CARD,
                        UI_PANEL);
    char t[48], u[24];
    snprintf(t, sizeof(t), "S%u", k + 1u);
    cell(c, SN_X0 + 10, 50, SN_BODY_Y + 8, 40, t, UI_FONT_HEAD, UI_TEXT, GFX_ALIGN_LEFT);
    const gfx_rect_t sr = srvn_part_rect(SRVN_P_CH_SRC, 0);
    sn_draw_src(c, sr, k, sn_why(SRVN_P_CH_SRC, 0) == SRVN_WHY_OK);
    gfx_color_t ink;
    const char *pw = port_word(k, &ink);
    cell(c, SN_X0 + SN_CV_W - 130, 120, SN_BODY_Y + 8, 40, pw, UI_FONT_LABEL, ink,
         GFX_ALIGN_RIGHT);
    if (port_on(k)) {
        ui_bolt(c, SN_X0 + SN_CV_W - 21 - gfx_text_width(UI_FONT_LABEL, pw, 1),
                SN_BODY_Y + 28, ink);
    }
    const bool lost = win && (v->w.win.lost & (1u << k)) != 0u;
    const bool hi = win && (v->w.win.have_i & (1u << k)) != 0u;
    const bool hv = win && (v->w.win.have_v & (1u << k)) != 0u;
    const int x0 = SN_X0 + 8, x1 = SN_X0 + 252, y0 = SN_BODY_Y + 56;
    figure(c, x0, y0, TR(SVN_CV_IN), pulse_text(win ? ch->in_us : 0u, lost, t, sizeof(t)),
           lost ? UI_WARN : UI_TEXT);
    figure(c, x1, y0, TR(SVN_CV_OUT), pulse_text(win ? ch->out_us : 0u, false, t, sizeof(t)),
           UI_ACCENT);
    figure(c, x0, y0 + 58, TR(SVN_H_CURRENT), hi ? srvn_fmt_a(ch->mean_ma, t, sizeof(t))
                                                 : k_none, UI_CURR);
    figure(c, x1, y0 + 58, TR(SVN_H_PEAK), hi ? srvn_fmt_a(v->w.peak_ma[k], t, sizeof(t))
                                              : k_none, UI_CURR);
    figure(c, x0, y0 + 116, TR(SVN_CV_VOLT), hv ? srvn_fmt_v(ch->mean_mv, t, sizeof(t))
                                                : k_none, UI_VOLT);
    figure(c, x1, y0 + 116, TR(SVN_L_CRIT), srvn_fmt_a(srvn_crit_ma(v, k), t, sizeof(t)),
           UI_TEXT_DIM);
    const bool counts = srvn_pass(v, sn.view_ms);
    const rcnode_srv_in_t *pi = &v->w.pst.in[k];
    if (counts) {
        snprintf(t, sizeof(t), TR(SVN_CV_COUNTS), rate_text(pi->period_us, u, sizeof(u)),
                 (unsigned)pi->missed, (unsigned)pi->frames);
    } else {
        snprintf(t, sizeof(t), TR(SVN_CV_COUNTS), k_none, 0u, 0u);
    }
    cell(c, x0 + 4, SN_CV_W - 24, y0 + 176, 20, counts ? t : k_none, UI_FONT_LABEL,
         UI_TEXT_DIM, GFX_ALIGN_LEFT);
    snprintf(t, sizeof(t), "< S%u", (k + RCNODE_SRV_CH - 1u) % RCNODE_SRV_CH + 1u);
    tap_button(c, SRVN_P_CH_PREV, t);
    snprintf(t, sizeof(t), "S%u >", (k + 1u) % RCNODE_SRV_CH + 1u);
    tap_button(c, SRVN_P_CH_NEXT, t);
    tap_button(c, SRVN_P_CH_PEAKS, TR(SVN_RESET_PEAKS));
    traces(c, k);
}

/**
 * @brief Port tile @p k's box on POWER.
 * @param k The port, 0 to 8.  @return The tile.
 */
static gfx_rect_t tile_rect(int k)
{
    return gfx_rect_make(SN_TILE_X + (k % 3) * (SN_TILE_W + SN_TILE_GX),
                         SN_BODY_Y + (k / 3) * (SN_TILE_H + SN_TILE_GY),
                         SN_TILE_W, SN_TILE_H);
}

int sn_part_count(srvn_part_t p)
{
    return (p == SRVN_P_TAB) ? (int)SRVN_TABS
           : (p == SRVN_P_LIST) ? SRVN_LIST_ROWS
           : (p == SRVN_P_ROW || p == SRVN_P_SRC || p == SRVN_P_PORT
              || p == SRVN_P_TILE) ? (int)RCNODE_SRV_CH
           : p == SRVN_P_SPAN ? (int)SRVN_SPANS
           : p == SRVN_P_QTY  ? (int)SRVN_GQS
           : p >= SRVN_P_T_FIRST ? sn_ext_count(p) : 1;
}

gfx_rect_t sn_col_rect(sn_col_t col)
{
    const int ch = (int)RCNODE_SRV_CH * SN_ROW_P - (SN_ROW_P - SN_ROW_H);
    const int ph = (int)RCNODE_SRV_CH * SN_PROW_P - (SN_PROW_P - SN_PROW_H);
    switch (col) {
    case SN_COL_IN:
        return gfx_rect_make(C_IN_X, SN_ROW_Y, C_OUT_X + C_NUM_W + 4 - C_IN_X, ch);
    case SN_COL_CURRENT:
        return gfx_rect_make(C_IBAR_X, SN_ROW_Y, C_I_X + C_I_W + 2 - C_IBAR_X, ch);
    case SN_COL_PEAK:
        return gfx_rect_make(C_PEAK_X, SN_ROW_Y, C_PEAK_W + 2, ch);
    case SN_COL_VOLT:
        return gfx_rect_make(C_V_X, SN_ROW_Y, C_V_W, ch);
    case SN_COL_DIFF:
        return gfx_rect_make(P_DIFF_X, SN_ROW_Y, P_DIFF_W + 4, ph);
    case SN_COL_RATE:
        return gfx_rect_make(P_RATE_X, SN_ROW_Y, P_RATE_W + 2, ph);
    case SN_COL_MISSED:
        return gfx_rect_make(P_MISS_X, SN_ROW_Y, P_FR_X + P_FR_W - P_MISS_X, ph);
    default:
        return sn_bus_col_rect(col);
    }
}

gfx_rect_t srvn_part_rect(srvn_part_t p, int k)
{
    const int third = (SN_X1 - 300 - 2 * 4) / 3;   /* PASS's buttons */
    switch (p) {
    case SRVN_P_TAB:
        return (k >= 0 && k < (int)SRVN_TABS)
            ? gfx_rect_make(SN_TAB_X + k * (SN_TAB_W + SN_TAB_GAP), 0,
                            SN_TAB_W, SN_TAB_TAP)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_RAIL:
        return gfx_rect_make(SN_X0, SN_STRIP_Y, SN_RAIL_W, SN_STRIP_H);
    case SRVN_P_ARM:
        return ui_footer_rect(UI_FOOTER_HOLD);
    case SRVN_P_ROW:
        return (k >= 0 && k < (int)RCNODE_SRV_CH)
            ? gfx_rect_make(SN_X0, SN_ROW_Y + k * SN_ROW_P, SN_X1 - SN_X0, SN_ROW_P)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_SRC:
        if (k < 0 || k >= (int)RCNODE_SRV_CH) {
            return gfx_rect_make(0, 0, 0, 0);
        }
        /* PASS: the row up to the left edge of the list it opens, so that a
         * second tap picks nothing in it.  CHANNELS: the tag's column; the
         * rest of the row opens the channel, which has the source too. */
        return sn.tab == SRVN_TAB_PASS
            ? gfx_rect_make(SN_X0, SN_ROW_Y + k * SN_PROW_P, SN_LIST_X - SN_X0,
                            SN_PROW_P)
            : gfx_rect_make(SN_SRC_X, SN_ROW_Y + k * SN_ROW_P, SN_SRC_W, SN_ROW_P);
    case SRVN_P_LIST:
        return (k >= 0 && k < SRVN_LIST_ROWS)
            ? gfx_rect_make(SN_LIST_X + 8, SN_LIST_Y + SN_LIST_HEAD + k * SN_LIST_RP,
                            SN_LIST_W - 16, SN_LIST_RP - 6)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_ALL_PASS:
        return gfx_rect_make(300, SN_BTN_Y, third, SN_BTN_H);
    case SRVN_P_ALL_BENCH:
        return gfx_rect_make(300 + third + 4, SN_BTN_Y, third, SN_BTN_H);
    case SRVN_P_RESET_COUNTS:
        return gfx_rect_make(300 + 2 * (third + 4), SN_BTN_Y,
                             SN_X1 - 300 - 2 * (third + 4), SN_BTN_H);
    case SRVN_P_MV_DOWN:
        return gfx_rect_make(SN_X0 + 12, SN_KEYS_Y, SN_KEY_W, SN_BTN_H);
    case SRVN_P_MV_UP:
        return gfx_rect_make(SN_X0 + 16 + SN_KEY_W, SN_KEYS_Y, SN_KEY_W, SN_BTN_H);
    case SRVN_P_MV_SET:
        return gfx_rect_make(SN_X0 + 20 + 2 * SN_KEY_W, SN_KEYS_Y,
                             SN_CARD_W - 32 - 2 * SN_KEY_W, SN_BTN_H);
    case SRVN_P_PORT: {
        if (k < 0 || k >= (int)RCNODE_SRV_CH) {
            return gfx_rect_make(0, 0, 0, 0);
        }
        const gfx_rect_t t = tile_rect(k);
        return gfx_rect_make(t.x + 92, t.y + 34, t.w - 98, SN_BTN_H);
    }
    case SRVN_P_ALL_OFF:
        return gfx_rect_make(SN_TILE_X, SN_BTN_Y, 300, SN_BTN_H);
    case SRVN_P_ACTIVE_ON:
        return gfx_rect_make(SN_TILE_X + 304, SN_BTN_Y, SN_X1 - SN_TILE_X - 304,
                             SN_BTN_H);
    case SRVN_P_CH_PREV:
        return gfx_rect_make(SN_X0 + 8, SN_CV_BY, 150, SN_BTN_H);
    case SRVN_P_CH_NEXT:
        return gfx_rect_make(SN_X0 + 162, SN_CV_BY, 150, SN_BTN_H);
    case SRVN_P_CH_PEAKS:
        return gfx_rect_make(SN_X0 + 316, SN_CV_BY, SN_CV_W - 324, SN_BTN_H);
    case SRVN_P_CH_BACK:
        return gfx_rect_make(SN_CV_RX + 8, SN_CV_BY, SN_X1 - SN_CV_RX - 16, SN_BTN_H);
    case SRVN_P_CH_PORT:
        /* Under the rows of CHANNELS: PORT OFF acts on the press, and the
         * second tap of a double tap on a row lands where the row was. */
        return ui_footer_rect(UI_FOOTER_SETTINGS);
    case SRVN_P_CH_SRC:
        return gfx_rect_make(SN_X0 + 64, SN_BODY_Y + 4, SN_SRC_W + 40, 48);
    default:
        return sn_gl_rect(p, k);
    }
}
