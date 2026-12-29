/**
 * @file
 * @brief LOGS' two cursors under a finger (log_grab.c) and their cards
 *        (log_cards.c).
 *
 * The cases: which cursor a press takes, at 24px and at 25px and between two
 * in reach; the 6px it waits; cursors that pass each other; a second finger
 * that zooms; a drag at the plot's edge; the tags of cursors off the plot;
 * CURSOR on a file of one row and of two; ANALYSIS over 60,000 rows; cells
 * without a number; the cards as touch targets; an XY graph; a new file and
 * the other language.
 *
 * The failures under test: a press meant for one cursor that throws the
 * other; a cursor that jumps to the finger that takes it; a zoom that moves
 * a cursor and with it the measurement; a drag that stops at the plot's
 * edge or runs on after it; a cursor lost off the plot; B set where it
 * cannot be seen; a filled-in cell shown as a value.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include <math.h>
#include <stdio.h>

#include "log_cursors.h"
#include "log_graph.h"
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
/** @brief A row of the plot under the cards, away from the edge tags. */
#define PLOT_CY 220

/** @brief The rows of the long file: past the reader's cap of 60,000. */
#define LONG_ROWS 65535

/** @brief A MOTOR run of 992 rows at 0.1s: a row a pixel column. */
static char g_motor[64 * 1024];
static char g_long_run[LONG_ROWS * 20];  /**< LONG_ROWS rows at 0.05s */
/** @brief A LIMIT RUN: 1500us down to 1300us and up to 1700us. */
static char g_limit[4 * 1024];

static const char k_one[] = "time (s);voltage (V);current (A);rpm (rpm);"
                            "throttle (%)\n0.5;12.0;1.0;900;10\n";
static const char k_two[] = "time (s);voltage (V);current (A);rpm (rpm);"
                            "throttle (%)\n0.5;12.0;1.0;900;10\n"
                            "0.6;11.0;3.0;900;10\n";
static const char k_holes[] = "time (s);voltage (V);current (A);rpm (rpm);"
                              "throttle (%)\n"
                              "0.0;12.0;1.0;900;10\n0.1;12.0;;900;10\n"
                              "0.2;12.0;n/a;900;10\n0.3;12.0;3.0;900;10\n"
                              "0.4;12.0;3.0;900;10\n0.5;12.0;3.0;900;10\n"
                              "0.6;12.0;3.0;900;10\n0.7;12.0;3.0;900;10\n"
                              "0.8;12.0;3.0;900;10\n0.9;;;;\n";
static const char k_plain_rows[] = "a;b\n5;1\n3;2\n9;3\n4;4\n8;5\n7;6\n";

static const char k_two_pulses[] =
    "row;search;side;pulse (us);current (A);voltage (V);angle (deg);state;"
    "free (A);threshold (A);end point (us);info\n"
    "1;1;LOW;1500;0.050;6.00;0.00;FREE;0.050;0.200;;\n"
    "2;1;LOW;1300;0.060;6.00;-8.00;FREE;0.050;0.200;;\n";

static const struct {
    const char *name;
    const char *text;
} k_files[] = {
    { "MOTOR070.CSV", g_motor },  { "MOTOR071.CSV", k_one },
    { "MOTOR072.CSV", k_two },    { "MOTOR073.CSV", k_holes },
    { "MOTOR074.CSV", g_long_run }, { "LIMIT075.CSV", g_limit },
    { "LIMIT076.CSV", k_two_pulses },
    { "DATA.CSV", k_plain_rows },
};

