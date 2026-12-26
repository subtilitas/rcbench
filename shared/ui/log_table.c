/**
 * @file log_table.c
 * @brief LOGS' TABLE (log_table_int.h): the GRAPH | TABLE tabs, the files'
 *        figures read from the card, the table's lines and cells, its
 *        scroll, and its drawing.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "log_viewer_int.h"
#include "log_graph_int.h"
#include "log_table_int.h"
#include "log_compare_int.h"
#include "log_compare.h"
#include "log_table.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "ui_wrap.h"

/** @brief The conditions a line can show, from the files' `info` cells. */
typedef enum {
    COND_NAME = 0,  /**< the name of the servo tested, log_info_t.dut */
    COND_NOTE,      /**< the operator's note */
    COND_DATE,      /**< the date of the run */
    COND_FW,        /**< the firmware that wrote the file */
    COND_SERVO,     /**< the servo type the run drove */
    COND_METER,     /**< what measured the current */
    COND_ANGLE,     /**< what measured the angle */
    COND_COUNT
} cond_t;

/** @brief Each condition's label. */
static const ui_text_id_t k_cond_text[COND_COUNT] = {
    TX_LOG_FIG_NAME, TX_LOG_FIG_NOTE, TX_LOG_FIG_DATE, TX_LOG_FIG_FW,
    TX_LOG_FIG_SERVO, TX_LOG_FIG_METER, TX_LOG_FIG_ANGLE,
};

/** @brief Each figure's label, in log_fig_id_t order; LOG_FIG_STEP's is
 *         its test's heading. */
static const ui_text_id_t k_fig_text[LOG_FIG_COUNT] = {
    [LOG_FIG_FREE_LOW] = TX_LOG_FIG_FREE_LOW,
    [LOG_FIG_FREE_HIGH] = TX_LOG_FIG_FREE_HIGH,
    [LOG_FIG_MEAN_CUR] = TX_LOG_FIG_MEAN_CUR,
    [LOG_FIG_PEAK_CUR] = TX_LOG_FIG_PEAK_CUR,
    [LOG_FIG_MEAN_RISE] = TX_LOG_FIG_MEAN_RISE,
    [LOG_FIG_MEAN_FALL] = TX_LOG_FIG_MEAN_FALL,
    [LOG_FIG_PEAK_RISE] = TX_LOG_FIG_PEAK_RISE,
    [LOG_FIG_PEAK_FALL] = TX_LOG_FIG_PEAK_FALL,
    [LOG_FIG_NOISE] = TX_LOG_FIG_NOISE,
    [LOG_FIG_REVERSAL] = TX_LOG_FIG_REVERSAL,
    [LOG_FIG_PERIOD] = TX_LOG_FIG_PERIOD,
    [LOG_FIG_BOUND_LOW] = TX_LOG_FIG_BOUND_LOW,
    [LOG_FIG_BOUND_HIGH] = TX_LOG_FIG_BOUND_HIGH,
    [LOG_FIG_END_LOW] = TX_LOG_FIG_END_LOW,
    [LOG_FIG_END_HIGH] = TX_LOG_FIG_END_HIGH,
    [LOG_FIG_GAIN] = TX_LOG_FIG_GAIN,
    [LOG_FIG_GAIN_LOW] = TX_LOG_FIG_GAIN_LOW,
    [LOG_FIG_GAIN_HIGH] = TX_LOG_FIG_GAIN_HIGH,
    [LOG_FIG_CENTER] = TX_LOG_FIG_CENTER,
    [LOG_FIG_DEV_MAX] = TX_LOG_FIG_DEV_MAX,
    [LOG_FIG_DEV_RMS] = TX_LOG_FIG_DEV_RMS,
    [LOG_FIG_DEV_MAX_PCT] = TX_LOG_FIG_DEV_MAX_PCT,
    [LOG_FIG_DEV_RMS_PCT] = TX_LOG_FIG_DEV_RMS_PCT,
    [LOG_FIG_HYST_MEAN] = TX_LOG_FIG_HYST_MEAN,
    [LOG_FIG_HYST_MAX] = TX_LOG_FIG_HYST_MAX,
    [LOG_FIG_VOLT] = TX_LOG_FIG_VOLT,
    [LOG_FIG_STEP] = TX_LOG_FIG_STEP_TEST,
    [LOG_FIG_IDLE_CUR] = TX_LOG_FIG_IDLE_CUR,
    [LOG_FIG_IDLE_NOISE] = TX_LOG_FIG_IDLE_NOISE,
    [LOG_FIG_MOVE_CUR] = TX_LOG_FIG_MOVE_CUR,
    [LOG_FIG_MOVE_PEAK] = TX_LOG_FIG_MOVE_PEAK,
    [LOG_FIG_HOLD_CUR] = TX_LOG_FIG_HOLD_CUR,
    [LOG_FIG_TRAVEL_MEAN] = TX_LOG_FIG_TRAVEL_MEAN,
    [LOG_FIG_TRAVEL_MAX] = TX_LOG_FIG_TRAVEL_MAX,
    [LOG_FIG_TRAVEL_ANG] = TX_LOG_FIG_TRAVEL_ANG,
    [LOG_FIG_SPEED] = TX_LOG_FIG_SPEED,
    [LOG_FIG_UNTIMED] = TX_LOG_FIG_UNTIMED,
};

