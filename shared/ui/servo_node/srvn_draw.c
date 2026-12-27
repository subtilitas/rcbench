/**
 * @file
 * @brief SERVO NODE's frame: the tabs, the rail strip, the footer, the
 *        source tags and the source list (srvn_int.h).
 *
 * The rail strip, left to right: the RAIL button (RAIL OFF on the press
 * while the rail is on or starting, HOLD 2s: RAIL ON else); the rail's
 * state (RAIL OFF, RAIL STARTING, RAIL ON 6.02V, RAIL FAULT with the
 * reason in the danger colour); then SET, VIN, TOTAL (the channels'
 * window means together), PORTS n/9, and the stream's packets a second
 * with the gaps counted on this link.  A fault replaces SET, TOTAL and
 * PORTS with its reason.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "ui_footer.h"
#include "ui_tabs.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

void sn_text(gfx_canvas_t *c, gfx_rect_t r, const char *t,
             const gfx_font_t *f, gfx_color_t ink, gfx_align_t align)
{
    gfx_text_in(c, r, t, f, ink, 1, align);
}

void sn_draw_hold(gfx_canvas_t *c, srvn_part_t p, int k, const char *label,
                  ui_action_t next)
{
    static ui_hold_t idle;
    const bool mine = sn.press_hold && sn_pressed(p, k);
    ui_action_hold(c, srvn_part_rect(p, k), label, UI_ACTION_AVAILABLE, next,
                   mine ? &sn.hold : &idle, mine, sn_why(p, k) == SRVN_WHY_OK,
                   UI_FONT_LABEL);
}

/**
 * @brief An OFF on the press, red.
 * @param c The canvas.  @param p The part.  @param k Its index.
 * @param label Its label.
 */
static void draw_off(gfx_canvas_t *c, srvn_part_t p, int k, const char *label)
{
    ui_button_font(c, srvn_part_rect(p, k), label,
                   ui_action_fill(UI_ACTION_ACTIVE), false, true, UI_FONT_LABEL);
}

void sn_draw_src(gfx_canvas_t *c, gfx_rect_t r, unsigned k, bool tappable)
{
    const uint8_t s = srvn_src(&sn.view, k);
    const char *t = s == RCNODE_SSRC_PASS    ? "PASS-THROUGH"
                    : s == RCNODE_SSRC_BENCH ? "BENCH"
                    : s == RCNODE_SSRC_OFF   ? TR(OFF) : "--";
    const gfx_color_t ink = s == RCNODE_SSRC_PASS    ? UI_ACCENT
                            : s == RCNODE_SSRC_BENCH ? UI_WARN : UI_TEXT_DIM;
    gfx_fill_chamfer_rect(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM,
                          tappable ? UI_PANEL_HI : UI_PANEL);
    if (tappable && sn_pressed(SRVN_P_SRC, (int)k)) {
        gfx_draw_chamfer_rect(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM, UI_ACCENT);
    }
    sn_text(c, gfx_rect_make(r.x + 8, r.y, r.w - 12, r.h), t, UI_FONT_LABEL, ink,
            GFX_ALIGN_LEFT);
}

/** @brief The tabs.  @param c The canvas. */
static void draw_tabs(gfx_canvas_t *c)
{
    static const ui_text_id_t k_ids[SRVN_TABS] = {
        TX_SVN_TAB_CHANNELS, TX_SVN_TAB_PASS, TX_SVN_TAB_POWER,
        TX_SVN_TAB_GRAPH, TX_SVN_TAB_LOG, TX_SVN_TAB_TEST, TX_SNB_TAB,
    };
    ui_tabs_t t;
    ui_tabs_init_text(&t, k_ids, (int)SRVN_TABS,
                      gfx_rect_make(SN_TAB_X, SN_TAB_Y,
                                    (int)SRVN_TABS * SN_TAB_W
                                        + ((int)SRVN_TABS - 1) * SN_TAB_GAP,
                                    SN_TAB_H));
    t.selected = sn.chan >= 0 ? (int)SRVN_TAB_CHANNELS : (int)sn.tab;
    t.pressed = sn.have_press && sn.press == SRVN_P_TAB ? sn.press_k : -1;
    ui_tabs_render(&t, c);
}

/**
 * @brief One field of the strip, from @p x.
 * @param c The canvas.  @param x Its left edge; moved past it.
 * @param t The text.  @param ink Its colour.
 */
static void field(gfx_canvas_t *c, int *x, const char *t, gfx_color_t ink)
{
    const int w = gfx_text_width(UI_FONT_LABEL, t, 1);
    sn_text(c, gfx_rect_make(*x, SN_STRIP_Y, w + 2, SN_STRIP_H), t, UI_FONT_LABEL,
            ink, GFX_ALIGN_LEFT);
    *x += w + 14;
}

