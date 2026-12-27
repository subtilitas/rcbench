/**
 * @file
 * @brief A file's rows for the figures (log_fig.h): the columns found by
 *        name, one walk over the rows, each row's trace and direction, and
 *        the matched range of several runs.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_fig.h"

#include <ctype.h>
#include <math.h>
#include <string.h>

#include "log_fields.h"
#include "log_marks.h"
#include "log_numbers.h"

/* ------------------------------------------------------------- reading */

/** @brief The columns one walk reads, -1 for one the file lacks. */
typedef struct {
    int pulse;       /**< pulse, or ATEST's command         */
    int cur;         /**< current                           */
    int ang;         /**< angle                             */
    int volt;        /**< voltage                           */
    int set;         /**< ATEST: set                        */
    int travel;      /**< ATEST: travel                     */
    int travel_ang;  /**< ATEST: travel angle               */
    int free_a;      /**< LIMIT: free                       */
    int end_us;      /**< LIMIT: end point                  */
    int step;        /**< ATEST: step                       */
    int phase;       /**< ATEST: phase                      */
    int test;        /**< ATEST: test                       */
    int side;        /**< LIMIT: side                       */
    int state;       /**< LIMIT: state                      */
    int search;      /**< LIMIT: search                     */
    int meter;       /**< ATEST: meter                      */
    int angle_src;   /**< ATEST: angle source               */
    int info;        /**< the `info` cell's column          */
} cols_t;

/** @brief The factors that take a numeric column's unit to the unit the
 *         figures are in (A, V, us, °, ms). */
typedef struct {
    double pulse;       /**< pulse, command: to us        */
    double cur;         /**< current: to A                */
    double ang;         /**< angle: to °                  */
    double volt;        /**< voltage: to V                */
    double set;         /**< set: to V                    */
    double travel;      /**< travel: to ms                */
    double travel_ang;  /**< travel angle: to ms          */
    double free_a;      /**< free: to A                   */
    double end_us;      /**< end point: to us             */
} cols_scale_t;

/** @brief The walk's state. */
typedef struct {
    log_fig_run_t *run;       /**< the run filled                       */
    const log_analysis_t *an; /**< the file's analysis                  */
    cols_t c;                 /**< its columns                          */
    cols_scale_t k;           /**< their units' factors to the figures' */
    double t_scale;           /**< the time column's unit in s          */
    double t0;                /**< the first row's time                 */
    bool t0_set;              /**< t0 is read                           */
    char meter[sizeof(((log_info_t *)0)->meter)];  /**< ATEST's `meter` */
    char angle[sizeof(((log_info_t *)0)->angle)];  /**< its angle source */
} walk_t;

/**
 * @brief Whether column name @p col ends in a space and @p word, case
 *        folded.
 * @param col   The column's name.
 * @param word  The word.
 * @return true when column name @p col ends in a space and @p word, case
 *         folded.
 */
static bool ends_in(const char *col, const char *word)
{
    const size_t nc = strlen(col);
    const size_t nw = strlen(word);
    if (nc <= nw || col[nc - nw - 1] != ' ') {
        return false;
    }
    for (size_t i = 0; i < nw; ++i) {
        if (tolower((unsigned char)col[nc - nw + i])
            != tolower((unsigned char)word[i])) {
            return false;
        }
    }
    return true;
}

/**
 * @brief A numeric column by its name; without it numeric, the first
 *        numeric column whose name ends in ` <name>` (`ch1 current`).
 * @param an    The analysis.
 * @param name  The name.
 * @return its index, -1 for none.
 */
static int numeric_col(const log_analysis_t *an, const char *name)
{
    const int c = log_fields_find(an, name, true);
    if (c >= 0) {
        return c;
    }
    for (int k = 0; k < an->n_columns && k < LOG_MAX_COLUMNS; ++k) {
        if (k != an->time_index && an->columns[k].numeric
            && ends_in(an->columns[k].name, name)) {
            return k;
        }
    }
    return -1;
}

/** @brief A unit a figure's column may be written in, and its factor to
 *         the figures' unit. */
typedef struct {
    const char *name;  /**< the unit as written                 */
    double factor;     /**< what one of it is in the base unit  */
} unit_t;

