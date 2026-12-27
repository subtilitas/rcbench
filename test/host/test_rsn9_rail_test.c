/**
 * @file
 * @brief The servo node(9x) rail controller's console test runs (rsn9_rail_test() in
 *         shared/rsn9/rsn9_rail.c) against the board model (rsn9_fake.h): each
 *         test alone with its measured times, a run that fails, an OFF or an ON
 *         while one runs, and what a cancelled or repeated run leaves behind.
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
    /* Port 1 reads 10mA with its switch off (offset or leakage): enough
     * for F9b's 2mA limit.  test f9b_without_a_load_is_skipped sets 0. */
    F.ina[0].ma[0] = 10;
    rsn9_rail_init(&R, &F.hw);
}

static rsn9_status_t status(void)
{
    rsn9_status_t s;
    rsn9_rail_status(&R, &s);
    return s;
}

/** Request the rail at @p mv and run 1.5s of board time, 1ms steps. */
static void start(uint16_t mv)
{
    rsn9_rail_request(&R, true, mv);
    fake_run(&F, &R, 1500u, 1u);
}

/** The rail stopped for @p why: RAIL_EN low, every port off. */
static void check_stopped(rsn9_reason_t why)
{
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_FAULT);
    CHECK_EQ(s.reason, why);
    CHECK(!F.rail_en);
    for (unsigned k = 0; k < RSN9_PORTS; ++k)
        CHECK(!F.port[k]);
    CHECK_EQ(s.ports, 0u);
}

/* -------------------------------------------------------- test runs */

/** Run the tests @p t to their end, 1ms steps. */
static void test_run(uint8_t t)
{
    CHECK(rsn9_rail_test(&R, t));
    fake_run(&F, &R, 1500u, 1u);
}

TEST_CASE(test_f7_alone_reports_its_fall_and_stops)
{
    setup();
    test_run(RSN9_TEST_F7);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_OFF);
    CHECK_EQ(s.reason, RSN9_R_NONE);
    CHECK_EQ(s.tests_run, RSN9_TEST_F7);
    CHECK(!s.test_only);
    CHECK(s.f7_fall_ms >= 5u && s.f7_fall_ms <= 20u);
    CHECK(!F.rail_en);
    CHECK(F.rail < 1000.0);
    CHECK_EQ(F.pauses, 0u);
    /* A test run is not the first start: the next start runs every test. */
    CHECK(!s.tested);
    start(6000u);
    CHECK_EQ(F.pauses, 1u);
    CHECK_EQ(status().tests_run, RSN9_TEST_ALL);
}

TEST_CASE(test_f8_alone_reports_its_fall)
{
    setup();
    test_run(RSN9_TEST_F8);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_OFF);
    CHECK_EQ(s.tests_run, RSN9_TEST_F8);
    CHECK(s.f8_fall_ms > 20u && s.f8_fall_ms <= RSN9_F8_FALL_MS);
    CHECK_EQ(F.pauses, 1u);
}

TEST_CASE(test_f9a_and_f9b_report_their_readings)
{
    setup();
    test_run(RSN9_TEST_F9A | RSN9_TEST_F9B);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_OFF);
    CHECK_EQ(s.tests_run, RSN9_TEST_F9A | RSN9_TEST_F9B);
    CHECK(s.f9a_mv >= 4500u);
    CHECK(s.f9b_fall_ms > 0u && s.f9b_fall_ms <= RSN9_GATE_TEST_MS);
}

TEST_CASE(test_ports_alone_reports_the_switches)
{
    setup();
    F.sw_present[8] = false;
    test_run(RSN9_TEST_PORTS);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_OFF);
    CHECK_EQ(s.tests_run, RSN9_TEST_PORTS);
    CHECK_EQ(s.ports_found, 0x0FFu);
    CHECK(s.sw_mismatch);
    for (unsigned k = 0; k < RSN9_PORTS; ++k)
        CHECK(!F.port[k]);
}

TEST_CASE(test_a_failed_test_run_leaves_no_request)
{
    setup();
    F.dis_open = true;
    test_run(RSN9_TEST_F7);
    check_stopped(RSN9_R_F7_DISCHARGE);
    CHECK(!status().test_only);
    CHECK(status().f7_fall_ms == 0u);
}

TEST_CASE(test_refused_unless_off)
{
    setup();
    start(6000u);
    CHECK(!rsn9_rail_test(&R, RSN9_TEST_F7));
    CHECK_EQ(status().state, RSN9_ST_RUN);
}

TEST_CASE(test_a_rail_request_during_a_test_run_is_ignored)
{
    /* Codex on 9de5920: RAIL 1 during `rsn9 test ports` promoted the run to
     * RUN without F7 to F9 and marked the rail tested. */
    setup();
    CHECK(rsn9_rail_test(&R, RSN9_TEST_PORTS));
    fake_run(&F, &R, 5u, 1u);
    rsn9_rail_request(&R, true, 6000u);
    fake_run(&F, &R, 1500u, 1u);
    rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_OFF);
    CHECK(!s.tested);
    CHECK_EQ(s.tests_run, RSN9_TEST_PORTS);
    CHECK(!F.rail_en);
    CHECK_EQ(F.pauses, 0u);
    /* The next start is a first start: every test runs. */
    start(6000u);
    s = status();
    CHECK_EQ(s.state, RSN9_ST_RUN);
    CHECK_EQ(s.tests_run, RSN9_TEST_ALL);
    CHECK(s.tested);
    CHECK_EQ(F.pauses, 1u);
}

