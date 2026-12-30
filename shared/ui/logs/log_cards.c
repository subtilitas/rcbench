/**
 * @file
 * @brief LOGS' cards with two cursors: per series the values at A and at B
 *        and their difference, or with ANALYSIS on the figures between them.
 *        See log_cursors.h.
 *
 * The values need the two rows alone.  The figures between are kept for the
 * pair of rows they were taken for (log_meas.h), so a frame that draws the
 * same pair reads no row; past PV_ANA_ROWS rows they are taken when the
 * finger lifts, and the card shows `...` until then.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "log_cursors.h"
#include "log_cursors_test.h"
#include "log_meas.h"
#include "ui_text.h"
#include "ui_widgets.h"

#include "log_graph_int.h"

/** @brief A card's text from its left edge: 14px, past the series' mark. */
#define CARD_L 14
/** @brief And to its right edge: 6px. */
#define CARD_R 6
/** @brief A figure's room on a card, bytes. */
#define FIG_MAX 48

/** @brief The figures between the cursors, kept for one pair of rows. */
static struct {
    bool       ok;                    /**< taken for a and b */
    int        a;                     /**< cursor A's row    */
    int        b;                     /**< cursor B's row    */
    log_meas_t m[LOG_MAX_SERIES];     /**< per series        */
} g_kept;  /**< the figures of the pair drawn last */

