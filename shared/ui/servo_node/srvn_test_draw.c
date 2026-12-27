/**
 * @file
 * @brief SERVO NODE's TEST tab drawn, and where its parts are (srvn_int.h).
 *
 * Left card: the run's state in words, the four choices (CHANNELS, MOVE,
 * SAG LIMIT, HV SERVO) as tags, the steps and limits SERVO > TEST sets,
 * and the run's button: HOLD 2s: ARM + START, or STOP TEST in red while
 * the run goes; after a run GRAPH and REPORT beside it.  Right card: a row
 * a run channel: its verdict (its current and MOVING while the run goes),
 * idle, holding and peak current, lowest port voltage and moves seen, of
 * the step running or the last one run; a tap lists the channel's figures
 * per step and its brown-out voltage.  The rows are 30px: below the 48px
 * tap minimum, as SERVO NODE's CHANNELS rows.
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

_Static_assert(SN_T_TAG_Y + 3 * SN_T_TAG_P + 48 <= SN_BTN_Y - 24,
               "TEST's tags end over the steps' line");
_Static_assert(SN_T_ROW_Y + 8 * SN_T_ROW_P + SN_T_ROW_H <= SN_FLOOR,
               "TEST's 9 rows end over the footer");
_Static_assert(SN_X0 + SN_T_W < SN_T_RX, "TEST's two cards stand apart");

#define TL_X    262 /**< a list's box: its left, px */
#define TL_Y    110 /**< its top, px */
#define TL_W    500 /**< its width, px */
#define TL_HEAD 44  /**< its title line, px */
#define TL_RP   54  /**< its rows' pitch, px */
_Static_assert(TL_Y + TL_HEAD + 5 * TL_RP + 4 <= SN_FLOOR, "the lists end over the footer");

/** @brief The rows' columns. */
#define T_COLS 7
/** @brief Each column's x from the card's left, px. */
static const int k_cx[T_COLS] = { 10, 52, 204, 266, 328, 390, 448 };
/** @brief Each column's width, px. */
static const int k_cw[T_COLS] = { 40, 148, 60, 60, 60, 56, 52 };

/**
 * @brief The list's grid: its columns and rows for @p n entries.
 * @param n The entries.  @param cols Receives the columns.
 * @return The rows.
 */
static int grid(int n, int *cols)
{
    *cols = n > 4 ? 2 : 1;
    return (n + *cols - 1) / *cols;
}

/**
 * @brief The run channel shown in row @p k.
 * @param chans The run's channels.  @param k The row.
 * @return 0 to 8; -1 past the last.
 */
static int row_chan(uint16_t chans, int k)
{
    int n = 0;
    for (int c = 0; c < (int)RCNODE_SRV_CH; ++c) {
        if ((chans & (1u << c)) != 0u && n++ == k) {
            return c;
        }
    }
    return -1;
}

/**
 * @brief The open list's box.
 * @return It; an empty one with no list open.
 */
static gfx_rect_t list_box(void)
{
    const int n = sn_test_count(SRVN_P_T_LIST);
    int cols = 1;
    return n == 0 ? gfx_rect_make(0, 0, 0, 0)
                  : gfx_rect_make(TL_X, TL_Y, TL_W, TL_HEAD + grid(n, &cols) * TL_RP + 4);
}

bool sn_test_list_at(int x, int y)
{
    return sn.tab == SRVN_TAB_TEST && gfx_rect_contains(list_box(), x, y);
}

