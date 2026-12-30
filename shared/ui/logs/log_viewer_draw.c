/**
 * @file
 * @brief The log viewer's drawing: the browse view with its tabs, list, scroll
 *        bar and DELETE question, the import view, and the plot.
 *        log_viewer_screen.c holds the state, the card's listing and paging
 *        and the screen's interface (log_viewer_screen.h); log_viewer_int.h is
 *        what the screen's four files share.
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>
#include <string.h>

#include "files_screen.h"
#include "log_compare.h"
#include "log_graph.h"
#include "log_viewer_screen.h"
#include "log_viewer_screen_test.h"
#include "settings.h"
#include "ui_screen.h"
#include "ui_card_text.h"
#include "ui_tabs.h"
#include "ui_plot.h"
#include "ui_text.h"
#include "ui_widgets.h"
#include "ui_wrap.h"
#include "wall_clock.h"

#include "log_compare_int.h"
#include "log_graph_int.h"
#include "log_table_int.h"

/* -------------------------------------------------------------- browse --- */

void log_viewer_size_text(char *out, size_t n, uint64_t bytes)
{
    if (bytes >= 1024ull * 1024u * 1024u) {
        snprintf(out, n, "%.2fGB", (double)bytes / (1024.0 * 1024.0 * 1024.0));
    } else if (bytes >= 1024ull * 1024u) {
        snprintf(out, n, "%.1fMB", (double)bytes / (1024.0 * 1024.0));
    } else if (bytes >= 1024u) {
        snprintf(out, n, "%ukB", (unsigned)(bytes / 1024u));
    } else {
        snprintf(out, n, "%uB", (unsigned)bytes);
    }
}

void log_viewer_row_text(const log_viewer_file_t *f, log_viewer_row_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (f == NULL) {
        return;
    }
    ui_name_cut(f->name, LOG_VIEWER_NAME_CELLS, out->name, sizeof(out->name));
    /* No stamp, or one FatFs made from an unset clock (any time in 1980,
     * wall_clock.h): no date, as the panel claims no date it lacks.  Else
     * the stamp in the zone SETUP holds, as FILES INFO writes it. */
    if (wall_stamp_known(f->mtime)) {
        files_time_text(out->date, sizeof(out->date), wall_local_s(f->mtime));
    }
    if (f->is_dir) {
        snprintf(out->size, sizeof(out->size), "%s", TR(LOG_DIR));
    } else {
        log_viewer_size_text(out->size, sizeof(out->size), f->size);
    }
}

/**
 * @brief Draws the DELETE question: the box, the file's name and size, CANCEL
 *        and DELETE.
 * @param c the canvas
 */
static void render_question(gfx_canvas_t *c)
{
    const gfx_rect_t box = DQ_BOX;
    ui_panel(c, box, TR(LOG_DELETE_TITLE), UI_DANGER);

    char size[16];
    char line[LOG_VIEWER_NAME_MAX + 24];
    log_viewer_size_text(size, sizeof(size), s.doomed_size);
    snprintf(line, sizeof(line), "%s   %s", s.doomed, size);
    /* The file in the label face, the two sentences under it in the body
     * face, 32px apart. */
    gfx_text_in(c, gfx_rect_make(box.x + 24, box.y + 44, box.w - 48, 20), line,
                LV_FONT_LABEL, UI_TEXT, 1, GFX_ALIGN_LEFT);
    gfx_text(c, box.x + 24, box.y + 88, TR(LOG_DELETE_WHAT),
             LV_FONT_BODY, UI_TEXT_DIM, 1);
    gfx_text(c, box.x + 24, box.y + 120, TR(LOG_DELETE_FINAL),
             LV_FONT_BODY, UI_TEXT_DIM, 1);

    ui_button_font(c, DQ_CANCEL, TR(CANCEL), UI_PANEL_HI, s.press_btn == 0,
                   true, LV_FONT_LABEL);
    /* Neutral, its label in the danger colour: it drives no output. */
    ui_button_ink(c, DQ_DELETE, TR(LOG_DELETE), UI_PANEL_HI, UI_DANGER,
                  s.press_btn == 1, true, LV_FONT_LABEL);
}

/**
 * @brief Draw the scroll bar on BR_BAR.
 *
 * @param c        The canvas.
 * @param total    Rows of the list.
 * @param visible  Rows on screen.
 * @param scroll   The first row on screen.
 */
static void render_bar_of(gfx_canvas_t *c, int total, int visible, int scroll)
{
    const gfx_rect_t t = BR_BAR;
    int ty;
    int th;
    lv_bar_thumb_of(total, visible, scroll, &ty, &th);
    /* Accent while there is something to scroll, as the SETUP lists' bar;
     * the raised panel colour when the page shows whole. */
    const gfx_color_t col = (total > visible) ? UI_ACCENT : UI_PANEL_HI;
    ui_scroll_bar(c, t, gfx_rect_make(t.x + 4, ty + 2, t.w - 8, th - 4), col);
}

/**
 * @brief Draw the browse list's scroll bar (render_bar_of()).
 *
 * @param c  The canvas.
 */
static void render_bar(gfx_canvas_t *c)
{
    render_bar_of(c, s.n_files, BR_ROWS, s.scroll);
}

/**
 * @brief The empty list's two lines: why it is empty, and what the folder holds
 *        when it does not.
 * @param why takes the first line
 * @param n the size of @p why, bytes
 * @param hint takes the second line, a string that stays
 */
