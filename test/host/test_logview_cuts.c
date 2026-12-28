/**
 * @file
 * @brief LOGS' notes on a file past a limit (log_table.h, log_graph.h):
 *        TABLE's figures from rows 1-4096 of a SERVO run of 4,097 rows,
 *        none for one of 4,096; in a comparison the note names the file; a
 *        LIMIT RUN of 2,049 rows opens by row number with the note that
 *        the XY graph takes at most 2,048, one of 2,048 opens in the graph
 *        without it; both notes drawn and in German.
 *
 * The failures under test: figures of a cut file shown with no word of the
 * rows they leave out; a long LIMIT RUN plotted by row number with no word
 * of why; a note on a file that is whole.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_rig.h"

#include <stdio.h>
#include <string.h>

#include "log_compare.h"
#include "log_fig.h"
#include "log_graph.h"
#include "log_marks.h"
#include "log_preset.h"
#include "log_table.h"
#include "../../shared/ui/logs/log_compare_test.h"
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

/* ------------------------------------------------------------- the card */

/** @brief SERVO runs of LOG_FIG_ROWS + 1 and LOG_FIG_ROWS rows, and of 40. */
static char g_servo_cut[LOG_FIG_ROWS * 48 + 256];
static char g_servo_whole[LOG_FIG_ROWS * 48 + 256];
static char g_servo_short[4096];
/** @brief LIMIT RUNs of LOG_MARKS_ROWS + 1 and LOG_MARKS_ROWS rows. */
static char g_limit_cut[LOG_MARKS_ROWS * 64 + 256];
static char g_limit_whole[LOG_MARKS_ROWS * 64 + 256];

/** @brief The card's files. */
static const struct {
    const char *name;
    const char *text;
} k_files[] = {
    { "SERVO050.CSV", g_servo_cut },
    { "SERVO051.CSV", g_servo_whole },
    { "SERVO052.CSV", g_servo_short },
    { "LIMIT050.CSV", g_limit_cut },
    { "LIMIT051.CSV", g_limit_whole },
};

/**
 * @brief A SERVO run of @p rows rows: a 10s triangle from 1000us to
 *        2000us, 19 rows a second.
 * @param buf   Takes the text.
 * @param cap   Its bytes.
 * @param rows  The rows.
 */
static void make_servo(char *buf, size_t cap, int rows)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "time (s);voltage (V);current (A);"
                                 "pulse (us);angle (deg);source;info\n");
    for (int i = 0; i < rows && at < cap; ++i) {
        const float ts = (float)i / 19.0f;
        const float ph = fmodf(ts, 10.0f) / 10.0f;
        const float tri = (ph < 0.5f) ? 2.0f * ph : 2.0f - 2.0f * ph;
        const int us = 1000 + (int)lroundf(1000.0f * tri);
        at += (size_t)snprintf(buf + at, cap - at,
                               "%.3f;6.00;0.200;%d;%.1f;bench;\n",
                               (double)ts, us, (us - 1500) * 0.09);
    }
}

/**
 * @brief A LIMIT RUN of @p rows rows: the low side from 1500us down in
 *        1us steps, again from 1500us after each 500.
 * @param buf   Takes the text.
 * @param cap   Its bytes.
 * @param rows  The rows.
 */
static void make_limit(char *buf, size_t cap, int rows)
{
    size_t at = (size_t)snprintf(buf, cap, "%s",
                                 "row;search;side;pulse (us);current (A);"
                                 "voltage (V);angle (deg);state;free (A);"
                                 "threshold (A);end point (us);info\n");
    for (int i = 0; i < rows && at < cap; ++i) {
        const int us = 1500 - (i % 500);
        at += (size_t)snprintf(buf + at, cap - at,
                               "%d;1;LOW;%d;0.050;6.00;%.2f;FREE;0.050;"
                               "0.200;;\n", i + 1, us, (us - 1500) * 0.04);
    }
}

/** @brief Write the card's files, once. */
static void make_files(void)
{
    static bool made;
    if (made) {
        return;
    }
    made = true;
    make_servo(g_servo_cut, sizeof(g_servo_cut), LOG_FIG_ROWS + 1);
    make_servo(g_servo_whole, sizeof(g_servo_whole), LOG_FIG_ROWS);
    make_servo(g_servo_short, sizeof(g_servo_short), 40);
    make_limit(g_limit_cut, sizeof(g_limit_cut), LOG_MARKS_ROWS + 1);
    make_limit(g_limit_whole, sizeof(g_limit_whole), LOG_MARKS_ROWS);
}

