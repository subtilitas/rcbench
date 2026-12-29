/**
 * @file
 * @brief LOGS' comparison beside the bench's other views: set voltages
 *        compared in whole millivolts; a BENCH-named supply run listed;
 *        renamed run logs listed beside the originals; one cursor, the knob
 *        and the readout under the plot; TABLE taking
 *        the knob first and showing the compared files' figures; no EVENT
 *        line over a comparison; a compared file's unreadable cells named;
 *        a press held across GRAPH | TABLE cancelled.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_cmp_rig.h"

#include "../../shared/ui/logs/log_table_int.h"
#include "../../shared/ui/logs/log_cursors_test.h"
#include "../../shared/ui/logs/log_table_test.h"

/* ------------------------------------------------------------- the cases */

/* Set voltages exactly 0.1V apart are the same condition: compared in
 * whole millivolts, 7.30V and 7.20V are 100mV apart, not more (as floats
 * 0.1000004V); 7.30V and 7.60V are marked. */
TEST_CASE(set_voltages_0v1_apart_are_not_marked)
{
    start("SUPPL024.CSV");
    REQUIRE(choose(1, "SUPPL026.CSV"));
    CHECK_EQ(log_compare_differ(1), 0u);
    REQUIRE(choose(2, "SUPPL011.CSV"));
    CHECK_EQ(log_compare_differ(2), 0x04u);
}

/* A compared file with cells that do not read: the summary's row says so
 * in the warning colour and names the file. */
TEST_CASE(unreadable_cells_stay_shown_and_name_their_file)
{
    char got[96];
    start("SUPPL010.CSV");
    REQUIRE(choose(1, "SUPPL025.CSV"));
    done();
    REQUIRE(log_compare_unreadable_line(got, sizeof(got)));
    CHECK_STR_EQ(got, "FILE 2: 1 CELLS UNREADABLE");
    int warn = 0;
    /* Right-aligned on the summary's row, as the single file's count. */
    for (int y = 4; y < 24; ++y) {
        for (int x = 600; x < 1008; ++x) {
            warn += (px(x, y) == UI_WARN);
        }
    }
    CHECK(warn > 100);
}

/* A cell of a compared file that does not read has no value at the cursor:
 * its trace holds the value before it, its chip shows `---`. */
TEST_CASE(a_compared_cell_without_a_number_shows_no_value)
{
    start("SUPPL010.CSV");
    REQUIRE(choose(1, "SUPPL025.CSV"));
    done();
    (void)log_viewer_turn(0, 2 - log_viewer_cursor());
    CHECK(fabsf(log_compare_value_at_cursor(1) - 0.7f) < 1e-4f);
    CHECK(log_viewer_turn(0, 1));
    CHECK(isfinite(log_compare_value_at_cursor(0)));
    CHECK(isnan(log_compare_value_at_cursor(1)));
    draw();
    CHECK(log_viewer_turn(0, 1));
    CHECK(fabsf(log_compare_value_at_cursor(1) - 0.7f) < 1e-4f);
}

/* TABLE beside a comparison: one column a file, each in its row's place;
 * a row left empty keeps its column empty.  GRAPH brings the comparison
 * back. */
TEST_CASE(table_shows_the_compared_files_in_their_rows_columns)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    REQUIRE(log_compare_files() == 2);
    REQUIRE(log_table_tabs());
    tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    draw();
    REQUIRE(log_table_shown());
    const log_fig_table_t *ft = log_table_figures();
    REQUIRE(ft != NULL);
    CHECK_EQ(ft->n_files, 3);
    /* The empty row 2 takes no part in the range or the figures. */
    CHECK(ft->matched);
    char cell[48];
    CHECK_STR_EQ(log_table_cell(log_table_lines() - 1, 1, cell, sizeof(cell)),
                 "");
    CHECK(log_table_cell(log_table_lines() - 1, 2, cell, sizeof(cell))[0]
          != '\0');
    tap(LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    draw();
    CHECK(!log_table_shown());
    CHECK_EQ(log_compare_files(), 2);
}