static void empty_lines(char *why, size_t n, const char **hint)
{
    if (s.listed == -1) {
        snprintf(why, n, "%s", ui_card_text(s.card, UI_CARD_AT_LOGS));
    } else if (s.tab == LOG_TAB_ROOT) {
        snprintf(why, n, "%s", TR(LOG_NO_CSV));
    } else {
        snprintf(why, n, TR(LOG_NO_CSV_IN), log_viewer_tab_dir(s.tab));
    }
    switch (s.tab) {
    case LOG_TAB_USER:
        *hint = settings_get_bool(SET_LOG_USER) ? TR(LOG_TESTS_HERE)
                                                : TR(LOG_USER_OFF);
        break;
    case LOG_TAB_BENCH:
        *hint = settings_get_bool(SET_LOG_AUTO) ? TR(LOG_RUNS_HERE)
                                                : TR(LOG_AUTO_OFF);
        break;
    case LOG_TAB_PLANES:
        *hint = TR(LOG_PLANES_HERE);
        break;
    case LOG_TAB_ROOT:
    default:
        *hint = TR(LOG_ROOT_HERE);
        break;
    }
}

/**
 * @brief Draws the browse view: the tabs, the header, the file list with its
 *        scroll bar and the footer.
 * @param c the canvas
 */
static void render_browse(gfx_canvas_t *c)
{
    /* The folder on screen after the tabs, "BENCH/LOGS" (nothing for the
     * root), and the card's name at the row's right end, "UNITEST". */
    const char *vol = lv_volume_now();
    const char *dir = log_viewer_tab_dir(s.tab);
    const char *name = (vol[0] != '\0') ? vol : TR(LOG_SD_CARD);
    const int end = lv_paged() ? BR_HEAD_END : BR_HEAD_FAR;
    const bool up = s.tab == LOG_TAB_PLANES && s.plane[0] != '\0';
    const int dir_x = up ? BR_UP.x + BR_UP.w + 12 : BR_HEAD_X;
    char cut[CARD_PLANE_DIR_MAX];
    ui_name_cut(dir, (end - dir_x) / 10 - 13, cut, sizeof(cut));
    dir = up ? cut : dir;       /* 11 cells of the card's name stay */
    const int dir_w = gfx_text_width(LV_FONT_LABEL, dir, 1);
    gfx_text(c, dir_x, BR_HEAD_TY, dir, LV_FONT_LABEL, UI_TEXT_DIM, 1);
    const int name_x = dir_x + dir_w + 16;
    gfx_text_in(c, gfx_rect_make(name_x, BR_PG_Y, end - name_x, BR_PG_H), name,
                LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_RIGHT);

    /*
     * The question replaces the list and the footer rather than sitting on
     * top of them: a footer left on screen is a RESCAN or an OPEN that looks
     * live while the only answers are CANCEL and DELETE.
     */
    if (s.doomed[0] != '\0') {
        render_question(c);
        return;
    }
    /* Not under the question: its only answers are CANCEL and DELETE. */
    logs_strip_render(c, SCREEN_LOGS);
    ui_tabs_render(&s.tabs, c);
    if (up) {
        ui_button_font(c, BR_UP, TR(LOG_UP), UI_PANEL_HI,
                       s.press_btn == LV_BTN_UP, true, LV_FONT_LABEL);
    }

    if (s.listed != 1 || s.n_files == 0) {
        const gfx_rect_t box = BR_EMPTY;
        ui_panel(c, box, TR(LOG_NO_LOGS), UI_WARN);
        char why[96];
        const char *hint = "";
        empty_lines(why, sizeof(why), &hint);
        gfx_text(c, box.x + 24, box.y + 52, why, LV_FONT_BODY, UI_TEXT, 1);
        gfx_text(c, box.x + 24, box.y + 92, hint, LV_FONT_BODY,
                 UI_TEXT_FAINT, 1);
    } else {
        /*
         * The tab names the page's place in the card when the volume holds
         * more than the page does: a file missing from a list headed FILES
         * reads as a file that is not on the card.  Pages run newest run
         * first, see log_select.h.  The buffer takes the three counts
         * written out in full, so a volume that reports a nonsense one still
         * leaves a terminated title.
         */
        char title[64];
        log_viewer_browse_title(title, sizeof(title));
        ui_panel(c, BR_LIST, title, UI_ACCENT);
        render_bar(c);
        int y = BR_LIST.y + 30;
        for (int r = 0; r < BR_ROWS; ++r) {
            int i = s.scroll + r;
            if (i >= s.n_files) {
                break;
            }
            gfx_rect_t row = gfx_rect_make(BR_ROW_X, y, BR_ROW_W,
                                           BR_ROW_H - 4);
            bool on = (i == s.sel);
            ui_key_face(c, row, on ? UI_PANEL_HI : UI_PANEL_SUNK, UI_EDGE);
            if (on) {
                const gfx_rect_t m = ui_key_mark(row);
                gfx_fill_rect(c, m.x, m.y, m.w, m.h, UI_ACCENT);
            }
            /* The name, the date in a column of its own and the size
             * right-aligned at the row's end (log_viewer_row_text()). */
            log_viewer_row_t t;
            log_viewer_row_text(&s.files[i], &t);
            gfx_text(c, row.x + BR_NAME_IN, row.y + (row.h - 20) / 2, t.name,
                     LV_FONT_LABEL, on ? UI_TEXT : UI_TEXT_DIM, 1);
            if (t.date[0] != '\0') {
                gfx_text_in(c, gfx_rect_make(row.x + BR_DATE_IN, row.y,
                                             BR_DATE_W, row.h),
                            t.date, LV_FONT_LABEL, UI_TEXT_FAINT, 1,
                            GFX_ALIGN_LEFT);
            }
            gfx_text_in(c, gfx_rect_make(row.x + BR_SIZE_IN, row.y,
                                         BR_SIZE_W, row.h),
                        t.size, LV_FONT_LABEL, UI_TEXT_FAINT, 1,
                        GFX_ALIGN_RIGHT);
            y += BR_ROW_H;
        }
    }

    if (lv_paged()) {
        ui_button_font(c, BR_PREV, TR(LOG_PREV), UI_PANEL_HI, s.press_btn == 4,
                       lv_can_prev(), LV_FONT_LABEL);
        ui_button_font(c, BR_NEXT, TR(LOG_NEXT), UI_PANEL_HI, s.press_btn == 5,
                       lv_can_next(), LV_FONT_LABEL);
    }
    /* 6px each side of the label: a longer one takes the 8 x 16 face. */
    ui_button_font(c, BR_RESCAN, TR(LOG_RESCAN), UI_PANEL_HI,
                   s.press_btn == 0, true,
                   ui_button_face(TR(LOG_RESCAN), BR_PG_W, BR_FOOT_H, 6,
                                  LV_FONT_LABEL, &gfx_font_8x16));
    /* WI-FI: the card's files to a browser, over the panel's Wi-Fi.  The
     * screen there says when Wi-Fi may not start. */
    ui_button_font(c, BR_WIFI, TR(LOG_WIFI), UI_PANEL_HI, s.press_btn == 3,
                   true, LV_FONT_LABEL);
    /* The write gate as DELETE is drawn: tick() repaints only when it
     * changes after this. */
    s.gate_shut = lv_delete_shut(NULL);
    int msg_end = BR_OPEN.x;
    if (s.n_files > 0) {
        ui_button_font(c, BR_OPEN, TR(LOG_OPEN), UI_PANEL_HI,
                       s.press_btn == 1, s.sel >= 0, LV_FONT_LABEL);
        if (s.io.remove != NULL) {
            ui_button_ink(c, BR_DELETE, TR(LOG_DELETE), UI_PANEL_HI,
                          UI_DANGER, s.press_btn == 2, lv_can_delete(),
                          LV_FONT_LABEL);
            msg_end = BR_DELETE.x;
        }
    }
    char msg[LV_MSG_MAX];
    const char *message = lv_message(msg, sizeof(msg));
    if (message[0] != '\0') {
        /* In the gap between the buttons, on two BR_MSG_LH px lines of the
         * 48px row when one is too short.  A message longer than two lines
         * is one line clipped there: a long name runs out of room rather
         * than over DELETE. */
        const gfx_color_t col = s.message_ok ? UI_TEXT_DIM : UI_DANGER;
        const gfx_rect_t two = gfx_rect_make(BR_MSG_X, BR_FOOT_Y,
                                             msg_end - 8 - BR_MSG_X, BR_MSG_LH);
        const int n = ui_text_wrap(NULL, two, BR_MSG_LH, message,
                                   LV_FONT_BODY, col);
        if (n == 2) {
            (void)ui_text_wrap(c, two, BR_MSG_LH, message, LV_FONT_BODY,
                               col);
        } else {
            gfx_text_in(c, gfx_rect_make(BR_MSG_X, BR_FOOT_Y,
                                         msg_end - 8 - BR_MSG_X, BR_FOOT_H),
                        message, LV_FONT_BODY, col, 1, GFX_ALIGN_LEFT);
        }
    }
    /* The footer: LOGS, and SETTINGS, the opener to SETUP > SD CARD. */
    ui_footer_name(c, ui_footer_rect(UI_FOOTER_NAME), "LOGS", NULL, false);
    ui_footer_settings(c, s.press_btn == LV_BTN_SETTINGS, true);
}

