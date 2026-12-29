/**
 * @file
 * @brief LOGS' plot keys and two cursors (log_cursors.h): `-`, `+` and FIT
 *        on a MOTOR run over its time and on a file plotted by row number,
 *        at both ends of the file and at 8 rows; the hold-repeat of `<`
 *        and its timing; a press that slides off a key; CURSOR setting B
 *        and removing it; the figures between the cursors against a direct
 *        sum, zoomed and whole; the line under the plot in English and
 *        German; the XY graph's grey zoom keys; and a turn
 *        of the knob and the Dial, one window computation a turn; a
 *        cursor on an END row's event line.
 *
 * The failures under test: a zoom that loses the cursor's row or goes
 * under 8 rows; a key that steps on its press, steps again on the release
 * after repeating, or repeats after the finger left it; a repeat faster or
 * slower than the bench's key rate; B set where A stands or off the plot; figures
 * that change with the window or take a row past a cursor; a knob that
 * moves the cursor off the plot or drops its remainder; a turn that
 * computes the window once a row; a cursor hidden by an event line of its
 * colour.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include <math.h>
#include <stdio.h>

#include "log_cursors.h"
#include "log_graph.h"
#include "log_preset.h"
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

/** @brief The plot's first and last pixel column. */
#define PLOT_X0 LV_PV_X0
#define PLOT_X1 (LV_PV_X0 + LV_PV_COLS - 1)

/* ------------------------------------------------------------- the card */

/** @brief A MOTOR run of 200 rows at 0.1s; a file of 100 rows no kind
 *         matches, without a time column. */
static char g_motor[32 * 1024];
static char g_rows[8 * 1024];
/** @brief A LIMIT RUN of 11 rows, 1500us down to 1400us. */
static char g_limit[4 * 1024];
/** @brief A MOTOR run of 50 rows at 0.1s and its END row at 5.0s. */
static char g_ended[8 * 1024];

static const struct {
    const char *name;
    const char *text;
} k_files[] = {
    { "MOTOR060.CSV", g_motor },
    { "DATA.CSV", g_rows },
    { "LIMIT061.CSV", g_limit },
    { "MOTOR062.CSV", g_ended },
};

/** @brief Write the three files. */
static void make_files(void)
{
    size_t at = (size_t)snprintf(g_motor, sizeof(g_motor),
                                 "time (s);voltage (V);current (A);"
                                 "rpm (rpm);throttle (%%);source\n");
    for (int i = 0; i < 200; ++i) {
        at += (size_t)snprintf(g_motor + at, sizeof(g_motor) - at,
                               "%.1f;%.2f;%.2f;%d;%d;measured\n",
                               0.1 * (double)i, 12.0 - 0.01 * (double)i,
                               0.5 + 0.03 * (double)(i % 50), 1000 + 10 * i,
                               i / 2);
    }
    at = (size_t)snprintf(g_rows, sizeof(g_rows), "a;b\n");
    for (int i = 0; i < 100; ++i) {
        /* No column rises over the file: no time column. */
        at += (size_t)snprintf(g_rows + at, sizeof(g_rows) - at, "%d;%d\n",
                               (i * 37) % 100, i % 10);
    }
    at = (size_t)snprintf(g_limit, sizeof(g_limit),
                          "row;search;side;pulse (us);current (A);"
                          "voltage (V);angle (deg);state;free (A);"
                          "threshold (A);end point (us);info\n");
    for (int i = 0; i <= 10; ++i) {
        at += (size_t)snprintf(g_limit + at, sizeof(g_limit) - at,
                               "%d;1;LOW;%d;%.3f;6.00;%.2f;%s;0.050;%s;;\n",
                               i + 1, 1500 - 10 * i, 0.050 + 0.01 * i,
                               -0.4 * i, i < 2 ? "BASE" : "FREE",
                               i < 2 ? "" : "0.200");
    }
    at = (size_t)snprintf(g_ended, sizeof(g_ended),
                          "time (s);voltage (V);current (A);rpm (rpm);"
                          "throttle (%%);source;event\n");
    for (int i = 0; i < 50; ++i) {
        at += (size_t)snprintf(g_ended + at, sizeof(g_ended) - at,
                               "%.1f;%.2f;%.2f;%d;%d;measured;\n",
                               0.1 * (double)i, 12.0 - 0.01 * (double)i,
                               0.5 + 0.03 * (double)i, 1000 + 10 * i, i);
    }
    (void)snprintf(g_ended + at, sizeof(g_ended) - at, "5.0;;;;;;END\n");
}