gfx_rect_t sn_test_rect(srvn_part_t p, int k)
{
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    (void)sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    const int tag_w = SN_X0 + SN_T_W - 12 - SN_T_TAG_X;
    switch (p) {
    case SRVN_P_T_CHANS:
    case SRVN_P_T_MOVE:
    case SRVN_P_T_SAG:
    case SRVN_P_T_HV:
        return gfx_rect_make(SN_T_TAG_X, SN_T_TAG_Y + (int)(p - SRVN_P_T_CHANS) * SN_T_TAG_P,
                             tag_w, 48);
    case SRVN_P_T_RUN:
        return gfx_rect_make(SN_X0 + 8, SN_BTN_Y, 236, SN_BTN_H);
    case SRVN_P_T_GRAPH:
        return gfx_rect_make(SN_X0 + 252, SN_BTN_Y, 112, SN_BTN_H);
    case SRVN_P_T_REPORT:
        return gfx_rect_make(SN_X0 + 368, SN_BTN_Y, SN_T_W - 376, SN_BTN_H);
    case SRVN_P_T_ROW:
        return row_chan(sn_test_rows(), k) >= 0
            ? gfx_rect_make(SN_T_RX + 4, SN_T_ROW_Y + k * SN_T_ROW_P, SN_X1 - SN_T_RX - 8,
                            SN_T_ROW_H)
            : gfx_rect_make(0, 0, 0, 0);
    case SRVN_P_T_LIST: {
        const int n = sn_test_count(p);
        int cols = 1;
        const int rows = grid(n, &cols);
        if (k < 0 || k >= n || rows == 0) {
            return gfx_rect_make(0, 0, 0, 0);
        }
        const int cw = (TL_W - 16 - (cols - 1) * 8) / cols;
        return gfx_rect_make(TL_X + 8 + (k / rows) * (cw + 8), TL_Y + TL_HEAD + (k % rows) * TL_RP,
                             cw, TL_RP - 4);
    }
    default:
        return gfx_rect_make(0, 0, 0, 0);
    }
}

/* ---------------------------------------------------------------- words */

/**
 * @brief MOVE's words.
 * @param m snt_move_t.  @return The words, static text.
 */
static const char *move_text(uint8_t m)
{
    return m == (uint8_t)SNT_MOVE_ONE ? TR(SNT_MOVE_ONE)
           : m == (uint8_t)SNT_MOVE_ALL ? TR(SNT_MOVE_ALL) : TR(SNT_MOVE_BOTH);
}

/**
 * @brief SAG LIMIT's words: 0.50V, OFF.
 * @param mv mV.  @param buf Receives them.  @param n Its size.  @return buf.
 */
static const char *sag_text(uint16_t mv, char *buf, size_t n)
{
    if (mv == 0u) {
        snprintf(buf, n, "%s", TR(SNT_OFF));
        return buf;
    }
    return srvn_fmt_v(mv, buf, n);
}

/**
 * @brief The phase under way in the operator's language; the CSV keeps
 *        snt_phase_name().
 * @param t The run, past the node's card and its rail's ON.
 * @return The word.
 */
static const char *phase_word(const snt_t *t)
{
    const bool all = t->group_all;
    switch ((snt_state_t)t->st) {
    case SNT_SET:     return TR(SNT_P_SET);
    case SNT_SETTLE:  return TR(SNT_P_SETTLE);
    case SNT_IDLE_PH: return TR(SNT_P_IDLE);
    case SNT_OUT:     return t->bo ? TR(SNT_P_BO)
                             : all ? TR(SNT_P_MOVE_ALL) : TR(SNT_P_MOVE_ONE);
    case SNT_HOLD:    return all ? TR(SNT_P_HOLD_ALL) : TR(SNT_P_HOLD_ONE);
    case SNT_BACK:    return t->bo ? TR(SNT_P_BO_BACK)
                             : all ? TR(SNT_P_BACK_ALL) : TR(SNT_P_BACK_ONE);
    case SNT_END:     return TR(SNT_P_END);
    default:          return "";
    }
}

/**
 * @brief The run's state in two lines: a word, then what it does.
 * @param t The run.  @param chans The channels.  @param word Receives the word.
 * @param line Receives the line.  @param n Their size.
 * @return The line's colour.
 */
