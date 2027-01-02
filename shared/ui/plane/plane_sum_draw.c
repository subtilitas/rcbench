/**
 * @file
 * @brief SUMMARY of a batch drawn: the rows, left against right, and the page
 *        of one row.  See plane_sum_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_sum_int.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "servo_limrun.h"
#include "ui_theme.h"
#include "ui_wrap.h"

/** @brief The figures' text, "20.3°" or "350mA".
 *  @param run The batch's plane_run_t.  @param f The figure.  @param v It.
 *  @param buf Room.  @param n Its bytes.  @return @p buf. */
static const char *fig_text(uint8_t run, unsigned f, int v, char *buf,
                            size_t n)
{
    if (run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        (void)snprintf(buf, n, "%.1f°", (double)v / 10.0);
    } else {
        (void)snprintf(buf, n, "%d%s", v,
                       run == (uint8_t)PLANE_RUN_LIMIT_RUN ? "us"
                       : f == 0u                           ? "ms" : "mA");
    }
    return buf;
}

/** @brief A side's state in a word, and its colour.
 *  @param e The side.  @param ink Receives the colour.  @return The word. */
static const char *side_word(const plane_sum_side_t *e, gfx_color_t *ink)
{
    *ink = UI_TEXT_FAINT;
    if (e->mark == (uint8_t)PLANE_MARK_NO_SERVO) {
        return TR(PB_V_NONE);
    }
    if (e->mark == (uint8_t)PLANE_MARK_OTHER_SERVO) {
        return TR(PS_OTHER_SERVO);
    }
    if (e->mark == (uint8_t)PLANE_MARK_OLD_GOALS) {
        return TR(PS_OLD_ANGLES);
    }
    *ink = UI_WARN;
    (void)pl_state_ink(e->state, ink);
    switch ((plane_state_t)e->state) {
    case PLANE_PASSED:  return TR(PB_V_PASSED);
    case PLANE_FREE:    return TR(PB_FREE_END);
    case PLANE_BINDS:   return TR(PB_BINDS);
    case PLANE_FAILED:  return TR(PB_V_FAILED);
    case PLANE_SKIPPED: *ink = UI_TEXT_DIM; return TR(PB_V_SKIPPED);
    default:            return TR(PB_V_OPEN);
    }
}

/** @brief Whether a side's figures are of now: else they are drawn grey.
 *  @param e The side.  @return True when a side's figures are of now. */
static bool stands(const plane_sum_side_t *e)
{
    return e->mark == (uint8_t)PLANE_MARK_NONE
           && e->state != (uint8_t)PLANE_OPEN
           && e->state != (uint8_t)PLANE_SKIPPED;
}

/* ------------------------------------------------------------- the head */

void ps_draw_views(gfx_canvas_t *c)
{
    char buf[32];
    for (int i = 0; i < 2; ++i) {
        const gfx_rect_t r = pl_rect(PLANE_C_VIEW, i);
        const bool on = (i == 1) == (ps.view == (uint8_t)PS_VIEW_LIST);
        if (!gfx_rect_empty(r)) {
            if (i == 0) {
                ui_seg_trough(c, r, pl_rect(PLANE_C_VIEW, 1), true);
            }
            ui_seg(c, r, ps_label(PLANE_C_VIEW, i, buf, sizeof(buf)), on,
                   UI_ACCENT, pl_pressed(PLANE_C_VIEW, i), true, UI_FONT_BAND);
        }
    }
}

/** @brief Append to a text.  @param buf It.  @param n Its room.
 *  @param fmt As printf's. */
__attribute__((format(printf, 3, 4)))
static void more(char *buf, size_t n, const char *fmt, ...)
{
    const size_t at = strlen(buf);
    va_list ap;
    va_start(ap, fmt);
    (void)vsnprintf(buf + at, n - at, fmt, ap);
    va_end(ap);
}

/** @brief What the batch checked, and how it stands: never more than its own
 *         run.  @param s The summary.  @param buf Room.  @param n Its bytes.
 *  @return The colour. */
