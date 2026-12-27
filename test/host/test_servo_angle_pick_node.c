/**
 * @file
 * @brief ANGLE SOURCE NODE on the SERVO screens (servo_angle_node.c): the angle
 *         nodes' entries of the ANGLE SOURCE list while ANGLE NODE is ON, what
 *         a pick sets, SEARCH FOR NODE, and the node's state on the READY rows
 *         ANGLE of RUDDER AUTO, TEST, LIMIT RUN and RUDDER.
 *
 * The rig is servo_rauto_kst_rig.h; the node's view is handed over as the
 * panel hands it over (wireless_pane_set_ang()).
 *
 *
 * The failures this is about: a node entry that crowds out SEARCH FOR IMU
 * or SEARCH FOR NODE, a pick that binds while a scan runs or sets no
 * source, a node in force not lit, a steep hinge, an uncalibrated node or
 * an unlinked node that a run starts on, a red row on RUDDER, which has no
 * ARM + START, and a READY tag over 20 cells in either language.
 *
 * Cases:
 * - with_angle_node_off_the_list_holds_no_node
 * - the_nodes_found_are_listed_and_a_pick_binds_and_sets_node
 * - search_for_node_scans_and_reads_its_state
 * - many_imus_and_nodes_share_ten_entries
 * - the_bound_node_stays_listed_past_the_third_found
 * - the_bound_imu_stays_listed_beside_the_nodes
 * - rudder_auto_refuses_an_unlinked_steep_or_uncalibrated_node
 * - test_and_limit_run_refuse_a_steep_hinge_and_warn_the_rest
 * - rudder_shows_the_node_amber_and_refuses_nothing
 * - the_node_tags_fit_20_cells
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"
#include "imu_view.h"
#include "servo_angle_pick.h"
#include "wireless_ang.h"

/** @brief RUDDER's card rows (test_servo_drive_ready.c). */
enum { RD_PORT = 0, RD_ANGLE };

/** @brief The node's view as the cases hand it over. */
static ang_view_t g_n;

/** @brief The node's view handed over now. */
static void node_now(void)
{
    wireless_pane_set_ang(&g_n);
}

/**
 * @brief Node @p i of the scan in the view.
 * @param i    the index
 * @param last the address' last byte
 * @param rssi its RSSI, dBm
 */
static void node_found(int i, unsigned last, int8_t rssi)
{
    rnode_dev_t *d = &g_n.found[i];
    snprintf(d->addr, sizeof(d->addr), "A0:B1:C2:7F:3A:%02X R", last);
    snprintf(d->name, sizeof(d->name), "rcbench-ang-3A%02X", last);
    d->rssi = rssi;
}

/** @brief Every command the rows and the list queued for the node, the
 *         last one kept.  @param out takes it  @return how many */
static int node_took(ang_cmd_t *out)
{
    int n = 0;
    ang_cmd_t c;
    while (wireless_pane_take_ang(&c)) {
        if (out != NULL) {
            *out = c;
        }
        ++n;
    }
    return n;
}

/**
 * @brief The rig's bench SAFE on function @p fn, the AS5600 reading at the
 *        center and ZERO taken, the IMU off; ANGLE NODE @p on, its view
 *        cleared with the link @p link.
 */
static void safe_on(servo_fn_t fn, bool on, ang_link_t link)
{
    ra_setup(true, true);
    ra.armed = false;
    servo_screen_set_armed(false);
    imu_view_reset();
    imu_view_t iv;
    memset(&iv, 0, sizeof(iv));
    imu_view_set(&iv);
    settings_set(SET_ANODE_EN, on ? 1.0f : 0.0f);
    memset(&g_n, 0, sizeof(g_n));
    g_n.link = (uint8_t)link;
    node_now();
    (void)node_took(NULL);
    go(fn);
    ra_ms(200u);
}

/** @brief The node linked and sending, its hinge level, calibrated, its
 *         cell at 3.90V; ANGLE SOURCE NODE with NODE AXIS @p axis. */
