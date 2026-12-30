/**
 * @file
 * @brief A SERVO run in LOGS' graph against its pulse (log_graph_int.h,
 *        log_sweep.h): MORE's X AXIS rows on a SERVO run and not on a
 *        MOTOR run or a SERVO run past 2,048 rows; X AXIS: PULSE draws the
 *        rising rows 2px in the series' colour and the falling rows 1px in
 *        its dim shade, a turn at each reversal; the period in the summary
 *        over the time and over the pulse, and none for a run with one
 *        reversal; X AXIS: TIME back; a file opened again opens over its
 *        time; COLUMNS where it was; the texts in German; two cursors
 *        over the pulse (log_cursors.h).
 *
 * The failures under test: a list that offers PULSE for a file the pulse
 * graph cannot take; a press on COLUMNS that switches the axis; the falling
 * direction drawn like the rising one; a period for a run that does not
 * repeat; a pulse axis that outlives its file; a row with an empty pulse
 * cell put in the trace of the row before it, in the graph and in a
 * comparison.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "gfx.h"
#include "log_compare.h"
#include "log_cursors.h"
#include "log_graph.h"
#include "log_preset.h"
#include "servo_sweep_csv.h"
#include "../../shared/ui/logs/log_compare_test.h"
#include "../../shared/ui/logs/log_cursors_test.h"
#include "../../shared/ui/logs/log_graph_test.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

/* ------------------------------------------------------------- the card */

/** @brief A triangle of 0.1Hz for 60s, 1,133 rows. */
static char g_tri[160 * 1024];
/** @brief 6s of it: one reversal. */
static char g_one[32 * 1024];
/** @brief 2,049 rows of it: one row past the pulse graph's ceiling. */
static char g_past[320 * 1024];

/** @brief 3 periods of a 10s triangle, 1000us to 2000us, 19 rows a
 *         second; rising stroke j draws 0.20A + 0.10A x j, falling 0.80A. */
static char g_steps[64 * 1024];
/** @brief The same run 0.05A higher, compared with it. */
static char g_steps2[64 * 1024];

/** @brief A SERVO run of 40 rows, 1000us up to 1200us and back, whose
 *         pulse cell is empty on row 10, the top's row after the rise. */
static char g_gap[16 * 1024];

/** @brief The card's files. */
static const struct {
    const char *name;
    const char *text;
} k_files[] = {
    { "SERVO020.CSV", g_tri },
    { "SERVO021.CSV", g_one },
    { "SERVO022.CSV", g_past },
    { "MOTOR042_kv1200.CSV", k_motor_run },
    { "SERVO030.CSV", g_steps },
    { "SERVO031.CSV", g_steps2 },
    { "SERVO032.CSV", g_gap },
};

/** @brief List hook: the card's files, one page. */
static int pulse_list(log_viewer_file_t *out, int max_entries,
                      log_viewer_page_t *page, void *ctx)
{
    (void)ctx;
    int n = 0;
    for (size_t i = 0; i < sizeof(k_files) / sizeof(k_files[0])
                       && n < max_entries; ++i, ++n) {
        memset(&out[n], 0, sizeof(out[n]));
        snprintf(out[n].name, sizeof(out[n].name), "%s", k_files[i].name);
        out[n].size = (uint64_t)strlen(k_files[i].text);
    }
    if (page != NULL) {
        page->ahead = 0;
        page->held = n;
    }
    return n;
}

static log_mem_ctx_t g_pulse_ctx;

/** @brief Open hook: a file of the card as an in-memory source. */
static bool pulse_open(const char *name, log_source_t *src, void *ctx)
{
    (void)ctx;
    for (size_t i = 0; i < sizeof(k_files) / sizeof(k_files[0]); ++i) {
        if (strcmp(name, k_files[i].name) == 0) {
            log_source_memory(src, &g_pulse_ctx, k_files[i].text,
                              strlen(k_files[i].text));
            return true;
        }
    }
    return false;
}

