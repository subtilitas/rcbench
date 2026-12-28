/**
 * @file
 * @brief SERVO NODE's screen guide (help_srvn.c): two pages on each tab and
 *        on the channel view, a third on TEST after a run; every page fits
 *        in both languages and themes, SAFE and ARMED, and no dock covers a
 *        control that stops something.
 *
 * Cases:
 * - every_page_of_servo_node_fits
 * - a_live_rail_leaves_the_page_that_shows_rail_off
 * - an_armed_node_leaves_no_page
 * - an_open_list_and_the_question_leave_no_page
 * - power_has_pages_only_with_every_port_off
 * - test_marks_its_files_after_a_run
 * - a_tap_that_closes_the_guide_sends_no_off
 * - an_off_of_a_live_output_still_acts_on_the_press
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "link_pages_power.h"
#include "render_srvn.h"
#include "srvn_screen.h"

#include "help_check.h"
#include "ui_help.h"

/** @brief render_srvn.c's clock, ms. */
#define NOW 600000u

/** @brief The view pose() puts up. */
static const char *s_view;

/** @brief SERVO NODE on top with render_srvn.c's view s_view. */
static void pose(void)
{
    fresh();
    to_overview();
    settings_set_store(NULL);
    settings_init();
    ui_router_goto(SCREEN_SERVO_NODE);
    render_srvn_pose(s_view);
}

/** @brief The pages of view @p name, each checked in every state.
 *  @param name The view.  @return Their count. */
static int pages_of(const char *name)
{
    s_view = name;
    pose();
    return check_every_state(srvn_screen(), pose, name);
}

/** @brief Whether page @p n marks an item with @p text.
 *  @param n The page.  @param text The text.  @return True when it does. */
static bool page_marks(int n, ui_text_id_t text)
{
    ui_help_page_t p;
    if (!ui_help_page(srvn_screen(), false, n, &p)) {
        return false;
    }
    for (int i = 0; i < p.count; ++i) {
        if (p.item[i].text == text) {
            return true;
        }
    }
    return false;
}

/** @brief The view as posed, to change and set again.  @return It. */
static srv_view_t posed(void)
{
    srv_view_t v;
    memcpy(&v, srvn_screen_view(), sizeof(v));
    return v;
}

TEST_CASE(every_page_of_servo_node_fits)
{
    static const char *const k_two[] = {
        "snode-off", "snode-pass-off", "snode-power-off", "snode-graph-off",
        "snode-log-ended-off", "snode-test", "snode-bus-off", "snode-channel-off",
    };
    for (size_t i = 0; i < sizeof(k_two) / sizeof(k_two[0]); ++i) {
        CHECK_EQ(pages_of(k_two[i]), 2);
    }
    CHECK_EQ(pages_of("snode-test-done"), 3);
    CHECK_EQ(pages_of("snode-test-steps"), 3);
}

/* The rail on, no port: RAIL OFF stays in view of the dock on the right. */
TEST_CASE(a_live_rail_leaves_the_page_that_shows_rail_off)
{
    CHECK_EQ(pages_of("snode-bus"), 1);
    CHECK_EQ(pages_of("snode-log-ended"), 1);
    CHECK(page_marks(0, TX_HG_SN_LOG_RUN));
}

TEST_CASE(an_armed_node_leaves_no_page)
{
    static const char *const k_armed[] = { "snode", "snode-pass", "snode-graph",
                                           "snode-log", "snode-channel",
                                           "snode-test-run" };
    for (size_t i = 0; i < sizeof(k_armed) / sizeof(k_armed[0]); ++i) {
        CHECK_EQ(pages_of(k_armed[i]), 0);
    }
}

TEST_CASE(an_open_list_and_the_question_leave_no_page)
{
    CHECK_EQ(pages_of("snode-source"), 0);
    CHECK_EQ(pages_of("snode-test-list"), 0);
    CHECK_EQ(pages_of("snode-bus-ask"), 0);
    ui_help_page_t p;
    CHECK(!srvn_screen()->help_page(0, &p));
}

/* ALL PORTS OFF reaches under either dock: with the rail, a port or a
 * request on its way it stops something, and POWER has no page. */
TEST_CASE(power_has_pages_only_with_every_port_off)
{
    CHECK_EQ(pages_of("snode-power"), 0);
    s_view = "snode-power-off";
    pose();
    CHECK_EQ(srvn_screen()->help_count(), 2);
    CHECK(page_marks(1, TX_HG_SN_ALL_OFF));
    srv_view_t v = posed();
    v.f.port_on = 0x0001u;
    srvn_screen_set_view(&v, NOW);
    CHECK_EQ(srvn_screen()->help_count(), 0);
    pose();
    v = posed();
    v.f.flags |= RCNODE_SF_RAIL;
    v.pw.state = LINK_PW_STATE_RUN;
    srvn_screen_set_view(&v, NOW);
    CHECK_EQ(srvn_screen()->help_count(), 0);
}

