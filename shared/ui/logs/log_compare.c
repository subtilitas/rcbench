/**
 * @file
 * @brief LOGS' comparison of up to 4 files of one kind: the slots and
 *        their loads, the scales, the rows' places and values, and what
 *        the tests and the renderer read.  The panel and the touches are
 *        in log_compare_events.c.  See log_compare_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "fm_rules.h"
#include "log_compare.h"
#include "log_compare_test.h"
#include "log_fields.h"
#include "log_preset.h"
#include "log_sweep.h"
#include "ui_text.h"

#include "log_compare_int.h"

lc_state_t lc;

/** @brief A file's analysis while it loads: one at a time. */
static log_analysis_t g_an;
/** @brief A file's traces while it loads. */
static log_markset_t g_mk;
/** @brief A file loaded before it takes its slot: a refused file leaves
 *         the slot as it was. */
static lc_slot_t g_new;

/** @brief Each file's colour, in the order of the files. */
static const ui_color_id_t k_color[LC_FILES] = {
    UI_C_FILE_1, UI_C_FILE_2, UI_C_FILE_3, UI_C_FILE_4,
};

/* ------------------------------------------------------------ the slots */

log_preset_id_t lc_family(log_preset_id_t id)
{
    if (id == LOG_PRESET_RUDDR_STEPS) {
        return LOG_PRESET_RUDDR_SEARCH;
    }
    return (id == LOG_PRESET_SERVO_PULSE) ? LOG_PRESET_SERVO : id;
}

/**
 * @brief Whether the graph is an XY plot.
 * @return true for one, false for a time file
 */
static bool xy(void)
{
    return !lg.time;
}

/**
 * @brief Free what slot @p sl holds and empty it.
 * @param sl  The slot; slot 0's data is the plot's and not freed.
 */
void lc_slot_free(lc_slot_t *sl)
{
    if (sl != &lc.slot[0] && sl->used) {
        log_data_free(&sl->data);
    }
    log_mem_free(sl->row);
    memset(sl, 0, sizeof(*sl));
    for (int k = 0; k < LOG_MAX_SERIES; ++k) {
        sl->map[k] = -1;
    }
}

gfx_rect_t lc_pick_box(void)
{
    const int n = (lc.n_pick < LC_PICK_ROWS) ? lc.n_pick : LC_PICK_ROWS;
    return gfx_rect_make(LC_PICK_X, LC_PICK_Y, LC_PICK_W,
                         n * UI_CHOICE_ROW_H + 8);
}

int lc_files(void)
{
    return lg.tabbed ? LC_FILES - 1 : LC_FILES;
}

/** @brief How many slots past 0 hold a file. */
int lc_others(void)
{
    int n = 0;
    for (int f = 1; f < LC_FILES; ++f) {
        n += lc.slot[f].used ? 1 : 0;
    }
    return n;
}

bool lc_shown(void)
{
    return lg_on() && s.view == VIEW_PLOT && lc_others() > 0;
}

void lc_clear(void)
{
    for (int f = 0; f < LC_FILES; ++f) {
        lc_slot_free(&lc.slot[f]);
    }
    lc.panel = false;
    lc.picking = -1;
    lc.press = LC_PRESS_NONE;
    lc.msg = TX_COUNT;
    lc.n_pick = 0;
    lc.qty = -1;
}

const log_data_t *lc_data(int f)
{
    if (f < 0 || f >= LC_FILES || !lc.slot[f].used) {
        return NULL;
    }
    return (f == 0) ? &s.data : &lc.slot[f].data;
}

float lc_x(int f, int i)
{
    const log_data_t *d = lc_data(f);
    if (d == NULL || i < 0 || i >= d->count) {
        return NAN;
    }
    if (xy()) {
        return d->value[0][i];
    }
    return log_has_time(d) ? d->time[i] : (float)i;
}

int lc_trace_of(int f, int i)
{
    const log_data_t *d = lc_data(f);
    if (d == NULL || i < 0 || i >= d->count) {
        return (int)LOG_TRACE_NONE;
    }
    if (!xy()) {
        return 0;
    }
    if (f == 0) {
        return (i < lg.mk.rows) ? (int)(lg.mk.row[i] & LOG_ROW_TRACE)
                                : (int)LOG_TRACE_NONE;
    }
    return (lc.slot[f].row != NULL) ? (int)(lc.slot[f].row[i] & LOG_ROW_TRACE)
                                    : (int)LOG_TRACE_NONE;
}

