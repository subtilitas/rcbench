/**
 * @file test_log_fig.c
 * @brief The figures LOGS' TABLE compares (log_fig.h): every figure of a
 *        LIMIT, a SERVO sweep and an AUTOMATIC TEST fixture against a
 *        hand-computed answer, and each limit: an empty matched range, one
 *        row, a constant column, no angle column, no `travel (ms)` value,
 *        a file past LOG_FIG_ROWS.  The table of several runs, its steps
 *        and its writing.  The fixtures' figures are held to
 *        fixtures/log_fig.json, which the browser viewer's tests read;
 *        LOG_FIG_JSON_WRITE=1 in the environment rewrites it.
 *
 * The failures under test: a figure over the wrong rows (a BOUND row, the
 * second search, a row before the pulse moved), a bin mean that weighs a
 * pulse measured twice as two, a noise window across two traces, a step
 * matched by its number instead of its test and voltage, a difference
 * written the wrong way round or in the wrong unit.
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "log_csv.h"
#include "log_fig.h"
#include "log_preset.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

/** @brief Close enough for figures computed in float. */
#define TOL 1e-4

/** @brief A file read for the figures. */
typedef struct {
    char *text;           /**< its bytes        */
    log_mem_ctx_t ctx;    /**< the source's     */
    log_source_t src;     /**< the source       */
    log_analysis_t an;    /**< its analysis     */
    log_fig_run_t run;    /**< its figures' rows */
} file_t;

static file_t g_f[LOG_FIG_FILES];
/** @brief A table, too big for the stack. */
static log_fig_table_t g_table;

/**
 * @brief Read @p text into slot @p k as a file of @p kind.
 * @return log_fig_read()'s result, or the analysis's error.
 */
static log_err_t load_text(int k, const char *text, log_preset_id_t kind)
{
    file_t *f = &g_f[k];
    log_fig_free(&f->run);
    free(f->text);
    f->text = strdup(text);
    log_source_memory(&f->src, &f->ctx, f->text, strlen(f->text));
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    const log_err_t err = log_csv_analyse(&f->src, &opts, &f->an);
    if (err != LOG_OK) {
        return err;
    }
    return log_fig_read(&f->src, &f->an, kind, &f->run);
}

/**
 * @brief Read fixture @p name into slot @p k.
 * @return as load_text(); LOG_ERR_READ for a file that cannot be read.
 */
static log_err_t load_file(int k, const char *name, log_preset_id_t kind)
{
    char path[128];
    snprintf(path, sizeof(path), "fixtures/%s", name);
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return LOG_ERR_READ;
    }
    static char buf[256 * 1024];
    const size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
    fclose(fp);
    buf[n] = '\0';
    return load_text(k, buf, kind);
}

/** @brief Figure @p id of slot @p k over the slot's own range; NAN when
 *         the run cannot give it. */
static float fig(int k, log_fig_id_t id)
{
    float lo = 0.0f;
    float hi = 0.0f;
    const log_fig_run_t *r = &g_f[k].run;
    if (!log_fig_range(r, &lo, &hi)) {
        lo = hi = NAN;
    }
    float v = 0.0f;
    return log_fig_value(r, id, NULL, lo, hi, &v) ? v : NAN;
}

/** @brief Figure @p id of slot @p k's step (@p test, @p set); NAN when the
 *         run cannot give it. */
static float fig_step(int k, log_fig_id_t id, log_fig_test_t test, float set)
{
    const log_fig_step_t key = { (uint8_t)test, set };
    float v = 0.0f;
    return log_fig_value(&g_f[k].run, id, &key, 0.0f, 0.0f, &v) ? v : NAN;
}

/* ---------------------------------------------------------------- LIMIT */

/* fixtures/limit-two-sides.csv: the low side bound at 1450us (end point
 * 1475us), the high side free in its first search and bound only in the
 * second.  Every figure by hand: the used rows are rows 1-5 and 7-10. */
TEST_CASE(limit_figures_match_the_hand_computed_answers)
{
    REQUIRE(load_file(0, "limit-two-sides.csv", LOG_PRESET_LIMIT) == LOG_OK);
    const log_fig_run_t *r = &g_f[0].run;
    CHECK_EQ(r->rows, 11);
    CHECK(r->has_angle);
    CHECK(r->has_info);
    CHECK_STR_EQ(r->info.dut, "MG90S");
    CHECK_STR_EQ(r->info.note, "dry");
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_fig_range(r, &lo, &hi));
    /* The BOUND rows at 1450 and 1540us are not in the range. */
    CHECK_FEQ(lo, 1460.0f);
    CHECK_FEQ(hi, 1530.0f);
    /* The last free (A) of each side's first search: row 6 and row 10. */
    CHECK_NEAR(fig(0, LOG_FIG_FREE_LOW), 0.052, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_FREE_HIGH), 0.051, TOL);
    /* 8 bins of 10us from 1460us; 1500us holds both sides' 0.050A as one:
     * (0.05 + 0.07 + 0.05 + 0.06 + 0.05 + 0.05 + 0.08 + 0.06) / 8. */
    CHECK_NEAR(fig(0, LOG_FIG_MEAN_CUR), 0.05875, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_PEAK_CUR), 0.080, TOL);
    /* One window of 5 rows, on the low side: 0.050 less 0.280 / 5. */
    CHECK_NEAR(fig(0, LOG_FIG_NOISE), 0.006, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_BOUND_LOW), 1450.0, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_END_LOW), 1475.0, TOL);
    /* The high side bound in search 2 only. */
    CHECK(isnan(fig(0, LOG_FIG_BOUND_HIGH)));
    CHECK(isnan(fig(0, LOG_FIG_END_HIGH)));
    /* The least-squares line through the 9 rows. */
    CHECK_NEAR(fig(0, LOG_FIG_GAIN), 10.326316, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_GAIN_LOW), 10.0, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_GAIN_HIGH), 11.2, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_CENTER), 0.058947, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_MAX), 0.243158, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_RMS), 0.103957, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_MAX_PCT), 3.363914, 1e-3);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_RMS_PCT), 1.438168, 1e-3);
    CHECK_NEAR(fig(0, LOG_FIG_VOLT), 4.988889, TOL);
    /* SERVO's and ATEST's figures are not LIMIT's. */
    CHECK(isnan(fig(0, LOG_FIG_MEAN_RISE)));
    CHECK(isnan(fig(0, LOG_FIG_PERIOD)));
    CHECK(isnan(fig(0, LOG_FIG_HYST_MEAN)));
    CHECK(isnan(fig(0, LOG_FIG_IDLE_CUR)));
}