static gfx_color_t head_text(const plane_sum_t *s, char *buf, size_t n)
{
    char run[32];
    const bool search = s->run == (uint8_t)PLANE_RUN_LIMIT_RUN
                        && !ps_data()->writes;
    const unsigned good = s->count[search ? PLANE_FREE : PLANE_PASSED];
    const char *name = pb_label(PLANE_C_RUN, s->run, run, sizeof(run));
    if (s->total > 0u && good == s->total) {
        (void)snprintf(buf, n, search ? TR(PS_ALL_FREE) : TR(PS_ALL_OK), name,
                       good);
        return s->changed ? UI_WARN : UI_OK;
    }
    (void)snprintf(buf, n, search ? TR(PS_SOME_FREE) : TR(PS_SOME_OK), name,
                   good, (unsigned)s->total);
    static const uint8_t k_rest[] = { PLANE_FAILED, PLANE_BINDS, PLANE_OPEN,
                                      PLANE_SKIPPED };
    for (size_t i = 0u; i < sizeof(k_rest); ++i) {
        const unsigned k = s->count[k_rest[i]];
        if (k == 0u) {
            continue;
        }
        more(buf, n, ", ");
        switch ((plane_state_t)k_rest[i]) {
        case PLANE_FAILED: more(buf, n, TR(PS_N_FAILED), k); break;
        case PLANE_BINDS:  more(buf, n, TR(PS_N_BIND), k); break;
        case PLANE_OPEN:   more(buf, n, TR(PS_N_OPEN), k); break;
        default:           more(buf, n, TR(PS_N_SKIPPED), k); break;
        }
    }
    return s->count[PLANE_FAILED] > 0u ? UI_DANGER : UI_WARN;
}

/** @brief The head: what was checked, and what of.  @param c The canvas.
 *  @param s The summary. */
static void draw_head(gfx_canvas_t *c, const plane_sum_t *s)
{
    char buf[160], us[32];
    const plane_batch_data_t *d = ps_data();
    const int w = ps_live() ? 726 : UI_PANEL_W - 2 * PL_X - 8;
    const gfx_color_t ink = head_text(s, buf, sizeof(buf));
    pb_line(c, PL_X + 4, PL_Y - 4, w, buf,
            ui_text_fits(UI_FONT_BODY, buf, w, 24, 0) ? UI_FONT_BODY
                                                      : UI_FONT_BAND, ink);
    (void)snprintf(buf, sizeof(buf), TR(PS_BATCH), (unsigned)d->number);
    if (s->changed) {
        more(buf, sizeof(buf), "  %s", TR(PS_CHANGED));
    } else {
        more(buf, sizeof(buf), "  %s",
             pb_pulse_text(d->pulses, us, sizeof(us)));
    }
    if (s->run == (uint8_t)PLANE_RUN_TEST) {
        more(buf, sizeof(buf), "  %s",
             ps.then.target == (uint8_t)PLANE_ON_NODE ? TR(PS_PORT_AMPS)
                                                      : TR(PS_ABOVE));
    }
    if (s->apart > 0u) {
        char part[48];
        (void)snprintf(part, sizeof(part), TR(PS_APART), (unsigned)s->apart);
        more(buf, sizeof(buf), "  %s", part);
    }
    pb_line(c, PL_X + 4, PL_Y + 18, w, buf, UI_FONT_BAND,
            s->changed ? UI_WARN : UI_TEXT_DIM);
    ps_draw_views(c);
}

/* ------------------------------------------------------------- the rows */

/** @brief A figure's name.  @param run The batch's plane_run_t.
 *  @param f The figure.  @param side On a rudder.
 *  @return The name, static text. */
static const char *fig_name(uint8_t run, unsigned f, bool side)
{
    static const ui_text_id_t k_test[] = { TX_PS_TIME, TX_PS_HOLD,
                                           TX_PS_PEAK };
    if (run == (uint8_t)PLANE_RUN_TEST) {
        return ui_tr(k_test[f]);
    }
    return f == 0u ? (side ? TR(PL_LEFT) : TR(PL_UP))
                   : (side ? TR(PL_RIGHT) : TR(PL_DOWN));
}

/** @brief The figures' names over a column.  @param c The canvas.
 *  @param s The summary.  @param x Its left edge.  @param w Its width.
 *  @param title The column's. */
static void draw_column(gfx_canvas_t *c, const plane_sum_t *s, int x, int w,
                        const char *title)
{
    const int y = PL_Y + PS_HEAD_H;
    const int in = 22, step = (w - in) / (int)s->figs;
    pb_line(c, x + in, y - 2, w - in, title, UI_FONT_BAND, UI_TEXT);
    for (unsigned f = 0u; f < s->figs; ++f) {
        pb_line(c, x + in + (int)f * step, y + 17, step - 2,
                fig_name(s->run, f, false), UI_FONT_BAND, UI_TEXT_DIM);
    }
}

/** @brief A side of a row: its result's sign and its figures, or a word where
 *         it has none.  @param c The canvas.  @param s The summary.
 *  @param e The side.  @param x Left.  @param y Top.  @param w Width. */
