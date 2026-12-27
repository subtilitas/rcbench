/**
 * @file
 * @brief POWER's PORT_SET and PORT_CLR on board 3 (prog_rail_page_write(),
 *         shared/outputs/prog_rail.c) over the prog_rail bench: each new bit
 *         judged as a PORT_WANT write of the page as it reads with the bits
 *         added, the whole write taken or refused; a clear always taken, a
 *         session's claimed bit cleared as the panel's OFF, a port held on for
 *         a write held as for any OFF; RAIL 0 still switching every port off.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_pages_power.h"

#include "prog_rail_rig.h"

#define K     4          /* the session's port, S5 */
#define K_BIT 0x0010u

/* A PORT_SET or PORT_CLR write as power_page_wr() takes it. */
static uint8_t bits_write(unsigned reg, uint16_t bits, uint32_t now)
{
    rig_ctx();
    return prog_rail_page_write(&g_rail, &g_pw, (uint8_t)reg, 1u, &bits, &g_rctx, now);
}

/* A window with every port off and S3 at 5000mV: a source on S3. */
static void bec_on_s3(void)
{
    int32_t v[LINK_PW_PORTS];
    memset(v, 0, sizeof(v));
    v[2] = 5000;
    (void)power_window(&g_pw, 0u, 1u, v, LINK_PW_PORT_ALL, RAIL_MV);
}

TEST_CASE(port_set_adds_bits_and_port_clr_clears_them)
{
    rig_start(true, K, true);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0003u, 0u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0003u);
    CHECK_EQ(ports_on(), 0x0003u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0100u, 0u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0103u);
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, 0x0001u, 0u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0102u);
    CHECK_EQ(ports_on(), 0x0102u);
    /* Both read 0. */
    CHECK_EQ(pw_reg(LINK_PW_PORT_SET), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_CLR), 0u);
    /* Alone, one register, ports 1 to 9 only. */
    const uint16_t two[2] = { 1u, 1u };
    CHECK_EQ(prog_rail_page_write(&g_rail, &g_pw, LINK_PW_PORT_SET, 2u, two, &g_rctx, 0u),
             (uint8_t)LINK_NACK_BAD_RANGE);
    CHECK_EQ(prog_rail_page_write(&g_rail, &g_pw, 12u, 2u, two, &g_rctx, 0u),
             (uint8_t)LINK_NACK_BAD_RANGE);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0200u, 0u), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, 0x8000u, 0u), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0102u);
    /* Registers 6 to 12 are no write on board 3. */
    const uint16_t mv = 5000u;
    CHECK_EQ(prog_rail_page_write(&g_rail, &g_pw, LINK_PW_RAIL_MV, 1u, &mv, &g_rctx, 0u),
             (uint8_t)LINK_NACK_BAD_RANGE);
}

TEST_CASE(a_new_bit_meets_every_rule_and_the_write_is_all_or_nothing)
{
    rig_start(true, K, true);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0001u, 0u), 0u);
    /* A throttle on S2: S2 with S3 refused, S3 not taken either. */
    g_throttle = 0x0002u;
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0006u, 0u), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0001u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0004u, 0u), 0u);
    g_throttle = 0u;
    /* No heartbeat: NOT_ARMED; a clear is taken all the same. */
    g_rctx.power.beat_alive = false;
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0008u, 0u), (uint8_t)LINK_NACK_NOT_ARMED);
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, 0x0004u, 0u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0001u);
    g_rctx.power.beat_alive = true;
    /* A bit already set is no new bit. */
    g_throttle = 0x0001u;
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0001u, 0u), 0u);
    g_throttle = 0u;
}

TEST_CASE(a_bec_port_is_refused_and_a_clear_with_it_wanted_is_taken)
{
    rig_start(true, K, true);
    bec_on_s3();
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0001u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0004u, 0u), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0006u, 0u), (uint8_t)LINK_NACK_BAD_VALUE);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0001u);
    /* S3 wanted with the rail off, then the rail on refused: a clear of S1
     * is still taken. */
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0004u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, 0x0001u, 0u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0004u);
}

TEST_CASE(the_sessions_claimed_bit_is_kept_by_a_set_and_cleared_as_an_off)
{
    rig_start(true, K, true);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0003u, 0u), 0u);
    g_rnow = 0u;
    rail_tell(true, false);
    CHECK(rail_on(RAIL_MV, 1000u));
    CHECK_EQ(prog_rail_claim(&g_rail), K_BIT);
    CHECK_EQ(prog_rail_shown(&g_rail, &g_pw), 0x0003u | K_BIT);
    /* A SET of another port keeps the session's port as it is. */
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0100u, 0u), 0u);
    CHECK(!g_rail.sticky);
    CHECK((ports_on() & K_BIT) != 0u);
    CHECK_EQ(ports_on(), 0x0103u | K_BIT);
    /* A CLR of another port too. */
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, 0x0100u, 0u), 0u);
    CHECK(!g_rail.sticky);
    CHECK_EQ(ports_on(), 0x0003u | K_BIT);
    /* A CLR of its bit: the panel's OFF of port k, standing. */
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, K_BIT, 0u), 0u);
    CHECK(g_rail.sticky);
    CHECK_EQ(ports_on(), 0x0003u);
    CHECK_EQ(prog_rail_claim(&g_rail), 0u);
}

TEST_CASE(a_clear_during_a_write_holds_port_k_until_it_ends)
{
    rig_start(true, K, true);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0003u, 0u), 0u);
    g_rnow = 1000u;
    rail_tell(true, false);
    CHECK(rail_on(RAIL_MV, 1000u));
    g_rnow = 1000u;
    rail_tell(true, true);                     /* the session writes */
    CHECK_EQ(bits_write(LINK_PW_PORT_CLR, (uint16_t)(0x0001u | K_BIT), 1000u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x0002u);
    CHECK_EQ(ports_on(), 0x0002u | K_BIT);     /* held for the write */
    g_rnow = 1700u;
    rail_tell(true, false);                    /* the write ended */
    CHECK_EQ(ports_on(), 0x0002u);
}

TEST_CASE(rail_0_still_switches_every_port_off_and_a_set_does_not_start_it)
{
    rig_start(true, K, true);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0007u, 0u), 0u);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 0u, 0u), 0u);
    CHECK_EQ(ports_on(), 0u);
    CHECK_EQ(bits_write(LINK_PW_PORT_SET, 0x0008u, 0u), 0u);
    CHECK_EQ(pw_reg(LINK_PW_RAIL), 0u);
    CHECK_EQ(ports_on(), 0u);
    CHECK_EQ(pw_reg(LINK_PW_PORT_WANT), 0x000Fu);
    CHECK_EQ(pw_write(LINK_PW_RAIL, 1u, 0u), 0u);
    CHECK_EQ(ports_on(), 0x000Fu);
}

int main(void)
{
    RUN(port_set_adds_bits_and_port_clr_clears_them);
    RUN(a_new_bit_meets_every_rule_and_the_write_is_all_or_nothing);
    RUN(a_bec_port_is_refused_and_a_clear_with_it_wanted_is_taken);
    RUN(the_sessions_claimed_bit_is_kept_by_a_set_and_cleared_as_an_off);
    RUN(a_clear_during_a_write_holds_port_k_until_it_ends);
    RUN(rail_0_still_switches_every_port_off_and_a_set_does_not_start_it);
    return test_summary("prog_rail_bits");
}