static const log_viewer_io_t k_pulse_io = {
    .list = pulse_list,
    .open = pulse_open,
    .volume = fake_volume,
    .mounts = fake_mounts,
};

/**
 * @brief A SERVO run whose rising strokes each draw another current.
 * @param buf  Takes the text.
 * @param cap  Its bytes.
 * @param add  Added to every current, A.
 */
static void make_steps(char *buf, size_t cap, float add)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
        "time (s);voltage (V);current (A);power (W);rpm (rpm);esc (C);"
        "motor (C);charge (mAh);energy (Wh);ina voltage (V);"
        "ina current (A);esc current (A);window;ch1 current (A);"
        "ch1 max (A);ch1 voltage (V);ch2 current (A);ch2 max (A);"
        "ch2 voltage (V);ch3 current (A);ch3 max (A);ch3 voltage (V);"
        "pulse (us);angle (deg);source;info\n");
    for (int i = 0; i < 570 && at < cap; ++i) {
        const float ts = (float)i / 19.0f;
        const float ph = fmodf(ts, 10.0f) / 10.0f;
        const bool up = ph < 0.5f;
        const float pulse = up ? 1000.0f + 2000.0f * ph
                               : 3000.0f - 2000.0f * ph;
        const int stroke = (int)(ts / 10.0f);
        const float cur = add + (up ? 0.20f + 0.10f * (float)stroke : 0.80f);
        at += (size_t)snprintf(buf + at, cap - at,
                               "%.3f;6.00;%.3f;;;;;;;;;;;;;;;;;;;;%.0f;%.1f;"
                               "measured;\n",
                               (double)ts, (double)cur, (double)pulse,
                               (double)((pulse - 1500.0f) / 10.0f));
    }
}

/** @brief Write g_gap: rows 0-9 rise by 20us, row 10's pulse is empty,
 *         rows 11-39 fall by 10us from 1170us. */
static void make_gap(void)
{
    size_t at = (size_t)snprintf(g_gap, sizeof(g_gap), "%s",
        "time (s);voltage (V);current (A);power (W);rpm (rpm);esc (C);"
        "motor (C);charge (mAh);energy (Wh);ina voltage (V);"
        "ina current (A);esc current (A);window;ch1 current (A);"
        "ch1 max (A);ch1 voltage (V);ch2 current (A);ch2 max (A);"
        "ch2 voltage (V);ch3 current (A);ch3 max (A);ch3 voltage (V);"
        "pulse (us);angle (deg);source;info\n");
    for (int i = 0; i < 40 && at < sizeof(g_gap); ++i) {
        char pulse[16] = "";
        if (i < 10) {
            snprintf(pulse, sizeof(pulse), "%d", 1000 + 20 * i);
        } else if (i > 10) {
            snprintf(pulse, sizeof(pulse), "%d", 1170 - 10 * (i - 11));
        }
        at += (size_t)snprintf(g_gap + at, sizeof(g_gap) - at,
                               "%.3f;6.00;0.200;;;;;;;;;;;;;;;;;;;;%s;0.0;"
                               "measured;\n",
                               (double)i / 19.0, pulse);
    }
}

/** @brief Write the card's SERVO runs, once. */
static void make_runs(void)
{
    static bool made;
    if (made) {
        return;
    }
    made = true;
    sweep_csv_run_t run = { SWEEP_TRIANGLE, 100, 400, 0, 1133, 0, 0 };
    (void)sweep_csv_make(g_tri, sizeof(g_tri), &run);
    run.rows = 113;
    (void)sweep_csv_make(g_one, sizeof(g_one), &run);
    run.rows = LOG_MARKS_ROWS + 1;
    (void)sweep_csv_make(g_past, sizeof(g_past), &run);
    make_steps(g_steps, sizeof(g_steps), 0.0f);
    make_steps(g_steps2, sizeof(g_steps2), 0.05f);
    make_gap();
}

