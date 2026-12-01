/**
 * @file test_log_sweep.c
 * @brief A SERVO run against its pulse (log_sweep.h): the rising and the
 *        falling rows and the period, of a triangle, a sine and a square
 *        sweep the bench's curve drives servo_sim's servo through and the
 *        logger writes (servo_sweep_csv.h); a sweep with dwells; a run with
 *        one reversal and with none; a paused sweep; LIVE drags; and the
 *        rules' limits on runs made by hand: 3 and 4 reversals, 3 of 5 and
 *        4 of 6 periods that agree, a period 5% and 15% off, an end 1% and
 *        3% of the span off, rows without a number, no time column, more
 *        reversals than are kept; and the split from a file's pulse cells
 *        as read (log_sweep_split_cells()).
 *
 * The failures under test: a row in the other direction's trace; a
 * reversal not marked, or marked on a hold; a line joined across a
 * reversal; a period shown for a run that does not repeat, or missing for
 * one that does; a pause or a single odd period that moves the period.
 *
 * SPDX-License-Identifier: MIT
 */

#include "greatest.h"

#include <math.h>
#include <stddef.h>
#include <string.h>

#include "log_csv.h"
#include "log_marks.h"
#include "log_preset.h"
#include "log_sweep.h"
#include "servo_sweep_csv.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

static char g_csv[160 * 1024];
static log_analysis_t g_an;
static log_data_t g_data;
static log_markset_t g_mk;
static log_sweep_t g_sw;
static log_mem_ctx_t g_ctx;

/**
 * @brief Write @p run, read it back as SERVO PULSE's columns, its marks and
 *        its sweep.
 * @return true when every step went.
 */
static bool read_run(const sweep_csv_run_t *run)
{
    const size_t len = sweep_csv_make(g_csv, sizeof(g_csv), run);
    log_source_t src;
    log_source_memory(&src, &g_ctx, g_csv, len);
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    if (log_csv_analyse(&src, &opts, &g_an) != LOG_OK
        || log_preset_match(&g_an, "SERVO020.CSV") != LOG_PRESET_SERVO) {
        return false;
    }
    int picks[LOG_MAX_SERIES];
    const int n = log_preset_picks(LOG_PRESET_SERVO_PULSE, &g_an, picks,
                                   LOG_MAX_SERIES);
    log_data_free(&g_data);
    if (n != 4 || log_csv_build(&src, &g_an, picks, n, &g_data) != LOG_OK
        || strcmp(g_data.field[0].name, "pulse") != 0
        || log_marks_read(&src, &g_an, LOG_PRESET_SERVO_PULSE, &g_mk)
               != LOG_OK
        || g_mk.rows != g_data.count) {
        return false;
    }
    log_sweep_split(g_data.value[0], g_data.time, g_data.count, &g_mk, &g_sw);
    return true;
}

/** @brief Row @p i's trace. */
static int trace_of(int i)
{
    return g_mk.row[i] & LOG_ROW_TRACE;
}

/** @brief Whether row @p i turns. */
static bool turns(int i)
{
    return (g_mk.row[i] & LOG_ROW_TURN) != 0u;
}

/**
 * @brief Check every row of the run read: rising rows in trace 0, falling
 *        in trace 1, a hold in the trace of the move before it, a turn
 *        exactly where the direction changes.
 * @return the turns counted.
 */
static int check_split(void)
{
    const float *x = g_data.value[0];
    int dir = 0;
    int turned = 0;
    for (int i = 1; i < g_data.count; ++i) {
        const int step = (x[i] > x[i - 1]) ? 1 : (x[i] < x[i - 1]) ? -1 : 0;
        const bool turn = step != 0 && dir != 0 && step != dir;
        dir = (step != 0) ? step : dir;
        if (dir != 0) {
            CHECK_EQ(trace_of(i), dir > 0 ? 0 : 1);
        }
        CHECK_EQ(turns(i), turn);
        turned += turn;
    }
    CHECK(!turns(0));
    return turned;
}

/* ------------------------------------------------- runs of servo_sim */

/* A triangle of 0.1Hz, +-400 units, 60s: tops at 2.5s + 10s k, bottoms
 * 5s later, 12 reversals; period 10s within a row's 53ms. */