/** @brief Write the files that are made. */
static void make_files(void)
{
    if (g_motor[0] != '\0') {
        return;
    }
    const char *head = "time (s);voltage (V);current (A);rpm (rpm);"
                       "throttle (%)\n";
    size_t at = (size_t)snprintf(g_motor, sizeof(g_motor), "%s", head);
    for (int i = 0; i < 992; ++i) {
        at += (size_t)snprintf(g_motor + at, sizeof(g_motor) - at,
                               "%.1f;%.2f;%.2f;%d;%d\n", 0.1 * i,
                               12.0 - 0.001 * i, 0.5 + 0.01 * (i % 90),
                               1000 + i, i / 10);
    }
    at = (size_t)snprintf(g_long_run, sizeof(g_long_run), "%s",
                          "time (s);current (A);rpm (rpm);throttle (%)\n");
    for (int i = 0; i < LONG_ROWS; ++i) {
        at += (size_t)snprintf(g_long_run + at, sizeof(g_long_run) - at,
                               "%.2f;2;%d;%d\n", 0.05 * i, i % 100, i % 7);
    }
    at = (size_t)snprintf(g_limit, sizeof(g_limit),
                          "row;search;side;pulse (us);current (A);"
                          "voltage (V);angle (deg);state;free (A);"
                          "threshold (A);end point (us);info\n");
    for (int i = 0; i < 22; ++i) {
        const int us = (i < 11) ? 1500 - 20 * i : 1500 + 20 * (i - 11);
        at += (size_t)snprintf(g_limit + at, sizeof(g_limit) - at,
                               "%d;1;%s;%d;%.3f;6.00;%.2f;FREE;0.050;0.200"
                               ";;\n", i + 1, (i < 11) ? "LOW" : "HIGH", us,
                               0.050 + 0.001 * i, 0.04 * (us - 1500));
    }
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
        out[n].size = 1000u;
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

/** @brief The screen fresh, @p name opened in the plot and drawn. */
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

/** @brief A finger's events, contact @p id. */
static void down(int id, int x, int y) { send_id(TOUCH_EVENT_DOWN, id, x, y); }
/** @brief The finger moves. */
static void move(int id, int x, int y) { send_id(TOUCH_EVENT_MOVE, id, x, y); }
/** @brief The finger lifts. */
static void up(int id, int x, int y) { send_id(TOUCH_EVENT_UP, id, x, y); }

/** @brief The MOTOR run with A on row @p a and B on row @p b, B moved. */
static bool pair(int a, int b)
{
    if (!open_on("MOTOR070.CSV")) {
        return false;
    }
    (void)log_viewer_turn(0, a - log_viewer_cursor());
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    (void)log_viewer_turn(0, b - log_viewer_cursor_b());
    draw();
    return log_viewer_cursor_a() == a && log_viewer_cursor_b() == b
           && log_viewer_moves_b();
}

/** @brief Row @p row's column: the run has a row a column. */
static int col_of(int row)
{
    return log_graph_row_px(row);
}

/* ------------------------------------------------------------- the cases */

/* 24px from a cursor's line takes it and leaves both where they are; 25px
 * does not, and the cursor moved goes there. */
TEST_CASE(a_press_within_24px_takes_the_cursor_and_25px_does_not)
{
    REQUIRE(pair(200, 600));
    CHECK_EQ(col_of(200), PLOT_X0 + 200);
    tap(col_of(200) + 24, PLOT_CY);
    CHECK(!log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_a(), 200);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    draw();
    /* A is the one moved now, and a press elsewhere moves it. */
    tap(col_of(300), PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 300);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    /* 24px left of B takes B, 25px moves A there. */
    tap(col_of(600) - 24, PLOT_CY);
    CHECK(log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_b(), 600);
    tap(col_of(300), PLOT_CY);
    CHECK(!log_viewer_moves_b());
    tap(col_of(600) - 25, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 575);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    CHECK(!log_viewer_moves_b());
}

/* Two in reach: the nearer; as near to both, the one moved. */
TEST_CASE(between_two_in_reach_the_nearer_is_taken_and_on_a_tie_the_moved)
{
    REQUIRE(pair(400, 420));
    tap(col_of(410), PLOT_CY);
    CHECK(log_viewer_moves_b());
    tap(col_of(409), PLOT_CY);
    CHECK(!log_viewer_moves_b());
    tap(col_of(410), PLOT_CY);
    CHECK(!log_viewer_moves_b());
    tap(col_of(411), PLOT_CY);
    CHECK(log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_a(), 400);
    CHECK_EQ(log_viewer_cursor_b(), 420);
    draw();
    /* Both on one row: the one moved. */
    REQUIRE(pair(400, 400));
    draw();
    tap(col_of(400) + 5, PLOT_CY);
    CHECK(log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_b(), 400);
}

/* A cursor taken stays for 6px of the finger and then follows without a
 * jump; past the other its name stays. */
TEST_CASE(a_cursor_taken_waits_6px_and_follows_without_a_jump)
{
    REQUIRE(pair(200, 600));
    down(1, col_of(200) + 20, PLOT_CY);
    move(1, col_of(200) + 26, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 200);
    move(1, col_of(200) + 27, PLOT_CY + 3);
    CHECK_EQ(log_viewer_cursor_a(), 201);
    move(1, col_of(200) + 126, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 300);
    /* Past B: A is still A. */
    for (int x = 326; x <= 726; x += 50) {
        move(1, PLOT_X0 + x, PLOT_CY);
    }
    draw();
    CHECK_EQ(log_viewer_cursor_a(), 700);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    CHECK(!log_viewer_moves_b());
    /* Out over the plot's edge: its last row. */
    move(1, PLOT_X1, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 991);
    up(1, PLOT_X1, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 991);
    /* Back to the first row. */
    down(1, PLOT_X1, PLOT_CY);
    move(1, PLOT_X0 - 5, PLOT_CY);
    up(1, PLOT_X0 - 5, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 0);
}

/* A press off the plot takes none, at a cursor's column too. */
TEST_CASE(a_press_off_the_plot_moves_no_cursor)
{
    REQUIRE(pair(200, 600));
    const int ys[] = { 10, 60, 420, 435, 500, 530 };
    for (size_t i = 0; i < sizeof(ys) / sizeof(ys[0]); ++i) {
        down(1, col_of(200), ys[i]);
        move(1, col_of(200) + 90, ys[i]);
        up(1, col_of(200) + 90, ys[i]);
        CHECK_EQ(log_viewer_cursor_a(), 200);
        CHECK_EQ(log_viewer_cursor_b(), 600);
        CHECK(log_viewer_moves_b());
    }
    draw();
}

/* A second finger zooms: a cursor only touched, and which one is moved, are
 * as before the first finger; one dragged stays where the drag left it. */
TEST_CASE(a_second_finger_does_not_throw_a_cursor_taken)
{
    REQUIRE(pair(200, 600));
    down(1, col_of(200) + 10, PLOT_CY);
    down(2, col_of(200) + 300, PLOT_CY);
    CHECK(log_viewer_moves_b());
    move(2, col_of(200) + 340, PLOT_CY);
    move(2, col_of(200) + 380, PLOT_CY);
    draw();
    up(2, col_of(200) + 380, PLOT_CY);
    up(1, col_of(200) + 10, PLOT_CY);
    int w0 = 0;
    int wn = 0;
    log_viewer_window(&w0, &wn);
    CHECK(wn < 992);
    CHECK_EQ(log_viewer_cursor_a(), 200);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    CHECK(log_viewer_moves_b());
    /* Dragged 100 rows, then the second finger. */
    REQUIRE(pair(200, 600));
    down(1, col_of(200), PLOT_CY);
    move(1, col_of(200) + 56, PLOT_CY);
    move(1, col_of(200) + 106, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 300);
    down(2, col_of(200) + 400, PLOT_CY);
    move(2, col_of(200) + 440, PLOT_CY);
    up(2, col_of(200) + 440, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 300);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    /* The first finger, left down after the zoom, moves nothing. */
    move(1, col_of(200) + 500, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 300);
    up(1, col_of(200) + 500, PLOT_CY);
    /* One cursor alone: the zoom's first finger does not move it. */
    REQUIRE(open_on("MOTOR070.CSV"));
    tap(PLOT_X0 + 500, PLOT_CY);
    down(1, PLOT_X0 + 400, PLOT_CY);
    down(2, PLOT_X0 + 600, PLOT_CY);
    move(2, PLOT_X0 + 640, PLOT_CY);
    up(2, PLOT_X0 + 640, PLOT_CY);
    up(1, PLOT_X0 + 400, PLOT_CY);
    CHECK_EQ(log_viewer_cursor(), 500);
}

/* A window neither cursor is in: both stay on their rows, so the figures
 * stay; the tags stand at the edges.  A press on a tag takes its cursor and
 * brings the window to it. */
TEST_CASE(a_window_without_a_cursor_keeps_both_and_shows_their_tags)
{
    REQUIRE(pair(100, 900));
    log_meas_t before;
    REQUIRE(log_viewer_meas(2, &before));
    /* Two fingers spread around the middle: rows 400 to 600 and less. */
    down(1, PLOT_X0 + 480, PLOT_CY);
    down(2, PLOT_X0 + 520, PLOT_CY);
    move(1, PLOT_X0 + 200, PLOT_CY);
    move(2, PLOT_X0 + 800, PLOT_CY);
    up(2, PLOT_X0 + 800, PLOT_CY);
    up(1, PLOT_X0 + 200, PLOT_CY);
    int w0 = 0;
    int wn = 0;
    log_viewer_window(&w0, &wn);
    REQUIRE(w0 > 100 && w0 + wn < 900);
    CHECK_EQ(col_of(100), -1);
    CHECK_EQ(log_viewer_cursor_a(), 100);
    CHECK_EQ(log_viewer_cursor_b(), 900);
    log_meas_t m;
    REQUIRE(log_viewer_meas(2, &m));
    CHECK_FEQ(m.mean, before.mean);
    CHECK_FEQ(m.diff, before.diff);
    draw();
    /* A press at the edge above the tag is a press on the plot. */
    down(1, PLOT_X0 + 10, 300);
    CHECK(log_viewer_moves_b());
    up(1, PLOT_X0 + 10, 300);
    CHECK_EQ(log_viewer_cursor_a(), 100);
    CHECK(log_viewer_cursor_b() < 600);
    (void)log_viewer_turn(0, 900 - log_viewer_cursor_b());
    /* The window followed B; A's tag is at the left edge, at its foot. */
    REQUIRE(col_of(100) == -1);
    tap(PLOT_X0 + 10, 385);
    CHECK(!log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_a(), 100);
    CHECK_EQ(log_viewer_cursor_b(), 900);
    CHECK(col_of(100) >= 0);
    draw();
    /* B's now at the right edge. */
    REQUIRE(col_of(900) == -1);
    tap(PLOT_X1 - 10, 385);
    CHECK(log_viewer_moves_b());
    CHECK(col_of(900) >= 0);
    CHECK_EQ(log_viewer_cursor_b(), 900);
}

/* Both cursors beyond one edge: two tags, the one at rest over the one
 * moved, and each takes its own. */
TEST_CASE(two_cursors_beyond_one_edge_have_a_tag_each)
{
    REQUIRE(pair(20, 60));
    for (int turn = 0; turn < 2; ++turn) {
        down(1, PLOT_X0 + 700, PLOT_CY);
        down(2, PLOT_X0 + 740, PLOT_CY);
        move(1, PLOT_X0 + 200, PLOT_CY);
        move(2, PLOT_X0 + 940, PLOT_CY);
        up(2, PLOT_X0 + 940, PLOT_CY);
        up(1, PLOT_X0 + 200, PLOT_CY);
        REQUIRE(col_of(20) == -1 && col_of(60) == -1);
        draw();
        /* First the lower, B's; then the upper, the one at rest: A's. */
        tap(PLOT_X0 + 10, turn == 0 ? 385 : 340);
        CHECK_EQ(log_viewer_moves_b(), turn == 0);
        CHECK(col_of(turn == 0 ? 60 : 20) >= 0);
        CHECK_EQ(log_viewer_cursor_a(), 20);
        CHECK_EQ(log_viewer_cursor_b(), 60);
        tap(LV_PV_FIT_CX, LV_FOOT_CY);
    }
}

/* Zoomed, a cursor dragged to the edge moves the window on at the keys'
 * rate, up to the run's last row; back inside it stops. */
TEST_CASE(a_cursor_dragged_to_the_edge_moves_a_zoomed_window_on)
{
    REQUIRE(pair(400, 500));
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = 0;
    int wn = 0;
    log_viewer_window(&w0, &wn);
    REQUIRE(wn < 300 && w0 + wn < 900);
    down(1, col_of(500), PLOT_CY);
    /* At rest near no edge: nothing runs. */
    move(1, PLOT_X1 - 100, PLOT_CY);
    for (int i = 0; i < 100; ++i) {
        screen()->tick(0.02f);
    }
    int now0 = 0;
    log_viewer_window(&now0, &wn);
    CHECK_EQ(now0, w0);
    move(1, PLOT_X1 - 5, PLOT_CY);
    const int at = log_viewer_cursor_b();
    for (int i = 0; i < 20; ++i) {       /* 0.40s: before the first step */
        screen()->tick(0.02f);
    }
    CHECK_EQ(log_viewer_cursor_b(), at);
    for (int i = 0; i < 50; ++i) {
        screen()->tick(0.02f);
    }
    log_viewer_window(&now0, &wn);
    CHECK(now0 > w0);
    CHECK(log_viewer_cursor_b() > at);
    CHECK(col_of(log_viewer_cursor_b()) >= 0);
    draw();
    /* Back inside: it stands under the finger and stays. */
    move(1, PLOT_X1 - 200, PLOT_CY);
    log_viewer_window(&w0, &wn);
    for (int i = 0; i < 100; ++i) {
        screen()->tick(0.02f);
    }
    log_viewer_window(&now0, &wn);
    CHECK_EQ(now0, w0);
    /* Held at the edge long enough: the run's last row, no further. */
    move(1, PLOT_X1, PLOT_CY);
    for (int i = 0; i < 1000; ++i) {
        screen()->tick(0.02f);
    }
    CHECK_EQ(log_viewer_cursor_b(), 991);
    up(1, PLOT_X1, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 400);
    /* And A to the first row over the left edge.  A finger that rests on
     * its tag there has dragged nothing: nothing runs. */
    down(1, PLOT_X0 + 10, 385);
    REQUIRE(!log_viewer_moves_b());
    for (int i = 0; i < 100; ++i) {
        screen()->tick(0.02f);
    }
    CHECK_EQ(log_viewer_cursor_a(), 400);
    up(1, PLOT_X0 + 10, 385);
    down(1, col_of(400), PLOT_CY);
    move(1, PLOT_X0 + 60, PLOT_CY);
    move(1, PLOT_X0, PLOT_CY);
    for (int i = 0; i < 1000; ++i) {
        screen()->tick(0.02f);
    }
    CHECK_EQ(log_viewer_cursor_a(), 0);
    /* Lifted, the window stands still. */
    up(1, PLOT_X0, PLOT_CY);
    log_viewer_window(&w0, &wn);
    for (int i = 0; i < 100; ++i) {
        screen()->tick(0.02f);
    }
    log_viewer_window(&now0, &wn);
    CHECK_EQ(now0, w0);
    CHECK_EQ(log_viewer_cursor_a(), 0);
}

/* With Drag pans the plot on, a drag from a cursor moves the cursor; one
 * from elsewhere pans and leaves both. */
TEST_CASE(a_cursor_taken_is_dragged_where_a_drag_pans)
{
    REQUIRE(pair(400, 500));
    settings_set(SET_PLOT_PAN, 1.0f);
    tap(LV_PV_IN_CX, LV_FOOT_CY);
    int w0 = 0;
    int wn = 0;
    log_viewer_window(&w0, &wn);
    down(1, col_of(500), PLOT_CY);
    move(1, col_of(500) + 60, PLOT_CY);
    up(1, col_of(500) + 60, PLOT_CY);
    int now0 = 0;
    log_viewer_window(&now0, &wn);
    CHECK_EQ(now0, w0);
    CHECK(log_viewer_cursor_b() > 520);
    const int b = log_viewer_cursor_b();
    down(1, col_of(b) + 100, PLOT_CY);
    move(1, col_of(b) + 200, PLOT_CY);
    up(1, col_of(b) + 200, PLOT_CY);
    log_viewer_window(&now0, &wn);
    CHECK(now0 < w0);
    CHECK_EQ(log_viewer_cursor_b(), b);
    CHECK_EQ(log_viewer_cursor_a(), 400);
    settings_set(SET_PLOT_PAN, 0.0f);
}

/* One row has no room for a second cursor: CURSOR and ANALYSIS are grey;
 * two rows have, and B stands on the other. */
TEST_CASE(cursor_needs_two_rows)
{
    REQUIRE(open_on("MOTOR071.CSV"));
    CHECK_EQ(log_viewer_data()->count, 1);
    CHECK(!log_viewer_key_enabled(LV_PV_AB_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_ANA_CX, LV_FOOT_CY));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_b(), -1);
    draw();
    REQUIRE(open_on("MOTOR072.CSV"));
    CHECK(log_viewer_key_enabled(LV_PV_AB_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_ANA_CX, LV_FOOT_CY));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 1);
    CHECK_EQ(log_viewer_cursor_b(), 0);
    CHECK(log_viewer_key_enabled(LV_PV_ANA_CX, LV_FOOT_CY));
    log_meas_t m;
    REQUIRE(log_viewer_meas(2, &m));
    CHECK_FEQ(m.diff, -2.0);
    CHECK(fabs(m.mah - 0.2 / 3.6) < 1e-6);
    draw();
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    CHECK(log_viewer_figures());
    draw();
    /* From the first row B goes to the last. */
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK(!log_viewer_figures());
    tap(PLOT_X0, PLOT_CY);
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 0);
    CHECK_EQ(log_viewer_cursor_b(), 1);
}