unsigned lc_row_bits(int f, int i)
{
    const log_data_t *d = lc_data(f);
    if (d == NULL || i < 0 || i >= d->count) {
        return 0u;
    }
    if (!xy()) {
        return 0u;  /* trace 0 */
    }
    if (f == 0) {
        return (i < lg.mk.rows) ? lg.mk.row[i] : (unsigned)LOG_TRACE_NONE;
    }
    return (lc.slot[f].row != NULL) ? lc.slot[f].row[i]
                                    : (unsigned)LOG_TRACE_NONE;
}

bool lc_drawn(int f, int i)
{
    return lc_trace_of(f, i) != (int)LOG_TRACE_NONE && isfinite(lc_x(f, i));
}

float lc_value(int f, int i)
{
    const log_data_t *d = lc_data(f);
    if (d == NULL || i < 0 || i >= d->count || lc.qty < 0
        || lc.qty >= s.data.n_fields) {
        return NAN;
    }
    const int k = (f == 0) ? lc.qty : lc.slot[f].map[lc.qty];
    return (k >= 0 && k < d->n_fields) ? d->value[k][i] : NAN;
}

float lc_measured(int f, int i)
{
    const log_data_t *d = lc_data(f);
    const int k = (lc.qty < 0 || lc.qty >= s.data.n_fields) ? -1
                  : (f == 0) ? lc.qty : lc.slot[f].map[lc.qty];
    return log_data_have(d, k, i) ? lc_value(f, i) : NAN;
}

int lc_row_near(int f, float x)
{
    const log_data_t *d = lc_data(f);
    int best = -1;
    float best_d = 0.0f;
    for (int i = 0; d != NULL && isfinite(x) && i < d->count; ++i) {
        if (!lc_drawn(f, i)) {
            continue;
        }
        const float dx = fabsf(lc_x(f, i) - x);
        if (best < 0 || dx < best_d) {
            best = i;
            best_d = dx;
        }
    }
    return best;
}

float lc_cursor_x(void)
{
    return (s.cursor >= 0 && s.cursor < s.data.count) ? lc_x(0, s.cursor)
                                                      : NAN;
}

gfx_color_t lc_color(int f)
{
    return ui_theme_color(k_color[(f >= 0 && f < LC_FILES) ? f : 0]);
}

bool lc_pattern_on(int f, int x)
{
    const int c = (x < 0) ? -x : x;
    switch (f) {
    case 1:  return c % 12 < 8;                     /* 8 on, 4 off       */
    case 2:  return c % 5 < 2;                      /* 2 on, 3 off       */
    case 3:  return c % 16 < 8 || (c % 16 >= 11 && c % 16 < 13);
    default: return true;                           /* the reference     */
    }
}

/* ------------------------------------------------------------ the scales */

/**
 * @brief Widen [*lo, *hi] to take @p v.
 * @param lo   The foot.
 * @param hi   The top.
 * @param any  Whether the range holds a value yet; set.
 * @param v    The value; one that is not finite is left out.
 */
static void take(float *lo, float *hi, bool *any, float v)
{
    if (!isfinite(v)) {
        return;
    }
    if (!*any) {
        *lo = *hi = v;
        *any = true;
    } else if (v < *lo) {
        *lo = v;
    } else if (v > *hi) {
        *hi = v;
    }
}

/**
 * @brief The scales over every file in a slot, switched off or not: x
 *        unpadded from the lowest x drawn to the highest, the quantity
 *        padded 6% each way and never across zero; the matched range.
 */
