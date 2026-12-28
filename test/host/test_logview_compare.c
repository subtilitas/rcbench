/**
 * @file
 * @brief LOGS' comparison of up to 4 files (log_compare.h): MORE > COMPARE
 *        and its panel of 4 rows; 1, 2, 3 and 4 files; a file switched off
 *        and on by its chip; QUANTITY; one scale over every file; the
 *        matched range and two files with disjoint pulse ranges; files with
 *        and without the `info` cell and the marks for another meter and
 *        another set voltage; the 49th file of the list on the folder's
 *        second page; a file of another kind refused; the fourth file's
 *        allocation refused while the others stay; a compared file deleted
 *        while shown and by LOGS' DELETE; time files aligned at their first
 *        rows; RUDDER AUTO's other picture; the cursor and each file's
 *        value at it; the home tag; and a steady frame that draws nothing.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_cmp_rig.h"
#include "../../shared/ui/logs/log_graph_test.h"
#include "../../shared/ui/logs/log_table_test.h"

/* ------------------------------------------------------------- the cases */

/* The colours and patterns: white solid, amber 8 on 4 off, cyan 2 on 3
 * off, red 8 on 3 off 2 on 3 off. */
TEST_CASE(each_file_has_its_colour_and_pattern)
{
    CHECK_EQ(log_compare_color(0), ui_theme_color(UI_C_FILE_1));
    CHECK_EQ(log_compare_color(1), ui_theme_color(UI_C_FILE_2));
    CHECK_EQ(log_compare_color(2), ui_theme_color(UI_C_FILE_3));
    CHECK_EQ(log_compare_color(3), ui_theme_color(UI_C_FILE_4));
    for (int x = 0; x < 48; ++x) {
        CHECK(log_compare_pattern_on(0, x));
        CHECK_EQ(log_compare_pattern_on(1, x), x % 12 < 8);
        CHECK_EQ(log_compare_pattern_on(2, x), x % 5 < 2);
        const int c = x % 16;
        CHECK_EQ(log_compare_pattern_on(3, x), c < 8 || c == 11 || c == 12);
    }
}

/* One file: the panel holds the reference alone, DONE leaves the graph
 * as it was, MORE's list holds COMPARE over COLUMNS. */
TEST_CASE(one_file_is_the_graph_as_it_was)
{
    make_card();
    open_name("LIMIT001.CSV");
    REQUIRE(log_graph_shown());
    open_panel();
    REQUIRE(log_compare_panel_open());
    CHECK_STR_EQ(log_compare_name(0), "LIMIT001.CSV");
    CHECK_EQ(log_compare_files(), 0);
    done();
    CHECK(!log_compare_panel_open());
    CHECK_EQ(log_compare_files(), 0);
    CHECK(log_graph_shown());
    char got[160];
    log_viewer_summary(got, sizeof(got));
    CHECK_STR_EQ(got, "LIMIT001.CSV   52 ROWS   LIMIT RUN");
    /* COLUMNS still opens the import view from the list's last row. */
    tap(LV_PV_MORE_CX, LV_FOOT_CY);
    tap(LV_MORE_ROW_CX, LV_MORE_ROW_CY);
    CHECK_EQ(log_viewer_view(), LOG_VIEW_IMPORT);
}

/* 2, 3 and 4 files: each in its colour on one scale, the summary counts
 * them, the default quantity is current. */