/** @brief The table's state. */
typedef struct {
    bool tabs_init;                     /**< the tabs are laid out       */
    ui_tabs_t tabs;                     /**< GRAPH | TABLE               */
    bool built;                         /**< the figures are read        */
    int n_files;                        /**< files read                  */
    char name[LOG_FIG_FILES][LOG_VIEWER_NAME_MAX];  /**< their names     */
    log_fig_run_t run[LOG_FIG_FILES];   /**< their rows                  */
    log_fig_table_t fig;                /**< their figures               */
    cond_t cond[COND_COUNT];            /**< the conditions shown        */
    int n_cond;                         /**< how many                    */
    int scroll;                         /**< the first line on screen    */
    bool pressing;                      /**< a drag on the table         */
    uint8_t press_id;                   /**< its contact                 */
    int16_t press_y0;                   /**< where it came down          */
    int scroll0;                        /**< the scroll then             */
} lt_state_t;

/** @brief The table's state. */
static lt_state_t lt;
/** @brief The analysis of the file being read. */
static log_analysis_t g_an;

/* ---------------------------------------------------------- the files */

/**
 * @brief The figures' kind of the open file: a SERVO run over its pulse
 *        (MORE > X AXIS: PULSE) gives the figures of a SERVO run.
 * @return the preset log_fig_read() takes.
 */
static log_preset_id_t fig_kind(void)
{
    return s.preset == LOG_PRESET_SERVO_PULSE ? LOG_PRESET_SERVO : s.preset;
}

/**
 * @brief The files the table shows: the open file, the reference, and
 *        while a comparison shows the files of its rows 2 to 4, each in
 *        its row's column; a row left empty before a file holds "".
 * @param out  Takes their names.
 * @return how many columns.
 */
static int file_names(const char *out[LOG_FIG_FILES])
{
    out[0] = s.name;
    int n = 1;
    for (int f = 1; f < LOG_FIG_FILES && log_compare_files() > 1; ++f) {
        out[f] = log_compare_name(f);
        if (out[f][0] != '\0') {
            n = f + 1;
        }
    }
    return n;
}

/**
 * @brief Read one file's rows for the figures from the card.
 * @param name  The file.
 * @param run   Takes its rows; empty of rows when it cannot be read.
 */