TEST_CASE(a_triangle_sweep_splits_at_each_reversal_and_shows_its_period)
{
    const sweep_csv_run_t run = { SWEEP_TRIANGLE, 100, 400, 0, 1133, 0, 0 };
    REQUIRE(read_run(&run));
    CHECK_EQ(g_data.count, 1133);
    CHECK_EQ(check_split(), 12);
    CHECK_EQ(g_sw.reversals, 12);
    CHECK_EQ(g_mk.n_traces, 2);
    CHECK(!g_mk.trace[0].falling);
    CHECK(g_mk.trace[1].falling);
    /* The first rows rise from the center. */
    CHECK_EQ(trace_of(0), 0);
    CHECK_EQ(g_sw.periods, 10);
    CHECK_EQ(g_sw.agree, 10);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 10.0f) < SWEEP_CSV_ROW_S);
}

/* A sine of the same rate: the same reversals and period. */
TEST_CASE(a_sine_sweep_splits_at_each_reversal_and_shows_its_period)
{
    const sweep_csv_run_t run = { SWEEP_SINE, 100, 400, 0, 1133, 0, 0 };
    REQUIRE(read_run(&run));
    CHECK_EQ(check_split(), 12);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 10.0f) < SWEEP_CSV_ROW_S);
}

/* A square of 0.2Hz: it starts at +400, its first jump down is the first
 * move and no reversal; each later jump is one, the flats hold the
 * direction of the jump before them. */
TEST_CASE(a_square_sweep_turns_at_each_jump_and_holds_on_its_flats)
{
    const sweep_csv_run_t run = { SWEEP_SQUARE, 200, 400, 0, 1133, 0, 0 };
    REQUIRE(read_run(&run));
    const int turned = check_split();
    CHECK_EQ(turned, g_sw.reversals);
    CHECK(g_sw.reversals >= 21 && g_sw.reversals <= 23);
    /* The rows before the first jump take its direction: down. */
    CHECK_EQ(trace_of(0), 1);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 5.0f) < SWEEP_CSV_ROW_S);
}

/* A triangle with 1000ms dwells: a cycle of 10s and two dwells, 12s. */
TEST_CASE(a_sweep_with_dwells_counts_them_in_its_period)
{
    const sweep_csv_run_t run = { SWEEP_TRIANGLE, 100, 400, 1000, 1133, 0,
                                  0 };
    REQUIRE(read_run(&run));
    (void)check_split();
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 12.0f) < SWEEP_CSV_ROW_S);
}

/* 6s of the triangle: up to the top at 2.5s, then down; one reversal, no
 * period. */
TEST_CASE(a_run_with_one_reversal_splits_and_has_no_period)
{
    const sweep_csv_run_t run = { SWEEP_TRIANGLE, 100, 400, 0, 113, 0, 0 };
    REQUIRE(read_run(&run));
    CHECK_EQ(check_split(), 1);
    CHECK_EQ(g_sw.reversals, 1);
    CHECK_EQ(g_sw.periods, 0);
    CHECK(!g_sw.periodic);
    CHECK_FEQ(g_sw.period_s, 0.0f);
    CHECK_EQ(trace_of(0), 0);
    CHECK_EQ(trace_of(g_data.count - 1), 1);
}

/* 2s of the triangle: up from the center only.  No reversal, one trace. */
TEST_CASE(a_run_with_no_reversal_is_one_rising_line)
{
    const sweep_csv_run_t run = { SWEEP_TRIANGLE, 100, 400, 0, 38, 0, 0 };
    REQUIRE(read_run(&run));
    CHECK_EQ(check_split(), 0);
    CHECK_EQ(g_sw.reversals, 0);
    CHECK(!g_sw.periodic);
    for (int i = 0; i < g_data.count; ++i) {
        CHECK_EQ(trace_of(i), 0);
    }
}

/* A triangle of 0.2Hz paused 3s from 21s: the pulse holds, the hold keeps
 * its direction, and the period stays 5s: the two periods across the pause
 * are left out. */
TEST_CASE(a_paused_sweep_keeps_its_period)
{
    const sweep_csv_run_t run = { SWEEP_TRIANGLE, 200, 400, 0, 1200, 21.0f,
                                  3.0f };
    REQUIRE(read_run(&run));
    (void)check_split();
    CHECK(g_sw.periods > g_sw.agree);
    CHECK_EQ(g_sw.periods - g_sw.agree, 2);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 5.0f) < SWEEP_CSV_ROW_S);
}