/** @brief The rail strip.  @param c The canvas. */
static void draw_strip(gfx_canvas_t *c)
{
    const srv_view_t *v = &sn.view;
    const int x0 = SN_X0 + SN_RAIL_W + 6;
    gfx_fill_round_rect(c, x0, SN_STRIP_Y, SN_X1 - x0, SN_STRIP_H, UI_R_CTL,
                        UI_PANEL);
    gfx_draw_round_rect(c, x0, SN_STRIP_Y, SN_X1 - x0, SN_STRIP_H, UI_R_CTL, UI_EDGE);
    if (sn_is_off(SRVN_P_RAIL, 0)) {
        draw_off(c, SRVN_P_RAIL, 0, TR(SVN_RAIL_OFF));
    } else {
        sn_draw_hold(c, SRVN_P_RAIL, 0, TR(SVN_RAIL_ON_HOLD), UI_ACTION_ACTIVE);
    }
    const bool up = srvn_up(v);
    const srvn_rail_t r = srvn_rail(v);
    char a[48], b[48];
    const gfx_color_t ink = !up ? UI_TEXT_DIM
                            : r == SRVN_RAIL_ON       ? UI_DANGER
                            : r == SRVN_RAIL_STARTING ? UI_WARN
                            : r == SRVN_RAIL_FAULT    ? UI_DANGER : UI_TEXT_DIM;
    if (!up) {
        snprintf(a, sizeof(a), "%s", TR(SVN_ST_NONE));
    } else if (r == SRVN_RAIL_ON) {
        snprintf(a, sizeof(a), TR(SVN_ST_ON), srvn_fmt_v(v->f.rail_mv, b, sizeof(b)));
    } else {
        snprintf(a, sizeof(a), "%s",
                 r == SRVN_RAIL_STARTING ? TR(SVN_ST_STARTING)
                 : r == SRVN_RAIL_FAULT  ? TR(SVN_ST_FAULT) : TR(SVN_ST_OFF));
    }
    const int wa = gfx_text_width(&gfx_font_10x20, a, 1);
    int x = x0 + 10;
    if (up && r == SRVN_RAIL_ON) {
        ui_bolt(c, x + 5, SN_STRIP_Y + SN_STRIP_H / 2, ink);
        x += UI_BOLT_W;
    }
    sn_text(c, gfx_rect_make(x, SN_STRIP_Y, wa + 2, SN_STRIP_H), a,
            &gfx_font_10x20, ink, GFX_ALIGN_LEFT);
    x += wa + 16;
    if (up && r == SRVN_RAIL_FAULT) {
        if (srvn_fault_text(v, b, sizeof(b)) > 0u) {
            field(c, &x, b, UI_DANGER);
        }
    } else if (up) {
        const uint16_t set = srvn_set_mv(v);
        char t[16];
        snprintf(b, sizeof(b), TR(SVN_SET), set != 0u ? srvn_fmt_v(set, t, sizeof(t))
                                                      : "--");
        field(c, &x, b, UI_TEXT_DIM);
        int32_t total = 0;
        for (unsigned k = 0; k < RCNODE_SRV_CH && srvn_win(v); ++k) {
            total += v->w.win.ch[k].mean_ma;
        }
        snprintf(b, sizeof(b), TR(SVN_TOTAL),
                 srvn_win(v) ? srvn_fmt_a(total, t, sizeof(t)) : "--");
        field(c, &x, b, UI_CURR);
        unsigned on = 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            on += (v->f.port_on >> k) & 1u;
        }
        snprintf(b, sizeof(b), TR(SVN_PORTS), on);
        field(c, &x, b, UI_TEXT_DIM);
    }
    if (up) {
        char t[16];
        snprintf(b, sizeof(b), "VIN %s", srvn_fmt_v(v->f.vin_mv, t, sizeof(t)));
        field(c, &x, b, UI_TEXT_DIM);
        if (v->win_st == (uint8_t)SRV_WINS_ON) {
            snprintf(b, sizeof(b), TR(SVN_RATE), (unsigned)v->w.per_s,
                     (unsigned long)v->w.gaps);
            field(c, &x, b, v->win_fresh ? UI_TEXT_DIM : UI_WARN);
        } else if (v->win_st == (uint8_t)SRV_WINS_NONE) {
            field(c, &x, TR(SVN_NO_STREAM_SHORT), UI_WARN);
        }
    }
    /* The running log, right: on every tab, as a run's file is. */
    if (sn.log.on) {
        char t[40];
        gfx_color_t lk;
        (void)sn_log_state(t, sizeof(t), &lk);
        const int w = gfx_text_width(UI_FONT_LABEL, t, 1);
        const int lx = SN_X1 - 12 - w;
        if (lx - 18 > x) {
            gfx_fill_circle(c, lx - 10, SN_STRIP_Y + SN_STRIP_H / 2, 6, UI_DANGER);
            sn_text(c, gfx_rect_make(lx, SN_STRIP_Y, w + 2, SN_STRIP_H), t,
                    UI_FONT_LABEL, UI_TEXT, GFX_ALIGN_LEFT);
        }
    }
}

