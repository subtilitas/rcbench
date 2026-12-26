/**
 * @file test_logview_compare_refuse.c
 * @brief LOGS' comparison at its edges (log_compare.h): the refusals of a
 *        file of more than 2,048 rows, of a file gone from the card and of
 *        a file with no rows, in English and German; a compared file
 *        without a column of the reference, drawn without a line and with
 *        no value at the cursor; another angle source marked, the angle
 *        node's among them; the `info`
 *        cell's date; the list with no other file of the kind; MORE >
 *        COMPARE's touches: a
 *        drag over the plot, a tap on an empty slot, a press that is no
 *        tap, a second finger on the list and on the panel; the reference
 *        deleted; the public reads outside their range.
 *
 * The failures under test: a refusal that loads the file or names the
 * wrong reason; a missing column drawn as zeros; a second finger that
 * picks a row or opens a list; a comparison that outlives its deleted
 * reference.
 *
 * SPDX-License-Identifier: MIT
 */

#include "logview_cmp_rig.h"

/** @brief A LIMIT RUN of LOG_MARKS_ROWS + 1 rows: one past the XY graph. */
static char g_past[192 * 1024];
/** @brief A LIMIT RUN with `date` and `angle` in its `info` cell. */
static char g_dated[8192];
/** @brief A SUPPLY run without the `current` column. */
static char g_nocur[8192];
/** @brief A LIMIT RUN of its header only. */
static const char k_empty[] =
    "row;search;side;pulse (us);current (A);voltage (V);angle (deg);state;"
    "free (A);threshold (A);end point (us);info\n";

/** @brief The rig's card and this file's: the long run, the dated one, the
 *         run without rows, the SUPPLY run without `current`. */
static void make_edges(void)
{
    make_card();
    size_t at = (size_t)snprintf(g_past, sizeof(g_past), "%s", k_limit_head);
    for (int i = 0; i <= LOG_MARKS_ROWS && at < sizeof(g_past); ++i) {
        const int us = 1500 - (i % 500);
        at += (size_t)snprintf(g_past + at, sizeof(g_past) - at,
                               "%d;1;LOW;%d;0.0500;5.00;%.2f;FREE;0.050;"
                               "0.200;;\n", i + 1, us, (us - 1500) * 0.04);
    }
    card_add("LIMIT040.CSV", g_past);
    limit(g_dated, sizeof(g_dated), 1000, 2000, 0.080,
          "date=2026-11-24T10:31&angle=IMU X+");
    card_add("LIMIT041.CSV", g_dated);
    card_add("LIMIT042.CSV", k_empty);
    at = (size_t)snprintf(g_nocur, sizeof(g_nocur), "%s",
                          "time (s);set (V);voltage (V);limit (A);"
                          "power (W);mode;charge (mAh);energy (Wh);"
                          "source\n");
    for (int i = 0; i < 40; ++i) {
        at += (size_t)snprintf(g_nocur + at, sizeof(g_nocur) - at,
                               "%.2f;7.40;7.40;2.00;1.0;CV;0.0;0.000;"
                               "measured\n", 0.05 * i);
    }
    card_add("SUPPL043.CSV", g_nocur);
}

/** @brief The edge card, @p name opened on its graph, the panel open. */
static void start_edges(const char *name)
{
    make_edges();
    open_name(name);
    open_panel();
}

/** @brief Row @p f's list open, @p name tapped; @return its slot's name. */
static const char *try_choose(int f, const char *name)
{
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(f));
    draw();
    const int r = pick_index(name);
    if (r >= 0) {
        tap_pick(r);
    }
    return log_compare_name(f);
}

/* ------------------------------------------------------------- the cases */

/* A file of 2,049 rows: past the XY graph, refused with its name, in the
 * language showing; the slot stays empty. */
