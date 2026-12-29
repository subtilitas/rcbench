/**
 * @file
 * @brief The figures between LOGS' two cursors, the table of the meters'
 *        column names and the rule for a gap in time.  See log_meas.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_meas.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

/**
 * @brief The sources whose current and voltage the firmware writes as a
 *        pair: `<source>current` and `<source>voltage`.  `#` stands for one
 *        or more digits, `@` for one hexadecimal digit.  `esc current` is
 *        not here: no file holds the ESC's own voltage beside it.
 */
static const char *const k_sources[] = {
    "",                  /* the run's meter: MOTOR, SERVO, SUPPL, ATEST, LIMIT */
    "ina ",              /* the INA228                                     */
    "ch# ",              /* an INA3221 channel                             */
    "out # ",            /* a watched output                               */
    "port # ",           /* a watched programming port                     */
    "supply ",           /* the watched supply                             */
    "rail a ", "rail b ", "prog 5v ",
    "out # 0x@@ ch# ",   /* two channels on one target name the channel    */
    "port # 0x@@ ch# ",
    "supply 0x@@ ch# ", "rail a 0x@@ ch# ", "rail b 0x@@ ch# ",
    "prog 5v 0x@@ ch# ",
    "node s# ",          /* a servo node's port in a SERVO or MOTOR file   */
    "s# ",               /* a servo node's port in its own log             */
};

/** @brief Columns in A that are a setting, a level or a peak: no charge
 *         comes from them.  `*` stands for any beginning. */
static const char *const k_no_charge[] = {
    "limit", "free", "threshold", "* max",
};

/** @brief A unit and its factor to the base unit. */
typedef struct {
    const char *name;  /**< the unit as written             */
    double factor;     /**< what one of it is in the base   */
} unit_t;

/** @brief A current, to A. */
static const unit_t k_amp[] = {
    { "A", 1.0 }, { "mA", 1e-3 }, { "uA", 1e-6 },
    { "\xC2\xB5" "A", 1e-6 }, { "\xCE\xBC" "A", 1e-6 },
};
/** @brief A voltage, to V. */
static const unit_t k_volt[] = {
    { "V", 1.0 }, { "mV", 1e-3 }, { "kV", 1e3 },
};

/**
 * @brief The factor of a series' unit.
 * @param f       The series.
 * @param units   The units taken.
 * @param n       How many.
 * @param factor  Takes the factor; may be NULL.
 * @return false for another unit, or cells of more than one.
 */
static bool unit_in(const log_field_t *f, const unit_t *units, size_t n,
                    double *factor)
{
    for (size_t i = 0; i < n && !f->mixed_units; ++i) {
        if (strcmp(f->unit, units[i].name) == 0) {
            if (factor != NULL) {
                *factor = units[i].factor;
            }
            return true;
        }
    }
    return false;
}

/**
 * @brief Whether two characters are equal with their case folded.
 * @param a  One.
 * @param b  The other.
 * @return true when they are.
 */
static bool same_char(char a, char b)
{
    return tolower((unsigned char)a) == tolower((unsigned char)b);
}

/**
 * @brief How much of @p name source pattern @p pat takes, its case folded.
 * @param pat   The pattern of k_sources.
 * @param name  The column's name.
 * @return the characters taken, -1 when the name does not begin so.
 */
static int source_len(const char *pat, const char *name)
{
    const char *p = name;
    for (; *pat != '\0'; ++pat) {
        if (*pat == '#') {
            if (!isdigit((unsigned char)*p)) {
                return -1;
            }
            while (isdigit((unsigned char)*p)) {
                ++p;
            }
        } else if (*pat == '@') {
            if (!isxdigit((unsigned char)*p)) {
                return -1;
            }
            ++p;
        } else if (same_char(*pat, *p)) {
            ++p;
        } else {
            return -1;
        }
    }
    return (int)(p - name);
}

/**
 * @brief Whether two texts are equal with their case folded.
 * @param a  One.
 * @param b  The other.
 * @return true when they are.
 */
static bool same_text(const char *a, const char *b)
{
    while (*a != '\0' && same_char(*a, *b)) {
        ++a;
        ++b;
    }
    return *a == '\0' && *b == '\0';
}