/* -------------------------------------------------------------- import --- */

/**
 * @brief Returns the label of a number convention: an example of its format,
 *        or AUTO.
 * @param v the convention
 * @return the label, the same in every language
 */
static const char *conv_label(log_conv_t v)
{
    switch (v) {
    case LOG_CONV_DE: return "1.234,5";
    case LOG_CONV_EN: return "1,234.5";
    default:          return "AUTO";
    }
}

/**
 * @brief Draws the import view: what was detected, the column list and the
 *        footer's buttons.
 * @param c the canvas
 */
static void render_import(gfx_canvas_t *c)
{
    gfx_text_in(c, gfx_rect_make(LV_L + 4, 0, LV_W - 8, IM_TOP - 4), s.name,
                LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);

    if (!s.have_analysis) {
        const gfx_rect_t box = IM_FAIL;
        char msg[LV_MSG_MAX];
        const char *why = lv_message(msg, sizeof(msg));
        ui_panel(c, box, TR(LOG_CANNOT_READ), UI_DANGER);
        gfx_text(c, box.x + 24, box.y + 52,
                 why[0] ? why : TR(LOG_UNREADABLE), LV_FONT_BODY,
                 UI_TEXT, 1);
        gfx_text(c, box.x + 24, box.y + 92,
                 TR(LOG_TRY_ANOTHER),
                 LV_FONT_BODY, UI_TEXT_FAINT, 1);
    } else {
        ui_panel(c, IM_LEFT, TR(LOG_DETECTED), UI_ACCENT);

        /* Rows IM_KEY_LH px apart, so that under the evidence the warnings
         * take up to four lines of 36 cells above the hints. */
        char line[64];
        int y = IM_LEFT.y + 34;
        const int lh = IM_KEY_LH;

        struct {
            const char *key;
            char value[48];
            gfx_color_t color;
        } rows[6];
        int n = 0;

        /* cppcheck-suppress legacyUninitvar
         * snprintf writes rows[n].value, it does not read it; the array is
         * filled here and every field set before it is drawn. */
        snprintf(rows[n].value, sizeof(rows[n].value), "%s",
                 lv_delim_text(s.an.delimiter));
        rows[n].key = TR(LOG_KEY_SEPARATOR);
        rows[n].color = UI_TEXT;
        n++;

        const char *flag = s.an.convention_forced ? TR(LOG_SET)
                           : (s.an.convention_confident ? "" : "(?)");
        snprintf(rows[n].value, sizeof(rows[n].value), "%s%s%s",
                 (s.an.convention == LOG_CONV_DE) ? TR(LOG_GERMAN)
                                                  : TR(LOG_ENGLISH),
                 (flag[0] != '\0') ? " " : "", flag);
        rows[n].key = TR(LOG_KEY_NUMBERS);
        rows[n].color = (s.an.convention_forced || s.an.convention_confident)
                            ? UI_TEXT
                            : UI_WARN;
        n++;

        snprintf(rows[n].value, sizeof(rows[n].value), "%d%s%s",
                 s.an.row_count, s.an.truncated ? " " : "",
                 s.an.truncated ? TR(LOG_CAPPED) : "");
        rows[n].key = TR(LOG_KEY_ROWS);
        rows[n].color = (s.an.truncated || s.an.cut_row) ? UI_WARN : UI_TEXT;
        n++;

        snprintf(rows[n].value, sizeof(rows[n].value), "%d", s.an.n_columns);
        rows[n].key = TR(LOG_KEY_COLUMNS);
        rows[n].color = UI_TEXT;
        n++;

        if (s.an.time_index >= 0) {
            snprintf(rows[n].value, sizeof(rows[n].value), "%s %s",
                     s.an.columns[s.an.time_index].name, s.an.time_unit);
        } else {
            snprintf(rows[n].value, sizeof(rows[n].value), "%s",
                     TR(LOG_ROW_INDEX));
        }
        rows[n].key = TR(LOG_KEY_TIME);
        rows[n].color = (s.an.time_index >= 0) ? UI_TEXT : UI_WARN;
        n++;

        snprintf(rows[n].value, sizeof(rows[n].value), "%d%s%s",
                 s.an.ragged_rows, (s.an.long_rows > 0) ? " " : "",
                 (s.an.long_rows > 0) ? TR(LOG_PLUS_LONG) : "");
        rows[n].key = TR(LOG_KEY_RAGGED);
        rows[n].color = (s.an.ragged_rows > 0 || s.an.long_rows > 0) ? UI_DANGER
                                                                     : UI_TEXT;
        n++;

        /* The key at the left, its value right-aligned in 20 cells. */
        for (int i = 0; i < n; ++i) {
            gfx_text(c, IM_LEFT.x + 16, y, rows[i].key, LV_FONT_LABEL,
                     UI_TEXT_FAINT, 1);
            gfx_rect_t box = gfx_rect_make(IM_LEFT.x + IM_LEFT.w - 16 - 200,
                                           y, 200, 20);
            gfx_text_in(c, box, rows[i].value, LV_FONT_LABEL, rows[i].color, 1,
                        GFX_ALIGN_RIGHT);
            y += lh;
        }

        ui_rule(c, IM_LEFT.x + 16, y + 2, IM_LEFT.w - 32, UI_EDGE);
        y += 12;

        /* The evidence behind the detection. */
        snprintf(line, sizeof(line), TR(LOG_EVIDENCE),
                 s.an.votes.de, s.an.votes.en, s.an.votes.ambiguous);
        gfx_text(c, IM_LEFT.x + 16, y, line, LV_FONT_LABEL, UI_TEXT_FAINT, 1);
        y += IM_KEY_LH;

        /* A warning breaks onto a second line of 36 cells, IM_WARN_LH px
         * lower. */
        const gfx_rect_t warn = gfx_rect_make(IM_LEFT.x + 16, y,
                                              IM_LEFT.w - 32, IM_WARN_LH);
        int lines = 0;
        if (s.an.convention_conflict) {
            lines = ui_text_wrap(c, warn, IM_WARN_LH, TR(LOG_MIXED),
                                 LV_FONT_LABEL, UI_DANGER);
        } else if (s.an.long_rows > 0) {
            /* Those rows lost every cell after the overflow, and a lost cell
             * looks exactly like a blank one further down. */
            snprintf(line, sizeof(line), TR(LOG_TOO_LONG),
                     s.an.long_rows);
            lines = ui_text_wrap(c, warn, IM_WARN_LH, line, LV_FONT_LABEL,
                                 UI_DANGER);
        } else if (s.an.ragged_rows > 0) {
            lines = ui_text_wrap(c, warn, IM_WARN_LH, TR(LOG_ROWS_DIFFER),
                                 LV_FONT_LABEL, UI_DANGER);
        } else if (!s.an.convention_confident) {
            lines = ui_text_wrap(c, warn, IM_WARN_LH, TR(LOG_UNSETTLED),
                                 LV_FONT_LABEL, UI_WARN);
        }
        if (s.an.cut_row) {
            /* Independent of the lines above: the row left out has no other
             * place on screen.  It follows them when they are shown. */
            gfx_rect_t cut = warn;
            cut.y = (int16_t)(warn.y + IM_WARN_LH * lines);
            (void)ui_text_wrap(c, cut, IM_WARN_LH, TR(LOG_LAST_CUT),
                               LV_FONT_LABEL, UI_WARN);
        }

        /* The override controls for the two detections above. */
        int hy = IM_LEFT.y + IM_LEFT.h - 8 - 2 * IM_WARN_LH;
        ui_rule(c, IM_LEFT.x + 16, hy - 6, IM_LEFT.w - 32, UI_EDGE);
        gfx_text(c, IM_LEFT.x + 16, hy, TR(LOG_HINT_NUM),
                 LV_FONT_LABEL, UI_TEXT_FAINT, 1);
        gfx_text(c, IM_LEFT.x + 16, hy + IM_WARN_LH, TR(LOG_HINT_SEP),
                 LV_FONT_LABEL, UI_TEXT_FAINT, 1);

        /* --- columns -------------------------------------------------- */
        char title[40];
        snprintf(title, sizeof(title), TR(LOG_PLOT_N), s.n_picked,
                 LOG_MAX_SERIES);
        ui_panel(c, IM_RIGHT, title, UI_ACCENT);

        int ry = IM_RIGHT.y + 30;
        for (int r = 0; r < IM_ROWS; ++r) {
            int i = s.col_scroll + r;
            if (i >= s.an.n_columns) {
                break;
            }
            const log_column_t *col = &s.an.columns[i];
            int slot = -1;
            for (int k = 0; k < s.n_picked; ++k) {
                if (s.picked[k] == i) {
                    slot = k;
                }
            }
            bool is_time = (i == s.an.time_index);

            gfx_rect_t row = gfx_rect_make(IM_RIGHT.x + 8, ry, IM_RIGHT.w - 16,
                                           IM_ROW_H - 4);
            ui_key_face(c, row, (slot >= 0) ? UI_PANEL_HI : UI_PANEL_SUNK,
                        UI_EDGE);
            gfx_color_t mark = is_time      ? UI_TEAL
                               : (slot >= 0) ? lv_pick_col(slot)
                               : col->numeric ? UI_EDGE_HI
                                              : UI_PANEL;
            const gfx_rect_t bar = ui_key_mark(row);
            gfx_fill_rect(c, bar.x, bar.y, bar.w, bar.h, mark);

            /* The name in 20 cells from 16px in, the first value in 12
             * cells to x 344, and 12px short of the row's end the range, a
             * data figure, in the 140px box of LOG_RANGE_CELLS glyphs of
             * 8 x 16, or TIME or TEXT in 22 cells of 10 x 20. */
            gfx_color_t text = col->numeric ? UI_TEXT : UI_TEXT_FAINT;
            gfx_text_in(c, gfx_rect_make(row.x + 16, row.y, 200, row.h),
                        col->name, LV_FONT_LABEL, text, 1, GFX_ALIGN_LEFT);

            /* The file's own first value, next to what was made of it: the
             * cheapest way to see a mis-read before plotting it. */
            gfx_rect_t sb = gfx_rect_make(row.x + 224, row.y, 120, row.h);
            gfx_text_in(c, sb, col->sample[0], LV_FONT_LABEL, UI_TEXT_DIM, 1,
                        GFX_ALIGN_RIGHT);

            char right[40];
            if (is_time) {
                snprintf(right, sizeof(right), "%s", TR(LOG_TIME));
            } else if (!col->numeric) {
                snprintf(right, sizeof(right), "%s", TR(LOG_TEXT));
            } else {
                log_viewer_range_text(right, sizeof(right), col->min,
                                      col->max, col->unit);
            }
            const bool range = !is_time && col->numeric;
            const int rw = range ? 140 : row.w - 364;
            gfx_rect_t rb = gfx_rect_make(row.x + row.w - 12 - rw, row.y, rw,
                                          row.h);
            gfx_text_in(c, rb, right, range ? LV_FONT_FINE : LV_FONT_LABEL,
                        is_time ? UI_TEAL : UI_TEXT_FAINT, 1, GFX_ALIGN_RIGHT);
            ry += IM_ROW_H;
        }
    }

    /* --- controls ------------------------------------------------------ */
    char btn[40];
    snprintf(btn, sizeof(btn), TR(LOG_BTN_SEP),
             (s.delim_index < 0) ? "AUTO"
                                 : lv_delim_text(log_csv_delimiters[s.delim_index]));
    ui_button_font(c, IM_BTN(0), btn, UI_PANEL_HI, s.press_btn == 0, true,
                   LV_FONT_LABEL);

    snprintf(btn, sizeof(btn), TR(LOG_BTN_NUM), conv_label(s.conv));
    ui_button_font(c, IM_BTN(1), btn, UI_PANEL_HI, s.press_btn == 1, true,
                   LV_FONT_LABEL);

    ui_button_font(c, IM_BTN(2), TR(LOG_BACK), UI_PANEL_HI, s.press_btn == 2,
                   true, LV_FONT_LABEL);

    ui_button_font(c, IM_BTN(3), TR(LOG_PLOT), UI_PANEL_HI, s.press_btn == 3,
                   s.have_analysis && s.n_picked > 0, LV_FONT_LABEL);
}