static void node_source(uint8_t axis)
{
    g_n.link = (uint8_t)ANG_LINK_UP;
    g_n.fresh = true;
    g_n.qx = 10000u;
    g_n.qy = 10000u;
    g_n.flags = RCNODE_ANF_NO_YAW;
    g_n.bat_known = true;
    g_n.bat_mv = 3900u;
    snprintf(g_n.bound_addr, sizeof(g_n.bound_addr), "A0:B1:C2:7F:3A:10 R");
    snprintf(g_n.bound_name, sizeof(g_n.bound_name), "RUDDER L");
    node_now();
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    servo_screen_set_node_axis(axis, false);
}

/** @brief A tap on RUDDER's card row ANGLE. */
static void tap_angle_row(void)
{
    ev(SV_RDY_X, SV_DRV_ROW_Y(RD_ANGLE), TOUCH_EVENT_DOWN, 2);
    ev(SV_RDY_X, SV_DRV_ROW_Y(RD_ANGLE), TOUCH_EVENT_UP, 2);
}

/** @brief A tap on the list's entry @p i.  @param i the entry */
static void tap_entry(int i)
{
    const gfx_rect_t r = angle_pick_rect(i);
    ev(cx(r), cy(r), TOUCH_EVENT_DOWN, 3);
    ev(cx(r), cy(r), TOUCH_EVENT_UP, 3);
}

/** @brief A frame of the screen: the list follows the views. */
static void frame(void)
{
    scr->tick(0.02f);
}

/* ANGLE NODE OFF: the list is the AS5600's and the IMU's alone. */
TEST_CASE(with_angle_node_off_the_list_holds_no_node)
{
    safe_on(SERVO_FN_RUDDER, false, ANG_LINK_OFF);
    tap_angle_row();
    CHECK_EQ(angle_pick_count(), 2);
    CHECK_STR_EQ(angle_pick_label(1, NULL), TR(SV_ANG_SEARCH));
    CHECK_EQ(angle_node_reserve(), 0);
}

/* ANGLE NODE ON, two nodes found: each listed with its RSSI after SEARCH
 * FOR IMU, SEARCH FOR NODE last.  A pick of one that is not bound binds it
 * and sets ANGLE SOURCE NODE, saved, and closes the list; the bound one is
 * lit with ANGLE SOURCE NODE; while a scan runs a pick binds nothing and
 * the band says why. */