/** @brief Current, to A. */
static const unit_t k_amp[] = { { "", 1.0 },    { "A", 1.0 },
                                { "mA", 1e-3 }, { "uA", 1e-6 },
                                { "\xC2\xB5" "A", 1e-6 },
                                { "\xCE\xBC" "A", 1e-6 }, { NULL, 0.0 } };
/** @brief Voltage, to V. */
static const unit_t k_volt[] = { { "", 1.0 },    { "V", 1.0 },
                                 { "mV", 1e-3 }, { "kV", 1e3 },
                                 { NULL, 0.0 } };
/** @brief A pulse, to us. */
static const unit_t k_us[] = { { "", 1.0 },   { "us", 1.0 },
                               { "\xC2\xB5" "s", 1.0 },
                               { "\xCE\xBC" "s", 1.0 }, { "ms", 1e3 },
                               { NULL, 0.0 } };
/** @brief A travel time, to ms. */
static const unit_t k_ms[] = { { "", 1.0 },   { "ms", 1.0 },
                               { "s", 1e3 },  { "us", 1e-3 },
                               { "\xC2\xB5" "s", 1e-3 },
                               { "\xCE\xBC" "s", 1e-3 }, { NULL, 0.0 } };
/** @brief An angle, to °. */
static const unit_t k_deg[] = { { "", 1.0 }, { "deg", 1.0 },
                                { "\xC2\xB0", 1.0 }, { NULL, 0.0 } };

/**
 * @brief Take column @p *col's unit to the figures' unit: its factor into
 *        @p *factor, or @p *col set to -1 for a unit @p units does not hold
 *        or a column whose cells carry more than one unit.
 * @param an      The analysis.
 * @param col     The column; -1 for none, left so.
 * @param factor  Takes the factor; 1 for no column.
 * @param units   The units the figure takes.
 */
static void unit_of(const log_analysis_t *an, int *col, double *factor,
                    const unit_t *units)
{
    *factor = 1.0;
    if (*col < 0 || *col >= an->n_columns || *col >= LOG_MAX_COLUMNS) {
        return;
    }
    const log_column_t *c = &an->columns[*col];
    if (!c->mixed_units) {
        for (const unit_t *u = units; u->name != NULL; ++u) {
            if (strcmp(c->unit, u->name) == 0) {
                *factor = u->factor;
                return;
            }
        }
    }
    *col = -1;
}

/**
 * @brief The cell of column @p c, "" for a column the row or file lacks.
 * @param cells  The row's cells.
 * @param n      How many.
 * @param c      The column.
 * @return the cell.
 */
static const char *cell(const char *const *cells, int n, int c)
{
    return (c >= 0 && c < n) ? cells[c] : "";
}

/**
 * @brief A cell as a number in the file's convention.
 * @param w  The walk.
 * @param s  The cell.
 * @return the number; NAN for an empty cell or one that is no number.
 */
static double num_d(const walk_t *w, const char *s)
{
    double d = 0.0;
    if (s[0] == '\0' || !log_parse_with(s, w->an->convention, &d, NULL, 0)) {
        return NAN;
    }
    return d;
}

/**
 * @brief A cell as a number in the file's convention, as a float.
 * @param w  The walk.
 * @param s  The cell.
 * @return the number; NAN for an empty cell or one that is no number.
 */
static float num(const walk_t *w, const char *s)
{
    return (float)num_d(w, s);
}

/**
 * @brief The index of @p s in @p words, case folded.
 * @param s      The cell.
 * @param words  The words, NULL ended.
 * @return 1 for the first word, 0 for none.
 */
static uint8_t word_of(const char *s, const char *const *words)
{
    for (uint8_t k = 0; words[k] != NULL; ++k) {
        size_t i = 0;
        while (s[i] != '\0' && words[k][i] != '\0'
               && toupper((unsigned char)s[i]) == words[k][i]) {
            ++i;
        }
        if (s[i] == '\0' && words[k][i] == '\0') {
            return (uint8_t)(k + 1u);
        }
    }
    return 0u;
}

/** @brief The words of `phase`, in log_fig_phase_t order from 1. */
static const char *const k_phase[] = { "SET", "SETTLE", "IDLE", "MOVE",
                                       "HOLD", NULL };
