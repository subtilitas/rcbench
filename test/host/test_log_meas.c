/**
 * @file
 * @brief The figures between LOGS' two cursors (log_meas.h): values at A
 *        and at B, the difference, minimum, maximum, mean and peak to
 *        peak against a direct sum over 65,535 rows in either order; the
 *        slope; charge, energy and mean power against figures worked out by
 *        hand; the cells the reader fills in, rows of one time, steps in
 *        time at the threshold and past it; which voltage belongs to which
 *        current; the texts of the figures.
 *
 * The failures under test: a filled-in cell read as a measurement; a mean
 * that drifts over 65,535 rows; a charge that bridges a gap, or loses an
 * interval at each poll that wrote two rows; a sign lost with B before A
 * or on a negative current; an energy from the voltage of another source,
 * or a charge from a limit; a slope or a frequency over no time.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "log_csv.h"
#include "log_fields.h"
#include "log_meas.h"

/** @brief The most rows of a case: a log's largest build. */
#define ROWS 65535

static float g_t[ROWS];            /**< the times                       */
static float g_v[4][ROWS];         /**< the series                      */
static uint8_t g_have[ROWS];       /**< which cells are numbers         */

/** @brief A build of @p n rows at 0.1s, no series named yet. */
static log_data_t rows_of(int n)
{
    log_data_t d;
    memset(&d, 0, sizeof(d));
    d.count = n;
    d.time = g_t;
    d.have = g_have;
    d.median_dt_s = 0.1;
    snprintf(d.time_name, sizeof(d.time_name), "time");
    for (int i = 0; i < n; ++i) {
        g_t[i] = (float)(0.1 * i);
        g_have[i] = 0x0F;
    }
    return d;
}

/** @brief Add a series to a build. */
static int series(log_data_t *d, const char *name, const char *unit)
{
    const int k = d->n_fields++;
    d->value[k] = g_v[k];
    snprintf(d->field[k].name, sizeof(d->field[k].name), "%s", name);
    snprintf(d->field[k].unit, sizeof(d->field[k].unit), "%s", unit);
    return k;
}

/** @brief Row @p i's cell of series @p k is no number: it holds the value
 *         before it, as the reader leaves it. */
static void blank(int k, int i)
{
    g_have[i] &= (uint8_t)~(1u << k);
    g_v[k][i] = (i > 0) ? g_v[k][i - 1] : NAN;
}

/* 65,535 rows, the first to the last, in either order: the sums against a
 * direct one, the signs of the difference and the slope. */
TEST_CASE(the_whole_of_65535_rows_in_either_order)
{
    log_data_t d = rows_of(ROWS);
    const int k = series(&d, "current", "A");
    double sum = 0.0;
    for (int i = 0; i < ROWS; ++i) {
        g_v[k][i] = 1.0f + 0.001f * (float)(i % 1000);
        sum += (double)g_v[k][i];
    }
    log_meas_t m;
    log_meas_t r;
    CHECK(log_meas(&d, k, 0, ROWS - 1, NULL, &m));
    CHECK(log_meas(&d, k, ROWS - 1, 0, NULL, &r));
    CHECK_EQ(m.n, ROWS);
    CHECK(fabs(m.mean - sum / ROWS) < 1e-9);
    CHECK_FEQ(m.min, 1.0);
    CHECK(fabs(m.max - 1.999) < 1e-6);
    CHECK(fabs(m.pp - 0.999) < 1e-6);
    /* Row 65,534 is 534 in its thousand. */
    CHECK(fabs(m.diff - 0.534) < 1e-6);
    CHECK_FEQ(r.diff, -m.diff);
    CHECK_FEQ(r.a, m.b);
    CHECK_FEQ(r.mean, m.mean);
    /* The slope is the same line read either way. */
    CHECK(m.has_slope && r.has_slope);
    CHECK_FEQ(r.slope, m.slope);
    /* 6553.4s at a mean of about 1.5A: the charge counts forwards. */
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_OK);
    CHECK(!m.charge_gaps);
    CHECK(fabs(m.mah - m.mean * 6553.4 / 3.6) < 1.0);
    CHECK_FEQ(r.mah, m.mah);
}