TEST_CASE(the_nodes_found_are_listed_and_a_pick_binds_and_sets_node)
{
    safe_on(SERVO_FN_RUDDER, true, ANG_LINK_NONE);
    g_n.scan_done = true;
    g_n.found_n = 2u;
    node_found(0, 0x10u, -52);
    node_found(1, 0x22u, -71);
    node_now();
    tap_angle_row();
    CHECK_EQ(angle_pick_count(), 5);
    bool refused = true;
    CHECK_STR_EQ(angle_pick_label(0, NULL), "AS5600");
    CHECK_STR_EQ(angle_pick_label(1, NULL), TR(SV_ANG_SEARCH));
    CHECK_STR_EQ(angle_pick_label(2, &refused), "rcbench-ang-3A10 -52dBm");
    CHECK(!refused);
    CHECK_STR_EQ(angle_pick_label(3, NULL), "rcbench-ang-3A22 -71dBm");
    CHECK_STR_EQ(angle_pick_label(4, &refused), TR(SV_ANG_NODE_SEARCH));
    CHECK(!refused);
    CHECK(angle_pick_current(0));
    CHECK(!angle_pick_current(2));
    scr->render(&cv, 0);
    tap_entry(3);
    ang_cmd_t c;
    CHECK_EQ(node_took(&c), 1);
    CHECK_EQ(c.kind, ANG_CMD_BIND);
    CHECK_EQ(c.arg, 1u);
    CHECK_EQ(settings_get_int(SET_ANGLE_SOURCE), (int)SERVO_ANGLE_NODE);
    CHECK(settings_save_asked());
    CHECK_EQ(angle_pick_count(), -1);

    /* Bound now: listed first and lit, a pick binds nothing more. */
    snprintf(g_n.bound_addr, sizeof(g_n.bound_addr), "%s", g_n.found[1].addr);
    node_now();
    tap_angle_row();
    CHECK_STR_EQ(angle_pick_label(2, NULL), "rcbench-ang-3A22 -71dBm");
    CHECK(angle_pick_current(2));
    CHECK(!angle_pick_current(3));
    CHECK(!angle_pick_current(0));
    tap_entry(2);
    CHECK_EQ(node_took(NULL), 0);
    CHECK_EQ(angle_pick_count(), -1);

    /* A scan runs: the other node refused, its tap names why. */
    g_n.link = (uint8_t)ANG_LINK_SCANNING;
    node_now();
    tap_angle_row();
    CHECK_STR_EQ(angle_pick_label(2, &refused), "rcbench-ang-3A22 -71dBm");
    CHECK(!refused);
    CHECK_STR_EQ(angle_pick_label(3, &refused), "rcbench-ang-3A10 -52dBm");
    CHECK(refused);
    CHECK_STR_EQ(angle_pick_label(4, &refused), TR(IMU_SCANNING));
    CHECK(refused);
    tap_entry(3);
    CHECK(ui_router_alert() != NULL);
    CHECK_STR_EQ(ui_router_alert(), TR(NODE_BIND_SCANNING));
    CHECK_EQ(node_took(NULL), 0);

    /* The bound node not in the scan: its own entry, by its name. */
    g_n.link = (uint8_t)ANG_LINK_CONNECTING;
    g_n.found_n = 0u;
    snprintf(g_n.bound_name, sizeof(g_n.bound_name), "RUDDER L");
    node_now();
    frame();
    CHECK_STR_EQ(angle_pick_label(2, NULL), "RUDDER L");
    CHECK(angle_pick_current(2));
    CHECK_STR_EQ(angle_pick_label(3, NULL), TR(SV_ANG_NODE_NONE));
}

/* SEARCH FOR NODE asks the scan and the list stays; it reads the scan's
 * state and Bluetooth's while it takes none. */
TEST_CASE(search_for_node_scans_and_reads_its_state)
{
    safe_on(SERVO_FN_RUDDER, true, ANG_LINK_NONE);
    tap_angle_row();
    CHECK_EQ(angle_pick_count(), 3);
    CHECK_STR_EQ(angle_pick_label(2, NULL), TR(SV_ANG_NODE_SEARCH));
    tap_entry(2);
    ang_cmd_t c;
    CHECK_EQ(node_took(&c), 1);
    CHECK_EQ(c.kind, ANG_CMD_SCAN);
    CHECK_EQ(angle_pick_count(), 3);
    g_n.link = (uint8_t)ANG_LINK_SCANNING;
    node_now();
    frame();
    bool refused = false;
    CHECK_STR_EQ(angle_pick_label(2, &refused), TR(IMU_SCANNING));
    CHECK(refused);
    tap_entry(2);
    CHECK_EQ(node_took(NULL), 0);
    g_n.link = (uint8_t)ANG_LINK_NO_BT;
    node_now();
    frame();
    CHECK_STR_EQ(angle_pick_label(2, &refused), TR(IMU_ST_NO_BT));
    CHECK(refused);
    g_n.link = (uint8_t)ANG_LINK_NONE;
    g_n.scan_done = true;
    node_now();
    frame();
    CHECK_STR_EQ(angle_pick_label(2, &refused), TR(SV_ANG_NODE_NONE));
    CHECK(refused);
    tap_entry(2);
    CHECK_STR_EQ(ui_router_alert(), TR(SV_ANG_NODE_NONE));
}

