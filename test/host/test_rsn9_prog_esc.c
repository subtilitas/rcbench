/**
 * @file
 * @brief An ESC wire session on board 4's servo rail: the ESC_WIRE page of
 *         shared/outputs/esc_port.c on the simulated ESC of ew_sim.h, its
 *         supply the servo node(9x) rail controller through the target's port switch
 *         (rsn9_prog.h), as firmware/iomcu/src/iomcu_esc.c hooks it there
 *         (rsn_prog_view(), rsn_prog_set()).
 *
 * The ESC loses its power when the controller drops port k's enable.
 *
 *
 * Under test: ENTER from RAIL 0 starting the rail through every start-up
 * test (F8's 300ms heartbeat pause included, with the page stepped on the
 * heartbeat as the firmware's monitor sees it), the target's throttle
 * output not refusing the ON while the session holds it, port k on only
 * at the staged voltage, the ESC answering; CLOSE
 * switching port k off with the rail left as it is; a STOP switching port
 * k off in its pass; ENTER refused before anything is switched on a board
 * without port switches (the view's latched OFF), and an ON the
 * controller refuses after a failed start-up test ending ENTER with
 * RESULT SUPPLY and the controller's reason kept; the session's output
 * (iomcu_rsn9.c's session_port() over rsn9_glue_session_port()) the
 * target's in STOPPING and in NOT_BACK, when the line holds no pin, with
 * a refused KST ENTER's pin on S2 last asked, and S2 a throttle still.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_port_rig.h"
#include "link_pages_esc.h"
#include "link_pages_power.h"
#include "rsn9_prog_rig.h"

#include "out_bind.h"

#define K     4          /* the target's port, S5 */
#define K_BIT 0x0010u

static bool g_k_was;
static int  g_asks;

static void b4_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    rail_view(out);
}

static bool b4_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    (void)ma;                   /* not applied on board 4 */
    g_asks++;
    /* read_in(): the pages as they stand at the call. */
    g_esc_held = esc_port_supply_hold(&g_p);
    g_esc_hold = esc_port_supply_hold(&g_p);
    g_esc_wr = esc_port_writing(&g_p);
    return rail_set(on, mv);
}

/* The page with its supply on the rail; the bench as rig_start() leaves it. */
static void up(void)
{
    up_am_rig();
    g_p.hw.supply = b4_supply;
    g_p.hw.supply_set = b4_supply_set;
    rig_start(K);
    g_f.ina[0].ma[0] = 10;      /* a load on port 1: F9b runs */
    /* The target's output is a throttle: slot 2 renders a THROTTLE
     * channel (esc_port_slot_pin() takes no other), power_throttle()
     * names it whether or not the session holds the slot. */
    g_throttle = K_BIT;
    g_k_was = false;
    g_asks = 0;
}

/* 1ms as main.c runs it on board 4: the page's step with port_safe and
 * port_stop from the heartbeat as the firmware sees it (rig_port_gate()),
 * or a STOP when @p stop, then the session's hold told and the board's ms.
 * @p safe false forces the link failsafe. */
static void both(bool safe, bool stop)
{
    bool p_safe = true;
    bool p_stop = false;
    rig_port_gate(!safe, &p_safe, &p_stop);
    pass_as(p_safe, p_stop || stop);
    pass_as(p_safe, p_stop || stop);
    g_esc_held = esc_port_supply_hold(&g_p);
    rail_tell_pages(false, esc_port_supply_hold(&g_p), false, false,
                    esc_port_writing(&g_p), false);
    rig_pass();
    const bool k = (ports_driven() & K_BIT) != 0u;
    if (g_k_was && !k) {
        sim_power_cycle(&esc);  /* the ESC loses its power */
    }
    g_k_was = k;
}

static bool entering(void)
{
    const link_esc_state_t st = esc_port_state(&g_p);
    return st == LINK_ESC_POWER_OFF || st == LINK_ESC_LEAD
           || st == LINK_ESC_POWER_ON || st == LINK_ESC_RUN;
}

/* ENTER as staged, to READY or the end of it: the ms it took. */
static unsigned enter_b4(void)
{
    (void)cmd(LINK_ESC_OP_ENTER);
    unsigned t = 0u;
    while (entering() && t < 20000u) {
        both(true, false);
        ++t;
    }
    return t;
}

