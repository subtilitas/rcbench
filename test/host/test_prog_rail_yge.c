/**
 * @file
 * @brief A YGE session on board 3's common rail: the YGE_PROG page of
 *         shared/outputs/yge_port.c on the simulated ESC of oy_sim.h, its
 *         supply the PD mini through the port's switch (prog_rail.h), as
 *         firmware/iomcu/src/iomcu_yge.c and iomcu_rsn.c hook it there
 *         (rsn_prog_view(), rsn_prog_set(), rsn_prog_tell(), rsn_pass()).
 *
 * The ESC has power while the session's view reads on, and starts from cold
 * when it gets it.
 *
 *
 * Under test: the port's output a throttle (a DShot function or a
 * THROTTLE-role channel), and ENTER reaching READY with port k on at the
 * staged voltage and the ESC taken over, port k staying on through the
 * per-pass throttle hold; the panel's PORT_WANT without the session's bit,
 * and its RAIL 0, during a YGE write held until the write ends
 * (yge_port_writing() is a write to the ESC's memory), port k off once it
 * has ended.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_port_rig.h"
#include "prog_rail_rig.h"
#include "link_pages_power.h"
#include "link_pages_yge.h"

#define K     4          /* the port's output, S5 */
#define K_BIT 0x0010u

/* ports_tell_supply() and rsn_prog_tell(): the SUPPLY page and the rail
 * told of the session's hold and write; a pending ON judged now. */
static void tell(void)
{
    const bool held = yge_port_supply_hold(&g_p);
    g_yge_pin = (yge_port_quiet_mask(&g_p) & 1u) != 0u ? g.pin[0]
                                                      : (uint8_t)PROG_PORT_NO_PIN;
    const bool writing = yge_port_writing(&g_p);
    prog_rail_port(&g_rail, rig_session_port());    /* rsn_prog_tell() */
    g_esc_held = held;
    supply_page_hold(&g_sp, held);
    supply_page_port_writes(&g_sp, writing);
    rig_ctx();
    rail_tell(held, writing);
}

static void b3_supply(void *ctx, supply_port_view_t *out)
{
    (void)ctx;
    rail_view(out);
    g.v = *out;                 /* the ESC's power follows the view */
}

static bool b3_supply_set(void *ctx, bool on, uint16_t mv, uint16_t ma)
{
    (void)ctx;
    if (on) {
        g.ons++;
        g.on_mv = mv;
    } else {
        g.offs++;
    }
    tell();
    const bool taken = rail_set(on, mv, ma);
    rail_view(&g.v);
    esc_follow_power();
    return taken;
}

/* The page with its supply on the rail, the switches fitted, the PD mini
 * off, the panel's S1 and S2 on; the port's output a throttle. */
static void up(void)
{
    rig_up();
    g_p.hw.supply = b3_supply;
    g_p.hw.supply_set = b3_supply_set;
    rig_start(true, K, false);
    g.pin[0] = (uint8_t)RSN_PIN_OUT(K);        /* port 0 on S5 */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(pw_write(LINK_PW_PORT_WANT, 0x0003u, 0u), 0u);
    g_throttle = K_BIT;
}

/* 1ms as main.c runs it on board 3: rsn_pass()'s throttle hold, the page's
 * step, the session told, the SUPPLY page and the module. */
static void both(void)
{
    (void)power_hold(&g_pw, rig_throttles());
    pass();
    tell();
    sp_pass(true);
    ++g_rnow;
    rail_view(&g.v);
    esc_follow_power();
}

static void run_while_b3(link_yge_state_t st, unsigned ms)
{
    for (unsigned i = 0u; i < ms && yge_port_state(&g_p) == st; ++i) {
        both();
    }
}

/* ENTER as staged, to READY or the end of it. */
static void enter_b3(void)
{
    (void)cmd(LINK_YGE_OP_ENTER);
    run_while_b3(LINK_YGE_POWER_OFF, 5000u);
    run_while_b3(LINK_YGE_POWER_ON, 5000u);
    run_while_b3(LINK_YGE_RUN, 30000u);
}

TEST_CASE(enter_on_a_throttle_port_reaches_ready)
{
    up();
    open_port(0u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_OPEN);
    enter_b3();
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    CHECK(flag(LINK_YP_F_SUPPLY));
    CHECK_EQ(ports_on() & K_BIT, K_BIT);
    CHECK(g.powered);
    for (unsigned i = 0u; i < 2000u; ++i) {
        both();
    }
    CHECK_EQ(ports_on() & K_BIT, K_BIT);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    /* CLOSE: port k off, a throttle again. */
    CHECK_EQ(cmd(LINK_YGE_OP_CLOSE), 0u);
    both();
    both();
    CHECK_EQ(ports_on() & K_BIT, 0u);
    CHECK(!g.powered);
    CHECK_EQ(g_rctx.power.throttle, K_BIT);
}

/* Ready, the table read, a write started. */
static void write_started(void)
{
    up();
    open_port(0u);
    enter_b3();
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    (void)cmd(LINK_YGE_OP_READ);
    for (int i = 0; i < 30000 && yge_port_state(&g_p) == LINK_YGE_RUN; ++i) {
        both();
    }
    draft_of(21u, 13u);
    (void)write_table(g_draft);
    for (int i = 0; i < 20000 && !yge_port_writing(&g_p); ++i) {
        both();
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
                          g_rnow), 0u);
        both();
        CHECK_EQ(ports_on(), K_BIT);            /* held for the write */
        CHECK(g.powered);
        for (int i = 0; i < 20000 && yge_port_writing(&g_p); ++i) {
            both();
            if (yge_port_writing(&g_p)) {
                CHECK_EQ(ports_on(), K_BIT);
            }
        }
        CHECK(!yge_port_writing(&g_p));
        CHECK_EQ(result(), LINK_YGE_RESULT_DONE);
        CHECK_EQ(sim.table[21], 13u);
        both();
        both();
        CHECK_EQ(ports_on(), 0u);               /* off once it ended */
    }
}

int main(void)
{
    RUN(enter_on_a_throttle_port_reaches_ready);
    RUN(the_panels_off_during_a_yge_write_waits_for_it);
    return test_summary("prog_rail_yge");
}
