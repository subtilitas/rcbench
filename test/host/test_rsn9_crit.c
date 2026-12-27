/**
 * @file
 * @brief Each port's INA3221 critical limit on the servo node(9x) servo rail
 *         (rsn9_rail_set_crit(), shared/rsn9/rsn9_rail.c) against the board
 *         model (rsn9_fake.h): the range and its default, the write to the part
 *         while the rail runs and at the next start otherwise, and the cut a
 *         limit under the port's current makes, named by its port.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rsn9_fake.h"

static fake_t F;
static rsn9_rail_t R;

static void setup(void)
{
    fake_init(&F);
    F.ina[0].ma[0] = 10;   /* F9b's load on port 1 */
    rsn9_rail_init(&R, &F.hw);
}

static rsn9_status_t status(void)
{
    rsn9_status_t s;
    rsn9_rail_status(&R, &s);
    return s;
}

/** @brief Port @p k's Critical register as the modelled part holds it. */
static uint16_t part_crit(unsigned k)
{
    return F.ina[k / 3u].crit[k % 3u];
}

static void start(uint16_t mv)
{
    rsn9_rail_request(&R, true, mv);
    fake_run(&F, &R, 1500u, 1u);
}

TEST_CASE(every_port_starts_at_4000ma_and_the_range_is_clamped)
{
    setup();
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        CHECK_EQ(status().crit_ma[k], RSN9_CRIT_MA);
    }
    rsn9_rail_set_crit(&R, 3u, 1500u);
    CHECK_EQ(status().crit_ma[3], 1500u);
    rsn9_rail_set_crit(&R, 3u, 0u);          /* back to the default */
    CHECK_EQ(status().crit_ma[3], 4000u);
    rsn9_rail_set_crit(&R, 3u, 99u);
    CHECK_EQ(status().crit_ma[3], RSN9_CRIT_MIN_MA);
    rsn9_rail_set_crit(&R, 3u, 100u);
    CHECK_EQ(status().crit_ma[3], 100u);
    rsn9_rail_set_crit(&R, 3u, 4001u);
    CHECK_EQ(status().crit_ma[3], 4000u);
    rsn9_rail_set_crit(&R, 9u, 500u);        /* no port 9: nothing */
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        if (k != 3u) {
            CHECK_EQ(status().crit_ma[k], RSN9_CRIT_MA);
        }
    }
    /* A new init: every port at the default again, nothing kept. */
    rsn9_rail_set_crit(&R, 5u, 700u);
    rsn9_rail_init(&R, &F.hw);
    CHECK_EQ(status().crit_ma[5], RSN9_CRIT_MA);
}

TEST_CASE(a_limit_set_while_off_reaches_the_part_at_the_start)
{
    setup();
    rsn9_rail_set_crit(&R, 7u, 1200u);
    CHECK(part_crit(7u) != rsn9_ina_crit_reg(1200));
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(part_crit(7u), rsn9_ina_crit_reg(1200));
    CHECK_EQ(part_crit(6u), rsn9_ina_crit_reg(4000));
}

TEST_CASE(a_limit_set_in_run_reaches_the_part_within_the_steps)
{
    setup();
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    rsn9_rail_set_crit(&R, 2u, 2500u);
    rsn9_rail_set_crit(&R, 8u, 300u);
    fake_run(&F, &R, 2u, 1u);                /* one port a step */
    CHECK_EQ(part_crit(2u), rsn9_ina_crit_reg(2500));
    CHECK_EQ(part_crit(8u), rsn9_ina_crit_reg(300));
    CHECK_EQ(status().state, RSN9_ST_RUN);
    /* The same value again writes nothing new and changes nothing. */
    rsn9_rail_set_crit(&R, 2u, 2500u);
    fake_run(&F, &R, 2u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
}

TEST_CASE(a_limit_under_the_ports_current_cuts_and_names_the_port)
{
    setup();
    rsn9_rail_port_enable(&R, 4u, true);
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    F.ina[1].ma[1] = 900;                    /* port 4 at 900mA */
    fake_run(&F, &R, 5u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);   /* under 4000mA */
    rsn9_rail_set_crit(&R, 4u, 800u);
    fake_run(&F, &R, 5u, 1u);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
    CHECK_EQ(status().reason, RSN9_R_CRIT);
    CHECK_EQ(status().crit_port, 4u);
    CHECK(!F.rail_en);
}

TEST_CASE(a_part_that_drops_the_new_limit_stops_the_rail)
{
    setup();
    start(6000u);
    F.ina[2].drop_crit = true;
    rsn9_rail_set_crit(&R, 6u, 1000u);
    fake_run(&F, &R, 3u, 1u);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
    CHECK_EQ(status().reason, RSN9_R_INA_SETUP);
}

int main(void)
{
    RUN(every_port_starts_at_4000ma_and_the_range_is_clamped);
    RUN(a_limit_set_while_off_reaches_the_part_at_the_start);
    RUN(a_limit_set_in_run_reaches_the_part_within_the_steps);
    RUN(a_limit_under_the_ports_current_cuts_and_names_the_port);
    RUN(a_part_that_drops_the_new_limit_stops_the_rail);
    return test_summary("rsn9_crit");
}