/** @brief The words of `state`. */
static const char *const k_state[] = { "BASE", "FREE", "BOUND", NULL };
/** @brief The words of `side`. */
static const char *const k_side[] = { "LOW", "HIGH", NULL };

/**
 * @brief Copy the first non-empty cell of a text column into @p out.
 * @param out  The copy; left alone once set.
 * @param n    Its size.
 * @param s    The cell.
 */
static void keep_text(char *out, size_t n, const char *s)
{
    if (out[0] == '\0' && s[0] != '\0') {
        log_info_clean(out, n, s);
    }
}

/**
 * @brief Take one row (log_row_fn).
 * @param ctx    The walk.
 * @param row    The row's index.
 * @param cells  Its cells.
 * @param n      How many.
 * @return false past LOG_FIG_ROWS, which sets cut.
 */
static bool take_row(void *ctx, int row, const char *const *cells, int n)
{
    walk_t *w = (walk_t *)ctx;
    log_fig_run_t *r = w->run;
    if (row >= LOG_FIG_ROWS) {
        r->cut = true;
        return false;
    }
    if (row == 0 && w->c.info >= 0) {
        r->has_info = log_info_parse(cell(cells, n, w->c.info), &r->info);
    }
    log_fig_row_t *o = &r->row[row];
    o->t = NAN;
    if (r->has_time) {
        /* In double until the first row's time is taken off: a time of
         * the wall clock (1.7e9s) keeps its intervals. */
        const double t = num_d(w, cell(cells, n, w->an->time_index));
        if (isfinite(t)) {
            if (!w->t0_set) {
                w->t0 = t * w->t_scale;
                w->t0_set = true;
            }
            o->t = (float)(t * w->t_scale - w->t0);
        }
    }
    o->pulse = (float)(num_d(w, cell(cells, n, w->c.pulse)) * w->k.pulse);
    o->cur = (float)(num_d(w, cell(cells, n, w->c.cur)) * w->k.cur);
    o->ang = (float)(num_d(w, cell(cells, n, w->c.ang)) * w->k.ang);
    o->volt = (float)(num_d(w, cell(cells, n, w->c.volt)) * w->k.volt);
    o->set = (float)(num_d(w, cell(cells, n, w->c.set)) * w->k.set);
    o->travel = (float)(num_d(w, cell(cells, n, w->c.travel)) * w->k.travel);
    o->travel_ang = (float)(num_d(w, cell(cells, n, w->c.travel_ang)) * w->k.travel_ang);
    o->free_a = (float)(num_d(w, cell(cells, n, w->c.free_a)) * w->k.free_a);
    o->end_us = (float)(num_d(w, cell(cells, n, w->c.end_us)) * w->k.end_us);
    const float step = num(w, cell(cells, n, w->c.step));
    o->step = (isfinite(step) && step >= 1.0f && step < 32767.0f)
                  ? (int16_t)step : 0;
    const float search = num(w, cell(cells, n, w->c.search));
    o->search = (isfinite(search) && search >= 1.0f && search < 255.0f)
                    ? (uint8_t)search : 0u;
    o->phase = word_of(cell(cells, n, w->c.phase), k_phase);
    o->state = word_of(cell(cells, n, w->c.state), k_state);
    o->side = word_of(cell(cells, n, w->c.side), k_side);
    const char *test = cell(cells, n, w->c.test);
    static const char *const k_test[] = { "STEP", "BROWN-OUT", NULL };
    const uint8_t tw = word_of(test, k_test);
    o->test = tw != 0u ? tw
                       : (test[0] != '\0' ? (uint8_t)LOG_FIG_TEST_OTHER : 0u);
    keep_text(w->meter, sizeof(w->meter), cell(cells, n, w->c.meter));
    keep_text(w->angle, sizeof(w->angle), cell(cells, n, w->c.angle_src));
    o->seg = -1;
    o->dir = LOG_FIG_DIR_NONE;
    r->rows = row + 1;
    return true;
}

/**
 * @brief LIMIT: the rows of the first search that are not BOUND, a trace a
 *        side.
 * @param r  The run.
 */
