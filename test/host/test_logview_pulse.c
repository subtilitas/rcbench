/**
 * @file test_logview_pulse.c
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
 * repeat; a pulse axis that outlives its file.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include <math.h>
#include <stdio.h>

#include "gfx.h"
#include "log_cursors.h"
#include "log_graph.h"
#include "log_preset.h"
#include "servo_sweep_csv.h"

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

/** @brief The card's files. */
static const struct {
    const char *name;
    const char *text;
} k_files[] = {
    { "SERVO020.CSV", g_tri },
    { "SERVO021.CSV", g_one },
    { "SERVO022.CSV", g_past },
    { "MOTOR042_kv1200.CSV", k_motor_run },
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

/* A MOTOR run's list holds COLUMNS alone: a press where PULSE stands on a
 * SERVO run closes the list and switches nothing. */
TEST_CASE(a_motor_run_has_no_x_axis_rows)
{
    g_bench_files = true;
    REQUIRE(open_run("MOTOR042_kv1200.CSV"));
    more_row(LV_MORE_PULSE_CY);
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_MOTOR);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_PLOT);
    /* The list closed on the press: MORE then COLUMNS still works. */
    more_row(LV_MORE_ROW_CY);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_IMPORT);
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

/* Over the pulse: - + FIT grey, A|B and < take two cursors, the line under
 * the plot is in us, and each figure matches a direct sum over the rows
 * from A to B (every row of the run is drawn). */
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
    CHECK_EQ(b, a - 20);
    log_viewer_readout(got, sizeof(got));
    CHECK(strstr(got, "A ") == got);
    CHECK(strstr(got, "us  |  B ") != NULL);
    const log_data_t *d = log_viewer_data();
    for (int k = 1; k < d->n_fields; ++k) {
        log_span_t sp;
        REQUIRE(log_viewer_span(k, &sp));
        double sum = 0.0;
        for (int i = b; i <= a; ++i) {
            sum += (double)d->value[k][i];
        }
        CHECK_EQ(sp.n, 21);
        CHECK(fabs((double)sp.mean - sum / 21.0) < 1e-4);
    }
    draw();
    /* X AXIS: TIME loads the run again with one cursor. */
    more_row(LV_MORE_TIME_CY);
    CHECK_EQ(log_viewer_cursor_b(), -1);
}

int main(void)
{
    RUN(x_axis_pulse_draws_a_servo_run_over_its_pulse);
    RUN(the_falling_direction_is_drawn_dim);
    RUN(x_axis_time_returns_and_a_reopened_file_opens_over_its_time);
    RUN(columns_stays_where_it_is_on_a_servo_run);
    RUN(a_motor_run_has_no_x_axis_rows);
    RUN(a_servo_run_past_2048_rows_has_no_x_axis_rows);
    RUN(a_run_with_one_reversal_shows_no_period);
    RUN(the_pulse_axis_speaks_german);
    RUN(two_cursors_work_over_the_pulse);
    return test_summary("logview_pulse");
}