TEST_CASE(two_three_and_four_files_share_one_scale)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    CHECK_EQ(log_compare_files(), 2);
    REQUIRE(choose(2, "LIMIT003.CSV"));
    CHECK_EQ(log_compare_files(), 3);
    REQUIRE(choose(3, "LIMIT004.CSV"));
    CHECK_EQ(log_compare_files(), 4);
    done();
    char got[160];
    log_viewer_summary(got, sizeof(got));
    CHECK_STR_EQ(got, "LIMIT001.CSV   4 FILES   LIMIT RUN");
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
    /* The fourth chip stands under GRAPH and TABLE and keeps its press: 12px
     * down it, the row that is the tabs' with fewer files. */
    tap(LV_GR_CHIP_CX(3), 40);
    draw();
    CHECK(log_compare_off(3));
    CHECK(!log_table_shown());
    tap(LV_GR_CHIP_CX(3), 40);
    draw();
    CHECK(!log_compare_off(3));
    /* GRAPH tapped twice at one place brings the chips back and switches
     * none: on the table as well its press ends over them. */
    for (int y = 4; y < 48; y += 4) {
        tap(LV_TT_TAB_CX(1), LV_TT_TAB_CY);
        CHECK(log_table_shown());
        tap(LV_TT_TAB_CX(0), y);
        CHECK_EQ(log_table_shown(), y >= 28);
        if (y < 28) {
            tap(LV_TT_TAB_CX(0), y);
        }
        CHECK(!log_compare_off(3));
        tap(LV_TT_TAB_CX(0), LV_TT_TAB_CY);
    }
    /* One scale: 0A on the foot (the pad stops at zero), the highest
     * current, file 4's 0.35A and its rows, under the top. */
    CHECK_EQ(log_compare_y_px(0.0f), PLOT_Y1);
    CHECK(log_compare_y_px(0.356f) > PLOT_Y0 + 8);
    CHECK(log_compare_y_px(0.356f) < log_compare_y_px(0.25f));
    /* The x scale is the union, 1000us to 2000us. */
    CHECK_EQ(log_compare_x_px(1000.0f), PLOT_X0);
    CHECK_EQ(log_compare_x_px(2000.0f), PLOT_X1);
    for (int f = 0; f < 4; ++f) {
        CHECK(plot_count(log_compare_color(f)) > 100);
    }
}

/* A chip tap switches its file off: none of its colour on the plot; a
 * second tap brings it back.  The scale stays. */
TEST_CASE(a_chip_switches_its_file_off_and_on)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    const int top = log_compare_y_px(0.15f);
    REQUIRE(plot_count(ui_theme_color(UI_C_FILE_2)) > 100);
    tap(LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(log_compare_off(1));
    CHECK_EQ(plot_count(ui_theme_color(UI_C_FILE_2)), 0);
    CHECK_EQ(log_compare_y_px(0.15f), top);
    tap(LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    CHECK(plot_count(ui_theme_color(UI_C_FILE_2)) > 100);
    /* The reference switches off as well. */
    tap(LV_GR_CHIP_CX(0), LV_GR_CHIP_CY);
    draw();
    CHECK(log_compare_off(0));
    CHECK_EQ(plot_count(UI_TEXT), 0);
}

/* A file's dashes: on a flat stretch of file 2's line, its colour stands
 * in the columns its pattern draws and in none of the others. */
TEST_CASE(a_line_is_drawn_in_its_pattern)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    /* The cursor and the numbers off the stretch: the cursor on 1500us. */
    int on = 0;
    int off = 0;
    for (int x = log_compare_x_px(1200.0f); x < log_compare_x_px(1400.0f);
         ++x) {
        const bool drawn = column_count(x, ui_theme_color(UI_C_FILE_2)) > 0;
        if (log_compare_pattern_on(1, x - PLOT_X0)) {
            on += drawn ? 1 : 0;
        } else {
            off += drawn ? 1 : 0;
        }
    }
    CHECK(on > 50);
    CHECK_EQ(off, 0);
}

/* QUANTITY steps from current to angle and back; the scale follows. */
TEST_CASE(quantity_steps_through_the_columns)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
    tap(LV_CMP_QTY_CX, LV_FOOT_CY);
    draw();
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "angle");
    /* The angle runs -20° to 20°, padded 6% of its 40°. */
    CHECK_EQ(log_compare_y_px(0.0f), (PLOT_Y0 + PLOT_Y1) / 2);
    tap(LV_CMP_QTY_CX, LV_FOOT_CY);
    draw();
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
}

/* The matched range: the pulses every file covers; none for two files
 * whose pulses do not meet. */
