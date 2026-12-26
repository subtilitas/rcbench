/**
 * @file test_help_receiver.c
 * @brief RECEIVER's screen guide (help_receiver.c): two pages on each pane;
 *        every page fits in both languages and themes, SAFE and ARMED, on
 *        the rbmod carrier and on a board without PROG 5V; no page whose
 *        dock covers DISARM or an OFF; none over an open list.
 *
 * Cases:
 * - every_page_of_receiver_fits
 * - a_supply_that_is_on_leaves_the_page_that_shows_its_off
 * - pass_through_leaves_the_page_that_shows_its_off
 * - an_armed_bench_leaves_no_page
 * - an_open_list_leaves_no_page
 * - mapping_marks_an_output_or_open_outputs
 *
 * SPDX-License-Identifier: MIT
 */
#include "analyser_supply_rig.h"

#include "help_check.h"
#include "ui_help.h"

/** @brief The pane pose() opens. */
static int s_pane;
/** @brief pose()'s board is the rbmod carrier. */
static bool s_carrier;

/** @brief A tap at the middle of @p r.  @param r A rect of the body. */
static void tap_mid(gfx_rect_t r)
{
    at_mid(TOUCH_EVENT_DOWN, r, 1u);
    at_mid(TOUCH_EVENT_UP, r, 1u);
    frames(2u);
}

/** @brief The tab of pane @p i.  @param i The pane.  @return Its rect. */
static gfx_rect_t tab(int i)
{
    return gfx_rect_make(UI_MARGIN + 3 + i * 102, 8, 98, 48);
}

/** @brief RECEIVER on s_pane, SAFE, nothing on. */
static void pose(void)
{
    start(s_carrier);
    tap_mid(tab(s_pane));
}

/** @brief The same with the pass-through on and 4 outputs mapped. */
static void pose_pass(void)
{
    start(s_carrier);
    pass_on();
    tap_mid(tab(s_pane));
}

/** @brief The same with the servo supply on. */
static void pose_supply(void)
{
    pose();
    supply_on();
}

/** @brief Whether page @p n marks an item with @p text.
 *  @param n The page.  @param text The text.  @return True when it does. */
static bool page_marks(int n, ui_text_id_t text)
{
    ui_help_page_t p;
    if (!ui_help_page(analyser_screen(), false, n, &p)) {
        return false;
    }
    for (int i = 0; i < p.count; ++i) {
        if (p.item[i].text == text) {
            return true;
        }
    }
    return false;
}

TEST_CASE(every_page_of_receiver_fits)
{
    for (int carrier = 0; carrier < 2; ++carrier) {
        s_carrier = carrier != 0;
        for (s_pane = 0; s_pane < ANALYSER_PANE_COUNT; ++s_pane) {
            CHECK_EQ(check_every_state(analyser_screen(), pose, "receiver"), 2);
        }
        CHECK_EQ(page_marks(0, TX_HG_RX_P5), s_carrier);
    }
}

TEST_CASE(a_supply_that_is_on_leaves_the_page_that_shows_its_off)
{
    s_carrier = true;
    s_pane = ANALYSER_PANE_CHANNELS;
    CHECK_EQ(check_every_state(analyser_screen(), pose_supply, "supply on"), 1);
    CHECK(page_marks(0, TX_HG_RX_SUPPLY));
    pose();
    prog5v_box_publish((uint8_t)PROG_SUPPLY_ON, 21u, (uint8_t)PROG5V_HELD_NONE);
    CHECK_EQ(ui_help_count(analyser_screen(), false), 1);
    CHECK(page_marks(0, TX_HG_RX_P5));
}

TEST_CASE(pass_through_leaves_the_page_that_shows_its_off)
{
    s_carrier = true;
    for (s_pane = 0; s_pane < ANALYSER_PANE_COUNT; ++s_pane) {
        CHECK_EQ(check_every_state(analyser_screen(), pose_pass, "pass"), 1);
        CHECK(page_marks(0, TX_HG_RX_ARM));
        CHECK(page_marks(0, TX_HG_RX_PASS));
        CHECK(!page_marks(0, TX_HG_RX_PORT));
    }
}

TEST_CASE(an_armed_bench_leaves_no_page)
{
    s_carrier = true;
    s_pane = ANALYSER_PANE_CHANNELS;
    pose_pass();
    arm();
    frames(2u);
    CHECK_EQ(ui_help_count(analyser_screen(), true), 0);
    CHECK_EQ(ui_help_count(analyser_screen(), false), 0);
}

TEST_CASE(an_open_list_leaves_no_page)
{
    s_carrier = true;
    s_pane = ANALYSER_PANE_CHANNELS;
    pose();
    CHECK_EQ(ui_help_count(analyser_screen(), false), 2);
    tap_mid(gfx_rect_make(325, 8, 130, 48));    /* the bus face */
    CHECK_EQ(ui_help_count(analyser_screen(), false), 0);
    ui_help_page_t p;
    CHECK(!analyser_screen()->help_page(0, &p));
}

TEST_CASE(mapping_marks_an_output_or_open_outputs)
{
    s_carrier = true;
    s_pane = ANALYSER_PANE_MAP;
    pose();
    CHECK_EQ(page_marks(0, TX_HG_RX_OUTPUT), analyser_map_count() > 0u);
    CHECK_EQ(page_marks(0, TX_HG_RX_OPEN), analyser_map_open_rect().w > 0);
    s_pane = ANALYSER_PANE_RAW;
    pose();
    CHECK(page_marks(0, TX_HG_RX_FRAME));
    CHECK(page_marks(0, TX_HG_RX_COUNTS));
}

int main(void)
{
    RUN(every_page_of_receiver_fits);
    RUN(a_supply_that_is_on_leaves_the_page_that_shows_its_off);
    RUN(pass_through_leaves_the_page_that_shows_its_off);
    RUN(an_armed_bench_leaves_no_page);
    RUN(an_open_list_leaves_no_page);
    RUN(mapping_marks_an_output_or_open_outputs);
    return test_summary("help_receiver");
}