/* A LIMIT RUN of one row: one bin, no window for the noise, one pulse for
 * the line. */
TEST_CASE(limit_of_one_row_gives_the_figures_one_row_can)
{
    REQUIRE(load_text(0,
                      "row;search;side;pulse (us);current (A);voltage (V);"
                      "angle (deg);state;free (A);threshold (A);"
                      "end point (us);info\n"
                      "1;1;LOW;1500;0.050;6.00;0.00;BASE;0.050;;;\n",
                      LOG_PRESET_LIMIT) == LOG_OK);
    CHECK_EQ(g_f[0].run.rows, 1);
    CHECK(!g_f[0].run.has_info);
    CHECK_NEAR(fig(0, LOG_FIG_MEAN_CUR), 0.050, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_PEAK_CUR), 0.050, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_FREE_LOW), 0.050, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_VOLT), 6.00, TOL);
    CHECK(isnan(fig(0, LOG_FIG_NOISE)));
    CHECK(isnan(fig(0, LOG_FIG_GAIN)));
    CHECK(isnan(fig(0, LOG_FIG_CENTER)));
    CHECK(isnan(fig(0, LOG_FIG_DEV_MAX)));
    CHECK(isnan(fig(0, LOG_FIG_FREE_HIGH)));
    CHECK(isnan(fig(0, LOG_FIG_BOUND_LOW)));
}

/** @brief A LIMIT file of 6 free rows on the low side, the angle cell
 *         @p deg: a format with one %s. */
static void limit_with_angle(const char *deg)
{
    char text[1024];
    size_t at = (size_t)snprintf(text, sizeof(text), "%s",
                                 "row;search;side;pulse (us);current (A);"
                                 "voltage (V);angle (deg);state;free (A);"
                                 "threshold (A);end point (us);info\n");
    for (int i = 0; i < 6; ++i) {
        at += (size_t)snprintf(text + at, sizeof(text) - at,
                               "%d;1;LOW;%d;0.050;5.00;%s;FREE;0.050;0.2;;\n",
                               i + 1, 1500 - 10 * i, deg);
    }
    REQUIRE(load_text(0, text, LOG_PRESET_LIMIT) == LOG_OK);
}

/* A constant angle: the line is flat, no deviation, and no span to take a
 * % of.  A constant current: no noise. */
TEST_CASE(a_constant_column_gives_a_flat_line_and_no_noise_no_span)
{
    limit_with_angle("12.50");
    CHECK_NEAR(fig(0, LOG_FIG_GAIN), 0.0, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_CENTER), 12.5, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_MAX), 0.0, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_RMS), 0.0, TOL);
    CHECK(isnan(fig(0, LOG_FIG_DEV_MAX_PCT)));
    CHECK(isnan(fig(0, LOG_FIG_DEV_RMS_PCT)));
    CHECK_NEAR(fig(0, LOG_FIG_NOISE), 0.0, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_MEAN_CUR), 0.050, TOL);
}

/* No angle source: the angle cells are empty, the column is not numeric,
 * and every angle figure is missing while the current's stay. */
TEST_CASE(no_angle_column_leaves_the_angle_figures_out)
{
    limit_with_angle("");
    CHECK(!g_f[0].run.has_angle);
    CHECK(isnan(fig(0, LOG_FIG_GAIN)));
    CHECK(isnan(fig(0, LOG_FIG_GAIN_LOW)));
    CHECK(isnan(fig(0, LOG_FIG_CENTER)));
    CHECK(isnan(fig(0, LOG_FIG_DEV_RMS)));
    CHECK_NEAR(fig(0, LOG_FIG_MEAN_CUR), 0.050, TOL);
    log_fig_table_t *t = &g_table;
    const log_fig_run_t *runs[1] = { &g_f[0].run };
    REQUIRE(log_fig_table(runs, 1, t));
    for (int i = 0; i < t->n_lines; ++i) {
        CHECK(t->line[i].id != LOG_FIG_GAIN && t->line[i].id != LOG_FIG_CENTER);
    }
}

/* A crafted file: pulses of -3e38 and 3e38us, a span that no bin count
 * holds.  The bins stay inside their table (the sanitizer build sees an
 * index past it) and every figure over them is a number or not given. */