/** @brief List hook: the card's files, one page. */
static int card_list(log_viewer_file_t *out, int max_entries,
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

static log_mem_ctx_t g_card_ctx;

/** @brief Open hook: a file of the card as an in-memory source. */
static bool card_open(const char *name, log_source_t *src, void *ctx)
{
    (void)ctx;
    for (size_t i = 0; i < sizeof(k_files) / sizeof(k_files[0]); ++i) {
        if (strcmp(name, k_files[i].name) == 0) {
            log_source_memory(src, &g_card_ctx, k_files[i].text,
                              strlen(k_files[i].text));
            return true;
        }
    }
    return false;
}

static const log_viewer_io_t k_card_io = {
    .list = card_list,
    .open = card_open,
    .volume = fake_volume,
    .mounts = fake_mounts,
};

/** @brief The screen fresh, the card in, @p name opened and drawn: the
 *         plot for a run, the import view for DATA.CSV, whose PLOT then
 *         draws it by row number. */
static bool open_on(const char *name)
{
    fresh();
    make_files();
    log_viewer_set_io(&k_card_io);
    log_viewer_refresh();
    if (log_viewer_show(LOG_TAB_BENCH, name, g_mounts) != LOG_SHOW_OPEN) {
        return false;
    }
    if (log_viewer_view() == LOG_VIEW_IMPORT) {
        tap(PLOT_X, IM_BTN_CY);
    }
    draw();
    return log_viewer_view() == LOG_VIEW_PLOT && log_viewer_data() != NULL;
}

/** @brief The window's first row and its rows. */
static void window(int *first, int *count)
{
    log_viewer_window(first, count);
}

/** @brief Frames of @p dt_s for @p frames frames. */
static void frames(int frames, float dt_s)
{
    for (int i = 0; i < frames; ++i) {
        screen()->tick(dt_s);
    }
}

/** @brief The figures of series @p k over the rows from @p a to @p b, or
 *         of an XY graph's rows drawn whose x lies from @p a's to @p b's,
 *         summed here. */
static log_meas_t direct(int k, int a, int b, bool xy)
{
    const log_data_t *d = log_viewer_data();
    const log_markset_t *mk = log_graph_marks();
    const float *x = d->value[0];
    log_meas_t m = { 0 };
    double sum = 0.0;
    for (int i = 0; i < d->count; ++i) {
        const bool in = xy ? (mk->row[i] & LOG_ROW_TRACE) != LOG_TRACE_NONE
                                 && x[i] >= fminf(x[a], x[b])
                                 && x[i] <= fmaxf(x[a], x[b])
                           : i >= (a < b ? a : b) && i <= (a < b ? b : a);
        if (!in) {
            continue;
        }
        const double v = (double)d->value[k][i];
        m.min = (m.n == 0 || v < m.min) ? v : m.min;
        m.max = (m.n == 0 || v > m.max) ? v : m.max;
        sum += v;
        ++m.n;
    }
    m.mean = m.n ? sum / m.n : 0.0;
    return m;
}

/* ------------------------------------------------------------- the cases */

/* A MOTOR run over its time: + halves the range around the cursor, which
 * stands at the run's end and stays there; + stops at 8 rows; - doubles;
 * FIT shows the whole run, then - and FIT are grey. */
TEST_CASE(plus_minus_and_fit_zoom_a_time_run_around_the_cursor)
{
    REQUIRE(open_on("MOTOR060.CSV"));
    REQUIRE(log_graph_time());
    int w0 = 0;
    int wn = 0;
    window(&w0, &wn);
    CHECK_EQ(w0, 0);
    CHECK_EQ(wn, 200);
    CHECK_EQ(log_viewer_cursor(), 199);
    CHECK(!log_viewer_key_enabled(LV_PV_OUT_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_FIT_CX, LV_FOOT_CY));
    CHECK(log_viewer_key_enabled(LV_PV_IN_CX, LV_FOOT_CY));

    /* 19.9s halved: 9.95s to 19.9s, rows 99 to 199. */
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    window(&w0, &wn);
    CHECK_EQ(w0, 99);
    CHECK_EQ(wn, 101);
    CHECK_EQ(log_viewer_cursor(), 199);
    CHECK_EQ(log_graph_row_px(199), PLOT_X1);
    draw();
    /* Down to 8 rows and no further. */
    for (int i = 0; i < 12; ++i) {
        tap(LV_PV_IN_CX, LV_FOOT_CY);
    }
    window(&w0, &wn);
    CHECK_EQ(wn, 8);
    CHECK_EQ(w0 + wn, 200);
    CHECK_EQ(log_viewer_cursor(), 199);
    CHECK(!log_viewer_key_enabled(LV_PV_IN_CX, LV_FOOT_CY));
    /* - widens: 8 rows of 0.7s to about 1.4s. */
    tap(LV_PV_OUT_CX, LV_FOOT_CY);
    window(&w0, &wn);
    CHECK(wn > 8 && wn <= 16);
    CHECK_EQ(w0 + wn, 200);
    /* FIT: the whole run; - and FIT grey again. */
    tap(LV_PV_FIT_CX, LV_FOOT_CY);
    window(&w0, &wn);
    CHECK_EQ(w0, 0);
    CHECK_EQ(wn, 200);
    CHECK(!log_viewer_key_enabled(LV_PV_FIT_CX, LV_FOOT_CY));
    draw();
}

/* The cursor on the run's first row: + keeps the window at the start. */
TEST_CASE(zoom_at_the_runs_first_row_keeps_the_window_at_the_start)
{
    REQUIRE(open_on("MOTOR060.CSV"));
    tap(PLOT_X0, LV_PV_CY);
    CHECK_EQ(log_viewer_cursor(), 0);
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = -1;
    int wn = 0;
    window(&w0, &wn);
    CHECK_EQ(w0, 0);
    CHECK(wn >= 100 && wn <= 101);
    CHECK_EQ(log_graph_row_px(0), PLOT_X0);
    /* - back out to the whole run. */
    tap(LV_PV_OUT_CX, LV_FOOT_CY);
    window(&w0, &wn);
    CHECK_EQ(w0, 0);
    CHECK_EQ(wn, 200);
}

/* A file plotted by row number zooms in rows: half the rows around the
 * cursor at its end, 8 the narrowest; FIT the whole file. */
TEST_CASE(a_file_by_row_number_zooms_in_rows)
{
    REQUIRE(open_on("DATA.CSV"));
    REQUIRE(!log_graph_shown());
    CHECK_STR_EQ(log_viewer_data()->time_name, "");
    CHECK_EQ(log_viewer_cursor(), 99);
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = 0;
    int wn = 0;
    window(&w0, &wn);
    CHECK_EQ(w0, 50);
    CHECK_EQ(wn, 50);
    for (int i = 0; i < 8; ++i) {
        tap(LV_PV_IN_CX, LV_FOOT_CY);
    }
    window(&w0, &wn);
    CHECK_EQ(w0, 92);
    CHECK_EQ(wn, 8);
    tap(LV_PV_OUT_CX, LV_FOOT_CY);
    window(&w0, &wn);
    CHECK_EQ(w0, 84);
    CHECK_EQ(wn, 16);
    tap(LV_PV_FIT_CX, LV_FOOT_CY);
    window(&w0, &wn);
    CHECK_EQ(w0, 0);
    CHECK_EQ(wn, 100);
    draw();
}

/* Held, < repeats: nothing for 0.45s, then 8 a second, 30 a second from
 * 2.25s; the release adds nothing.  A tap steps once, on its release. */
TEST_CASE(a_held_key_repeats_at_the_benchs_key_rate)
{
    REQUIRE(open_on("DATA.CSV"));
    const float dt = 0.02f;
    send(TOUCH_EVENT_DOWN, LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), 99);
    frames(22, dt);                      /* 0.44s */
    CHECK_EQ(log_viewer_cursor(), 99);
    frames(1, dt);                       /* 0.46s: the first repeat */
    CHECK_EQ(log_viewer_cursor(), 98);
    frames(27, dt);                      /* 1.00s */
    const int at1 = log_viewer_cursor();
    frames(50, dt);                      /* 2.00s: one second at 8Hz */
    const int slow = at1 - log_viewer_cursor();
    CHECK(slow >= 7 && slow <= 9);
    frames(25, dt);                      /* 2.50s */
    const int at2 = log_viewer_cursor();
    frames(50, dt);                      /* 3.50s: one second at 30Hz */
    const int fast = at2 - log_viewer_cursor();
    CHECK(fast >= 29 && fast <= 31);
    const int held = log_viewer_cursor();
    send(TOUCH_EVENT_UP, LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), held);
    frames(50, dt);
    CHECK_EQ(log_viewer_cursor(), held);
    /* A tap: one row, on the release. */
    send(TOUCH_EVENT_DOWN, LV_PV_NEXT_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), held);
    send(TOUCH_EVENT_UP, LV_PV_NEXT_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), held + 1);
    draw();
}