TEST_CASE(enter_starts_the_rail_and_powers_port_k)
{
    up();
    open_target(2u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
    rail_tell_pages(false, esc_port_supply_hold(&g_p), false, false, false,
                    false);
    CHECK(g_rail.held);
    const unsigned t = enter_b4();
    CHECK(t < ESC_PORT_READ_OFF_MAX_MS + ESC_PORT_READ_ON_MAX_MS);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    CHECK(flag(LINK_EW_F_SUPPLY));
    CHECK(flag(LINK_EW_F_IN_MODE));
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(g_set_mv, 7400u);
    CHECK_EQ(ctl().run_mv, 7400u);
    CHECK_EQ(ctl().state, RSN9_ST_RUN);
    CHECK_EQ(ctl().tests_run, RSN9_TEST_ALL);
    CHECK_EQ(g_k_ons, 1u);
    /* CLOSE: port k off, the rail as it is. */
    CHECK_EQ(cmd(LINK_ESC_OP_CLOSE), 0u);
    both(true, false);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(power_rail(&g_pw));
    both(true, false);
    CHECK(!g_rail.held);
}

TEST_CASE(a_stop_switches_port_k_off_in_its_pass)
{
    up();
    open_target(2u);
    (void)enter_b4();
    CHECK_EQ(ports_driven(), K_BIT);
    both(true, true);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(flag(LINK_EW_F_STOPPED));
    CHECK(!flag(LINK_EW_F_SUPPLY));
}

TEST_CASE(enter_is_refused_before_anything_on_a_board_without_switches)
{
    up();
    g_f.sw_fitted = false;
    open_target(2u);
    (void)cmd(LINK_ESC_OP_ENTER);
    CHECK_EQ(refusal(), LINK_ESC_REF_SUPPLY_OFF);
    both(true, false);
    CHECK_EQ(g_asks, 0);
    CHECK(!power_rail_driven(&g_pw));
    CHECK_EQ(ctl().state, RSN9_ST_OFF);
}

TEST_CASE(an_on_the_controller_refuses_ends_enter_with_supply)
{
    up();
    open_target(2u);
    rail_tell_pages(false, esc_port_supply_hold(&g_p), false, false, false,
                    false);
    (void)cmd(LINK_ESC_OP_ENTER);
    /* Between ENTER and the ON a console run of F7 fails and holds the
     * controller: the gate does not block. */
    g_f.q402_gd = true;
    CHECK(rsn9_rail_test(&g_c, RSN9_TEST_F7));
    unsigned t = 0u;
    while (entering() && t < 20000u) {
        both(true, false);
        ++t;
    }
    CHECK(ctl().latched);
    CHECK_EQ(result(), LINK_ESC_RESULT_SUPPLY);
    CHECK_EQ(g_kept, ctl().reason);
    CHECK_EQ(g_k_ons, 0u);
    CHECK_EQ(ports_driven(), 0u);
    CHECK(!flag(LINK_EW_F_SUPPLY));
}

TEST_CASE(a_failsafe_in_f8_and_a_lost_heartbeat_after_it_still_stop)
{
    up();
    open_target(2u);
    (void)cmd(LINK_ESC_OP_ENTER);
    unsigned t = 0u;
    while (ctl().state != RSN9_ST_F8 && t < 5000u) {
        both(true, false);
        ++t;
    }
    CHECK_EQ(ctl().state, RSN9_ST_F8);
    both(false, false);                 /* the link failsafe: not masked */
    CHECK(!flag(LINK_EW_F_SUPPLY));
    CHECK(esc_port_state(&g_p) != LINK_ESC_POWER_ON);
    /* A heartbeat lost on a running rail, outside F8, ends the session. */
    up();
    open_target(2u);
    (void)enter_b4();
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    g_f.display_on = false;
    for (unsigned i = 0u; i < 400u; ++i) {
        both(true, false);
    }
    CHECK(!flag(LINK_EW_F_IN_MODE));
    CHECK(!flag(LINK_EW_F_SUPPLY));
}

TEST_CASE(another_throttle_output_still_refuses_the_on)
{
    up();
    g_throttle = K_BIT | 0x0001u;
    CHECK(panel_on(0x0001u) == false);  /* the panel's own: refused */
    g_rctx.power.throttle = 0u;
    open_target(2u);
    g_esc_held = esc_port_supply_hold(&g_p);
    CHECK_EQ(rig_throttles(), 0x0001u);
    /* Not the target: a throttle on S1 is held off each pass. */
    g_throttle = K_BIT;
    CHECK(panel_on(0x0001u));
    g_throttle = K_BIT | 0x0001u;
    rig_pass();
    CHECK_EQ(ports_on() & 0x0001u, 0u);
}

TEST_CASE(enters_on_waits_for_the_targets_own_charge_to_fall)
{
    up();
    g_throttle = 0u;                    /* the panel powers the ESC first */
    CHECK(panel_on(K_BIT));
    g_f.port_tau_ms = 400.0;            /* the ESC's input capacitance */
    rig_run(50u);
    open_target(2u);
    /* ENTER's OFF leaves the ESC's charge on port k: the BEC check reads
     * it, and ENTER's ON waits until a reading falls under 500mV. */
    bool seen = false;
    (void)cmd(LINK_ESC_OP_ENTER);
    for (unsigned t = 0u; entering() && t < 20000u; ++t) {
        both(true, false);
        seen = seen || (ctl().bec & K_BIT) != 0u;
    }
    CHECK(seen);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    CHECK(flag(LINK_EW_F_SUPPLY));
    CHECK_EQ(ports_driven(), K_BIT);
    CHECK_EQ(pw_reg(LINK_PW_BEC), 0u);
}

TEST_CASE(a_charge_held_past_3000ms_ends_enter_with_supply)
{
    up();
    g_throttle = 0u;
    CHECK(panel_on(K_BIT));
    g_f.port_tau_ms = 60000.0;          /* a charge that barely falls */
    rig_run(50u);
    open_target(2u);
    g_f.port_ever[K] = false;
    (void)cmd(LINK_ESC_OP_ENTER);
    for (unsigned t = 0u; entering() && t < 20000u; ++t) {
        both(true, false);
    }
    CHECK_EQ(result(), LINK_ESC_RESULT_SUPPLY);
    CHECK(!flag(LINK_EW_F_SUPPLY));
    CHECK(!g_f.port_ever[K]);
    CHECK_EQ(pw_reg(LINK_PW_REASON), (unsigned)RSN9_R_PORT_LIVE);
    CHECK_EQ(pw_reg(LINK_PW_BEC), K_BIT);
}

TEST_CASE(a_battery_plugged_into_the_target_mid_session_refuses_the_on)
{
    up();
    g_throttle = 0u;
    CHECK(panel_on(0x0001u));
    open_target(2u);
    rail_tell_pages(false, esc_port_supply_hold(&g_p), false, false, false,
                    false);
    CHECK(g_rail.held);
    /* The ESC's battery plugged in: its BEC drives port k, off. */
    g_f.port_force[K] = 5500.0;
    g_f.port_ever[K] = false;
    for (unsigned i = 0u; i < 3u * RSN9_BEC_MS; ++i) {
        both(true, false);
    }
    CHECK_EQ(pw_reg(LINK_PW_BEC), K_BIT);       /* shown while held */
    CHECK(g_pw.bec != 0u);                      /* rsn_esc_refused() */
    (void)cmd(LINK_ESC_OP_ENTER);
    for (unsigned t = 0u; entering() && t < 20000u; ++t) {
        both(true, false);
    }
    CHECK_EQ(result(), LINK_ESC_RESULT_SUPPLY);
    CHECK(!flag(LINK_EW_F_SUPPLY));
    for (unsigned i = 0u; i < 500u; ++i) {
        both(true, false);
    }
    CHECK(!g_f.port_ever[K]);                   /* never closed onto it */
    CHECK_EQ(pw_reg(LINK_PW_BEC), K_BIT);
}

/* iomcu_rsn9.c's session_port() with no programming port held and S2's
 * output last asked for: a KST ENTER on S2 refused after asking its pin. */
static int session_port_s2_asked(void)
{
    return rsn9_glue_session_port(NULL, 0u, 0u, esc_port_target_pins(&g_p),
                                  1, outbind_roles((uint16_t)OUTBIND_BOARD_RSN9));
}

TEST_CASE(the_targets_output_stands_in_stopping_and_not_back)
{
    const outbind_roles_t *r = outbind_roles((uint16_t)OUTBIND_BOARD_RSN9);
    /* STOPPING: the line holds no pin yet. */
    up();
    g.pin[0][2] = r->out[K];
    g_throttle = K_BIT | 0x0002u;
    stage_defaults(2u);
    (void)stage();
    pass();
    (void)cmd(LINK_ESC_OP_OPEN);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_STOPPING);
    CHECK_EQ(esc_port_pins(&g_p), 0u);
    CHECK_EQ(session_port_s2_asked(), K);
    prog_rail_port(&g_rail, session_port_s2_asked());
    g_esc_held = esc_port_supply_hold(&g_p);
    CHECK_EQ(rig_throttles(), 0x0002u);
    /* NOT_BACK: the line let the pin go, the output did not take it. */
    up();
    g.pin[0][2] = r->out[K];
    g_throttle = K_BIT | 0x0002u;
    open_target(2u);
    g.give_refused = true;
    CHECK_EQ(cmd(LINK_ESC_OP_CLOSE), 0u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_NOT_BACK);
    CHECK_EQ(esc_port_pins(&g_p), 0u);
    CHECK_EQ(session_port_s2_asked(), K);
    prog_rail_port(&g_rail, session_port_s2_asked());
    g_esc_held = esc_port_supply_hold(&g_p);
    CHECK_EQ(rig_throttles(), 0x0002u);
}

int main(void)
{
    RUN(enter_starts_the_rail_and_powers_port_k);
    RUN(a_stop_switches_port_k_off_in_its_pass);
    RUN(enter_is_refused_before_anything_on_a_board_without_switches);
    RUN(an_on_the_controller_refuses_ends_enter_with_supply);
    RUN(a_failsafe_in_f8_and_a_lost_heartbeat_after_it_still_stop);
    RUN(another_throttle_output_still_refuses_the_on);
    RUN(enters_on_waits_for_the_targets_own_charge_to_fall);
    RUN(a_charge_held_past_3000ms_ends_enter_with_supply);
    RUN(a_battery_plugged_into_the_target_mid_session_refuses_the_on);
    RUN(the_targets_output_stands_in_stopping_and_not_back);
    return test_summary("rsn9_prog_esc");
}