TEST_CASE(a_pulse_span_past_every_bin_count_stays_in_the_bins)
{
    REQUIRE(load_text(0,
                      "row;search;side;pulse (us);current (A);voltage (V);"
                      "angle (deg);state;free (A);threshold (A);"
                      "end point (us);info\n"
                      "1;1;LOW;-300000000000000000000000000000000000000;0.050;5.00;1.0;BASE;0.050;;;\n"
                      "2;1;LOW;0;0.060;5.00;2.0;FREE;0.050;0.2;;\n"
                      "3;1;HIGH;300000000000000000000000000000000000000;0.070;5.00;3.0;FREE;0.050;0.2;;\n",
                      LOG_PRESET_LIMIT) == LOG_OK);
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_fig_range(&g_f[0].run, &lo, &hi));
    CHECK(lo < -1.0e38f && hi > 1.0e38f);
    const float mean = fig(0, LOG_FIG_MEAN_CUR);
    CHECK(isnan(mean) || (mean >= 0.05f && mean <= 0.07f));
    CHECK_NEAR(fig(0, LOG_FIG_PEAK_CUR), 0.070, TOL);
    (void)fig(0, LOG_FIG_GAIN);
    (void)fig(0, LOG_FIG_DEV_MAX_PCT);
    /* The same span on a sweep, its hysteresis over two directions. */
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us);angle (deg)\n"
                      "0.0;0.1;-300000000000000000000000000000000000000;0\n0.1;0.2;300000000000000000000000000000000000000;1\n0.2;0.3;-300000000000000000000000000000000000000;0\n"
                      "0.3;0.4;300000000000000000000000000000000000000;1\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    const float rise = fig(0, LOG_FIG_MEAN_RISE);
    CHECK(isnan(rise) || (rise >= 0.2f && rise <= 0.4f));
    (void)fig(0, LOG_FIG_HYST_MEAN);
    (void)fig(0, LOG_FIG_HYST_MAX);
}

/* ---------------------------------------------------------------- SERVO */

/* fixtures/sweep-triangle.csv: two rows before the pulse moves, a rise to
 * 1550us, a fall to 1500us, a rise again; reversals at 1.05s and 1.80s. */
TEST_CASE(servo_sweep_figures_match_the_hand_computed_answers)
{
    REQUIRE(load_file(0, "sweep-triangle.csv", LOG_PRESET_SERVO) == LOG_OK);
    const log_fig_run_t *r = &g_f[0].run;
    CHECK_EQ(r->rows, 14);
    CHECK(r->has_time);
    CHECK_EQ(r->row[0].dir, LOG_FIG_DIR_NONE);
    CHECK_EQ(r->row[1].dir, LOG_FIG_DIR_NONE);
    CHECK_EQ(r->row[2].dir, LOG_FIG_DIR_RISE);
    CHECK_EQ(r->row[7].dir, LOG_FIG_DIR_FALL);
    CHECK_EQ(r->row[12].dir, LOG_FIG_DIR_RISE);
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_fig_range(r, &lo, &hi));
    CHECK_FEQ(lo, 1500.0f);
    CHECK_FEQ(hi, 1550.0f);
    /* Two reversals: log_sweep.h gives a period from 4. */
    CHECK(isnan(fig(0, LOG_FIG_PERIOD)));
    /* Bin 1510us holds the rises' 0.20 and 0.40A as 0.30A. */
    CHECK_NEAR(fig(0, LOG_FIG_MEAN_RISE), 0.259, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_MEAN_FALL), 0.268, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_PEAK_RISE), 0.40, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_PEAK_FALL), 0.50, TOL);
    /* Windows at row 4 (residual 0) and row 9 (0.20 less 1.34 / 5). */
    CHECK_NEAR(fig(0, LOG_FIG_NOISE), 0.048083, TOL);
    /* (max(0.50, 0.30) + max(0.40, 0.21)) / 2. */
    CHECK_NEAR(fig(0, LOG_FIG_REVERSAL), 0.45, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_GAIN), 9.527027, TOL);
    /* The line at the range's middle, 1525us. */
    CHECK_NEAR(fig(0, LOG_FIG_CENTER), 2.733784, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_MAX), 0.337162, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_RMS), 0.218706, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_MAX_PCT), 7.078014, 1e-3);
    CHECK_NEAR(fig(0, LOG_FIG_DEV_RMS_PCT), 4.591270, 1e-3);
    /* Bins 1510 to 1540us hold both: 0.4, 0.4, 0.5, 0.5 degrees. */
    CHECK_NEAR(fig(0, LOG_FIG_HYST_MEAN), 0.45, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_HYST_MAX), 0.5, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_VOLT), 5.00, TOL);
    CHECK(isnan(fig(0, LOG_FIG_FREE_LOW)));
    CHECK(isnan(fig(0, LOG_FIG_GAIN_LOW)));
}

/* A column's unit is honored: current in mA, voltage in mV and pulse in
 * ms give the figures of A, V and us; a column in a unit the figures do
 * not know gives no figure from it. */
