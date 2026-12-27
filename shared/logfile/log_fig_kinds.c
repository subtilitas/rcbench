/**
 * @file
 * @brief Each kind's figures in the table's order, how a figure is written
 *        and compared, and the table of up to 4 runs (log_fig.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_fig.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/** @brief Every figure's name, unit, digits and kind of difference, in
 *         log_fig_id_t order. */
static const log_fig_meta_t k_meta[LOG_FIG_COUNT] = {
    [LOG_FIG_FREE_LOW]    = { "free_low",    "A",        3, true  },
    [LOG_FIG_FREE_HIGH]   = { "free_high",   "A",        3, true  },
    [LOG_FIG_MEAN_CUR]    = { "mean_cur",    "A",        3, true  },
    [LOG_FIG_PEAK_CUR]    = { "peak_cur",    "A",        3, true  },
    [LOG_FIG_MEAN_RISE]   = { "mean_rise",   "A",        3, true  },
    [LOG_FIG_MEAN_FALL]   = { "mean_fall",   "A",        3, true  },
    [LOG_FIG_PEAK_RISE]   = { "peak_rise",   "A",        3, true  },
    [LOG_FIG_PEAK_FALL]   = { "peak_fall",   "A",        3, true  },
    [LOG_FIG_NOISE]       = { "noise",       "A",        4, true  },
    [LOG_FIG_REVERSAL]    = { "reversal",    "A",        3, true  },
    [LOG_FIG_PERIOD]      = { "period",      "s",        2, false },
    [LOG_FIG_BOUND_LOW]   = { "bound_low",   "us",       0, false },
    [LOG_FIG_BOUND_HIGH]  = { "bound_high",  "us",       0, false },
    [LOG_FIG_END_LOW]     = { "end_low",     "us",       0, false },
    [LOG_FIG_END_HIGH]    = { "end_high",    "us",       0, false },
    [LOG_FIG_GAIN]        = { "gain",        "°/100us",  2, true  },
    [LOG_FIG_GAIN_LOW]    = { "gain_low",    "°/100us",  2, true  },
    [LOG_FIG_GAIN_HIGH]   = { "gain_high",   "°/100us",  2, true  },
    [LOG_FIG_CENTER]      = { "center",      "°",        2, false },
    [LOG_FIG_DEV_MAX]     = { "dev_max",     "°",        2, false },
    [LOG_FIG_DEV_RMS]     = { "dev_rms",     "°",        2, false },
    [LOG_FIG_DEV_MAX_PCT] = { "dev_max_pct", "%",        1, false },
    [LOG_FIG_DEV_RMS_PCT] = { "dev_rms_pct", "%",        1, false },
    [LOG_FIG_HYST_MEAN]   = { "hyst_mean",   "°",        2, false },
    [LOG_FIG_HYST_MAX]    = { "hyst_max",    "°",        2, false },
    [LOG_FIG_VOLT]        = { "volt",        "V",        2, false },
    [LOG_FIG_STEP]        = { "step",        "",         0, false },
    [LOG_FIG_IDLE_CUR]    = { "idle_cur",    "A",        3, true  },
    [LOG_FIG_IDLE_NOISE]  = { "idle_noise",  "A",        4, true  },
    [LOG_FIG_MOVE_CUR]    = { "move_cur",    "A",        3, true  },
    [LOG_FIG_MOVE_PEAK]   = { "move_peak",   "A",        3, true  },
    [LOG_FIG_HOLD_CUR]    = { "hold_cur",    "A",        3, true  },
    [LOG_FIG_TRAVEL_MEAN] = { "travel_mean", "ms",       0, false },
    [LOG_FIG_TRAVEL_MAX]  = { "travel_max",  "ms",       0, false },
    [LOG_FIG_TRAVEL_ANG]  = { "travel_ang",  "ms",       0, false },
    [LOG_FIG_SPEED]       = { "speed",       "s/60°",    3, false },
    [LOG_FIG_UNTIMED]     = { "untimed",     "",         0, false },
};

