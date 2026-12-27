/**
 * @file
 * @brief POWER's PORT_SET and PORT_CLR on board 4 (rsn9_glue_page_wr(),
 *         shared/rsn9/rsn9_glue.c) on the board model: a set judged by the
 *         glue's own rules for a new PORT_WANT bit (a port the check found no
 *         switch on, a BEC, the heartbeat, a throttle) and taken or refused as
 *         a whole; a clear always taken, a session's claimed bit cleared as the
 *         panel's OFF, held for a running write; RAIL 0 still switching every
 *         port off.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_pages_power.h"

#include "rsn9_prog_rig.h"

#define K     4          /* the session's port, S5 */
#define K_BIT 0x0010u

/* The session holds the port and writes when @p writing. */
static void hold(bool writing)
{
    rail_tell(true, writing);
}

TEST_CASE(port_set_and_port_clr_switch_single_ports)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0006u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0007u);
    rig_run(20u);
    CHECK_EQ(ports_driven(), 0x0007u);
    CHECK_EQ(pw_write(LINK_PW_PORT_CLR, 0x0002u, g_f.now), 0u);
    rig_run(5u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0005u);
    CHECK_EQ(ports_driven(), 0x0005u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_SET), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_CLR), 0u);
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0400u, g_f.now), (uint8_t)LINK_NACK_BAD_VALUE);
    const uint16_t two[2] = { 1u, 1u };
    const rsn9_glue_in_t in = rig_now();
    CHECK_EQ(rsn9_glue_page_wr(&g_n, &in, LINK_PW_PORT_SET, 2u, two, g_f.now),
             (uint8_t)LINK_NACK_BAD_RANGE);
    CHECK_EQ(rsn9_glue_page_wr(&g_n, &in, LINK_PW_CHECK, 2u, two, g_f.now),
             (uint8_t)LINK_NACK_BAD_RANGE);
}

TEST_CASE(a_set_is_judged_as_a_new_bit_and_taken_as_a_whole)
{
    rig_start(K);
    g_f.sw_present[2] = false;                 /* S3's switch missing */
    CHECK(panel_on(0x0001u));
    /* S2 with S3: S3 refused, S2 not taken either. */
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0006u, g_f.now), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(g_kept, RSN9_R_PORT_MISSING);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0001u);
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0002u, g_f.now), 0u);
    /* A throttle on S4. */
    g_throttle = 0x0008u;
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0008u, g_f.now), (uint8_t)LINK_NACK_BAD_VALUE);
    g_throttle = 0u;
    /* No heartbeat. */
    g_rctx.power.beat_alive = false;
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0008u, g_f.now), (uint8_t)LINK_NACK_NOT_ARMED);
    CHECK_EQ(pw_write(LINK_PW_PORT_CLR, 0x0002u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0001u);
}

TEST_CASE(a_bec_port_is_refused_by_a_set)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    g_pw.bec = 0x0004u;                        /* a source on S3 */
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0004u, g_f.now), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0001u);
}

TEST_CASE(the_claimed_bit_is_kept_by_a_set_and_its_clear_is_the_panels_off)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    hold(false);
    CHECK(rail_on(RAIL_MV));
    CHECK_EQ(prog_rail_claim(&g_rail), K_BIT);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0003u | K_BIT);
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0100u, g_f.now), 0u);
    rig_run(20u);
    CHECK(!g_rail.sticky);
    CHECK_EQ(ports_driven(), 0x0103u | K_BIT);
    CHECK_EQ(pw_write(LINK_PW_PORT_CLR, 0x0100u, g_f.now), 0u);
    rig_run(5u);
    CHECK(!g_rail.sticky);
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);
    /* Its bit cleared during a write: held to the write's end, then off,
     * and the session's own ON refused until it lets go. */
    hold(true);
    CHECK_EQ(pw_write(LINK_PW_PORT_CLR, K_BIT, g_f.now), 0u);
    CHECK(g_rail.sticky);
    rig_run(5u);
    CHECK_EQ(ports_driven(), 0x0003u | K_BIT);
    g_prog_wr = false;
    rig_pass();
    CHECK_EQ(ports_driven(), 0x0003u);
    CHECK(!rail_set(true, RAIL_MV));
}

TEST_CASE(rail_0_still_switches_every_port_off)
{
    rig_start(K);
    CHECK(panel_on(0x0003u));
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, g_f.now), 0u);
    rig_run(50u);
    CHECK_EQ(ports_driven(), 0u);
    CHECK_EQ(pw_write(LINK_PW_PORT_SET, 0x0004u, g_f.now), 0u);
    rig_run(50u);
    CHECK_EQ(ports_driven(), 0u);
    CHECK_EQ(pw_reg(LINK_PW_RAIL), 0u);
}