static void draw_side(gfx_canvas_t *c, const plane_sum_t *s,
                      const plane_sum_side_t *e, int x, int y, int w)
{
    gfx_color_t ink = UI_TEXT;
    const char *word = side_word(e, &ink);
    const int in = 22;
    const int step = ((x == PS_DIFF_X ? PS_DIFF_W : PS_SIDE_W) - in)
                     / (int)s->figs;
    char buf[32], one[24];
    pl_state_sign(c, x + 10, y + 18, ink);
    bool any = false;
    for (unsigned f = 0u; f < s->figs; ++f) {
        any = any || e->fig[f].known;
    }
    if (!any) {
        pb_line(c, x + in, y + 8, w - in, word, UI_FONT_BAND, ink);
        return;
    }
    const gfx_color_t text = stands(e) ? UI_TEXT : UI_TEXT_FAINT;
    if (e->by_pulse && s->run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        /* Neither is up or down: the range from end to end. */
        (void)snprintf(buf, sizeof(buf), "%d-%dus", (int)e->fig[0].v,
                       (int)e->fig[1].v);
        pb_line(c, x + in, y + 8, w - in, buf, UI_FONT_BAND, text);
        return;
    }
    const bool lr = s->run != (uint8_t)PLANE_RUN_TEST
                    && plane_group(e->key) == PLANE_G_RUDDERS;
    for (unsigned f = 0u; f < s->figs; ++f) {
        const plane_fig_t *g = &e->fig[f];
        (void)snprintf(buf, sizeof(buf), "%s%s", lr ? (f == 0u ? "L " : "R ")
                                                    : "",
                       g->known ? fig_text(s->run, f, (int)g->v, one,
                                           sizeof(one)) : "-");
        /* A current that is every servo's is not this one's alone. */
        const bool all = s->run == (uint8_t)PLANE_RUN_TEST && f > 0u
                         && (e->amps == (uint8_t)PLANE_AMPS_RAIL
                             || e->amps == (uint8_t)PLANE_AMPS_BUSY);
        const int at = in + (int)f * step;
        pb_line(c, x + at, y + 8, step - 2 < w - at ? step - 2 : w - at, buf,
                UI_FONT_BAND, g->out && stands(e) ? UI_DANGER
                              : all ? UI_TEXT_FAINT : text);
    }
}

/** @brief Why a figure has no difference, in a word.
 *  @param w The row.  @param f The figure.  @return It; "" for nothing to
 *         say. */
static const char *diff_word(const plane_sum_row_t *w, unsigned f)
{
    switch ((plane_cmp_t)w->diff[f].why) {
    case PLANE_CMP_AXIS:   return TR(PS_NO_AXIS);
    case PLANE_CMP_ABOUT:  return TR(PS_NO_ABOUT);
    case PLANE_CMP_WAY:    return TR(PS_NO_WAY);
    case PLANE_CMP_SUPPLY: return TR(PS_NO_SUPPLY);
    case PLANE_CMP_REST:
        return (w->side[0].amps == (uint8_t)PLANE_AMPS_BUSY
                || w->side[1].amps == (uint8_t)PLANE_AMPS_BUSY)
                   ? TR(PS_HIGH_REST) : TR(PS_NO_REST);
    case PLANE_CMP_ALONE:
        for (int i = 0; i < 2; ++i) {
            if (w->side[i].mark == (uint8_t)PLANE_MARK_OLD_GOALS) {
                return TR(PS_OLD_ANGLES);
            }
        }
        for (int i = 0; i < 2; ++i) {
            if (w->side[i].mark == (uint8_t)PLANE_MARK_OTHER_SERVO) {
                return TR(PS_OTHER_SERVO);
            }
        }
        return "";
    default:
        return "";
    }
}

/** @brief A pair's differences; one word for all from the first that has
 *         none.  @param c The canvas.  @param s The summary.
 *  @param w The row.  @param y Top. */
static void draw_diff(gfx_canvas_t *c, const plane_sum_t *s,
                      const plane_sum_row_t *w, int y)
{
    const int in = 22, step = (PS_DIFF_W - in) / (int)s->figs;
    char buf[24];
    for (unsigned f = 0u; f < s->figs; ++f) {
        const int x = PS_DIFF_X + in + (int)f * step;
        if (w->diff[f].why == (uint8_t)PLANE_CMP_OK) {
            pb_line(c, x, y + 8, step - 2,
                    fig_text(s->run, f, (int)w->diff[f].v, buf, sizeof(buf)),
                    UI_FONT_BAND, UI_TEXT);
            continue;
        }
        const char *why = diff_word(w, f);
        if (why[0] != '\0') {
            pb_line(c, x, y + 8, UI_PANEL_W - PL_X - PS_SIGN_W - x, why,
                    UI_FONT_BAND, UI_TEXT_DIM);
            return;
        }
        pb_line(c, x, y + 8, step - 2, "-", UI_FONT_BAND, UI_TEXT_FAINT);
    }
}