void lc_scale(void)
{
    bool any_x = false;
    bool any_y = false;
    lc.matched = false;
    int files = 0;
    for (int f = 0; f < LC_FILES; ++f) {
        lc_slot_t *sl = &lc.slot[f];
        sl->any_x = false;
        const log_data_t *d = lc_data(f);
        for (int i = 0; d != NULL && i < d->count; ++i) {
            if (!lc_drawn(f, i)) {
                continue;
            }
            take(&sl->xmin, &sl->xmax, &sl->any_x, lc_x(f, i));
            take(&lc.ylo, &lc.yhi, &any_y, lc_value(f, i));
        }
        if (!sl->any_x) {
            continue;
        }
        take(&lc.xlo, &lc.xhi, &any_x, sl->xmin);
        take(&lc.xlo, &lc.xhi, &any_x, sl->xmax);
        lc.mlo = (files == 0 || sl->xmin > lc.mlo) ? sl->xmin : lc.mlo;
        lc.mhi = (files == 0 || sl->xmax < lc.mhi) ? sl->xmax : lc.mhi;
        ++files;
    }
    lc.matched = files >= 2 && lc.mlo < lc.mhi;
    if (!any_x) {
        lc.xlo = 0.0f;
        lc.xhi = 1.0f;
    } else if (!(lc.xhi > lc.xlo)) {
        lc.xlo -= 1.0f;
        lc.xhi += 1.0f;
    }
    if (!any_y) {
        lc.ylo = 0.0f;
        lc.yhi = 1.0f;
    } else if (!(lc.yhi > lc.ylo)) {
        lc.ylo -= 1.0f;
        lc.yhi += 1.0f;
    } else {
        const float min = lc.ylo;
        const float max = lc.yhi;
        const float p = (max - min) * 0.06f;
        lc.ylo = (min >= 0.0f && min - p < 0.0f) ? 0.0f : min - p;
        lc.yhi = (max <= 0.0f && max + p > 0.0f) ? 0.0f : max + p;
    }
}

int lc_x_px(float x)
{
    const float span = lc.xhi - lc.xlo;
    float f = (span > 0.0f && isfinite(x)) ? (x - lc.xlo) / span : 0.0f;
    f = (f < 0.0f) ? 0.0f : (f > 1.0f) ? 1.0f : f;
    return PV_X + (int)lroundf(f * (float)(PV_W - 1));
}

int lc_y_px(float v)
{
    const float span = lc.yhi - lc.ylo;
    float f = (span > 0.0f && isfinite(v)) ? (v - lc.ylo) / span : 0.0f;
    f = (f < 0.0f) ? 0.0f : (f > 1.0f) ? 1.0f : f;
    return PV_Y + PV_H - 1 - (int)lroundf(f * (float)(PV_H - 1));
}

/**
 * @brief The quantity shown first: the reference's `current`, else its
 *        first series.
 * @return the series.
 */
int lc_first_qty(void)
{
    for (int k = lg_k0(); k < s.data.n_fields; ++k) {
        if (strcmp(s.data.field[k].name, "current") == 0) {
            return k;
        }
    }
    return lg_k0();
}

/* ------------------------------------------------------------- the loads */

/**
 * @brief A listed date as the list shows it, or the `info` cell's date:
 *        "2026-11-24 10:31".
 * @param sl  The slot; its date is set.
 * @param f   Its entry in a listing, or NULL.
 */
static void set_date(lc_slot_t *sl, const log_viewer_file_t *f)
{
    sl->date[0] = '\0';
    if (sl->has_info && sl->info.date[0] != '\0') {
        snprintf(sl->date, sizeof(sl->date), "%s", sl->info.date);
        char *t = strchr(sl->date, 'T');
        if (t != NULL) {
            *t = ' ';
        }
    } else if (f != NULL) {
        log_viewer_row_t r;
        log_viewer_row_text(f, &r);
        snprintf(sl->date, sizeof(sl->date), "%s", r.date);
    }
}

bool lc_same_set(double a, double b)
{
    /* Whole millivolts, as the files write their volts: 7.30V and 7.20V
     * are 100mV apart, where floats read 0.1000004V. */
    const long d = lround(a * 1000.0) - lround(b * 1000.0);
    return labs(d) <= LC_VOLT_APART_MV;
}

/**
 * @brief The conditions of slot @p f that differ from the reference's.
 * @param f  The slot, 1 to LC_FILES - 1.
 * @return LC_DIFF_ bits.
 */
static unsigned differ(int f)
{
    const lc_slot_t *a = &lc.slot[0];
    const lc_slot_t *b = &lc.slot[f];
    unsigned d = 0u;
    if (a->info.meter[0] != '\0' && b->info.meter[0] != '\0'
        && strcmp(a->info.meter, b->info.meter) != 0) {
        d |= LC_DIFF_METER;
    }
    if (a->info.angle[0] != '\0' && b->info.angle[0] != '\0'
        && strcmp(a->info.angle, b->info.angle) != 0) {
        d |= LC_DIFF_ANGLE;
    }
    if (a->has_set && b->has_set && !lc_same_set(a->set_v, b->set_v)) {
        d |= LC_DIFF_VOLT;
    }
    return d;
}

/**
 * @brief A file's first `set (V)`.
 * @param an  Its analysis.
 * @param sl  The slot; has_set and set_v are set.
 */