/* A finger that slides off a held key stops its repeat and its release
 * steps nothing; a held + repeats as < does. */
TEST_CASE(a_press_that_slides_off_a_key_stops_its_repeat)
{
    REQUIRE(open_on("DATA.CSV"));
    send(TOUCH_EVENT_DOWN, LV_PV_PREV_CX, LV_FOOT_CY);
    send(TOUCH_EVENT_MOVE, LV_PV_PREV_CX + 60, LV_FOOT_CY);
    frames(100, 0.02f);
    send(TOUCH_EVENT_UP, LV_PV_PREV_CX + 60, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), 99);
    /* + held 1s: its own step at 0.45s and 4 more at 8Hz; 100 rows reach
     * 8 rows in 4 halvings, so it stops there. */
    send(TOUCH_EVENT_DOWN, LV_PV_IN_CX, LV_FOOT_CY);
    frames(50, 0.02f);
    send(TOUCH_EVENT_UP, LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = 0;
    int wn = 0;
    window(&w0, &wn);
    CHECK_EQ(wn, 8);
    CHECK_EQ(w0, 92);
}

/* CURSOR: B a quarter of the plot from the cursor, which is A from then on;
 * a second tap removes B and leaves A; the line under the plot names both,
 * their distance and its frequency. */
TEST_CASE(cursor_sets_b_where_it_is_seen_and_removes_it)
{
    char got[160];
    REQUIRE(open_on("MOTOR060.CSV"));
    CHECK_EQ(log_viewer_cursor_b(), -1);
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "t = 19.900s   sample 200/200");
    /* No room right of the run's end: B stands left of A. */
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 199);
    CHECK_EQ(log_graph_row_px(199) - log_graph_row_px(log_viewer_cursor_b()),
             249);
    CHECK(log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_b(), 149);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 199);
    CHECK_EQ(log_viewer_cursor_b(), 147);
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "A 19.900s  |  B 14.700s  |  B-A -5.200s  |  0.19Hz");
    draw();
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), 199);
    CHECK_EQ(log_viewer_cursor_b(), -1);
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "t = 19.900s   sample 200/200");
    /* From the run's start B stands right of A. */
    tap(PLOT_X0, LV_PV_CY);
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 0);
    CHECK_EQ(log_viewer_cursor_b(), 50);
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "A 0.000s  |  B 5.000s  |  B-A 5.000s  |  0.20Hz");
    draw();
    /* On one row the two have no frequency. */
    CHECK(log_viewer_turn(0, -50));
    CHECK_EQ(log_viewer_cursor_b(), 0);
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "A 0.000s  |  B 0.000s  |  B-A 0.000s");
    draw();
    /* Another file starts with one cursor. */
    REQUIRE(open_on("MOTOR060.CSV"));
    CHECK_EQ(log_viewer_cursor_b(), -1);
    CHECK(!log_viewer_moves_b());
}