/* Three files: a value's difference to file 1 ends clear of the next file's
 * value, 12px at least on every line. */
TEST_CASE(a_difference_stands_clear_of_the_next_files_value)
{
    int drawn = 0;
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    draw();
    REQUIRE(log_table_shown());
    for (int i = 0; i < LT_ROWS; ++i) {
        const gfx_color_t ground = px(LT_COL_X(2) - 1, LT_ROW_Y(i) + 1);
        for (int y = LT_ROW_Y(i); y < LT_ROW_Y(i) + LT_ROW_H; ++y) {
            for (int x = LT_COL_X(2) - 60; x < LT_COL_X(2); ++x) {
                const bool ink = px(x, y) != ground;
                drawn += ink ? 1 : 0;
                if (ink && x >= LT_COL_X(2) - 12) {
                    T_FAIL("line %d: ink %dpx before file 3", i,
                           LT_COL_X(2) - x);
                    return;
                }
            }
        }
    }
    CHECK(drawn > 100);
    tap(LV_TT_TAB_CX(0), LV_TT_TAB_CY);
}

/* A supply run of firmware 0.21.0 and older is named BENCHnnn: COMPARE
 * lists it beside SUPPLnnn files, and its header makes it a supply run. */
TEST_CASE(a_bench_named_supply_run_is_listed_and_compared)
{
    start("SUPPL010.CSV");
    REQUIRE(choose(1, "BENCH001.CSV"));
    done();
    CHECK_EQ(log_compare_files(), 2);
}

/* A run log renamed on a computer has no name a kind knows; its header
 * does.  A renamed file is the reference or a partner beside renamed and
 * original ones; a renamed file of another kind is listed and refused by
 * its header; a file named as another kind is not listed. */