/* ---------------------------------------------------------------- plot --- */

/** @brief Draw the plot's grid into a band (log_graph_int.h). */
void lv_grid_band(gfx_canvas_t *band, int band_y0, int rows)
{
    for (int i = 1; i < PV_DIV_X; ++i) {
        int x = (PV_W * i) / PV_DIV_X;
        gfx_vline(band, x, 0, rows, UI_GRID);
    }
    for (int i = 0; i <= PV_DIV_Y; ++i) {
        int y = PV_Y + (PV_H * i) / PV_DIV_Y;
        if (y >= band_y0 && y < band_y0 + rows) {
            gfx_hline(band, 0, y - band_y0, PV_W,
                      (i == 0 || i == PV_DIV_Y) ? UI_GRID_STRONG : UI_GRID);
        }
    }
}

/**
 * @brief Draws series @p k's trace into the band of @p rows rows that starts
 *        at row @p band_y0.
 * @param band the band's own canvas
 * @param k the series, from 0
 * @param band_y0 the body line of the band's first row
 * @param rows the band's height, px
 */
static void draw_trace_band(gfx_canvas_t *band, int k, int band_y0, int rows)
{
    gfx_color_t col = lv_series_col(k);
    lv_trace_band(band, k, band_y0, rows, UI_PLOT_LINE_W, col);
}