TEST_CASE(a_file_past_2048_rows_is_refused)
{
    char msg[96];
    start_edges("LIMIT001.CSV");
    CHECK_STR_EQ(try_choose(1, "LIMIT040.CSV"), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT040.CSV has more than 2048 rows.");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT040.CSV hat mehr als 2048 Zeilen.");
    draw();
    ui_text_set_language(UI_LANG_EN);
    done();
    /* No other file: no comparison shows. */
    CHECK_EQ(log_compare_files(), 0);
}

/* A file listed, then gone from the card before its tap: cannot be opened.
 * A file of its header only reads no rows: the same refusal. */
TEST_CASE(a_file_gone_or_without_rows_cannot_be_opened)
{
    char msg[96];
    start_edges("LIMIT001.CSV");
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    const int r = pick_index("LIMIT002.CSV");
    REQUIRE(r >= 0);
    card_find("LIMIT002.CSV")->gone = true;
    tap_pick(r);
    CHECK_STR_EQ(log_compare_name(1), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "Cannot open LIMIT002.CSV. Insert the card again.");
    CHECK_STR_EQ(try_choose(2, "LIMIT042.CSV"), "");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "Cannot open LIMIT042.CSV. Insert the card again.");
    ui_text_set_language(UI_LANG_DE);
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)),
                 "LIMIT042.CSV öffnet nicht. Lege die Karte neu ein.");
    ui_text_set_language(UI_LANG_EN);
    /* A file that loads clears the message. */
    CHECK_STR_EQ(try_choose(2, "LIMIT003.CSV"), "LIMIT003.CSV");
    CHECK_STR_EQ(log_compare_message(msg, sizeof(msg)), "");
}

/* A compared SUPPLY run without `current`: its line is not drawn where the
 * quantity is current, and it has no value at the cursor (its chip reads
 * "--"). */
TEST_CASE(a_compared_file_without_a_column_draws_no_line)
{
    char got[160];
    start_edges("SUPPL010.CSV");
    REQUIRE(choose(1, "SUPPL043.CSV"));
    done();
    REQUIRE(log_compare_files() == 2);
    const log_data_t *d = log_viewer_data();
    REQUIRE(d != NULL);
    REQUIRE(strcmp(d->field[log_compare_quantity()].name, "current") == 0);
    CHECK(isnan(log_compare_value_at_cursor(1)));
    CHECK(isfinite(log_compare_value_at_cursor(0)));
    CHECK_EQ(plot_count(log_compare_color(1)), 0);
    CHECK(plot_count(log_compare_color(0)) > 0);
    REQUIRE(log_compare_cursor_line(got, sizeof(got)));
    CHECK(strstr(got, "time ") == got);
}

/* Another angle source is marked; the `info` cell's date is the slot's,
 * its T a space. */