/* The figures between the cursors against a direct sum, the same zoomed
 * and whole, in either order of A and B. */
TEST_CASE(the_figures_between_the_cursors_match_a_direct_sum)
{
    REQUIRE(open_on("MOTOR060.CSV"));
    log_meas_t m;
    CHECK(!log_viewer_meas(0, &m));
    CHECK(!log_viewer_meas(0, NULL));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    /* B to row 60, A stays on 199. */
    CHECK(log_viewer_turn(0, 60 - log_viewer_cursor_b()));
    REQUIRE(log_viewer_cursor_b() == 60);
    const int n = log_viewer_data()->n_fields;
    REQUIRE(n == 4);
    log_meas_t whole[4];
    memset(whole, 0, sizeof(whole));
    for (int k = 0; k < n; ++k) {
        REQUIRE(log_viewer_meas(k, &whole[k]));
        const log_meas_t d = direct(k, 60, 199, false);
        CHECK_EQ(whole[k].n, 140);
        CHECK_FEQ(whole[k].min, d.min);
        CHECK_FEQ(whole[k].max, d.max);
        CHECK_FEQ(whole[k].mean, d.mean);
        CHECK_FEQ(whole[k].diff, whole[k].b - whole[k].a);
    }
    /* The current has the voltage's column beside it. */
    CHECK_EQ((int)whole[2].no_energy, (int)LOG_MEAS_OK);
    CHECK(whole[2].wh > 0.0);
    /* Zoomed: the same figures. */
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    for (int k = 0; k < n; ++k) {
        REQUIRE(log_viewer_meas(k, &m));
        CHECK_EQ(m.n, whole[k].n);
        CHECK_FEQ(m.mean, whole[k].mean);
        CHECK_FEQ(m.wh, whole[k].wh);
    }
    draw();
    /* B past A: the same rows the other way round. */
    CHECK(log_viewer_turn(0, 200));
    REQUIRE(log_viewer_cursor_b() == 199);
    REQUIRE(log_viewer_cursor_a() == 199);
    CHECK(log_viewer_turn(0, -199));
    REQUIRE(log_viewer_meas(2, &m));
    const log_meas_t d = direct(2, 0, 199, false);
    CHECK_EQ(m.n, 200);
    CHECK_FEQ(m.mean, d.mean);
    draw();
    CHECK(!log_viewer_meas(4, &m));
    CHECK(!log_viewer_meas(-1, &m));
}

