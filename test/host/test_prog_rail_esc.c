/*
 * An ESC wire session on board 3's common rail: the ESC_WIRE page of
 * shared/outputs/esc_port.c on the simulated ESC of ew_sim.h, its supply
 * the PD mini through the target's port switch (prog_rail.h), as
 * firmware/iomcu/src/iomcu_esc.c and iomcu_rsn.c hook it there
 * (rsn_prog_view(), rsn_prog_set(), rsn_prog_tell(), rsn_pass()).  The
 * ESC loses its power when port k goes off.
 *
 * Under test: the target's output is a throttle (esc_port_slot_pin() takes
 * no other slot), and ENTER with switched power reaches READY with port k
 * on at the staged voltage, port k staying on through 2000 passes of the
 * per-pass throttle hold while the session holds it; CLOSE switching port
 * k off, after which the target is a throttle again and the panel's
 * PORT_WANT bit for it is refused; another throttle output refused to the
 * panel and held off each pass while the session holds the target; in
 * STOPPING and in NOT_BACK, with a KST ENTER on another throttle output
 * refused after asking that output's pin (the firmware's s_asked_k), the
 * exclusion still the target's alone: the other output stays a throttle,
 * its PORT_WANT bit refused and its port held off.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_port_rig.h"
#include "prog_rail_rig.h"

#define K     4          /* the target's port, S5 */
#define K_BIT 0x0010u

static bool g_k_was;

/* ports_tell_supply() and rsn_prog_tell(): the SUPPLY page and the rail
 * told of the session's hold and write; a pending ON judged now. */
static void tell(void)
{
    const bool held = esc_port_supply_hold(&g_p);
    g_esc_held = held;
    g_esc_pins = esc_port_target_pins(&g_p);
    prog_rail_port(&g_rail, rig_session_port());    /* rsn_prog_tell() */
    supply_page_hold(&g_sp, held);
    supply_page_port_writes(&g_sp,
                            supply_page_session_writes(false,
                                                       esc_port_writing(&g_p),
                                                       false));
    rig_ctx();
    rail_tell(held, supply_page_session_writes(false, esc_port_writing(&g_p),
                                               false));
}

static void b3_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    rail_view(out);
}

static bool b3_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    tell();
    return rail_set(on, mv, ma);
}

/* The page with its supply on the rail, the switches fitted, the PD mini
 * off; the target's output a throttle. */
static void up(void)
{
    up_am_rig();
    g_p.hw.supply = b3_supply;
    g_p.hw.supply_set = b3_supply_set;
    rig_start(true, K, false);
    g.pin[0][2] = (uint8_t)RSN_PIN_OUT(K);     /* slot 2 on S5 */
    g_throttle = K_BIT;
    g_k_was = false;
}

/* 1ms as main.c runs it on board 3: rsn_pass()'s throttle hold, the page's
 * two steps, the session told, the SUPPLY page and the module. */
static void both(void)
{
    (void)power_hold(&g_pw, rig_throttles());
    pass();
    pass();
    tell();
    sp_pass(true);
    ++g_rnow;
    const bool k = (ports_on() & K_BIT) != 0u;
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

/* ENTER as staged, to READY or the end of it. */
static void enter_b3(void)
{
    (void)cmd(LINK_ESC_OP_ENTER);
    for (unsigned t = 0u; entering() && t < 20000u; ++t) {
        both();
    }
}

TEST_CASE(enter_on_a_throttle_target_reaches_ready)
{
    up();
    open_target(2u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
    tell();
    CHECK(g_rail.held);
    /* While held, the target is no throttle to the rules. */
    CHECK_EQ(g_rctx.power.throttle, 0u);
    enter_b3();
    CHECK_EQ(result(), LINK_ESC_RESULT_DONE);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    CHECK(flag(LINK_EW_F_SUPPLY));
    CHECK(flag(LINK_EW_F_IN_MODE));
    CHECK_EQ(ports_on(), K_BIT);
    CHECK_EQ(g_pd.want_mv, 7400u);
    /* The per-pass hold leaves the held target on. */
    for (unsigned i = 0u; i < 2000u; ++i) {
        both();
    }
    CHECK_EQ(ports_on(), K_BIT);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    /* CLOSE: port k off; the target is a throttle again. */
    CHECK_EQ(cmd(LINK_ESC_OP_CLOSE), 0u);
    both();
    both();
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK(!g_rail.held);
    CHECK_EQ(ports_on() & K_BIT, 0u);
    CHECK_EQ(g_rctx.power.throttle, K_BIT);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, K_BIT, g_rnow),
             (uint8_t)LINK_NACK_BAD_VALUE);
}

TEST_CASE(another_throttle_output_keeps_the_interlock)
{
    up();
    g_throttle = 0u;
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0001u, 0u), 0u);
    g_throttle = K_BIT | 0x0001u;
    open_target(2u);
    tell();
    CHECK_EQ(g_rctx.power.throttle, 0x0001u);
    /* S1 became a throttle: off in the next pass, its bit refused. */
    both();
    CHECK_EQ(ports_on() & 0x0001u, 0u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0001u, g_rnow),
             (uint8_t)LINK_NACK_BAD_VALUE);
}

/* A KST ENTER on S2 (port 1) refused after asking its pin: the firmware's
 * session_port() fell back to that output before (s_asked_k). */
#define K2     1
#define K2_BIT 0x0002u

/* S2's throttle stays one while the ESC session holds S5. */
static void s2_keeps_the_interlock(void)
{
    g_asked_k = K2;             /* the pin a refused KST ENTER asked */
    tell();
    CHECK_EQ(g_rail.port, K);   /* the session's output stays S5 */
    CHECK_EQ(rig_throttles(), K2_BIT);
    CHECK_EQ(g_rctx.power.throttle, K2_BIT);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, K2_BIT, g_rnow),
             (uint8_t)LINK_NACK_BAD_VALUE);
    both();
    CHECK_EQ(ports_on() & K2_BIT, 0u);
}

TEST_CASE(a_stale_asked_pin_does_not_move_the_exclusion)
{
    /* STOPPING: the line has no pin yet (esc_port_pins() 0). */
    up();
    g_throttle = K_BIT | K2_BIT;
    stage_defaults(2u);
    (void)stage();
    pass();
    (void)cmd(LINK_ESC_OP_OPEN);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_STOPPING);
    CHECK_EQ(esc_port_pins(&g_p), 0u);
    s2_keeps_the_interlock();
    /* NOT_BACK: the line let the pin go, the output did not take it. */
    up();
    g_throttle = K_BIT | K2_BIT;
    open_target(2u);
    g.give_refused = true;
    CHECK_EQ(cmd(LINK_ESC_OP_CLOSE), 0u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_NOT_BACK);
    CHECK_EQ(esc_port_pins(&g_p), 0u);
    CHECK(esc_port_supply_hold(&g_p));
    s2_keeps_the_interlock();
    /* The target alone is no throttle while held. */
    CHECK_EQ(g_rctx.power.throttle & K_BIT, 0u);
}

int main(void)
{
    RUN(enter_on_a_throttle_target_reaches_ready);
    RUN(another_throttle_output_keeps_the_interlock);
    RUN(a_stale_asked_pin_does_not_move_the_exclusion);
    return test_summary("prog_rail_esc");
}