TEST_CASE(the_matched_range_is_what_every_file_covers)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_compare_matched(&lo, &hi));
    CHECK_EQ((int)lo, 1200);
    CHECK_EQ((int)hi, 1900);
    /* The bar under the plot spans it. */
    const int bar_y = LV_PV_BOTTOM + 3;
    CHECK_EQ(px(log_compare_x_px(1500.0f), bar_y), UI_ACCENT);
    CHECK(px(log_compare_x_px(1100.0f), bar_y) != UI_ACCENT);

    open_name("LIMIT005.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT006.CSV"));
    done();
    CHECK_EQ(log_compare_files(), 2);
    CHECK(!log_compare_matched(&lo, &hi));
    CHECK_EQ(log_compare_x_px(1000.0f), PLOT_X0);
    CHECK_EQ(log_compare_x_px(2000.0f), PLOT_X1);
}

/* The `info` cell: a file of another meter is marked, a file without the
 * cell or without a meter is not. */
TEST_CASE(files_with_and_without_the_info_cell)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    REQUIRE(choose(3, "LIMIT004.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x01u);
    CHECK_EQ(log_compare_differ(2), 0u);
    CHECK_EQ(log_compare_differ(3), 0u);
    done();
    /* The "!" tag on chip 2 only, in the warning colour. */
    int warn[4] = { 0, 0, 0, 0 };
    for (int f = 0; f < 4; ++f) {
        for (int y = 31; y < 49; ++y) {
            for (int x = LV_GR_CHIP_CX(f) + 100; x < LV_GR_CHIP_CX(f) + 120;
                 ++x) {
                warn[f] += (px(x, y) == UI_WARN);
            }
        }
    }
    CHECK_EQ(warn[0], 0);
    CHECK(warn[1] > 100);
    CHECK_EQ(warn[2], 0);
    CHECK_EQ(warn[3], 0);
}

/* Two SUPPLY runs: aligned at their first rows, so the second's 100.00s
 * start stands on the plot's left edge; the matched range runs to the
 * shorter run's end; the set voltages 0.2V apart are marked. */
TEST_CASE(time_files_align_at_their_first_rows)
{
    make_card();
    open_name("SUPPL010.CSV");
    REQUIRE(log_graph_time());
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x04u);
    done();
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_compare_matched(&lo, &hi));
    CHECK(fabsf(lo) < 1e-6f);
    CHECK(fabsf(hi - 1.95f) < 1e-3f);
    CHECK_EQ(log_compare_x_px(0.0f), PLOT_X0);
    CHECK_EQ(log_compare_x_px(2.95f), PLOT_X1);
    CHECK(plot_count(ui_theme_color(UI_C_FILE_2)) > 100);
    CHECK(plot_count(UI_TEXT) > 100);
    /* The values at the cursor: the reference's last row at 1.95s, the
     * other's row at the same time. */
    CHECK(fabsf(log_compare_value_at_cursor(0) - 0.5f) < 1e-4f);
    CHECK(fabsf(log_compare_value_at_cursor(1) - 0.8f) < 1e-4f);
}

/* A time file without a time column: its x is the row's number, and the
 * cursor's line names the row, not a time. */
TEST_CASE(a_time_file_without_a_time_column_runs_over_its_rows)
{
    char got[96];
    start("SUPPL020.CSV");
    REQUIRE(choose(1, "SUPPL021.CSV"));
    done();
    REQUIRE(log_compare_cursor_line(got, sizeof(got)));
    CHECK_STR_EQ(got, "row 40");
    float lo = 0.0f;
    float hi = 0.0f;
    REQUIRE(log_compare_matched(&lo, &hi));
    CHECK(fabsf(hi - 29.0f) < 1e-6f);
    open_name("SUPPL010.CSV");
    open_panel();
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    REQUIRE(log_compare_cursor_line(got, sizeof(got)));
    CHECK_STR_EQ(got, "time 1.95s");
}