static void read_run(const char *name, log_fig_run_t *run)
{
    log_fig_free(run);
    memset(run, 0, sizeof(*run));
    run->kind = fig_kind();
    log_source_t src;
    if (name[0] == '\0' || s.io.open == NULL || s.open_mounts != lv_mounts_now()) {
        return;
    }
    lv_point_open();
    if (!s.io.open(name, &src, s.io.ctx)) {
        return;
    }
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    if (log_csv_analyse(&src, &opts, &g_an) != LOG_OK
        || log_fig_read(&src, &g_an, fig_kind(), run) != LOG_OK) {
        memset(run, 0, sizeof(*run));
        run->kind = fig_kind();
    }
    if (s.io.close != NULL) {
        s.io.close(s.io.ctx);
    }
}

/**
 * @brief Condition @p k of file @p f.
 * @param f  The file.
 * @param k  The condition.
 * @return its text, "" for none.
 */
static const char *cond_of(int f, cond_t k)
{
    const log_info_t *in = &lt.run[f].info;
    switch (k) {
    case COND_NAME:  return in->dut;
    case COND_NOTE:  return in->note;
    case COND_DATE:  return in->date;
    case COND_FW:    return in->fw;
    case COND_SERVO: return in->servo;
    case COND_METER: return in->meter;
    default:         return in->angle;
    }
}

/**
 * @brief Whether the table was built from the files shown now.
 * @param names  The files shown.
 * @param n      How many.
 * @return true when the names and their order are the same.
 */