TEST_CASE(another_angle_source_is_marked)
{
    make_edges();
    /* The reference with an angle source of its own. */
    limit(g_c, sizeof(g_c), 1200, 2000, 0.250, "angle=AS5600");
    open_name("LIMIT003.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT041.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x02u);
    draw();
    done();
    CHECK_EQ(log_compare_files(), 2);
}

/* The angle node is an angle source of its own: NODE X+ against IMU X+ is
 * marked; NODE X+ against NODE X+ is not; the axis of the node counts. */
TEST_CASE(the_angle_node_is_another_angle_source)
{
    static char node_x[8192];
    static char node_y[8192];
    make_edges();
    limit(node_x, sizeof(node_x), 1000, 2000, 0.080,
          "date=2026-12-07T09:00&angle=NODE X+");
    card_add("LIMIT044.CSV", node_x);
    limit(node_y, sizeof(node_y), 1000, 2000, 0.080,
          "date=2026-12-07T09:05&angle=NODE Y+");
    card_add("LIMIT045.CSV", node_y);
    limit(g_c, sizeof(g_c), 1200, 2000, 0.250, "angle=NODE X+");
    open_name("LIMIT003.CSV");
    open_panel();
    REQUIRE(choose(1, "LIMIT041.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x02u);
    REQUIRE(choose(1, "LIMIT044.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x00u);
    REQUIRE(choose(1, "LIMIT045.CSV"));
    CHECK_EQ(log_compare_differ(1), 0x02u);
    draw();
    done();
}

/* The only file of its kind: the list holds NONE and the line that says
 * there is no other file. */
TEST_CASE(the_list_with_no_other_file_says_so)
{
    make_edges();
    card_find("RUDDR013.CSV")->gone = true;
    open_name("RUDDR012.CSV");
    open_panel();
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    CHECK_EQ(log_compare_pick_count(), 1);
    CHECK_STR_EQ(log_compare_pick_name(0), "NONE");
    CHECK_STR_EQ(log_compare_pick_name(1), "");
    CHECK_STR_EQ(log_compare_pick_name(-1), "");
    int dim = 0;
    for (int y = LV_CMP_PICK_CY(1) - 20; y < LV_CMP_PICK_CY(1) + 20; ++y) {
        for (int x = 0; x < W; ++x) {
            dim += px(x, y) == UI_TEXT_DIM;
        }
    }
    CHECK(dim > 50);
}

/* MORE > COMPARE's list: a second finger while a row is held picks
 * nothing; a press held on a row is drawn pressed. */
TEST_CASE(a_second_finger_on_the_list_picks_nothing)
{
    start_edges("LIMIT001.CSV");
    tap(LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    draw();
    REQUIRE(log_compare_picking() == 1);
    /* Newest first: NONE, LIMIT042, LIMIT041. */
    const int r = pick_index("LIMIT041.CSV");
    REQUIRE(r >= 0 && r < 7);
    send_id(TOUCH_EVENT_DOWN, 1, LV_CMP_PICK_CX, LV_CMP_PICK_CY(r));
    draw();
    send_id(TOUCH_EVENT_DOWN, 2, LV_CMP_PICK_CX, LV_CMP_PICK_CY(0));
    send_id(TOUCH_EVENT_UP, 2, LV_CMP_PICK_CX, LV_CMP_PICK_CY(0));
    CHECK_EQ(log_compare_picking(), 1);
    send_id(TOUCH_EVENT_UP, 1, LV_CMP_PICK_CX, LV_CMP_PICK_CY(r));
    draw();
    CHECK_EQ(log_compare_picking(), -1);
    CHECK_STR_EQ(log_compare_name(1), "LIMIT041.CSV");
}

/* The panel: a second finger while DONE is held opens no list; a press on
 * a row that ends without a tap (TOUCH_FLAG_NO_TAP) opens none either. */
TEST_CASE(the_panel_takes_one_tap_at_a_time)
{
    start_edges("LIMIT001.CSV");
    send_id(TOUCH_EVENT_DOWN, 1, LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    send_id(TOUCH_EVENT_DOWN, 2, LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    send_id(TOUCH_EVENT_UP, 2, LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    CHECK_EQ(log_compare_picking(), -1);
    send_id(TOUCH_EVENT_UP, 1, LV_CMP_DONE_CX, LV_CMP_DONE_CY);
    CHECK(!log_compare_panel_open());
    open_panel();
    REQUIRE(log_compare_panel_open());
    send(TOUCH_EVENT_DOWN, LV_CMP_ROW_CX, LV_CMP_ROW_CY(1));
    touch_event_t up = {
        .type = TOUCH_EVENT_UP,
        .point = { .id = 1, .x = LV_CMP_ROW_CX,
                   .y = (int16_t)LV_CMP_ROW_CY(1) },
        .flags = TOUCH_FLAG_NO_TAP,
    };
    screen()->event(&up);
    CHECK_EQ(log_compare_picking(), -1);
    CHECK(log_compare_panel_open());
}

/* Over the comparison: a finger dragged over the plot carries the cursor;
 * a tap on an empty slot's place takes the press and switches nothing. */
TEST_CASE(a_drag_over_the_plot_moves_the_cursor)
{
    start_edges("LIMIT001.CSV");
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    const int y = (LV_PV_TOP + LV_PV_BOTTOM) / 2;
    send(TOUCH_EVENT_DOWN, LV_PV_X0 + 40, y);
    const int was = log_viewer_cursor();
    send(TOUCH_EVENT_MOVE, LV_PV_X0 + LV_PV_COLS - 40, y);
    CHECK(log_viewer_cursor() != was);
    send(TOUCH_EVENT_UP, LV_PV_X0 + LV_PV_COLS - 40, y);
    draw();
    /* Slot 3 holds no file: its place takes the tap and changes nothing. */
    tap(LV_GR_CHIP_CX(2), LV_GR_CHIP_CY);
    draw();
    CHECK(!log_compare_off(1));
    CHECK_EQ(log_compare_files(), 2);
}

/* The reference deleted on LOGS' list ends the comparison: its slots are
 * emptied. */
TEST_CASE(deleting_the_reference_ends_the_comparison)
{
    g_n = 0;
    limit(g_a, sizeof(g_a), 1000, 2000, 0.050, "");
    limit(g_b, sizeof(g_b), 1100, 1900, 0.150, "");
    card_add("LIMIT001.CSV", g_a);
    card_add("LIMIT002.CSV", g_b);
    fresh();
    log_viewer_set_io(&k_cmp_io);
    log_viewer_set_tab(LOG_TAB_USER);
    /* Newest first: LIMIT002, LIMIT001. */
    tap(LV_ROW_CX, LV_ROW_CY(1));
    tap(LV_ROW_CX, LV_ROW_CY(1));
    REQUIRE(log_graph_shown());
    REQUIRE(strcmp(log_viewer_open_name(), "LIMIT001.CSV") == 0);
    open_panel();
    REQUIRE(choose(1, "LIMIT002.CSV"));
    done();
    tap(LV_PV_BACK_CX, LV_FOOT_CY);
    REQUIRE(log_viewer_view() == LOG_VIEW_BROWSE);
    /* LIMIT002 chosen, then LIMIT001, then DELETE and the question's. */
    tap(LV_ROW_CX, LV_ROW_CY(0));
    tap(LV_ROW_CX, LV_ROW_CY(1));
    tap(LV_DELETE_CX, LV_BR_FOOT_CY);
    tap(LV_DQ_DELETE_CX, LV_DQ_CY);
    CHECK(card_find("LIMIT001.CSV") == NULL);
    CHECK_STR_EQ(log_compare_name(0), "");
    CHECK_STR_EQ(log_compare_name(1), "");
}

/* The public reads outside their range: no file, no row, no buffer. */
TEST_CASE(the_reads_outside_their_range)
{
    char msg[8];
    start_edges("SUPPL010.CSV");
    REQUIRE(choose(1, "SUPPL011.CSV"));
    done();
    /* A time graph: every row is in trace 0. */
    CHECK_EQ(log_compare_row_bits(1, 0), 0u);
    CHECK_EQ(log_compare_row_bits(1, -1), 0u);
    CHECK_EQ(log_compare_row_bits(1, 100000), 0u);
    CHECK_EQ(log_compare_row_bits(3, 0), 0u);
    CHECK(isnan(log_compare_value_at_cursor(3)));
    CHECK(isnan(log_compare_value_at_cursor(-1)));
    CHECK_STR_EQ(log_compare_message(NULL, 0), "");
    CHECK_STR_EQ(log_compare_message(msg, 0), "");
    CHECK(!log_compare_cursor_line(NULL, 0));
}

int main(void)
{
    RUN(a_file_past_2048_rows_is_refused);
    RUN(a_file_gone_or_without_rows_cannot_be_opened);
    RUN(a_compared_file_without_a_column_draws_no_line);
    RUN(another_angle_source_is_marked);
    RUN(the_angle_node_is_another_angle_source);
    RUN(the_list_with_no_other_file_says_so);
    RUN(a_second_finger_on_the_list_picks_nothing);
    RUN(the_panel_takes_one_tap_at_a_time);
    RUN(a_drag_over_the_plot_moves_the_cursor);
    RUN(deleting_the_reference_ends_the_comparison);
    RUN(the_reads_outside_their_range);
    return test_summary("logview_compare_refuse");
}