/* A step of exactly the threshold, 0.70s to 1.20s at 0.1s rows, is no gap
 * in whole milliseconds: the reference's line runs on across it. */
TEST_CASE(a_step_of_the_threshold_does_not_break_a_line)
{
    start("SUPPL022.CSV");
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    int drawn = 0;
    for (int x = log_compare_x_px(0.75f); x <= log_compare_x_px(1.15f);
         ++x) {
        drawn += column_count(x, UI_TEXT) > 0 ? 1 : 0;
    }
    CHECK_EQ(drawn, log_compare_x_px(1.15f) - log_compare_x_px(0.75f) + 1);
}

/* A rise steeper than its run: the columns between the two rows join one
 * another, so the line is a line and not a row of dots, as on the single
 * file's graph. */
TEST_CASE(a_steep_step_is_drawn_as_a_line)
{
    start("SUPPL023.CSV");
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    const int x0 = log_compare_x_px(4.5f);
    const int x1 = log_compare_x_px(5.0f);
    const int rise = log_compare_y_px(0.1f) - log_compare_y_px(1.9f);
    REQUIRE(x1 - x0 > 20);
    REQUIRE(rise > 4 * (x1 - x0));
    /* Each column between the rows reaches the one before it. */
    int gapped = 0;
    for (int x = x0 + 2; x < x1 - 1; ++x) {
        gapped += column_count(x, UI_TEXT) < rise / (x1 - x0) ? 1 : 0;
    }
    CHECK_EQ(gapped, 0);
}

/* A column of the reference's name in other units is refused: mA and A
 * do not share a scale. */
TEST_CASE(a_file_in_other_units_is_refused)
{
    char msg[160];
    start("LIMIT001.CSV");
    CHECK(!choose(1, "LIMIT014.CSV"));
    CHECK_STR_EQ(log_compare_name(1), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT014.CSV gives current in other units than file 1.");
}

/* The 49th file: the list holds the folder's first 48 entries and OLDER
 * FILES, which reads the second page with NEWER FILES at its top. */
TEST_CASE(the_49th_file_is_on_the_lists_second_page)
{
    g_n = 0;
    limit(g_many, sizeof(g_many), 1000, 2000, 0.1, "");
    char name[16];
    for (int r = 1; r <= 50; ++r) {
        snprintf(name, sizeof(name), "LIMIT%03d.CSV", r);
        card_add(name, g_many);
    }
    open_name("LIMIT050.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    REQUIRE(log_compare_picking() == 1);
    /* NONE, 47 files (the reference is not listed), OLDER FILES. */
    CHECK_EQ(log_compare_pick_count(), 49);
    CHECK_STR_EQ(log_compare_pick_name(0), "NONE");
    CHECK_STR_EQ(log_compare_pick_name(1), "LIMIT049.CSV");
    CHECK_STR_EQ(log_compare_pick_name(47), "LIMIT003.CSV");
    CHECK_STR_EQ(log_compare_pick_name(48), "OLDER FILES");
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    tap_pick(48);
    REQUIRE(log_compare_picking() == 1);
    CHECK_EQ(log_compare_pick_count(), 4);
    CHECK_STR_EQ(log_compare_pick_name(1), "NEWER FILES");
    CHECK_STR_EQ(log_compare_pick_name(2), "LIMIT002.CSV");
    CHECK_STR_EQ(log_compare_pick_name(3), "LIMIT001.CSV");
    tap_pick(2);
    CHECK_STR_EQ(log_compare_name(1), "LIMIT002.CSV");
    CHECK_EQ(log_compare_picking(), -1);
    /* NEWER FILES reads the first page again. */
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(2));
    tap_pick(48);
    tap_pick(1);
    CHECK_STR_EQ(log_compare_pick_name(1), "LIMIT049.CSV");
}

/* A file named as the kind whose header is another's is refused, and the
 * panel says why; a file already in a slot is not listed for another. */
TEST_CASE(a_file_of_another_kind_is_refused)
{
    char msg[160];
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(2));
    draw();
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    CHECK_EQ(pick_index("LIMIT001.CSV"), -1);
    CHECK_EQ(pick_index("SUPPL010.CSV"), -1);
    const int r = pick_index("LIMIT007.CSV");
    REQUIRE(r >= 0);
    tap_pick(r);
    CHECK_STR_EQ(log_compare_name(2), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT007.CSV holds another kind of run.");
    done();
    CHECK_EQ(log_compare_files(), 2);
}

/* The fourth file's blocks refused: it is not taken, the panel says why,
 * the three files stay drawn. */
TEST_CASE(the_fourth_files_allocation_is_refused)
{
    char msg[160];
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    log_set_allocator(refuse, free);
    const bool took = choose(3, "LIMIT004.CSV");
    log_set_allocator(malloc, free);
    CHECK(!took);
    CHECK_STR_EQ(log_compare_name(3), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "Too little memory for LIMIT004.CSV: take another file out first.");
    done();
    CHECK_EQ(log_compare_files(), 3);
    CHECK(plot_count(ui_theme_color(UI_C_FILE_3)) > 100);
    /* With the memory back, the same file is taken. */
    open_panel();
    REQUIRE(choose(3, "LIMIT004.CSV"));
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)), "");
}