static void read_set(const log_analysis_t *an, lc_slot_t *sl)
{
    const int c = log_fields_find(an, "set", true);
    sl->has_set = c >= 0 && isfinite(an->columns[c].first);
    sl->set_v = sl->has_set ? an->columns[c].first : 0.0;
}

/**
 * @brief Open @p name in the open file's folder, from the card its page
 *        was read from.
 * @param name  The file.
 * @param src   Takes the source.
 * @return true when it opened.
 */
static bool open_file(const char *name, log_source_t *src)
{
    if (s.io.open == NULL || s.open_mounts != lv_mounts_now()) {
        return false;
    }
    lv_point_open();
    return s.io.open(name, src, s.io.ctx);
}

/** @brief Close what open_file() opened. */
static void close_file(void)
{
    if (s.io.close != NULL) {
        s.io.close(s.io.ctx);
    }
}

/**
 * @brief The reference's columns in g_an, by name, into the build's list.
 * @param sl    The slot; its map is set.
 * @param cols  Takes the analysis' columns.
 * @return how many; 0 when an XY file lacks the x column; -1 when a column
 *         of the reference's name holds another unit, its name then in
 *         lc.msg_col.
 */
static int find_columns(lc_slot_t *sl, int *cols)
{
    int n = 0;
    for (int k = 0; k < s.data.n_fields; ++k) {
        const int c = log_fields_find(&g_an, s.data.field[k].name, true);
        sl->map[k] = -1;
        if (c >= 0 && strcmp(g_an.columns[c].unit, s.data.field[k].unit) != 0) {
            /* One scale holds one unit: mA and A do not share it. */
            snprintf(lc.msg_col, sizeof(lc.msg_col), "%s",
                     s.data.field[k].name);
            return -1;
        }
        if (c >= 0) {
            sl->map[k] = n;
            cols[n++] = c;
        } else if (k == 0 && xy()) {
            return 0;
        }
    }
    return n;
}

/**
 * @brief Over a SERVO run's pulse, split a compared file's rows into the
 *        rising and the falling trace with their turns, as the reference's:
 *        from its pulse cells as read (log_sweep_split_cells()), so a row
 *        with an empty pulse cell is in no trace.  When the cells cannot be
 *        read again, the split comes from the series.
 * @param src  The file, open.
 * @param sl   The slot, its data built.
 * @param mk   Its traces, read; takes the split.
 */
static void sweep(log_source_t *src, const lc_slot_t *sl, log_markset_t *mk)
{
    if (s.preset != LOG_PRESET_SERVO_PULSE) {
        return;
    }
    for (int k = 0; k < sl->data.n_fields; ++k) {
        if (strcmp(sl->data.field[k].name, "pulse") == 0) {
            log_sweep_t sw;
            if (log_sweep_split_cells(src, &g_an, sl->data.field[k].column,
                                      NULL, sl->data.count, mk, &sw)
                != LOG_OK) {
                log_sweep_split(sl->data.value[k], NULL, sl->data.count, mk,
                                &sw);
            }
            return;
        }
    }
}

/**
 * @brief An XY file's traces, read into g_mk and kept in @p sl.
 * @param src  The file, open.
 * @param sl   The slot, its data built.
 * @return 0, else the text that refuses it.
 */
static ui_text_id_t read_traces(log_source_t *src, lc_slot_t *sl)
{
    if (sl->data.count > LOG_MARKS_ROWS) {
        return TX_LOG_CMP_TOO_LONG;
    }
    g_mk.cells = NULL;
    g_mk.cells_cap = 0;
    if (log_marks_read(src, &g_an, s.preset, &g_mk) != LOG_OK
        || g_mk.rows != sl->data.count) {
        return TX_LOG_CANNOT_OPEN;
    }
    sl->row = (uint8_t *)log_mem_alloc((size_t)(g_mk.rows > 0 ? g_mk.rows
                                                              : 1));
    if (sl->row == NULL) {
        return TX_LOG_CMP_NO_MEMORY;
    }
    sweep(src, sl, &g_mk);
    memcpy(sl->row, g_mk.row, (size_t)g_mk.rows);
    memcpy(sl->trace, g_mk.trace, sizeof(sl->trace));
    return (ui_text_id_t)0;
}

/**
 * @brief Load @p name into g_new with the reference's columns.
 * @param name  The file, in the open file's folder.
 * @return 0 when it loaded; else the text that refuses it, and g_new is
 *         empty.
 */