/**
 * @brief Returns the pixel column of the cursor.
 * @return the column, -1 with no file or a cursor outside the window
 */
static int cursor_x(void)
{
    if (!s.have_data || s.win_n <= 1 || s.cursor < s.win0 ||
        s.cursor >= s.win0 + s.win_n) {
        return -1;
    }
    return PV_X + (int)(((long)(s.cursor - s.win0) * (PV_W - 1)) /
                        (s.win_n - 1));
}

void log_viewer_summary(char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return;
    }
    out[0] = '\0';
    if (!s.have_data || lg_summary(out, n)) {
        return;
    }
    if (s.data.time_name[0] != '\0') {
        snprintf(out, n, TR(LOG_SUMMARY), s.name, s.data.count,
                 s.data.duration_s, s.data.rate_hz);
    } else {
        /* No time column: a duration and a rate would come from the row
         * index. */
        snprintf(out, n, TR(LOG_SUMMARY_ROWS), s.name, s.data.count);
    }
}

/**
 * @brief Draws the time plot between the summary and the footer: the
 *        series' chips, the traces in bands, the cursor and the time axis.
 * @param c the canvas
 */
static void render_rows(gfx_canvas_t *c)
{
    char line[160];

    /* --- legend, doubling as the cursor readout ------------------------ */
    int ci = (s.cursor >= 0 && s.cursor < s.data.count) ? s.cursor : 0;
    for (int k = 0; k < s.data.n_fields; ++k) {
        gfx_rect_t chip = gfx_rect_make(CHIP_X + k * (CHIP_W + CHIP_GAP), CHIP_Y,
                                        CHIP_W, s.chip_h);
        gfx_color_t col = lv_series_col(k);
        ui_well(c, chip, UI_PANEL);
        lv_series_mark(c, gfx_rect_make(chip.x, chip.y + UI_CHAMFER_SM, chip.w,
                                        chip.h - UI_CHAMFER_SM), k, col);
        if (lv_two_cursors()) {
            lv_draw_card(c, chip, k, 2, col, UI_TEXT);
            continue;
        }
        /* The name over the range at the left, the value at the cursor
         * right-aligned on the lower line: two lines of 20px. */
        gfx_text_in(c, gfx_rect_make(chip.x + 12, chip.y + 2, chip.w - 20, 20),
                    s.data.field[k].name, LV_FONT_LABEL, UI_TEXT, 1,
                    GFX_ALIGN_LEFT);

        lv_value_at(line, sizeof(line), k, ci, 2);
        gfx_rect_t box = gfx_rect_make(chip.x + 12, chip.y + 22, chip.w - 20, 20);
        gfx_text_in(c, box, line, LV_FONT_LABEL, col, 1, GFX_ALIGN_RIGHT);

        char lo[10];
        char hi[10];
        ui_fmt(lo, sizeof(lo), lv_plot.lo[k], 0);
        ui_fmt(hi, sizeof(hi), lv_plot.hi[k], 0);
        snprintf(line, sizeof(line), "%s-%s", lo, hi);
        gfx_text(c, chip.x + 12, chip.y + 24, line, LV_FONT_FINE,
                 UI_TEXT_FAINT, 1);
    }

    /* --- plot ----------------------------------------------------------- */
    ui_panel(c, PV_PANEL, NULL, UI_ACCENT);

    gfx_canvas_t band;
    for (int by = 0; by < PV_H; by += PV_BAND) {
        int rows = PV_H - by;
        if (rows > PV_BAND) {
            rows = PV_BAND;
        }
        gfx_canvas_init(&band, lv_plot.band, PV_W, rows, PV_W);
        gfx_clear(&band, UI_PANEL_SUNK);
        lv_grid_band(&band, PV_Y + by, rows);
        /* The measured positions last, on top of their commands. */
        for (int i = 0; i < 2 * s.data.n_fields; ++i) {
            const int k = i % s.data.n_fields;
            if (lv_series_measured(k) == (i >= s.data.n_fields)) {
                draw_trace_band(&band, k, PV_Y + by, rows);
            }
        }
        gfx_blit(c, PV_X, PV_Y + by, lv_plot.band, PV_W, rows, PV_W);
    }

    int cx = cursor_x();
    if (cx >= 0) {
        gfx_vline(c, cx, PV_Y, PV_H, LV_CURSOR_COL);
        for (int k = 0; k < s.data.n_fields; ++k) {
            int x = cx - PV_X;
            if (lv_plot.span[k][x][0] == PV_EMPTY
                || !log_data_have(&s.data, k, s.cursor)) {
                continue;
            }
            int y = (lv_plot.span[k][x][0] + lv_plot.span[k][x][1]) / 2;
            gfx_fill_circle(c, cx, y, 3, lv_series_col(k));
        }
    }
    lv_draw_cursor_pair(c, PV_H);

    /* --- time axis ------------------------------------------------------ */
    /* --- position of a zoomed view ------------------------------------ */
    if (s.win_n > 0 && s.win_n < s.data.count) {
        gfx_fill_rect(c, PV_X, PV_POS_Y, PV_W, PV_POS_H, UI_PANEL_SUNK);
        int bx = PV_X + (int)(((long)s.win0 * PV_W) / s.data.count);
        int bw = (int)(((long)s.win_n * PV_W) / s.data.count);
        if (bw < 6) {
            bw = 6;
        }
        if (bx + bw > PV_X + PV_W) {
            bx = PV_X + PV_W - bw;
        }
        gfx_fill_rect(c, bx, PV_POS_Y, bw, PV_POS_H, UI_ACCENT);
    }

    for (int i = 0; i <= PV_DIV_X; ++i) {
        int idx = s.win0 + (s.win_n - 1) * i / PV_DIV_X;
        char t[16];
        ui_fmt(t, sizeof(t), s.data.time[idx], 2);
        int x = PV_X + (PV_W - 1) * i / PV_DIV_X;
        int w = gfx_text_width(LV_FONT_FINE, t, 1);
        int tx = x - w / 2;
        if (tx < PV_X) {
            tx = PV_X;
        }
        if (tx + w > PV_X + PV_W) {
            tx = PV_X + PV_W - w;
        }
        if (lv_label_fits(tx, w)) {
            gfx_text(c, tx, PV_LABEL_Y, t, LV_FONT_FINE, UI_TEXT_FAINT, 1);
        }
    }
}