/* A compared file deleted while shown: its rows stay drawn from memory,
 * the list no longer offers it; DELETE on LOGS' list empties its slot. */
TEST_CASE(a_compared_file_deleted_while_shown)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    card_find("LIMIT002.CSV")->gone = true;
    draw();
    CHECK_EQ(log_compare_files(), 3);
    CHECK(plot_count(ui_theme_color(UI_C_FILE_2)) > 100);
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    CHECK_EQ(pick_index("LIMIT002.CSV"), -1);
    CHECK(screen()->back());
    CHECK(screen()->back());
    CHECK(!log_compare_panel_open());
}

/* LOGS' DELETE on a compared file empties its slot. */
TEST_CASE(deleting_a_compared_file_empties_its_slot)
{
    g_n = 0;
    limit(g_a, sizeof(g_a), 1000, 2000, 0.050, "");
    limit(g_b, sizeof(g_b), 1100, 1900, 0.150, "");
    card_add("LIMIT001.CSV", g_a);
    card_add("LIMIT002.CSV", g_b);
    card_add("LIMIT003.CSV", g_b);
    fresh();
    log_viewer_set_io(&k_cmp_io);
    log_viewer_set_tab(LOG_TAB_USER);
    /* Newest first: LIMIT003, LIMIT002, LIMIT001; a tap chooses the
     * row, a second opens it. */
    tap(LV_ROW_CX, LV_ROW_CY(2));
    tap(LV_ROW_CX, LV_ROW_CY(2));
    REQUIRE(log_graph_shown());
    REQUIRE(strcmp(log_viewer_open_name(), "LIMIT001.CSV") == 0);
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    done();
    tap(LV_PV_BACK_CX, LV_FOOT_CY);
    REQUIRE(log_viewer_view() == LOG_VIEW_BROWSE);
    /* Row 1, LIMIT002, chosen, then DELETE and the question's DELETE. */
    tap(LV_ROW_CX, LV_ROW_CY(1));
    tap(LV_DELETE_CX, LV_BR_FOOT_CY);
    tap(LV_DQ_DELETE_CX, LV_DQ_CY);
    CHECK(card_find("LIMIT002.CSV") == NULL);
    CHECK_STR_EQ(log_compare_name(1), "");
    CHECK_STR_EQ(log_compare_name(2), "LIMIT003.CSV");
}

/* The home tag closes the choice list, then the panel, then leaves the
 * graph for the list. */