/* One row and the same row twice: its value, no span to integrate. */
TEST_CASE(one_row_gives_its_value_and_no_figure_over_time)
{
    log_data_t d = rows_of(1);
    const int k = series(&d, "current", "A");
    const int u = series(&d, "voltage", "V");
    g_v[k][0] = 1.5f;
    g_v[u][0] = 8.0f;
    log_meas_t m;
    CHECK(log_meas(&d, k, 0, 0, NULL, &m));
    CHECK(m.at_a && m.at_b);
    CHECK_FEQ(m.a, 1.5);
    CHECK_FEQ(m.diff, 0.0);
    CHECK_EQ(m.n, 1);
    CHECK_FEQ(m.mean, 1.5);
    CHECK_FEQ(m.pp, 0.0);
    CHECK(!m.has_slope);
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_SPAN);
    CHECK_EQ((int)m.no_energy, (int)LOG_MEAS_NO_SPAN);
    double dt = 1.0;
    double hz = 1.0;
    CHECK(!log_meas_time(&d, 0, 0, &dt, &hz));
    CHECK_FEQ(dt, 0.0);
    CHECK_FEQ(hz, 0.0);
}

/* A row, a series or a pointer that is not there gives an empty answer. */
TEST_CASE(rows_and_series_outside_the_build_are_refused)
{
    log_data_t d = rows_of(5);
    const int k = series(&d, "current", "A");
    log_meas_t m = { .n = 7 };
    CHECK(!log_meas(&d, k, -1, 2, NULL, &m));
    CHECK_EQ(m.n, 0);
    CHECK(!log_meas(&d, k, 0, 5, NULL, &m));
    CHECK(!log_meas(&d, 5, 0, 2, NULL, &m));
    CHECK(!log_meas(&d, 1, 0, 2, NULL, &m));
    CHECK(!log_meas(&d, -1, 0, 2, NULL, &m));
    CHECK(!log_meas(&d, k, 2, -1, NULL, &m));
    CHECK(!log_meas(&d, k, 5, 0, NULL, &m));
    CHECK(!log_meas(NULL, k, 0, 2, NULL, &m));
    CHECK(!log_meas(&d, k, 0, 2, NULL, NULL));
    CHECK(!log_meas_current(NULL, 0, NULL));
    CHECK(!log_meas_current(&d, 4, NULL));
    CHECK_EQ(log_meas_voltage(&d, -1, NULL), -1);
    CHECK(!log_meas_time(&d, 0, 5, NULL, NULL));
    CHECK(!log_has_time(NULL));
}

/* 2A for 1s, then 2A to 4A over 1s at 5V: 5As are 1.3889mAh, 25J are
 * 0.0069444Wh, 12.5W on the mean. */
TEST_CASE(charge_energy_and_power_against_figures_by_hand)
{
    log_data_t d = rows_of(3);
    d.median_dt_s = 1.0;
    const int c = series(&d, "current", "A");
    const int u = series(&d, "voltage", "V");
    for (int i = 0; i < 3; ++i) {
        g_t[i] = (float)i;
        g_v[u][i] = 5.0f;
    }
    g_v[c][0] = 2.0f;
    g_v[c][1] = 2.0f;
    g_v[c][2] = 4.0f;
    log_meas_t m;
    CHECK(log_meas(&d, c, 0, 2, NULL, &m));
    CHECK(fabs(m.mah - 5.0 / 3.6) < 1e-12);
    CHECK(fabs(m.wh - 25.0 / 3600.0) < 1e-12);
    CHECK(fabs(m.watt - 12.5) < 1e-12);
    CHECK_FEQ(m.slope, 1.0);
    CHECK_FEQ(m.diff, 2.0);
    /* The voltage itself gives none of them. */
    CHECK(log_meas(&d, u, 0, 2, NULL, &m));
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_CURRENT);
    CHECK_EQ((int)m.no_energy, (int)LOG_MEAS_NO_CURRENT);
    /* A current of -4A takes back: 2A, 2A, -4A are 2As - 1As. */
    g_v[c][2] = -4.0f;
    CHECK(log_meas(&d, c, 2, 0, NULL, &m));
    CHECK(fabs(m.mah - 1.0 / 3.6) < 1e-12);
    CHECK(fabs(m.wh - 5.0 / 3600.0) < 1e-12);
    CHECK_FEQ(m.diff, 6.0);
    CHECK_FEQ(m.slope, -3.0);
    CHECK_FEQ(m.min, -4.0);
    /* The same in mA and mV. */
    snprintf(d.field[c].unit, sizeof(d.field[c].unit), "mA");
    snprintf(d.field[u].unit, sizeof(d.field[u].unit), "mV");
    CHECK(log_meas(&d, c, 0, 2, NULL, &m));
    CHECK(fabs(m.mah - 0.001 / 3.6) < 1e-15);
    CHECK(fabs(m.wh - 5e-6 / 3600.0) < 1e-18);
}