TEST_CASE(column_units_are_converted_or_the_column_refused)
{
    static const char *const k_a =
        "time (s);current (A);voltage (V);pulse (us);angle (deg)\n"
        "0.0;0.10;5.00;1500;0\n0.1;0.20;5.00;1510;1\n"
        "0.2;0.30;5.00;1520;2\n0.3;0.20;5.00;1510;1\n"
        "0.4;0.10;5.00;1500;0\n";
    static const char *const k_ma =
        "time (s);current (mA);voltage (mV);pulse (ms);angle (deg)\n"
        "0.0;100;5000;1.500;0\n0.1;200;5000;1.510;1\n"
        "0.2;300;5000;1.520;2\n0.3;200;5000;1.510;1\n"
        "0.4;100;5000;1.500;0\n";
    REQUIRE(load_text(0, k_a, LOG_PRESET_SERVO) == LOG_OK);
    REQUIRE(load_text(1, k_ma, LOG_PRESET_SERVO) == LOG_OK);
    const float rise = fig(0, LOG_FIG_PEAK_RISE);
    REQUIRE(isfinite(rise));
    CHECK(fabsf(fig(1, LOG_FIG_PEAK_RISE) - rise) <= TOL);
    CHECK(fabsf(fig(1, LOG_FIG_VOLT) - 5.00f) <= TOL);
    CHECK(fabsf(fig(1, LOG_FIG_GAIN) - fig(0, LOG_FIG_GAIN)) <= TOL);
    REQUIRE(load_text(1,
                      "time (s);current (W);voltage (V);pulse (us);"
                      "angle (deg)\n"
                      "0.0;0.10;5.00;1500;0\n0.1;0.20;5.00;1510;1\n"
                      "0.2;0.30;5.00;1520;2\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    CHECK(isnan(fig(1, LOG_FIG_PEAK_RISE)));
    CHECK_NEAR(fig(1, LOG_FIG_VOLT), 5.00, TOL);
}

/* A pulse that never moves: no row has a direction, so no range and no
 * figure over it; a sweep of one reversal has no period. */
TEST_CASE(a_constant_pulse_has_no_range_and_one_reversal_no_period)
{
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us);angle (deg)\n"
                      "0.0;0.1;1500;0\n0.1;0.1;1500;0\n0.2;0.1;1500;0\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    float lo = 0.0f;
    float hi = 0.0f;
    CHECK(!log_fig_range(&g_f[0].run, &lo, &hi));
    CHECK(isnan(fig(0, LOG_FIG_MEAN_RISE)));
    CHECK(isnan(fig(0, LOG_FIG_PERIOD)));
    CHECK(isnan(fig(0, LOG_FIG_REVERSAL)));
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us);angle (deg)\n"
                      "0.0;0.1;1500;0\n0.1;0.2;1510;1\n0.2;0.3;1500;0\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    CHECK(isnan(fig(0, LOG_FIG_PERIOD)));
    CHECK_NEAR(fig(0, LOG_FIG_REVERSAL), 0.3, TOL);
}

/* A reversal whose 200ms hold no current is left out of the reversal
 * peak; with none that holds one there is no peak. */
TEST_CASE(a_reversal_without_a_current_is_left_out_of_the_peak)
{
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us)\n"
                      "0.00;0.10;1500\n0.15;0.10;1510\n0.30;;1500\n"
                      "0.45;;1490\n0.60;0.40;1500\n0.75;0.30;1510\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    /* Reversals at 0.30s (no current at 0.30s or 0.45s) and 0.60s
     * (0.40A): the peak is 0.40A, not (0 + 0.40) / 2. */
    CHECK_NEAR(fig(0, LOG_FIG_REVERSAL), 0.40, TOL);
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us)\n"
                      "0.00;0.10;1500\n0.15;0.10;1510\n0.30;;1500\n"
                      "0.45;;1490\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    CHECK(isnan(fig(0, LOG_FIG_REVERSAL)));
}

/* A row without a time inside a reversal's 200ms is skipped, and the rows
 * after it in the window still count. */
TEST_CASE(an_empty_time_inside_the_reversal_window_is_skipped)
{
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us)\n"
                      "0.00;0.10;1500\n0.15;0.10;1510\n0.30;0.10;1500\n"
                      ";0.90;1490\n0.40;0.50;1480\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    CHECK_NEAR(fig(0, LOG_FIG_REVERSAL), 0.50, TOL);
}

/* Times of the wall clock (1764460800s, 2025-11-30) keep their intervals:
 * the first row's time is taken off in double before the float. */
TEST_CASE(large_absolute_times_keep_their_intervals)
{
    char text[4096];
    size_t at = (size_t)snprintf(text, sizeof(text), "%s",
                                 "time (s);current (A);pulse (us)\n");
    /* A triangle of 1500 to 1550us in 10us steps of 0.15s, 3 times: a
     * period of 10 rows, 1.50s. */
    for (int i = 0; i <= 30; ++i) {
        const int ph = i % 10;
        const int us = 1500 + 10 * (ph <= 5 ? ph : 10 - ph);
        at += (size_t)snprintf(text + at, sizeof(text) - at,
                               "%.2f;0.2;%d\n", 1764460800.0 + 0.15 * i, us);
    }
    REQUIRE(load_text(0, text, LOG_PRESET_SERVO) == LOG_OK);
    REQUIRE(g_f[0].run.has_time);
    CHECK_NEAR(g_f[0].run.row[13].t, 1.95, TOL);
    CHECK_NEAR(fig(0, LOG_FIG_PERIOD), 1.5, TOL);
}

/* A time column that steps back is no time axis, by log_csv_build()'s
 * rule: the period and the reversal peak, which need one, are not given;
 * the figures over the pulse stay. */
TEST_CASE(a_time_column_that_steps_back_gives_no_time_figures)
{
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us)\n"
                      "0.00;0.10;1500\n0.15;0.10;1510\n0.30;0.30;1500\n"
                      "0.20;0.20;1490\n0.60;0.40;1500\n0.75;0.30;1510\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    CHECK(!g_f[0].run.has_time);
    CHECK(isnan(fig(0, LOG_FIG_PERIOD)));
    CHECK(isnan(fig(0, LOG_FIG_REVERSAL)));
    CHECK(!isnan(fig(0, LOG_FIG_PEAK_RISE)));
    /* An empty time cell is skipped, as the build carries the last time
     * over it: no step back. */
    REQUIRE(load_text(0,
                      "time (s);current (A);pulse (us)\n"
                      "0.00;0.10;1500\n;0.10;1510\n0.30;0.30;1500\n"
                      "0.45;0.20;1490\n0.60;0.40;1500\n0.75;0.30;1510\n",
                      LOG_PRESET_SERVO) == LOG_OK);
    CHECK(g_f[0].run.has_time);
    CHECK(!isnan(fig(0, LOG_FIG_REVERSAL)));
}

/* ---------------------------------------------------------------- ATEST */

/* fixtures/atest-two-steps.csv: STEP at 4.80V with two moves, the second
 * without a travel time; STEP at 6.00V with one. */