static bool same_files(const char *const *names, int n)
{
    if (n != lt.n_files) {
        return false;
    }
    for (int f = 0; f < n; ++f) {
        if (strcmp(names[f], lt.name[f]) != 0) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Move the table's values from its files to their columns: file
 *        k to column @p col[k], an empty column holding none.
 * @param col     Each file's column, rising.
 * @param filled  The files.
 * @param n       The columns.
 */
static void spread(const int *col, int filled, int n)
{
    for (int i = 0; i < lt.fig.n_lines; ++i) {
        log_fig_line_t *l = &lt.fig.line[i];
        for (int k = filled - 1; k >= 0; --k) {
            l->ok[col[k]] = l->ok[k];
            l->v[col[k]] = l->v[k];
        }
        for (int f = 0, k = 0; f < n; ++f) {
            if (k < filled && col[k] == f) {
                ++k;
            } else {
                l->ok[f] = false;
                l->v[f] = 0.0f;
            }
        }
    }
    lt.fig.n_files = n;
}

/** @brief Read the files and their figures, when the table is stale or
 *         the files shown changed. */
static void build(void)
{
    const char *names[LOG_FIG_FILES] = { NULL };
    const int n = file_names(names);
    if (lt.built && same_files(names, n)) {
        return;
    }
    /* Only the filled columns enter the figures and the matched range;
     * col[k] is the column of the table's file k. */
    const log_fig_run_t *runs[LOG_FIG_FILES];
    int col[LOG_FIG_FILES];
    int filled = 0;
    for (int f = 0; f < n; ++f) {
        snprintf(lt.name[f], sizeof(lt.name[f]), "%s", names[f]);
        read_run(names[f], &lt.run[f]);
        if (names[f][0] != '\0') {
            col[filled] = f;
            runs[filled++] = &lt.run[f];
        }
    }
    for (int f = n; f < LOG_FIG_FILES; ++f) {
        log_fig_free(&lt.run[f]);
        lt.name[f][0] = '\0';
    }
    lt.n_files = n;
    if (!log_fig_table(runs, filled, &lt.fig)) {
        memset(&lt.fig, 0, sizeof(lt.fig));
    } else {
        spread(col, filled, n);
    }
    lt.n_cond = 0;
    for (int k = 0; k < COND_COUNT; ++k) {
        bool any = false;
        for (int f = 0; f < n; ++f) {
            any = any || cond_of(f, (cond_t)k)[0] != '\0';
        }
        if (any) {
            lt.cond[lt.n_cond++] = (cond_t)k;
        }
    }
    lt.scroll = 0;
    lt.built = true;
}

/* ------------------------------------------------------- the state */

bool lt_tabs_on(void)
{
    return lg_on() && log_fig_kind_ok(fig_kind());
}

bool lt_shown(void)
{
    return lt_tabs_on() && lt.tabs_init && lt.tabs.selected == 1;
}

void lt_reset(void)
{
    static const ui_text_id_t k_tabs[2] = { TX_LOG_TAB_GRAPH,
                                            TX_LOG_TAB_TABLE };
    ui_tabs_init_text(&lt.tabs, k_tabs, 2, LT_TABS);
    lt.tabs_init = true;
    lt.pressing = false;
    lt_stale();
}

void lt_stale(void)
{
    lt.built = false;
    lt.scroll = 0;
}

void lt_drop(void)
{
    for (int f = 0; f < LOG_FIG_FILES; ++f) {
        log_fig_free(&lt.run[f]);
    }
    lt.n_files = 0;
    lt.pressing = false;
    lt_stale();
}

/**
 * @brief The lines the table holds.
 * @return the conditions and the figures' lines.
 */
static int lines(void)
{
    return lt.n_cond + lt.fig.n_lines;
}

/**
 * @brief The largest first line: the last page ends on the last line.
 * @return it, 0 for a table of a page or less.
 */
static int scroll_max(void)
{
    const int m = lines() - LT_ROWS;
    return m > 0 ? m : 0;
}

/**
 * @brief Scroll to @p to, held between the first and the last page.
 * @param to  The first line wanted.
 */
static void scroll_to(int to)
{
    const int m = scroll_max();
    lt.scroll = to < 0 ? 0 : (to > m ? m : to);
}

bool lt_step(int dir)
{
    if (!lt_shown()) {
        return false;
    }
    build();
    scroll_to(lt.scroll + dir * LT_ROWS);
    return true;
}

void lt_cancel(void)
{
    lt.pressing = false;
    if (lt.tabs_init) {
        ui_tabs_cancel(&lt.tabs);
    }
}

gfx_rect_t lt_tabs_tap(void)
{
    gfx_rect_t r = LT_TABS_HIT;
    /* The fourth slot's chip, or RUDDR's own two tabs in it, keep the press
     * they have.  On the table as well, which draws none: GRAPH brings them
     * back under the finger that tapped it. */
    if ((lc_shown() ? lc_slot_pressed(3) : lg_slot_pressed(3))) {
        r.h = CHIP_Y;
    }
    return r;
}

bool lt_event(const touch_event_t *e)
{
    if (!lt_tabs_on() || !lt.tabs_init) {
        return false;
    }
    /* A press round the tabs is a press on the tab in its column: they are
     * 20px tall, what takes their press 48px or 28px. */
    touch_event_t t = *e;
    const gfx_rect_t hit = lt_tabs_tap();
    const bool on_tabs = gfx_rect_contains(hit, e->point.x, e->point.y);
    if (on_tabs) {
        t.point.y = (int16_t)(LT_TABS.y + LT_TABS.h / 2);
    }
    const bool held = lt.tabs.pressed >= 0 && e->point.id == lt.tabs.press_id;
    if (ui_tabs_event(&lt.tabs, &t)) {
        /* A tab change ends every press under way: the graph's, the
         * comparison's chips and QUANTITY, and a drag on the table. */
        lt.pressing = false;
        lg_cancel();
        lc_cancel();
        if (lt_shown()) {
            build();
        }
        log_viewer_invalidate();
        return true;
    }
    if ((on_tabs && e->type == TOUCH_EVENT_DOWN) || held) {
        log_viewer_invalidate();
        return true;
    }
    if (!lt_shown()) {
        return false;
    }
    build();
    switch (e->type) {
    case TOUCH_EVENT_DOWN:
        if (!lt.pressing && gfx_rect_contains(LT_PANEL, e->point.x,
                                              e->point.y)) {
            lt.pressing = true;
            lt.press_id = e->point.id;
            lt.press_y0 = e->point.y;
            lt.scroll0 = lt.scroll;
        }
        /* The chips and the plot are under the table: no press reaches
         * them while it shows. */
        return e->point.y >= CHIP_Y && e->point.y < FOOT_Y;
    case TOUCH_EVENT_MOVE:
        if (lt.pressing && e->point.id == lt.press_id) {
            scroll_to(lt.scroll0 - (e->point.y - lt.press_y0) / LT_ROW_H);
            log_viewer_invalidate();
            return true;
        }
        return false;
    case TOUCH_EVENT_UP:
        if (lt.pressing && e->point.id == lt.press_id) {
            lt.pressing = false;
            return true;
        }
        return false;
    default:
        return false;
    }
}

/* ------------------------------------------------------- the cells */

/**
 * @brief Line @p line as a figure line of the table.
 * @param line  The line.
 * @return the figure's line; NULL for a condition or past the table.
 */
static const log_fig_line_t *fig_line(int line)
{
    const int i = line - lt.n_cond;
    return (i >= 0 && i < lt.fig.n_lines) ? &lt.fig.line[i] : NULL;
}

/**
 * @brief A step's heading in the language showing.
 * @param l    The step's heading line.
 * @param out  Takes it.
 * @param n    Bytes at @p out.
 */
static void step_head(const log_fig_line_t *l, char *out, size_t n)
{
    const double v = (double)l->step.set;
    if (l->step.test == LOG_FIG_TEST_STEP) {
        snprintf(out, n, TR(LOG_FIG_STEP_TEST), v);
    } else if (l->step.test == LOG_FIG_TEST_BROWNOUT) {
        snprintf(out, n, TR(LOG_FIG_BROWNOUT), v);
    } else {
        snprintf(out, n, TR(LOG_FIG_OTHER_TEST), v);
    }
}

const char *log_table_label(int line, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return out;
    }
    out[0] = '\0';
    if (!lt_shown() || line < 0 || line >= lines()) {
        return out;
    }
    if (line < lt.n_cond) {
        snprintf(out, n, "%s", ui_tr(k_cond_text[lt.cond[line]]));
        return out;
    }
    const log_fig_line_t *l = fig_line(line);
    if (l->id == LOG_FIG_STEP) {
        step_head(l, out, n);
    } else {
        snprintf(out, n, "%s", ui_tr(k_fig_text[l->id]));
    }
    return out;
}

/**
 * @brief Line @p line's cell of file @p f in two parts: the value and the
 *        difference to file 1.
 * @param line  The line.
 * @param f     The file.
 * @param val   Takes the value, `--` for none.
 * @param diff  Takes the difference, "" for none.
 * @param n     Bytes at each.
 * @return false past the table or the files.
 */
static bool cell_parts(int line, int f, char *val, char *diff, size_t n)
{
    val[0] = '\0';
    diff[0] = '\0';
    if (!lt_shown() || line < 0 || line >= lines() || f < 0
        || f >= lt.n_files || f >= LOG_FIG_FILES || lt.name[f][0] == '\0') {
        return false;  /* past the table, or a comparison's empty row */
    }
    if (line < lt.n_cond) {
        snprintf(val, n, "%s", cond_of(f, lt.cond[line]));
        return true;
    }
    const log_fig_line_t *l = fig_line(line);
    const bool ok = l->ok[f];
    const float v = l->v[f];
    if (!ok) {
        snprintf(val, n, "--");
        return true;
    }
    if (l->id == LOG_FIG_STEP) {
        snprintf(val, n, TR(LOG_FIG_STEP_NO), (int)v);
        return true;
    }
    log_fig_format(l->id, v, val, n);
    if (f > 0 && l->ok[0]) {
        log_fig_format_diff(l->id, v, l->v[0], diff, n);
    }
    return true;
}

const char *log_table_cell(int line, int f, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return out;
    }
    char val[32];
    char diff[32];
    out[0] = '\0';
    if (cell_parts(line, f, val, diff, sizeof(val))) {
        snprintf(out, n, diff[0] != '\0' ? "%s  %s" : "%s", val, diff);
    }
    return out;
}

