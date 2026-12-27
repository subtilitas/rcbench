/**
 * @file
 * @brief The node core's power decisions (shared/ncore/ncore_policy.c).
 *
 * The failures this is about: a divider of another board read with the
 * C6's ratio, a board on USB switched off or put to sleep although
 * switching off leaves it running, a policy that never sleeps sleeping
 * anyway, and a latch released on USB taken for a dark board.  The C6's
 * own rules stay under test_node_policy through node_policy.c.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "ncore_policy.h"

#include <stdint.h>

/** A board with a latch, USB that holds it and no idle sleep. */
static const ncore_policy_cfg_t k_latch = {
    .idle_ms = 0u,
    .off_mv = NCORE_BAT_OFF_MV,
    .upd_off_mv = NCORE_UPD_OFF_MV,
    .off_reads = NCORE_OFF_READS,
    .usb_holds = true,
};

/** Inputs with nothing holding the node and a cell at @p mv. */
static ncore_inputs_t idle(uint32_t now_ms, uint16_t mv, bool usb)
{
    ncore_inputs_t in = { now_ms, false, false, false, mv, false, usb };
    return in;
}

TEST_CASE(each_board_reads_its_cell_through_its_own_divider)
{
    CHECK_EQ(ncore_bat_mv(2000u, 400u, 200u), 4000u);  /* C6: 200k over 200k */
    CHECK_EQ(ncore_bat_mv(2000u, 2u, 1u), 4000u);      /* ES3C28P, K518: 2 */
    CHECK_EQ(ncore_bat_mv(1400u, 3u, 1u), 4200u);      /* 1.85: 200k over 100k */
    CHECK_EQ(ncore_bat_mv(1400u, 300u, 100u), 4200u);
    CHECK_EQ(ncore_bat_mv(2800u, 3u, 2u), 4200u);      /* a ratio of 1.5 */
    CHECK_EQ(ncore_bat_mv(1333u, 3u, 1u), 3999u);      /* rounds down */
    CHECK_EQ(ncore_bat_mv(40000u, 2u, 1u), NCORE_BAT_ERR - 1u);
    CHECK_EQ(ncore_bat_mv(UINT32_MAX, UINT32_MAX, 1u), NCORE_BAT_ERR - 1u);
    CHECK_EQ(ncore_bat_mv(1000u, 2u, 0u), NCORE_BAT_ERR);
}

TEST_CASE(the_cell_state_has_its_bounds)
{
    CHECK_EQ(ncore_cell(NCORE_BAT_ERR), NCORE_CELL_ERR);
    CHECK_EQ(ncore_cell(0u), NCORE_CELL_NONE);
    CHECK_EQ(ncore_cell(NCORE_BAT_NONE_MV - 1u), NCORE_CELL_NONE);
    CHECK_EQ(ncore_cell(NCORE_BAT_NONE_MV), NCORE_CELL_LOW);
    CHECK_EQ(ncore_cell(NCORE_BAT_LOW_MV - 1u), NCORE_CELL_LOW);
    CHECK_EQ(ncore_cell(NCORE_BAT_LOW_MV), NCORE_CELL_OK);
}

TEST_CASE(a_latch_board_on_usb_neither_sleeps_nor_switches_off)
{
    ncore_policy_t p;
    ncore_policy_init(&p, 0u, 0u);
    for (uint32_t k = 0u; k < 10u; ++k) {
        ncore_inputs_t in = idle(k * 1000u, 3200u, true);
        CHECK_EQ(ncore_policy_step(&p, &k_latch, &in), NCORE_RUN);
    }
    CHECK_EQ(p.low_reads, NCORE_OFF_READS);   /* counted, held by USB */
    ncore_inputs_t off_usb = idle(11000u, 3200u, false);
    CHECK_EQ(ncore_policy_step(&p, &k_latch, &off_usb), NCORE_OFF);
}

TEST_CASE(a_latch_board_on_its_cell_switches_off_at_the_third_low_reading)
{
    ncore_policy_t p;
    ncore_policy_init(&p, 0u, 0u);
    ncore_inputs_t in = idle(0u, 3299u, false);
    CHECK_EQ(ncore_policy_step(&p, &k_latch, &in), NCORE_RUN);
    CHECK_EQ(ncore_policy_step(&p, &k_latch, &in), NCORE_RUN);
    CHECK_EQ(ncore_policy_step(&p, &k_latch, &in), NCORE_OFF);
    ncore_policy_init(&p, 0u, 0u);
    in.bat_mv = 3300u;                        /* at the threshold: not low */
    for (int k = 0; k < 5; ++k) {
        CHECK_EQ(ncore_policy_step(&p, &k_latch, &in), NCORE_RUN);
    }
}

TEST_CASE(idle_ms_zero_never_sleeps)
{
    ncore_policy_t p;
    ncore_policy_init(&p, 0u, 0u);
    ncore_inputs_t in = idle(0xFFFFFFF0u, 4000u, false);
    CHECK_EQ(ncore_policy_step(&p, &k_latch, &in), NCORE_RUN);
    CHECK_EQ(ncore_policy_wake(&p, &k_latch, false, 4000u), NCORE_SLEEP);
    CHECK_EQ(ncore_policy_wake(&p, &k_latch, true, 4000u), NCORE_RUN);
}

TEST_CASE(the_c6_values_sleep_after_120000ms_without_usb_hold)
{
    ncore_policy_t p;
    ncore_policy_init(&p, 5u, 0u);
    ncore_inputs_t in = idle(5u + 119999u, 4000u, true);   /* usb ignored */
    CHECK_EQ(ncore_policy_step(&p, &ncore_policy_c6, &in), NCORE_RUN);
    in.now_ms = 5u + 120000u;
    CHECK_EQ(ncore_policy_step(&p, &ncore_policy_c6, &in), NCORE_SLEEP);
    CHECK_EQ(ncore_policy_c6.off_mv, 3300u);
    CHECK_EQ(ncore_policy_c6.upd_off_mv, 3000u);
    CHECK_EQ(ncore_policy_c6.off_reads, 3u);
}

TEST_CASE(switching_off_depends_on_the_latch_and_usb)
{
    CHECK_EQ(ncore_off_effect(false, false), NCORE_OFF_SLEEP);
    CHECK_EQ(ncore_off_effect(false, true), NCORE_OFF_SLEEP);
    CHECK_EQ(ncore_off_effect(true, false), NCORE_OFF_DARK);
    CHECK_EQ(ncore_off_effect(true, true), NCORE_OFF_STAYS_ON);
}

int main(void)
{
    RUN(each_board_reads_its_cell_through_its_own_divider);
    RUN(the_cell_state_has_its_bounds);
    RUN(a_latch_board_on_usb_neither_sleeps_nor_switches_off);
    RUN(a_latch_board_on_its_cell_switches_off_at_the_third_low_reading);
    RUN(idle_ms_zero_never_sleeps);
    RUN(the_c6_values_sleep_after_120000ms_without_usb_hold);
    RUN(switching_off_depends_on_the_latch_and_usb);
    return test_summary("ncore_policy");
}