/* A cell the reader filled in is no number: none at the cursor, none in
 * the mean, and no trapezoid on either side of it. */
TEST_CASE(a_cell_without_a_number_is_a_gap)
{
    log_data_t d = rows_of(5);
    const int c = series(&d, "current", "A");
    for (int i = 0; i < 5; ++i) {
        g_v[c][i] = 1.0f + (float)i;
    }
    blank(c, 2);
    log_meas_t m;
    CHECK(log_meas(&d, c, 0, 4, NULL, &m));
    CHECK_EQ(m.n, 4);
    CHECK_FEQ(m.mean, (1.0 + 2.0 + 4.0 + 5.0) / 4.0);
    CHECK(m.charge_gaps);
    /* 1.5As and 4.5As a tenth each. */
    CHECK(fabs(m.mah - 0.6 / 3.6) < 1e-6);
    CHECK(log_meas(&d, c, 2, 4, NULL, &m));
    CHECK(!m.at_a);
    CHECK(m.at_b);
    CHECK_FEQ(m.diff, 0.0);
    CHECK(!m.has_slope);
    CHECK(log_meas(&d, c, 4, 2, NULL, &m));
    CHECK(!m.at_b);
    /* Only the blank between: numbers at both ends, no trapezoid. */
    CHECK(log_meas(&d, c, 1, 3, NULL, &m));
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_SPAN);
    CHECK(m.charge_gaps);
    CHECK(m.has_slope);
    /* Nothing but blanks. */
    blank(c, 0);
    CHECK(log_meas(&d, c, 0, 0, NULL, &m));
    CHECK_EQ(m.n, 0);
    CHECK_FEQ(m.max, 0.0);
    CHECK_FEQ(m.pp, 0.0);
}

/* A poll that read two windows writes two rows of one time, the sample in
 * the second: the instant holds a number, so nothing is lost. */
TEST_CASE(rows_of_one_time_are_one_instant)
{
    log_data_t d = rows_of(4);
    const int c = series(&d, "current", "A");
    g_t[2] = g_t[3];                      /* 0.0, 0.1, 0.3, 0.3 */
    for (int i = 0; i < 4; ++i) {
        g_v[c][i] = 2.0f;
    }
    blank(c, 2);
    log_meas_t m;
    CHECK(log_meas(&d, c, 0, 3, NULL, &m));
    CHECK(!m.charge_gaps);
    CHECK(fabs(m.mah - 0.6 / 3.6) < 1e-6);
    /* The sample past the cursor does not count: the instant is a gap. */
    CHECK(log_meas(&d, c, 0, 2, NULL, &m));
    CHECK(m.charge_gaps);
    CHECK(fabs(m.mah - 0.2 / 3.6) < 1e-6);
    /* The number first and the blank second. */
    g_have[2] = 0x0F;
    blank(c, 3);
    CHECK(log_meas(&d, c, 0, 3, NULL, &m));
    CHECK(!m.charge_gaps);
    CHECK(fabs(m.mah - 0.6 / 3.6) < 1e-6);
    /* Two numbers of one time: a slope over no time is none. */
    g_have[3] = 0x0F;
    g_v[c][3] = 3.0f;
    CHECK(log_meas(&d, c, 2, 3, NULL, &m));
    CHECK_FEQ(m.diff, 1.0);
    CHECK(!m.has_slope);
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_SPAN);
}

/* The threshold is 0.5s at 0.1s rows: a step of 0.5s counts, one of
 * 0.501s is left out; at 0.4s rows it is 1.2s. */