/**
 * @brief Whether file @p f's condition on line @p line differs from the
 *        reference's: another meter or angle source, both named.
 * @param line  The line.
 * @param f     The file.
 * @return true for a mark in the warning colour.
 */
static bool cond_differs(int line, int f)
{
    if (line < 0 || line >= lt.n_cond || line >= COND_COUNT || f == 0) {
        return false;
    }
    const cond_t k = lt.cond[line];
    if (k != COND_METER && k != COND_ANGLE) {
        return false;
    }
    const char *a = cond_of(0, k);
    const char *b = cond_of(f, k);
    return a[0] != '\0' && b[0] != '\0' && strcmp(a, b) != 0;
}

bool lt_footer_line(char *out, size_t n)
{
    if (!lt_shown() || out == NULL || n == 0u) {
        return false;
    }
    build();
    const int total = lines();
    const int last = lt.scroll + LT_ROWS < total ? lt.scroll + LT_ROWS : total;
    snprintf(out, n, TR(LOG_FIG_LINES), total > 0 ? lt.scroll + 1 : 0, last,
             total);
    return true;
}

/**
 * @brief The cut note of the files read (log_table_cut_note()).
 * @param out  Takes it.
 * @param n    Bytes at @p out.
 * @return @p out; "" when every file is whole.
 */
