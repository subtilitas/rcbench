/**
 * @file
 * @brief An error of an output the panel does not drive itself, the servo
 *         node's (shared/safety/error_sites.c, error_sites_remote()).
 *
 * The failure this is about: a servo node lost with an output on while
 * the local bench is SAFE with no SUPPLY or PROG_SUPPLY page, where the
 * local act has no step, so no STOP latched, the error was not logged
 * and the node's KEEPALIVE went on without the STOP flag.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "error_sites.h"

TEST_CASE(a_remote_output_s_error_stops_the_panel_on_a_safe_bench)
{
    /* SAFE, the supply off, no SUPPLY or PROG_SUPPLY page: the local act
     * has no step, and the panel's STOP still latches once per change. */
    const error_bench_t b = { false, false, false, false, false, 0u, false };
    error_watch_t w;
    memset(&w, 0, sizeof w);
    error_remote_t r = error_sites_remote(&w, 1u, &b);
    error_step_t steps[ERROR_STEPS_MAX];
    CHECK_EQ(error_act_steps(&r.act, steps), 0u);
    CHECK(r.stop);
    CHECK(r.log);
    CHECK_EQ(w.seen, 1u);
    r = error_sites_remote(&w, 1u, &b);
    CHECK(!r.stop);
    CHECK(!r.log);
    /* ARMED: the local act as error_sites_follow()'s, and the STOP. */
    const error_bench_t armed = { true, false, false, false, false, 0u, false };
    r = error_sites_remote(&w, 2u, &armed);
    CHECK(r.stop);
    CHECK(r.act.disarm);
    CHECK(!r.log);
    /* Nothing for NULL. */
    CHECK(!error_sites_remote(NULL, 3u, &b).stop);
    CHECK(!error_sites_remote(&w, 3u, NULL).stop);
    CHECK_EQ(w.seen, 2u);
}

int main(void)
{
    RUN(a_remote_output_s_error_stops_the_panel_on_a_safe_bench);
    return test_summary("error_remote");
}