/** @brief The mark under a row's name, with the side in a pair: RESTORE for a
 *         servo that holds the values of a failed run, else WITHOUT ANGLES
 *         for a run whose angle source did not answer.
 *  @param w The row.  @param buf Room.  @param n Its bytes.
 *  @return It; "" for none. */
static const char *mark_text(const plane_sum_row_t *w, char *buf, size_t n)
{
    bool owes[2] = { false, false }, none[2] = { false, false };
    for (int i = 0; i < 2; ++i) {
        const plane_key_t key = w->side[i].key;
        const plane_row_t *r = key < PLANE_KEYS ? &ps_data()->row[key] : NULL;
        owes[i] = r != NULL && (r->restore[0] != 0u || r->restore[1] != 0u);
        none[i] = r != NULL && r->no_angles;
    }
    const bool owed = owes[0] || owes[1];
    const bool *on = owed ? owes : none;
    if (!on[0] && !on[1]) {
        return "";
    }
    const char *word = owed ? TR(PS_RESTORE) : TR(PB_NO_ANGLES);
    if (w->side[1].key == PLANE_K_NONE) {
        return word;
    }
    (void)snprintf(buf, n, "%s%s%s: %s", on[0] ? TR(PL_LEFT) : "",
                   on[0] && on[1] ? "+" : "", on[1] ? TR(PL_RIGHT) : "", word);
    return buf;
}

/** @brief A row.  @param c The canvas.  @param s The summary.
 *  @param i Which. */
static void draw_row(gfx_canvas_t *c, const plane_sum_t *s, int i)
{
    const plane_sum_row_t *w = &s->row[i];
    const gfx_rect_t r = ps_row_rect(s, i);
    const bool two = w->side[1].key != PLANE_K_NONE;
    const int x = (r.x == PL_X) ? PS_LEFT_X : PS_DIFF_X;
    char name[48], cut[48], mark[48];
    const char *owed = mark_text(w, mark, sizeof(mark));
    ui_key_face(c, r, pl_pressed(PLANE_C_SUM_ROW, i) ? UI_PANEL_HI : UI_PANEL,
                UI_EDGE);
    ui_name_cut(ps_row_name(w, name, sizeof(name)), (x - r.x - 12) / 10, cut,
                sizeof(cut));
    pb_line(c, r.x + 8, r.y + (owed[0] != '\0' ? 1 : 8), x - r.x - 10, cut,
            UI_FONT_BAND, UI_TEXT);
    pb_line(c, r.x + 8, r.y + 20, x - r.x - 10, owed, UI_FONT_LABEL, UI_WARN);
    draw_side(c, s, &w->side[0], x, r.y,
              (two ? x + PS_SIDE_W : r.x + r.w - PS_SIGN_W) - x);
    gfx_text(c, r.x + r.w - PS_SIGN_IN, r.y + 8, ">", UI_FONT_BAND, UI_ACCENT,
             1);
    if (two) {
        draw_side(c, s, &w->side[1], PS_RIGHT_X, r.y, PS_SIDE_W);
        draw_diff(c, s, w, r.y);
    }
}

/** @brief What to do next, with a name in it.  @param s The summary.
 *  @param name The position that needs it first.  @param buf Room.
 *  @param n Its bytes. */
static void next_named(const plane_sum_t *s, const char *name, char *buf,
                       size_t n)
{
    switch ((plane_next_t)s->next) {
    case PLANE_NEXT_RESTORE: {
        const servo_ident_t *id = &ps_data()->row[s->next_key].ident;
        (void)snprintf(buf, n, TR(PS_NX_RESTORE), name,
                       id->family == (uint8_t)SERVO_LIMRUN_FAM_KST
                           ? TR(SVH_KST) : TR(SVH_HITEC));
        break;
    }
    case PLANE_NEXT_FAILED:
        (void)snprintf(buf, n, TR(PS_NX_FAILED), name);
        break;
    case PLANE_NEXT_OPEN:
        (void)snprintf(buf, n, TR(PS_NX_OPEN), name);
        break;
    case PLANE_NEXT_BINDS:
        (void)snprintf(buf, n, TR(PS_NX_BINDS), name);
        break;
    case PLANE_NEXT_SKIPPED:
        (void)snprintf(buf, n, TR(PS_NX_SKIPPED), name);
        break;
    default:
        (void)snprintf(buf, n, "%s", TR(PS_NX_NONE));
        break;
    }
}

