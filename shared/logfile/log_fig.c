/**
 * @file
 * @brief The figures of a LIMIT, ATEST or SERVO file (log_fig.h): the rows
 *        a figure takes, bins, the noise, the line, a side's bound, a
 *        sweep's reversals, a step's moves, and each figure's value.  The
 *        rows are read in log_fig_read.c.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_fig.h"

#include <math.h>
#include <string.h>

#include "log_marks.h"
#include "log_sweep.h"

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
 * @return true when row @p i is among a selection's rows.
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
typedef enum {
    V_CUR = 0,    /**< current */
    V_ANG,        /**< angle */
    V_VOLT,       /**< voltage */
    V_TRAVEL,     /**< travel time by the current */
    V_TRAVEL_ANG  /**< travel time by the angle */
} val_t;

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
    /* The span comes from the file: held below LOG_FIG_BINS before it
     * becomes a count, so a span of 3e38us or one that is not finite
     * converts no float out of int's range. */
    const double q = ((double)hi - (double)lo) / LOG_FIG_BIN_US;
    if (q >= 0.0 && q < (double)(LOG_FIG_BINS - 1)) {
        return (bins_t){ LOG_FIG_BIN_US, (int)floor(q) + 1 };
    }
    const double w = ((double)hi - (double)lo) / (LOG_FIG_BINS - 1);
    return (bins_t){ (w > 0.0 && w < 3.0e38) ? (float)w : INFINITY,
                     LOG_FIG_BINS };
}

/**
 * @brief The bin of pulse @p x: its index held to 0 to @p b.n - 1 before
 *        the conversion, a quotient that is not a number taking bin 0.
 * @param x   The pulse.
 * @param lo  The bins' start.
 * @param b   The bins.
 * @return the bin.
 */
static int bin_of(float x, float lo, bins_t b)
{
    const double q = ((double)x - (double)lo) / (double)b.w;
    if (!(q >= 0.0)) {
        return 0;
    }
    if (q >= (double)(b.n - 1)) {
        return b.n - 1;
    }
    return (int)q;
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
        const int j = bin_of(o->pulse, s->lo, b);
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
 * @brief A SERVO run's period: the one the graph shows over the pulse
 *        (log_sweep_split()), so the table and the summary line agree.
 * @param r    The run.
 * @param out  Takes it, s.
 * @return false without a time column, when the arrays cannot be had, and
 *         for a run log_sweep.h gives no period.
 */
static bool sweep_period(const log_fig_run_t *r, float *out)
{
    if (!r->has_time || r->rows <= 0) {
        return false;
    }
    float *x = (float *)log_mem_alloc(2u * (size_t)r->rows * sizeof(float));
    if (x == NULL) {
        return false;
    }
    float *t = x + r->rows;
    for (int i = 0; i < r->rows; ++i) {
        x[i] = r->row[i].pulse;
        t[i] = r->row[i].t;
    }
    log_sweep_t sw;
    log_sweep_split(x, t, r->rows, NULL, &sw);
    log_mem_free(x);
    if (!sw.periodic) {
        return false;
    }
    *out = sw.period_s;
    return true;
}

/**
 * @brief A SERVO run's reversal peak.
 * @param r     The run.
 * @param out   Takes it.
 * @return false without a time column, or with no reversal that has a
 *         current in its window.
 */
static bool reversal_peak(const log_fig_run_t *r, float *out)
{
    if (!r->has_time) {
        return false;
    }
    int peaks = 0;
    double sum = 0.0;
    for (int i = 1; i < r->rows; ++i) {
        const log_fig_row_t *o = &r->row[i];
        if (r->row[i - 1].dir == LOG_FIG_DIR_NONE || o->dir == r->row[i - 1].dir
            || !isfinite(o->t)) {
            continue;
        }
        float best = NAN;
        for (int k = i; k < r->rows; ++k) {
            const float tk = r->row[k].t;
            if (!isfinite(tk)) {
                continue;   /* no time: not placed in the window */
            }
            if ((double)tk >= (double)o->t + LOG_FIG_REVERSAL_S) {
                break;
            }
            const float c = r->row[k].cur;
            best = (isfinite(c) && !(c <= best)) ? c : best;
        }
        if (isfinite(best)) {
            sum += best;
            ++peaks;
        }
    }
    if (peaks == 0) {
        return false;
    }
    *out = (float)(sum / peaks);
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
            && log_fig_same_set(o->set, key->set)) {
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
        if (limit) {
            return false;
        }
        return id == LOG_FIG_REVERSAL ? reversal_peak(run, out)
                                      : sweep_period(run, out);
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
        *out = (float)(a + g * (limit ? (double)run->row[0].pulse
                                      : ((double)lo + (double)hi) / 2.0));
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