TEST_CASE(the_home_tag_closes_the_list_then_the_panel)
{
    start("LIMIT001.CSV");
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    REQUIRE(log_compare_picking() == 1);
    CHECK(screen()->back());
    CHECK_EQ(log_compare_picking(), -1);
    CHECK(log_compare_panel_open());
    CHECK(screen()->back());
    CHECK(!log_compare_panel_open());
    CHECK_EQ(log_viewer_view(), LOG_VIEW_PLOT);
    CHECK(screen()->back());
    CHECK_EQ(log_viewer_view(), LOG_VIEW_BROWSE);
    /* A press beside the list closes it and presses no row beneath. */
    open_name("LIMIT001.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    send(TOUCH_EVENT_DOWN, 60, LV_CMP_ROW_CY(2));
    CHECK_EQ(log_compare_picking(), -1);
    send(TOUCH_EVENT_UP, 60, LV_CMP_ROW_CY(2));
    CHECK_EQ(log_compare_picking(), -1);
    CHECK(log_compare_panel_open());
    /* NONE empties a slot. */
    REQUIRE(choose(1, "LIMIT002.CSV"));
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    tap_pick(0);
    CHECK_STR_EQ(log_compare_name(1), "");
}

/* One finger on the plot puts the cursor on the reference's nearest row;
 * each file's value at the cursor is its row's at the nearest pulse. */
TEST_CASE(the_cursor_reads_each_file_at_its_x)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    tap(log_compare_x_px(1300.0f), LV_PV_CY);
    draw();
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK(fabsf(d->value[0][log_viewer_cursor()] - 1300.0f) < 0.5f);
    /* LIMIT001 row 11 at 1300us, LIMIT002 row 11 as well. */
    CHECK(fabsf(log_compare_value_at_cursor(0) - 0.0511f) < 1e-4f);
    CHECK(fabsf(log_compare_value_at_cursor(1) - 0.1511f) < 1e-4f);
    /* A second finger does not move it. */
    send_id(TOUCH_EVENT_DOWN, 1, log_compare_x_px(1300.0f), LV_PV_CY);
    send_id(TOUCH_EVENT_DOWN, 2, log_compare_x_px(1700.0f), LV_PV_CY);
    send_id(TOUCH_EVENT_UP, 2, log_compare_x_px(1700.0f), LV_PV_CY);
    send_id(TOUCH_EVENT_UP, 1, log_compare_x_px(1300.0f), LV_PV_CY);
    CHECK(fabsf(d->value[0][log_viewer_cursor()] - 1300.0f) < 0.5f);
    /* < steps to the next row the reference draws. */
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    CHECK(fabsf(d->value[0][log_viewer_cursor()] - 1320.0f) < 0.5f);
}

/* RUDDER AUTO: up to 3 files, its tabs in the fourth chip's place; the
 * comparison stays across SEARCH and STEPS, each file loaded again with
 * the picture's columns. */
TEST_CASE(rudder_autos_other_picture_keeps_the_comparison)
{
    start("RUDDR012.CSV");
    REQUIRE(choose(1, "RUDDR013.CSV"));
    /* Row 4 takes no tap: the tabs stand where its chip would. */
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(3));
    CHECK_EQ(log_compare_picking(), -1);
    done();
    CHECK_EQ(log_compare_files(), 2);
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "current");
    tap(LV_GR_TAB_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK_EQ(log_viewer_preset(), LOG_PRESET_RUDDR_STEPS);
    CHECK_EQ(log_compare_files(), 2);
    CHECK_STR_EQ(d->field[log_compare_quantity()].name, "measured");
    CHECK(plot_count(ui_theme_color(UI_C_FILE_2)) > 0);
}

/* A press held on a chip while another finger turns RUDDER AUTO's tab:
 * the picture is loaded again, the press ends with it, and its release
 * switches nothing. */