/* ---------------------------------------------------- runs by hand */

static float g_x[4096];
static float g_t[4096];

/**
 * @brief A zigzag from 0: up over h[0] rows, down over h[1], and on; each
 *        half spans 0 to @p amp but half @p odd, which ends at @p odd_end;
 *        a row every 0.1s.
 * @return the rows.
 */
static int zig(const int *h, int m, float amp, int odd, float odd_end)
{
    int n = 0;
    float x = 0.0f;
    g_x[n] = x;
    g_t[n] = 0.0f;
    ++n;
    for (int k = 0; k < m; ++k) {
        const bool up = (k % 2) == 0;
        const float end = (k == odd) ? odd_end : (up ? amp : 0.0f);
        const float from = x;
        for (int r = 1; r <= h[k]; ++r) {
            x = from + (end - from) * (float)r / (float)h[k];
            g_x[n] = x;
            g_t[n] = 0.1f * (float)n;
            ++n;
        }
    }
    return n;
}

/** @brief Split a zigzag of @p m halves into g_mk and g_sw. */
static void split_zig(const int *h, int m, int odd, float odd_end)
{
    memset(&g_mk, 0, sizeof(g_mk));
    const int n = zig(h, m, 100.0f, odd, odd_end);
    g_mk.rows = n;
    log_sweep_split(g_x, g_t, n, &g_mk, &g_sw);
}

/* 3 reversals measure one period: none shown.  4 measure two: shown. */
TEST_CASE(four_reversals_make_a_period_and_three_do_not)
{
    const int h[] = { 10, 10, 10, 10, 10 };
    split_zig(h, 4, -1, 0.0f);
    CHECK_EQ(g_sw.reversals, 3);
    CHECK_EQ(g_sw.periods, 1);
    CHECK(!g_sw.periodic);
    split_zig(h, 5, -1, 0.0f);
    CHECK_EQ(g_sw.reversals, 4);
    CHECK_EQ(g_sw.periods, 2);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 2.0f) < 1e-3f);
}

/* Periods of 2, 2, 2, 4 and 5s: 3 of 5 agree, under 2 in 3, none shown.
 * 2, 2, 2, 2, 4 and 5s: 4 of 6, shown, the mean of the four. */
TEST_CASE(two_in_three_periods_must_agree)
{
    const int h5[] = { 10, 10, 10, 10, 10, 30, 20, 10 };
    split_zig(h5, 8, -1, 0.0f);
    CHECK_EQ(g_sw.periods, 5);
    CHECK_EQ(g_sw.agree, 3);
    CHECK(!g_sw.periodic);
    const int h6[] = { 10, 10, 10, 10, 10, 10, 30, 20, 10 };
    split_zig(h6, 9, -1, 0.0f);
    CHECK_EQ(g_sw.periods, 6);
    CHECK_EQ(g_sw.agree, 4);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 2.0f) < 1e-3f);
}

/* Periods of 2, 2 and 2.1s: 2.1s is 5% off the median and agrees, so
 * the period is their mean.  2, 2 and 2.3s: 15% off, left out. */
TEST_CASE(a_period_agrees_within_ten_percent)
{
    const int in[] = { 10, 10, 10, 10, 11, 10 };
    split_zig(in, 6, -1, 0.0f);
    CHECK_EQ(g_sw.periods, 3);
    CHECK_EQ(g_sw.agree, 3);
    CHECK(fabsf(g_sw.period_s - (2.0f + 2.0f + 2.1f) / 3.0f) < 1e-3f);
    const int out[] = { 10, 10, 10, 10, 13, 10 };
    split_zig(out, 6, -1, 0.0f);
    CHECK_EQ(g_sw.agree, 2);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 2.0f) < 1e-3f);
}

/* One top 1% of the span short agrees; 3% short, no period. */
TEST_CASE(the_ends_agree_within_two_percent_of_the_span)
{
    const int h[] = { 10, 10, 10, 10, 10, 10 };
    split_zig(h, 6, 2, 99.0f);
    CHECK(g_sw.periodic);
    split_zig(h, 6, 2, 97.0f);
    CHECK_EQ(g_sw.agree, 3);
    CHECK(!g_sw.periodic);
    /* A bottom 3% high of three bottoms as well. */
    const int h8[] = { 10, 10, 10, 10, 10, 10, 10, 10 };
    split_zig(h8, 8, 3, 1.0f);
    CHECK(g_sw.periodic);
    split_zig(h8, 8, 3, 3.0f);
    CHECK(!g_sw.periodic);
}