static ui_text_id_t load(const char *name)
{
    lc_slot_free(&g_new);
    lc_slot_t *sl = &g_new;
    log_source_t src;
    if (!open_file(name, &src)) {
        return TX_LOG_CANNOT_OPEN;
    }
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    ui_text_id_t why = (ui_text_id_t)0;
    int cols[LOG_MAX_SERIES] = { 0 };
    int n = 0;
    const bool read = log_csv_analyse(&src, &opts, &g_an) == LOG_OK;
    if (read && lc_family(log_preset_match(&g_an, name))
                    == lc_family(s.preset)) {
        n = find_columns(sl, cols);
    }
    if (!read) {
        why = TX_LOG_CANNOT_OPEN;
    } else if (n == 0) {
        why = TX_LOG_CMP_OTHER_KIND;
    } else if (n < 0) {
        why = TX_LOG_CMP_UNITS;
    } else {
        const log_err_t err = log_csv_build(&src, &g_an, cols, n, &sl->data);
        if (err == LOG_ERR_MEMORY) {
            why = TX_LOG_CMP_NO_MEMORY;
        } else if (err != LOG_OK) {
            why = TX_LOG_CANNOT_OPEN;
        } else {
            sl->used = true;
            why = xy() ? read_traces(&src, sl) : (ui_text_id_t)0;
        }
    }
    if (why == (ui_text_id_t)0) {
        sl->has_info = log_info_read(&src, g_an.delimiter, &sl->info);
        read_set(&g_an, sl);
        snprintf(sl->name, sizeof(sl->name), "%s", name);
    }
    close_file();
    if (why != (ui_text_id_t)0) {
        lc_slot_free(sl);
    }
    return why;
}

/**
 * @brief The refusal the panel shows.
 * @param id    The text.
 * @param name  The file it names.
 */
static void say(ui_text_id_t id, const char *name)
{
    lc.msg = id;
    snprintf(lc.msg_name, sizeof(lc.msg_name), "%s", name);
}

/**
 * @brief Put @p name in slot @p f: loaded first, then the slot's file
 *        freed and replaced.  A refused file leaves every slot as it was
 *        and the panel says why.
 * @param f     The slot, 1 to LC_FILES - 1.
 * @param name  The file.
 * @param ent   Its entry in the list, for the date; or NULL.
 * @return true when it took the slot.
 */
bool lc_place(int f, const char *name, const log_viewer_file_t *ent)
{
    const bool off = lc.slot[f].off;
    const ui_text_id_t why = load(name);
    if (why != (ui_text_id_t)0) {
        say(why, name);
        return false;
    }
    lc_slot_free(&lc.slot[f]);
    lc.slot[f] = g_new;
    memset(&g_new, 0, sizeof(g_new));
    lc.slot[f].off = off;
    set_date(&lc.slot[f], ent);
    lc.slot[f].differ = differ(f);
    lc.msg = TX_COUNT;
    return true;
}

/** @brief Slot 0 takes the open file: its name, date, `info` cell and
 *         first `set (V)`, read from the card. */
void lc_take_reference(void)
{
    lc_slot_t *sl = &lc.slot[0];
    lc_slot_free(sl);
    sl->used = true;
    snprintf(sl->name, sizeof(sl->name), "%s", s.name);
    log_source_t src;
    if (open_file(s.name, &src)) {
        sl->has_info = log_info_read(&src, s.an.delimiter, &sl->info);
        close_file();
    }
    read_set(&s.an, sl);
    const log_viewer_file_t *ent = NULL;
    for (int i = 0; i < s.n_files; ++i) {
        if (strcmp(s.files[i].name, s.name) == 0) {
            ent = &s.files[i];
        }
    }
    set_date(sl, ent);
    for (int k = 0; k < LOG_MAX_SERIES; ++k) {
        sl->map[k] = k;
    }
}

void lc_sync(void)
{
    /* The view's data was loaded again: a press held across it belongs to
     * the picture that was, and its release acts on nothing. */
    lc.press = LC_PRESS_NONE;
    if (!lg_on()) {
        lc_clear();
        return;
    }
    if (!lc.slot[0].used) {
        return;
    }
    /* The reference's columns changed: each file loaded again with them. */
    for (int f = 1; f < LC_FILES; ++f) {
        if (!lc.slot[f].used) {
            continue;
        }
        char name[LOG_VIEWER_NAME_MAX];
        char date[sizeof(lc.slot[f].date)];
        snprintf(name, sizeof(name), "%s", lc.slot[f].name);
        snprintf(date, sizeof(date), "%s", lc.slot[f].date);
        if (lc_place(f, name, NULL)) {
            snprintf(lc.slot[f].date, sizeof(lc.slot[f].date), "%s", date);
        } else {
            lc_slot_free(&lc.slot[f]);
        }
    }
    if (lc.qty < lg_k0() || lc.qty >= s.data.n_fields) {
        lc.qty = lc_first_qty();
    }
    lc_scale();
}