TEST_CASE(atest_figures_match_the_hand_computed_answers)
{
    REQUIRE(load_file(0, "atest-two-steps.csv", LOG_PRESET_ATEST) == LOG_OK);
    const log_fig_run_t *r = &g_f[0].run;
    CHECK_STR_EQ(r->info.dut, "MG90S");
    CHECK_STR_EQ(r->info.meter, "INA3221");
    CHECK_STR_EQ(r->info.angle, "AS5600");
    float lo = 0.0f;
    float hi = 0.0f;
    CHECK(!log_fig_range(r, &lo, &hi));
    const log_fig_test_t S = LOG_FIG_TEST_STEP;
    CHECK_NEAR(fig_step(0, LOG_FIG_STEP, S, 4.80f), 1.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_STEP, S, 6.00f), 2.0, TOL);
    /* Within 0.05V the step matches, on both sides, where the difference
     * of two floats lands just past 0.05; 0.06V off it does not. */
    CHECK_NEAR(fig_step(0, LOG_FIG_STEP, S, 4.85f), 1.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_STEP, S, 4.75f), 1.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_STEP, S, 6.05f), 2.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_STEP, S, 5.95f), 2.0, TOL);
    CHECK(isnan(fig_step(0, LOG_FIG_STEP, S, 4.86f)));
    CHECK(isnan(fig_step(0, LOG_FIG_STEP, S, 6.06f)));
    CHECK(log_fig_same_set(6.00f, 6.05f));
    CHECK(log_fig_same_set(6.05f, 6.00f));
    CHECK(!log_fig_same_set(6.00f, 6.06f));
    CHECK(isnan(fig_step(0, LOG_FIG_STEP, LOG_FIG_TEST_BROWNOUT, 4.80f)));
    CHECK_NEAR(fig_step(0, LOG_FIG_IDLE_CUR, S, 4.80f), 0.012, TOL);
    /* One window over the 5 IDLE rows: 0.010 less 0.060 / 5. */
    CHECK_NEAR(fig_step(0, LOG_FIG_IDLE_NOISE, S, 4.80f), 0.002, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_MOVE_CUR, S, 4.80f), 0.375, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_MOVE_PEAK, S, 4.80f), 0.450, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_HOLD_CUR, S, 4.80f), 0.050, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_TRAVEL_MEAN, S, 4.80f), 210.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_TRAVEL_MAX, S, 4.80f), 210.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_TRAVEL_ANG, S, 4.80f), 210.0, TOL);
    /* 0.190s over 40 degrees and 0.230s over 80, each scaled to 60. */
    CHECK_NEAR(fig_step(0, LOG_FIG_SPEED, S, 4.80f), 0.22875, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_UNTIMED, S, 4.80f), 1.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_IDLE_CUR, S, 6.00f), 0.020, TOL);
    CHECK(isnan(fig_step(0, LOG_FIG_IDLE_NOISE, S, 6.00f)));
    CHECK_NEAR(fig_step(0, LOG_FIG_MOVE_PEAK, S, 6.00f), 0.500, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_HOLD_CUR, S, 6.00f), 0.070, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_TRAVEL_MEAN, S, 6.00f), 150.0, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_SPEED, S, 6.00f), 0.105, TOL);
    CHECK_NEAR(fig_step(0, LOG_FIG_UNTIMED, S, 6.00f), 0.0, TOL);
    CHECK(isnan(fig_step(0, LOG_FIG_GAIN, S, 4.80f)));
}

/* An aborted run's last row, its time and `end=` alone: the file reads, every
 * figure and the description stay as they are. */
TEST_CASE(an_aborted_runs_last_row_changes_no_figure)
{
    REQUIRE(load_file(0, "atest-two-steps.csv", LOG_PRESET_ATEST) == LOG_OK);
    static char with[16384];
    snprintf(with, sizeof(with), "%s1.8;;;;;;;;;;;;;;end=ERROR LIMIT\n",
             g_f[0].text);
    REQUIRE(load_text(1, with, LOG_PRESET_ATEST) == LOG_OK);
    CHECK_STR_EQ(g_f[1].run.info.dut, "MG90S");
    CHECK_STR_EQ(g_f[1].run.info.meter, "INA3221");
    CHECK_STR_EQ(g_f[1].run.info.angle, "AS5600");
    CHECK(g_f[1].run.has_time);
    for (int id = 0; id < (int)LOG_FIG_COUNT; ++id) {
        for (int set = 0; set < 2; ++set) {
            const float v = set == 0 ? 4.80f : 6.00f;
            const float a = fig_step(0, (log_fig_id_t)id, LOG_FIG_TEST_STEP, v);
            const float b = fig_step(1, (log_fig_id_t)id, LOG_FIG_TEST_STEP, v);
            CHECK((isnan(a) && isnan(b)) || a == b);
        }
    }
}

/* A recorded MG90S run (0.14.0) has no `travel (ms)` value: the travel
 * lines are missing from its table, and every move counts as untimed. */
TEST_CASE(no_travel_value_leaves_the_travel_lines_out)
{
    REQUIRE(load_file(0, "servo-mg90s.csv", LOG_PRESET_ATEST) == LOG_OK);
    const log_fig_test_t S = LOG_FIG_TEST_STEP;
    CHECK(isnan(fig_step(0, LOG_FIG_TRAVEL_MEAN, S, 4.80f)));
    CHECK(isnan(fig_step(0, LOG_FIG_TRAVEL_MAX, S, 4.80f)));
    CHECK(isnan(fig_step(0, LOG_FIG_SPEED, S, 4.80f)));
    const float untimed = fig_step(0, LOG_FIG_UNTIMED, S, 4.80f);
    /* 19 moves in step 1, each a MOVE run and its HOLD. */
    CHECK_NEAR(untimed, 19.0, TOL);
    CHECK(!g_f[0].run.has_angle);
    log_fig_table_t *t = &g_table;
    const log_fig_run_t *runs[1] = { &g_f[0].run };
    REQUIRE(log_fig_table(runs, 1, t));
    CHECK_EQ(t->n_steps, 3);
    for (int i = 0; i < t->n_lines; ++i) {
        CHECK(t->line[i].id != LOG_FIG_TRAVEL_MEAN
              && t->line[i].id != LOG_FIG_SPEED);
    }
}