static gfx_color_t state_text(const snt_t *t, uint16_t chans, char *word, char *line,
                              size_t n)
{
    char r[40];
    char v[16];
    if (snt_running(t)) {
        snprintf(word, n, "%s", TR(SNT_ST_RUN));
        switch ((snt_state_t)t->st) {
        case SNT_PREP:  snprintf(line, n, "%s", TR(SNT_ST_PREP)); break;
        case SNT_ARM:
            /* A paired node arms by itself: the words only while it asks. */
            snprintf(line, n, "%s",
                     srvn_asking(&sn.view) ? TR(SNT_ST_CARD) : TR(SNT_ST_ARM));
            break;
        case SNT_POWER: snprintf(line, n, "%s", TR(SNT_ST_POWER)); break;
        default: {
            const char *ph = phase_word(t);
            const bool one = !t->group_all && !t->bo && t->st >= (uint8_t)SNT_OUT;
            if (one) {
                snprintf(line, n, "%s %s S%u", srvn_fmt_v(snt_step_mv(t), v, sizeof(v)), ph,
                         (unsigned)t->who + 1u);
            } else {
                snprintf(line, n, "%s %s", srvn_fmt_v(snt_step_mv(t), v, sizeof(v)), ph);
            }
            break;
        }
        }
        return t->st == (uint8_t)SNT_ARM && srvn_asking(&sn.view) ? UI_WARN : UI_TEXT;
    }
    if (t->end == (uint8_t)SNT_END_NONE) {
        snprintf(word, n, "%s", TR(SNT_ST_READY));
        snprintf(line, n, TR(SNT_ST_CHANS), srvn_ranges(chans, r, sizeof(r)));
        return chans != 0u ? UI_TEXT : UI_TEXT_DIM;
    }
    if (t->end == (uint8_t)SNT_END_DONE) {
        snprintf(word, n, "%s", TR(SNT_END_DONE));
        snprintf(line, n, TR(SNT_ST_VERDICT), t->run_fail ? TR(SNT_V_FAIL) : TR(SNT_V_PASS));
        return t->run_fail ? UI_DANGER : UI_OK;
    }
    snprintf(word, n, "%s", TR(SNT_ST_ABORTED));
    if (t->end_ch != 0u) {
        snprintf(line, n, "%s S%u", snt_end_text((snt_end_t)t->end), (unsigned)t->end_ch);
    } else {
        snprintf(line, n, "%s", snt_end_text((snt_end_t)t->end));
    }
    return UI_WARN;
}

/* -------------------------------------------------------------- the card */

/**
 * @brief A choice's tag: raised while it takes a tap.
 * @param c The canvas.  @param p The part.  @param label Its label left.
 * @param val Its value in the tag.  @param ok It takes a tap.
 * @param ink The value's colour.
 */