TEST_CASE(a_step_longer_than_the_threshold_is_left_out)
{
    log_data_t d = rows_of(3);
    const int c = series(&d, "current", "A");
    for (int i = 0; i < 3; ++i) {
        g_v[c][i] = 1.0f;
    }
    g_t[1] = 0.1f;
    g_t[2] = 0.6f;
    log_meas_t m;
    CHECK_EQ(log_gap_ms(&d), 500);
    CHECK(log_meas(&d, c, 0, 2, NULL, &m));
    CHECK(!m.charge_gaps);
    CHECK(fabs(m.mah - 0.6 / 3.6) < 1e-6);
    g_t[2] = 0.601f;
    CHECK(log_gap_before(&d, log_gap_ms(&d), 2));
    CHECK(log_meas(&d, c, 0, 2, NULL, &m));
    CHECK(m.charge_gaps);
    CHECK(fabs(m.mah - 0.1 / 3.6) < 1e-6);
    /* The value at the cursors and the slope do not mind the gap. */
    CHECK(m.at_a && m.at_b && m.has_slope);
    d.median_dt_s = 0.4;
    CHECK_EQ(log_gap_ms(&d), 1200);
    CHECK(log_meas(&d, c, 0, 2, NULL, &m));
    CHECK(!m.charge_gaps);
    CHECK(!log_gap_before(&d, 500, 0));
    CHECK(!log_gap_before(&d, 500, 3));
}

/* The energy has gaps of its own: a voltage missing. */
TEST_CASE(a_voltage_missing_is_a_gap_of_the_energy_alone)
{
    log_data_t d = rows_of(4);
    const int c = series(&d, "ch1 current", "A");
    const int u = series(&d, "ch1 voltage", "V");
    for (int i = 0; i < 4; ++i) {
        g_v[c][i] = 1.0f;
        g_v[u][i] = 4.0f;
    }
    blank(u, 3);
    log_meas_t m;
    CHECK(log_meas(&d, c, 0, 3, NULL, &m));
    CHECK(!m.charge_gaps);
    CHECK(m.energy_gaps);
    CHECK(fabs(m.wh - 0.8 / 3600.0) < 1e-8);
    /* The mean power is over the time that counts: 4W. */
    CHECK(fabs(m.watt - 4.0) < 1e-9);
}

/* No time column: values and figures over rows, nothing over time; the
 * same on an XY graph, which takes the rows it draws only. */
static bool even(int row, void *ctx)
{
    ++*(int *)ctx;
    return (row % 2) == 0;
}

TEST_CASE(without_time_and_on_an_xy_graph_nothing_is_over_time)
{
    log_data_t d = rows_of(5);
    const int c = series(&d, "current", "A");
    (void)series(&d, "voltage", "V");
    for (int i = 0; i < 5; ++i) {
        g_v[c][i] = (i % 2) ? 100.0f : (float)i;
    }
    int asked = 0;
    const log_meas_rows_t xy = { .timed = false, .use = even, .ctx = &asked };
    log_meas_t m;
    CHECK(log_meas(&d, c, 0, 4, &xy, &m));
    CHECK(asked > 0);
    CHECK_EQ(m.n, 3);
    CHECK_FEQ(m.max, 4.0);
    CHECK_FEQ(m.diff, 4.0);
    CHECK(!m.has_slope);
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_TIME);
    CHECK_EQ((int)m.no_energy, (int)LOG_MEAS_NO_TIME);
    d.time_name[0] = '\0';
    CHECK(log_meas(&d, c, 0, 4, NULL, &m));
    CHECK_EQ(m.n, 5);
    CHECK(!m.has_slope);
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_TIME);
    double dt = 1.0;
    CHECK(!log_meas_time(&d, 0, 4, &dt, NULL));
    CHECK_FEQ(dt, 0.0);
}

/* On an XY graph the rows between are those between the two lines: rows of
 * both directions, and none past a line that lies between in the file. */