void lc_forget(const char *dir, const char *name)
{
    if (dir == NULL || name == NULL || !fm_same_path(dir, s.open_dir)) {
        return;
    }
    if (lc.slot[0].used && strcmp(lc.slot[0].name, name) == 0) {
        lc_clear();
        return;
    }
    for (int f = 1; f < LC_FILES; ++f) {
        if (lc.slot[f].used && strcmp(lc.slot[f].name, name) == 0) {
            lc_slot_free(&lc.slot[f]);
            lc_scale();
        }
    }
}

/* --- the public view, for the tests and the renderer -------------------- */

int log_compare_files(void)
{
    return lc_shown() ? lc_others() + 1 : 0;
}

const char *log_compare_name(int f)
{
    return (f >= 0 && f < LC_FILES && lc.slot[f].used) ? lc.slot[f].name : "";
}

bool log_compare_off(int f)
{
    return f >= 0 && f < LC_FILES && lc.slot[f].used && lc.slot[f].off;
}

unsigned log_compare_differ(int f)
{
    return (f > 0 && f < LC_FILES && lc.slot[f].used) ? lc.slot[f].differ : 0u;
}

bool log_compare_panel_open(void)
{
    return lc.panel && lg_on();
}

int log_compare_picking(void)
{
    return log_compare_panel_open() ? lc.picking : -1;
}

int log_compare_pick_count(void)
{
    return (log_compare_picking() >= 0) ? lc.n_pick : 0;
}

const char *log_compare_pick_name(int r)
{
    if (log_compare_picking() < 0 || r < 0 || r >= lc.n_pick) {
        return "";
    }
    switch (lc.pick[r].kind) {
    case LC_PICK_NONE:  return TR(LOG_CMP_NONE);
    case LC_PICK_NEWER: return TR(LOG_CMP_NEWER);
    case LC_PICK_OLDER: return TR(LOG_CMP_OLDER);
    default:            return lc.files[lc.pick[r].index].name;
    }
}

int log_compare_pick_scroll(void)
{
    return lc.pick_scroll;
}

int log_compare_quantity(void)
{
    return lc_shown() ? lc.qty : -1;
}

bool log_compare_matched(float *lo, float *hi)
{
    if (!lc_shown() || !lc.matched) {
        return false;
    }
    if (lo != NULL) {
        *lo = lc.mlo;
    }
    if (hi != NULL) {
        *hi = lc.mhi;
    }
    return true;
}

int log_compare_x_px(float x)
{
    return lc_x_px(x);
}

int log_compare_y_px(float v)
{
    return lc_y_px(v);
}

gfx_color_t log_compare_color(int f)
{
    return lc_color(f);
}

bool log_compare_pattern_on(int f, int x)
{
    return lc_pattern_on(f, x);
}

unsigned log_compare_row_bits(int f, int i)
{
    return lc_row_bits(f, i);
}

float log_compare_value_at_cursor(int f)
{
    if (!lc_shown() || f < 0 || f >= LC_FILES || !lc.slot[f].used) {
        return NAN;
    }
    return lc_measured(f,
                       (f == 0) ? s.cursor : lc_row_near(f, lc_cursor_x()));
}

const char *log_compare_message(char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return "";
    }
    out[0] = '\0';
    const char *nm = lc.msg_name;
    switch (lc.msg) {
    case TX_LOG_CANNOT_OPEN:
        snprintf(out, n, TR(LOG_CANNOT_OPEN), nm);
        break;
    case TX_LOG_CMP_OTHER_KIND:
        snprintf(out, n, TR(LOG_CMP_OTHER_KIND), nm);
        break;
    case TX_LOG_CMP_NO_MEMORY:
        snprintf(out, n, TR(LOG_CMP_NO_MEMORY), nm);
        break;
    case TX_LOG_CMP_TOO_LONG:
        snprintf(out, n, TR(LOG_CMP_TOO_LONG), nm);
        break;
    case TX_LOG_CMP_UNITS:
        snprintf(out, n, TR(LOG_CMP_UNITS), nm, lc.msg_col);
        break;
    default:
        break;
    }
    return out;
}
