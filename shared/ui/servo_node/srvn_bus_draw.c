/**
 * @file
 * @brief SERVO NODE's BUS tab drawn (srvn_int.h): a row a port, 29px
 *        apart, with its channel, what its wire carries, the detail, the
 *        session's state or READ ALL 9's finding and the port's power; the
 *        foot row; the question before READ ALL 9 switches ports off.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

/* The columns, x and width. */
#define B_CH_X   16  /**< the channel's left edge, px */
#define B_WIRE_X 60  /**< the wire's tag's left edge, px */
#define B_WIRE_W 170 /**< its width, px */
#define B_DET_X  240 /**< the detail's left edge, px */
#define B_DET_W  290 /**< its width, px */
#define B_SES_X  540 /**< the session's left edge, px */
#define B_SES_W  370 /**< its width, px */
#define B_PORT_X 916 /**< the port's left edge, px */
#define B_PORT_W 92  /**< its width, px */

_Static_assert(SN_B_ROW_Y + 9 * SN_PROW_P <= SN_BTN_Y, "BUS's rows end over its foot row");
_Static_assert(SN_B_FOOT_X + 4 * (SN_B_PROG_W + 4) + 280 <= SN_X1,
               "the foot row's buttons fit the row");
_Static_assert(SN_B_ASK_Y + SN_B_ASK_H <= SN_FLOOR, "the question ends over the footer");

gfx_rect_t sn_bus_rect(srvn_part_t p, int k)
{
    const int read_x = SN_B_FOOT_X + 4 * (SN_B_PROG_W + 4);
    const int ask_by = SN_B_ASK_Y + SN_B_ASK_H - 64;
    switch (p) {
    case SRVN_P_B_ROW:
        return (k >= 0 && k < (int)SNB_PORTS)
            ? gfx_rect_make(SN_X0, SN_B_ROW_Y + k * SN_PROW_P, SN_X1 - SN_X0, SN_PROW_H)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_B_PROG:
        return (k >= 0 && k < 4)
            ? gfx_rect_make(SN_B_FOOT_X + k * (SN_B_PROG_W + 4), SN_BTN_Y, SN_B_PROG_W, SN_BTN_H)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_B_READ:
        return gfx_rect_make(read_x, SN_BTN_Y, SN_X1 - read_x, SN_BTN_H);
    case SRVN_P_B_CANCEL:
        return gfx_rect_make(SN_B_ASK_X + 16, ask_by, 220, SN_BTN_H);
    case SRVN_P_B_GO:
        return gfx_rect_make(SN_B_ASK_X + SN_B_ASK_W - 356, ask_by, 340, SN_BTN_H);
    default:
        return gfx_rect_make(0, 0, 0, 0);
    }
}

gfx_rect_t sn_bus_col_rect(sn_col_t col)
{
    const int h = (int)SNB_PORTS * SN_PROW_P - (SN_PROW_P - SN_PROW_H);
    switch (col) {
    case SN_COL_WIRE:
        return gfx_rect_make(B_WIRE_X, SN_B_ROW_Y, B_WIRE_W, h);
    case SN_COL_SESSION:
        return gfx_rect_make(B_SES_X - 4, SN_B_ROW_Y, B_SES_W, h);
    case SN_COL_BUS_PORT:
        return gfx_rect_make(B_PORT_X, SN_B_ROW_Y, B_PORT_W, h);
    default:
        return gfx_rect_make(0, 0, 0, 0);
    }
}

/**
 * @brief A text in a row's column.
 * @param c The canvas.  @param x Its left edge.  @param w Its width.
 * @param y The row's top.  @param t The text.  @param f Its face.
 * @param ink Its colour.  @param al GFX_ALIGN_*.
 */
static void cell(gfx_canvas_t *c, int x, int w, int y, const char *t, const gfx_font_t *f,
                 gfx_color_t ink, gfx_align_t al)
{
    sn_text(c, gfx_rect_make(x, y, w, SN_PROW_H), t, f, ink, al);
}