static void tag(gfx_canvas_t *c, srvn_part_t p, const char *label, const char *val,
                bool ok, gfx_color_t ink)
{
    const gfx_rect_t r = srvn_part_rect(p, 0);
    sn_text(c, gfx_rect_make(SN_X0 + 14, r.y, SN_T_TAG_X - SN_X0 - 20, r.h), label,
            UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
    gfx_fill_chamfer_rect(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM, ok ? UI_PANEL_HI : UI_PANEL);
    if (sn_pressed(p, 0)) {
        gfx_draw_chamfer_rect(c, r.x, r.y, r.w, r.h, UI_CHAMFER_SM, UI_ACCENT);
    }
    sn_text(c, gfx_rect_make(r.x + 10, r.y, r.w - 16, r.h), val, UI_FONT_LABEL,
            ok ? ink : UI_TEXT_DIM, GFX_ALIGN_LEFT);
}

/**
 * @brief HV SERVO's hold: a choice the steps are read from, no output, so
 *        it keeps the neutral fill beside the other choices.
 * @param c The canvas.
 */
static void hv_hold(gfx_canvas_t *c)
{
    static ui_hold_t idle;
    const bool mine = sn.press_hold && sn_pressed(SRVN_P_T_HV, 0);
    ui_hold_button(c, srvn_part_rect(SRVN_P_T_HV, 0), TR(SNT_HV_HOLD),
                   UI_PANEL_HI, UI_WARN, mine ? &sn.hold : &idle, mine,
                   sn_why(SRVN_P_T_HV, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
}

/**
 * @brief The run's card.  @param c The canvas.  @param t The run.
 * @param chans The channels.  @param move MOVE.  @param sag SAG LIMIT, mV.
 * @param hv HV SERVO.
 */
static void run_card(gfx_canvas_t *c, const snt_t *t, uint16_t chans, uint8_t move,
                     uint16_t sag, bool hv)
{
    const int x = SN_X0, y = SN_BODY_Y;
    gfx_fill_round_rect(c, x, y, SN_T_W, SN_FLOOR - y, UI_R_CARD, UI_PANEL);
    char word[96];
    char line[96];
    const gfx_color_t ink = state_text(t, chans, word, line, sizeof(word));
    sn_text(c, gfx_rect_make(x + 14, y + 4, SN_T_W - 28, 18), word, UI_FONT_LABEL,
            UI_ACCENT, GFX_ALIGN_LEFT);
    sn_text(c, gfx_rect_make(x + 14, y + 22, SN_T_W - 28, 18), line,
            gfx_text_width(&gfx_font_10x20, line, 1) <= SN_T_W - 28 ? &gfx_font_10x20
                                                                    : UI_FONT_LABEL,
            ink, GFX_ALIGN_LEFT);
    const bool idle = !snt_running(t);
    char v[40];
    tag(c, SRVN_P_T_CHANS, TR(SNT_CHANNELS),
        chans != 0u ? srvn_ranges(chans, v, sizeof(v)) : "--", idle, UI_TEXT);
    tag(c, SRVN_P_T_MOVE, TR(SNT_MOVE), move_text(move), idle, UI_TEXT);
    tag(c, SRVN_P_T_SAG, TR(SNT_SAG), sag_text(sag, v, sizeof(v)), idle, UI_TEXT);
    if (hv) {
        tag(c, SRVN_P_T_HV, TR(SV_ROW_HV), TR(SNT_HV_ON), idle, UI_WARN);
    } else {
        sn_text(c, gfx_rect_make(SN_X0 + 14, SN_T_TAG_Y + 3 * SN_T_TAG_P,
                                 SN_T_TAG_X - SN_X0 - 20, 48),
                TR(SV_ROW_HV), UI_FONT_LABEL, UI_TEXT_DIM, GFX_ALIGN_LEFT);
        hv_hold(c);
    }
    /* What SERVO > TEST sets, read at START. */
    char steps[64] = "";
    size_t at = 0u;
    static const struct { setting_id_t id; uint16_t mv; } k_steps[SNT_STEPS_MAX] = {
        { SET_SERVO_STEP_48, 4800u }, { SET_SERVO_STEP_60, 6000u },
        { SET_SERVO_STEP_74, 7400u }, { SET_SERVO_STEP_84, 8400u },
    };
    for (unsigned i = 0; i < SNT_STEPS_MAX && at + 8u < sizeof(steps); ++i) {
        if (settings_get_bool(k_steps[i].id) && (k_steps[i].mv <= SNT_HV_MV || hv)) {
            char s[12];
            const int w = snprintf(steps + at, sizeof(steps) - at, "%s%s", at > 0u ? " " : "",
                                   srvn_fmt_v(k_steps[i].mv, s, sizeof(s)));
            at += w > 0 ? (size_t)w : 0u;
        }
    }
    snprintf(line, sizeof(line), TR(SNT_FROM_SERVO), at > 0u ? steps : "--",
             settings_get_bool(SET_SERVO_BROWNOUT) ? TR(SNT_ON) : TR(SNT_OFF));
    sn_text(c, gfx_rect_make(x + 14, SN_BTN_Y - 24, SN_T_W - 28, 20), line, UI_FONT_LABEL,
            UI_TEXT_DIM, GFX_ALIGN_LEFT);
    if (!idle) {
        ui_button_font(c, srvn_part_rect(SRVN_P_T_RUN, 0), TR(SV_STOP_TEST),
                       ui_action_fill(UI_ACTION_ACTIVE), false, true, UI_FONT_LABEL);
        return;
    }
    /* The node is armed first: amber, then STOP TEST. */
    sn_draw_hold(c, SRVN_P_T_RUN, 0, TR(SNT_START), UI_ACTION_WAITING);
    if (t->end != (uint8_t)SNT_END_NONE) {
        ui_button_font(c, srvn_part_rect(SRVN_P_T_GRAPH, 0), TR(GK_KEY), UI_PANEL_HI,
                       sn_pressed(SRVN_P_T_GRAPH, 0),
                       sn_why(SRVN_P_T_GRAPH, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
        ui_button_font(c, srvn_part_rect(SRVN_P_T_REPORT, 0), TR(FM_KIND_REPORT),
                       UI_PANEL_HI, sn_pressed(SRVN_P_T_REPORT, 0),
                       sn_why(SRVN_P_T_REPORT, 0) == SRVN_WHY_OK, UI_FONT_LABEL);
    }
}

/* -------------------------------------------------------- the channels */

/**
 * @brief The step whose figures the rows show: the one running, else the
 *        last one run.
 * @param t The run.  @return Its index; -1 none.
 */
static int shown_step(const snt_t *t)
{
    if (snt_running(t) && !t->bo && t->steps[t->step].run) {
        return (int)t->step;
    }
    for (int s = (int)t->n_steps - 1; s >= 0; --s) {
        if (t->steps[s].run) {
            return s;
        }
    }
    return -1;
}

/**
 * @brief A cell's figures as the columns write them.
 * @param cell The cell; NULL for none.  @param out Receives 5 texts.
 */
static void cell_texts(const snt_cell_t *cell, char out[5][16])
{
    for (int i = 0; i < 5; ++i) {
        snprintf(out[i], 16, "--");
    }
    if (cell == NULL) {
        return;
    }
    if (cell->idle_ok) {
        (void)srvn_fmt_a(cell->idle_ma, out[0], 16);
    }
    if (cell->hold_ok) {
        (void)srvn_fmt_a(cell->hold_ma, out[1], 16);
    }
    if (cell->peak_ma != 0) {
        (void)srvn_fmt_a(cell->peak_ma, out[2], 16);
    }
    if (cell->low_ok) {
        (void)srvn_fmt_v(cell->low_mv, out[3], 16);
    }
    if (cell->moves != 0u) {
        snprintf(out[4], 16, "%u/%u", (unsigned)cell->seen, (unsigned)cell->moves);
    }
}

/**
 * @brief One line of the table: 7 texts in the columns.
 * @param c The canvas.  @param y Its top.  @param h Its height.
 * @param txt The texts.  @param ink Each one's colour.
 */
static void columns(gfx_canvas_t *c, int y, int h, const char *const txt[T_COLS],
                    const gfx_color_t ink[T_COLS])
{
    for (int i = 0; i < T_COLS; ++i) {
        sn_text(c, gfx_rect_make(SN_T_RX + k_cx[i], y, k_cw[i], h), txt[i], UI_FONT_LABEL,
                ink[i], i < 2 ? GFX_ALIGN_LEFT : GFX_ALIGN_RIGHT);
    }
}

/**
 * @brief The verdict column of channel @p k: its verdict, or while the run
 *        goes its current now and MOVING.
 * @param t The run.  @param k The channel.  @param buf Receives it.
 * @param n Its size.  @return Its colour.
 */
static gfx_color_t verdict_cell(const snt_t *t, unsigned k, char *buf, size_t n)
{
    if (snt_running(t)) {
        const srv_view_t *v = &sn.view;
        const bool moving = (t->st == (uint8_t)SNT_OUT || t->st == (uint8_t)SNT_BACK)
                            && (t->group_all || t->bo || t->who == k);
        if (moving) {
            snprintf(buf, n, "%s", TR(SNT_MOVING));
            return UI_ACCENT;
        }
        if (srvn_win(v) && (v->w.win.have_i & (1u << k)) != 0u) {
            (void)srvn_fmt_a(v->w.win.ch[k].mean_ma, buf, n);
            return UI_TEXT;
        }
        snprintf(buf, n, "--");
        return UI_TEXT_DIM;
    }
    switch ((snt_verdict_t)t->verdict[k]) {
    case SNT_V_PASS:   snprintf(buf, n, "%s", TR(SNT_V_PASS)); return UI_OK;
    case SNT_V_FAIL:   snprintf(buf, n, "%s", TR(SNT_V_FAIL)); return UI_DANGER;
    case SNT_V_UNSEEN: snprintf(buf, n, "%s", TR(SNT_V_UNSEEN)); return UI_WARN;
    default:           snprintf(buf, n, "--"); return UI_TEXT_DIM;
    }
}

/**
 * @brief The heads of the table: the step's or the channel's.
 * @param c The canvas.  @param title The card's title.  @param first The
 *        first column's head.
 */
static void heads(gfx_canvas_t *c, const char *title, const char *first)
{
    const bool steps = first[0] != '\0';   /* the steps' table has no verdict */
    const int y = SN_BODY_Y;
    sn_text(c, gfx_rect_make(SN_T_RX + 10, y + 4, SN_X1 - SN_T_RX - 20, 18), title,
            UI_FONT_LABEL, UI_ACCENT, GFX_ALIGN_LEFT);
    const char *const h[T_COLS] = {
        first, steps ? "" : TR(SNT_C_VERDICT), TR(SNT_C_IDLE), TR(SNT_C_HOLD), TR(SNT_C_PEAK),
        TR(SNT_C_LOW), TR(SNT_C_MOVES),
    };
    const gfx_color_t ink[T_COLS] = {
        UI_TEXT_DIM, UI_TEXT_DIM, UI_TEXT_DIM, UI_TEXT_DIM, UI_TEXT_DIM, UI_TEXT_DIM,
        UI_TEXT_DIM,
    };
    columns(c, y + 22, 18, h, ink);
}

/**
 * @brief The rows: a run channel each.
 * @param c The canvas.  @param t The run.  @param chans The channels.
 */
static void rows(gfx_canvas_t *c, const snt_t *t, uint16_t chans)
{
    const int s = shown_step(t);
    char title[48];
    char v[16];
    if (s >= 0) {
        snprintf(title, sizeof(title), TR(SNT_STEP_TITLE),
                 srvn_fmt_v(t->steps[s].mv, v, sizeof(v)));
    } else {
        snprintf(title, sizeof(title), "%s", TR(SNT_CHANNELS));
    }
    heads(c, title, "");
    for (int r = 0; r < (int)RCNODE_SRV_CH; ++r) {
        const int k = row_chan(chans, r);
        if (k < 0) {
            break;
        }
        const gfx_rect_t b = srvn_part_rect(SRVN_P_T_ROW, r);
        gfx_fill_round_rect(c, b.x, b.y, b.w, b.h, UI_R_CTL,
                            sn_pressed(SRVN_P_T_ROW, r) ? UI_PANEL_HI : UI_PANEL_SUNK);
        char ch[12];
        char vd[24];
        char f[5][16];
        snprintf(ch, sizeof(ch), "S%d", k + 1);
        const gfx_color_t vi = verdict_cell(t, (unsigned)k, vd, sizeof(vd));
        cell_texts(s >= 0 ? &t->steps[s].c[k] : NULL, f);
        const char *const txt[T_COLS] = { ch, vd, f[0], f[1], f[2], f[3], f[4] };
        const gfx_color_t ink[T_COLS] = { UI_TEXT, vi, UI_TEXT, UI_TEXT, UI_TEXT, UI_TEXT,
                                          UI_TEXT };
        columns(c, b.y, b.h, txt, ink);
    }
}

/**
 * @brief One channel's figures per step and its brown-out voltage.
 * @param c The canvas.  @param t The run.  @param k The channel.
 */
static void steps_of(gfx_canvas_t *c, const snt_t *t, unsigned k)
{
    char title[48];
    snprintf(title, sizeof(title), TR(SNT_STEPS_OF), k + 1u);
    heads(c, title, TR(SNT_C_STEP));
    int r = 0;
    for (unsigned s = 0; s < t->n_steps; ++s) {
        if (!t->steps[s].run) {
            continue;
        }
        const gfx_rect_t b = gfx_rect_make(SN_T_RX + 4, SN_T_ROW_Y + r * SN_T_ROW_P,
                                           SN_X1 - SN_T_RX - 8, SN_T_ROW_H);
        gfx_fill_round_rect(c, b.x, b.y, b.w, b.h, UI_R_CTL, UI_PANEL_SUNK);
        char sv[16];
        char f[5][16];
        (void)srvn_fmt_v(t->steps[s].mv, sv, sizeof(sv));
        cell_texts(&t->steps[s].c[k], f);
        const char *const txt[T_COLS] = { sv, "", f[0], f[1], f[2], f[3], f[4] };
        const gfx_color_t ink[T_COLS] = { UI_TEXT, UI_TEXT, UI_TEXT, UI_TEXT, UI_TEXT,
                                          UI_TEXT, UI_TEXT };
        columns(c, b.y, b.h, txt, ink);
        ++r;
    }
    char line[64];
    char v[16];
    if (t->n_bo == 0u) {
        line[0] = '\0';
    } else if (t->bo_mv[k] != 0u) {
        snprintf(line, sizeof(line), TR(SNT_BO_GONE), srvn_fmt_v(t->bo_mv[k], v, sizeof(v)));
    } else if (t->bo_done == t->n_bo || (t->end == (uint8_t)SNT_END_DONE && t->bo_done > 0u)) {
        snprintf(line, sizeof(line), "%s", TR(SNT_BO_KEPT));
    } else if (t->bo_done == 0u) {
        snprintf(line, sizeof(line), "%s", TR(SNT_BO_NONE));
    } else {
        snprintf(line, sizeof(line), TR(SNT_BO_PART), srvn_fmt_v(t->bo_low_mv, v, sizeof(v)));
    }
    sn_text(c, gfx_rect_make(SN_T_RX + 10, SN_T_ROW_Y + r * SN_T_ROW_P, SN_X1 - SN_T_RX - 20,
                             SN_T_ROW_H),
            line, UI_FONT_LABEL, UI_TEXT, GFX_ALIGN_LEFT);
}

/* ------------------------------------------------------------- the list */

/**
 * @brief The open list over the body.
 * @param c The canvas.  @param list Which.  @param chans The channels.
 * @param move MOVE.  @param sag SAG LIMIT, mV.
 */
static void draw_list(gfx_canvas_t *c, uint8_t list, uint16_t chans, uint8_t move,
                      uint16_t sag)
{
    const int n = sn_test_count(SRVN_P_T_LIST);
    const gfx_rect_t box = list_box();
    ui_choice_list(c, box);
    gfx_draw_round_rect(c, box.x, box.y, box.w, box.h, UI_R_CARD, UI_ACCENT);
    sn_text(c, gfx_rect_make(box.x + 16, box.y + 4, box.w - 32, TL_HEAD - 8),
            list == 1u ? TR(SNT_CHANNELS) : list == 2u ? TR(SNT_MOVE) : TR(SNT_SAG),
            &gfx_font_12x24, UI_ACCENT, GFX_ALIGN_LEFT);
    for (int k = 0; k < n; ++k) {
        char t[28];
        bool on = false;
        if (list == 1u) {
            if (k < (int)RCNODE_SRV_CH) {
                snprintf(t, sizeof(t), "S%d", k + 1);
                on = (chans & (1u << k)) != 0u;
            } else {
                snprintf(t, sizeof(t), "%s", TR(SNT_DEFAULT));
            }
        } else if (list == 2u) {
            snprintf(t, sizeof(t), "%s", move_text((uint8_t)k));
            on = move == (uint8_t)k;
        } else {
            (void)sag_text(sn_test_sag(k), t, sizeof(t));
            on = sag == sn_test_sag(k);
        }
        ui_choice_row(c, srvn_part_rect(SRVN_P_T_LIST, k), t, on,
                      sn_pressed(SRVN_P_T_LIST, k));
    }
}

unsigned sn_test_steps_look(void)
{
    static const setting_id_t k_ids[] = {
        SET_SERVO_STEP_48, SET_SERVO_STEP_60, SET_SERVO_STEP_74,
        SET_SERVO_STEP_84, SET_SERVO_BROWNOUT,
    };
    unsigned look = 1u;
    for (size_t i = 0; i < sizeof(k_ids) / sizeof(k_ids[0]); ++i) {
        look = look << 1 | (settings_get_bool(k_ids[i]) ? 1u : 0u);
    }
    return look;
}

void sn_draw_test(gfx_canvas_t *c)
{
    sn.steps_drawn = sn_test_steps_look();
    uint16_t chans, sag;
    uint8_t move, list;
    bool hv;
    int of;
    const snt_t *t = sn_test_state(&chans, &move, &sag, &hv, &list, &of);
    run_card(c, t, chans, move, sag, hv);
    gfx_fill_round_rect(c, SN_T_RX, SN_BODY_Y, SN_X1 - SN_T_RX, SN_FLOOR - SN_BODY_Y,
                        UI_R_CARD, UI_PANEL);
    const uint16_t table = sn_test_rows();
    const int k = of >= 0 ? row_chan(table, of) : -1;
    if (k >= 0) {
        steps_of(c, t, (unsigned)k);
    } else {
        rows(c, t, table);
    }
    if (list != 0u) {
        draw_list(c, list, chans, move, sag);
    }
}