static const char *cut_note(char *out, size_t n)
{
    out[0] = '\0';
    for (int f = 0; f < lt.n_files; ++f) {
        const log_fig_run_t *r = &lt.run[f];
        if (lt.name[f][0] == '\0' || !r->cut) {
            continue;
        }
        if (lt.n_files > 1) {
            snprintf(out, n, TR(LOG_FIG_CUT_FILE), f + 1, r->rows,
                     r->file_rows);
        } else {
            snprintf(out, n, TR(LOG_FIG_CUT), r->rows, r->file_rows);
        }
        break;
    }
    return out;
}

const char *log_table_cut_note(char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return "";
    }
    out[0] = '\0';
    if (!lt_shown()) {
        return out;
    }
    build();
    return cut_note(out, n);
}

/* ------------------------------------------------------- the drawing */

void lt_render_tabs(gfx_canvas_t *c)
{
    if (lt_tabs_on() && lt.tabs_init) {
        ui_tabs_render(&lt.tabs, c);
    }
}

/**
 * @brief File @p f's colour in the head row.
 * @param f  The file.
 * @return the colour.
 */
static gfx_color_t file_color(int f)
{
    static const ui_color_id_t k_color[LOG_FIG_FILES] = {
        UI_C_TEXT, UI_C_VOLT, UI_C_POWER, UI_C_CURR,
    };
    return ui_theme_color(k_color[f]);
}

/**
 * @brief The head row: each file's number and swatch in its colour, and
 *        the servo's name and note, or the file's name without them.
 * @param c  The canvas.
 */
static void draw_head(gfx_canvas_t *c)
{
    for (int f = 0; f < lt.n_files; ++f) {
        if (lt.name[f][0] == '\0') {
            continue;  /* a comparison's row left empty */
        }
        const int x = LT_COL_X(f);
        char line[LOG_VIEWER_NAME_MAX + 2 * LOG_INFO_TEXT_MAX + 16];
        gfx_fill_rect(c, x, LT_HEAD_Y + 8, 12, 12, file_color(f));
        const log_info_t *in = &lt.run[f].info;
        if (in->dut[0] != '\0') {
            snprintf(line, sizeof(line), "%d %s%s%s", f + 1, in->dut,
                     in->note[0] != '\0' ? " " : "", in->note);
        } else {
            char name[LOG_VIEWER_NAME_MAX + 4];
            ui_name_cut(lt.name[f], (LT_COL_W - 20) / 10 - 2, name,
                        sizeof(name));
            snprintf(line, sizeof(line), "%d %s", f + 1, name);
        }
        gfx_text_in(c, gfx_rect_make(x + 16, LT_HEAD_Y + 4, LT_COL_W - 20, 20),
                    line, LV_FONT_LABEL, file_color(f), 1, GFX_ALIGN_LEFT);
    }
}

