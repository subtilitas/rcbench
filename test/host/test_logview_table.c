/**
 * @file
 * @brief LOGS' TABLE (log_table.h): the GRAPH | TABLE tabs on a LIMIT,
 *        ATEST and SERVO file's graph, over time and over its pulse, and on
 *        no other; TABLE's lines, the
 *        conditions of the `info` cell, a step's heading; a drag that scrolls a line per 24px and
 *        stops at the last page; < and > a page; a press under the table
 *        that moves no cursor; GRAPH back; a new file opening on GRAPH;
 *        the tabs taken from the summary row's whole height; German.
 *
 * The files are the fixtures test_log_fig.c holds to hand-computed
 * figures (fixtures/limit-two-sides.csv, atest-two-steps.csv,
 * sweep-triangle.csv), read from the suite's directory.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include "log_cursors.h"
#include "log_graph.h"
#include "log_preset.h"
#include "log_table.h"
#include "../../shared/ui/logs/log_cursors_test.h"
#include "../../shared/ui/logs/log_graph_test.h"
#include "../../shared/ui/logs/log_table_test.h"

/* A step the rest of a case cannot do without: names it and ends the case. */
#define REQUIRE(cond)                                                         \
    do {                                                                      \
        if (!(cond)) {                                                        \
            T_FAIL("expected %s", #cond);                                     \
            return;                                                           \
        }                                                                     \
    } while (0)

/** @brief The tabs' places: the row 3px under the body's top, 2 tabs of
 *         115px 4px apart, ending 3px inside the body's right edge. */
#define TAB_GRAPH_CX (UI_PANEL_W - 8 - 3 - 234 + 57)
#define TAB_TABLE_CX (UI_PANEL_W - 8 - 3 - 234 + 119 + 57)
#define TAB_CY       13
/** @brief A point inside the table's panel, and its first line's top. */
#define TABLE_CX     500
#define TABLE_Y0     62

static char g_limit[4096];
static char g_atest[4096];
static char g_sweep[2048];

/** @brief The table card's files. */
static const struct {
    const char *name;
    const char *text;
} k_files[] = {
    { "LIMIT011.CSV", g_limit },
    { "ATEST005.CSV", g_atest },
    { "SERVO015.CSV", g_sweep },
    { "MOTOR042_kv1200.CSV", k_motor_run },
};

/** @brief Read fixture @p name into @p out. */
static void read_fixture(const char *name, char *out, size_t cap)
{
    char path[128];
    snprintf(path, sizeof(path), "fixtures/%s", name);
    out[0] = '\0';
    FILE *fp = fopen(path, "rb");
    if (fp == NULL) {
        return;
    }
    const size_t n = fread(out, 1, cap - 1, fp);
    fclose(fp);
    out[n] = '\0';
}

/** @brief List hook: the table card's files, one page. */
static int table_list(log_viewer_file_t *out, int max_entries,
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

static log_mem_ctx_t g_table_ctx;
static int g_opens;

/** @brief Open hook: a table card's file as an in-memory source. */
static bool table_open(const char *name, log_source_t *src, void *ctx)
{
    (void)ctx;
    for (size_t i = 0; i < sizeof(k_files) / sizeof(k_files[0]); ++i) {
        if (strcmp(name, k_files[i].name) == 0) {
            log_source_memory(src, &g_table_ctx, k_files[i].text,
                              strlen(k_files[i].text));
            ++g_opens;
            return true;
        }
    }
    return false;
}

static const log_viewer_io_t k_table_io = {
    .list = table_list,
    .open = table_open,
    .volume = fake_volume,
    .mounts = fake_mounts,
};

/** @brief The screen fresh, the table card in, @p name opened. */
static void open_graph(const char *name)
{
    fresh();
    read_fixture("limit-two-sides.csv", g_limit, sizeof(g_limit));
    read_fixture("atest-two-steps.csv", g_atest, sizeof(g_atest));
    read_fixture("sweep-triangle.csv", g_sweep, sizeof(g_sweep));
    log_viewer_set_io(&k_table_io);
    log_viewer_refresh();
    REQUIRE(log_viewer_show(LOG_TAB_USER, name, g_mounts) == LOG_SHOW_OPEN);
    draw();
}

/** @brief The line whose label is @p label, -1 for none. */
static int line_of(const char *label)
{
    char got[64];
    for (int i = 0; i < log_table_lines(); ++i) {
        if (strcmp(log_table_label(i, got, sizeof(got)), label) == 0) {
            return i;
        }
    }
    return -1;
}

/** @brief File @p f's cell on the line labelled @p label. */
static const char *cell_of(const char *label, int f, char *out, size_t n)
{
    out[0] = '\0';
    const int i = line_of(label);
    return i >= 0 ? log_table_cell(i, f, out, n) : out;
}

/* ------------------------------------------------------------- the cases */

/* The tabs on the graph of the three kinds that give figures, and on no
 * other: RUDDR keeps its own SEARCH | STEPS, MOTOR has no figures. */
TEST_CASE(the_tabs_show_on_limit_atest_and_servo_only)
{
    open_graph("LIMIT011.CSV");
    CHECK(log_graph_shown());
    CHECK(log_table_tabs());
    CHECK(!log_table_shown());
    open_graph("ATEST005.CSV");
    CHECK(log_table_tabs());
    open_graph("SERVO015.CSV");
    CHECK(log_table_tabs());
    open_graph("MOTOR042_kv1200.CSV");
    CHECK(log_graph_shown());
    CHECK(!log_table_tabs());
    /* A tap where the tabs would be does nothing there. */
    tap(TAB_TABLE_CX, TAB_CY);
    CHECK(!log_table_shown());
    draw();
}

/* MORE > X AXIS: PULSE keeps a SERVO run's tabs, and TABLE there shows
 * the figures of the SERVO run. */
TEST_CASE(the_tabs_stay_on_a_servo_run_over_its_pulse)
{
    char got[64];
    open_graph("SERVO015.CSV");
    REQUIRE(log_table_tabs());
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    draw();
    tap(LV_MORE_ROW_CX, LV_MORE_PULSE_CY);
    draw();
    REQUIRE(log_viewer_preset() == LOG_PRESET_SERVO_PULSE);
    REQUIRE(log_graph_shown());
    CHECK(log_table_tabs());
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    draw();
    const log_fig_table_t *t = log_table_figures();
    REQUIRE(t != NULL);
    CHECK_EQ(t->n_files, 1);
    CHECK(line_of("GAIN") >= 0);
    CHECK(cell_of("GAIN", 0, got, sizeof(got))[0] != '\0');
}

/* TABLE shows the open file's figures: the `info` cell's conditions first,
 * the figures of LIMIT after, without the high side's bound, which this
 * run lacks in its first search. */
TEST_CASE(table_shows_the_conditions_and_the_figures_of_the_file)
{
    char got[64];
    open_graph("LIMIT011.CSV");
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    draw();
    const log_fig_table_t *t = log_table_figures();
    REQUIRE(t != NULL);
    CHECK_EQ(t->n_files, 1);
    CHECK(t->matched);
    /* NAME, NOTE, FIRMWARE, METER, ANGLE SOURCE; then 16 figures. */
    CHECK_EQ(log_table_lines(), 5 + 16);
    CHECK_STR_EQ(log_table_label(0, got, sizeof(got)), "NAME");
    CHECK_STR_EQ(log_table_cell(0, 0, got, sizeof(got)), "MG90S");
    CHECK_STR_EQ(cell_of("NOTE", 0, got, sizeof(got)), "dry");
    CHECK_STR_EQ(cell_of("METER", 0, got, sizeof(got)), "INA3221 0x41 CH2");
    CHECK_EQ(line_of("DATE"), -1);
    CHECK_STR_EQ(cell_of("MEAN CURRENT", 0, got, sizeof(got)), "0.059A");
    CHECK_STR_EQ(cell_of("BOUND PULSE LOW", 0, got, sizeof(got)), "1450us");
    CHECK_STR_EQ(cell_of("GAIN", 0, got, sizeof(got)), "10.33°/100us");
    CHECK_EQ(line_of("BOUND PULSE HIGH"), -1);
    /* A file the table does not hold has no cell. */
    CHECK_STR_EQ(log_table_cell(0, 1, got, sizeof(got)), "");
    CHECK_STR_EQ(log_table_cell(99, 0, got, sizeof(got)), "");
}

/* A drag scrolls a line per 24px, held at the last page; < and > scroll
 * a page; the footer names the lines on screen. */
TEST_CASE(a_drag_scrolls_a_line_per_row_and_keys_a_page)
{
    open_graph("LIMIT011.CSV");
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    const int total = log_table_lines();
    REQUIRE(total > 14);
    send(TOUCH_EVENT_DOWN, TABLE_CX, TABLE_Y0 + 200);
    send(TOUCH_EVENT_MOVE, TABLE_CX, TABLE_Y0 + 200 - 23);
    CHECK_EQ(log_table_scroll(), 0);
    send(TOUCH_EVENT_MOVE, TABLE_CX, TABLE_Y0 + 200 - 48);
    CHECK_EQ(log_table_scroll(), 2);
    send(TOUCH_EVENT_MOVE, TABLE_CX, TABLE_Y0 + 200 - 24 * 40);
    CHECK_EQ(log_table_scroll(), total - 14);
    send(TOUCH_EVENT_MOVE, TABLE_CX, TABLE_Y0 + 200 + 24 * 40);
    CHECK_EQ(log_table_scroll(), 0);
    send(TOUCH_EVENT_UP, TABLE_CX, TABLE_Y0 + 200);
    draw();
    tap(LV_PV_NEXT_CX, LV_FOOT_CY);
    CHECK_EQ(log_table_scroll(), total - 14);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK_EQ(log_table_scroll(), 0);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK_EQ(log_table_scroll(), 0);
    draw();
}

/* A finger that holds the table while a second taps GRAPH and TABLE
 * again scrolls nothing after: the tab change ends its drag. */
TEST_CASE(a_tab_change_ends_a_drag_on_the_table)
{
    open_graph("LIMIT011.CSV");
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    send_id(TOUCH_EVENT_DOWN, 1, TABLE_CX, TABLE_Y0 + 200);
    send_id(TOUCH_EVENT_DOWN, 2, TAB_GRAPH_CX, TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, TAB_GRAPH_CX, TAB_CY);
    REQUIRE(!log_table_shown());
    send_id(TOUCH_EVENT_DOWN, 2, TAB_TABLE_CX, TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    send_id(TOUCH_EVENT_MOVE, 1, TABLE_CX, TABLE_Y0 + 200 - 24 * 4);
    CHECK_EQ(log_table_scroll(), 0);
    send_id(TOUCH_EVENT_UP, 1, TABLE_CX, TABLE_Y0 + 200 - 24 * 4);
    /* A new drag scrolls as ever. */
    send_id(TOUCH_EVENT_DOWN, 3, TABLE_CX, TABLE_Y0 + 200);
    send_id(TOUCH_EVENT_MOVE, 3, TABLE_CX, TABLE_Y0 + 200 - 48);
    CHECK_EQ(log_table_scroll(), 2);
    send_id(TOUCH_EVENT_UP, 3, TABLE_CX, TABLE_Y0 + 200 - 48);
    draw();
}

/* A press under the table moves no cursor of the graph behind it; GRAPH
 * brings the graph back with the cursor where it was. */
TEST_CASE(a_press_under_the_table_moves_no_cursor_and_graph_returns)
{
    open_graph("SERVO015.CSV");
    const int cursor = log_viewer_cursor();
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    tap(LV_PV_CX, TABLE_Y0 + 100);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor(), cursor);
    tap(TAB_GRAPH_CX, TAB_CY);
    CHECK(!log_table_shown());
    CHECK(log_graph_shown());
    draw();
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK(log_viewer_cursor() != cursor);
}

/* The tabs take a press anywhere in the summary row's height above them:
 * its top row and its bottom row select as well. */
TEST_CASE(the_tabs_take_the_summary_rows_whole_height)
{
    open_graph("LIMIT011.CSV");
    tap(TAB_TABLE_CX, 0);
    CHECK(log_table_shown());
    tap(TAB_GRAPH_CX, 27);
    CHECK(!log_table_shown());
    /* And 48px down, over the chips' row where no fourth chip stands and on
     * the table, which draws none; one row lower is not theirs. */
    tap(TAB_TABLE_CX, 48);
    CHECK(!log_table_shown());
    tap(TAB_TABLE_CX, 47);
    CHECK(log_table_shown());
    tap(TAB_GRAPH_CX, 48);
    CHECK(log_table_shown());
    tap(TAB_GRAPH_CX, 47);
    CHECK(!log_table_shown());
    /* Left of the tabs the summary row takes nothing. */
    tap(UI_PANEL_W - 8 - 3 - 234 - 20, TAB_CY);
    CHECK(!log_table_shown());
}

/* SERVO's table: its hysteresis and the matched range under the table;
 * no period for a sweep of 2 reversals, as the graph's summary shows none. */
TEST_CASE(a_servo_sweep_shows_its_figures_and_the_range)
{
    char got[64];
    open_graph("SERVO015.CSV");
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    CHECK_EQ(line_of("SWEEP PERIOD"), -1);
    CHECK_STR_EQ(cell_of("MEAN HYSTERESIS", 0, got, sizeof(got)), "0.45°");
    const log_fig_table_t *t = log_table_figures();
    REQUIRE(t != NULL);
    CHECK_FEQ(t->lo, 1500.0f);
    CHECK_FEQ(t->hi, 1550.0f);
    draw();
}

/* ATEST's table: a heading a step with its number, its figures under it,
 * a figure no file gives for a step left out. */
TEST_CASE(an_atest_shows_a_heading_a_step_and_its_figures)
{
    char got[64];
    open_graph("ATEST005.CSV");
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    const int head = line_of("STEP TEST 4.80V");
    REQUIRE(head >= 0);
    CHECK_STR_EQ(log_table_cell(head, 0, got, sizeof(got)), "STEP 1");
    CHECK_STR_EQ(log_table_label(head + 1, got, sizeof(got)),
                 "  IDLE CURRENT");
    CHECK_STR_EQ(log_table_cell(head + 1, 0, got, sizeof(got)), "0.012A");
    const int head2 = line_of("STEP TEST 6.00V");
    REQUIRE(head2 > head);
    /* Step 2 has one IDLE row: no noise window, and with no file to give
     * it the line is left out. */
    CHECK_STR_EQ(log_table_label(head2 + 2, got, sizeof(got)),
                 "  MOVE CURRENT");
    CHECK_STR_EQ(cell_of("ANGLE SOURCE", 0, got, sizeof(got)), "AS5600");
    draw();
}

/* A file opened while the table showed opens on GRAPH, and its table is
 * read again: the card is opened once more for it. */
TEST_CASE(a_new_file_opens_on_graph_and_reads_its_table_again)
{
    open_graph("LIMIT011.CSV");
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    REQUIRE(log_viewer_show(LOG_TAB_USER, "SERVO015.CSV", g_mounts)
            == LOG_SHOW_OPEN);
    CHECK(!log_table_shown());
    const int opens = g_opens;
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    CHECK_EQ(g_opens, opens + 1);
    const log_fig_table_t *t = log_table_figures();
    REQUIRE(t != NULL);
    CHECK_EQ(t->kind, LOG_PRESET_SERVO);
    /* Drawn again, the table is not read again. */
    draw();
    draw();
    CHECK_EQ(g_opens, opens + 1);
}

/* German: the tabs, the labels and the footer's line. */
TEST_CASE(the_table_speaks_german)
{
    char got[64];
    open_graph("ATEST005.CSV");
    ui_text_set_language(UI_LANG_DE);
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    CHECK(line_of("STEP-TEST 4.80V") >= 0);
    CHECK(line_of("  RUHESTROM") >= 0);
    const int head = line_of("STEP-TEST 4.80V");
    CHECK_STR_EQ(log_table_cell(head, 0, got, sizeof(got)), "SCHRITT 1");
    draw();
    ui_text_set_language(UI_LANG_EN);
}

/* While TABLE shows, - + FIT CURSOR are grey and a press on them does
 * nothing; a Dial detent scrolls a page as > does; the line under the
 * plot names the lines.  GRAPH again: the cursor and CURSOR work. */
TEST_CASE(the_table_greys_the_zoom_keys_and_a_turn_scrolls_it)
{
    char got[160];
    open_graph("LIMIT011.CSV");
    const int cur = log_viewer_cursor();
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    const int total = log_table_lines();
    REQUIRE(total > 14);
    CHECK(!log_viewer_key_enabled(LV_PV_IN_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_FIT_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_PV_AB_CX, LV_FOOT_CY));
    CHECK(log_viewer_key_enabled(LV_PV_NEXT_CX, LV_FOOT_CY));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_b(), -1);
    CHECK(log_viewer_turn(0, 1));
    CHECK_EQ(log_table_scroll(), total - 14);
    CHECK_EQ(log_viewer_cursor(), cur);
    log_viewer_readout(got, sizeof(got));
    CHECK(strstr(got, "LINES ") == got);
    draw();
    tap(TAB_GRAPH_CX, TAB_CY);
    REQUIRE(!log_table_shown());
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    CHECK_EQ(log_viewer_cursor_a(), cur);
    const int b = log_viewer_cursor_b();
    CHECK(b >= 0 && b != cur);
    draw();
    /* TABLE over two cursors has the plot's whole height again; GRAPH has
     * both where they were. */
    tap(TAB_TABLE_CX, TAB_CY);
    REQUIRE(log_table_shown());
    CHECK(!log_viewer_key_enabled(LV_PV_ANA_CX, LV_FOOT_CY));
    draw();
    tap(TAB_GRAPH_CX, TAB_CY);
    CHECK_EQ(log_viewer_cursor_a(), cur);
    CHECK_EQ(log_viewer_cursor_b(), b);
    draw();
}

int main(void)
{
    RUN(the_tabs_show_on_limit_atest_and_servo_only);
    RUN(the_tabs_stay_on_a_servo_run_over_its_pulse);
    RUN(table_shows_the_conditions_and_the_figures_of_the_file);
    RUN(a_drag_scrolls_a_line_per_row_and_keys_a_page);
    RUN(a_tab_change_ends_a_drag_on_the_table);
    RUN(a_press_under_the_table_moves_no_cursor_and_graph_returns);
    RUN(the_tabs_take_the_summary_rows_whole_height);
    RUN(a_servo_sweep_shows_its_figures_and_the_range);
    RUN(an_atest_shows_a_heading_a_step_and_its_figures);
    RUN(a_new_file_opens_on_graph_and_reads_its_table_again);
    RUN(the_table_speaks_german);
    RUN(the_table_greys_the_zoom_keys_and_a_turn_scrolls_it);
    return test_summary("logview_table");
}