/** @brief RAIL_MA (4.49) reads the converter's current limit as the
 *  controller wrote it, and refuses every write, alone or in a run. */
TEST_CASE(rail_ma_reads_the_converters_limit_and_refuses_writes)
{
    rig_start(K);
    CHECK(panel_on(0x0001u));
    rig_run(20u);
    const uint16_t ilim = ctl().ilim_ma;
    CHECK(ilim >= 500u);
    CHECK(ilim <= RSN9_ILIM_PACK_MA);
    CHECK_EQ(pw_reg(LINK_PW_RAIL_MA), ilim);
    uint16_t all[LINK_PW_COUNT_MA];
    rsn9_glue_page_rd(&g_n, 0u, 0u, LINK_PW_COUNT_MA, all);
    CHECK_EQ(all[LINK_PW_RAIL_MA], ilim);
    CHECK_EQ(all[LINK_PW_PORT_SET], 0u);
    CHECK_EQ(all[LINK_PW_PORT_CLR], 0u);
    CHECK_EQ(pw_write(LINK_PW_RAIL_MA, 1000u, g_f.now), LINK_NACK_READ_ONLY);
    CHECK_EQ(pw_reg(LINK_PW_RAIL_MA), ilim);
    const uint16_t two[2] = { 0u, 1000u };
    CHECK_EQ(rsn9_glue_page_wr(&g_n, &(rsn9_glue_in_t){ 0 }, LINK_PW_PORT_CLR, 2u, two,
                               g_f.now), LINK_NACK_READ_ONLY);
    /* A write across RAIL_MA and CRIT_MA 0: READ_ONLY, nothing taken. */
    CHECK_EQ(rsn9_glue_page_wr(&g_n, &(rsn9_glue_in_t){ 0 }, LINK_PW_RAIL_MA, 2u,
                               (const uint16_t[2]){ 0u, 1000u }, g_f.now),
             LINK_NACK_READ_ONLY);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(0)), 4000u);
    /* Past the page: 0. */
    CHECK_EQ(pw_reg(LINK_PW_COUNT_CRIT), 0u);
}

/** @brief CRIT_MA k (4.49): 4000 at the start, 0 or 100 to 4000 taken whole,
 *  0 back to 4000, the rest BAD_VALUE, past port 8 BAD_RANGE; the
 *  controller and the session's view take the value. */
TEST_CASE(crit_ma_sets_each_ports_critical_limit_in_range)
{
    rig_start(K);
    for (unsigned k = 0; k < 9u; ++k) {
        CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(k)), 4000u);
    }
    CHECK_EQ(pw_write(LINK_PW_CRIT_MA(K), 1500u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(K)), 1500u);
    CHECK_EQ(ctl().crit_ma[K], 1500u);
    supply_port_view_t pv;
    rail_view(&pv);
    CHECK_EQ(pv.set_ma, 1500u);   /* the session's port */
    CHECK_EQ(pw_write(LINK_PW_CRIT_MA(K), 99u, g_f.now), LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_write(LINK_PW_CRIT_MA(K), 4001u, g_f.now), LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(K)), 1500u);
    CHECK_EQ(pw_write(LINK_PW_CRIT_MA(0), 100u, g_f.now), 0u);
    CHECK_EQ(pw_write(LINK_PW_CRIT_MA(8), 4000u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(0)), 100u);
    CHECK_EQ(pw_write(LINK_PW_CRIT_MA(0), 0u, g_f.now), 0u);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(0)), 4000u);
    /* Whole or nothing: the second value refused keeps the first. */
    const uint16_t two[2] = { 700u, 50u };
    CHECK_EQ(rsn9_glue_page_wr(&g_n, &(rsn9_glue_in_t){ 0 }, LINK_PW_CRIT_MA(1), 2u,
                               two, g_f.now), LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(1)), 4000u);
    const uint16_t past[2] = { 700u, 700u };
    CHECK_EQ(rsn9_glue_page_wr(&g_n, &(rsn9_glue_in_t){ 0 }, LINK_PW_CRIT_MA(8), 2u,
                               past, g_f.now), LINK_NACK_BAD_RANGE);
    CHECK_EQ(pw_reg(LINK_PW_CRIT_MA(8)), 4000u);
}

int main(void)
{
    RUN(port_set_and_port_clr_switch_single_ports);
    RUN(a_set_is_judged_as_a_new_bit_and_taken_as_a_whole);
    RUN(a_bec_port_is_refused_by_a_set);
    RUN(the_claimed_bit_is_kept_by_a_set_and_its_clear_is_the_panels_off);
    RUN(rail_0_still_switches_every_port_off);
    RUN(rail_ma_reads_the_converters_limit_and_refuses_writes);
    RUN(crit_ma_sets_each_ports_critical_limit_in_range);
    return test_summary("rsn9_portbits");
}