/* 65,535 rows, 60,000 of them read: the values follow the finger, the
 * figures between wait until it lifts, then hold the whole run. */
TEST_CASE(the_figures_of_a_long_run_wait_for_the_finger_to_lift)
{
    REQUIRE(open_on("MOTOR074.CSV"));
    const int last = log_viewer_data()->count - 1;
    CHECK_EQ(last, 59999);
    CHECK_EQ(log_viewer_cursor(), last);
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    log_meas_t m;
    CHECK(log_viewer_meas(0, &m));
    down(1, PLOT_X0 + 100, PLOT_CY);
    draw();
    CHECK(!log_viewer_meas(0, &m));
    move(1, PLOT_X0, PLOT_CY);
    draw();
    up(1, PLOT_X0, PLOT_CY);
    draw();
    CHECK_EQ(log_viewer_cursor_b(), 0);
    int cur = -1;
    for (int k = 0; k < log_viewer_data()->n_fields; ++k) {
        cur = strcmp(log_viewer_data()->field[k].name, "current") == 0 ? k
                                                                       : cur;
    }
    REQUIRE(cur >= 0);
    REQUIRE(log_viewer_meas(cur, &m));
    CHECK_EQ(m.n, 60000);
    CHECK_FEQ(m.mean, 2.0);
    CHECK_EQ((int)m.no_energy, (int)LOG_MEAS_NO_VOLTAGE);
    CHECK(fabs(m.mah - 2.0 * 0.05 * 59999.0 / 3.6) < 0.01);
}