TEST_CASE(a_press_held_across_a_tab_change_is_cancelled)
{
    start("RUDDR012.CSV");
    REQUIRE(choose(1, "RUDDR013.CSV"));
    done();
    send_id(TOUCH_EVENT_DOWN, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_GR_TAB_CX(1), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_GR_TAB_CX(1), LV_GR_CHIP_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_RUDDR_STEPS);
    send_id(TOUCH_EVENT_UP, 1, LV_GR_CHIP_CX(1), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    /* A finger on the plot across the change moves no cursor after it. */
    send_id(TOUCH_EVENT_DOWN, 1, PLOT_X0 + 2, LV_PV_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_GR_TAB_CX(0), LV_GR_CHIP_CY);
    send_id(TOUCH_EVENT_UP, 2, LV_GR_TAB_CX(0), LV_GR_CHIP_CY);
    REQUIRE(log_viewer_preset() == LOG_PRESET_RUDDR_SEARCH);
    const int after_tab = log_viewer_cursor();
    send_id(TOUCH_EVENT_MOVE, 1, PLOT_X1 - 2, LV_PV_CY);
    CHECK_EQ(log_viewer_cursor(), after_tab);
    send_id(TOUCH_EVENT_UP, 1, PLOT_X1 - 2, LV_PV_CY);
}

/* Opening another file ends the comparison. */
TEST_CASE(another_file_ends_the_comparison)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    REQUIRE(log_compare_files() == 2);
    REQUIRE(log_viewer_show(LOG_TAB_USER, "LIMIT003.CSV", g_mounts)
            == LOG_SHOW_OPEN);
    CHECK_EQ(log_compare_files(), 0);
    CHECK_STR_EQ(log_compare_name(1), "");
}

/* A steady frame draws nothing; a cursor step repaints the whole view. */
TEST_CASE(a_steady_frame_draws_nothing)
{
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    REQUIRE(choose(2, "LIMIT003.CSV"));
    REQUIRE(choose(3, "LIMIT004.CSV"));
    done();
    screen()->render(&s_c, 0);
    screen()->render(&s_c, 1);
    const unsigned long before = gfx_work();
    screen()->render(&s_c, 0);
    screen()->render(&s_c, 1);
    CHECK_EQ(gfx_work() - before, 0ul);
    tap(LV_PV_PREV_CX, LV_FOOT_CY);
    const unsigned long moved = gfx_work();
    screen()->render(&s_c, 0);
    const unsigned long whole = gfx_work() - moved;
    CHECK(whole > (unsigned long)(W * (H - 60)));
    CHECK(whole < 3ul * (unsigned long)W * (unsigned long)H);
}

/* German: the summary and the refusal. */
TEST_CASE(the_comparison_speaks_german)
{
    char got[160];
    start("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    ui_text_set_language(UI_LANG_DE);
    log_viewer_summary(got, sizeof(got));
    CHECK_STR_EQ(got, "LIMIT001.CSV   2 DATEIEN   LIMIT RUN");
    draw();
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(each_file_has_its_colour_and_pattern);
    RUN(one_file_is_the_graph_as_it_was);
    RUN(two_three_and_four_files_share_one_scale);
    RUN(a_chip_switches_its_file_off_and_on);
    RUN(a_line_is_drawn_in_its_pattern);
    RUN(quantity_steps_through_the_columns);
    RUN(the_matched_range_is_what_every_file_covers);
    RUN(files_with_and_without_the_info_cell);
    RUN(time_files_align_at_their_first_rows);
    RUN(a_time_file_without_a_time_column_runs_over_its_rows);
    RUN(a_step_of_the_threshold_does_not_break_a_line);
    RUN(a_file_in_other_units_is_refused);
    RUN(a_steep_step_is_drawn_as_a_line);
    RUN(the_49th_file_is_on_the_lists_second_page);
    RUN(a_file_of_another_kind_is_refused);
    RUN(the_fourth_files_allocation_is_refused);
    RUN(a_compared_file_deleted_while_shown);
    RUN(deleting_a_compared_file_empties_its_slot);
    RUN(the_home_tag_closes_the_list_then_the_panel);
    RUN(the_cursor_reads_each_file_at_its_x);
    RUN(rudder_autos_other_picture_keeps_the_comparison);
    RUN(a_press_held_across_a_tab_change_is_cancelled);
    RUN(another_file_ends_the_comparison);
    RUN(a_steady_frame_draws_nothing);
    RUN(the_comparison_speaks_german);
    return test_summary("logview_compare");
}
