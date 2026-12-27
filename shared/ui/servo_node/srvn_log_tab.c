/**
 * @file
 * @brief SERVO NODE's LOG tab (srvn_int.h): the servo node's RSRVnnn.CSV
 *        (srv_log.h).
 *
 * Left card: the state (LOG RUNNING, LOG ENDED, NO LOG RUNNING), the
 * file's name and folder, what started it, its time, rows and gaps, the
 * rate the stream runs at, AUTO LOGS and USER LOGS as SETUP > SD CARD sets
 * them, and the logger's word on the file; START LOG or STOP LOG, and
 * GRAPH, which opens the last log written in LOGS.  STOP LOG acts on the
 * press.  Right card: the last 8 windows of one channel (< S<k> and S<k>
 * > pick it): window number, pulse in and out, mean and highest current,
 * port voltage; a window missing from the numbers is a gap.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srvn_int.h"

#include <stdio.h>
#include <string.h>

#include "settings.h"
/* ui_text.h before ui_theme.h: ui_text.def ends by undefining UI_TEXT. */
#include "ui_text.h"
#include "ui_theme.h"

/** @brief The rows' table's columns, x from the card's left and width. @{ */
#define R_COLS 6
/** @} */

/**
 * @brief "mm:ss" of a time.
 * @param ms The time.  @param buf Receives it.  @param n Its size.
 * @return buf.
 */
static const char *mmss(uint32_t ms, char *buf, size_t n)
{
    const unsigned s = (unsigned)(ms / 1000u);
    snprintf(buf, n, "%02u:%02u", s / 60u, s % 60u);
    return buf;
}

/**
 * @brief The logger's word on the log is about the log shown.
 * @return true when it is about the log shown.
 */
static bool card_mine(void)
{
    return sn.log.card.id != 0u && sn.log.card.id == sn.log.id;
}

const char *sn_log_state(char *buf, size_t n, gfx_color_t *ink)
{
    char t[12];
    const srv_log_card_t *c = &sn.log.card;
    const bool mine = card_mine();
    *ink = UI_TEXT;
    if (sn.log.on) {
        char stem[LOG_RUN_NAME_MAX];
        snprintf(stem, sizeof(stem), "%s",
                 mine && c->name[0] != '\0' ? c->name : TR(SVN_LOG_WAIT));
        char *dot = strchr(stem, '.');
        if (dot != NULL) {
            *dot = '\0';
        }
        snprintf(buf, n, "%s %s", stem, mmss(sn.log.t_ms, t, sizeof(t)));
        return buf;
    }
    const uint8_t st = mine ? c->st : (uint8_t)SRV_LOG_CARD_NONE;
    *ink = st >= (uint8_t)SRV_LOG_CARD_NO_CARD ? UI_DANGER : UI_TEXT_DIM;
    switch (st) {
    case SRV_LOG_CARD_NO_CARD:  snprintf(buf, n, "%s", TR(SVN_LOG_NO_CARD)); break;
    case SRV_LOG_CARD_FULL:     snprintf(buf, n, "%s", TR(SVN_LOG_FULL)); break;
    case SRV_LOG_CARD_NO_FILE:  snprintf(buf, n, "%s", TR(SVN_LOG_NO_FILE)); break;
    case SRV_LOG_CARD_FAILED:   snprintf(buf, n, TR(SVN_LOG_SHORT), c->name); break;
    case SRV_LOG_CARD_CLOSED:
    case SRV_LOG_CARD_OPEN:     snprintf(buf, n, "%s", c->name); break;
    default:                    snprintf(buf, n, "%s", TR(SVN_LOG_IDLE)); break;
    }
    return buf;
}

/**
 * @brief A figure box: its name small, its value large, right.
 * @param c The canvas.  @param x Its left.  @param y Its top.  @param w Its
 *        width.  @param name Its name.  @param val Its value.
 * @param ink The value's colour.
 */
static void box(gfx_canvas_t *c, int x, int y, int w, const char *name,
                const char *val, gfx_color_t ink)
{
    gfx_fill_round_rect(c, x, y, w, 60, UI_R_CTL, UI_PANEL_SUNK);
    sn_text(c, gfx_rect_make(x + 8, y + 2, w - 16, 18), name, UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(x + 8, y + 22, w - 16, 34), val, UI_FONT_NUM, ink,
            GFX_ALIGN_RIGHT);
}

/**
 * @brief A line of the file's card: name left, value right.
 * @param c The canvas.  @param y Its top.  @param name The name.
 * @param val The value.  @param ink The value's colour.
 */
static void line(gfx_canvas_t *c, int y, const char *name, const char *val,
                 gfx_color_t ink)
{
    sn_text(c, gfx_rect_make(SN_X0 + 14, y, 150, 22), name, UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(SN_X0 + 170, y, SN_LOG_W - 184, 22), val, UI_FONT_LABEL,
            ink, GFX_ALIGN_LEFT);
}