/* 8 IMUs and 8 nodes found: 3 nodes, 4 IMUs, AS5600 and both searches in
 * the ten entries; both searches stay. */
TEST_CASE(many_imus_and_nodes_share_ten_entries)
{
    safe_on(SERVO_FN_RUDDER, true, ANG_LINK_NONE);
    imu_view_t iv;
    memset(&iv, 0, sizeof(iv));
    iv.link = IMU_LINK_READY;
    iv.found_n = 8u;
    for (int i = 0; i < 8; ++i) {
        snprintf(iv.found[i].addr, sizeof(iv.found[i].addr),
                 "00:0C:BF:08:19:%02d", 10 + i);
        snprintf(iv.found[i].name, sizeof(iv.found[i].name), "HC-06");
        iv.found[i].rssi = (int8_t)(-40 - i);
    }
    settings_set(SET_IMU_EN, 1.0f);
    imu_view_set(&iv);
    g_n.scan_done = true;
    g_n.found_n = 8u;
    for (int i = 0; i < 8; ++i) {
        node_found(i, 0x10u + (unsigned)i, (int8_t)(-50 - i));
    }
    node_now();
    tap_angle_row();
    CHECK_EQ(angle_pick_count(), 10);
    CHECK_STR_EQ(angle_pick_label(0, NULL), "AS5600");
    CHECK_STR_EQ(angle_pick_label(4, NULL), "HC-06 00:0C:BF:08:19:13 P -43dBm");
    CHECK_STR_EQ(angle_pick_label(5, NULL), TR(SV_ANG_SEARCH));
    CHECK_STR_EQ(angle_pick_label(6, NULL), "rcbench-ang-3A10 -50dBm");
    CHECK_STR_EQ(angle_pick_label(8, NULL), "rcbench-ang-3A12 -52dBm");
    CHECK_STR_EQ(angle_pick_label(9, NULL), TR(SV_ANG_NODE_SEARCH));
    scr->render(&cv, 0);
}

/** @brief Whether @p why is one of the node's texts.  @return true then */
static bool is_node_text(const char *why)
{
    return why != NULL
           && (why == TR(RA_NODE_UNLINKED) || why == TR(RA_NODE_STEEP)
               || why == TR(RA_NODE_UNCAL) || why == TR(RA_NODE_BAT)
               || why == TR(RA_NODE_WARM));
}

/* 5 nodes found, the bound one the fifth: it is listed first, lit, and a
 * pick of it sets NODE without a bind; two more fill the 3 entries. */
TEST_CASE(the_bound_node_stays_listed_past_the_third_found)
{
    safe_on(SERVO_FN_RUDDER, true, ANG_LINK_NONE);
    g_n.scan_done = true;
    g_n.found_n = 5u;
    for (int i = 0; i < 5; ++i) {
        node_found(i, 0x10u + (unsigned)i, (int8_t)(-50 - i));
    }
    snprintf(g_n.bound_addr, sizeof(g_n.bound_addr), "%s", g_n.found[4].addr);
    node_now();
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    tap_angle_row();
    CHECK_EQ(angle_pick_count(), 6);
    CHECK_STR_EQ(angle_pick_label(2, NULL), "rcbench-ang-3A14 -54dBm");
    CHECK(angle_pick_current(2));
    CHECK_STR_EQ(angle_pick_label(3, NULL), "rcbench-ang-3A10 -50dBm");
    CHECK(!angle_pick_current(3));
    CHECK_STR_EQ(angle_pick_label(4, NULL), "rcbench-ang-3A11 -51dBm");
    CHECK_STR_EQ(angle_pick_label(5, NULL), TR(SV_ANG_NODE_SEARCH));
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    frame();
    tap_entry(2);
    CHECK_EQ(node_took(NULL), 0);
    CHECK_EQ(settings_get_int(SET_ANGLE_SOURCE), (int)SERVO_ANGLE_NODE);
}

/* 8 IMUs found, the bound one the eighth, and 3 nodes: the IMU keeps 4
 * entries, the bound one in the last of them, lit, and a pick of it sets
 * IMU without a bind. */