/* ---------------------------------------------------------------- table */

/* Two LIMIT runs whose pulse ranges do not meet: no matched range, so the
 * range's figures are missing for both, and the free current and the
 * bound pulses, which need no range, stay. */
TEST_CASE(an_empty_matched_range_leaves_only_the_figures_without_one)
{
    REQUIRE(load_file(0, "limit-two-sides.csv", LOG_PRESET_LIMIT) == LOG_OK);
    REQUIRE(load_text(1,
                      "row;search;side;pulse (us);current (A);voltage (V);"
                      "angle (deg);state;free (A);threshold (A);"
                      "end point (us);info\n"
                      "1;1;HIGH;1700;0.050;5.00;0.0;BASE;0.040;;;\n"
                      "2;1;HIGH;1710;0.050;5.00;1.0;FREE;0.040;0.2;;\n",
                      LOG_PRESET_LIMIT) == LOG_OK);
    const log_fig_run_t *runs[2] = { &g_f[0].run, &g_f[1].run };
    float lo = 0.0f;
    float hi = 0.0f;
    CHECK(!log_fig_matched(runs, 2, &lo, &hi));
    log_fig_table_t *t = &g_table;
    REQUIRE(log_fig_table(runs, 2, t));
    CHECK(!t->matched);
    bool free_high = false;
    for (int i = 0; i < t->n_lines; ++i) {
        const log_fig_line_t *l = &t->line[i];
        CHECK(l->id != LOG_FIG_MEAN_CUR && l->id != LOG_FIG_GAIN
              && l->id != LOG_FIG_NOISE && l->id != LOG_FIG_VOLT);
        if (l->id == LOG_FIG_FREE_HIGH) {
            free_high = true;
            CHECK(l->ok[0] && l->ok[1]);
            CHECK_NEAR(l->v[1], 0.040, TOL);
        }
        if (l->id == LOG_FIG_FREE_LOW) {
            CHECK(l->ok[0] && !l->ok[1]);
        }
    }
    CHECK(free_high);
}

/* Two LIMIT runs that overlap from 1460 to 1500us: the figures of both
 * are taken over that range only. */
TEST_CASE(the_matched_range_is_the_part_every_run_covers)
{
    REQUIRE(load_file(0, "limit-two-sides.csv", LOG_PRESET_LIMIT) == LOG_OK);
    REQUIRE(load_text(1,
                      "row;search;side;pulse (us);current (A);voltage (V);"
                      "angle (deg);state;free (A);threshold (A);"
                      "end point (us);info\n"
                      "1;1;LOW;1500;0.100;5.00;0.0;BASE;0.1;;;\n"
                      "2;1;LOW;1480;0.200;5.00;-2.0;FREE;0.1;0.3;;\n"
                      "3;1;LOW;1400;0.300;5.00;-10.0;FREE;0.1;0.3;;\n",
                      LOG_PRESET_LIMIT) == LOG_OK);
    const log_fig_run_t *runs[2] = { &g_f[0].run, &g_f[1].run };
    log_fig_table_t *t = &g_table;
    REQUIRE(log_fig_table(runs, 2, t));
    CHECK(t->matched);
    CHECK_FEQ(t->lo, 1460.0f);
    CHECK_FEQ(t->hi, 1500.0f);
    for (int i = 0; i < t->n_lines; ++i) {
        const log_fig_line_t *l = &t->line[i];
        if (l->id == LOG_FIG_MEAN_CUR) {
            /* Run 1: bins 1460..1500us, (0.05 + 0.07 + 0.05 + 0.06 +
             * 0.05) / 5; run 2: 1480 and 1500us, the 1400us row out. */
            CHECK_NEAR(l->v[0], 0.056, TOL);
            CHECK_NEAR(l->v[1], 0.150, TOL);
        }
        if (l->id == LOG_FIG_PEAK_CUR) {
            CHECK_NEAR(l->v[1], 0.200, TOL);
        }
    }
}

/* Two AUTOMATIC TESTs: the first run's steps first, then the step only the
 * second holds; a step the second lacks has no value there; a 6.05V step
 * of the second is the first's 6.00V. */
