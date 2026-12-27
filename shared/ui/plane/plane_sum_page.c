/**
 * @file
 * @brief SUMMARY of a batch: what shows, its controls and what a tap does.
 *        See plane_sum_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_sum_int.h"

#include <stdio.h>
#include <string.h>

#include "card_tree.h"
#include "log_viewer_screen.h"
#include "servo_id.h"
#include "servo_name.h"

ps_t ps;

/** @brief SUMMARY's and LIST's width at the head's right end. */
#define VIEW_W 130

bool ps_live(void)
{
    return pl_v.page == (uint8_t)PLANE_PAGE_BATCH
           && pb.b.step == (uint8_t)PLANE_STEP_END;
}

bool ps_shows(void)
{
    return pl_v.page == (uint8_t)PLANE_PAGE_SUMMARY
           || (ps_live() && ps.view != (uint8_t)PS_VIEW_LIST);
}

const plane_batch_data_t *ps_data(void)
{
    return ps_live() ? plane_ctl_batch() : plane_ctl_look();
}

bool ps_last(void)
{
    const plane_t *p = plane_ctl_plane();
    return ps_live() || (ps_data()->number == p->batch
                         && ps_data()->run == p->run);
}

const plane_sum_t *ps_sum(void)
{
    const bool have = ps_live() || ps.file == (uint8_t)PB_FILE_READY;
    plane_batch_then(ps_data(), plane_ctl_plane(), &ps.then);
    plane_sum_make(&ps.sum, have ? ps_data() : NULL, &ps.then,
                   ps_last() ? plane_ctl_plane() : NULL);
    return &ps.sum;
}

/** @brief Whether a row is a pair's.  @param w The row.
 *  @return true when a row is a pair's. */
static bool is_pair(const plane_sum_row_t *w)
{
    return w->side[1].key != PLANE_K_NONE;
}

gfx_rect_t ps_row_rect(const plane_sum_t *s, int i)
{
    /* The pairs in the plane's order, then the single ones two a line. */
    int pairs = 0, at = 0;
    for (int k = 0; k < (int)s->rows; ++k) {
        const bool two = is_pair(&s->row[k]);
        pairs += two ? 1 : 0;
        at += (k < i && two == is_pair(&s->row[i])) ? 1 : 0;
    }
    const int top = PL_Y + PS_HEAD_H + PS_COL_H;
    if (is_pair(&s->row[i])) {
        return gfx_rect_make(PL_X, top + at * PS_ROW_H, UI_PANEL_W - 2 * PL_X,
                             PS_ROW_H - 2);
    }
    const int y = top + (pairs + at / 2) * PS_ROW_H;
    const int left = PS_RIGHT_X - 6 - PL_X;
    return (at % 2 == 0)
               ? gfx_rect_make(PL_X, y, left, PS_ROW_H - 2)
               : gfx_rect_make(PL_X + left + 4, y,
                               UI_PANEL_W - 2 * PL_X - left - 4,
                               PS_ROW_H - 2);
}

gfx_rect_t ps_row_hit(const plane_sum_t *s, int i)
{
    const gfx_rect_t r = ps_row_rect(s, i);
    return gfx_rect_make(r.x, r.y - 1, r.w, PS_ROW_H);
}

gfx_rect_t ps_card_rect(int i)
{
    const int w = (UI_PANEL_W - 2 * PL_X - 8) / 2;
    return gfx_rect_make(PL_X + i * (w + 8), PL_Y + PS_HEAD_H, w,
                         PL_CH - PS_HEAD_H);
}

/** @brief The list being filled. */
typedef struct {
    plane_part_t *out;  /**< where           */
    int           n;    /**< entries in it   */
    int           max;  /**< its room        */
} list_t;

/** @brief One control more.  @param l The list.  @param id The control.
 *  @param arg Its argument.  @param r Its place. */
static void add(list_t *l, plane_ctl_id_t id, int arg, gfx_rect_t r)
{
    if (l->n < l->max) {
        l->out[l->n++] = (plane_part_t){ .id = (uint8_t)id,
                                         .arg = (int16_t)arg, .r = r };
    }
}

/** @brief The controls of one row's page: REPEAT at the END, and the run of
 *         each side.  @param l The list.  @param s The summary. */