/**
 * @brief The length of the source in a current's name.
 * @param name  The column's name.
 * @return the characters before `current`, -1 for a name not in k_sources.
 */
static int source_of(const char *name)
{
    for (size_t i = 0; i < sizeof(k_sources) / sizeof(k_sources[0]); ++i) {
        const int n = source_len(k_sources[i], name);
        if (n >= 0 && same_text(name + n, "current")) {
            return n;
        }
    }
    return -1;
}

/**
 * @brief Whether a name is one of k_no_charge.
 * @param name  The column's name.
 * @return true for one.
 */
static bool no_charge(const char *name)
{
    const size_t len = strlen(name);
    for (size_t i = 0; i < sizeof(k_no_charge) / sizeof(k_no_charge[0]);
         ++i) {
        const char *w = k_no_charge[i];
        if (w[0] == '*') {
            const size_t tail = strlen(w + 1);
            if (len > tail && same_text(name + len - tail, w + 1)) {
                return true;
            }
        } else if (same_text(name, w)) {
            return true;
        }
    }
    return false;
}

bool log_has_time(const log_data_t *d)
{
    return d != NULL && d->time != NULL && d->time_name[0] != '\0';
}

long log_gap_ms(const log_data_t *d)
{
    /* In whole milliseconds, as the bench writes its times: a median of
     * 0.1s the build keeps as 0.1000000015 is 100ms. */
    const long median_ms = lround(d->median_dt_s * 1000.0);
    const long medians_ms = lround(LOG_GAP_MEDIANS * (double)median_ms);
    const long min_ms = lround(LOG_GAP_MIN_S * 1000.0);
    return (medians_ms > min_ms) ? medians_ms : min_ms;
}

bool log_gap_before(const log_data_t *d, long gap_ms, int i)
{
    if (!log_has_time(d) || i <= 0 || i >= d->count) {
        return false;
    }
    /* Whole milliseconds: the build keeps the times as floats, so 0.7s to
     * 1.2s reads 0.50000006s, which is the threshold and no gap. */
    const double dt = (double)d->time[i] - (double)d->time[i - 1];
    return lround(dt * 1000.0) > gap_ms;
}

bool log_meas_current(const log_data_t *d, int k, double *factor)
{
    return d != NULL && k >= 0 && k < d->n_fields
           && !no_charge(d->field[k].name)
           && unit_in(&d->field[k], k_amp, sizeof(k_amp) / sizeof(k_amp[0]),
                      factor);
}

int log_meas_voltage(const log_data_t *d, int k, double *factor)
{
    if (!log_meas_current(d, k, NULL)) {
        return -1;
    }
    const char *name = d->field[k].name;
    const int n = source_of(name);
    for (int j = 0; n >= 0 && j < d->n_fields; ++j) {
        const char *v = d->field[j].name;
        int i = 0;
        while (i < n && v[i] != '\0' && same_char(v[i], name[i])) {
            ++i;
        }
        if (i == n && same_text(v + n, "voltage")
            && unit_in(&d->field[j], k_volt,
                       sizeof(k_volt) / sizeof(k_volt[0]), factor)) {
            return j;
        }
    }
    return -1;
}

/** @brief The rows of one integral: a current alone, or with a voltage. */
typedef struct {
    const log_data_t *d;         /**< the build                      */
    const log_meas_rows_t *rows; /**< the rows taken; may be NULL    */
    int k;                       /**< the current                    */
    int v;                       /**< the voltage, -1 for none       */
} integrand_t;

/**
 * @brief Whether row @p i is taken.
 * @param rows  The rows; NULL takes every row.
 * @param i     The row.
 * @return true for one taken.
 */
static bool taken(const log_meas_rows_t *rows, int i)
{
    return rows == NULL || rows->use == NULL || rows->use(i, rows->ctx);
}

/**
 * @brief Whether row @p i lies between two others: always in the file's
 *        order, on an XY graph where its x does.
 * @param rows  The rows; NULL is the file's order.
 * @param i     The row.
 * @param a     One of the two.
 * @param b     The other.
 * @return true for one between, both of the two included.
 */