TEST_CASE(the_bound_imu_stays_listed_beside_the_nodes)
{
    safe_on(SERVO_FN_RUDDER, true, ANG_LINK_NONE);
    imu_view_t iv;
    memset(&iv, 0, sizeof(iv));
    iv.link = IMU_LINK_READY;
    iv.found_n = 8u;
    for (int i = 0; i < 8; ++i) {
        snprintf(iv.found[i].addr, sizeof(iv.found[i].addr),
                 "00:0C:BF:08:19:%02d", 10 + i);
        snprintf(iv.found[i].name, sizeof(iv.found[i].name), "HC-06");
        iv.found[i].rssi = (int8_t)(-40 - i);
    }
    snprintf(iv.bound_addr, sizeof(iv.bound_addr), "00:0C:BF:08:19:17 P");
    settings_set(SET_IMU_EN, 1.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_IMU);
    imu_view_set(&iv);
    g_n.scan_done = true;
    g_n.found_n = 3u;
    for (int i = 0; i < 3; ++i) {
        node_found(i, 0x10u + (unsigned)i, (int8_t)(-50 - i));
    }
    node_now();
    tap_angle_row();
    CHECK_EQ(angle_pick_count(), 10);
    CHECK_STR_EQ(angle_pick_label(1, NULL), "HC-06 00:0C:BF:08:19:10 P -40dBm");
    CHECK_STR_EQ(angle_pick_label(3, NULL), "HC-06 00:0C:BF:08:19:12 P -42dBm");
    CHECK_STR_EQ(angle_pick_label(4, NULL), "HC-06 00:0C:BF:08:19:17 P -47dBm");
    CHECK(angle_pick_current(4));
    CHECK_STR_EQ(angle_pick_label(5, NULL), TR(SV_ANG_SEARCH));
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    frame();
    tap_entry(4);
    imu_cmd_t c = { IMU_CMD_NONE, 0u };
    CHECK(!imu_view_take(&c) || c.kind != IMU_CMD_BIND);
    CHECK_EQ(settings_get_int(SET_ANGLE_SOURCE), (int)SERVO_ANGLE_IMU);
}

/* RUDDER AUTO with ANGLE SOURCE NODE: not linked, the hinge of NODE AXIS
 * too steep, not calibrated each red on ANGLE with its tag and refuse ARM +
 * START; the other axis' steep flag does not; the cell low is amber and
 * refuses nothing.  The IMU's yaw is no refusal of the node. */