/* LIVE drags: a hand's moves to uneven ends at uneven times. */
TEST_CASE(live_drags_have_no_period)
{
    static const float k_to[] = { 1700, 1350, 1820, 1450, 1600, 1200, 1900,
                                  1500, 1750, 1300 };
    static const int k_rows[] = { 22, 31, 9, 50, 13, 51, 40, 17, 28, 35 };
    int n = 0;
    float x = 1500.0f;
    g_x[n] = x;
    g_t[n] = 0.0f;
    ++n;
    for (size_t k = 0; k < sizeof(k_to) / sizeof(k_to[0]); ++k) {
        const float from = x;
        for (int r = 1; r <= k_rows[k]; ++r) {
            x = roundf(from + (k_to[k] - from) * (float)r / (float)k_rows[k]);
            g_x[n] = x;
            g_t[n] = SWEEP_CSV_ROW_S * (float)n;
            ++n;
        }
    }
    memset(&g_mk, 0, sizeof(g_mk));
    g_mk.rows = n;
    log_sweep_split(g_x, g_t, n, &g_mk, &g_sw);
    CHECK_EQ(g_sw.reversals, 9);
    CHECK_EQ(g_sw.periods, 7);
    CHECK(!g_sw.periodic);
    CHECK_FEQ(g_sw.period_s, 0.0f);
}

/* A row without a number is in no trace; the rows around it keep their
 * directions, and the turn after it is still found. */
TEST_CASE(a_row_without_a_number_is_in_no_trace)
{
    const int h[] = { 10, 10, 10, 10, 10 };
    memset(&g_mk, 0, sizeof(g_mk));
    const int n = zig(h, 5, 100.0f, -1, 0.0f);
    g_x[10] = NAN;     /* the top */
    g_x[11] = NAN;
    g_mk.rows = n;
    log_sweep_split(g_x, g_t, n, &g_mk, &g_sw);
    CHECK_EQ(g_mk.row[10] & LOG_ROW_TRACE, LOG_TRACE_NONE);
    CHECK_EQ(g_mk.row[11] & LOG_ROW_TRACE, LOG_TRACE_NONE);
    CHECK_EQ(g_mk.row[9] & LOG_ROW_TRACE, 0u);
    /* Row 12 (80) after row 9 (90): falling, a turn. */
    CHECK_EQ(g_mk.row[12] & LOG_ROW_TRACE, 1u);
    CHECK((g_mk.row[12] & LOG_ROW_TURN) != 0u);
    CHECK_EQ(g_sw.reversals, 4);
}

/* No time column: the split, no period.  No markers: the period alone.
 * Rows past mk->rows are left as they are. */
TEST_CASE(no_time_no_period_and_no_markers_the_period_alone)
{
    const int h[] = { 10, 10, 10, 10, 10 };
    memset(&g_mk, 0, sizeof(g_mk));
    const int n = zig(h, 5, 100.0f, -1, 0.0f);
    g_mk.rows = n;
    log_sweep_split(g_x, NULL, n, &g_mk, &g_sw);
    CHECK_EQ(g_sw.reversals, 4);
    CHECK(!g_sw.periodic);
    CHECK_EQ(g_mk.row[15] & LOG_ROW_TRACE, 1u);
    log_sweep_split(g_x, g_t, n, NULL, &g_sw);
    CHECK(g_sw.periodic);
    memset(&g_mk, 0xA5, sizeof(g_mk.row));
    g_mk.rows = 5;
    log_sweep_split(g_x, g_t, n, &g_mk, &g_sw);
    CHECK_EQ(g_mk.row[5], 0xA5u);
    /* A row's other flags stay; its trace and turn are the split's. */
    CHECK_EQ(g_mk.row[0], 0xA5u & ~(LOG_ROW_TRACE | LOG_ROW_TURN));
    /* NULL out does nothing, NULL x and no rows give no sweep. */
    log_sweep_split(g_x, g_t, n, &g_mk, NULL);
    log_sweep_split(NULL, g_t, n, NULL, &g_sw);
    CHECK_EQ(g_sw.reversals, 0);
    log_sweep_split(g_x, g_t, 0, NULL, &g_sw);
    CHECK(!g_sw.periodic);
}