static bool between(const log_meas_rows_t *rows, int i, int a, int b)
{
    if (rows == NULL || rows->x == NULL) {
        return true;
    }
    const float *x = rows->x;
    return (x[a] < x[b]) ? x[i] >= x[a] && x[i] <= x[b]
                         : x[i] >= x[b] && x[i] <= x[a];
}

/**
 * @brief Whether an integral has a value at row @p i.
 * @param g  The integrand.
 * @param i  The row.
 * @return true where the row is taken and every factor is a number.
 */
static bool holds(const integrand_t *g, int i)
{
    return taken(g->rows, i) && log_data_have(g->d, g->k, i)
           && (g->v < 0 || log_data_have(g->d, g->v, i));
}

/**
 * @brief An integral's value at row @p i, in the columns' own units.
 * @param g  The integrand.
 * @param i  The row.
 * @return the current, or the voltage times the current.
 */
static double value_at(const integrand_t *g, int i)
{
    const double c = (double)g->d->value[g->k][i];
    return (g->v < 0) ? c : (double)g->d->value[g->v][i] * c;
}

/**
 * @brief The trapezoids of an integrand over time from row @p lo to @p hi.
 * @param g     The integrand.
 * @param lo    The first row.
 * @param hi    The last row.
 * @param sum   Takes the integral, the integrand's unit times s.
 * @param gaps  Takes whether a gap was left out.
 * @return the time the trapezoids cover, s; 0 for none.
 */
static double trapezoids(const integrand_t *g, int lo, int hi, double *sum,
                         bool *gaps)
{
    const float *t = g->d->time;
    const long gap = log_gap_ms(g->d);
    double covered = 0.0;
    int prev = -1;
    *sum = 0.0;
    *gaps = false;
    for (int i = lo; i <= hi; ++i) {
        /* In float first: the panel's processor has no double unit, and a
         * step 2ms under the threshold is no gap in either. */
        if (i > lo && (t[i] - t[i - 1]) * 1000.0f > (float)(gap - 2)
            && log_gap_before(g->d, gap, i)) {
            *gaps = true;
            prev = -1;
        }
        if (i == lo || t[i] > t[i - 1]) {
            /* A new instant: a number in any of its rows is enough. */
            bool any = false;
            for (int j = i; j <= hi && !any
                            && !(t[j] > t[i]); ++j) {
                any = holds(g, j);
            }
            if (!any) {
                *gaps = true;
                prev = -1;
            }
        }
        if (!holds(g, i)) {
            continue;
        }
        if (prev >= 0) {
            const double dt = (double)t[i] - (double)t[prev];
            *sum += 0.5 * (value_at(g, prev) + value_at(g, i)) * dt;
            covered += dt;
        }
        prev = i;
    }
    return covered;
}

/**
 * @brief A current's charge, energy and mean power.
 * @param d     The build.
 * @param k     The series.
 * @param lo    The first row.
 * @param hi    The last row.
 * @param rows  The rows taken; may be NULL.
 * @param out   Takes the figures.
 */
static void integrate(const log_data_t *d, int k, int lo, int hi,
                      const log_meas_rows_t *rows, log_meas_t *out)
{
    double amp = 1.0;
    out->no_charge = LOG_MEAS_NO_CURRENT;
    out->no_energy = LOG_MEAS_NO_CURRENT;
    if (!log_meas_current(d, k, &amp)) {
        return;
    }
    if (!log_has_time(d) || (rows != NULL && !rows->timed)) {
        out->no_charge = LOG_MEAS_NO_TIME;
        out->no_energy = LOG_MEAS_NO_TIME;
        return;
    }
    integrand_t g = { d, rows, k, -1 };
    double sum = 0.0;
    double covered = trapezoids(&g, lo, hi, &sum, &out->charge_gaps);
    out->no_charge = (covered > 0.0) ? LOG_MEAS_OK : LOG_MEAS_NO_SPAN;
    out->mah = (covered > 0.0) ? sum * amp / 3.6 : 0.0;
    double volt = 1.0;
    g.v = log_meas_voltage(d, k, &volt);
    if (g.v < 0) {
        out->no_energy = LOG_MEAS_NO_VOLTAGE;
        return;
    }
    covered = trapezoids(&g, lo, hi, &sum, &out->energy_gaps);
    out->no_energy = (covered > 0.0) ? LOG_MEAS_OK : LOG_MEAS_NO_SPAN;
    if (covered > 0.0) {
        const double joule = sum * amp * volt;
        out->wh = joule / 3600.0;
        out->watt = joule / covered;
    }
}