/** @brief The file's card.  @param c The canvas. */
static void file_card(gfx_canvas_t *c)
{
    const srv_log_t *m = &sn.log;
    const int x = SN_X0, y = SN_BODY_Y;
    gfx_fill_round_rect(c, x, y, SN_LOG_W, SN_FLOOR - y, UI_R_CARD, UI_PANEL);
    const bool mine = card_mine();
    sn_text(c, gfx_rect_make(x + 14, y + 4, 300, 20),
            m->on ? TR(SVN_LOG_RUNNING) : m->id != 0u ? TR(SVN_LOG_ENDED)
                                                      : TR(SVN_LOG_IDLE),
            UI_FONT_LABEL, UI_ACCENT, GFX_ALIGN_LEFT);
    char t[64], u[16];
    gfx_color_t ink;
    (void)sn_log_state(t, sizeof(t), &ink);
    if (m->on) {
        gfx_fill_circle(c, x + 24, y + 44, 9, UI_DANGER);
        snprintf(t, sizeof(t), "%s", mine && m->card.name[0] != '\0'
                                         ? m->card.name : TR(SVN_LOG_WAIT));
        ink = UI_TEXT;
    }
    sn_text(c, gfx_rect_make(x + 42, y + 26, SN_LOG_W - 56, 36), t,
            &gfx_font_12x24, ink, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(x + 14, y + 64, 220, 22),
            mine && m->card.dir[0] != '\0' ? m->card.dir : "", UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(x + 230, y + 64, SN_LOG_W - 244, 22),
            m->by == SRV_LOG_BY_ARM ? TR(SVN_LOG_BY_ARM)
            : m->by == SRV_LOG_BY_USER ? TR(SVN_LOG_BY_USER) : "",
            UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_RIGHT);
    const int bw = (SN_LOG_W - 28 - 16) / 3, by = y + 92;
    box(c, x + 14, by, bw, TR(SVN_LOG_TIME), m->id != 0u ? mmss(m->t_ms, u, sizeof(u))
                                                         : "--", UI_TEXT);
    snprintf(t, sizeof(t), "%lu", (unsigned long)m->rows);
    box(c, x + 22 + bw, by, bw, TR(SVN_LOG_ROWS), m->id != 0u ? t : "--", UI_TEXT);
    snprintf(t, sizeof(t), "%lu", (unsigned long)m->gaps);
    box(c, x + 30 + 2 * bw, by, bw, TR(SVN_LOG_GAPS), m->id != 0u ? t : "--",
        m->gaps != 0u ? UI_WARN : UI_OK);
    const srv_view_t *v = &sn.view;
    snprintf(t, sizeof(t), TR(SVN_LOG_RATE_V),
             srvn_win(v) ? (unsigned)v->w.per_s : 0u);
    line(c, y + 162, TR(SVN_LOG_RATE), srvn_win(v) ? t : "--", UI_TEXT);
    line(c, y + 186, TR(SVN_LOG_AUTO),
         settings_get_bool(SET_LOG_AUTO) ? TR(SVN_LOG_AUTO_ON) : TR(SVN_LOG_SET_OFF),
         settings_get_bool(SET_LOG_AUTO) ? UI_TEXT : UI_WARN);
    line(c, y + 210, TR(SVN_LOG_USER),
         settings_get_bool(SET_LOG_USER) ? TR(SVN_LOG_USER_ON) : TR(SVN_LOG_SET_OFF),
         settings_get_bool(SET_LOG_USER) ? UI_TEXT : UI_WARN);
    (void)sn_log_state(t, sizeof(t), &ink);
    line(c, y + 234, TR(SVN_LOG_FILE), m->id != 0u ? t : "--",
         m->on ? UI_TEXT : ink);
    if (m->on) {
        ui_button_font(c, srvn_part_rect(SRVN_P_LOG_RUN, 0), TR(SVN_LOG_STOP),
                       ui_action_fill(UI_ACTION_ACTIVE), false, true, UI_FONT_LABEL);
    } else {
        ui_button_font(c, srvn_part_rect(SRVN_P_LOG_RUN, 0), TR(SVN_LOG_START),
                       UI_PANEL_HI, sn_pressed(SRVN_P_LOG_RUN, 0),
                       sn_why(SRVN_P_LOG_RUN, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
    }
    ui_button_font(c, srvn_part_rect(SRVN_P_LOG_GRAPH, 0), TR(GK_KEY), UI_PANEL_HI,
                   sn_pressed(SRVN_P_LOG_GRAPH, 0),
                   sn_why(SRVN_P_LOG_GRAPH, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
}

/**
 * @brief "1.23" of mA in A, "" without.
 * @param ma The current.  @param ok It is a reading.
 * @param buf Receives it.  @param n Its size.  @return buf.
 */
static const char *amps(int ma, bool ok, char *buf, size_t n)
{
    if (!ok) {
        snprintf(buf, n, "--");
    } else {
        const int a = ma < 0 ? -ma : ma;
        snprintf(buf, n, "%s%d.%02d", ma < 0 ? "-" : "", a / 1000, (a % 1000) / 10);
    }
    return buf;
}

/** @brief The rows' card.  @param c The canvas. */
static void rows_card(gfx_canvas_t *c)
{
    const int x = SN_LOG_RX, y = SN_BODY_Y, w = SN_X1 - SN_LOG_RX;
    const unsigned k = (unsigned)sn.log_k;
    gfx_fill_round_rect(c, x, y, w, SN_FLOOR - y, UI_R_CARD, UI_PANEL);
    char t[48];
    snprintf(t, sizeof(t), TR(SVN_LOG_LAST), k + 1u);
    sn_text(c, gfx_rect_make(x + 14, y + 4, w - 28, 20), t, UI_FONT_LABEL, UI_ACCENT,
            GFX_ALIGN_LEFT);
    static const ui_text_id_t k_head[R_COLS] = {
        TX_SVN_LOG_C_WIN, TX_SVN_LOG_C_IN, TX_SVN_LOG_C_OUT, TX_SVN_LOG_C_CUR,
        TX_SVN_LOG_C_MAX, TX_SVN_LOG_C_VOLT,
    };
    static const int k_x[R_COLS] = { 10, 92, 166, 240, 318, 396 };
    static const int k_w[R_COLS] = { 76, 70, 70, 74, 74, 80 };
    for (int i = 0; i < R_COLS; ++i) {
        sn_text(c, gfx_rect_make(x + k_x[i], y + 28, k_w[i], 20),
                ui_tr(k_head[i]), UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_RIGHT);
    }
    for (int r = 0; r < sn.rows_n; ++r) {
        const rcnode_srv_win_t *pw = &sn.rows[r].win;
        const rcnode_srv_ch_t *ch = &pw->ch[k];
        const bool hi = (pw->have_i & (1u << k)) != 0u;
        char cell[R_COLS][16];
        snprintf(cell[0], sizeof(cell[0]), "%u", (unsigned)pw->num);
        snprintf(cell[1], sizeof(cell[1]), ch->in_us != 0u ? "%u" : "--",
                 (unsigned)ch->in_us);
        snprintf(cell[2], sizeof(cell[2]), ch->out_us != 0u ? "%u" : "--",
                 (unsigned)ch->out_us);
        (void)amps(ch->mean_ma, hi, cell[3], sizeof(cell[3]));
        (void)amps(ch->max_ma, hi, cell[4], sizeof(cell[4]));
        if ((pw->have_v & (1u << k)) != 0u) {
            (void)srvn_fmt_v(ch->mean_mv, cell[5], sizeof(cell[5]));
            char *v = strchr(cell[5], 'V');
            if (v != NULL) {
                *v = '\0';
            }
        } else {
            snprintf(cell[5], sizeof(cell[5]), "--");
        }
        const int ry = y + 50 + r * 22;
        for (int i = 0; i < R_COLS; ++i) {
            sn_text(c, gfx_rect_make(x + k_x[i], ry, k_w[i], 22), cell[i],
                    UI_FONT_LABEL, r == sn.rows_n - 1 ? UI_TEXT : UI_TEXT_DIM,
                    GFX_ALIGN_RIGHT);
        }
    }
    (void)ui_text_wrap(c, gfx_rect_make(x + 14, y + 52 + SN_LOG_ROWS * 22, w - 28, 18),
                       18, TR(SVN_LOG_ROW_HELP), UI_FONT_LABEL, UI_TEXT_DIM);
    snprintf(t, sizeof(t), "< S%u", (k + RCNODE_SRV_CH - 1u) % RCNODE_SRV_CH + 1u);
    ui_button_font(c, srvn_part_rect(SRVN_P_LOG_PREV, 0), t, UI_PANEL_HI,
                   sn_pressed(SRVN_P_LOG_PREV, 0), true, UI_FONT_LABEL);
    snprintf(t, sizeof(t), "S%u >", (k + 1u) % RCNODE_SRV_CH + 1u);
    ui_button_font(c, srvn_part_rect(SRVN_P_LOG_NEXT, 0), t, UI_PANEL_HI,
                   sn_pressed(SRVN_P_LOG_NEXT, 0), true, UI_FONT_LABEL);
}

void sn_draw_log(gfx_canvas_t *c)
{
    file_card(c);
    rows_card(c);
}