TEST_CASE(atest_steps_are_matched_by_test_and_voltage_not_number)
{
    REQUIRE(load_file(0, "atest-two-steps.csv", LOG_PRESET_ATEST) == LOG_OK);
    REQUIRE(load_text(1,
                      "time (s);test;step;phase;command (us);set (V);"
                      "current (A)\n"
                      "0.0;BROWN-OUT;1;IDLE;1500;5.00;0.030\n"
                      "0.1;STEP;2;IDLE;1500;4.80;0.024\n"
                      "0.2;STEP;3;IDLE;1500;6.05;0.026\n",
                      LOG_PRESET_ATEST) == LOG_OK);
    const log_fig_run_t *runs[2] = { &g_f[0].run, &g_f[1].run };
    log_fig_table_t *t = &g_table;
    REQUIRE(log_fig_table(runs, 2, t));
    CHECK_EQ(t->n_steps, 3);
    int heads = 0;
    for (int i = 0; i < t->n_lines; ++i) {
        const log_fig_line_t *l = &t->line[i];
        if (l->id == LOG_FIG_STEP) {
            ++heads;
            if (heads == 1) {
                CHECK_EQ(l->step.test, LOG_FIG_TEST_STEP);
                CHECK_NEAR(l->step.set, 4.80, TOL);
                CHECK(l->ok[0] && l->ok[1]);
                CHECK_NEAR(l->v[1], 2.0, TOL);
            } else if (heads == 2) {
                /* The second file's 6.05V step is the first's 6.00V. */
                CHECK_NEAR(l->step.set, 6.00, TOL);
                CHECK(l->ok[0] && l->ok[1]);
                CHECK_NEAR(l->v[1], 3.0, TOL);
            } else {
                CHECK_EQ(l->step.test, LOG_FIG_TEST_BROWNOUT);
                CHECK(!l->ok[0] && l->ok[1]);
            }
        }
        if (l->id == LOG_FIG_IDLE_CUR && heads == 1) {
            CHECK_NEAR(l->v[0], 0.012, TOL);
            CHECK_NEAR(l->v[1], 0.024, TOL);
        }
    }
    CHECK_EQ(heads, 3);
}

/* Runs of two kinds, none and five are refused. */
TEST_CASE(the_table_refuses_mixed_kinds_and_bad_counts)
{
    REQUIRE(load_file(0, "limit-two-sides.csv", LOG_PRESET_LIMIT) == LOG_OK);
    REQUIRE(load_file(1, "sweep-triangle.csv", LOG_PRESET_SERVO) == LOG_OK);
    const log_fig_run_t *runs[5] = { &g_f[0].run, &g_f[1].run, &g_f[0].run,
                                     &g_f[0].run, &g_f[0].run };
    log_fig_table_t *t = &g_table;
    CHECK(!log_fig_table(runs, 2, t));
    CHECK(!log_fig_table(runs, 0, t));
    runs[1] = &g_f[0].run;
    CHECK(!log_fig_table(runs, 5, t));
    CHECK(log_fig_table(runs, 4, t));
    CHECK_EQ(t->n_files, 4);
    CHECK_EQ(log_fig_read(&g_f[0].src, &g_f[0].an, LOG_PRESET_MOTOR, &g_f[2].run),
             LOG_ERR_ARG);
}

/* A file past LOG_FIG_ROWS: the first LOG_FIG_ROWS rows are taken and cut
 * is set; one of exactly LOG_FIG_ROWS is whole.  file_rows counts the
 * file's rows either way. */
TEST_CASE(a_file_past_the_row_ceiling_is_cut_at_it)
{
    static char text[LOG_FIG_ROWS * 24 + 128];
    for (int extra = 0; extra <= 1; ++extra) {
        size_t at = (size_t)snprintf(text, sizeof(text),
                                     "time (s);current (A);pulse (us)\n");
        for (int i = 0; i < LOG_FIG_ROWS + extra; ++i) {
            at += (size_t)snprintf(text + at, sizeof(text) - at,
                                   "%.2f;0.1;%d\n", i * 0.05, 1000 + i % 500);
        }
        REQUIRE(load_text(0, text, LOG_PRESET_SERVO) == LOG_OK);
        CHECK_EQ(g_f[0].run.rows, LOG_FIG_ROWS);
        CHECK_EQ(g_f[0].run.cut, extra == 1);
        CHECK_EQ(g_f[0].run.file_rows, LOG_FIG_ROWS + extra);
    }
}

/* The table's writing: the value with its unit, a % difference rounded to
 * a whole %, an absolute one in the figure's unit, no % of a 0. */
TEST_CASE(values_and_differences_are_written_with_their_units)
{
    char buf[32];
    log_fig_format(LOG_FIG_MEAN_CUR, 0.182f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "0.182A");
    log_fig_format(LOG_FIG_TRAVEL_MEAN, 212.4f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "212ms");
    log_fig_format(LOG_FIG_GAIN, 10.326f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "10.33°/100us");
    log_fig_format(LOG_FIG_UNTIMED, 3.0f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "3");
    log_fig_format(LOG_FIG_MEAN_CUR, NAN, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "");
    log_fig_format_diff(LOG_FIG_MEAN_CUR, 0.182f, 0.2636f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "-31%");
    log_fig_format_diff(LOG_FIG_MEAN_CUR, 0.2636f, 0.182f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "+45%");
    log_fig_format_diff(LOG_FIG_TRAVEL_MEAN, 212.0f, 260.0f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "-48ms");
    log_fig_format_diff(LOG_FIG_CENTER, 0.5f, 0.5f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "0.00°");
    log_fig_format_diff(LOG_FIG_NOISE, 0.001f, 0.0f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "");
    log_fig_format_diff(LOG_FIG_STEP, 2.0f, 1.0f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "");
    log_fig_format_diff(LOG_FIG_MEAN_CUR, 0.1001f, 0.1f, buf, sizeof(buf));
    CHECK_STR_EQ(buf, "0%");
    for (int id = 0; id < LOG_FIG_COUNT; ++id) {
        CHECK(log_fig_meta((log_fig_id_t)id) != NULL);
        CHECK(log_fig_meta((log_fig_id_t)id)->key != NULL);
    }
    CHECK(log_fig_meta(LOG_FIG_COUNT) == NULL);
}

/* ----------------------------------------------------------- the JSON */

/** @brief The fixtures whose figures go into fixtures/log_fig.json. */
static const struct {
    const char *name;      /**< under fixtures/ */
    log_preset_id_t kind;  /**< its kind        */
} k_json[] = {
    { "limit-two-sides.csv", LOG_PRESET_LIMIT },
    { "sweep-triangle.csv", LOG_PRESET_SERVO },
    { "atest-two-steps.csv", LOG_PRESET_ATEST },
    { "servo-mg90s.csv", LOG_PRESET_ATEST },
    { "servo-1102hb.csv", LOG_PRESET_ATEST },
    { "servo-ms24-pdmini.csv", LOG_PRESET_ATEST },
};