/* A file without a time column names rows; German too. */
TEST_CASE(the_line_names_rows_without_a_time_column_in_both_languages)
{
    char got[160];
    REQUIRE(open_on("DATA.CSV"));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_b(), 74);
    CHECK(log_viewer_turn(0, 97 - 74));
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "A row 100  |  B row 98  |  B-A -2 rows");
    ui_text_set_language(UI_LANG_DE);
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "A Zeile 100  |  B Zeile 98  |  B-A -2 Zeilen");
    draw();
    ui_text_set_language(UI_LANG_EN);
}

/* An XY graph shows the whole file: - + FIT grey and inert; CURSOR and the
 * figures work over its pulse. */
TEST_CASE(an_xy_graph_keeps_the_whole_file_and_takes_two_cursors)
{
    char got[160];
    REQUIRE(open_on("LIMIT061.CSV"));
    REQUIRE(log_graph_shown() && !log_graph_time());
    CHECK(!log_viewer_key_enabled(LV_PV_IN_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_OUT_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_FIT_CX, LV_FOOT_CY));
    CHECK(log_viewer_key_enabled(LV_PV_AB_CX, LV_FOOT_CY));
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = 0;
    int wn = 0;
    window(&w0, &wn);
    CHECK_EQ(wn, 11);
    const int a = log_viewer_cursor();
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), a);
    /* 1400us at the plot's left, B a quarter on at 1430us. */
    CHECK_EQ(log_viewer_cursor_b(), a - 3);
    tap(LV_PV_NEXT_CX, LV_FOOT_CY);
    const int b = log_viewer_cursor_b();
    CHECK_EQ(b, a - 2);
    const log_data_t *d = log_viewer_data();
    snprintf(got, sizeof(got), "%.0f %.0f", (double)d->value[0][a],
             (double)d->value[0][b]);
    CHECK_STR_EQ(got, "1400 1420");
    log_viewer_readout(got, sizeof(got));
    CHECK_STR_EQ(got, "A 1400us  |  B 1420us  |  B-A 20us");
    log_meas_t m;
    REQUIRE(log_viewer_meas(1, &m));
    const log_meas_t want = direct(1, a, b, true);
    CHECK_EQ(m.n, want.n);
    CHECK_FEQ(m.mean, want.mean);
    CHECK_FEQ(m.max, want.max);
    CHECK(!m.has_slope);
    CHECK_EQ((int)m.no_charge, (int)LOG_MEAS_NO_TIME);
    draw();
}

/* A Dial detent is a row; the knob a row each 256 steps, the rest kept;
 * with two cursors the turn moves B, just set; nothing off the plot. */