void lv_cards_reset(void)
{
    g_kept.ok = false;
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

/**
 * @brief Whether the plot is an XY graph, over a column that is no time.
 * @return true for one.
 */
static bool on_xy(void)
{
    return lg_on() && !lg.time;
}

/**
 * @brief The figures of every series between the cursors, taken when the
 *        pair of rows is new.
 * @return false while they wait for the finger to lift.
 */
static bool refresh(void)
{
    const int a = log_viewer_cursor_a();
    const int b = log_viewer_cursor_b();
    if (g_kept.ok && g_kept.a == a && g_kept.b == b) {
        return true;
    }
    const int rows = (a < b) ? b - a : a - b;
    if (rows > PV_ANA_ROWS
        && (s.pressing || s.press_btn >= 0 || lg.press != LG_PRESS_NONE)) {
        return false;
    }
    const log_meas_rows_t xy = { .timed = false, .use = drawn_row,
                                 .x = s.data.value[0] };
    for (int k = 0; k < LOG_MAX_SERIES; ++k) {
        (void)log_meas(&s.data, k, a, b, on_xy() ? &xy : NULL,
                       &g_kept.m[k]);
    }
    g_kept.a = a;
    g_kept.b = b;
    g_kept.ok = true;
    return true;
}

bool log_viewer_meas(int k, log_meas_t *out)
{
    if (out == NULL) {
        return false;
    }
    *out = (log_meas_t){ 0 };
    if (!lv_two_cursors() || k < 0 || k >= s.data.n_fields || !refresh()) {
        return false;
    }
    *out = g_kept.m[k];
    return true;
}

bool log_viewer_figures(void)
{
    return s.analysis && lv_two_cursors();
}

/**
 * @brief A figure with series @p k's unit, `---` for none.
 * @param out       Takes the text.
 * @param n         Bytes at @p out.
 * @param k         The series.
 * @param have      Whether there is one.
 * @param v         The figure.
 * @param decimals  Its decimals.
 */
static void figure(char *out, size_t n, int k, bool have, double v,
                   int decimals)
{
    if (!have) {
        snprintf(out, n, "---");
        return;
    }
    char num[24];
    ui_fmt(num, sizeof(num), (float)v, decimals);
    snprintf(out, n, "%s%s", num, s.data.field[k].unit);
}

void lv_value_at(char *out, size_t n, int k, int row, int decimals)
{
    const bool have = log_data_have(&s.data, k, row);
    figure(out, n, k, have, have ? (double)s.data.value[k][row] : 0.0,
           decimals);
}

/** @brief One line of a card: a word and a figure at each end. */
typedef struct {
    const char *word;       /**< the left word, "" for none    */
    char fig[FIG_MAX];      /**< its figure                    */
    const char *word_r;     /**< the right word, "" for none   */
    char fig_r[FIG_MAX];    /**< its figure, "" for none       */
    gfx_color_t col;        /**< the figures' colour           */
} card_line_t;

/**
 * @brief The width of a word and its figure.
 * @param word  The word, "" for none.
 * @param fig   The figure.
 * @return px, with the cell between them.
 */
static int pair_w(const char *word, const char *fig)
{
    const int w = gfx_text_width(LV_FONT_FINE, word, 1);
    return w + ((w > 0) ? 8 : 0) + gfx_text_width(LV_FONT_FINE, fig, 1);
}

/**
 * @brief Draw a word in the dim colour and its figure.
 * @param c     The canvas.
 * @param x     The left.
 * @param y     The top.
 * @param word  The word, "" for none.
 * @param fig   The figure.
 * @param col   Its colour.
 */
static void draw_pair(gfx_canvas_t *c, int x, int y, const char *word,
                      const char *fig, gfx_color_t col)
{
    const int w = gfx_text_width(LV_FONT_FINE, word, 1);
    if (w > 0) {
        gfx_text(c, x, y, word, LV_FONT_FINE, UI_TEXT_DIM, 1);
        x += w + 8;
    }
    gfx_text(c, x, y, fig, LV_FONT_FINE, col, 1);
}

/**
 * @brief Draw a card's line.  The right figure loses its word where both do
 *        not fit, and is left out where it still does not: no figure is cut.
 * @param c     The canvas.
 * @param card  The card.
 * @param y     The line's top.
 * @param l     The line.
 */
static void draw_line(gfx_canvas_t *c, gfx_rect_t card, int y,
                      const card_line_t *l)
{
    const int left = card.x + CARD_L;
    const int right = card.x + card.w - CARD_R;
    draw_pair(c, left, y, l->word, l->fig, l->col);
    const int used = left + pair_w(l->word, l->fig) + 8;
    const char *word = l->word_r;
    int w = pair_w(word, l->fig_r);
    if (used + w > right) {
        word = "";
        w = pair_w(word, l->fig_r);
    }
    if (l->fig_r[0] != '\0' && used + w <= right) {
        draw_pair(c, right - w, y, word, l->fig_r, l->col);
    }
}

/**
 * @brief The lines of a current or another series over time: the slope with
 *        the charge, the energy with the mean power.
 * @param k    The series.
 * @param m    Its figures.
 * @param col  The figures' colour.
 * @param l    Takes the two lines.
 */
static void time_lines(int k, const log_meas_t *m, gfx_color_t col,
                       card_line_t l[2])
{
    if (on_xy() || !log_has_time(&s.data)) {
        l[0] = (card_line_t){ .word = "", .word_r = "",
                              .col = UI_TEXT_FAINT };
        l[1] = l[0];
        snprintf(l[0].fig, FIG_MAX, "%s", TR(LOG_CARD_NO_TIME));
        snprintf(l[1].fig, FIG_MAX, "%s",
                 (m->no_charge == LOG_MEAS_NO_CURRENT)
                     ? TR(LOG_CARD_NO_SLOPE) : TR(LOG_CARD_NO_CHARGE));
        return;
    }
    char unit[LOG_UNIT_MAX + 4];
    snprintf(unit, sizeof(unit), "%s/s", s.data.field[k].unit);
    l[0] = (card_line_t){ .word = TR(LOG_CARD_SLOPE), .word_r = "",
                          .col = col };
    l[1] = (card_line_t){ .word = "", .word_r = "", .col = col };
    log_meas_text(l[0].fig, FIG_MAX, m->has_slope ? m->slope : (double)NAN,
                  unit);
    if (m->no_charge == LOG_MEAS_NO_CURRENT) {
        return;
    }
    if (m->no_charge == LOG_MEAS_OK) {
        log_meas_text(l[0].fig_r, FIG_MAX, m->mah, "mAh");
    }
    if (m->no_energy == LOG_MEAS_OK) {
        log_meas_text(l[1].fig, FIG_MAX, m->wh, "Wh");
        l[1].word_r = TR(LOG_CARD_MEAN);
        log_meas_text(l[1].fig_r, FIG_MAX, m->watt, "W");
    } else if (m->no_energy == LOG_MEAS_NO_VOLTAGE) {
        snprintf(l[1].fig, FIG_MAX, "%s", TR(LOG_CARD_NO_VOLT));
        l[1].col = UI_TEXT_FAINT;
    }
}

/**
 * @brief Draw a card's figures between the cursors, 4 lines of 8 x 16, and
 *        GAPS at the name's right end where a gap was left out of one.
 * @param c         The canvas.
 * @param card      The card.
 * @param k         The series.
 * @param decimals  The decimals of its values.
 * @param col       The figures' colour.
 */
static void draw_figures(gfx_canvas_t *c, gfx_rect_t card, int k,
                         int decimals, gfx_color_t col)
{
    card_line_t l[4] = {
        { .word = TR(LOG_CARD_MIN), .word_r = TR(LOG_CARD_MAX), .col = col },
        { .word = TR(LOG_CARD_MEAN), .word_r = TR(LOG_CARD_PP), .col = col },
    };
    const int y = card.y + 25;
    if (!refresh()) {
        /* Past PV_ANA_ROWS: when the finger lifts. */
        for (int i = 0; i < 2; ++i) {
            snprintf(l[i].fig, FIG_MAX, "...");
            snprintf(l[i].fig_r, FIG_MAX, "...");
            draw_line(c, card, y + 16 * i, &l[i]);
        }
        return;
    }
    const log_meas_t *m = &g_kept.m[k];
    figure(l[0].fig, FIG_MAX, k, m->n > 0, m->min, decimals);
    figure(l[0].fig_r, FIG_MAX, k, m->n > 0, m->max, decimals);
    figure(l[1].fig, FIG_MAX, k, m->n > 0, m->mean, decimals);
    figure(l[1].fig_r, FIG_MAX, k, m->n > 0, m->pp, decimals);
    time_lines(k, m, col, &l[2]);
    for (int i = 0; i < 4; ++i) {
        draw_line(c, card, y + 16 * i, &l[i]);
    }
    if (m->charge_gaps || m->energy_gaps) {
        const char *w = TR(LOG_CARD_GAPS);
        const int tw = gfx_text_width(LV_FONT_FINE, w, 1) + 6;
        const gfx_rect_t t = gfx_rect_make(card.x + card.w - CARD_R - tw,
                                           card.y + 4, tw, LG_TAG_H);
        gfx_fill_rect(c, t.x, t.y, t.w, t.h, UI_WARN_FILL);
        gfx_text_in(c, t, w, LV_FONT_FINE, ui_fill_ink(UI_WARN_FILL), 1,
                    GFX_ALIGN_CENTER);
    }
}

/**
 * @brief Draw a card's values: A, B and B-A in the 10 x 20 face, a line
 *        each, A and B in the look of their tags on the plot.
 * @param c         The canvas.
 * @param card      The card.
 * @param k         The series.
 * @param decimals  The decimals of its values.
 * @param col       The values' colour.
 */
static void draw_values(gfx_canvas_t *c, gfx_rect_t card, int k,
                        int decimals, gfx_color_t col)
{
    log_meas_t m;
    (void)log_meas_ends(&s.data, k, log_viewer_cursor_a(),
                        log_viewer_cursor_b(), !on_xy(), &m);
    const struct {
        const char *word;  /**< A, B or B-A              */
        bool have;         /**< whether there is a value */
        double v;          /**< the value                */
    } row[3] = {
        { "A", m.at_a, m.a },
        { "B", m.at_b, m.b },
        { TR(LOG_CARD_DIFF), m.at_a && m.at_b, m.diff },
    };
    char text[FIG_MAX];
    for (int i = 0; i < 3; ++i) {
        const int y = card.y + 24 + 22 * i;
        if (i < 2) {
            lv_cursor_box(c, gfx_rect_make(card.x + CARD_L, y + 1, LG_TAG_W,
                                           LG_TAG_H),
                          row[i].word, (i == 1) == s.cursor_b);
        } else {
            gfx_text(c, card.x + CARD_L, y, row[i].word, LV_FONT_LABEL,
                     UI_TEXT, 1);
        }
        figure(text, sizeof(text), k, row[i].have, row[i].v, decimals);
        gfx_text_in(c, gfx_rect_make(card.x + 48, y, card.w - 48 - 8, 20),
                    text, LV_FONT_LABEL, col, 1, GFX_ALIGN_RIGHT);
    }
}

void lv_draw_card(gfx_canvas_t *c, gfx_rect_t card, int k, int decimals,
                  gfx_color_t col, gfx_color_t name)
{
    /* GAPS, at most 6 cells and 6px, stands right of the name. */
    gfx_text_in(c, gfx_rect_make(card.x + CARD_L, card.y + 2,
                                 card.w - CARD_L - (s.analysis ? 64 : 8),
                                 20),
                s.data.field[k].name, LV_FONT_LABEL, name, 1,
                GFX_ALIGN_LEFT);
    if (s.analysis) {
        draw_figures(c, card, k, decimals, col);
    } else {
        draw_values(c, card, k, decimals, col);
    }
}