/**
 * @brief The wire's tag text and colour.
 * @param r The row.  @param buf Receives the text.  @param n Its size.
 * @return Its colour.
 */
static gfx_color_t wire_tag(const snb_row_t *r, char *buf, size_t n)
{
    switch (r->wire) {
    case SNB_WIRE_SERVO_PWM:   snprintf(buf, n, "SERVO PWM"); return UI_ACCENT;
    case SNB_WIRE_MOTOR_PWM:   snprintf(buf, n, "MOTOR PWM"); return UI_WARN;
    case SNB_WIRE_PPM:         snprintf(buf, n, "PPM"); return UI_WARN;
    case SNB_WIRE_DSHOT:
    case SNB_WIRE_DSHOT_BIDIR:
    case SNB_WIRE_PROG_DSHOT:  snprintf(buf, n, "DSHOT%u", (unsigned)r->rate); return UI_WARN;
    case SNB_WIRE_PROG:        snprintf(buf, n, "%s", TR(OUT_PROG_PORT)); return UI_ACCENT;
    case SNB_WIRE_KST:         snprintf(buf, n, "KST"); return UI_OK;
    case SNB_WIRE_HITEC:       snprintf(buf, n, "HITEC D"); return UI_OK;
    case SNB_WIRE_ESC:         snprintf(buf, n, "ESC WIRE"); return UI_OK;
    case SNB_WIRE_YGE:         snprintf(buf, n, "YGE"); return UI_OK;
    case SNB_WIRE_NONE:        snprintf(buf, n, "%s", TR(SNB_WIRE_NONE)); return UI_TEXT_DIM;
    default:                   snprintf(buf, n, "--"); return UI_TEXT_DIM;
    }
}

/**
 * @brief The detail: rate and range, the input it passes, a throttle, the
 *        programming port.
 * @param r The row.  @param k The port, 1 to 9.
 * @param buf Receives it.  @param n Its size.
 */
static void detail(const snb_row_t *r, unsigned k, char *buf, size_t n)
{
    buf[0] = '\0';
    switch (r->wire) {
    case SNB_WIRE_SERVO_PWM:
        if (srvn_win(&sn.view) && (sn.view.w.win.flags & RCNODE_SWF_PASS) != 0u
            && srvn_src(&sn.view, k - 1u) == RCNODE_SSRC_PASS) {
            snprintf(buf, n, TR(SNB_D_PASS), k);
        } else {
            snprintf(buf, n, "%uHz %u-%uus", (unsigned)r->rate, (unsigned)r->min_us,
                     (unsigned)r->max_us);
        }
        break;
    case SNB_WIRE_MOTOR_PWM:
    case SNB_WIRE_PPM:
        snprintf(buf, n, TR(SNB_D_THR_HZ), (unsigned)r->rate);
        break;
    case SNB_WIRE_DSHOT:
    case SNB_WIRE_PROG_DSHOT:
        snprintf(buf, n, "%s", TR(SNB_D_THR));
        break;
    case SNB_WIRE_DSHOT_BIDIR:
        snprintf(buf, n, "%s", TR(SNB_D_BIDIR));
        break;
    default:
        if (r->prog) {
            snprintf(buf, n, TR(OUT_PROG_PORT_N), (unsigned)r->pport + 1u);
        }
        break;
    }
}

/**
 * @brief READ ALL 9's line for the port it works on.
 * @param run The run.  @param buf Receives it.  @param n Its size.
 */
static void step_text(const snb_t *run, char *buf, size_t n)
{
    const char *who = run->fam == (uint8_t)SNB_FAM_HITEC ? "HITEC D" : "KST";
    switch (run->st) {
    case SNB_ST_SETTLE:  snprintf(buf, n, TR(SNB_S_SETTLE), who); break;
    case SNB_ST_CONNECT: snprintf(buf, n, TR(SNB_S_CONNECT), who); break;
    case SNB_ST_LEAVE:   snprintf(buf, n, TR(SNB_S_LEAVE), who); break;
    default:             snprintf(buf, n, "%s", TR(SNB_S_OFF)); break;
    }
}