/* A cell without a number has no value at the cursor, alone or of two, and
 * the run opens on its last sample. */
TEST_CASE(a_cell_without_a_number_shows_no_value)
{
    REQUIRE(open_on("MOTOR073.CSV"));
    CHECK_EQ(log_viewer_cursor(), 8);
    CHECK(log_viewer_turn(0, 1));
    draw();
    CHECK(log_viewer_turn(0, -9));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK(log_viewer_turn(0, 1 - log_viewer_cursor_b()));
    log_meas_t m;
    REQUIRE(log_viewer_meas(2, &m));
    CHECK(m.at_a && !m.at_b);
    CHECK_FEQ(m.diff, 0.0);
    CHECK_EQ(m.n, 1);
    CHECK(m.charge_gaps);
    draw();
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    draw();
    CHECK(log_viewer_turn(0, 1));
    REQUIRE(log_viewer_meas(2, &m));
    CHECK(!m.at_b);
    CHECK(log_viewer_turn(0, 1));
    REQUIRE(log_viewer_meas(2, &m));
    CHECK(m.at_b);
    CHECK_FEQ(m.diff, 2.0);
    draw();
}

/* With two cursors a chip is 92px tall: its foot takes the tap that focuses
 * the series, where the plot stood before. */
TEST_CASE(a_card_takes_a_tap_over_its_whole_height)
{
    REQUIRE(pair(200, 600));
    CHECK_EQ(log_graph_focus(), -1);
    tap(LV_GR_CHIP_CX(1), LV_PV_TOP2 - 20);
    CHECK_EQ(log_graph_focus(), 1);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    draw();
    /* One cursor: the plot is there again. */
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    tap(PLOT_X0 + 300, LV_PV_TOP2 - 20);
    CHECK_EQ(log_graph_focus(), 1);
    CHECK_EQ(log_viewer_cursor(), 300);
    draw();
}

