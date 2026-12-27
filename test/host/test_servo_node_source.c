/**
 * @file
 * @brief ANGLE SOURCE NODE on the SERVO screens: the angle node's reading takes
 *         the IMU's place in the runs (shared/ui/servo/servo_screen_int.h
 *         enc_src()), with the node's own AXIS, SIGN, zero, filter settle and
 *         settle rule.
 *
 * The bench is servo_rauto_kst_rig.h; the surface's angle comes in as the
 * IMU's path hands it, which is the path the panel takes for the node too
 * (panel_ang_angle()).
 *
 *
 * The failures this is about: a run that names the IMU or the AS5600
 * while it reads the node, the IMU's axis or settle rule applied to the
 * node, a RUDDER zero that survives a new node zero or another node axis,
 * a node zero saved across a restart, and LIVE's ZERO not reaching the
 * node.
 *
 * Cases:
 * - auto_on_the_node_keeps_the_nodes_settle_rule_and_passes
 * - a_new_node_zero_or_axis_drops_rudders_zero_and_none_is_saved
 * - live_zero_on_the_node_asks_the_nodes_zero
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"

#include "servo_rudder_int.h"
#include "wireless_ang.h"

/* LIVE's ZERO row. */
enum { LZ_ZERO = 1 };

/** @brief Card row @p i as drawn now. */
static rdy_row_t drow(int i)
{
    rdy_row_t r;
    CHECK(ready_row(i, &r));
    return r;
}

/** @brief The angle node as SETUP > WIRELESS reads it: ON, linked and
 *         sending, calibrated, its hinge level, its cell full. */
static void node_linked(void)
{
    settings_set(SET_ANODE_EN, 1.0f);
    ang_view_t v;
    memset(&v, 0, sizeof v);
    v.link = ANG_LINK_UP;
    v.fresh = true;
    v.qx = 10000u;
    v.qy = 10000u;
    v.flags = RCNODE_ANF_NO_YAW;
    v.bat_known = true;
    v.bat_mv = 4000u;
    wireless_pane_set_ang(&v);
}

/** @brief RUDDER AUTO on the surface's angle with ANGLE SOURCE NODE, its
 *         AXIS Y-, its filter settle @p settle_ms, ZERO tapped. */
static void node_setup(uint32_t settle_ms)
{
    ra_setup_on(true, false, true);
    node_linked();
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    servo_screen_set_node_axis(1u, true);
    servo_screen_set_node_settle(settle_ms);
    /* The IMU's axis and settle, which the node's run must not take. */
    servo_screen_set_imu_axis(1u, true);
    ra_ms(100u);
    screen_tap(ZERO_X, SV_RUD_ZERO_Y);
    ra_ms(100u);
}

/* AUTO on the node: NODE SETTLING TIME 1.0s and NODE PRECISION 0.20° are
 * the run's settle rule, not the IMU's 3.0s and 0.10°; the node's filter
 * settle is added to the wait, the IMU's is not; the report names the
 * node; the run passes. */
TEST_CASE(auto_on_the_node_keeps_the_nodes_settle_rule_and_passes)
{
    node_setup(0u);
    settings_set(SET_NOD_SETTLE, 1.0f);
    settings_set(SET_NOD_PREC, 0.2f);
    CHECK(rudder_geo()->zeroed);
    CHECK(rauto_blocked() == NULL);
    ra_hold_start();
    CHECK(servo_screen_rauto_running());
    ra_run_out();
    CHECK(!servo_screen_rauto_running());
    CHECK(strstr(ra.report, "PASS") != NULL);
    CHECK(strstr(ra.report, "NODE Y-") != NULL);
    CHECK(strstr(ra.report, "IMU") == NULL);
    char want[96];
    snprintf(want, sizeof(want), "within %ums after the move",
             (unsigned)(SERVO_RAUTO_MOVE_MS + SERVO_RAUTO_CREEP_MS
                        + 1000u));
    CHECK(strstr(ra.report, want) != NULL);
    CHECK(strstr(ra.report, "its span at most 0.20° over 1.0s") != NULL);
    /* The defaults: 0.5s and 0.10°; the node's filter settle is waited
     * for, the IMU's is not. */
    node_setup(400u);
    servo_screen_set_imu_settle(7000u);
    ra_hold_start();
    ra_run_out();
    CHECK(strstr(ra.report, "PASS") != NULL);
    snprintf(want, sizeof(want), "within %ums after the move",
             (unsigned)(SERVO_RAUTO_MOVE_MS + 400u + SERVO_RAUTO_CREEP_MS
                        + 500u));
    CHECK(strstr(ra.report, want) != NULL);
    CHECK(strstr(ra.report, "its span at most 0.10° over 0.5s") != NULL);
}