static void one_parts(list_t *l, const plane_sum_t *s)
{
    for (int i = 0; i < 2; ++i) {
        const plane_sum_side_t *e = &s->row[ps.row].side[i];
        if (e->key == PLANE_K_NONE
            || e->mark == (uint8_t)PLANE_MARK_NO_SERVO) {
            continue;
        }
        const gfx_rect_t r = ps_card_rect(i);
        const int w = (r.w - 28) / 2, y = r.y + r.h - UI_BTN_H - 10;
        if (ps_live() && e->mark != (uint8_t)PLANE_MARK_OTHER_SERVO) {
            add(l, PLANE_C_AGAIN, (int)e->key,
                gfx_rect_make(r.x + 10, y, w, UI_BTN_H));
        }
        if (ps_data()->row[e->key].run[0] != '\0') {
            add(l, PLANE_C_OPEN_RUN, (int)e->key,
                gfx_rect_make(r.x + 18 + w, y, w, UI_BTN_H));
        }
    }
    add(l, PLANE_C_SUM_BACK, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
}

int ps_parts(plane_part_t *out, int n, int max)
{
    list_t l = { out, n, max };
    const plane_sum_t *s = ps_sum();
    if (ps_shows() && ps.view == (uint8_t)PS_VIEW_ONE && ps.row < s->rows) {
        one_parts(&l, s);
        return l.n;
    }
    for (int i = 0; ps_shows() && i < (int)s->rows; ++i) {
        add(&l, PLANE_C_SUM_ROW, i, ps_row_hit(s, i));
    }
    for (int i = 0; ps_live() && i < 2; ++i) {
        add(&l, PLANE_C_VIEW, i,
            gfx_rect_make(UI_PANEL_W - PL_X - (2 - i) * VIEW_W, PL_Y - 4,
                          VIEW_W - 4, 40));
    }
    if (!ps_live()) {
        add(&l, PLANE_C_DONE, 0, ui_footer_rect(UI_FOOTER_SETTINGS));
    }
    return l.n;
}

/** @brief The folder of a run's file: its servo's for a name like
 *         `limit run_007.csv`, the User log folder for `LIMIT007.CSV`.
 *  @param r The row.  @param buf Room.  @param n Its bytes.
 *  @return It; "" for none. */
static const char *run_folder(const plane_row_t *r, char *buf, size_t n)
{
    servo_kind_t kind;
    bool report;
    if (servo_run_parse(r->run, &kind, &report) < 0) {
        return r->run[0] != '\0' ? log_viewer_tab_dir(LOG_TAB_USER) : "";
    }
    return servo_id_folder(buf, n, r->servo) ? buf : "";
}

/** @brief A position's run in LOGS.  @param key The position. */
static void open_run(plane_key_t key)
{
    const plane_row_t *r = &ps_data()->row[key];
    char dir[CARD_RUN_DIR_MAX];
    if (pb_unsaved()) {
        ui_action_refused(TR(PB_SAVE_FIRST));
        return;
    }
    if (log_viewer_show_in(LOG_TAB_USER, run_folder(r, dir, sizeof(dir)),
                           r->run, log_viewer_mount_now()) != LOG_SHOW_OPEN) {
        ui_action_refused(TR(PS_RUN_GONE));
        return;
    }
    if (ps_live()) {
        /* Leaving PLANE ends a batch's END: this page is there again after
         * LOGS, read off the card. */
        const uint8_t row = ps.row;
        ps_open(plane_ctl_plane()->batch);
        ps.view = (uint8_t)PS_VIEW_ONE;
        ps.row = row;
    }
    ui_router_goto(SCREEN_LOGS);
    log_viewer_back_leaves();
}

bool ps_act(const plane_part_t *p)
{
    switch ((plane_ctl_id_t)p->id) {
    case PLANE_C_SUM_ROW:
        ps.view = (uint8_t)PS_VIEW_ONE;
        ps.row = (uint8_t)p->arg;
        return true;
    case PLANE_C_VIEW:
        ps.view = (uint8_t)(p->arg == 0 ? PS_VIEW_ALL : PS_VIEW_LIST);
        return true;
    case PLANE_C_SUM_BACK:
        ps.view = (uint8_t)PS_VIEW_ALL;
        return true;
    case PLANE_C_OPEN_RUN:
        open_run((plane_key_t)p->arg);
        return true;
    default:
        return false;
    }
}

const char *ps_label(plane_ctl_id_t id, int arg, char *buf, size_t n)
{
    switch (id) {
    case PLANE_C_SUMMARY:
    case PLANE_C_SUM_BACK: return TR(PS_SUMMARY);
    case PLANE_C_VIEW:     return arg == 0 ? TR(PS_SUMMARY) : TR(PS_LIST);
    case PLANE_C_OPEN_RUN: return TR(PS_OPEN_RUN);
    case PLANE_C_SUM_ROW: {
        const plane_sum_t *s = ps_sum();
        return arg < (int)s->rows ? ps_row_name(&s->row[arg], buf, n) : "";
    }
    default:               return "";
    }
}

void ps_reset(void)
{
    ps.view = (uint8_t)PS_VIEW_ALL;
}

void ps_open(unsigned number)
{
    pl_go(PLANE_PAGE_SUMMARY);
    ps_reset();
    ps.number = (uint16_t)number;
    ps.file = (uint8_t)PB_FILE_READING;
    plane_ctl_ask_look(number);
}

bool ps_back(void)
{
    if (!ps_shows() || ps.view != (uint8_t)PS_VIEW_ONE) {
        return false;
    }
    ps.view = (uint8_t)PS_VIEW_ALL;
    return true;
}

void plane_screen_looked(plane_st_t st, const plane_file_res_t *file)
{
    const bool ok = st == PLANE_ST_OK && file != NULL
                    && file->err == PLANE_FILE_OK;
    ps.bad_st = (uint8_t)st;
    memset(&ps.bad, 0, sizeof(ps.bad));
    if (file != NULL) {
        ps.bad = *file;
    }
    ps.file = (uint8_t)(ok ? PB_FILE_READY
                        : st == PLANE_ST_MISSING ? PB_FILE_MISSING
                                                 : PB_FILE_BAD);
    ++pl_v.rev;
}

const char *ps_row_name(const plane_sum_row_t *w, char *buf, size_t n)
{
    if (!is_pair(w)) {
        return pl_pos_name(&ps.then, w->side[0].key, buf, n);
    }
    return pl_pair_name(&ps.then, w->side[0].key, buf, n);
}