/** @brief The line under the rows.  @param c The canvas.
 *  @param s The summary.  @param y Its top. */
static void draw_next(gfx_canvas_t *c, const plane_sum_t *s, int y)
{
    const int w = UI_PANEL_W - 2 * PL_X - 8;
    char name[48], buf[192];
    if (!ps_last()) {
        (void)snprintf(buf, sizeof(buf), TR(PS_NX_OLDER),
                       (unsigned)plane_ctl_plane()->batch);
        pb_line(c, PL_X + 4, y, w, buf, UI_FONT_BAND, UI_TEXT_DIM);
        return;
    }
    /* A servo that came since has its position in the plane of now. */
    const plane_pos_t *pos = plane_pos(plane_ctl_plane(), s->next_key);
    const bool since = pos != NULL && pos->servo[0] != '\0'
                       && strcmp(pos->servo,
                                 ps_data()->row[s->next_key].servo) != 0;
    (void)pl_pos_name(since ? plane_ctl_plane() : &ps.then, s->next_key, name,
                      sizeof(name));
    next_named(s, name, buf, sizeof(buf));
    pb_line(c, PL_X + 4, y, w, buf, UI_FONT_BAND,
            s->next == (uint8_t)PLANE_NEXT_RESTORE ? UI_WARN : UI_TEXT);
}

/** @brief Every row.  @param c The canvas.  @param s The summary. */
static void draw_all(gfx_canvas_t *c, const plane_sum_t *s)
{
    int lines = 0, bottom = PL_Y + PS_HEAD_H + PS_COL_H;
    draw_column(c, s, PS_LEFT_X, PS_SIDE_W, TR(PL_LEFT));
    draw_column(c, s, PS_RIGHT_X, PS_SIDE_W, TR(PL_RIGHT));
    draw_column(c, s, PS_DIFF_X, PS_DIFF_W, TR(PS_DIFF));
    for (int i = 0; i < (int)s->rows; ++i) {
        const gfx_rect_t r = ps_row_rect(s, i);
        draw_row(c, s, i);
        bottom = r.y + r.h > bottom ? r.y + r.h : bottom;
        lines = (bottom - PL_Y - PS_HEAD_H - PS_COL_H + 2) / PS_ROW_H;
    }
    draw_next(c, s, bottom + 2);
    if (ps_live() && lines <= 4) {
        /* Room for the plane with its results. */
        const gfx_rect_t box = gfx_rect_make(PL_X, bottom + 30,
                                             UI_PANEL_W - 2 * PL_X,
                                             PL_Y + PL_CH - bottom - 30);
        ui_card(c, box, UI_PANEL_SUNK);
        pl_draw_small(c, gfx_rect_make(box.x + 8, box.y + 6, box.w - 16,
                                       box.h - 12));
    }
}

/* ---------------------------------------------------------- one of them */

/** @brief Where the next line of a card goes. */
typedef struct {
    gfx_canvas_t *c;   /**< the canvas              */
    gfx_rect_t    r;   /**< the card                */
    int           y;   /**< the line's top          */
} card_t;

/** @brief A line of a card: what it is, and its figure.  None past the
 *         buttons.  @param k The card.  @param label What.  @param value It.
 *  @param ink Its colour. */
static void put(card_t *k, const char *label, const char *value,
                gfx_color_t ink)
{
    if (k->y + 20 > k->r.y + k->r.h - UI_BTN_H - 12) {
        return;
    }
    pb_line(k->c, k->r.x + 10, k->y, 148, label, UI_FONT_BAND, UI_TEXT_DIM);
    pb_line(k->c, k->r.x + 160, k->y, k->r.w - 168, value, UI_FONT_BAND, ink);
    k->y += 20;
}

/** @brief RUDDER AUTO's throws with what was asked.  @param k The card.
 *  @param e The side.  @param r Its row. */