/* RUDDER's zero on the node is never saved: the node's link is not
 * authenticated.  A new node zero, another NODE AXIS or NODE SIGN drop it;
 * the IMU's zero generation does not. */
TEST_CASE(a_new_node_zero_or_axis_drops_rudders_zero_and_none_is_saved)
{
    for (int how = 0; how < 4; ++how) {
        servo_screen_set_node_zero(7u);
        node_setup(0u);
        CHECK(rudder_geo()->zeroed);
        CHECK_EQ(settings_get_int(SET_RUDDER_ZERO_KEY), 0);
        if (how == 0) {
            servo_screen_set_imu_zero(99u);     /* another source's */
            CHECK(rudder_geo()->zeroed);
            continue;
        }
        if (how == 1) {
            servo_screen_set_node_zero(8u);
        } else if (how == 2) {
            servo_screen_set_node_axis(0u, true);
        } else {
            servo_screen_set_node_axis(1u, false);
        }
        CHECK(!rudder_geo()->zeroed);
    }
}

/* LIVE's ZERO with ANGLE SOURCE NODE asks the node's ZERO, as SETUP >
 * WIRELESS > ANGLE NODE's ZERO does (RCNODE_OP_ZERO to the node), and
 * leaves ENC CENTER; the row reads SET once the node reports its zero.
 * Without a current angle nothing is asked. */
TEST_CASE(live_zero_on_the_node_asks_the_nodes_zero)
{
    ra_setup_on(true, false, true);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    ra.armed = false;
    servo_screen_set_armed(false);
    g_rig.sup_on = false;
    ra_pd_reading(false);
    go(SERVO_FN_LIVE);
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) { }
    ang_view_t v;
    memset(&v, 0, sizeof v);
    v.link = ANG_LINK_UP;
    v.fresh = true;
    wireless_pane_set_ang(&v);
    ra_ms(400u);
    rdy_row_t r = drow(LZ_ZERO);
    CHECK_EQ(r.st, (uint8_t)RDY_OPT);
    CHECK(r.fix);
    ev(SV_RDY_X, SV_DRV_ROW_Y(LZ_ZERO), TOUCH_EVENT_DOWN, 2);
    ev(SV_RDY_X, SV_DRV_ROW_Y(LZ_ZERO), TOUCH_EVENT_UP, 2);
    ra_ms(20u);
    CHECK(wireless_pane_take_ang(&c));
    CHECK_EQ(c.kind, ANG_CMD_ZERO);
    CHECK(!wireless_pane_take_ang(&c));
    CHECK_EQ(settings_get_int(SET_ENC_CENTER), CENTER_COUNT);
    v.zeroed = true;
    wireless_pane_set_ang(&v);
    CHECK_EQ(drow(LZ_ZERO).st, (uint8_t)RDY_OK);
    CHECK_STR_EQ(drow(LZ_ZERO).value, TR(RDY_SET));
    /* The node warms up: ZERO asks nothing and the band says why. */
    v.flags = RCNODE_ANF_WARMING;
    wireless_pane_set_ang(&v);
    ra_ms(20u);
    ev(SV_RDY_X, SV_DRV_ROW_Y(LZ_ZERO), TOUCH_EVENT_DOWN, 2);
    ev(SV_RDY_X, SV_DRV_ROW_Y(LZ_ZERO), TOUCH_EVENT_UP, 2);
    ra_ms(20u);
    CHECK(!wireless_pane_take_ang(&c));
    CHECK(ui_router_alert() != NULL
          && strstr(ui_router_alert(), TR(ANODE_LOCK_WARMING)) != NULL);
    v.flags = 0u;
    /* No current angle: nothing asked. */
    v.fresh = false;
    wireless_pane_set_ang(&v);
    CHECK(!wireless_ang_zero());
    CHECK(!wireless_pane_take_ang(&c));
    wireless_pane_set_ang(NULL);
    settings_cancel_save();
}

int main(void)
{
    RUN(auto_on_the_node_keeps_the_nodes_settle_rule_and_passes);
    RUN(a_new_node_zero_or_axis_drops_rudders_zero_and_none_is_saved);
    RUN(live_zero_on_the_node_asks_the_nodes_zero);
    return test_summary("servo_node_source");
}