/**
 * @brief Draws a footer key of two lines: its name in 10 x 20 and under it in
 *        8 x 16 what a tap does, or on a grey key why it takes none.
 * @param c     the canvas
 * @param b     the PV_B_ button
 * @param name  its name
 * @param what  the second line
 * @param on    it is chosen: a bar at its foot
 */
static void render_key2(gfx_canvas_t *c, int b, ui_text_id_t name,
                        ui_text_id_t what, bool on)
{
    const gfx_rect_t r = lv_button_rect(b);
    const bool en = lv_button_enabled(b);
    const gfx_color_t ink = (en && !ui_buttons_resting()) ? UI_TEXT
                                                          : UI_TEXT_OFF;
    ui_button_font(c, r, NULL, UI_PANEL_HI, s.press_btn == b && !s.more_open,
                   en, LV_FONT_LABEL);
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 6, r.w, 20), ui_tr(name),
                LV_FONT_LABEL, ink, 1, GFX_ALIGN_CENTER);
    gfx_text_in(c, gfx_rect_make(r.x, r.y + 27, r.w, 16), ui_tr(what),
                LV_FONT_FINE, en ? UI_TEXT_DIM : UI_TEXT_OFF, 1,
                GFX_ALIGN_CENTER);
    if (on) {
        gfx_fill_rect(c, r.x + 12, r.y + r.h - 7, r.w - 24, 3, UI_ACCENT);
    }
}

