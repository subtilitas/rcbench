/**
 * @file
 * @brief A YGE session on board 4's servo rail: the YGE_PROG page of
 *         shared/outputs/yge_port.c on the simulated ESC of oy_sim.h, its
 *         supply the servo node(9x) rail controller through the port's switch
 *         (rsn9_prog.h), as firmware/iomcu/src/iomcu_yge.c hooks it there
 *         (rsn_prog_view(), rsn_prog_set()).
 *
 * The ESC has power while the session's view reads on, and starts from cold
 * when it gets it.
 *
 *
 * Under test: ENTER from RAIL 0 starting the rail through every start-up
 * test (F8's heartbeat pause with the page stepped on the heartbeat as the
 * firmware's monitor sees it, the ESC's throttle output held by the
 * session not refusing the ON), port k on at the staged voltage, the ESC taken over and its table
 * read; a lost heartbeat (rsn_off(): the page and the session off)
 * switching port k off in its pass and the next ENTER refused until the
 * session lets go; a session at another voltage than the panel's ports
 * switching them off for its duration; the panel's PORT_WANT without the
 * session's bit and its RAIL 0 during a YGE write held until the write
 * ends (yge_port_writing() is a write to the ESC's memory).
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_port_rig.h"
#include "rsn9_prog_rig.h"
#include "link_pages_power.h"
#include "link_pages_yge.h"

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
    /* read_in(): the pages as they stand at the call. */
    g_esc_held = yge_port_supply_hold(&g_p);
    g_yge_hold = yge_port_supply_hold(&g_p);
    g_yge_wr = yge_port_writing(&g_p);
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
    pass_as(p_safe, p_stop || stop);
    g_esc_held = yge_port_supply_hold(&g_p);
    rail_tell_pages(false, false, yge_port_supply_hold(&g_p), false, false,
                    yge_port_writing(&g_p));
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
    CHECK(rig_off());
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

/* Ready, the table read, a write started: the ms until it writes. */
static void write_started(void)
{
    up();
    CHECK(panel_on(0x0003u));
    open_port(0u);
    enter_b4();
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    (void)cmd(LINK_YGE_OP_READ);
    for (int i = 0; i < 30000 && yge_port_state(&g_p) == LINK_YGE_RUN; ++i) {
        both(true, false);
    }
    draft_of(21u, 13u);
    (void)write_table(g_draft);
    for (int i = 0; i < 20000 && !yge_port_writing(&g_p); ++i) {
        both(true, false);
    }
    CHECK(yge_port_writing(&g_p));
    CHECK(g_rail.writing);              /* yge_port_writing() is a write */
}

TEST_CASE(the_panels_off_during_a_yge_write_waits_for_it)
{
    /* PORT_WANT without bit k, and RAIL 0. */
    for (unsigned rail0 = 0u; rail0 < 2u; ++rail0) {
        write_started();
        CHECK_EQ(pw_write(rail0 ? LINK_PW_RAIL : LINK_PW_PORT_WANT, 0u,
                          g_f.now), 0u);
        both(true, false);
        CHECK_EQ(ports_driven(), K_BIT);        /* held for the write */
        CHECK_EQ(ctl().state, RSN9_ST_RUN);
        CHECK(g.powered);
        for (int i = 0; i < 20000 && yge_port_writing(&g_p); ++i) {
            both(true, false);
            if (yge_port_writing(&g_p)) {
                CHECK_EQ(ports_driven(), K_BIT);
            }
        }
        CHECK(!yge_port_writing(&g_p));
        both(true, false);
        both(true, false);
        CHECK_EQ(ports_driven(), 0u);           /* off once it ended */
    }
}

int main(void)
{
    RUN(enter_starts_the_rail_and_takes_the_esc_over);
    RUN(a_lost_heartbeat_switches_port_k_off_and_refuses_the_next_on);
    RUN(another_voltage_drops_the_panels_ports_for_the_session);
    RUN(the_panels_off_during_a_yge_write_waits_for_it);
    return test_summary("rsn9_prog_yge");
}