/** @brief The screen fresh, the card in, @p name opened and drawn. */
static bool open_run(const char *name)
{
    make_runs();
    fresh();
    log_viewer_set_io(&k_pulse_io);
    log_viewer_refresh();
    if (log_viewer_show(LOG_TAB_BENCH, name, g_mounts) != LOG_SHOW_OPEN) {
        return false;
    }
    draw();
    return log_graph_shown();
}

/** @brief MORE tapped, then the list's row at @p cy. */
static void more_row(int cy)
{
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    draw();
    tap(LV_MORE_ROW_CX, cy);
    draw();
}

/** @brief Pixels of colour @p col over the plot. */
static int plot_count(gfx_color_t col)
{
    int n = 0;
    for (int y = LV_PV_TOP; y <= LV_PV_BOTTOM; ++y) {
        for (int x = LV_PV_X0; x < LV_PV_X0 + LV_PV_COLS; ++x) {
            n += s_fb[y * W + x] == col;
        }
    }
    return n;
}

/** @brief The dim shade the falling direction of series @p k is drawn in. */
static gfx_color_t fall_col(int k)
{
    return gfx_lerp(log_viewer_series_color(k), UI_PANEL_SUNK, 128);
}

/* ------------------------------------------------------------- the cases */

/* A SERVO run opens over its time with its period in the summary; MORE >
 * X AXIS: PULSE draws it over its pulse, `current`, `angle` and `voltage`,
 * the rows split at each of its 12 reversals. */
TEST_CASE(x_axis_pulse_draws_a_servo_run_over_its_pulse)
{
    char got[160];
    REQUIRE(open_run("SERVO020.CSV"));
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO);
    CHECK(log_graph_time());
    log_viewer_summary(got, sizeof(got));
    CHECK(strstr(got, "SERVO020.CSV   1133 ROWS   ") == got);
    CHECK(strstr(got, "SERVO RUN   PERIOD 10.0s") != NULL);
    more_row(LV_MORE_PULSE_CY);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO_PULSE);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_PLOT);
    REQUIRE(log_graph_shown());
    CHECK(!log_graph_time());
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_EQ(d->n_fields, 4);
    CHECK_STR_EQ(d->field[0].name, "pulse");
    CHECK_STR_EQ(d->field[1].name, "current");
    CHECK_STR_EQ(d->field[2].name, "angle");
    CHECK_STR_EQ(d->field[3].name, "voltage");
    const log_markset_t *mk = log_graph_marks();
    REQUIRE(mk != NULL);
    CHECK_EQ(mk->n_traces, 2);
    int turns = 0;
    for (int i = 0; i < mk->rows; ++i) {
        turns += (mk->row[i] & LOG_ROW_TURN) != 0u;
    }
    CHECK_EQ(turns, 12);
    /* Rows over the pulse: 1100us and 1900us at the plot's ends. */
    CHECK_EQ(log_graph_x_px(1100.0f), LV_PV_X0);
    CHECK_EQ(log_graph_x_px(1900.0f), LV_PV_X0 + LV_PV_COLS - 1);
    log_viewer_summary(got, sizeof(got));
    CHECK(strstr(got, "SERVO RUN   PERIOD 10.0s") != NULL);
    CHECK(log_graph_cursor_line(got, sizeof(got)));
    CHECK(strstr(got, "pulse ") == got);
}

/* Over the pulse each series is drawn twice: rising in its colour, falling
 * in its dim shade.  Hiding the series takes both. */