TEST_CASE(renamed_files_are_listed_and_compared)
{
    char msg[160];
    make_card();
    card_add("MYTEST.CSV", g_a);
    card_add("Test B.csv", g_b);
    card_add("SUPPLY dry.CSV", g_suppl_a);
    card_add("notes.TXT", "x");
    /* Renamed with renamed, then with an original. */
    open_name("MYTEST.CSV");
    open_panel();
    REQUIRE(choose(1, "Test B.csv"));
    REQUIRE(choose(2, "LIMIT002.CSV"));
    /* Row 3's list: not the reference, not a file in another row, not a
     * report-like or non-CSV file, not a file named as another kind. */
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(3));
    draw();
    CHECK(log_compare_pick_count() > 1);
    CHECK_EQ(pick_index("MYTEST.CSV"), -1);
    CHECK_EQ(pick_index("Test B.csv"), -1);
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    CHECK_EQ(pick_index("notes.TXT"), -1);
    CHECK_EQ(pick_index("SUPPL010.CSV"), -1);
    CHECK(pick_index("LIMIT003.CSV") >= 0);
    tap_pick(0);
    done();
    CHECK_EQ(log_compare_files(), 3);
    /* An original reference with a renamed partner. */
    open_name("LIMIT001.CSV");
    open_panel();
    REQUIRE(choose(1, "MYTEST.CSV"));
    REQUIRE(choose(2, "Test B.csv"));
    done();
    CHECK_EQ(log_compare_files(), 3);
    /* A renamed file of another kind is listed; its header refuses it. */
    open_name("LIMIT001.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    CHECK_EQ(pick_index("SUPPL010.CSV"), -1);
    const int r = pick_index("SUPPLY dry.CSV");
    REQUIRE(r >= 0);
    tap_pick(r);
    CHECK_STR_EQ(log_compare_name(1), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "SUPPLY dry.CSV holds another kind of run.");
    /* The same from a renamed supply run: LIMIT files stay unlisted. */
    open_name("SUPPLY dry.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    CHECK(pick_index("SUPPL010.CSV") >= 0);
    CHECK(pick_index("BENCH001.CSV") >= 0);
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    CHECK(pick_index("MYTEST.CSV") >= 0);
    CHECK_EQ(pick_index("SUPPLY dry.CSV"), -1);
    CHECK_EQ(pick_index("notes.TXT"), -1);
    tap_pick(0);
    done();
}

/* A servo's folder: the runs of the reference's kind alone, the latest first,
 * and a run log a person renamed. */
TEST_CASE(a_servos_folder_offers_its_kind_newest_first)
{
    static const char *const k_want[] = {
        "limit run_010.csv", "limit run_002.csv", "MYTEST.CSV",
    };
    make_card();
    card_add("limit run_002.csv", g_b);
    card_add("limit run_009.csv", g_a);
    card_add("limit run_010.csv", g_c);
    card_add("MYTEST.CSV", g_d);
    card_add("rudder auto_011.csv", g_ruddr_a);
    card_add("automatic test_012.csv", g_a);
    card_add("servo run_013.csv", g_a);
    for (int i = 0; i < g_n; ++i) {
        if (log_name_number(g_card[i].name) >= 0) {
            g_card[i].gone = true;      /* a servo's folder has none of them */
        }
    }
    open_name("limit run_009.csv");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    for (int i = 0; i < (int)(sizeof(k_want) / sizeof(k_want[0])); ++i) {
        CHECK_EQ(pick_index(k_want[i]), 1 + i);     /* after NONE */
    }
    CHECK_EQ(log_compare_pick_count(), 4);
    tap_pick(1);
    CHECK_STR_EQ(log_compare_name(1), "limit run_010.csv");
    done();
    CHECK_EQ(log_compare_files(), 2);
}

/* A comparison has one cursor on the reference's rows and the whole range:
 * - + FIT CURSOR take no press, the readout under the plot is the comparison's
 * line, and the knob steps the cursor as < and > do. */
TEST_CASE(a_comparison_has_one_cursor_the_knob_moves)
{
    char got[96];
    char want[96];
    start("SUPPL010.CSV");
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    CHECK(!log_viewer_key_enabled(LV_PV_AB_CX, LV_FOOT_CY));
    CHECK(!log_viewer_key_enabled(LV_CMP_QTY_CX, LV_FOOT_CY));
    CHECK(log_viewer_key_enabled(LV_PV_NEXT_CX, LV_FOOT_CY));
    tap(LV_PV_AB_CX, LV_FOOT_CY);
    draw();
    CHECK_EQ(log_viewer_cursor_b(), -1);
    const int was = log_viewer_cursor();
    CHECK(log_viewer_turn(0, -3));
    CHECK_EQ(log_viewer_cursor(), was - 3);
    draw();
    log_viewer_readout(got, sizeof(got));
    REQUIRE(log_compare_cursor_line(want, sizeof(want)));
    CHECK_STR_EQ(got, want);
}

/* TABLE beside a comparison takes the knob first: it scrolls the table and
 * leaves the cursor where it is. */
TEST_CASE(the_knob_scrolls_table_before_the_comparison)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    draw();
    REQUIRE(log_table_shown());
    const int was = log_viewer_cursor();
    CHECK(log_viewer_turn(0, 1));
    CHECK_EQ(log_viewer_cursor(), was);
}

/* A comparison draws its files' lines only: the reference's STOP line in the
 * danger colour shows on its own graph, not over the comparison. */
TEST_CASE(a_comparison_draws_no_event_lines)
{
    make_card();
    open_name("SUPPL030.CSV");
    CHECK(plot_count(UI_DANGER) > 0);
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    CHECK_EQ(plot_count(UI_DANGER), 0);
}

/* A finger held on a chip or on QUANTITY while a second finger switches to
 * TABLE and back presses nothing when it lifts. */