static void put_throws(card_t *k, const plane_sum_side_t *e,
                       const plane_row_t *r)
{
    const bool side = plane_group(e->key) == PLANE_G_RUDDERS;
    char buf[64], one[24];
    for (unsigned f = 0u; f < 2u && r->throws; ++f) {
        (void)fig_text((uint8_t)PLANE_RUN_RUDDER_AUTO, f, (int)e->fig[f].v,
                       one, sizeof(one));
        if (r->goals_known) {
            (void)snprintf(buf, sizeof(buf), TR(PS_ASKED), one,
                           (double)r->goals.throw_ddeg[f] / 10.0,
                           (double)r->goals.tol_ddeg / 10.0);
        }
        put(k, fig_name((uint8_t)PLANE_RUN_RUDDER_AUTO, f, side),
            r->goals_known ? buf : one, e->fig[f].out ? UI_DANGER : UI_TEXT);
    }
    if (r->throws) {
        (void)snprintf(buf, sizeof(buf), TR(PS_D_LINE),
                       (double)(r->line_ddeg < 0 ? -r->line_ddeg
                                                 : r->line_ddeg) / 10.0);
        put(k, TR(PS_D_ABOUT), r->line_unknown ? TR(PS_D_UNKNOWN)
                               : r->line       ? buf : TR(PS_D_AXIS),
            UI_TEXT);
    }
}

/** @brief The share of the servo's travel the goals use, and the levers.
 *  @param k The card.  @param r Its row. */
static void put_linkage(card_t *k, const plane_row_t *r)
{
    char buf[64];
    int ink = (int)UI_C_TEXT;
    if (pb_used_text(r, buf, sizeof(buf), &ink)) {
        put(k, TR(LK_TITLE), buf, ui_theme_color((ui_color_id_t)ink));
    }
    for (int i = 0; i < pb_lever_text(r, i, buf, sizeof(buf)); ++i) {
        put(k, i == 0 ? TR(PB_LK_CHANGE) : "", buf, UI_TEXT);
    }
}

/** @brief The ends a run found.  @param k The card.  @param key The position.
 *  @param r Its row. */
static void put_ends(card_t *k, plane_key_t key, const plane_row_t *r)
{
    char buf[48];
    if (!r->ends) {
        return;
    }
    (void)snprintf(buf, sizeof(buf), "%uus / %uus", (unsigned)r->end_us[0],
                   (unsigned)r->end_us[1]);
    put(k, TR(PS_D_ENDS), buf, UI_TEXT);
    if (pb_unread(r, ps.then.run)) {
        put(k, TR(PS_D_VALUES), TR(PS_D_UNREAD), UI_TEXT);
    }
    if (r->bind_us[0] != 0u || r->bind_us[1] != 0u) {
        char a[12] = "-", b[12] = "-";
        if (r->bind_us[0] != 0u) {
            (void)snprintf(a, sizeof(a), "%uus", (unsigned)r->bind_us[0]);
        }
        if (r->bind_us[1] != 0u) {
            (void)snprintf(b, sizeof(b), "%uus", (unsigned)r->bind_us[1]);
        }
        (void)snprintf(buf, sizeof(buf), "%s / %s", a, b);
        put(k, TR(PS_D_BINDS), buf, UI_WARN);
    }
    if (r->way != 0u) {
        const bool side = plane_group(key) == PLANE_G_RUDDERS;
        (void)snprintf(buf, sizeof(buf), "1000us: %s",
                       r->way == 1u ? (side ? TR(PL_LEFT) : TR(PL_UP))
                                    : (side ? TR(PL_RIGHT) : TR(PL_DOWN)));
        put(k, TR(PB_L_WAY), buf, UI_TEXT);
    }
    if (r->free_ma[0] != 0u || r->free_ma[1] != 0u) {
        (void)snprintf(buf, sizeof(buf), "%umA / %umA",
                       (unsigned)r->free_ma[0], (unsigned)r->free_ma[1]);
        put(k, TR(PS_D_FREE), buf, UI_TEXT);
    }
}

/** @brief TEST's figures, each current by what it is.  @param k The card.
 *  @param e The side.  @param r Its row. */
static void put_test(card_t *k, const plane_sum_side_t *e,
                     const plane_row_t *r)
{
    static const ui_text_id_t k_name[] = { TX_PS_D_TIME, TX_PS_D_HOLD,
                                           TX_PS_D_PEAK };
    char buf[64], one[24];
    for (unsigned f = 0u; f < 3u; ++f) {
        if (!e->fig[f].known) {
            continue;
        }
        (void)fig_text((uint8_t)PLANE_RUN_TEST, f, (int)e->fig[f].v, one,
                       sizeof(one));
        if (e->amps == (uint8_t)PLANE_AMPS_PORT) {
            (void)snprintf(buf, sizeof(buf), TR(PS_D_OF_PORT), one);
        } else if (e->amps == (uint8_t)PLANE_AMPS_ABOVE) {
            (void)snprintf(buf, sizeof(buf), TR(PS_D_ABOVE), one);
        } else {
            (void)snprintf(buf, sizeof(buf), TR(PS_D_RAIL), one);
        }
        put(k, ui_tr(k_name[f]), f == 0u ? one : buf, UI_TEXT);
    }
    if (r->supply_dv != 0u) {
        (void)snprintf(buf, sizeof(buf), "%.1fV", (double)r->supply_dv / 10.0);
        put(k, TR(PS_D_SUPPLY), buf, UI_TEXT);
    }
}

