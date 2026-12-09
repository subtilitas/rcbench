/**
 * @file test_logview_compare_more.c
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

/* A comparison has one cursor on the reference's rows and the whole range:
 * - + FIT A|B take no press, the readout under the plot is the comparison's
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

int main(void)
{
    RUN(set_voltages_0v1_apart_are_not_marked);
    RUN(a_bench_named_supply_run_is_listed_and_compared);
    RUN(renamed_files_are_listed_and_compared);
    RUN(a_comparison_has_one_cursor_the_knob_moves);
    RUN(the_knob_scrolls_table_before_the_comparison);
    RUN(a_comparison_draws_no_event_lines);
    RUN(table_shows_the_compared_files_in_their_rows_columns);
    RUN(unreadable_cells_stay_shown_and_name_their_file);
    RUN(a_press_held_across_graph_and_table_is_cancelled);
    return test_summary("logview_compare_more");
}