/** @brief LIMIT's figures, in the table's order. */
static const log_fig_id_t k_limit[] = {
    LOG_FIG_FREE_LOW, LOG_FIG_FREE_HIGH, LOG_FIG_MEAN_CUR, LOG_FIG_PEAK_CUR,
    LOG_FIG_NOISE, LOG_FIG_BOUND_LOW, LOG_FIG_END_LOW, LOG_FIG_BOUND_HIGH,
    LOG_FIG_END_HIGH, LOG_FIG_GAIN, LOG_FIG_GAIN_LOW, LOG_FIG_GAIN_HIGH,
    LOG_FIG_CENTER, LOG_FIG_DEV_MAX, LOG_FIG_DEV_RMS, LOG_FIG_DEV_MAX_PCT,
    LOG_FIG_DEV_RMS_PCT, LOG_FIG_VOLT,
};

/** @brief SERVO's figures, in the table's order. */
static const log_fig_id_t k_servo[] = {
    LOG_FIG_PERIOD, LOG_FIG_MEAN_RISE, LOG_FIG_MEAN_FALL, LOG_FIG_PEAK_RISE,
    LOG_FIG_PEAK_FALL, LOG_FIG_NOISE, LOG_FIG_REVERSAL, LOG_FIG_GAIN,
    LOG_FIG_CENTER, LOG_FIG_DEV_MAX, LOG_FIG_DEV_RMS, LOG_FIG_DEV_MAX_PCT,
    LOG_FIG_DEV_RMS_PCT, LOG_FIG_HYST_MEAN, LOG_FIG_HYST_MAX, LOG_FIG_VOLT,
};

/** @brief ATEST's figures of one step, its heading first. */
static const log_fig_id_t k_atest[] = {
    LOG_FIG_STEP, LOG_FIG_IDLE_CUR, LOG_FIG_IDLE_NOISE, LOG_FIG_MOVE_CUR,
    LOG_FIG_MOVE_PEAK, LOG_FIG_HOLD_CUR, LOG_FIG_TRAVEL_MEAN,
    LOG_FIG_TRAVEL_MAX, LOG_FIG_TRAVEL_ANG, LOG_FIG_SPEED, LOG_FIG_UNTIMED,
};

_Static_assert(sizeof(k_atest) / sizeof(k_atest[0]) * (size_t)LOG_FIG_STEPS
                   <= (size_t)LOG_FIG_LINES,
               "every step's lines fit the table");
_Static_assert(sizeof(k_limit) / sizeof(k_limit[0]) <= (size_t)LOG_FIG_LINES
                   && sizeof(k_servo) / sizeof(k_servo[0])
                          <= (size_t)LOG_FIG_LINES,
               "LIMIT's and SERVO's lines fit the table");

const log_fig_meta_t *log_fig_meta(log_fig_id_t id)
{
    return ((unsigned)id < (unsigned)LOG_FIG_COUNT) ? &k_meta[id] : NULL;
}

/**
 * @brief Add the line of figure @p id where a run gives it, or always for
 *        a step's heading.
 * @param runs  The runs.
 * @param out   The table.
 * @param id    The figure.
 * @param step  ATEST: the step; NULL for the other kinds.
 */
static void add_line(const log_fig_run_t *const *runs, log_fig_table_t *out,
                     log_fig_id_t id, const log_fig_step_t *step)
{
    if (out->n_lines >= LOG_FIG_LINES) {
        return;
    }
    log_fig_line_t *l = &out->line[out->n_lines];
    memset(l, 0, sizeof(*l));
    l->id = id;
    if (step != NULL) {
        l->step = *step;
    }
    bool any = false;
    for (int k = 0; k < out->n_files; ++k) {
        l->ok[k] = log_fig_value(runs[k], id, step, out->lo, out->hi,
                                 &l->v[k]);
        any = any || l->ok[k];
    }
    if (any || id == LOG_FIG_STEP) {
        ++out->n_lines;
    }
}

/**
 * @brief Whether the table lists a step already.
 * @param keys  The steps listed.
 * @param n     How many.
 * @param key   The step.
 * @return true when the table lists a step already.
 */