TEST_CASE(a_turn_of_the_knob_or_the_dial_moves_the_cursor)
{
    REQUIRE(open_on("DATA.CSV"));
    CHECK(log_viewer_turn(0, -3));
    CHECK_EQ(log_viewer_cursor(), 96);
    CHECK(!log_viewer_turn(255, 0));
    CHECK_EQ(log_viewer_cursor(), 96);
    CHECK(log_viewer_turn(1, 0));
    CHECK_EQ(log_viewer_cursor(), 97);
    CHECK(log_viewer_turn(-512, 0));
    CHECK_EQ(log_viewer_cursor(), 95);
    /* Past the file's end: its last row. */
    CHECK(log_viewer_turn(0, 1000));
    CHECK_EQ(log_viewer_cursor(), 99);
    CHECK(!log_viewer_turn(0, 1));
    /* B takes the turn after CURSOR; the window follows. */
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK(log_viewer_turn(0, 39 - log_viewer_cursor_b()));
    CHECK_EQ(log_viewer_cursor_b(), 39);
    CHECK_EQ(log_viewer_cursor_a(), 99);
    int w0 = 0;
    int wn = 0;
    window(&w0, &wn);
    CHECK_EQ(w0, 39);
    draw();
    /* MORE's list open: the turn waits. */
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    CHECK(!log_viewer_turn(0, 5));
    CHECK_EQ(log_viewer_cursor_b(), 39);
    /* The list of files: nothing to move. */
    tap(LV_PV_CX, LV_PV_CY);
    tap(LV_PV_BACK_CX, LV_FOOT_CY);
    REQUIRE(log_viewer_view() != LOG_VIEW_PLOT);
    CHECK(!log_viewer_turn(1000, 5));
}

/* A 64-row turn with the cursor on the zoomed window's left edge: the
 * window follows once, not once a row; the Dial's detents the same. */
TEST_CASE(a_turn_at_the_windows_edge_computes_the_window_once)
{
    REQUIRE(open_on("MOTOR060.CSV"));
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = 0;
    int wn = 0;
    window(&w0, &wn);
    REQUIRE(w0 == 99 && wn == 101);
    CHECK(log_viewer_turn(0, -100));
    REQUIRE(log_viewer_cursor() == 99);
    unsigned runs = log_viewer_span_runs();
    CHECK(log_viewer_turn(-64 * 256, 0));
    CHECK_EQ(log_viewer_cursor(), 35);
    CHECK_EQ(log_viewer_span_runs() - runs, 1u);
    window(&w0, &wn);
    CHECK_EQ(w0, 35);
    runs = log_viewer_span_runs();
    CHECK(log_viewer_turn(0, -30));
    CHECK_EQ(log_viewer_cursor(), 5);
    CHECK_EQ(log_viewer_span_runs() - runs, 1u);
    /* Inside the window: no computation. */
    runs = log_viewer_span_runs();
    CHECK(log_viewer_turn(0, 3));
    CHECK_EQ(log_viewer_span_runs() - runs, 0u);
}

/* A run opens with its cursor on the last sample, not on the END row, which
 * holds no number.  The cursor on the END row: its line differs from the
 * END line alone, so the event line does not hide it. */
TEST_CASE(the_cursor_on_an_event_row_stays_seen)
{
    REQUIRE(open_on("MOTOR062.CSV"));
    REQUIRE(log_graph_time());
    const int end = log_viewer_data()->count - 1;
    CHECK_EQ(log_viewer_cursor(), end - 1);
    CHECK(log_viewer_turn(0, 1));
    REQUIRE(log_viewer_cursor() == end);
    const int x = log_graph_row_px(end);
    REQUIRE(x >= PLOT_X0 && x <= PLOT_X1);
    draw();
    gfx_color_t on[81];
    for (int i = 0; i < 81; ++i) {
        on[i] = s_fb[(size_t)(LV_PV_CY - 40 + i) * W + (size_t)x];
    }
    CHECK(log_viewer_turn(0, -1));
    REQUIRE(log_viewer_cursor() == end - 1);
    draw();
    int differ = 0;
    for (int i = 0; i < 81; ++i) {
        differ += on[i] != s_fb[(size_t)(LV_PV_CY - 40 + i) * W + (size_t)x];
    }
    CHECK(differ > 40);
}

int main(void)
{
    RUN(plus_minus_and_fit_zoom_a_time_run_around_the_cursor);
    RUN(zoom_at_the_runs_first_row_keeps_the_window_at_the_start);
    RUN(a_file_by_row_number_zooms_in_rows);
    RUN(a_held_key_repeats_at_the_benchs_key_rate);
    RUN(a_press_that_slides_off_a_key_stops_its_repeat);
    RUN(cursor_sets_b_where_it_is_seen_and_removes_it);
    RUN(the_figures_between_the_cursors_match_a_direct_sum);
    RUN(the_line_names_rows_without_a_time_column_in_both_languages);
    RUN(an_xy_graph_keeps_the_whole_file_and_takes_two_cursors);
    RUN(a_turn_of_the_knob_or_the_dial_moves_the_cursor);
    RUN(a_turn_at_the_windows_edge_computes_the_window_once);
    RUN(the_cursor_on_an_event_row_stays_seen);
    free(s_fb);
    s_fb = NULL;
    return test_summary("logview_cursors");
}