/**
 * @brief Draws CURSOR and ANALYSIS.
 * @param c the canvas
 */
static void render_cursor_keys(gfx_canvas_t *c)
{
    const bool two = lv_two_cursors();
    /* Why there is no second cursor, or what the key does. */
    const ui_text_id_t none = lt_shown()           ? TX_LOG_CUR_GRAPH
                              : lc_shown()         ? TX_LOG_CUR_ONE_FILE
                              : !lv_cursor_room()  ? TX_LOG_CUR_ONE_ROW
                                                   : (ui_text_id_t)0;
    render_key2(c, PV_B_AB, TX_LOG_KEY_CURSOR,
                (none != (ui_text_id_t)0) ? none
                : two                     ? TX_LOG_CUR_REMOVE
                                          : TX_LOG_CUR_SET, false);
    render_key2(c, PV_B_ANA, TX_LOG_KEY_ANALYSIS,
                lt_shown()    ? TX_LOG_CUR_GRAPH
                : !two        ? TX_LOG_ANA_NEEDS
                : s.analysis  ? TX_LOG_ANA_HIDE
                              : TX_LOG_ANA_SHOW,
                s.analysis && two && !lt_shown());
}

/**
 * @brief Draws the plot view: the summary, GRAPH | TABLE, the time plot
 *        (render_rows()), a file's graph (lg_render()), a comparison
 *        (lc_render()) or the table (lt_render()), the
 *        footer and MORE's list while it is open; the COMPARE panel in
 *        place of the footer while it is open.
 * @param c the canvas
 */
