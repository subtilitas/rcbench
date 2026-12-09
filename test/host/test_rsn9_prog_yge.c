/*
 * A YGE session on board 4's servo rail: the YGE_PROG page of
 * shared/outputs/yge_port.c on the simulated ESC of oy_sim.h, its supply
 * the rsn9 rail controller through the port's switch (rsn9_prog.h), as
 * firmware/iomcu/src/iomcu_yge.c hooks it there (rsn_prog_view(),
 * rsn_prog_set()).  The ESC has power while the session's view reads on,
 * and starts from cold when it gets it.
 *
 * Under test: ENTER from RAIL 0 starting the rail through every start-up
 * test (F8's heartbeat pause with the page stepped on the heartbeat as the
 * firmware's monitor sees it, the ESC's throttle output held by the
 * session not refusing the ON), port k on at the staged voltage, the ESC taken over and its table
 * read; a lost heartbeat (rsn_off(): the page and the session off)
 * switching port k off in its pass and the next ENTER refused until the
 * session lets go; a session at another voltage than the panel's ports
 * switching them off for its duration.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_port_rig.h"
#include "rsn9_prog_rig.h"

#define K     4          /* the port's output, S5 */
#define K_BIT 0x0010u

static void b4_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    rail_view(out);
    g.v = *out;                 /* the ESC's power follows the view */
}

static bool b4_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    (void)ma;                   /* not applied on board 4 */
    if (on) {
        g.ons++;
        g.on_mv = mv;
    } else {
        g.offs++;
    }
    g_esc_held = yge_port_supply_hold(&g_p);
    const bool taken = rail_set(on, mv);
    rail_view(&g.v);
    esc_follow_power();
    return taken;
}

/* The page with its supply on the rail; the bench as rig_start() leaves it. */
static void up(void)
{
    rig_up();
    g_p.hw.supply = b4_supply;
    g_p.hw.supply_set = b4_supply_set;
    rig_start(K);
    g_f.ina[0].ma[0] = 10;      /* a load on port 1: F9b runs */
    g_throttle = K_BIT;         /* the ESC's output is a throttle */
}

/* 1ms as main.c runs it on board 4: the page's step with port_safe and
 * port_stop from the heartbeat as the firmware sees it (rig_port_gate()),
 * the session's hold told, the board's ms.  @p safe false forces the link
 * failsafe, @p stop a STOP. */
static void both(bool safe, bool stop)
{
    bool p_safe = true;
    bool p_stop = false;
    rig_port_gate(!safe, &p_safe, &p_stop);
    g_rctx.power.beat_alive = fake_hb(&g_f)
                              || rsn9_power_own_pause(g_c.state);
    pass_as(p_safe, p_stop || stop);
    g_esc_held = yge_port_supply_hold(&g_p);
    rail_tell(yge_port_supply_hold(&g_p), false);
    rig_pass();
    rail_view(&g.v);
    esc_follow_power();
}

static void run_while_b4(link_yge_state_t st, unsigned ms)
{
    for (unsigned i = 0u; i < ms && yge_port_state(&g_p) == st; ++i) {
        both(true, false);
    }
}

/* ENTER as staged, to READY or the end of it. */
static void enter_b4(void)
{
    (void)cmd(LINK_YGE_OP_ENTER);
    run_while_b4(LINK_YGE_POWER_OFF, 5000u);
    run_while_b4(LINK_YGE_POWER_ON, 5000u);
    run_while_b4(LINK_YGE_RUN, 30000u);
}

TEST_CASE(enter_starts_the_rail_and_takes_the_esc_over)
{
    up();
    open_port(0u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_OPEN);
    enter_b4();
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    CHECK(flag(LINK_YP_F_SUPPLY));
    CHECK_EQ(g.on_mv, 7400u);
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(g_set_mv, 7400u);
    CHECK_EQ(ctl().tests_run, RSN9_TEST_ALL);
    CHECK_EQ(g_k_ons, 1u);
    CHECK(g.powered);
    /* CLOSE: port k off. */
    CHECK_EQ(cmd(LINK_YGE_OP_CLOSE), 0u);
    both(true, false);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(!g.powered);
}

TEST_CASE(a_lost_heartbeat_switches_port_k_off_and_refuses_the_next_on)
{
    up();
    open_port(0u);
    enter_b4();
    CHECK_EQ(ports_driven(), K_BIT);
    /* rsn_off(): the page and the session off; the page's pass unsafe. */
    power_off(&g_pw);
    prog_rail_off(&g_rail);
    drive();
    g_rctx.power.beat_alive = false;
    both(false, false);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(!g.powered);
    g_rctx.power.beat_alive = true;
    rig_run(10u);
    CHECK(!rail_set(true, 7400u));      /* until the session lets go */
}

TEST_CASE(another_voltage_drops_the_panels_ports_for_the_session)
{
    up();
    CHECK(panel_on(0x0003u));
    open_port(0u);
    enter_b4();
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(g_rail.dropped, 0x0003u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, K_BIT | 0x0001u, g_f.now),
             (uint8_t)LINK_NACK_BUSY);
    CHECK_EQ(cmd(LINK_YGE_OP_CLOSE), 0u);
    both(true, false);
    both(true, false);
    CHECK(!g_rail.held);
    CHECK(!g_rail.alone);
    CHECK(panel_on(0x0003u));
}

int main(void)
{
    RUN(enter_starts_the_rail_and_takes_the_esc_over);
    RUN(a_lost_heartbeat_switches_port_k_off_and_refuses_the_next_on);
    RUN(another_voltage_drops_the_panels_ports_for_the_session);
    return test_summary("rsn9_prog_yge");
}