TEST_CASE(rudder_auto_refuses_an_unlinked_steep_or_uncalibrated_node)
{
    safe_on(SERVO_FN_RAUTO, true, ANG_LINK_CONNECTING);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    servo_screen_set_imu_axis(2u, false);
    ra_ms(40u);
    rdy_row_t r;
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK(r.why == TR(RA_NODE_UNLINKED));
    CHECK_STR_EQ(r.value, "NODE NOT LINKED");
    CHECK(r.fix);
    CHECK(rauto_hold_blocked(NULL) == TR(RA_NODE_UNLINKED));
    CHECK(angle_pick_yaw_why() == NULL);

    node_source(1u);
    /* ra_imu() hands the surface's angle in as the panel does. */
    ra_ms(200u);
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_OK);
    CHECK(strncmp(r.value, "NODE Y+", 7) == 0);
    CHECK(!is_node_text(rauto_hold_blocked(NULL)));

    g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_STEEP_X;   /* the other axis */
    node_now();
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_OK);
    g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_STEEP_Y;
    node_now();
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(r.why, "LAY THE MODEL SO THE HINGE IS LEVEL");
    CHECK_STR_EQ(r.value, "HINGE TOO STEEP");
    CHECK(rauto_hold_blocked(NULL) == TR(RA_NODE_STEEP));
    CHECK_EQ(rauto_row_of(TR(RA_NODE_STEEP)), RAR_ANGLE);

    g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_UNCAL;
    node_now();
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_BAD);
    CHECK_STR_EQ(r.value, "NODE NOT CALIBRATED");
    CHECK(rauto_hold_blocked(NULL) == TR(RA_NODE_UNCAL));

    /* Warming up is amber: the run goes, ZERO waits. */
    g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_WARMING;
    node_now();
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_WARN);
    CHECK_STR_EQ(r.value, "NODE WARMING UP");
    CHECK(r.why == TR(RA_NODE_WARM));
    CHECK(!is_node_text(rauto_hold_blocked(NULL)));

    g_n.flags = RCNODE_ANF_NO_YAW;
    g_n.bat_flags = RCNODE_ST_BAT_LOW;
    node_now();
    CHECK(rauto_ready_row(RAR_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_WARN);
    CHECK_STR_EQ(r.value, "NODE BATTERY LOW");
    CHECK(r.why == TR(RA_NODE_BAT));
    CHECK(!is_node_text(rauto_hold_blocked(NULL)));

    /* The band names the whole text on a tap of a red row. */
    g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_STEEP_Y;
    node_now();
    rauto_ready_tap(RAR_ANGLE);
    /* The list, as for every source: AS5600, SEARCH FOR IMU, the bound
     * node, SEARCH FOR NODE. */
    CHECK_EQ(angle_pick_count(), 4);
    CHECK_STR_EQ(angle_pick_label(2, NULL), "RUDDER L");
    CHECK(angle_pick_current(2));
}

/**
 * @brief TEST's or LIMIT RUN's ANGLE row now.
 * @param test TEST's, else LIMIT RUN's
 * @return the row
 */
static rdy_row_t run_angle(bool test)
{
    rdy_row_t r;
    CHECK(test ? test_ready_row(TRR_ANGLE, &r)
               : lim_ready_row(LRR_ANGLE, &r));
    return r;
}

/* TEST and LIMIT RUN with ANGLE SOURCE NODE: the hinge too steep red, the
 * row ANGLE's, and ARM + START refused; not linked, not calibrated and the
 * cell low amber, the gate as with the node level. */
TEST_CASE(test_and_limit_run_refuse_a_steep_hinge_and_warn_the_rest)
{
    for (int k = 0; k < 2; ++k) {
        const bool test = (k == 0);
        safe_on(test ? SERVO_FN_TEST : SERVO_FN_LIMRUN, true,
                ANG_LINK_CONNECTING);
        settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
        ra_ms(40u);
        rdy_row_t r = run_angle(test);
        CHECK_EQ(r.st, (uint8_t)RDY_WARN);
        CHECK_STR_EQ(r.value, "NODE NOT LINKED");
        const char *gate = test ? test_hold_blocked(NULL)
                                : lim_hold_blocked(NULL);
        CHECK(gate != TR(RA_NODE_UNLINKED));

        node_source(0u);
        ra_ms(200u);
        r = run_angle(test);
        CHECK_EQ(r.st, (uint8_t)RDY_OK);
        CHECK_STR_EQ(r.value, "NODE X+");

        g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_UNCAL;
        node_now();
        r = run_angle(test);
        CHECK_EQ(r.st, (uint8_t)RDY_WARN);
        CHECK_STR_EQ(r.value, "NODE NOT CALIBRATED");

        g_n.flags = RCNODE_ANF_NO_YAW;
        g_n.bat_flags = RCNODE_ST_BAT_LOW;
        node_now();
        r = run_angle(test);
        CHECK_EQ(r.st, (uint8_t)RDY_WARN);
        CHECK_STR_EQ(r.value, "NODE BATTERY LOW");

        g_n.bat_flags = 0u;
        g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_STEEP_X;
        node_now();
        r = run_angle(test);
        CHECK_EQ(r.st, (uint8_t)RDY_BAD);
        CHECK_STR_EQ(r.value, "HINGE TOO STEEP");
        CHECK(r.why == TR(RA_NODE_STEEP));
        CHECK(!r.fix);              /* the list turns no hinge level */
        CHECK_EQ(test ? (int)test_row_of(TR(RA_NODE_STEEP))
                      : (int)lim_row_of(TR(RA_NODE_STEEP)),
                 test ? (int)TRR_ANGLE : (int)LRR_ANGLE);
        /* ARMED: the gate holds nothing but the hinge, which refuses ARM
         * + START; level again, nothing refuses. */
        ra.armed = true;
        servo_screen_set_armed(true);
        ra_ms(40u);
        const char *why = test ? test_hold_blocked(NULL)
                               : lim_hold_blocked(NULL);
        CHECK(why == TR(RA_NODE_STEEP));
        g_n.flags = RCNODE_ANF_NO_YAW;
        node_now();
        why = test ? test_hold_blocked(NULL) : lim_hold_blocked(NULL);
        CHECK(why == NULL);
        g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_STEEP_X;
        node_now();
        CHECK(run_angle(test).st == (uint8_t)RDY_BAD);
    }
}