static void render_plot(gfx_canvas_t *c)
{
    char line[160];

    if (!s.have_data) {
        const gfx_rect_t box = PV_NONE;
        char msg[LV_MSG_MAX];
        const char *why = lv_message(msg, sizeof(msg));
        ui_panel(c, box, TR(LOG_NOTHING_LOADED), UI_WARN);
        gfx_text(c, box.x + 24, box.y + 52,
                 why[0] ? why : TR(LOG_PICK_FIRST),
                 LV_FONT_BODY, UI_TEXT, 1);
        return;
    }

    log_viewer_summary(line, sizeof(line));
    gfx_text_in(c, gfx_rect_make(LV_L + 4, PV_SUM_Y,
                                 lt_tabs_on() ? LT_SUM_W : LV_W - 8, 20),
                line, LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_LEFT);
    lt_render_tabs(c);
    lv_layout();
    lv_readout_prepare();
    if (lt_shown()) {
        lt_render(c);
    } else if (lc_shown()) {
        lc_render(c);
    } else if (lg_on()) {
        lg_render(c);
    } else {
        render_rows(c);
    }
    if (log_compare_panel_open()) {
        /* The panel stands over the plot and the footer's keys. */
        lc_render_panel(c);
        return;
    }
    lv_draw_readout(c);

    /* --- footer --------------------------------------------------------- */
    /* With MORE's list open, press_btn 0 is its row, not BACK. */
    ui_button_font(c, PV_BACK, TR(LOG_BACK), UI_PANEL_HI,
                   s.press_btn == PV_B_BACK && !s.more_open, true,
                   LV_FONT_LABEL);
    static const struct {
        int btn;              /* the PV_B_ button */
        ui_text_id_t label;   /* its label, 0 for the glyph */
        const char *glyph;    /* < > - + */
    } keys[5] = {
        { PV_B_PREV, (ui_text_id_t)0, "<" },
        { PV_B_NEXT, (ui_text_id_t)0, ">" },
        { PV_B_OUT, (ui_text_id_t)0, "-" },
        { PV_B_IN, (ui_text_id_t)0, "+" },
        { PV_B_FIT, TX_LOG_KEY_FIT, NULL },
    };
    for (int i = 0; i < 5; ++i) {
        const int b = keys[i].btn;
        if (lc_shown() && !lt_shown() && (b == PV_B_OUT || b == PV_B_IN)) {
            continue;  /* QUANTITY stands there (lc_render_footer()) */
        }
        ui_button_font(c, lv_button_rect(b),
                       keys[i].glyph ? keys[i].glyph : ui_tr(keys[i].label),
                       UI_PANEL_HI, s.press_btn == b && !s.more_open,
                       lv_button_enabled(b), LV_FONT_LABEL);
    }
    render_cursor_keys(c);
    ui_button_font(c, PV_MORE, TR(LOG_MORE), UI_PANEL_HI,
                   s.press_btn == PV_B_MORE || s.more_open, true,
                   LV_FONT_LABEL);

    const bool cmp = lc_shown() && !lt_shown();
    if (cmp) {
        lc_render_footer(c);
    }
    int sum_w = lt_tabs_on() ? LT_SUM_W : LV_W - 8;
    char cut[96];
    if (log_graph_cut_note(cut, sizeof(cut))) {
        /* A LIMIT RUN or RUDDER AUTO past the XY graph's rows, by row
         * number: right-aligned on the summary's row. */
        gfx_text_in(c, gfx_rect_make(LV_L + 4, PV_SUM_Y, sum_w, 20), cut,
                    LV_FONT_LABEL, UI_TEXT_DIM, 1, GFX_ALIGN_RIGHT);
        sum_w -= gfx_text_width(LV_FONT_LABEL, cut, 1) + 30;
    }
    if (cmp ? lc_unreadable_text(line, sizeof(line))
            : s.data.unparsed_cells > 0) {
        /* The cells that did not read, right-aligned on the summary's
         * row, left of the note above: a comparison names the first file
         * with such cells. */
        if (!cmp) {
            snprintf(line, sizeof(line), TR(LOG_UNREADABLE_CELLS),
                     s.data.unparsed_cells);
        }
        gfx_text_in(c, gfx_rect_make(LV_L + 4, PV_SUM_Y, sum_w, 20),
                    line, LV_FONT_LABEL, UI_WARN, 1, GFX_ALIGN_RIGHT);
    }
    if (s.more_open) {
        const int rows = lg_more_rows();
        ui_choice_list(c, PV_MORE_LIST(rows));
        ui_choice_row(c, PV_MORE_ROW(0), TR(LOG_COLUMNS), false,
                      s.press_btn == 0);
        for (int i = 1; i < rows; ++i) {
            bool chosen = false;
            const char *txt = lg_more_text(i, &chosen);
            ui_choice_row(c, PV_MORE_ROW(i), txt, chosen,
                          s.press_btn == i);
        }
    }
}

void lv_render(gfx_canvas_t *c, int buffer_index)
{
    if (ui_cache_holds(&s.drawn, buffer_index)) {
        return;
    }

    gfx_clear(c, UI_BG);

    switch (s.view) {
    case VIEW_IMPORT:
        render_import(c);
        break;
    case VIEW_PLOT:
        render_plot(c);
        break;
    case VIEW_BROWSE:
    default:
        render_browse(c);
        break;
    }

    ui_cache_drew(&s.drawn, buffer_index, false);
}