TEST_CASE(the_falling_direction_is_drawn_dim)
{
    REQUIRE(open_run("SERVO020.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    draw();
    const int rise = plot_count(log_viewer_series_color(1));
    const int fall = plot_count(fall_col(1));
    CHECK(rise > 2 * LV_PV_COLS);
    CHECK(fall > LV_PV_COLS / 2);
    /* Rising 2px, falling 1px: about twice as many pixels. */
    CHECK(rise > fall);
    /* The chip of `current` tapped twice: hidden, both directions gone. */
    tap(LV_GR_CHIP_CX(0), LV_GR_CHIP_CY);
    tap(LV_GR_CHIP_CX(0), LV_GR_CHIP_CY);
    CHECK(log_graph_hidden(1));
    draw();
    CHECK_EQ(plot_count(fall_col(1)), 0);
}

/* X AXIS: TIME brings the run back over its time; the list marks the axis
 * in force.  OPEN again opens over the time. */
TEST_CASE(x_axis_time_returns_and_a_reopened_file_opens_over_its_time)
{
    REQUIRE(open_run("SERVO020.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    /* The same row again: nothing changes. */
    more_row(LV_MORE_PULSE_CY);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO_PULSE);
    more_row(LV_MORE_TIME_CY);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO);
    CHECK(log_graph_time());
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    REQUIRE(log_viewer_show(LOG_TAB_BENCH, "SERVO020.CSV", g_mounts)
            == LOG_SHOW_OPEN);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO);
    CHECK(log_graph_time());
}

/* COLUMNS stands where it stands on every file: on a SERVO run it still
 * opens the import view. */
TEST_CASE(columns_stays_where_it_is_on_a_servo_run)
{
    REQUIRE(open_run("SERVO020.CSV"));
    more_row(LV_MORE_ROW_CY);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_IMPORT);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO);
}

/* A MOTOR run's list holds COLUMNS and COMPARE over it: a press where
 * TIME stands on a SERVO run closes the list and switches nothing. */
TEST_CASE(a_motor_run_has_no_x_axis_rows)
{
    g_bench_files = true;
    REQUIRE(open_run("MOTOR042_kv1200.CSV"));
    more_row(LV_MORE_TIME_CY);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_MOTOR);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_PLOT);
    /* The list closed on the press: MORE then COLUMNS still works. */
    more_row(LV_MORE_ROW_CY);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_IMPORT);
}

/* A SERVO run's list holds COMPARE on top, over X AXIS: TIME; it opens
 * the comparison's panel. */
TEST_CASE(a_servo_run_offers_compare_on_top)
{
    REQUIRE(open_run("SERVO020.CSV"));
    more_row(LV_MORE_COMPARE_SERVO_CY);
    CHECK(log_compare_panel_open());
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO);
}

/* Over its pulse a SERVO run is still a SERVO run: COMPARE's list offers
 * the folder's other SERVO runs. */