static bool listed(const log_fig_step_t *keys, int n, const log_fig_step_t *key)
{
    for (int k = 0; k < n; ++k) {
        if (keys[k].test == key->test
            && log_fig_same_set(keys[k].set, key->set)) {
            return true;
        }
    }
    return false;
}

/**
 * @brief The steps of the runs, the first run's first, at most
 *        LOG_FIG_STEPS.
 * @param runs  The runs.
 * @param n     How many.
 * @param keys  Takes the steps.
 * @return how many.
 */
static int steps_of(const log_fig_run_t *const *runs, int n,
                    log_fig_step_t *keys)
{
    int m = 0;
    for (int k = 0; k < n; ++k) {
        int16_t last = 0;
        for (int i = 0; i < runs[k]->rows && m < LOG_FIG_STEPS; ++i) {
            const log_fig_row_t *o = &runs[k]->row[i];
            if (o->step <= 0 || o->step == last || !isfinite(o->set)) {
                continue;
            }
            last = o->step;
            const log_fig_step_t key = { o->test, o->set };
            if (!listed(keys, m, &key)) {
                keys[m++] = key;
            }
        }
    }
    return m;
}

bool log_fig_table(const log_fig_run_t *const *runs, int n,
                   log_fig_table_t *out)
{
    if (runs == NULL || out == NULL || n < 1 || n > LOG_FIG_FILES) {
        return false;
    }
    for (int k = 0; k < n; ++k) {
        if (runs[k] == NULL || runs[k]->kind != runs[0]->kind
            || !log_fig_kind_ok(runs[k]->kind)) {
            return false;
        }
    }
    memset(out, 0, sizeof(*out));
    out->kind = runs[0]->kind;
    out->n_files = n;
    if (out->kind == LOG_PRESET_ATEST) {
        log_fig_step_t keys[LOG_FIG_STEPS];
        out->n_steps = steps_of(runs, n, keys);
        for (int s = 0; s < out->n_steps; ++s) {
            for (size_t f = 0; f < sizeof(k_atest) / sizeof(k_atest[0]); ++f) {
                add_line(runs, out, k_atest[f], &keys[s]);
            }
        }
        return true;
    }
    out->matched = log_fig_matched(runs, n, &out->lo, &out->hi);
    if (!out->matched) {
        out->lo = NAN;
        out->hi = NAN;
    }
    const bool limit = out->kind == LOG_PRESET_LIMIT;
    const log_fig_id_t *ids = limit ? k_limit : k_servo;
    const size_t count = limit ? sizeof(k_limit) / sizeof(k_limit[0])
                               : sizeof(k_servo) / sizeof(k_servo[0]);
    for (size_t f = 0; f < count; ++f) {
        add_line(runs, out, ids[f], NULL);
    }
    return true;
}

size_t log_fig_format(log_fig_id_t id, float v, char *out, size_t n)
{
    const log_fig_meta_t *m = log_fig_meta(id);
    if (out == NULL || n == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (m == NULL || !isfinite(v)) {
        return 0u;
    }
    const int len = snprintf(out, n, "%.*f%s", m->decimals, (double)v, m->unit);
    return len > 0 ? strlen(out) : 0u;
}

size_t log_fig_format_diff(log_fig_id_t id, float v, float ref, char *out,
                           size_t n)
{
    const log_fig_meta_t *m = log_fig_meta(id);
    if (out == NULL || n == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (m == NULL || id == LOG_FIG_STEP || !isfinite(v) || !isfinite(ref)
        || (m->pct && ref == 0.0f)) {
        return 0u;
    }
    double d = m->pct ? 100.0 * ((double)v - ref) / fabs((double)ref)
                      : (double)v - ref;
    const int dec = m->pct ? 0 : m->decimals;
    const double q = pow(10.0, dec);
    d = round(d * q) / q;
    int len;
    if (d == 0.0) {
        len = snprintf(out, n, "%.*f%s", dec, 0.0, m->pct ? "%" : m->unit);
    } else {
        len = snprintf(out, n, "%+.*f%s", dec, d, m->pct ? "%" : m->unit);
    }
    return len > 0 ? strlen(out) : 0u;
}