/* An XY graph: a press takes a cursor by its pulse, a second finger does
 * nothing, and the figures are of the rows between the two pulses. */
TEST_CASE(an_xy_graphs_cursors_are_taken_and_dragged)
{
    REQUIRE(open_on("LIMIT075.CSV"));
    REQUIRE(log_graph_shown() && !log_graph_time());
    /* 1300us to 1700us; the cursor on the last row, 1700us. */
    CHECK_EQ(log_viewer_cursor(), 21);
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    const int b = log_viewer_cursor_b();
    CHECK_FEQ(log_viewer_data()->value[0][b], 1600.0f);
    draw();
    /* 5px beside A's line, which stands on the plot's last column. */
    down(1, PLOT_X1 - 5, PLOT_CY);
    CHECK(!log_viewer_moves_b());
    CHECK_EQ(log_viewer_cursor_a(), 21);
    down(2, PLOT_X0 + 100, PLOT_CY);
    up(2, PLOT_X0 + 100, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 21);
    move(1, PLOT_X0 + 260, PLOT_CY);
    up(1, PLOT_X0 + 260, PLOT_CY);
    const int a = log_viewer_cursor_a();
    CHECK_FEQ(log_viewer_data()->value[0][a], 1400.0f);
    CHECK_EQ(log_viewer_cursor_b(), b);
    log_meas_t m;
    REQUIRE(log_viewer_meas(1, &m));
    /* 1400us to 1500us down, 1500us to 1600us up: 6 rows each. */
    CHECK_EQ(m.n, 12);
    draw();
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    draw();
    /* A press beside both moves the one taken last: A. */
    tap(PLOT_X0, PLOT_CY);
    CHECK_FEQ(log_viewer_data()->value[0][log_viewer_cursor_a()], 1300.0f);
    CHECK_EQ(log_viewer_cursor_b(), b);
}