/** @brief The footer: the name with the live line, ARM or DISARM, and the
 *         channel view's port.
 *  @param c The canvas. */
static void draw_footer(gfx_canvas_t *c)
{
    ui_footer_clear(c);
    char name[32], line[64];
    if (sn.chan >= 0) {
        snprintf(name, sizeof(name), TR(SVN_NAME_CHANNEL), (unsigned)sn.chan + 1u);
    } else {
        snprintf(name, sizeof(name), "%s",
                 sn.tab == SRVN_TAB_PASS    ? TR(SVN_NAME_PASS)
                 : sn.tab == SRVN_TAB_POWER ? TR(SVN_TAB_POWER)
                 : sn.tab == SRVN_TAB_GRAPH ? TR(SVN_TAB_GRAPH)
                 : sn.tab == SRVN_TAB_LOG   ? TR(SVN_TAB_LOG)
                 : sn.tab == SRVN_TAB_TEST  ? TR(SVN_TAB_TEST)
                 : sn.tab == SRVN_TAB_BUS   ? TR(SNB_TAB)
                                            : TR(SVN_TAB_CHANNELS));
    }
    gfx_color_t ink = UI_TEXT_DIM;
    (void)srvn_live_text(&sn.view, line, sizeof(line), &ink);
    const gfx_rect_t r = ui_footer_rect(UI_FOOTER_NAME);
    sn_text(c, gfx_rect_make(r.x + 16, r.y, r.w - 16, 26), name, &gfx_font_12x24,
            UI_TEXT, GFX_ALIGN_LEFT);
    const gfx_font_t *lf = gfx_text_width(&gfx_font_10x20, line, 1) <= r.w - 16
                               ? &gfx_font_10x20 : UI_FONT_LABEL;
    sn_text(c, gfx_rect_make(r.x + 16, r.y + 26, r.w - 16, 22), line, lf, ink,
            GFX_ALIGN_LEFT);
    if (srvn_armed(&sn.view)) {
        draw_off(c, SRVN_P_ARM, 0, "DISARM");
    } else if (srvn_asking(&sn.view)) {
        ui_button_font(c, srvn_part_rect(SRVN_P_ARM, 0), TR(SVN_ARM_ASK),
                       ui_action_fill(UI_ACTION_WAITING), false, true, UI_FONT_LABEL);
    } else {
        /* The node asks on its own screen first: amber, then DISARM. */
        sn_draw_hold(c, SRVN_P_ARM, 0, TR(SVN_ARM_HOLD), UI_ACTION_WAITING);
    }
    if (sn.chan < 0) {
        return;
    }
    if (sn_is_off(SRVN_P_CH_PORT, 0)) {
        /* One port of the group: an outline, as on the PORTS tab. */
        ui_button_outline(c, srvn_part_rect(SRVN_P_CH_PORT, 0), TR(SVN_PORT_OFF_BTN),
                          UI_DANGER, false, true, UI_FONT_LABEL);
    } else {
        sn_draw_hold(c, SRVN_P_CH_PORT, 0, TR(SVN_CV_PORT_ON), UI_ACTION_ACTIVE);
    }
}

void sn_draw_frame(gfx_canvas_t *c)
{
    draw_tabs(c);
    draw_strip(c);
    draw_footer(c);
}

void sn_draw_list(gfx_canvas_t *c)
{
    const unsigned k = (unsigned)sn.list;
    const gfx_rect_t box = gfx_rect_make(SN_LIST_X, SN_LIST_Y, SN_LIST_W,
                                         SN_LIST_HEAD + SRVN_LIST_ROWS * SN_LIST_RP + 4);
    ui_choice_list(c, box);
    gfx_draw_round_rect(c, box.x, box.y, box.w, box.h, UI_R_CARD, UI_ACCENT);
    char t[48];
    snprintf(t, sizeof(t), TR(SVN_LIST_TITLE), k + 1u);
    sn_text(c, gfx_rect_make(box.x + 16, box.y + 4, box.w - 32, SN_LIST_HEAD - 8), t,
            &gfx_font_12x24, UI_ACCENT, GFX_ALIGN_LEFT);
    const char *const rows[SRVN_LIST_ROWS - 1] = {
        TR(OFF), "PASS-THROUGH", "BENCH",
    };
    const uint8_t now = srvn_src(&sn.view, k);
    for (int i = 0; i < SRVN_LIST_ROWS; ++i) {
        ui_choice_row(c, srvn_part_rect(SRVN_P_LIST, i),
                      i < SRVN_LIST_ROWS - 1 ? rows[i] : TR(SVN_LIST_ALL),
                      i < SRVN_LIST_ROWS - 1 && now == (uint8_t)i,
                      sn_pressed(SRVN_P_LIST, i));
    }
}
