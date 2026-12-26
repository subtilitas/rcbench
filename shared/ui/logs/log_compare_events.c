/**
 * @file log_compare_events.c
 * @brief LOGS' comparison of up to 4 files: the COMPARE panel and its
 *        choice list of files, and the touches on the panel, the chips,
 *        the plot and QUANTITY.  See log_compare_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "log_name.h"
#include "log_preset.h"
#include "log_select.h"
#include "servo_name.h"
#include "ui_text.h"

#include "log_compare_int.h"

/* ------------------------------------------------------- the choice list */

/**
 * @brief Whether @p name is a CSV file that no name of the bench's own
 *        runs describes (not PREFIXnnn, not a run of a servo's folder, not a
 *        report): a run log renamed by the operator.  Its kind is known only by its header, which
 *        load() reads.
 * @param name  The file's name.
 * @return true when the viewer opens it and it is not named as a run.
 */
static bool renamed_csv(const char *name)
{
    return log_select_lists(name) && log_name_parse(name, NULL, NULL) < 0
           && servo_run_parse(name, NULL, NULL) < 0;
}

/**
 * @brief Whether entry @p e of the folder may go in slot @p f: a file whose
 *        name belongs to the reference's kind, or a renamed CSV whose
 *        header load() checks; not a file named as another kind, not the
 *        reference, in no other slot.
 * @param e  The entry.
 * @param f  The slot.
 * @return true when it is listed.
 */