TEST_CASE(test_an_off_request_ends_a_test_run_with_every_port_off)
{
    /* Codex on 9de5920: an OFF during `rsn9 test ports` must stop the run
     * before it switches more ports. */
    setup();
    CHECK(rsn9_rail_test(&R, RSN9_TEST_PORTS));
    bool port_seen = false;
    for (unsigned i = 0; i < 1500u && !port_seen; ++i) {
        fake_run(&F, &R, 1u, 1u);
        port_seen = F.port[0];
    }
    CHECK(port_seen);
    const unsigned from = F.nev;
    rsn9_rail_request(&R, false, 5000u);
    CHECK(!F.port[0]);
    CHECK(!F.rail_en);
    fake_run(&F, &R, 500u, 1u);
    CHECK_EQ(status().state, RSN9_ST_OFF);
    CHECK(!status().test_only);
    for (uint8_t k = 0; k < RSN9_PORTS; ++k)
        CHECK_EQ(fake_find(&F, from, EV_PORT, 0u, k, -1, 1), -1);
    CHECK_EQ(fake_find(&F, from, EV_RAIL_EN, 0u, 0u, -1, 1), -1);
}

/** Run 1ms steps until port @p k has been switched on by the check. */
static void run_until_port(uint8_t k)
{
    for (unsigned i = 0; i < 2000u && !F.port[k]; ++i)
        fake_run(&F, &R, 1u, 1u);
    CHECK(F.port[k]);
}

TEST_CASE(test_a_recheck_cancelled_before_a_port_keeps_the_switches)
{
    /* Codex on a7d3844: `rsn9 test ports` after a good start, cancelled
     * before the first port is read, left found 0: every later start
     * refused with NO_SWITCHES until a restart. */
    setup();
    start(6000u);
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 50u, 1u);
    CHECK(rsn9_rail_test(&R, RSN9_TEST_PORTS));
    run_until_port(0u);
    rsn9_rail_request(&R, false, 6000u);    /* the OFF of `rsn9 rail off` */
    fake_run(&F, &R, 50u, 1u);
    CHECK_EQ(status().ports_found, 0x1FFu);
    rsn9_rail_port_enable(&R, 8u, true);
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK(F.port[8]);
}

TEST_CASE(test_a_recheck_cancelled_part_way_keeps_the_whole_bitmap)
{
    /* Codex on a7d3844: cancelled after some ports, the partial bitmap
     * stayed, and normal starts (F7 only) kept the later ports off. */
    setup();
    start(6000u);
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 50u, 1u);
    CHECK(rsn9_rail_test(&R, RSN9_TEST_PORTS));
    run_until_port(4u);
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 50u, 1u);
    CHECK_EQ(status().ports_found, 0x1FFu);
    rsn9_rail_port_enable(&R, 7u, true);
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK(F.port[7]);
}

TEST_CASE(test_a_repeated_run_that_fails_early_shows_no_old_pass)
{
    /* Codex on a7d3844: `rsn9 test f7` passed, then failed at INA SETUP on
     * the next run, and still reported f7 pass with the old fall time. */
    setup();
    test_run(RSN9_TEST_F7);
    CHECK_EQ(status().tests_run, RSN9_TEST_F7);
    CHECK(status().f7_fall_ms > 0u);
    F.ina[1].present = false;
    test_run(RSN9_TEST_F7);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_FAULT);
    CHECK_EQ(s.reason, RSN9_R_INA_SETUP);
    CHECK_EQ(s.tests_run, 0u);
    CHECK_EQ(s.f7_fall_ms, 0u);
}

TEST_CASE(test_a_failed_run_needs_an_off_before_a_start)
{
    /* Codex on 60be25b: after a run failed at INA SETUP, ON alone leaves
     * the controller in FAULT (so POWER refuses RAIL 1); the OFF clears
     * it and the next ON starts. */
    setup();
    F.ina[2].present = false;
    test_run(RSN9_TEST_F7);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
    CHECK_EQ(status().reason, RSN9_R_INA_SETUP);
    CHECK(!status().latched);
    F.ina[2].present = true;
    rsn9_rail_request(&R, true, 6000u);
    fake_run(&F, &R, 200u, 1u);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
    rsn9_rail_request(&R, false, 6000u);
    CHECK_EQ(status().state, RSN9_ST_OFF);
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
}

int main(void)
{
    RUN(test_f7_alone_reports_its_fall_and_stops);
    RUN(test_f8_alone_reports_its_fall);
    RUN(test_f9a_and_f9b_report_their_readings);
    RUN(test_ports_alone_reports_the_switches);
    RUN(test_a_failed_test_run_leaves_no_request);
    RUN(test_refused_unless_off);
    RUN(test_a_rail_request_during_a_test_run_is_ignored);
    RUN(test_an_off_request_ends_a_test_run_with_every_port_off);
    RUN(test_a_recheck_cancelled_before_a_port_keeps_the_switches);
    RUN(test_a_recheck_cancelled_part_way_keeps_the_whole_bitmap);
    RUN(test_a_repeated_run_that_fails_early_shows_no_old_pass);
    RUN(test_a_failed_run_needs_an_off_before_a_start);
    return test_summary("rsn9_rail_test");
}