/**
 * @brief A finding of READ ALL 9.
 * @param run The run.  @param i The port's index.
 * @param buf Receives it.  @param n Its size.
 * @return Its colour.
 */
static gfx_color_t result_text(const snb_t *run, unsigned i, char *buf, size_t n)
{
    static const ui_text_id_t k_ids[] = {
        [SNB_RES_NO_SERVO] = TX_SNB_R_NO_SERVO,
        [SNB_RES_FAILED] = TX_SNB_R_FAILED,
        [SNB_RES_REFUSED] = TX_SNB_R_REFUSED,
        [SNB_RES_NOT_READY] = TX_SNB_R_NOT_READY,
        [SNB_RES_SKIP_BEC] = TX_SNB_R_SKIP_BEC,
        [SNB_RES_SKIP_BEC_UNKNOWN] = TX_SNB_R_SKIP_BEC_UNKNOWN,
        [SNB_RES_SKIP_THROTTLE] = TX_SNB_R_SKIP_THROTTLE,
        [SNB_RES_SKIP_NO_SWITCH] = TX_SNB_R_SKIP_NO_SWITCH,
        [SNB_RES_SKIP_NO_PORT] = TX_SNB_R_SKIP_NO_PORT,
        [SNB_RES_CUT] = TX_SNB_R_CUT,
    };
    const uint8_t r = run->res[i];
    if (r == (uint8_t)SNB_RES_KST || r == (uint8_t)SNB_RES_HITEC) {
        snprintf(buf, n, TR(SNB_R_READ), run->ident[i]);
        return UI_OK;
    }
    snprintf(buf, n, "%s", ui_tr(k_ids[r]));
    return r == (uint8_t)SNB_RES_NO_SERVO || r == (uint8_t)SNB_RES_SKIP_NO_PORT
                   || r == (uint8_t)SNB_RES_SKIP_NO_SWITCH
               ? UI_TEXT_DIM
               : UI_WARN;
}

/**
 * @brief The session column: READ ALL 9 on the port, a BEC, a finding, a
 *        throttle, a session open, a programming port not connected.
 * @param r The row.  @param k The port, 1 to 9.
 * @param buf Receives it.  @param n Its size.
 * @return Its colour.
 */
static gfx_color_t session(const snb_row_t *r, unsigned k, char *buf, size_t n)
{
    const snb_t *run = sn_bus_run();
    const srv_view_t *v = &sn.view;
    const uint16_t bit = (uint16_t)(1u << (k - 1u));
    buf[0] = '\0';
    if (snb_running(run) && (run->k == k || (run->st == (uint8_t)SNB_ST_ALL_OFF
                                              && (v->f.port_on & bit) != 0u))) {
        step_text(run, buf, n);
        return UI_ACCENT;
    }
    if (v->pw_fresh && (v->pw.bec & bit) != 0u) {
        char volts[16] = "";
        if (srvn_win(v) && (v->w.win.have_v & bit) != 0u) {
            (void)srvn_fmt_v(v->w.win.ch[k - 1u].mean_mv, volts, sizeof(volts));
        }
        if (volts[0] != '\0') {
            snprintf(buf, n, TR(SNB_BEC_ON), volts);
        } else {
            snprintf(buf, n, "%s", TR(SNB_BEC));
        }
        return UI_WARN;
    }
    if (run->res[k - 1u] != (uint8_t)SNB_RES_NONE) {
        return result_text(run, k - 1u, buf, n);
    }
    if (r->throttle) {
        snprintf(buf, n, "%s", TR(SNB_NO_POWER_THR));
        return UI_WARN;
    }
    if (r->wire >= (uint8_t)SNB_WIRE_KST) {
        snprintf(buf, n, "%s", TR(SNB_OPEN));
        return UI_OK;
    }
    if (r->prog) {
        snprintf(buf, n, "%s", TR(SNB_NOT_CONNECTED));
    }
    return UI_TEXT_DIM;
}