static void segs_limit(log_fig_run_t *r)
{
    int s0 = 256;
    for (int i = 0; i < r->rows; ++i) {
        if (r->row[i].search > 0 && r->row[i].search < s0) {
            s0 = r->row[i].search;
        }
    }
    for (int i = 0; i < r->rows; ++i) {
        log_fig_row_t *o = &r->row[i];
        const bool first = s0 == 256 || o->search == s0;
        if (first && o->state != LOG_FIG_ST_BOUND && isfinite(o->pulse)) {
            o->seg = (int16_t)o->side;
        }
    }
}

/**
 * @brief SERVO: each row's direction, and a trace a run of one direction.
 * @param r  The run.
 */
static void segs_servo(log_fig_run_t *r)
{
    uint8_t dir = LOG_FIG_DIR_NONE;
    int16_t seg = -1;
    float last = NAN;
    for (int i = 0; i < r->rows; ++i) {
        log_fig_row_t *o = &r->row[i];
        if (isfinite(o->pulse)) {
            if (isfinite(last) && o->pulse != last) {
                const uint8_t d = o->pulse > last ? LOG_FIG_DIR_RISE
                                                  : LOG_FIG_DIR_FALL;
                if (d != dir && seg < INT16_MAX) {
                    ++seg;
                }
                dir = d;
            }
            last = o->pulse;
        }
        o->dir = dir;
        o->seg = dir != LOG_FIG_DIR_NONE ? seg : (int16_t)-1;
    }
}

/**
 * @brief ATEST: a trace a run of one phase in one step.
 * @param r  The run.
 */
static void segs_atest(log_fig_run_t *r)
{
    int16_t seg = -1;
    for (int i = 0; i < r->rows; ++i) {
        log_fig_row_t *o = &r->row[i];
        if (i == 0 || o->phase != r->row[i - 1].phase
            || o->step != r->row[i - 1].step) {
            seg = seg < INT16_MAX ? (int16_t)(seg + 1) : seg;
        }
        o->seg = o->step > 0 ? seg : (int16_t)-1;
    }
}

bool log_fig_same_set(float a, float b)
{
    if (!isfinite(a) || !isfinite(b) || fabsf(a) > 1.0e6f || fabsf(b) > 1.0e6f) {
        return false;
    }
    const long mv = lroundf(a * 1000.0f) - lroundf(b * 1000.0f);
    return mv >= -50 && mv <= 50;
}

bool log_fig_kind_ok(log_preset_id_t kind)
{
    return kind == LOG_PRESET_LIMIT || kind == LOG_PRESET_ATEST
           || kind == LOG_PRESET_SERVO;
}