TEST_CASE(compare_over_the_pulse_lists_servo_runs)
{
    REQUIRE(open_run("SERVO020.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    more_row(LV_MORE_COMPARE_SERVO_CY);
    REQUIRE(log_compare_panel_open());
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    CHECK_EQ(log_compare_picking(), 1);
    int servo = 0;
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        servo += strncmp(log_compare_pick_name(r), "SERVO02", 7) == 0;
    }
    CHECK_EQ(servo, 2);
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        if (strcmp(log_compare_pick_name(r), "SERVO021.CSV") == 0) {
            tap(LV_CMP_PICK_CX, LV_CMP_PICK_CY(r - log_compare_pick_scroll()));
            draw();
        }
    }
    CHECK_STR_EQ(log_compare_name(1), "SERVO021.CSV");
    tap(LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    draw();
    CHECK_EQ(log_compare_files(), 2);
}

/* Compared over the pulse, each file's strokes link as on the single
 * file's graph: a stroke joins from the turn before it, never from the
 * last stroke of its direction, so no line runs back across the plot. */
TEST_CASE(compare_over_the_pulse_links_no_stroke_to_the_last)
{
    REQUIRE(open_run("SERVO030.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    more_row(LV_MORE_COMPARE_SERVO_CY);
    REQUIRE(log_compare_panel_open());
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        if (strcmp(log_compare_pick_name(r), "SERVO031.CSV") == 0) {
            tap(LV_CMP_PICK_CX, LV_CMP_PICK_CY(r - log_compare_pick_scroll()));
            draw();
        }
    }
    tap(LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    draw();
    REQUIRE(log_compare_files() == 2);
    /* The middle column crosses each file's 3 rising levels and its
     * falling one: 4 runs of its colour, and no line between them. */
    for (int f = 0; f < 2; ++f) {
        /* A column where file f's line pattern is on. */
        int x = log_compare_x_px(1500.0f);
        while (!log_compare_pattern_on(f, x - LV_PV_X0)) {
            ++x;
        }
        const gfx_color_t col = log_compare_color(f);
        int runs = 0;
        for (int y = LV_PV_TOP; y <= LV_PV_BOTTOM; ++y) {
            const bool on = s_fb[y * W + x] == col;
            runs += on && s_fb[(y - 1) * W + x] != col;
        }
        CHECK_EQ(runs, 4);
    }
}

/* 2,049 rows: past what the pulse graph holds, so no X AXIS rows. */
TEST_CASE(a_servo_run_past_2048_rows_has_no_x_axis_rows)
{
    REQUIRE(open_run("SERVO022.CSV"));
    CHECK_EQ(log_viewer_data()->count, LOG_MARKS_ROWS + 1);
    more_row(LV_MORE_PULSE_CY);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_SERVO);
}

/* One reversal: split over the pulse, no period in the summary. */
TEST_CASE(a_run_with_one_reversal_shows_no_period)
{
    char got[160];
    REQUIRE(open_run("SERVO021.CSV"));
    log_viewer_summary(got, sizeof(got));
    CHECK(strstr(got, "PERIOD") == NULL);
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    log_viewer_summary(got, sizeof(got));
    CHECK(strstr(got, "PERIOD") == NULL);
    CHECK(strstr(got, "SERVO021.CSV   113 ROWS   ") == got);
    const log_markset_t *mk = log_graph_marks();
    REQUIRE(mk != NULL);
    CHECK_EQ(mk->row[0] & LOG_ROW_TRACE, 0u);
    CHECK_EQ(mk->row[mk->rows - 1] & LOG_ROW_TRACE, 1u);
}

/* In German: the rows and the period's word. */
TEST_CASE(the_pulse_axis_speaks_german)
{
    char got[160];
    REQUIRE(open_run("SERVO020.CSV"));
    ui_text_set_language(UI_LANG_DE);
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    draw();
    tap(LV_MORE_ROW_CX, LV_MORE_PULSE_CY);
    draw();
    log_viewer_summary(got, sizeof(got));
    CHECK(strstr(got, "SERVO-LAUF   PERIODE 10.0s") != NULL);
    CHECK_STR_EQ(ui_tr(TX_LOG_X_PULSE), "X-ACHSE: PULS");
    CHECK_STR_EQ(ui_tr(TX_LOG_X_TIME), "X-ACHSE: ZEIT");
    ui_text_set_language(UI_LANG_EN);
}

/* Over the pulse: - + FIT grey, CURSOR and < take two cursors, the line under
 * the plot is in us, and each figure matches a direct sum over the rows
 * whose pulse lies from A's to B's (every row of the run is drawn). */
TEST_CASE(two_cursors_work_over_the_pulse)
{
    char got[160];
    REQUIRE(open_run("SERVO020.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    CHECK(!log_viewer_key_enabled(LV_PV_IN_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_FIT_CX, LV_FOOT_CY));
    const int a = log_viewer_cursor();
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    for (int i = 0; i < 20; ++i) {
        tap(LV_PV_PREV_CX, LV_FOOT_CY);
    }
    const int b = log_viewer_cursor_b();
    CHECK_EQ(log_viewer_cursor_a(), a);
    CHECK(b != a);
    log_viewer_readout(got, sizeof(got));
    CHECK(strstr(got, "A ") == got);
    CHECK(strstr(got, "us  |  B ") != NULL);
    const log_data_t *d = log_viewer_data();
    for (int k = 1; k < d->n_fields; ++k) {
        log_meas_t m;
        REQUIRE(log_viewer_meas(k, &m));
        const float *x = d->value[0];
        double sum = 0.0;
        int n = 0;
        for (int i = 0; i < d->count; ++i) {
            if (x[i] >= fminf(x[a], x[b]) && x[i] <= fmaxf(x[a], x[b])) {
                sum += (double)d->value[k][i];
                ++n;
            }
        }
        CHECK(n > 0);
        CHECK_EQ(m.n, n);
        CHECK(fabs(m.mean - sum / n) < 1e-9);
        CHECK(!m.has_slope);
    }
    draw();
    /* X AXIS: TIME loads the run again with one cursor. */
    more_row(LV_MORE_TIME_CY);
    CHECK_EQ(log_viewer_cursor_b(), -1);
}

/* Rows split by their pulse cells as read, as log_fig.c splits them: the
 * row whose pulse cell is empty is in no trace, not in the rising trace of
 * the value before it; the row after it turns to the falling trace. */
TEST_CASE(a_row_with_an_empty_pulse_cell_is_in_no_trace)
{
    REQUIRE(open_run("SERVO032.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    const log_markset_t *mk = log_graph_marks();
    REQUIRE(mk != NULL);
    REQUIRE(mk->rows == 40);
    CHECK_EQ(mk->row[9] & LOG_ROW_TRACE, 0u);
    CHECK_EQ(mk->row[10] & LOG_ROW_TRACE, (unsigned)LOG_TRACE_NONE);
    CHECK_EQ(mk->row[11] & LOG_ROW_TRACE, 1u);
    CHECK((mk->row[11] & LOG_ROW_TURN) != 0u);
    CHECK_EQ(mk->row[39] & LOG_ROW_TRACE, 1u);
    draw();
}

/* A compared file's rows split by its pulse cells as read, as the
 * reference's: its row with an empty pulse cell is in no trace. */
TEST_CASE(a_compared_row_with_an_empty_pulse_cell_is_in_no_trace)
{
    REQUIRE(open_run("SERVO030.CSV"));
    more_row(LV_MORE_PULSE_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    more_row(LV_MORE_COMPARE_SERVO_CY);
    REQUIRE(log_compare_panel_open());
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        if (strcmp(log_compare_pick_name(r), "SERVO032.CSV") == 0) {
            tap(LV_CMP_PICK_CX, LV_CMP_PICK_CY(r - log_compare_pick_scroll()));
            draw();
        }
    }
    tap(LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    draw();
    REQUIRE(log_compare_files() == 2);
    REQUIRE(strcmp(log_compare_name(1), "SERVO032.CSV") == 0);
    CHECK_EQ(log_compare_row_bits(1, 9) & LOG_ROW_TRACE, 0u);
    CHECK_EQ(log_compare_row_bits(1, 10) & LOG_ROW_TRACE, (unsigned)LOG_TRACE_NONE);
    CHECK_EQ(log_compare_row_bits(1, 11) & LOG_ROW_TRACE, 1u);
    CHECK((log_compare_row_bits(1, 11) & LOG_ROW_TURN) != 0u);
}

int main(void)
{
    RUN(x_axis_pulse_draws_a_servo_run_over_its_pulse);
    RUN(the_falling_direction_is_drawn_dim);
    RUN(x_axis_time_returns_and_a_reopened_file_opens_over_its_time);
    RUN(columns_stays_where_it_is_on_a_servo_run);
    RUN(a_motor_run_has_no_x_axis_rows);
    RUN(a_servo_run_offers_compare_on_top);
    RUN(compare_over_the_pulse_lists_servo_runs);
    RUN(compare_over_the_pulse_links_no_stroke_to_the_last);
    RUN(a_servo_run_past_2048_rows_has_no_x_axis_rows);
    RUN(a_run_with_one_reversal_shows_no_period);
    RUN(the_pulse_axis_speaks_german);
    RUN(two_cursors_work_over_the_pulse);
    RUN(a_row_with_an_empty_pulse_cell_is_in_no_trace);
    RUN(a_compared_row_with_an_empty_pulse_cell_is_in_no_trace);
    return test_summary("logview_pulse");
}

