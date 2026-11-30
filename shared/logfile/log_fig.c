/**
 * @file log_fig.c
 * @brief The figures of a LIMIT, ATEST or SERVO file (log_fig.h): the rows
 *        read once, the matched range, and each figure's value.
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

/** @brief The walk's state. */
typedef struct {
    log_fig_run_t *run;       /**< the run filled                       */
    const log_analysis_t *an; /**< the file's analysis                  */
    cols_t c;                 /**< its columns                          */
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
 * @return true when it does.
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
static float num(const walk_t *w, const char *s)
{
    double d = 0.0;
    if (s[0] == '\0' || !log_parse_with(s, w->an->convention, &d, NULL, 0)) {
        return NAN;
    }
    return (float)d;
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
        const float t = num(w, cell(cells, n, w->an->time_index));
        if (isfinite(t)) {
            if (!w->t0_set) {
                w->t0 = t * w->t_scale;
                w->t0_set = true;
            }
            o->t = (float)(t * w->t_scale - w->t0);
        }
    }
    o->pulse = num(w, cell(cells, n, w->c.pulse));
    o->cur = num(w, cell(cells, n, w->c.cur));
    o->ang = num(w, cell(cells, n, w->c.ang));
    o->volt = num(w, cell(cells, n, w->c.volt));
    o->set = num(w, cell(cells, n, w->c.set));
    o->travel = num(w, cell(cells, n, w->c.travel));
    o->travel_ang = num(w, cell(cells, n, w->c.travel_ang));
    o->free_a = num(w, cell(cells, n, w->c.free_a));
    o->end_us = num(w, cell(cells, n, w->c.end_us));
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

/* ------------------------------------------------------ the selection */

/** @brief Which rows a figure takes. */
typedef struct {
    const log_fig_run_t *run;  /**< the run                         */
    float   lo;                /**< LIMIT, SERVO: the range's start */
    float   hi;                /**< its end                         */
    uint8_t side;              /**< LIMIT: a side; 0 both            */
    uint8_t dir;               /**< SERVO: a direction; 0 both       */
    int16_t step;              /**< ATEST: the step                  */
    uint8_t phase;             /**< ATEST: a phase; 0 every one      */
} sel_t;

/**
 * @brief Whether row @p i is among a selection's rows.
 * @param s  The selection.
 * @param i  The row.
 * @return true when it is.
 */
static bool picked(const sel_t *s, int i)
{
    const log_fig_row_t *o = &s->run->row[i];
    if (s->step > 0) {
        return o->step == s->step && (s->phase == 0u || o->phase == s->phase);
    }
    return o->seg >= 0 && o->pulse >= s->lo && o->pulse <= s->hi
           && (s->side == 0u || o->side == s->side)
           && (s->dir == 0u || o->dir == s->dir);
}

/** @brief The column a statistic is of. */
typedef enum { V_CUR = 0, V_ANG, V_VOLT, V_TRAVEL, V_TRAVEL_ANG } val_t;

/**
 * @brief Row @p o's value of column @p v.
 * @param o  The row.
 * @param v  The column.
 * @return the value, NAN without one.
 */
static float val(const log_fig_row_t *o, val_t v)
{
    switch (v) {
    case V_ANG:        return o->ang;
    case V_VOLT:       return o->volt;
    case V_TRAVEL:     return o->travel;
    case V_TRAVEL_ANG: return o->travel_ang;
    default:           return o->cur;
    }
}

/**
 * @brief The mean or the largest value of a selection's rows.
 * @param s     The selection.
 * @param v     The column.
 * @param peak  true for the largest, false for the mean.
 * @param out   Takes it.
 * @return false without a row with a value.
 */
static bool stat(const sel_t *s, val_t v, bool peak, float *out)
{
    double sum = 0.0;
    float best = 0.0f;
    int n = 0;
    for (int i = 0; i < s->run->rows; ++i) {
        const float x = val(&s->run->row[i], v);
        if (!picked(s, i) || !isfinite(x)) {
            continue;
        }
        best = (n == 0 || x > best) ? x : best;
        sum += x;
        ++n;
    }
    if (n == 0) {
        return false;
    }
    *out = peak ? best : (float)(sum / n);
    return true;
}

/** @brief A bin's width and count over [lo, hi]. */
typedef struct {
    float w;  /**< width, us */
    int   n;  /**< bins      */
} bins_t;

/**
 * @brief The bins over [@p lo, @p hi]: LOG_FIG_BIN_US wide, at most
 *        LOG_FIG_BINS of them.
 * @param lo  The start.
 * @param hi  The end.
 * @return the bins.
 */
static bins_t bins_of(float lo, float hi)
{
    bins_t b = { LOG_FIG_BIN_US, (int)floorf((hi - lo) / LOG_FIG_BIN_US) + 1 };
    if (b.n > LOG_FIG_BINS) {
        b.w = (hi - lo) / (float)(LOG_FIG_BINS - 1);
        b.n = LOG_FIG_BINS;
    }
    return b;
}

/** @brief A bin's sums, of one selection at a time. */
static double s_sum[2][LOG_FIG_BINS];
static int    s_cnt[2][LOG_FIG_BINS];  /**< its rows */

/**
 * @brief Sum a selection's values bin by bin into slot @p k.
 * @param s  The selection.
 * @param v  The column.
 * @param b  The bins.
 * @param k  The slot, 0 or 1.
 */
static void bin_fill(const sel_t *s, val_t v, bins_t b, int k)
{
    memset(s_sum[k], 0, sizeof(s_sum[k]));
    memset(s_cnt[k], 0, sizeof(s_cnt[k]));
    for (int i = 0; i < s->run->rows; ++i) {
        const log_fig_row_t *o = &s->run->row[i];
        const float x = val(o, v);
        if (!picked(s, i) || !isfinite(x)) {
            continue;
        }
        int j = (int)floorf((o->pulse - s->lo) / b.w);
        j = j < 0 ? 0 : (j >= b.n ? b.n - 1 : j);
        s_sum[k][j] += x;
        ++s_cnt[k][j];
    }
}

/**
 * @brief The mean of the bins' means of a selection.
 * @param s    The selection.
 * @param v    The column.
 * @param out  Takes it.
 * @return false without a row with a value.
 */
static bool bin_mean(const sel_t *s, val_t v, float *out)
{
    const bins_t b = bins_of(s->lo, s->hi);
    bin_fill(s, v, b, 0);
    double sum = 0.0;
    int n = 0;
    for (int j = 0; j < b.n; ++j) {
        if (s_cnt[0][j] > 0) {
            sum += s_sum[0][j] / s_cnt[0][j];
            ++n;
        }
    }
    if (n == 0) {
        return false;
    }
    *out = (float)(sum / n);
    return true;
}

/**
 * @brief The hysteresis of a SERVO selection: the rising less the falling
 *        mean angle of each bin that holds both.
 * @param s     The selection; its dir is set here.
 * @param peak  true for the largest, false for the mean.
 * @param out   Takes it.
 * @return false without a bin that holds both directions.
 */
static bool hysteresis(sel_t s, bool peak, float *out)
{
    const bins_t b = bins_of(s.lo, s.hi);
    s.dir = LOG_FIG_DIR_RISE;
    bin_fill(&s, V_ANG, b, 0);
    s.dir = LOG_FIG_DIR_FALL;
    bin_fill(&s, V_ANG, b, 1);
    double sum = 0.0;
    float best = 0.0f;
    int n = 0;
    for (int j = 0; j < b.n; ++j) {
        if (s_cnt[0][j] > 0 && s_cnt[1][j] > 0) {
            const float d = fabsf((float)(s_sum[0][j] / s_cnt[0][j]
                                          - s_sum[1][j] / s_cnt[1][j]));
            best = d > best ? d : best;
            sum += d;
            ++n;
        }
    }
    if (n == 0) {
        return false;
    }
    *out = peak ? best : (float)(sum / n);
    return true;
}

/**
 * @brief The current noise of a selection: the RMS of each row's current
 *        less the mean of the LOG_FIG_NOISE_ROWS rows centered on it, for
 *        rows whose whole window lies in one trace.
 * @param s    The selection.
 * @param out  Takes it.
 * @return false without such a row.
 */
static bool noise(const sel_t *s, float *out)
{
    const int h = LOG_FIG_NOISE_ROWS / 2;
    const log_fig_row_t *row = s->run->row;
    double sum = 0.0;
    int n = 0;
    for (int i = h; i + h < s->run->rows; ++i) {
        if (!picked(s, i) || row[i].seg < 0 || !isfinite(row[i].cur)) {
            continue;
        }
        double m = 0.0;
        bool whole = true;
        for (int k = i - h; k <= i + h && whole; ++k) {
            whole = row[k].seg == row[i].seg && isfinite(row[k].cur);
            m += row[k].cur;
        }
        if (whole) {
            const double r = row[i].cur - m / LOG_FIG_NOISE_ROWS;
            sum += r * r;
            ++n;
        }
    }
    if (n == 0) {
        return false;
    }
    *out = (float)sqrt(sum / n);
    return true;
}

/** @brief A least-squares line's sums. */
typedef struct {
    double n;    /**< rows                         */
    double sx;   /**< the sum of the pulses        */
    double sy;   /**< the sum of the angles        */
    double sxx;  /**< the sum of the pulses' squares */
    double sxy;  /**< the sum of pulse times angle */
    float  xlo;  /**< the lowest pulse fitted      */
    float  xhi;  /**< the highest                  */
} line_t;

/**
 * @brief The line of the angle over the pulse through a selection's rows.
 * @param s     The selection.
 * @param g     Takes the slope, degrees a us.
 * @param a     Takes the angle at pulse 0.
 * @param span  Takes the line's angle range over the pulses fitted; NULL
 *              when not wanted.
 * @return false for fewer than 2 rows or one pulse only.
 */
static bool line(const sel_t *s, double *g, double *a, double *span)
{
    line_t l = { 0 };
    for (int i = 0; i < s->run->rows; ++i) {
        const log_fig_row_t *o = &s->run->row[i];
        if (!picked(s, i) || !isfinite(o->ang)) {
            continue;
        }
        l.xlo = (l.n == 0 || o->pulse < l.xlo) ? o->pulse : l.xlo;
        l.xhi = (l.n == 0 || o->pulse > l.xhi) ? o->pulse : l.xhi;
        l.n += 1.0;
        l.sx += o->pulse;
        l.sy += o->ang;
        l.sxx += (double)o->pulse * o->pulse;
        l.sxy += (double)o->pulse * o->ang;
    }
    const double d = l.n * l.sxx - l.sx * l.sx;
    if (l.n < 2.0 || !(l.xhi > l.xlo) || d <= 0.0) {
        return false;
    }
    *g = (l.n * l.sxy - l.sx * l.sy) / d;
    *a = (l.sy - *g * l.sx) / l.n;
    if (span != NULL) {
        *span = fabs(*g * ((double)l.xhi - l.xlo));
    }
    return true;
}

/**
 * @brief A selection's deviation from its line: the largest or the RMS,
 *        in degrees or in % of the span.
 * @param s    The selection.
 * @param rms  true for the RMS, false for the largest.
 * @param pct  true for % of the span.
 * @param out  Takes it.
 * @return false without a line, or with a span of 0 for @p pct.
 */
static bool deviation(const sel_t *s, bool rms, bool pct, float *out)
{
    double g = 0.0;
    double a = 0.0;
    double span = 0.0;
    if (!line(s, &g, &a, &span) || (pct && !(span > 0.0))) {
        return false;
    }
    double sum = 0.0;
    double best = 0.0;
    int n = 0;
    for (int i = 0; i < s->run->rows; ++i) {
        const log_fig_row_t *o = &s->run->row[i];
        if (!picked(s, i) || !isfinite(o->ang)) {
            continue;
        }
        const double r = fabs(o->ang - (a + g * o->pulse));
        best = r > best ? r : best;
        sum += r * r;
        ++n;
    }
    double v = rms ? sqrt(sum / n) : best;
    *out = (float)(pct ? 100.0 * v / span : v);
    return true;
}

/* ------------------------------------------------------- LIMIT's sides */

/**
 * @brief A LIMIT side's free current: its last `free (A)` in the first
 *        search.
 * @param r     The run.
 * @param side  The side.
 * @param out   Takes it.
 * @return false without one.
 */
static bool free_of(const log_fig_run_t *r, uint8_t side, float *out)
{
    bool ok = false;
    int s0 = 0;
    for (int i = 0; i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        s0 = (s0 == 0 || (o->search > 0 && o->search < s0)) ? o->search : s0;
    }
    for (int i = 0; i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        if (o->side == side && o->search == s0 && isfinite(o->free_a)) {
            *out = o->free_a;
            ok = true;
        }
    }
    return ok;
}

/**
 * @brief A LIMIT side's first BOUND row of its first search.
 * @param r     The run.
 * @param side  The side.
 * @return the row, -1 when the side did not bind.
 */
static int bound_of(const log_fig_run_t *r, uint8_t side)
{
    int s0 = 0;
    for (int i = 0; i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        s0 = (s0 == 0 || (o->search > 0 && o->search < s0)) ? o->search : s0;
    }
    for (int i = 0; i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        if (o->side == side && o->search == s0
            && o->state == LOG_FIG_ST_BOUND && isfinite(o->pulse)) {
            return i;
        }
    }
    return -1;
}

/* ----------------------------------------------------- SERVO's reversals */

/**
 * @brief A SERVO run's period or reversal peak.
 * @param r     The run.
 * @param peak  true for the reversal peak, false for the period.
 * @param out   Takes it.
 * @return false without a time column, with fewer than 2 reversals (the
 *         period) or none (the peak).
 */
static bool reversals(const log_fig_run_t *r, bool peak, float *out)
{
    if (!r->has_time) {
        return false;
    }
    float first = NAN;
    float last = NAN;
    int n = 0;
    double sum = 0.0;
    for (int i = 1; i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        if (r->row[i - 1].dir == LOG_FIG_DIR_NONE || o->dir == r->row[i - 1].dir
            || !isfinite(o->t)) {
            continue;
        }
        first = n == 0 ? o->t : first;
        last = o->t;
        ++n;
        float best = NAN;
        for (int k = i; k < r->rows && isfinite(r->row[k].t)
                        && r->row[k].t < o->t + LOG_FIG_REVERSAL_S; ++k) {
            const float c = r->row[k].cur;
            best = (isfinite(c) && !(c <= best)) ? c : best;
        }
        sum += isfinite(best) ? best : 0.0;
    }
    if (peak) {
        if (n == 0) {
            return false;
        }
        *out = (float)(sum / n);
        return true;
    }
    if (n < 2) {
        return false;
    }
    *out = 2.0f * (last - first) / (float)(n - 1);
    return true;
}

/* ------------------------------------------------------ ATEST's moves */

/** @brief An AUTOMATIC TEST step's moves, summed. */
typedef struct {
    int    moves;     /**< moves                              */
    int    timed;     /**< of them with a travel              */
    double travel;    /**< the travels' sum, ms               */
    float  longest;   /**< the longest travel, ms             */
    int    angled;    /**< moves with an angle travel         */
    double angle_ms;  /**< their sum, ms                      */
    int    sped;      /**< moves with a speed                 */
    double speed;     /**< the speeds' sum, s/60°             */
} moves_t;

/**
 * @brief Sum the moves of step @p step.
 * @param r     The run.
 * @param step  The step.
 * @param m     Takes the sums.
 */
static void moves_of(const log_fig_run_t *r, int16_t step, moves_t *m)
{
    memset(m, 0, sizeof(*m));
    float before = NAN;
    int i = 0;
    while (i < r->rows) {
        const log_fig_row_t *o = &r->row[i];
        if (o->step != step || o->phase != LOG_FIG_PH_MOVE) {
            before = isfinite(o->ang) ? o->ang : before;
            ++i;
            continue;
        }
        float travel = NAN;
        float tang = NAN;
        float end = NAN;
        bool held = false;
        for (; i < r->rows && r->row[i].step == step; ++i) {
            const log_fig_row_t *q = &r->row[i];
            if (q->phase == LOG_FIG_PH_HOLD) {
                held = true;
            } else if (q->phase != LOG_FIG_PH_MOVE || held) {
                break;
            }
            travel = isfinite(travel) ? travel : q->travel;
            tang = isfinite(tang) ? tang : q->travel_ang;
            end = isfinite(q->ang) ? q->ang : end;
        }
        ++m->moves;
        if (isfinite(travel)) {
            ++m->timed;
            m->travel += travel;
            m->longest = travel > m->longest ? travel : m->longest;
        }
        if (isfinite(tang)) {
            ++m->angled;
            m->angle_ms += tang;
            const float span = fabsf(end - before);
            if (isfinite(span) && span >= LOG_FIG_SPAN_MIN) {
                ++m->sped;
                m->speed += tang / 1000.0 * 60.0 / span;
            }
        }
        before = end;
    }
}

/**
 * @brief The step an AUTOMATIC TEST's figure is of: the first row of the
 *        test word whose set voltage lies within 0.05V of the key's.
 * @param r     The run.
 * @param key   The key.
 * @return the step's number, 0 for none.
 */
static int16_t step_of(const log_fig_run_t *r, const log_fig_step_t *key)
{
    for (int i = 0; key != NULL && i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        if (o->step > 0 && o->test == key->test && isfinite(o->set)
            && fabsf(o->set - key->set) <= 0.05f) {
            return o->step;
        }
    }
    return 0;
}

/**
 * @brief An AUTOMATIC TEST's figure.
 * @param r    The run.
 * @param id   The figure.
 * @param key  Its step.
 * @param out  Takes it.
 * @return false when the step or the figure's rows are missing.
 */
static bool atest_value(const log_fig_run_t *r, log_fig_id_t id,
                        const log_fig_step_t *key, float *out)
{
    sel_t s = { .run = r, .step = step_of(r, key) };
    if (s.step == 0) {
        return false;
    }
    moves_t m;
    switch (id) {
    case LOG_FIG_STEP:
        *out = (float)s.step;
        return true;
    case LOG_FIG_IDLE_CUR:
    case LOG_FIG_IDLE_NOISE:
        s.phase = LOG_FIG_PH_IDLE;
        return id == LOG_FIG_IDLE_CUR ? stat(&s, V_CUR, false, out)
                                      : noise(&s, out);
    case LOG_FIG_MOVE_CUR:
    case LOG_FIG_MOVE_PEAK:
        s.phase = LOG_FIG_PH_MOVE;
        return stat(&s, V_CUR, id == LOG_FIG_MOVE_PEAK, out);
    case LOG_FIG_HOLD_CUR:
        s.phase = LOG_FIG_PH_HOLD;
        return stat(&s, V_CUR, false, out);
    default:
        break;
    }
    moves_of(r, s.step, &m);
    switch (id) {
    case LOG_FIG_TRAVEL_MEAN:
        *out = m.timed > 0 ? (float)(m.travel / m.timed) : 0.0f;
        return m.timed > 0;
    case LOG_FIG_TRAVEL_MAX:
        *out = m.longest;
        return m.timed > 0;
    case LOG_FIG_TRAVEL_ANG:
        *out = m.angled > 0 ? (float)(m.angle_ms / m.angled) : 0.0f;
        return m.angled > 0;
    case LOG_FIG_SPEED:
        *out = m.sped > 0 ? (float)(m.speed / m.sped) : 0.0f;
        return m.sped > 0;
    case LOG_FIG_UNTIMED:
        *out = (float)(m.moves - m.timed);
        return m.moves > 0;
    default:
        return false;
    }
}

/* ---------------------------------------------------------- the figure */

bool log_fig_value(const log_fig_run_t *run, log_fig_id_t id,
                   const log_fig_step_t *step, float lo, float hi,
                   float *out)
{
    if (run == NULL || out == NULL || run->row == NULL || run->rows <= 0) {
        return false;
    }
    if (run->kind == LOG_PRESET_ATEST) {
        return atest_value(run, id, step, out);
    }
    const bool limit = run->kind == LOG_PRESET_LIMIT;
    sel_t s = { .run = run, .lo = lo, .hi = hi };
    const bool ranged = lo <= hi;
    double g = 0.0;
    double a = 0.0;
    int b = -1;
    switch (id) {
    case LOG_FIG_FREE_LOW:
    case LOG_FIG_FREE_HIGH:
        return limit && free_of(run, id == LOG_FIG_FREE_LOW ? LOG_SIDE_LOW
                                                            : LOG_SIDE_HIGH,
                                out);
    case LOG_FIG_BOUND_LOW:
    case LOG_FIG_BOUND_HIGH:
    case LOG_FIG_END_LOW:
    case LOG_FIG_END_HIGH:
        if (!limit) {
            return false;
        }
        b = bound_of(run, (id == LOG_FIG_BOUND_LOW || id == LOG_FIG_END_LOW)
                              ? LOG_SIDE_LOW : LOG_SIDE_HIGH);
        if (b < 0) {
            return false;
        }
        *out = (id == LOG_FIG_BOUND_LOW || id == LOG_FIG_BOUND_HIGH)
                   ? run->row[b].pulse : run->row[b].end_us;
        return isfinite(*out);
    case LOG_FIG_REVERSAL:
    case LOG_FIG_PERIOD:
        return !limit && reversals(run, id == LOG_FIG_REVERSAL, out);
    default:
        break;
    }
    if (!ranged) {
        return false;
    }
    switch (id) {
    case LOG_FIG_MEAN_CUR:
        return limit && bin_mean(&s, V_CUR, out);
    case LOG_FIG_PEAK_CUR:
        return limit && stat(&s, V_CUR, true, out);
    case LOG_FIG_MEAN_RISE:
    case LOG_FIG_MEAN_FALL:
    case LOG_FIG_PEAK_RISE:
    case LOG_FIG_PEAK_FALL:
        if (limit) {
            return false;
        }
        s.dir = (id == LOG_FIG_MEAN_RISE || id == LOG_FIG_PEAK_RISE)
                    ? LOG_FIG_DIR_RISE : LOG_FIG_DIR_FALL;
        return (id == LOG_FIG_MEAN_RISE || id == LOG_FIG_MEAN_FALL)
                   ? bin_mean(&s, V_CUR, out) : stat(&s, V_CUR, true, out);
    case LOG_FIG_NOISE:
        return noise(&s, out);
    case LOG_FIG_GAIN:
    case LOG_FIG_GAIN_LOW:
    case LOG_FIG_GAIN_HIGH:
        if (!limit && id != LOG_FIG_GAIN) {
            return false;
        }
        s.side = id == LOG_FIG_GAIN_LOW ? LOG_SIDE_LOW
                 : id == LOG_FIG_GAIN_HIGH ? LOG_SIDE_HIGH : 0u;
        if (!line(&s, &g, &a, NULL)) {
            return false;
        }
        *out = (float)(g * 100.0);
        return true;
    case LOG_FIG_CENTER:
        if (!line(&s, &g, &a, NULL)) {
            return false;
        }
        *out = (float)(a + g * (limit ? run->row[0].pulse : (lo + hi) / 2.0f));
        return isfinite(*out);
    case LOG_FIG_DEV_MAX:
    case LOG_FIG_DEV_RMS:
    case LOG_FIG_DEV_MAX_PCT:
    case LOG_FIG_DEV_RMS_PCT:
        return deviation(&s, id == LOG_FIG_DEV_RMS || id == LOG_FIG_DEV_RMS_PCT,
                         id == LOG_FIG_DEV_MAX_PCT || id == LOG_FIG_DEV_RMS_PCT,
                         out);
    case LOG_FIG_HYST_MEAN:
    case LOG_FIG_HYST_MAX:
        return !limit && hysteresis(s, id == LOG_FIG_HYST_MAX, out);
    case LOG_FIG_VOLT:
        return stat(&s, V_VOLT, false, out);
    default:
        return false;
    }
}