/**
 * @brief One port's row.
 * @param c The canvas.  @param in The inputs.  @param i The port's index.
 */
static void draw_row(gfx_canvas_t *c, const snb_in_t *in, unsigned i)
{
    const gfx_rect_t box = sn_bus_rect(SRVN_P_B_ROW, (int)i);
    const unsigned k = i + 1u;
    snb_row_t r;
    snb_row(in, k, &r);
    const bool sel = sn_bus_sel() == (int)i;
    gfx_fill_round_rect(c, box.x, box.y, box.w, box.h, UI_R_CTL,
                        sn_pressed(SRVN_P_B_ROW, (int)i) ? UI_PANEL_HI : UI_PANEL);
    gfx_draw_round_rect(c, box.x, box.y, box.w, box.h, UI_R_CTL, sel ? UI_ACCENT : UI_EDGE);
    const int y = box.y;
    char t[96];
    snprintf(t, sizeof(t), "S%u", k);
    cell(c, B_CH_X, 40, y, t, &gfx_font_12x24, UI_TEXT, GFX_ALIGN_LEFT);
    const gfx_color_t wink = wire_tag(&r, t, sizeof(t));
    gfx_fill_chamfer_rect(c, B_WIRE_X, y + 2, B_WIRE_W, SN_PROW_H - 4, UI_CHAMFER_SM,
                          UI_PANEL_HI);
    cell(c, B_WIRE_X + 8, B_WIRE_W - 12, y, t, UI_FONT_LABEL, wink, GFX_ALIGN_LEFT);
    detail(&r, k, t, sizeof(t));
    cell(c, B_DET_X, B_DET_W, y, t, UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
    const gfx_color_t sink = session(&r, k, t, sizeof(t));
    cell(c, B_SES_X, B_SES_W, y, t, UI_FONT_LABEL, sink, GFX_ALIGN_LEFT);
    gfx_color_t pink = UI_TEXT_DIM;
    const char *pw = srvn_port_tag(&sn.view, i, &pink);
    if (srvn_port_live(&sn.view, i)) {
        ui_text_on_in(c, gfx_rect_make(B_PORT_X, y, B_PORT_W, SN_PROW_H), pw, UI_FONT_LABEL,
                      GFX_ALIGN_RIGHT);
    } else {
        cell(c, B_PORT_X, B_PORT_W, y, pw, UI_FONT_LABEL, pink, GFX_ALIGN_RIGHT);
    }
}

/** @brief The foot row.  @param c The canvas. */
static void draw_foot(gfx_canvas_t *c)
{
    const snb_t *run = sn_bus_run();
    const bool going = snb_running(run);
    char t[64];
    if (going) {
        snprintf(t, sizeof(t), "%s", TR(SNB_READ_ALL));
        sn_text(c, gfx_rect_make(SN_X0 + 6, SN_BTN_Y, 190, 24), t, UI_FONT_LABEL, UI_ACCENT,
                GFX_ALIGN_LEFT);
        snprintf(t, sizeof(t), TR(SNB_PORT_OF), (unsigned)(run->k != 0u ? run->k : 1u));
    } else {
        snprintf(t, sizeof(t), TR(SNB_PROGRAM), (unsigned)sn_bus_sel() + 1u);
        sn_text(c, gfx_rect_make(SN_X0 + 6, SN_BTN_Y, 190, 24), t, UI_FONT_LABEL, UI_ACCENT,
                GFX_ALIGN_LEFT);
        snprintf(t, sizeof(t), "%s", TR(SNB_ONE_SESSION));
    }
    sn_text(c, gfx_rect_make(SN_X0 + 6, SN_BTN_Y + 24, 190, 24), t, UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
    static const char *const k_prog[4] = { "KST", "HITEC", "ESC WIRE", "YGE" };
    for (int i = 0; i < 4; ++i) {
        ui_button_font(c, sn_bus_rect(SRVN_P_B_PROG, i), k_prog[i], UI_PANEL_HI,
                       sn_pressed(SRVN_P_B_PROG, i), !going, UI_FONT_LABEL);
    }
    if (going) {
        ui_button_font(c, sn_bus_rect(SRVN_P_B_READ, 0), TR(SNB_LEAVE),
                       UI_PANEL_HI, false, true, UI_FONT_LABEL);
    } else if (sn_is_hold(SRVN_P_B_READ, 0)) {
        sn_draw_hold(c, SRVN_P_B_READ, 0, TR(SNB_HOLD_READ), UI_ACTION_ACTIVE);
    } else {
        ui_button_font(c, sn_bus_rect(SRVN_P_B_READ, 0), TR(SNB_READ_ALL), UI_PANEL_HI,
                       sn_pressed(SRVN_P_B_READ, 0), sn_why(SRVN_P_B_READ, 0) == SRVN_WHY_OK,
                       UI_FONT_LABEL);
    }
}

/** @brief The question before READ ALL 9 switches ports off.  @param c The canvas. */
static void draw_ask(gfx_canvas_t *c)
{
    const gfx_rect_t b = gfx_rect_make(SN_B_ASK_X, SN_B_ASK_Y, SN_B_ASK_W, SN_B_ASK_H);
    gfx_fill_round_rect(c, b.x, b.y, b.w, b.h, UI_R_CARD, UI_PANEL);
    gfx_draw_round_rect(c, b.x, b.y, b.w, b.h, UI_R_CARD, UI_WARN);
    char t[128];
    sn_text(c, gfx_rect_make(b.x + 16, b.y + 12, b.w - 32, 32), TR(PNP_ASK_TITLE),
            &gfx_font_12x24, UI_WARN, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(b.x + 16, b.y + 56, b.w - 32, 28), sn_bus_ask_line(t, sizeof(t)),
            &gfx_font_10x20, UI_TEXT, GFX_ALIGN_LEFT);
    const uint16_t set = srvn_set_mv(&sn.view);
    if (set != 0u) {
        snprintf(t, sizeof(t), TR(PNP_ASK_SET), (unsigned)(set / 1000u),
                 (unsigned)(set % 1000u / 10u));
    } else {
        snprintf(t, sizeof(t), "%s", TR(PNP_ASK_UNSET));
    }
    sn_text(c, gfx_rect_make(b.x + 16, b.y + 96, b.w - 32, 24), t, UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(b.x + 16, b.y + 124, b.w - 32, 24), TR(SNB_ASK_EACH),
            UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
    ui_button_font(c, sn_bus_rect(SRVN_P_B_CANCEL, 0), TR(CANCEL), UI_PANEL_HI,
                   sn_pressed(SRVN_P_B_CANCEL, 0), true, UI_FONT_LABEL);
    sn_draw_hold(c, SRVN_P_B_GO, 0, TR(SNB_HOLD_READ), UI_ACTION_ACTIVE);
}

void sn_draw_bus(gfx_canvas_t *c)
{
    const gfx_font_t *f = UI_FONT_LABEL;
    const gfx_color_t d = UI_TEXT_DIM;
    const int y = SN_BODY_Y;
    sn_text(c, gfx_rect_make(B_CH_X, y, 40, SN_HEAD_H), "CH", f, d, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(B_WIRE_X + 8, y, B_WIRE_W, SN_HEAD_H), TR(SNB_H_WIRE), f, d,
            GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(B_DET_X, y, B_DET_W, SN_HEAD_H), TR(SNB_H_DETAIL), f, d,
            GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(B_SES_X, y, B_SES_W, SN_HEAD_H), TR(SNB_H_SESSION), f, d,
            GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(B_PORT_X, y, B_PORT_W, SN_HEAD_H), "PORT", f, d, GFX_ALIGN_RIGHT);
    if (sn_bus_asking()) {
        draw_ask(c);      /* over the rows and the foot row: they wait */
        return;
    }
    snb_in_t in;
    sn_bus_in(&in, &sn.view);
    for (unsigned i = 0; i < SNB_PORTS; ++i) {
        draw_row(c, &in, i);
    }
    draw_foot(c);
}