void lt_render(gfx_canvas_t *c)
{
    build();
    draw_head(c);
    ui_panel(c, LT_PANEL, NULL, UI_ACCENT);
    char text[64];
    char val[32];
    char diff[32];
    if (lines() == 0) {
        gfx_text(c, LT_LABEL_X, LT_ROW_Y(0), TR(LOG_FIG_NONE), LV_FONT_LABEL,
                 UI_TEXT_DIM, 1);
    }
    for (int i = 0; i < LT_ROWS && lt.scroll + i < lines(); ++i) {
        const int line = lt.scroll + i;
        const int y = LT_ROW_Y(i);
        const log_fig_line_t *l = fig_line(line);
        const bool head = l != NULL && l->id == LOG_FIG_STEP;
        if (i % 2 == 1) {
            gfx_fill_rect(c, LV_L + 4, y, LV_W - 8, LT_ROW_H, UI_PANEL_SUNK);
        }
        log_table_label(line, text, sizeof(text));
        gfx_text_in(c, gfx_rect_make(LT_LABEL_X, y + 2, LT_LABEL_W - 6, 20),
                    text, LV_FONT_LABEL, head ? UI_ACCENT : UI_TEXT_DIM, 1,
                    GFX_ALIGN_LEFT);
        for (int f = 0; f < lt.n_files; ++f) {
            if (!cell_parts(line, f, val, diff, sizeof(val))) {
                continue;
            }
            const gfx_rect_t box = gfx_rect_make(LT_COL_X(f), y + 2,
                                                 LT_COL_W - 4, 20);
            const bool none = l != NULL && !l->ok[f];
            const gfx_color_t col = none ? UI_TEXT_FAINT
                                    : cond_differs(line, f) ? UI_WARN
                                    : head ? UI_ACCENT : UI_TEXT;
            gfx_text_in(c, box, val, LV_FONT_LABEL, col, 1, GFX_ALIGN_LEFT);
            if (diff[0] != '\0') {
                gfx_text_in(c, gfx_rect_make(box.x, box.y, LT_CELL_W, box.h),
                            diff, LV_FONT_LABEL, UI_TEXT_DIM, 1,
                            GFX_ALIGN_RIGHT);
            }
        }
    }
    int range_w = 0;
    if (lt.fig.kind != LOG_PRESET_ATEST && lt.fig.n_files > 0) {
        if (lt.fig.matched) {
            snprintf(text, sizeof(text), TR(LOG_FIG_RANGE), (double)lt.fig.lo,
                     (double)lt.fig.hi);
        } else {
            snprintf(text, sizeof(text), "%s", TR(LOG_FIG_NO_RANGE));
        }
        gfx_text(c, LT_LABEL_X, LT_FOOT_Y, text, LV_FONT_LABEL,
                 lt.fig.matched ? UI_TEXT_DIM : UI_WARN, 1);
        range_w = gfx_text_width(LV_FONT_LABEL, text, 1);
    }
    if (cut_note(text, sizeof(text))[0] != '\0') {
        /* The rows the figures take, in the face of the table's line
         * (LINES 1-14 OF 16) and left of it, right of the range's line. */
        const int x0 = LT_LABEL_X + range_w + 24;
        const int x1 = lv_readout_left() - 16;
        gfx_text_in(c, gfx_rect_make(x0, PV_LABEL_Y, x1 - x0, 16), text,
                    LV_FONT_FINE, UI_TEXT_DIM, 1, GFX_ALIGN_RIGHT);
    }
}

/* ------------------------------------------------------- the public view */

bool log_table_tabs(void)
{
    return lt_tabs_on();
}

bool log_table_shown(void)
{
    return lt_shown();
}

const log_fig_table_t *log_table_figures(void)
{
    if (!lt_shown()) {
        return NULL;
    }
    build();
    return &lt.fig;
}

int log_table_lines(void)
{
    if (!lt_shown()) {
        return 0;
    }
    build();
    return lines();
}

int log_table_scroll(void)
{
    return lt_shown() ? lt.scroll : 0;
}