TEST_CASE(an_xy_graph_takes_the_rows_between_the_two_lines)
{
    log_data_t d = rows_of(7);
    const int x = series(&d, "pulse", "us");
    const int k = series(&d, "current", "A");
    static const float k_x[] = { 3, 2, 1, 0, 1, 2, 3 };
    for (int i = 0; i < 7; ++i) {
        g_v[x][i] = k_x[i];
        g_v[k][i] = (float)(10 * i);
    }
    const log_meas_rows_t xy = { .timed = false, .x = d.value[x] };
    log_meas_t m;
    /* From x 1 at row 2 to x 2 at row 5: rows 1, 2, 4 and 5, not 3. */
    for (int turn = 0; turn < 2; ++turn) {
        CHECK(log_meas(&d, k, turn ? 5 : 2, turn ? 2 : 5, &xy, &m));
        CHECK_EQ(m.n, 4);
        CHECK_FEQ(m.min, 10.0);
        CHECK_FEQ(m.max, 50.0);
        CHECK_FEQ(m.mean, 30.0);
        CHECK_FEQ(m.diff, turn ? -30.0 : 30.0);
    }
    /* One row: every row of its x. */
    CHECK(log_meas(&d, k, 0, 0, &xy, &m));
    CHECK_EQ(m.n, 2);
    CHECK_FEQ(m.max, 60.0);
}

/* 1.5s apart either way: 0.67Hz. */
TEST_CASE(the_time_between_and_its_frequency)
{
    const log_data_t d = rows_of(16);
    double dt = 0.0;
    double hz = 0.0;
    char text[32];
    CHECK(log_meas_time(&d, 15, 0, &dt, &hz));
    CHECK(fabs(dt + 1.5) < 1e-6);
    CHECK(fabs(hz - 1.0 / 1.5) < 1e-6);
    log_meas_text(text, sizeof(text), hz, "Hz");
    CHECK_STR_EQ(text, "0.67Hz");
}

/* Which voltage a current's energy takes. */
TEST_CASE(a_current_takes_the_voltage_of_its_own_source_only)
{
    static const struct {
        const char *cur;
        const char *volt;
        bool pair;
    } k[] = {
        { "current", "voltage", true },
        { "Current", "VOLTAGE", true },
        { "ina current", "ina voltage", true },
        { "ch1 current", "ch1 voltage", true },
        { "out 12 current", "out 12 voltage", true },
        { "out 3 0x4A ch2 current", "out 3 0x4a ch2 voltage", true },
        { "port 4 current", "port 4 voltage", true },
        { "supply current", "supply voltage", true },
        { "supply 0x43 ch3 current", "supply 0x43 ch3 voltage", true },
        { "rail a current", "rail a voltage", true },
        { "prog 5v current", "prog 5v voltage", true },
        { "node s9 current", "node s9 voltage", true },
        { "s1 current", "s1 voltage", true },
        { "ch1 current", "ch2 voltage", false },
        { "ch1 current", "ch1 voltages", false },
        { "ch1 current", "ch1 volt", false },
        { "out 1 current", "out 12 voltage", false },
        { "current", "ina voltage", false },
        { "ina current", "voltage", false },
        { "out  current", "out  voltage", false },
        { "out 3 0xZZ ch2 current", "out 3 0xZZ ch2 voltage", false },
        { "esc current", "esc voltage", false },
        { "esc current", "voltage", false },
        { "battery current", "battery voltage", false },
        { "Strom", "Spannung", false },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        log_data_t d = rows_of(2);
        const int u = series(&d, k[i].volt, "V");
        const int c = series(&d, k[i].cur, "A");
        CHECK(log_meas_current(&d, c, NULL));
        CHECK_EQ(log_meas_voltage(&d, c, NULL), k[i].pair ? u : -1);
        /* A voltage has none, and one in another unit is none. */
        CHECK_EQ(log_meas_voltage(&d, u, NULL), -1);
        snprintf(d.field[u].unit, sizeof(d.field[u].unit), "%%");
        CHECK_EQ(log_meas_voltage(&d, c, NULL), -1);
    }
}

/* A setting, a level and a peak are in A and give no charge. */
TEST_CASE(a_limit_a_level_and_a_peak_are_no_current)
{
    static const char *const k_not[] = { "limit", "Free", "threshold",
                                         "ch1 max", "s4 max" };
    for (size_t i = 0; i < sizeof(k_not) / sizeof(k_not[0]); ++i) {
        log_data_t d = rows_of(2);
        CHECK(!log_meas_current(&d, series(&d, k_not[i], "A"), NULL));
    }
    log_data_t d = rows_of(2);
    double f = 0.0;
    CHECK(log_meas_current(&d, series(&d, "maximal", "\xC2\xB5" "A"), &f));
    CHECK_FEQ(f, 1e-6);
    CHECK(!log_meas_current(&d, series(&d, "current", "V"), NULL));
    const int k = series(&d, "current", "A");
    d.field[k].mixed_units = true;
    CHECK(!log_meas_current(&d, k, NULL));
}