/* 300 reversals: all counted, the first 256 kept, 254 periods. */
TEST_CASE(reversals_past_the_kept_ones_are_counted)
{
    int h[301];
    for (int k = 0; k < 301; ++k) {
        h[k] = 4;
    }
    memset(&g_mk, 0, sizeof(g_mk));
    const int n = zig(h, 301, 100.0f, -1, 0.0f);
    g_mk.rows = (n < LOG_MARKS_ROWS) ? n : LOG_MARKS_ROWS;
    log_sweep_split(g_x, g_t, n, &g_mk, &g_sw);
    CHECK_EQ(g_sw.reversals, 300);
    CHECK_EQ(g_sw.periods, LOG_SWEEP_TURNS_MAX - 2);
    CHECK(g_sw.periodic);
    CHECK(fabsf(g_sw.period_s - 0.8f) < 1e-3f);
}

/* A constant pulse: one rising line, no reversal. */
TEST_CASE(a_pulse_that_never_moves_is_one_rising_line)
{
    for (int i = 0; i < 20; ++i) {
        g_x[i] = 1500.0f;
        g_t[i] = 0.1f * (float)i;
    }
    memset(&g_mk, 0xFF, sizeof(g_mk.row));
    g_mk.rows = 20;
    log_sweep_split(g_x, g_t, 20, &g_mk, &g_sw);
    for (int i = 0; i < 20; ++i) {
        CHECK_EQ(g_mk.row[i] & (LOG_ROW_TRACE | LOG_ROW_TURN), 0u);
    }
    CHECK_EQ(g_sw.reversals, 0);
}

/* Codex's file: pulses 1000, 1500, 2000, 1500, 1000, 1500, 2000; the
 * series has no value on the second reversal (row 4).  The rising row
 * after it starts a new line: it never joins the first stroke's 2000us
 * point (row 2). */
TEST_CASE(a_turn_without_a_value_starts_its_trace_afresh)
{
    static const float k_x[] = { 1000, 1500, 2000, 1500, 1000, 1500, 2000 };
    memset(&g_mk, 0, sizeof(g_mk));
    g_mk.rows = 7;
    log_sweep_split(k_x, NULL, 7, &g_mk, &g_sw);
    REQUIRE((g_mk.row[3] & LOG_ROW_TURN) != 0u);
    REQUIRE((g_mk.row[5] & LOG_ROW_TURN) != 0u);
    log_link_t lk;
    log_link_start(&lk);
    int from[7];
    for (int i = 0; i < 7; ++i) {
        from[i] = log_link_step(&lk, i, g_mk.row[i], i != 5);
    }
    CHECK_EQ(from[0], -1);
    CHECK_EQ(from[1], 0);
    CHECK_EQ(from[2], 1);
    CHECK_EQ(from[3], 2);   /* the first turn joins from the top */
    CHECK_EQ(from[4], 3);
    CHECK_EQ(from[5], -1);  /* the turn without a value: not drawn */
    CHECK_EQ(from[6], -1);  /* and no line back to row 2 */
    /* With the value the turn joins from the bottom, row 6 from it. */
    log_link_start(&lk);
    for (int i = 0; i < 7; ++i) {
        from[i] = log_link_step(&lk, i, g_mk.row[i], true);
    }
    CHECK_EQ(from[5], 4);
    CHECK_EQ(from[6], 5);
    /* A row in no trace, NULL links. */
    CHECK_EQ(log_link_step(&lk, 7, LOG_TRACE_NONE, true), -1);
    CHECK_EQ(log_link_step(NULL, 7, 0u, true), -1);
    log_link_start(NULL);
}

/** @brief An allocator that refuses every request. */
static void *refuse_all(size_t bytes)
{
    (void)bytes;
    return NULL;
}

/* log_sweep_split_cells(): rows split by the cells as read.  Row 2's cell
 * is empty, row 3's is no number, row 5 is too short to hold the column:
 * each in no trace.  Row 4 turns from the last number, row 1's 1200.  NULL
 * arguments, a column outside the file and no rows are refused, and a
 * refused allocation leaves the markers and the sweep as they were. */