/* Two pulses: a quarter of the plot on, the nearest row is A's own, so B
 * goes to the next row drawn, on either side of A. */
TEST_CASE(cursor_b_of_an_xy_graph_is_never_set_on_a)
{
    REQUIRE(open_on("LIMIT076.CSV"));
    REQUIRE(log_graph_shown() && !log_graph_time());
    for (int row = 0; row < 2; ++row) {
        tap(row == 0 ? PLOT_X1 : PLOT_X0, PLOT_CY);
        REQUIRE(log_viewer_cursor() == row);
        tap(LV_PV_AB_CX, LV_FOOT_CY);
        CHECK_EQ(log_viewer_cursor_a(), row);
        CHECK_EQ(log_viewer_cursor_b(), 1 - row);
        draw();
        tap(LV_PV_AB_CX, LV_FOOT_CY);
        CHECK_EQ(log_viewer_cursor(), row);
    }
}

/* A plot by row number: taken and dragged the same, no figure over time. */
TEST_CASE(a_plot_by_row_number_takes_its_cursors_too)
{
    REQUIRE(open_on("DATA.CSV"));
    REQUIRE(!log_graph_shown());
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 5);
    CHECK_EQ(log_viewer_cursor_b(), 3);
    draw();
    down(1, PLOT_X1 - 10, PLOT_CY);
    CHECK(!log_viewer_moves_b());
    move(1, PLOT_X0 + 30, PLOT_CY);
    up(1, PLOT_X0 + 30, PLOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), 0);
    log_meas_t m;
    REQUIRE(log_viewer_meas(0, &m));
    CHECK_FEQ(m.diff, -1.0);
    CHECK(!m.has_slope);
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    draw();
}