/** @brief One side of a row with all of its figures.  @param c The canvas.
 *  @param s The summary.  @param i 0 left, 1 right. */
static void draw_card(gfx_canvas_t *c, const plane_sum_t *s, int i)
{
    const plane_sum_side_t *e = &s->row[ps.row].side[i];
    card_t k = { c, ps_card_rect(i), 0 };
    char buf[64], name[48], port[12];
    ui_card(c, k.r, UI_PANEL);
    const plane_row_t *r = &ps_data()->row[e->key];
    const int w = k.r.w - 20;
    gfx_color_t ink = UI_TEXT;
    const char *word = side_word(e, &ink);
    ui_name_cut(pl_pos_name(&ps.then, e->key, name, sizeof(name)), w / 12,
                buf, sizeof(buf));
    pb_line(c, k.r.x + 10, k.r.y + 6, w, buf, UI_FONT_BODY, UI_TEXT);
    pl_state_sign(c, k.r.x + 18, k.r.y + 44, ink);
    pb_line(c, k.r.x + 32, k.r.y + 32, w - 22, word, UI_FONT_BODY, ink);
    if (e->mark == (uint8_t)PLANE_MARK_NO_SERVO) {
        return;
    }
    (void)snprintf(buf, sizeof(buf), "%s  %s", r->servo,
                   pl_port_text(&ps.then, r->port, port, sizeof(port)));
    pb_line(c, k.r.x + 10, k.r.y + 58, w, buf, UI_FONT_BAND, UI_TEXT_DIM);
    k.y = k.r.y + 80;
    if (r->code != 0u) {
        k.y = pb_para(c, k.r.x + 10, k.y, w, 1,
                      pb_why_row(r, buf, sizeof(buf)), UI_TEXT);
        char check[128];
        k.y = pb_para(c, k.r.x + 10, k.y, w, 2,
                      pb_why_check_at(r->code, r->port, r->own, check,
                                      sizeof(check)), UI_TEXT_DIM) + 2;
    }
    if (r->restore[0] != 0u || r->restore[1] != 0u) {
        (void)snprintf(buf, sizeof(buf), "%u / %u", (unsigned)r->restore[0],
                       (unsigned)r->restore[1]);
        put(&k, TR(PS_D_BEFORE), buf, UI_WARN);
    }
    if (s->run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        put_throws(&k, e, r);
        put_linkage(&k, r);
    }
    if (s->run == (uint8_t)PLANE_RUN_TEST) {
        put_test(&k, e, r);
    } else {
        put_ends(&k, e->key, r);
    }
    if (r->no_angles) {
        put(&k, TR(RDY_ANGLE), TR(PB_NO_ANGLES), UI_WARN);
    }
    if (r->idle) {
        (void)snprintf(buf, sizeof(buf), TR(PS_D_REST_ALL),
                       (unsigned)r->idle_ma);
        put(&k, TR(PS_D_REST), buf,
            r->idle_ma > PLANE_SUM_REST_MA ? UI_WARN : UI_TEXT);
    }
    if (r->run[0] != '\0') {
        put(&k, TR(PS_D_RUN), r->run, UI_TEXT_DIM);
    }
    pl_button(c, PLANE_C_AGAIN, (int)e->key,
              pb_label(PLANE_C_AGAIN, (int)e->key, buf, sizeof(buf)), true,
              false);
    pl_button(c, PLANE_C_OPEN_RUN, (int)e->key, TR(PS_OPEN_RUN), true, false);
}

/** @brief The difference of a pair in words, or why there is none.
 *  @param s The summary.  @param buf Room.  @param n Its bytes. */