TEST_CASE(split_cells_reads_the_pulse_cells_as_read)
{
    static const char k_csv[] =
        "time (s);pulse (us)\n"
        "0.00;1000\n"
        "0.05;1200\n"
        "0.10;\n"
        "0.15;abc\n"
        "0.20;1100\n"
        "0.25\n"
        "0.30;1000\n";
    log_mem_ctx_t ctx;
    log_source_t src;
    log_source_memory(&src, &ctx, k_csv, strlen(k_csv));
    log_csv_opts_t opts;
    log_csv_opts_default(&opts);
    REQUIRE(log_csv_analyse(&src, &opts, &g_an) == LOG_OK);
    REQUIRE(g_an.row_count == 7);
    memset(&g_mk, 0, sizeof(g_mk));
    g_mk.rows = 7;
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, 1, NULL, 7, &g_mk, &g_sw),
             LOG_OK);
    CHECK_EQ(g_mk.n_traces, 2);
    CHECK_EQ(g_mk.row[0] & LOG_ROW_TRACE, 0u);
    CHECK_EQ(g_mk.row[1] & LOG_ROW_TRACE, 0u);
    CHECK_EQ(g_mk.row[2] & LOG_ROW_TRACE, (unsigned)LOG_TRACE_NONE);
    CHECK_EQ(g_mk.row[3] & LOG_ROW_TRACE, (unsigned)LOG_TRACE_NONE);
    CHECK_EQ(g_mk.row[4] & LOG_ROW_TRACE, 1u);
    CHECK((g_mk.row[4] & LOG_ROW_TURN) != 0u);
    CHECK_EQ(g_mk.row[5] & LOG_ROW_TRACE, (unsigned)LOG_TRACE_NONE);
    CHECK_EQ(g_mk.row[6] & LOG_ROW_TRACE, 1u);
    CHECK_EQ(g_sw.reversals, 1);
    /* Fewer rows than the file: the walk stops at them. */
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, 1, NULL, 2, NULL, &g_sw),
             LOG_OK);
    CHECK_EQ(g_sw.reversals, 0);
    /* Refused: nothing changes. */
    g_sw.reversals = 9;
    CHECK_EQ(log_sweep_split_cells(NULL, &g_an, 1, NULL, 7, &g_mk, &g_sw),
             LOG_ERR_ARG);
    CHECK_EQ(log_sweep_split_cells(&src, NULL, 1, NULL, 7, &g_mk, &g_sw),
             LOG_ERR_ARG);
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, 1, NULL, 7, &g_mk, NULL),
             LOG_ERR_ARG);
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, -1, NULL, 7, &g_mk, &g_sw),
             LOG_ERR_ARG);
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, 2, NULL, 7, &g_mk, &g_sw),
             LOG_ERR_ARG);
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, 1, NULL, 0, &g_mk, &g_sw),
             LOG_ERR_ARG);
    log_set_allocator(refuse_all, NULL);
    CHECK_EQ(log_sweep_split_cells(&src, &g_an, 1, NULL, 7, &g_mk, &g_sw),
             LOG_ERR_MEMORY);
    log_set_allocator(NULL, NULL);
    CHECK_EQ(g_sw.reversals, 9);
}

int main(void)
{
    RUN(a_turn_without_a_value_starts_its_trace_afresh);
    RUN(a_triangle_sweep_splits_at_each_reversal_and_shows_its_period);
    RUN(a_sine_sweep_splits_at_each_reversal_and_shows_its_period);
    RUN(a_square_sweep_turns_at_each_jump_and_holds_on_its_flats);
    RUN(a_sweep_with_dwells_counts_them_in_its_period);
    RUN(a_run_with_one_reversal_splits_and_has_no_period);
    RUN(a_run_with_no_reversal_is_one_rising_line);
    RUN(a_paused_sweep_keeps_its_period);
    RUN(four_reversals_make_a_period_and_three_do_not);
    RUN(two_in_three_periods_must_agree);
    RUN(a_period_agrees_within_ten_percent);
    RUN(the_ends_agree_within_two_percent_of_the_span);
    RUN(live_drags_have_no_period);
    RUN(a_row_without_a_number_is_in_no_trace);
    RUN(no_time_no_period_and_no_markers_the_period_alone);
    RUN(reversals_past_the_kept_ones_are_counted);
    RUN(a_pulse_that_never_moves_is_one_rising_line);
    RUN(split_cells_reads_the_pulse_cells_as_read);
    log_data_free(&g_data);
    return test_summary("log_sweep");
}