bool log_meas_ends(const log_data_t *d, int k, int a, int b, bool timed,
                   log_meas_t *out)
{
    if (out == NULL) {
        return false;
    }
    *out = (log_meas_t){ .no_charge = LOG_MEAS_NO_CURRENT,
                         .no_energy = LOG_MEAS_NO_CURRENT };
    if (d == NULL || k < 0 || k >= d->n_fields || a < 0 || b < 0
        || a >= d->count || b >= d->count) {
        return false;
    }
    const float *v = d->value[k];
    out->at_a = log_data_have(d, k, a);
    out->at_b = log_data_have(d, k, b);
    out->a = out->at_a ? (double)v[a] : 0.0;
    out->b = out->at_b ? (double)v[b] : 0.0;
    if (out->at_a && out->at_b) {
        out->diff = out->b - out->a;
        double dt = 0.0;
        if (timed && log_meas_time(d, a, b, &dt, NULL)) {
            out->has_slope = true;
            out->slope = out->diff / dt;
        }
    }
    return true;
}

bool log_meas(const log_data_t *d, int k, int a, int b,
              const log_meas_rows_t *rows, log_meas_t *out)
{
    if (!log_meas_ends(d, k, a, b, rows == NULL || rows->timed, out)) {
        return false;
    }
    const float *v = d->value[k];
    const int lo = (a < b) ? a : b;
    const int hi = (a < b) ? b : a;
    double sum = 0.0;
    float least = 0.0f;
    float most = 0.0f;
    const bool whole = rows != NULL && rows->x != NULL;
    const int first = whole ? 0 : lo;
    const int last = whole ? d->count - 1 : hi;
    for (int i = first; i <= last; ++i) {
        if (!taken(rows, i) || !between(rows, i, a, b)
            || !log_data_have(d, k, i)) {
            continue;
        }
        least = (out->n == 0 || v[i] < least) ? v[i] : least;
        most = (out->n == 0 || v[i] > most) ? v[i] : most;
        sum += (double)v[i];
        ++out->n;
    }
    if (out->n > 0) {
        out->min = (double)least;
        out->max = (double)most;
        out->mean = sum / (double)out->n;
        out->pp = out->max - out->min;
    }
    integrate(d, k, lo, hi, rows, out);
    return true;
}

bool log_meas_time(const log_data_t *d, int a, int b, double *dt,
                   double *hz)
{
    double step = 0.0;
    if (log_has_time(d) && a >= 0 && b >= 0 && a < d->count
        && b < d->count) {
        step = (double)d->time[b] - (double)d->time[a];
    }
    const bool some = step > 0.0 || step < 0.0;
    if (dt != NULL) {
        *dt = step;
    }
    if (hz != NULL) {
        *hz = some ? 1.0 / fabs(step) : 0.0;
    }
    return some;
}

void log_meas_text(char *out, size_t n, double v, const char *unit)
{
    if (out == NULL || n == 0u) {
        return;
    }
    if (!isfinite(v)) {
        (void)snprintf(out, n, "---");
        return;
    }
    /* Half a last digit under each power of ten: 9.996 reads 10.0. */
    static const double k_under[] = { 99.95, 9.995, 0.0995, 0.00995,
                                      0.000995, 0.0000995 };
    const double size = fabs(v);
    int d = 0;
    while (d < 6 && size < k_under[d]) {
        ++d;
    }
    char num[40];
    (void)snprintf(num, sizeof(num), "%.*f", size > 0.0 ? d : 0, v);
    /* A figure that rounds to zero reads 0, not -0. */
    const char *p = num;
    if (num[0] == '-' && strspn(num + 1, "0.") == strlen(num + 1)) {
        ++p;
    }
    (void)snprintf(out, n, "%s%s", p, unit);
}