/* The decimals of a figure's size; -0 reads 0. */
TEST_CASE(a_figures_text_has_the_decimals_of_its_size)
{
    static const struct {
        double v;
        const char *text;
    } k[] = {
        { 1234.6, "1235W" }, { -100.0, "-100W" }, { 99.96, "100W" }, { 99.94, "99.9W" }, { 9.996, "10.0W" },
        { 12.34, "12.3W" }, { 9.876, "9.88W" }, { 0.1, "0.10W" }, { 0.0996, "0.10W" },
        { 0.0567, "0.057W" }, { 0.00537, "0.0054W" },
        { 0.000537, "0.00054W" }, { 0.0000537, "0.000054W" },
        { 0.0, "0W" }, { -1e-9, "0.000000W" }, { NAN, "---" },
        { INFINITY, "---" },
    };
    char text[32];
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        log_meas_text(text, sizeof(text), k[i].v, "W");
        CHECK_STR_EQ(text, k[i].text);
    }
    log_meas_text(NULL, 5, 1.0, "W");
    text[0] = 'x';
    log_meas_text(text, 0, 1.0, "W");
    CHECK_EQ(text[0], 'x');
}

/* The reader's build marks the cells that are numbers. */
TEST_CASE(the_reader_marks_the_cells_that_are_numbers)
{
    static const char k_csv[] = "time (s);current (A);voltage (V)\n"
                                "0.0;;5.0\n0.1;1.0;\n0.2;n/a;5.2\n"
                                "0.3;3.0;5.3\n0.4;;\n0.5;4.0;5.5\n"
                                "0.6;4.0;5.5\n0.7;4.0;5.5\n0.8;4.0;5.5\n"
                                "0.9;4.0;5.5\n";
    log_source_t src;
    log_mem_ctx_t mem;
    log_source_memory(&src, &mem, k_csv, sizeof(k_csv) - 1u);
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    static log_analysis_t an;
    CHECK_EQ((int)log_csv_analyse(&src, &opts, &an), (int)LOG_OK);
    const int cols[2] = { 1, 2 };
    log_data_t d;
    CHECK_EQ((int)log_csv_build(&src, &an, cols, 2, &d), (int)LOG_OK);
    static const char *const k_want[2] = { "0101011111", "1011011111" };
    for (int k = 0; k < 2; ++k) {
        for (int i = 0; i < d.count; ++i) {
            CHECK_EQ(log_data_have(&d, k, i), k_want[k][i] == '1');
        }
    }
    /* The trace still holds the value before. */
    CHECK_FEQ(d.value[0][2], 1.0f);
    CHECK(!log_data_have(&d, 2, 0));
    CHECK(!log_data_have(&d, -1, 0));
    CHECK(!log_data_have(&d, 0, 10));
    CHECK(!log_data_have(&d, 0, -1));
    CHECK(!log_data_have(NULL, 0, 0));
    log_data_free(&d);
    CHECK(d.have == NULL);
}

int main(void)
{
    RUN(the_whole_of_65535_rows_in_either_order);
    RUN(one_row_gives_its_value_and_no_figure_over_time);
    RUN(rows_and_series_outside_the_build_are_refused);
    RUN(charge_energy_and_power_against_figures_by_hand);
    RUN(a_cell_without_a_number_is_a_gap);
    RUN(rows_of_one_time_are_one_instant);
    RUN(a_step_longer_than_the_threshold_is_left_out);
    RUN(a_voltage_missing_is_a_gap_of_the_energy_alone);
    RUN(without_time_and_on_an_xy_graph_nothing_is_over_time);
    RUN(an_xy_graph_takes_the_rows_between_the_two_lines);
    RUN(the_time_between_and_its_frequency);
    RUN(a_current_takes_the_voltage_of_its_own_source_only);
    RUN(a_limit_a_level_and_a_peak_are_no_current);
    RUN(a_figures_text_has_the_decimals_of_its_size);
    RUN(the_reader_marks_the_cells_that_are_numbers);
    return test_summary("log_meas");
}
