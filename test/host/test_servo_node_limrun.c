/**
 * @file test_servo_node_limrun.c
 * @brief LIMIT RUN as a servo node port runs it (servo_node_runs.c): each
 *        switch of the bench waits SNR_BENCH_MS (12000ms) for the node's
 *        card, and the meter's silence is the node stream's 300ms, both at
 *        their boundary, on servo_limrun_rig.h's bench, programmer and
 *        meter.
 *
 * The failures this is about: a run on a node port that gives up while
 * the operator still holds the node's card; one that waits for ARMED past
 * the card's close; a meter gap the node's stream rides that ends the run
 * at the local 200ms; a report that names the local silence for a node
 * run.
 *
 * Cases:
 * - a_switch_to_armed_taken_at_11999ms_goes_on
 * - a_switch_not_taken_ends_the_run_at_12000ms
 * - the_meter_silence_is_300ms_on_a_node_port_and_200ms_else
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

#include "servo_node_run.h"

/** @brief The rig as a node port's run: the card's wait, the node's
 *         stream's silence. */
static void node_cfg(void)
{
    g.cfg.bench_ms = SNR_BENCH_MS;
    g.cfg.win_stale_ms = SNR_STALE_MS;
}

TEST_CASE(a_switch_to_armed_taken_at_11999ms_goes_on)
{
    rig_init(0u, false);
    node_cfg();
    /* Every switch of the bench takes 11999ms: the operator holds the
     * node's card for each. */
    g.bench_ms = SNR_BENCH_MS - 1u;
    CHECK(start());
    run_for(RUN_MS);
    CHECK(g.run.verdict != SERVO_LIMRUN_ABORTED);
    CHECK(g.run.why != SERVO_LIMRUN_WHY_BENCH);
    CHECK(g.arms >= 2u);          /* the read session's and a write's */
    CHECK(g.disarms >= 2u);
}

TEST_CASE(a_switch_not_taken_ends_the_run_at_12000ms)
{
    /* The read session's SAFE never comes. */
    rig_init(0u, false);
    node_cfg();
    g.bench_ms = 0xFFFFFFFFu;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_BENCH);
    CHECK_EQ(g.run.end_ms - g.run.phase_ms, SNR_BENCH_MS);
    CHECK(!g.driven);
    CHECK_EQ(g.offs, 1u);         /* every output off */
    /* Its ARMED after the read session never comes. */
    rig_init(0u, false);
    node_cfg();
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_ARM, RUN_MS));
    g.bench_ms = 0xFFFFFFFFu;
    run_for(RUN_MS);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_BENCH);
    CHECK_EQ(g.run.end_ms - g.run.phase_ms, SNR_BENCH_MS);
    /* A local run's switch keeps its 3000ms. */
    rig_init(0u, false);
    g.bench_ms = 0xFFFFFFFFu;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.end_ms - g.run.phase_ms, SERVO_LIMRUN_BENCH_MS);
}

TEST_CASE(the_meter_silence_is_300ms_on_a_node_port_and_200ms_else)
{
    for (int node = 0; node < 2; ++node) {
        rig_init(0u, false);
        rig_pin();
        if (node != 0) {
            node_cfg();
        }
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_SEARCH, RUN_MS));
        run_for(500u);
        CHECK(servo_limrun_running(&g.run));
        /* The windows stop: the run ends at the silence, not before. */
        g.windows = false;
        const uint32_t last = g.run.last_win_ms;
        const uint32_t stale = node != 0 ? SNR_STALE_MS
                                         : SERVO_LIMRUN_WIN_STALE_MS;
        while (servo_limrun_running(&g.run) && g.now - last < stale - 1u) {
            tick();
        }
        CHECK(servo_limrun_running(&g.run));
        run_for(RUN_MS);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
        CHECK_EQ(g.run.test_why, SERVO_TEST_AB_WIN_STALE);
        CHECK(g.run.end_ms - last >= stale);
        CHECK(g.run.end_ms - last < stale + 10u);   /* stepped every 10ms */
        /* The report names the silence the run had. */
        char want[32];
        snprintf(want, sizeof(want), "no window for %ums", (unsigned)stale);
        CHECK(strstr(g.report, want) != NULL);
    }
}

int main(void)
{
    RUN(a_switch_to_armed_taken_at_11999ms_goes_on);
    RUN(a_switch_not_taken_ends_the_run_at_12000ms);
    RUN(the_meter_silence_is_300ms_on_a_node_port_and_200ms_else);
    return test_summary("servo_node_limrun");
}