/* RUDDER with ANGLE SOURCE NODE: each state amber on ANGLE, the steep
 * hinge too: RUDDER drives without an angle. */
TEST_CASE(rudder_shows_the_node_amber_and_refuses_nothing)
{
    safe_on(SERVO_FN_RUDDER, true, ANG_LINK_CONNECTING);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    ra_ms(40u);
    rdy_row_t r;
    CHECK(ready_row(RD_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_WARN);
    CHECK_STR_EQ(r.value, "NODE NOT LINKED");
    node_source(0u);
    g_n.flags = RCNODE_ANF_NO_YAW | RCNODE_ANF_STEEP_X;
    node_now();
    ra_ms(200u);
    CHECK(ready_row(RD_ANGLE, &r));
    CHECK_EQ(r.st, (uint8_t)RDY_WARN);
    CHECK_STR_EQ(r.value, "HINGE TOO STEEP");
    CHECK(drive_hold_blocked(NULL) == NULL);
    /* The AS5600 again: no node state. */
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    CHECK(angle_node_state(true, NULL) == RDY_OK);
    CHECK(angle_node_hold_why(true) == NULL);
}

/* Every node tag and text in either language: the tag within the row's 20
 * cells, the text longer, so the row shows the tag. */
TEST_CASE(the_node_tags_fit_20_cells)
{
    static const ui_text_id_t k_full[] = { TX_RA_NODE_UNLINKED,
                                           TX_RA_NODE_STEEP,
                                           TX_RA_NODE_UNCAL, TX_RA_NODE_BAT,
                                           TX_RA_NODE_WARM };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0; i < sizeof k_full / sizeof k_full[0]; ++i) {
            const char *full = ui_tr(k_full[i]);
            char tag[64];
            (void)ready_tag(full, tag, sizeof tag);
            CHECK(strcmp(tag, full) != 0);
            CHECK(gfx_text_prefix(tag, 99) <= READY_VALUE_CELLS);
            CHECK(gfx_text_prefix(full, 99) > READY_VALUE_CELLS);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(with_angle_node_off_the_list_holds_no_node);
    RUN(the_nodes_found_are_listed_and_a_pick_binds_and_sets_node);
    RUN(search_for_node_scans_and_reads_its_state);
    RUN(many_imus_and_nodes_share_ten_entries);
    RUN(the_bound_node_stays_listed_past_the_third_found);
    RUN(the_bound_imu_stays_listed_beside_the_nodes);
    RUN(rudder_auto_refuses_an_unlinked_steep_or_uncalibrated_node);
    RUN(test_and_limit_run_refuse_a_steep_hinge_and_warn_the_rest);
    RUN(rudder_shows_the_node_amber_and_refuses_nothing);
    RUN(the_node_tags_fit_20_cells);
    return test_summary("servo_angle_pick_node");
}
