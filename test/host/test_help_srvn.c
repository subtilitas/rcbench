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
 * - a_press_on_the_guides_text_is_none_on_the_off_under_it
 * - what_is_not_known_to_be_off_takes_the_guide_away
 * - a_queued_request_or_a_press_takes_the_guide_away
 * - an_off_is_the_screens_in_every_state
 *
 * SPDX-License-Identifier: MIT
 */
#include "nav_rig.h"

#include "link_pages_power.h"
#include "../../shared/ui/servo_node/srvn_int.h"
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

/** @brief Where ALL PORTS OFF is pressed: in view left of the dock on the
 *         right, and under it. */
typedef struct {
    int shown; /**< a column in view */
    int under; /**< one under the dock */
    int y;     /**< the row, in the panel */
} all_off_t;

/** @brief ALL PORTS OFF's two halves.  @return Them. */
static all_off_t all_off(void)
{
    const gfx_rect_t r = srvn_part_rect(SRVN_P_ALL_OFF, 0);
    const gfx_rect_t live = ui_help_live_rect(UI_HELP_DOCK_RIGHT);
    const all_off_t a = { r.x + 6, r.x + r.w - 6, UI_BAND_H + r.y + r.h / 2 };
    CHECK(a.shown < live.x + live.w && a.under > live.x + live.w + 8);
    return a;
}

/** @brief Whether the request handed out is the OFF of all nine ports. */
static bool all_ports_off(void)
{
    srvn_req_t r;
    const bool any = srvn_screen_take(&r);
    const bool off = any && r.kind == (uint8_t)SRVN_REQ_PORT && r.on == 0u
                     && r.a == RCNODE_SPT_PORTS;
    return !asked() && off;
}

/* POWER with every output known to be off: ALL PORTS OFF lies half under the
 * dock.  A press on the dock's text over it is the dock's and sends nothing;
 * one on the half in view closes the guide and sends the OFF on the press. */
TEST_CASE(a_press_on_the_guides_text_is_none_on_the_off_under_it)
{
    s_view = "snode-power-off";
    pose();
    (void)asked();
    const all_off_t a = all_off();
    open_guide();
    tap(a.under, a.y);
    CHECK(ui_router_guide_open());
    CHECK(!asked());
    touch(a.shown, a.y, TOUCH_EVENT_DOWN, 1);
    CHECK(!ui_router_guide_open());
    CHECK(all_ports_off());
    touch(a.shown, a.y, TOUCH_EVENT_UP, 1);
    CHECK(!asked());
    touch(a.under, a.y, TOUCH_EVENT_DOWN, 1);
    CHECK(all_ports_off());
    touch(a.under, a.y, TOUCH_EVENT_UP, 1);
}

/** @brief Every way in which the outputs are not known to be off. */
enum {
    NOT_FRESH = 0, NO_IOMCU, IOMCU_LOST, RAIL_ON, RAIL_BUSY, PW_STALE,
    STATE_NONE, STATE_START, STATE_RUN, STATE_FAULT, PORT_ON, PORT_WANTED,
    ON_OPEN, OFF_OPEN, OFF_LATE, NOT_COUNT
};

/** @brief One of them put on a view that is known to be off. */
static void unsettle(srv_view_t *v, int how)
{
    switch (how) {
    case NOT_FRESH:   v->fresh = false; break;
    case NO_IOMCU:    v->f.flags &= (uint16_t)~RCNODE_SF_IOMCU; break;
    case IOMCU_LOST:  v->f.flags |= RCNODE_SF_IOMCU_LOST; break;
    case RAIL_ON:     v->f.flags |= RCNODE_SF_RAIL; break;
    case RAIL_BUSY:   v->f.flags |= RCNODE_SF_RAIL_BUSY; break;
    case PW_STALE:    v->pw_fresh = false; break;
    case STATE_NONE:  v->pw.state = RCNODE_SPS_NONE; break;
    case STATE_START: v->pw.state = LINK_PW_STATE_OFF + 1u; break;
    case STATE_RUN:   v->pw.state = LINK_PW_STATE_RUN; break;
    case STATE_FAULT: v->pw.state = LINK_PW_STATE_FAULT; break;
    case PORT_ON:     v->f.port_on = 0x0100u; break;
    case PORT_WANTED: v->pw.want = 0x0001u; break;
    case ON_OPEN:     v->on_open = true; break;
    case OFF_OPEN:    v->off_open = true; break;
    default:          v->off_late = 0x0002u; break;
    }
}

/* What is not known to be off counts as on: POWER has no page, an open guide
 * goes, and a press on either half is the screen's, under an alert as well. */
TEST_CASE(what_is_not_known_to_be_off_takes_the_guide_away)
{
    s_view = "snode-power-off";
    const all_off_t a = all_off();
    for (int how = 0; how < NOT_COUNT; ++how) {
        for (int half = 0; half < 2; ++half) {
            pose();
            (void)asked();
            open_guide();
            srv_view_t v = posed();
            unsettle(&v, how);
            srvn_screen_set_view(&v, NOW);
            if (srvn_screen()->help_count() != 0) {
                T_FAIL("state %d keeps the guide", how);
            }
            const int x = half != 0 ? a.under : a.shown;
            touch(x, a.y, TOUCH_EVENT_DOWN, 1);
            CHECK(!ui_router_guide_open());
            /* Without a node on the line the button stops nothing. */
            if (all_ports_off() != (how != NOT_FRESH)) {
                T_FAIL("state %d, half %d: the press sent the wrong thing",
                       how, half);
            }
            touch(x, a.y, TOUCH_EVENT_UP, 1);
        }
    }
}

/* A request in the queue and a part under a finger are not known off. */
TEST_CASE(a_queued_request_or_a_press_takes_the_guide_away)
{
    s_view = "snode-power-off";
    pose();
    (void)asked();
    CHECK_EQ(srvn_screen()->help_count(), 2);
    sn_ask(SRVN_REQ_PORT, 1u, 0x0001u, 0u);
    CHECK_EQ(srvn_screen()->help_count(), 0);
    CHECK(asked());
    CHECK_EQ(srvn_screen()->help_count(), 2);
    const gfx_rect_t r = srvn_part_rect(SRVN_P_TAB, SRVN_TAB_POWER);
    const int x = r.x + r.w / 2, y = UI_BAND_H + r.y + r.h / 2;
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    CHECK_EQ(sn.qn, 0);                    /* the press alone counts */
    CHECK_EQ(srvn_screen()->help_count(), 0);
    touch(x, y, TOUCH_EVENT_UP, 1);
    (void)asked();
    CHECK_EQ(srvn_screen()->help_count(), 2);
}

/* The router hands the screen every press on ALL PORTS OFF, past an alert too,
 * with every output off as well. */
TEST_CASE(an_off_is_the_screens_in_every_state)
{
    s_view = "snode-power-off";
    pose();
    const gfx_rect_t all = srvn_part_rect(SRVN_P_ALL_OFF, 0);
    for (int y = all.y; y < all.y + all.h; y += 4) {
        for (int x = all.x; x < all.x + all.w; x += 8) {
            CHECK(srvn_screen()->safe_at(x, y));
        }
    }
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
    RUN(a_press_on_the_guides_text_is_none_on_the_off_under_it);
    RUN(what_is_not_known_to_be_off_takes_the_guide_away);
    RUN(a_queued_request_or_a_press_takes_the_guide_away);
    RUN(an_off_is_the_screens_in_every_state);
    return test_summary("help_srvn");
}
