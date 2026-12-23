/*
 * The servo node's own halts as errors of the bench's one state
 * (shared/safety/bench_pair.c): a stall stop on the node (RCNODE_SEV_STALL)
 * and a THROTTLE aged out on the node (RCNODE_SF_THR_AGED), each one error
 * of its own kind, once an episode, while the node is involved.
 *
 * The failures this is about: a stall stop counted as a plain STOP (its
 * frame reads STOPPED too) or excused as the panel's own STOP, a stall
 * missed while only the local bench is ARMED, a throttle age-out that
 * stops nothing, counts on every frame its latch stays set, or counts a
 * latch already standing when the pair first looks.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "bench_pair_rig.h"

/* The frame a stall stop sends: SAFE, panel STOPPED, the STALL event. */
static void stall_frame(uint32_t ms)
{
    N.events = PAIR_EV_STALL;
    N.panel = PAIR_NPANEL_STOPPED;
    frame(PAIR_NARM_SAFE, ms);
    N.events = 0u;
}

TEST_CASE(a_stall_stop_on_the_node_is_one_stall_error)
{
    setup(1000u);
    arm_node(0u);
    stall_frame(3000u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_STALL);     /* not NODE_STOP, not LEFT */
    CHECK_EQ(bench_pair_errors(&p), 1u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    CHECK(!p.lost);
    /* Once: the frames after add none. */
    frame(PAIR_NARM_SAFE, 3100u);
    stall_frame(3200u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    /* Across the clock's wrap. */
    setup(0xFFFFF000u);
    arm_node(0u);
    stall_frame(0x2000u);
    CHECK_EQ(p.err, PAIR_ERR_STALL);
}

TEST_CASE(a_stall_is_never_the_panel_s_own_stop)
{
    /* A panel stop 100ms before: a node STOP would be the panel's own,
     * a stall stop is still an error. */
    setup(1000u);
    arm_node(0u);
    L.stops = 1u;
    step(3000u);
    stall_frame(3100u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    CHECK_EQ(p.err, PAIR_ERR_STALL);
    /* The KEEPALIVE's STOP flag, the panel standing stopped. */
    setup(1000u);
    arm_node(0u);
    N.ka_stop = true;
    L.stopped = true;
    stall_frame(3000u);
    CHECK_EQ(p.err, PAIR_ERR_STALL);
    /* Only the local bench ARMED: still one error. */
    setup(1000u);
    L.armed = true;
    stall_frame(100u);
    CHECK_EQ(p.err, PAIR_ERR_STALL);
    /* Nothing involved, the local bench SAFE: no error. */
    setup(1000u);
    stall_frame(100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
}

TEST_CASE(a_throttle_age_out_on_the_node_is_one_error)
{
    setup(1000u);
    arm_node(0u);
    N.thr_aged = true;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK(A.error);
    CHECK_EQ(p.err, PAIR_ERR_THR_AGED);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    CHECK_EQ(bench_pair_state(&p), PAIR_IDLE);
    /* The latch stays set through the SAFE: no second error. */
    frame(PAIR_NARM_ARMED, 3100u);
    frame(PAIR_NARM_SAFE, 3200u);
    frame(PAIR_NARM_SAFE, 3300u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    /* A loss in the same frame names the loss. */
    setup(1000u);
    arm_node(0u);
    N.thr_aged = true;
    N.events = PAIR_EV_IOMCU_LOST;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(p.err, PAIR_ERR_IOMCU);
    CHECK_EQ(bench_pair_errors(&p), 1u);
}

TEST_CASE(a_standing_latch_or_an_idle_node_is_no_throttle_error)
{
    /* The latch already set when the pair first looks. */
    setup(1000u);
    bench_pair_init(&p);
    N.thr_aged = true;
    step(0u);
    N.rail = true;                  /* involved from here on */
    frame(PAIR_NARM_SAFE, 100u);
    frame(PAIR_NARM_SAFE, 200u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
    /* Set on a node with nothing live, the local bench SAFE. */
    setup(1000u);
    N.thr_aged = true;
    frame(PAIR_NARM_SAFE, 100u);
    CHECK_EQ(bench_pair_errors(&p), 0u);
}

TEST_CASE(a_throttle_age_out_after_the_stop_s_reset_is_a_new_error)
{
    setup(1000u);
    arm_node(0u);
    N.thr_aged = true;
    frame(PAIR_NARM_ARMED, 3000u);
    CHECK_EQ(bench_pair_errors(&p), 1u);
    /* The panel's stop latches and is reset; the node goes SAFE. */
    L.stops = 1u;
    L.stopped = true;
    frame(PAIR_NARM_SAFE, 3100u);
    L.stopped = false;
    step(4200u);
    frame(PAIR_NARM_SAFE, 4300u);
    /* The next ARM ends the node's latch; a new age-out counts again. */
    N.thr_aged = false;
    arm_node(5000u);
    N.thr_aged = true;
    frame(PAIR_NARM_ARMED, 8000u);
    CHECK_EQ(bench_pair_errors(&p), 2u);
    CHECK_EQ(p.err, PAIR_ERR_THR_AGED);
}

int main(void)
{
    RUN(a_stall_stop_on_the_node_is_one_stall_error);
    RUN(a_stall_is_never_the_panel_s_own_stop);
    RUN(a_throttle_age_out_on_the_node_is_one_error);
    RUN(a_standing_latch_or_an_idle_node_is_no_throttle_error);
    RUN(a_throttle_age_out_after_the_stop_s_reset_is_a_new_error);
    return test_summary("bench_pair_halts");
}