/** @brief Append to the JSON text. */
static void put(char *out, size_t n, size_t *at, const char *fmt, ...)
    __attribute__((format(printf, 4, 5)));
static void put(char *out, size_t n, size_t *at, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    const int k = vsnprintf(out + *at, n - *at, fmt, ap);
    va_end(ap);
    *at += k > 0 ? (size_t)k : 0u;
    *at = *at < n ? *at : n - 1;
}

/* Each fixture's table as one run, written as JSON: one entry a line, its
 * figure's key, its step and its value at 5 significant digits.  The
 * committed file must equal it: a change to a figure's definition shows
 * as a diff of the file that the browser viewer is tested against. */
TEST_CASE(the_fixtures_figures_equal_the_committed_json)
{
    static char json[256 * 1024];
    size_t at = 0;
    log_fig_table_t *t = &g_table;
    put(json, sizeof(json), &at, "{\n  \"files\": [\n");
    for (size_t f = 0; f < sizeof(k_json) / sizeof(k_json[0]); ++f) {
        REQUIRE(load_file(0, k_json[f].name, k_json[f].kind) == LOG_OK);
        const log_fig_run_t *runs[1] = { &g_f[0].run };
        REQUIRE(log_fig_table(runs, 1, t));
        put(json, sizeof(json), &at,
            "    {\n      \"file\": \"%s\",\n      \"kind\": \"%s\",\n",
            k_json[f].name,
            k_json[f].kind == LOG_PRESET_LIMIT ? "LIMIT"
            : k_json[f].kind == LOG_PRESET_SERVO ? "SERVO" : "ATEST");
        if (t->matched) {
            put(json, sizeof(json), &at,
                "      \"range\": [%.5g, %.5g],\n", (double)t->lo,
                (double)t->hi);
        }
        put(json, sizeof(json), &at, "      \"figures\": [\n");
        for (int i = 0; i < t->n_lines; ++i) {
            const log_fig_line_t *l = &t->line[i];
            char step[32] = "";
            if (t->kind == LOG_PRESET_ATEST) {
                snprintf(step, sizeof(step), ", \"test\": %u, \"set\": %.2f",
                         (unsigned)l->step.test, (double)l->step.set);
            }
            char value[32] = "null";
            if (l->ok[0]) {
                snprintf(value, sizeof(value), "%.5g", (double)l->v[0]);
            }
            put(json, sizeof(json), &at,
                "        { \"key\": \"%s\"%s, \"value\": %s }%s\n",
                log_fig_meta(l->id)->key, step, value,
                i + 1 < t->n_lines ? "," : "");
        }
        put(json, sizeof(json), &at, "      ]\n    }%s\n",
            f + 1 < sizeof(k_json) / sizeof(k_json[0]) ? "," : "");
    }
    put(json, sizeof(json), &at, "  ]\n}\n");
    const char *path = "fixtures/log_fig.json";
    const char *write = getenv("LOG_FIG_JSON_WRITE");
    if (write != NULL && strcmp(write, "1") == 0) {
        FILE *fp = fopen(path, "wb");
        REQUIRE(fp != NULL);
        fwrite(json, 1, at, fp);
        fclose(fp);
    }
    FILE *fp = fopen(path, "rb");
    REQUIRE(fp != NULL);
    static char have[256 * 1024];
    const size_t n = fread(have, 1, sizeof(have) - 1, fp);
    fclose(fp);
    have[n] = '\0';
    if (n != at || memcmp(have, json, at) != 0) {
        T_FAIL("%s differs from the figures computed; run the suite with "
               "LOG_FIG_JSON_WRITE=1 to rewrite it", path);
    }
}

int main(void)
{
    RUN(limit_figures_match_the_hand_computed_answers);
    RUN(limit_of_one_row_gives_the_figures_one_row_can);
    RUN(a_constant_column_gives_a_flat_line_and_no_noise_no_span);
    RUN(no_angle_column_leaves_the_angle_figures_out);
    RUN(a_pulse_span_past_every_bin_count_stays_in_the_bins);
    RUN(servo_sweep_figures_match_the_hand_computed_answers);
    RUN(column_units_are_converted_or_the_column_refused);
    RUN(a_constant_pulse_has_no_range_and_one_reversal_no_period);
    RUN(a_reversal_without_a_current_is_left_out_of_the_peak);
    RUN(a_time_column_that_steps_back_gives_no_time_figures);
    RUN(an_empty_time_inside_the_reversal_window_is_skipped);
    RUN(large_absolute_times_keep_their_intervals);
    RUN(atest_figures_match_the_hand_computed_answers);
    RUN(an_aborted_runs_last_row_changes_no_figure);
    RUN(no_travel_value_leaves_the_travel_lines_out);
    RUN(an_empty_matched_range_leaves_only_the_figures_without_one);
    RUN(the_matched_range_is_the_part_every_run_covers);
    RUN(atest_steps_are_matched_by_test_and_voltage_not_number);
    RUN(the_table_refuses_mixed_kinds_and_bad_counts);
    RUN(a_file_past_the_row_ceiling_is_cut_at_it);
    RUN(values_and_differences_are_written_with_their_units);
    RUN(the_fixtures_figures_equal_the_committed_json);
    for (int k = 0; k < LOG_FIG_FILES; ++k) {
        log_fig_free(&g_f[k].run);
        free(g_f[k].text);
    }
    return test_summary("log_fig");
}