static void compared(const plane_sum_t *s, char *buf, size_t n)
{
    const plane_sum_row_t *w = &s->row[ps.row];
    char list[96] = "", one[24];
    uint8_t why = (uint8_t)PLANE_CMP_OK;
    for (unsigned f = 0u; f < s->figs; ++f) {
        if (w->diff[f].why == (uint8_t)PLANE_CMP_OK) {
            more(list, sizeof(list), "%s%s %s", list[0] != '\0' ? ", " : "",
                 fig_name(s->run, f,
                          plane_group(w->side[0].key) == PLANE_G_RUDDERS),
                 fig_text(s->run, f, (int)w->diff[f].v, one, sizeof(one)));
        } else if (why == (uint8_t)PLANE_CMP_OK) {
            why = w->diff[f].why;
        }
    }
    buf[0] = '\0';
    if (list[0] != '\0') {
        (void)snprintf(buf, n, TR(PS_X_OK), list);
        more(buf, n, "%s", why != (uint8_t)PLANE_CMP_OK ? ". " : "");
    }
    switch ((plane_cmp_t)why) {
    case PLANE_CMP_AXIS:   more(buf, n, "%s", TR(PS_X_AXIS)); break;
    case PLANE_CMP_ABOUT:  more(buf, n, "%s", TR(PS_X_ABOUT)); break;
    case PLANE_CMP_WAY:    more(buf, n, "%s", TR(PS_X_WAY)); break;
    case PLANE_CMP_SUPPLY: more(buf, n, "%s", TR(PS_X_SUPPLY)); break;
    case PLANE_CMP_ALONE:  more(buf, n, "%s", TR(PS_X_ALONE)); break;
    case PLANE_CMP_REST:
        more(buf, n, TR(PS_X_REST), PLANE_SUM_REST_MA);
        break;
    default:
        break;
    }
}

/** @brief One row's page.  @param c The canvas.  @param s The summary. */
static void draw_one(gfx_canvas_t *c, const plane_sum_t *s)
{
    char buf[192];
    const bool two = s->row[ps.row].side[1].key != PLANE_K_NONE;
    pb_line(c, PL_X + 4, PL_Y - 4, 700,
            ps_row_name(&s->row[ps.row], buf, sizeof(buf)), UI_FONT_BODY,
            UI_ACCENT);
    if (two) {
        compared(s, buf, sizeof(buf));
        pb_line(c, PL_X + 4, PL_Y + 18, UI_PANEL_W - 2 * PL_X - 8, buf,
                UI_FONT_BAND, UI_TEXT);
        draw_card(c, s, 1);
    }
    draw_card(c, s, 0);
    pl_button(c, PLANE_C_SUM_BACK, 0, TR(PS_SUMMARY), true, true);
}

/* ------------------------------------------------------------- the page */

/** @brief The page of a file that is not read, or not yet.
 *  @param c The canvas. */
static void draw_none(gfx_canvas_t *c)
{
    char buf[96];
    const int w = UI_PANEL_W - 2 * PL_X - 8;
    if (ps.file == (uint8_t)PB_FILE_READING) {
        pb_line(c, PL_X + 4, PL_Y, w, TR(PL_READING), UI_FONT_BODY,
                UI_TEXT_DIM);
        return;
    }
    (void)snprintf(buf, sizeof(buf), TR(PS_BATCH), (unsigned)ps.number);
    pb_line(c, PL_X + 4, PL_Y, w, buf, UI_FONT_BODY, UI_DANGER);
    pb_line(c, PL_X + 4, PL_Y + 30, w,
            ps.file == (uint8_t)PB_FILE_BAD && ps.bad.err != PLANE_FILE_OK
                ? pl_fault_line(ps.bad.err, ps.bad.line, buf, sizeof(buf))
            : ps.file == (uint8_t)PB_FILE_MISSING
                ? TR(PS_GONE) : pl_store_text((plane_st_t)ps.bad_st),
            UI_FONT_BAND, UI_TEXT);
}

/** @brief PLANE_PAGE_SUMMARY's footer: the plane and the batch, and DONE.
 *  @param c The canvas. */
static void draw_foot(gfx_canvas_t *c)
{
    char name[FM_NAME_BUF], line[48], run[32];
    ui_name_cut(plane_ctl_name(), 24, name, sizeof(name));
    (void)snprintf(line, sizeof(line), TR(PS_BATCH), (unsigned)ps.number);
    if (ps.file == (uint8_t)PB_FILE_READY) {
        (void)snprintf(line, sizeof(line), TR(PB_FOOT), (unsigned)ps.number,
                       pb_label(PLANE_C_RUN, ps_data()->run, run,
                                sizeof(run)));
    }
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), name, line, false);
    pl_button(c, PLANE_C_DONE, 0, TR(PL_DONE), true, true);
}

void ps_draw(gfx_canvas_t *c)
{
    const plane_sum_t *s = ps_sum();
    if (!ps_live()) {
        draw_foot(c);
        if (ps.file != (uint8_t)PB_FILE_READY) {
            draw_none(c);
            return;
        }
    }
    if (ps.view == (uint8_t)PS_VIEW_ONE && ps.row < s->rows) {
        draw_one(c, s);
        return;
    }
    draw_head(c, s);
    draw_all(c, s);
}