static bool listed(const log_viewer_file_t *e, int f)
{
    if (e->is_dir || strcmp(e->name, s.name) == 0) {
        return false;
    }
    if (!log_preset_name_fits(e->name, lc_family(s.preset))
        && !(lc_family(s.preset) != LOG_PRESET_NONE && renamed_csv(e->name))) {
        return false;
    }
    for (int g = 1; g < LC_FILES; ++g) {
        if (g != f && lc.slot[g].used && strcmp(lc.slot[g].name, e->name) == 0) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Read a page of the open file's folder into the list: NONE, NEWER
 *        FILES when a page stands before it, the files that may go in the
 *        slot, OLDER FILES when one follows.
 * @param dir  Which page.
 * @param key  The entry it starts from or ends before.
 */
static void read_page(log_page_dir_t dir, const char *key)
{
    log_viewer_page_t pg;
    memset(&pg, 0, sizeof(pg));
    pg.dir = dir;
    snprintf(pg.key, sizeof(pg.key), "%s", key);
    lc.n_files = 0;
    lc.n_card = 0;
    lc.ahead = 0;
    if (s.io.list != NULL && s.open_mounts == lv_mounts_now()) {
        lv_point_open();
        const int n = s.io.list(lc.files, LOG_VIEWER_MAX_FILES, &pg,
                                s.io.ctx);
        if (n > 0) {
            lc.n_card = n;
            lc.n_files = (pg.held < LOG_VIEWER_MAX_FILES) ? pg.held
                                                          : LOG_VIEWER_MAX_FILES;
            lc.ahead = pg.ahead;
        }
    }
    lc.n_pick = 0;
    lc.pick[lc.n_pick++] = (lc_pick_t){ LC_PICK_NONE, -1 };
    if (lc.ahead > 0) {
        lc.pick[lc.n_pick++] = (lc_pick_t){ LC_PICK_NEWER, -1 };
    }
    for (int i = 0; i < lc.n_files; ++i) {
        if (listed(&lc.files[i], lc.picking)) {
            lc.pick[lc.n_pick++] = (lc_pick_t){ LC_PICK_FILE, i };
        }
    }
    if (lc.ahead + lc.n_files < lc.n_card) {
        lc.pick[lc.n_pick++] = (lc_pick_t){ LC_PICK_OLDER, -1 };
    }
    lc.pick_scroll = 0;
}

/**
 * @brief Open slot @p f's choice list.
 * @param f  The slot, 1 to LC_FILES - 1.
 */
static void open_list(int f)
{
    lc.picking = f;
    lc.msg = TX_COUNT;
    read_page(LOG_PAGE_FROM, "");
}

/**
 * @brief A row of the choice list tapped.
 * @param r  The row.
 */
static void pick_row(int r)
{
    if (r < 0 || r >= lc.n_pick) {
        return;
    }
    const lc_pick_t p = lc.pick[r];
    const int f = lc.picking;
    if (p.kind == LC_PICK_NEWER && lc.n_files > 0) {
        char key[LOG_VIEWER_NAME_MAX];
        snprintf(key, sizeof(key), "%s", lc.files[0].name);
        read_page(LOG_PAGE_BEFORE, key);
        return;
    }
    if (p.kind == LC_PICK_OLDER && lc.n_files > 0) {
        char key[LOG_VIEWER_NAME_MAX];
        snprintf(key, sizeof(key), "%s", lc.files[lc.n_files - 1].name);
        read_page(LOG_PAGE_AFTER, key);
        return;
    }
    lc.picking = -1;
    if (f < 1 || f >= LC_FILES) {
        return;
    }
    if (p.kind == LC_PICK_NONE) {
        lc_slot_free(&lc.slot[f]);
    } else if (p.kind == LC_PICK_FILE
               && strcmp(lc.files[p.index].name, lc.slot[f].name) != 0) {
        (void)lc_place(f, lc.files[p.index].name, &lc.files[p.index]);
    }
    if (lc.qty < lg_k0() || lc.qty >= s.data.n_fields) {
        lc.qty = lc_first_qty();
    }
    lc_scale();
}

/* ------------------------------------------------------------ the touches */

void lc_open_panel(void)
{
    if (!lg_on()) {
        return;
    }
    if (!lc.slot[0].used || strcmp(lc.slot[0].name, s.name) != 0) {
        lc_take_reference();
    }
    lc.panel = true;
    lc.picking = -1;
    lc.msg = TX_COUNT;
    lc.press = LC_PRESS_NONE;
    if (lc.qty < lg_k0() || lc.qty >= s.data.n_fields) {
        lc.qty = lc_first_qty();
    }
    lc_scale();
}

void lc_cancel(void)
{
    lc.press = LC_PRESS_NONE;
}

bool lc_back(void)
{
    lc.press = LC_PRESS_NONE;
    if (lc.picking >= 0) {
        lc.picking = -1;
        return true;
    }
    if (lc.panel) {
        lc.panel = false;
        return true;
    }
    return false;
}

/**
 * @brief Begin a press of contact @p e on @p what.
 * @param e     The event.
 * @param what  What it is on.
 * @param at    Its chip, row or list row.
 */
static void begin(const touch_event_t *e, lc_press_t what, int at)
{
    lc.press = what;
    lc.press_at = at;
    lc.press_id = e->point.id;
    lc.press_y0 = e->point.y;
    lc.press_scroll0 = lc.pick_scroll;
    lc.dragged = false;
}

/**
 * @brief The choice list's touches: a drag scrolls it, a tap on a row
 *        picks it, a press beside it closes it and presses nothing.
 * @param e  The event.
 */
static void pick_event(const touch_event_t *e)
{
    const int x = e->point.x;
    const int y = e->point.y;
    if (e->type == TOUCH_EVENT_DOWN) {
        if (lc.press != LC_PRESS_NONE) {
            return;
        }
        if (gfx_rect_contains(lc_pick_box(), x, y)) {
            const int r = lc.pick_scroll + (y - LC_PICK_Y - 4) / UI_CHOICE_ROW_H;
            begin(e, LC_PRESS_PICK, r);
        } else {
            lc.picking = -1;
            begin(e, LC_PRESS_SHUT, -1);
        }
        return;
    }
    if (lc.press == LC_PRESS_NONE || e->point.id != lc.press_id) {
        return;
    }
    if (e->type == TOUCH_EVENT_MOVE && lc.press == LC_PRESS_PICK) {
        const int dy = y - lc.press_y0;
        if (dy > PV_PAN_SLOP || dy < -PV_PAN_SLOP) {
            lc.dragged = true;
        }
        if (lc.dragged) {
            int sc = lc.press_scroll0 - dy / UI_CHOICE_ROW_H;
            const int top = lc.n_pick - LC_PICK_ROWS;
            sc = (sc > top) ? top : sc;
            lc.pick_scroll = (sc < 0) ? 0 : sc;
        }
        return;
    }
    if (e->type == TOUCH_EVENT_UP) {
        const bool tap = lc.press == LC_PRESS_PICK && !lc.dragged
                         && touch_event_is_tap_up(e)
                         && gfx_rect_contains(LC_PICK_ROW(lc.press_at
                                                          - lc.pick_scroll),
                                              x, y);
        const int r = lc.press_at;
        lc.press = LC_PRESS_NONE;
        if (tap) {
            pick_row(r);
        }
    }
}

/**
 * @brief The panel's touches: a tap on row 2, 3 or 4 opens its choice
 *        list, a tap on DONE closes the panel.
 * @param e  The event.
 */
static void panel_event(const touch_event_t *e)
{
    if (lc.picking >= 0 || (lc.press == LC_PRESS_PICK
                            || lc.press == LC_PRESS_SHUT)) {
        pick_event(e);
        return;
    }
    const int x = e->point.x;
    const int y = e->point.y;
    if (e->type == TOUCH_EVENT_DOWN) {
        if (lc.press != LC_PRESS_NONE) {
            return;
        }
        for (int f = 1; f < lc_files(); ++f) {
            if (gfx_rect_contains(LC_ROW(f), x, y)) {
                begin(e, LC_PRESS_ROW, f);
                return;
            }
        }
        if (gfx_rect_contains(LC_DONE, x, y)) {
            begin(e, LC_PRESS_DONE, -1);
        }
        return;
    }
    if (e->type != TOUCH_EVENT_UP || lc.press == LC_PRESS_NONE
        || e->point.id != lc.press_id) {
        return;
    }
    const lc_press_t was = lc.press;
    const int at = lc.press_at;
    lc.press = LC_PRESS_NONE;
    if (!touch_event_is_tap_up(e)) {
        return;
    }
    if (was == LC_PRESS_ROW && gfx_rect_contains(LC_ROW(at), x, y)) {
        open_list(at);
    } else if (was == LC_PRESS_DONE && gfx_rect_contains(LC_DONE, x, y)) {
        lc.panel = false;
    }
}

/**
 * @brief The file whose chip is under (@p x, @p y).
 * @param x  Pixel column.
 * @param y  Pixel row.
 * @return the file, -1 for none or an empty slot's chip.
 */
static int chip_at(int x, int y)
{
    for (int f = 0; f < lc_files(); ++f) {
        if (lc.slot[f].used && gfx_rect_contains(LG_SLOT(f), x, y)) {
            return f;
        }
    }
    return -1;
}

bool lc_slot_pressed(int slot)
{
    return slot >= 0 && slot < lc_files() && lc.slot[slot].used;
}

/**
 * @brief The cursor to the reference's row nearest pixel column @p x.
 * @param x  The column.
 */
static void cursor_to(int x)
{
    const int c = (x < PV_X) ? 0 : (x >= PV_X + PV_W) ? PV_W - 1 : x - PV_X;
    const float v = lc.xlo + (lc.xhi - lc.xlo) * (float)c / (float)(PV_W - 1);
    const int row = lc_row_near(0, v);
    s.cursor = (row >= 0) ? row : s.cursor;
}

/**
 * @brief The comparison's touches: a chip switches its file off and on,
 *        the plot moves the cursor, QUANTITY steps the quantity.  BACK,
 *        < and > and MORE are the plot's.
 * @param e  The event.
 * @return true when the comparison took it.
 */
static bool graph_event(const touch_event_t *e)
{
    const int x = e->point.x;
    const int y = e->point.y;
    if (lc.press != LC_PRESS_NONE && e->point.id == lc.press_id
        && e->type != TOUCH_EVENT_DOWN) {
        if (e->type == TOUCH_EVENT_MOVE && lc.press == LC_PRESS_PLOT) {
            cursor_to(x);
        } else if (e->type == TOUCH_EVENT_UP) {
            const bool tap = touch_event_is_tap_up(e);
            const int f = chip_at(x, y);
            if (tap && lc.press == LC_PRESS_CHIP && f >= 0 && f < LC_FILES
                && f == lc.press_at) {
                lc.slot[f].off = !lc.slot[f].off;
            } else if (tap && lc.press == LC_PRESS_QTY
                       && gfx_rect_contains(LC_QTY, x, y)) {
                lc.qty = (lc.qty + 1 < s.data.n_fields) ? lc.qty + 1
                                                         : lg_k0();
                lc_scale();
            }
            lc.press = LC_PRESS_NONE;
        }
        return true;
    }
    if (e->type != TOUCH_EVENT_DOWN) {
        return false;
    }
    const int f = chip_at(x, y);
    const bool on_plot = gfx_rect_contains(PV_PANEL, x, y);
    const bool on_qty = gfx_rect_contains(LC_QTY, x, y);
    if (lc.press != LC_PRESS_NONE) {
        /* A second finger: the comparison keeps to the first. */
        return f >= 0 || on_plot || on_qty;
    }
    bool on_slot = false;
    for (int g = 0; g < lc_files(); ++g) {
        on_slot = on_slot || gfx_rect_contains(LG_SLOT(g), x, y);
    }
    if (f >= 0) {
        begin(e, LC_PRESS_CHIP, f);
    } else if (on_slot) {
        /* An empty slot's chip: no file to switch, and no series of the
         * graph's own under it. */
        return true;
    } else if (on_plot) {
        begin(e, LC_PRESS_PLOT, -1);
        cursor_to(x);
    } else if (on_qty) {
        begin(e, LC_PRESS_QTY, -1);
    } else {
        return false;
    }
    return true;
}

bool lc_event(const touch_event_t *e)
{
    if (lc.panel && lg_on()) {
        panel_event(e);
        log_viewer_invalidate();
        return true;
    }
    if (lc.press == LC_PRESS_SHUT) {
        /* The press that closed the list: its release presses nothing. */
        if (e->point.id == lc.press_id && e->type == TOUCH_EVENT_UP) {
            lc.press = LC_PRESS_NONE;
        }
        return true;
    }
    if (!lc_shown()) {
        return false;
    }
    const bool took = graph_event(e);
    if (took) {
        log_viewer_invalidate();
    }
    return took;
}