TEST_CASE(a_press_held_across_graph_and_table_is_cancelled)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    REQUIRE(log_table_tabs());
    send_id(TOUCH_EVENT_DOWN, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    REQUIRE(log_table_shown());
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    REQUIRE(!log_table_shown());
    send_id(TOUCH_EVENT_UP, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    const int qty = log_compare_quantity();
    send_id(TOUCH_EVENT_DOWN, 1, LV_CMP_QTY_CX, LV_FOOT_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(1), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    send_id(TOUCH_EVENT_UP, 1, LV_CMP_QTY_CX, LV_FOOT_CY);
    draw();
    CHECK_EQ(log_compare_quantity(), qty);
}

/* Whether two boxes of the frame, w x h in one row, hold the same letters
 * on the ground bg, each in a colour of its own. */
static bool same_box(int xa, int xb, int y0, int w, int h, gfx_color_t bg)
{
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x) {
            if ((px(xa + x, y0 + y) == bg) != (px(xb + x, y0 + y) == bg)) {
                return false;
            }
        }
    }
    return true;
}

/* TABLE's head row (log_table_int.h): file f's name, 14 cells after its
 * swatch and its number, columns 184px apart. */
#define HEAD_X(f) (272 + (f) * 184 + 16 + 20)
#define HEAD_W    140

/* A servo's runs, `limit run_000.csv` to `limit run_002.csv`, differ in the
 * number at the end alone, a bench's renamed runs in the one behind the
 * prefix: each chip shows it on its first line and TABLE's head row shows
 * it, with an `info` cell that names one servo for all of them and without
 * one; in English and German. */
TEST_CASE(names_that_differ_at_the_end_stay_apart)
{
    static const char *const k_info[] = { "", "dut=KST X10&meter=PD mini" };
    static const char *const k_names[][3] = {
        { "limit run_000.csv", "limit run_001.csv", "limit run_002.csv" },
        { "LIMIT042_right side.CSV", "LIMIT043_right side.CSV",
          "LIMIT044_right side.CSV" },
    };
    for (int k = 0; k < 4; ++k) {
        const char *const *const names = k_names[k / 2];
        for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
            ui_text_set_language((ui_lang_t)lang);
            make_card();
            limit(g_a, sizeof(g_a), 1000, 2000, 0.050, k_info[k & 1]);
            for (int f = 0; f < 3; ++f) {
                card_add(names[f], g_a);
            }
            open_name(names[0]);
            open_panel();
            REQUIRE(choose(1, names[1]));
            REQUIRE(choose(2, names[2]));
            done();
            /* The chips are 256px apart: the first line's name from x 54. */
            const int left = LV_GR_CHIP_CX(0) - 120;
            const int top = LV_GR_CHIP_CY - 22;
            const int x = left + 54, y = top + 2, w = 146, h = 20;
            for (int a = 0; a < 3; ++a) {
                for (int b = a + 1; b < 3; ++b) {
                    CHECK(!same_box(x + a * 256, x + b * 256, y, w, h,
                                    UI_PANEL));
                }
            }
            tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
            draw();
            REQUIRE(log_table_shown());
            for (int a = 0; a < 3; ++a) {
                CHECK(!same_box(HEAD_X(a), HEAD_X((a + 1) % 3), top + 4,
                                HEAD_W, 20, UI_BG));
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(set_voltages_0v1_apart_are_not_marked);
    RUN(a_bench_named_supply_run_is_listed_and_compared);
    RUN(renamed_files_are_listed_and_compared);
    RUN(a_servos_folder_offers_its_kind_newest_first);
    RUN(a_comparison_has_one_cursor_the_knob_moves);
    RUN(the_knob_scrolls_table_before_the_comparison);
    RUN(a_comparison_draws_no_event_lines);
    RUN(a_compared_cell_without_a_number_shows_no_value);
    RUN(table_shows_the_compared_files_in_their_rows_columns);
    RUN(a_difference_stands_clear_of_the_next_files_value);
    RUN(unreadable_cells_stay_shown_and_name_their_file);
    RUN(a_press_held_across_graph_and_table_is_cancelled);
    RUN(names_that_differ_at_the_end_stay_apart);
    return test_summary("logview_compare_more");
}