/** @brief List hook: the card's files, one page. */
static int cut_list(log_viewer_file_t *out, int max_entries,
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

static log_mem_ctx_t g_cut_ctx;

/** @brief Open hook: a file of the card as an in-memory source. */
static bool cut_open(const char *name, log_source_t *src, void *ctx)
{
    (void)ctx;
    for (size_t i = 0; i < sizeof(k_files) / sizeof(k_files[0]); ++i) {
        if (strcmp(name, k_files[i].name) == 0) {
            log_source_memory(src, &g_cut_ctx, k_files[i].text,
                              strlen(k_files[i].text));
            return true;
        }
    }
    return false;
}

static const log_viewer_io_t k_cut_io = {
    .list = cut_list,
    .open = cut_open,
    .volume = fake_volume,
    .mounts = fake_mounts,
};

/** @brief The screen fresh, the card in, @p name opened and drawn. */
static bool open_cut(const char *name)
{
    make_files();
    fresh();
    log_viewer_set_io(&k_cut_io);
    log_viewer_refresh();
    if (log_viewer_show(LOG_TAB_BENCH, name, g_mounts) != LOG_SHOW_OPEN) {
        return false;
    }
    draw();
    return true;
}

/** @brief TABLE tapped and drawn. */
static void show_table(void)
{
    tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    draw();
}

/** @brief Pixels of colour @p col in the rectangle (@p x0, @p y0) to
 *         (@p x1, @p y1), ends excluded. */
static int count_in(gfx_color_t col, int x0, int y0, int x1, int y1)
{
    int n = 0;
    for (int y = y0; y < y1; ++y) {
        for (int x = x0; x < x1; ++x) {
            n += s_fb[y * W + x] == col;
        }
    }
    return n;
}

/* ------------------------------------------------------------- the cases */

/* A SERVO run of 4,097 rows: TABLE takes rows 1-4096 and says so right of
 * the range's line, in English and German; the figures are those of the
 * rows taken. */
TEST_CASE(table_names_the_rows_its_figures_take)
{
    char got[96];
    REQUIRE(open_cut("SERVO050.CSV"));
    REQUIRE(log_graph_shown());
    REQUIRE(log_table_tabs());
    /* GRAPH shows: no note. */
    CHECK_STR_EQ(log_table_cut_note(got, sizeof(got)), "");
    show_table();
    REQUIRE(log_table_shown());
    CHECK_STR_EQ(log_table_cut_note(got, sizeof(got)),
                 "FIGURES FROM ROWS 1-4096 OF 4097");
    /* Drawn right of the range's line, under the table. */
    const int dim = count_in(UI_TEXT_DIM, 300, 410, 860, 450);
    CHECK(dim > 100);
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(log_table_cut_note(got, sizeof(got)),
                 "KENNZAHLEN AUS ZEILEN 1-4096 VON 4097");
    draw();
    ui_text_set_language(UI_LANG_EN);
    CHECK_STR_EQ(log_table_cut_note(NULL, 0), "");
    CHECK_STR_EQ(log_table_cut_note(got, 0), "");
}

/* A SERVO run of exactly 4,096 rows is whole: no note. */
TEST_CASE(a_whole_file_has_no_note)
{
    char got[96];
    REQUIRE(open_cut("SERVO051.CSV"));
    show_table();
    REQUIRE(log_table_shown());
    CHECK_STR_EQ(log_table_cut_note(got, sizeof(got)), "");
    CHECK_EQ(count_in(UI_TEXT_DIM, 300, 410, 860, 450), 0);
    CHECK(!log_graph_cut_note(got, sizeof(got)));
}

/* A comparison: the reference is whole, file 2 is cut; the note names
 * file 2. */
TEST_CASE(a_comparisons_note_names_the_cut_file)
{
    char got[96];
    REQUIRE(open_cut("SERVO052.CSV"));
    REQUIRE(log_graph_shown());
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    tap(LV_MORE_ROW_CX, LV_MORE_COMPARE_SERVO_CY);
    draw();
    REQUIRE(log_compare_panel_open());
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    for (int r = 0; r < log_compare_pick_count(); ++r) {
        if (strcmp(log_compare_pick_name(r), "SERVO050.CSV") == 0) {
            tap(LV_CMP_PICK_CX, LV_CMP_PICK_CY(r - log_compare_pick_scroll()));
            draw();
        }
    }
    tap(LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    draw();
    REQUIRE(log_compare_files() == 2);
    show_table();
    REQUIRE(log_table_shown());
    CHECK_STR_EQ(log_table_cut_note(got, sizeof(got)),
                 "FILE 2: FIGURES FROM ROWS 1-4096 OF 4097");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(log_table_cut_note(got, sizeof(got)),
                 "DATEI 2: KENNZAHLEN AUS ZEILEN 1-4096 VON 4097");
    draw();
    ui_text_set_language(UI_LANG_EN);
}

/* A LIMIT RUN of 2,049 rows: past the XY graph, plotted by row number; the
 * summary's row says why, right-aligned, in English and German. */
TEST_CASE(a_limit_run_past_2048_rows_says_why_it_has_no_graph)
{
    char got[96];
    REQUIRE(open_cut("LIMIT050.CSV"));
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_LIMIT);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_PLOT);
    CHECK(!log_graph_shown());
    REQUIRE(log_graph_cut_note(got, sizeof(got)));
    CHECK_STR_EQ(got, "NO XY GRAPH: 2049 ROWS, AT MOST 2048");
    const int dim = count_in(UI_TEXT_DIM, 600, 4, 760, 24);
    CHECK(dim > 100);
    ui_text_set_language(UI_LANG_DE);
    REQUIRE(log_graph_cut_note(got, sizeof(got)));
    CHECK_STR_EQ(got, "KEINE XY-GRAFIK: 2049 ZEILEN, HÖCHSTENS 2048");
    draw();
    ui_text_set_language(UI_LANG_EN);
    CHECK(!log_graph_cut_note(NULL, 0));
}

/* A LIMIT RUN of 2,048 rows opens in the graph: no note. */
TEST_CASE(a_limit_run_of_2048_rows_opens_in_the_graph)
{
    char got[96];
    REQUIRE(open_cut("LIMIT051.CSV"));
    CHECK(log_graph_shown());
    CHECK(!log_graph_cut_note(got, sizeof(got)));
    CHECK_EQ(count_in(UI_TEXT_DIM, 600, 4, 760, 24), 0);
}

int main(void)
{
    RUN(table_names_the_rows_its_figures_take);
    RUN(a_whole_file_has_no_note);
    RUN(a_comparisons_note_names_the_cut_file);
    RUN(a_limit_run_past_2048_rows_says_why_it_has_no_graph);
    RUN(a_limit_run_of_2048_rows_opens_in_the_graph);
    return test_summary("logview_cuts");
}