log_err_t log_fig_read(log_source_t *src, const log_analysis_t *an,
                       log_preset_id_t kind, log_fig_run_t *out)
{
    if (src == NULL || an == NULL || out == NULL || !log_fig_kind_ok(kind)) {
        return LOG_ERR_ARG;
    }
    memset(out, 0, sizeof(*out));
    out->kind = kind;
    out->file_rows = an->row_count;
    if (an->row_count <= 0) {
        return LOG_ERR_NO_ROWS;
    }
    const int cap = an->row_count < LOG_FIG_ROWS ? an->row_count
                                                 : LOG_FIG_ROWS;
    out->row = (log_fig_row_t *)log_mem_alloc((size_t)cap
                                              * sizeof(log_fig_row_t));
    if (out->row == NULL) {
        return LOG_ERR_MEMORY;
    }
    static walk_t w;
    memset(&w, 0, sizeof(w));
    w.run = out;
    w.an = an;
    const bool atest = kind == LOG_PRESET_ATEST;
    const bool limit = kind == LOG_PRESET_LIMIT;
    w.c.pulse = numeric_col(an, atest ? "command" : "pulse");
    w.c.cur = numeric_col(an, "current");
    w.c.ang = log_fields_find(an, "angle", true);
    w.c.volt = numeric_col(an, "voltage");
    w.c.set = atest ? log_fields_find(an, "set", true) : -1;
    w.c.travel = atest ? log_fields_find(an, "travel", true) : -1;
    w.c.travel_ang = atest ? log_fields_find(an, "travel angle", true) : -1;
    w.c.free_a = limit ? log_fields_find(an, "free", true) : -1;
    w.c.end_us = limit ? log_fields_find(an, "end point", true) : -1;
    w.c.step = atest ? log_fields_find(an, "step", false) : -1;
    w.c.phase = atest ? log_fields_find(an, "phase", false) : -1;
    w.c.test = atest ? log_fields_find(an, "test", false) : -1;
    w.c.side = limit ? log_fields_find(an, "side", false) : -1;
    w.c.state = limit ? log_fields_find(an, "state", false) : -1;
    w.c.search = limit ? log_fields_find(an, "search", false) : -1;
    w.c.meter = atest ? log_fields_find(an, "meter", false) : -1;
    w.c.angle_src = atest ? log_fields_find(an, "angle source", false) : -1;
    w.c.info = log_fields_find(an, LOG_INFO_HEAD, false);
    unit_of(an, &w.c.pulse, &w.k.pulse, k_us);
    unit_of(an, &w.c.cur, &w.k.cur, k_amp);
    unit_of(an, &w.c.ang, &w.k.ang, k_deg);
    unit_of(an, &w.c.volt, &w.k.volt, k_volt);
    unit_of(an, &w.c.set, &w.k.set, k_volt);
    unit_of(an, &w.c.travel, &w.k.travel, k_ms);
    unit_of(an, &w.c.travel_ang, &w.k.travel_ang, k_ms);
    unit_of(an, &w.c.free_a, &w.k.free_a, k_amp);
    unit_of(an, &w.c.end_us, &w.k.end_us, k_us);
    out->has_angle = w.c.ang >= 0;
    out->has_time = !limit && an->time_index >= 0;
    const double sc = out->has_time ? log_time_unit_scale(an->time_unit)
                                    : 1.0;
    w.t_scale = sc > 0.0 ? sc : 1.0;
    const log_err_t err = log_csv_each_row(src, an, take_row, &w);
    if (err != LOG_OK) {
        log_fig_free(out);
        return err;
    }
    /* A time column that steps back is no time axis: log_csv_build()'s
     * rule, so the graph and the figures agree. */
    if (out->has_time && out->rows > 0
        && log_time_runs_back(&out->row[0].t, out->rows,
                              sizeof(log_fig_row_t))) {
        out->has_time = false;
    }
    if (out->info.meter[0] == '\0') {
        memcpy(out->info.meter, w.meter, sizeof(w.meter));
    }
    if (out->info.angle[0] == '\0') {
        memcpy(out->info.angle, w.angle, sizeof(w.angle));
    }
    if (limit) {
        segs_limit(out);
    } else if (atest) {
        segs_atest(out);
    } else {
        segs_servo(out);
    }
    return LOG_OK;
}

void log_fig_free(log_fig_run_t *run)
{
    if (run == NULL) {
        return;
    }
    log_mem_free(run->row);
    run->row = NULL;
    run->rows = 0;
}

/* ------------------------------------------------------------- ranges */

bool log_fig_range(const log_fig_run_t *run, float *lo, float *hi)
{
    if (run == NULL || lo == NULL || hi == NULL
        || run->kind == LOG_PRESET_ATEST) {
        return false;
    }
    bool any = false;
    for (int i = 0; i < run->rows; ++i) {
        const log_fig_row_t *o = &run->row[i];
        if (o->seg < 0 || !isfinite(o->pulse)) {
            continue;
        }
        if (!any || o->pulse < *lo) {
            *lo = o->pulse;
        }
        if (!any || o->pulse > *hi) {
            *hi = o->pulse;
        }
        any = true;
    }
    return any;
}

bool log_fig_matched(const log_fig_run_t *const *runs, int n, float *lo,
                     float *hi)
{
    if (runs == NULL || lo == NULL || hi == NULL || n < 1
        || n > LOG_FIG_FILES) {
        return false;
    }
    for (int k = 0; k < n; ++k) {
        float a = 0.0f;
        float b = 0.0f;
        if (runs[k] == NULL || !log_fig_range(runs[k], &a, &b)) {
            return false;
        }
        *lo = (k == 0 || a > *lo) ? a : *lo;
        *hi = (k == 0 || b < *hi) ? b : *hi;
    }
    return *lo <= *hi;
}