/* The other language keeps the cursors and the page; a new file starts with
 * one cursor and the values. */
TEST_CASE(a_language_change_keeps_the_cursors_and_a_new_file_does_not)
{
    REQUIRE(pair(200, 600));
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    draw();
    ui_text_set_language(UI_LANG_DE);
    draw();
    CHECK(log_viewer_figures());
    CHECK_EQ(log_viewer_cursor_a(), 200);
    CHECK_EQ(log_viewer_cursor_b(), 600);
    ui_text_set_language(UI_LANG_EN);
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    CHECK(!log_viewer_figures());
    tap(LV_PV_ANA_CX, LV_FOOT_CY);
    REQUIRE(log_viewer_show(LOG_TAB_BENCH, "MOTOR072.CSV", g_mounts)
            == LOG_SHOW_OPEN);
    CHECK_EQ(log_viewer_cursor_b(), -1);
    CHECK(!log_viewer_figures());
    draw();
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK(!log_viewer_figures());
}

int main(void)
{
    RUN(a_press_within_24px_takes_the_cursor_and_25px_does_not);
    RUN(between_two_in_reach_the_nearer_is_taken_and_on_a_tie_the_moved);
    RUN(a_cursor_taken_waits_6px_and_follows_without_a_jump);
    RUN(a_press_off_the_plot_moves_no_cursor);
    RUN(a_second_finger_does_not_throw_a_cursor_taken);
    RUN(a_window_without_a_cursor_keeps_both_and_shows_their_tags);
    RUN(two_cursors_beyond_one_edge_have_a_tag_each);
    RUN(a_cursor_dragged_to_the_edge_moves_a_zoomed_window_on);
    RUN(a_cursor_taken_is_dragged_where_a_drag_pans);
    RUN(cursor_needs_two_rows);
    RUN(the_figures_of_a_long_run_wait_for_the_finger_to_lift);
    RUN(a_cell_without_a_number_shows_no_value);
    RUN(a_card_takes_a_tap_over_its_whole_height);
    RUN(an_xy_graphs_cursors_are_taken_and_dragged);
    RUN(cursor_b_of_an_xy_graph_is_never_set_on_a);
    RUN(a_plot_by_row_number_takes_its_cursors_too);
    RUN(a_language_change_keeps_the_cursors_and_a_new_file_does_not);
    free(s_fb);
    s_fb = NULL;
    return test_summary("logview_grab");
}