TEST_CASE(test_marks_its_files_after_a_run)
{
    s_view = "snode-test";
    pose();
    CHECK(page_marks(0, TX_HG_SN_T_START));
    CHECK(!page_marks(2, TX_HG_SN_T_REPORT));
    s_view = "snode-test-done";
    pose();
    CHECK(page_marks(2, TX_HG_SN_T_REPORT));
    CHECK(page_marks(1, TX_HG_SN_T_VERDICT));
}

/** @brief Opens the guide by a tap on "?". */
static void open_guide(void)
{
    const gfx_rect_t q = ui_band_guide_rect();
    tap(q.x + q.w / 2, q.y + q.h / 2);
    CHECK(ui_router_guide_open());
}

/** @brief Whether SERVO NODE hands out a request; takes them all.
 *  @return True when there was one. */
static bool asked(void)
{
    srvn_req_t r;
    bool any = false;
    while (srvn_screen_take(&r)) {
        any = true;
    }
    return any;
}

/* POWER with every output off: ALL PORTS OFF lies half under the dock.  A
 * tap on the dock's text over it is the dock's; one on the half in view
 * closes the guide.  Neither sends an OFF; the next tap there does. */
TEST_CASE(a_tap_that_closes_the_guide_sends_no_off)
{
    s_view = "snode-power-off";
    pose();
    (void)asked();
    const gfx_rect_t r = srvn_part_rect(SRVN_P_ALL_OFF, 0);
    const gfx_rect_t live = ui_help_live_rect(UI_HELP_DOCK_RIGHT);
    const int y = UI_BAND_H + r.y + r.h / 2;
    const int shown = r.x + 6;
    const int under = r.x + r.w - 6;
    CHECK(shown < live.x + live.w && under > live.x + live.w + 8);
    open_guide();
    tap(under, y);
    CHECK(ui_router_guide_open());
    CHECK(!asked());
    tap(shown, y);
    CHECK(!ui_router_guide_open());
    CHECK(!asked());
    tap(shown, y);
    CHECK(asked());
}

/* With an output on, or an ON on its way, the press is the screen's under
 * the alert band as before, and so are RAIL OFF's and STOP LOG's. */
TEST_CASE(an_off_of_a_live_output_still_acts_on_the_press)
{
    s_view = "snode-power-off";
    const gfx_rect_t all = srvn_part_rect(SRVN_P_ALL_OFF, 0);
    pose();
    CHECK(!srvn_screen()->safe_at(all.x + 6, all.y + 6));
    srv_view_t v = posed();
    v.f.port_on = 0x0100u;
    srvn_screen_set_view(&v, NOW);
    CHECK(srvn_screen()->safe_at(all.x + 6, all.y + 6));
    pose();
    v = posed();
    v.on_open = true;
    srvn_screen_set_view(&v, NOW);
    CHECK(srvn_screen()->safe_at(all.x + 6, all.y + 6));
    CHECK_EQ(srvn_screen()->help_count(), 0);
    pose();
    v = posed();
    v.f.flags |= RCNODE_SF_RAIL;
    v.pw.state = LINK_PW_STATE_RUN;
    srvn_screen_set_view(&v, NOW);
    CHECK(srvn_screen()->safe_at(all.x + 6, all.y + 6));
    /* RAIL OFF through the guide of another tab: one press does both. */
    s_view = "snode-bus";
    pose();
    (void)asked();
    const gfx_rect_t rail = srvn_part_rect(SRVN_P_RAIL, 0);
    open_guide();
    touch(rail.x + rail.w / 2, UI_BAND_H + rail.y + rail.h / 2,
          TOUCH_EVENT_DOWN, 1);
    CHECK(!ui_router_guide_open());
    CHECK(asked());
    touch(rail.x + rail.w / 2, UI_BAND_H + rail.y + rail.h / 2,
          TOUCH_EVENT_UP, 1);
}

int main(void)
{
    RUN(every_page_of_servo_node_fits);
    RUN(a_live_rail_leaves_the_page_that_shows_rail_off);
    RUN(an_armed_node_leaves_no_page);
    RUN(an_open_list_and_the_question_leave_no_page);
    RUN(power_has_pages_only_with_every_port_off);
    RUN(test_marks_its_files_after_a_run);
    RUN(a_tap_that_closes_the_guide_sends_no_off);
    RUN(an_off_of_a_live_output_still_acts_on_the_press);
    return test_summary("help_srvn");
}
