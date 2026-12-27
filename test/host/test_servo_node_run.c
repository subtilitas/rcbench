/**
 * @file test_servo_node_run.c
 * @brief A servo node run's rules beyond the CMD's cadence
 *        (servo_node_link.h) over the scripted node of snl_rig.h: the
 *        ARM's roles through the bench's one state, the render and Dial
 *        watches, the command ring's sweep stops, a sweep's replacement and
 *        restatement, the pulse range of a new command or session, the
 *        touch check of a node ARM, the 100ms refresh of a held output and
 *        the target's ARMED state.
 *
 * The failures this is about: a servo run that arms a throttle; a node run
 * stepping on behind a stalled screen; a sweep stop lost to a full ring; a
 * refused sweep that keeps running; a SPEED change that restarts a curve;
 * a jump on a new profile; an ARM a touch loss cancelled; a held position
 * the node's IOmcu lets go at 500ms.
 *
 * Cases:
 * - a_servo_run_arms_surfaces_only_and_arm_node_every_role
 * - a_running_node_sweep_is_watched_and_a_stall_stop_ends_it
 * - a_full_ring_ends_the_session_for_every_sweep_stop
 * - a_refused_replacement_stops_the_running_sweep_where_it_is
 * - the_same_curve_restated_under_new_speed_keeps_its_phase
 * - a_new_pulse_range_keeps_the_output_pulse_and_slews_from_it
 * - an_arm_after_a_touch_loss_is_refused_before_the_node_is_asked
 * - a_new_session_starts_from_the_node_rest_not_the_last_profile
 * - a_held_output_goes_again_every_100ms_before_the_iomcu_timeout
 * - an_armed_node_session_reads_armed_for_every_target
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_control.h"
#include "snl_rig.h"

/** @brief The last SRV_ARM's value the node took; 0 none. */
static uint16_t last_arm(void)
{
    for (unsigned i = g.nw; i > 0u; --i) {
        if (g.w[i - 1u].op == RCNODE_OP_SRV_ARM) {
            return g.w[i - 1u].arm;
        }
    }
    return 0u;
}

/**
 * @brief An ARM other callers asked, taken by the pair as the panel takes
 *        it (srv_pair_take(), srv_pair_ask_need(), bench_pair_arm(),
 *        srv_pair_own()) and written to the node.
 * @param p The pair.  @param seen Its counts.  @param need Receives the need.
 * @return The pair's answer.
 */
static pair_why_t pair_takes(bench_pair_t *p, srv_pair_seen_t *seen,
                             pair_need_t *need)
{
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, seen, &asks);
    CHECK(asks.arm);
    srv_pair_ask_need(&asks, need);
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    const pair_local_t loc = { false, false, false, 0u, false };
    pair_act_t pa;
    const pair_why_t why = bench_pair_arm(p, need, &loc, &n, g.now, &pa);
    srv_pair_own(&g.c, seen, &pa, false, g.now);
    tick(150u);
    return why;
}

/* A PASS-through channel on S1, its port powered: a LIVE ARM on S3 asks
 * the node for SURFACE on board 4 only, so the throttle role is not
 * armed.  ARM NODE asks every role, board 3 or 4. */
TEST_CASE(a_servo_run_arms_surfaces_only_and_arm_node_every_role)
{
    up();
    s_ports = 1u << 0;                  /* S1 powered */
    tick(200u);
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);
    bench_pair_t p;
    bench_pair_init(&p);
    clear_writes(&g);
    post(SERVO_CMD_ARM, 0u, 3u);
    pair_need_t need;
    CHECK_EQ(pair_takes(&p, &seen, &need), PAIR_OK);
    CHECK_EQ(need.node_roles, LINK_ARM_SURFACE);
    CHECK(need.board4);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK_EQ(last_arm(), LINK_ARM_SURFACE);
    CHECK_EQ(last_arm() & (LINK_ARM_THROTTLE | LINK_ARM_ALL), 0u);
    /* Board 3 refuses the run: it needs board 4. */
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    n.board = 3u;
    const pair_local_t loc = { false, false, false, 0u, false };
    CHECK_EQ(bench_pair_ready(&need, &loc, &n), PAIR_BOARD);
    /* ARM NODE, the node's own screen: every role, board 3 as well. */
    up();
    s_ports = 1u << 0;
    tick(200u);
    memset(&seen, 0, sizeof seen);
    srv_pair_take(&g.c, &seen, &asks);
    bench_pair_init(&p);
    clear_writes(&g);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    CHECK_EQ(pair_takes(&p, &seen, &need), PAIR_OK);
    CHECK_EQ(need.node_roles, LINK_ARM_ALL);
    CHECK(!need.board4);
    CHECK_EQ(last_arm(), LINK_ARM_ALL);
    srv_pair_node(&g.c, g.now, &n);
    n.board = 3u;
    CHECK_EQ(bench_pair_ready(&need, &loc, &n), PAIR_OK);
    /* No ask: every role, as before. */
    srv_pair_ask_need(NULL, &need);
    CHECK_EQ(need.node_roles, LINK_ARM_ALL);
    srv_pair_ask_need(&asks, NULL);
}

/* The render watch covers the session from the ask to its end.  A render
 * stall's STOP (the panel's stop latch, its stop count) ends a running
 * sweep in the pass it is seen: no CMD after it. */
TEST_CASE(a_running_node_sweep_is_watched_and_a_stall_stop_ends_it)
{
    CHECK(!snl_watched(SNL_IDLE));
    CHECK(snl_watched(SNL_ASKED));
    CHECK(snl_watched(SNL_ARMED));
    CHECK(!snl_watched(SNL_ARMED + 1u));
    for (unsigned k = 0; k < 2u; ++k) {
        up();
        CHECK(!snl_watched(snl_state(&l)));
        post(SERVO_CMD_ARM, 0u, 3u);
        CHECK(snl_watched(snl_state(&l)));
        s_arm = RCNODE_SRV_ARM_ASK;
        tick(200u);
        s_arm = RCNODE_SRV_ARMED;
        tick(150u);
        CHECK(snl_watched(snl_state(&l)));
        servo_cmd_t c = sine_cmd(500u, 5u);
        snl_post(&l, &c, 3u, &g.c, g.now);
        tick(300u);
        CHECK(l.cmds > 0u);
        if (k == 0u) {
            g.stopped = true;           /* the watch's arming_stop() */
        } else {
            ++g.stop_seq;               /* or its count, alone */
        }
        const unsigned at = g.nw;
        tick(1u);
        CHECK_EQ(snl_state(&l), SNL_IDLE);
        CHECK_EQ(l.end, SNL_END_STOP);
        CHECK(!snl_watched(snl_state(&l)));
        tick(500u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, at), 0u);
    }
}

/* A full command ring keeps a DISARM, a refused sweep and every command
 * that stops or holds a sweep as a DISARM owed; a plain position or a
 * sweep start is dropped. */
TEST_CASE(a_full_ring_ends_the_session_for_every_sweep_stop)
{
    static const struct {
        servo_cmd_kind_t kind;
        bool             ends_sweep;
        bool             refused;
        bool             disarms;
    } k_cases[] = {
        { SERVO_CMD_DISARM, false, false, true },
        { SERVO_CMD_HOLD, false, false, true },
        { SERVO_CMD_RELEASE, false, false, true },
        { SERVO_CMD_POSITION, true, false, true },
        { SERVO_CMD_CENTER, true, false, true },
        { SERVO_CMD_SWEEP, false, true, true },
        { SERVO_CMD_POSITION, false, false, false },
        { SERVO_CMD_CENTER, false, false, false },
        { SERVO_CMD_SWEEP, false, false, false },
        { SERVO_CMD_ARM, false, false, false },
    };
    for (size_t i = 0; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
        servo_cmd_t c;
        memset(&c, 0, sizeof c);
        c.kind = k_cases[i].kind;
        c.ends_sweep = k_cases[i].ends_sweep;
        CHECK_EQ(snl_full_ring_disarms(&c, k_cases[i].refused),
                 k_cases[i].disarms);
    }
    CHECK(!snl_full_ring_disarms(NULL, true));
    /* The DISARM it becomes ends a running sweep: SAFE, no CMD after. */
    up();
    armed_on_s3();
    servo_cmd_t c = sine_cmd(500u, 5u);
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(300u);
    post(SERVO_CMD_DISARM, 0u, 3u);
    const unsigned at = g.nw;
    tick(500u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_DISARM);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, at), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, at), 1u);
}

/* A running sweep raised to 1001 thousandths (refused) stops where it is:
 * no CMD follows.  Raised to 1000 it is a new curve and runs on. */
TEST_CASE(a_refused_replacement_stops_the_running_sweep_where_it_is)
{
    static const struct {
        uint16_t mhz;
        bool     runs;
    } k_cases[] = { { SNL_SWEEP_MHZ_MAX + 1u, false },
                    { SNL_SWEEP_MHZ_MAX, true } };
    for (size_t i = 0; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
        up();
        armed_on_s3();
        servo_cmd_t c = sine_cmd(500u, 5u);
        snl_post(&l, &c, 3u, &g.c, g.now);
        tick(300u);
        c = sine_cmd(k_cases[i].mhz, 6u);
        snl_post(&l, &c, 3u, &g.c, g.now);
        CHECK_EQ(l.drv, k_cases[i].runs ? SNL_DRV_SWEEP : SNL_DRV_HOLD);
        CHECK_EQ(l.starts, k_cases[i].runs ? 2u : 1u);
        tick(60u);                      /* the last CMD owed goes */
        const unsigned at = g.nw;
        tick(500u);
        CHECK_EQ(distinct_cmds(at) > 1u, k_cases[i].runs);
        CHECK_EQ(l.st, SNL_ARMED);
    }
}

/* SPEED restates the running curve with a new start sequence: the phase
 * goes on (no step back toward the center, no new start).  A changed
 * rate, the boundary, is a new curve from here. */
TEST_CASE(the_same_curve_restated_under_new_speed_keeps_its_phase)
{
    up();
    armed_on_s3();
    servo_cmd_t c = sine_cmd(500u, 5u);
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(500u);                         /* a quarter cycle: at the far end */
    const uint32_t start = l.sw.start_ms;
    const uint16_t before = snl_output(&l);
    CHECK(before >= 880u);
    c = sine_cmd(500u, 6u);
    c.slew_per_s = 2000u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.slew_per_s, 2000u);
    CHECK_EQ(l.starts, 1u);
    CHECK_EQ(l.start_seq, 5u);
    CHECK_EQ(l.sw.start_ms, start);
    tick(1u);
    CHECK(snl_output(&l) >= 880u);
    c = sine_cmd(501u, 7u);
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.starts, 2u);
    CHECK_EQ(l.start_seq, 7u);
    CHECK_EQ(l.start_from, SERVO_SWEEP_FROM_HERE);
}

/* The node rests at 1500us (its channel's 1000 to 2000us).  A position
 * under a profile of 1100 to 2100us slews from 1500us: 10ms at 100 units a
 * second is 1us on, CMD 501, not the 601 of the profile's middle.  A range
 * changed mid-slew keeps the pulse too. */
TEST_CASE(a_new_pulse_range_keeps_the_output_pulse_and_slews_from_it)
{
    up();
    armed_on_s3();
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_POSITION;
    c.min_us = 1100u;
    c.max_us = 2100u;
    c.value_us = 1700u;
    c.slew_per_s = 100u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(10u);
    CHECK(snl_output(&l) >= 500u && snl_output(&l) <= 502u);
    tick(90u);                          /* 1510us */
    const uint16_t before = snl_output(&l);
    CHECK(before >= 509u && before <= 511u);
    c.min_us = 900u;                    /* another profile, same target */
    c.max_us = 2300u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK(snl_output(&l) >= before - 1u && snl_output(&l) <= before + 1u);
    /* The same range again changes nothing. */
    const int32_t at = l.at_mu;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.at_mu, at);
}

/** @brief The `blec` task's take of a handed-over command (panel_snode.c):
 *         refused when the touch stream invalidated it, else posted. */
static void take(servo_cmd_kind_t kind, unsigned port, uint32_t gen_stamp,
                 uint32_t gen_now, uint32_t notice, uint32_t consumed)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = kind;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.ask = 78u;
    if (!snl_touch_ok(&c, gen_stamp, gen_now, notice, consumed)) {
        snl_refuse(&l, c.ask);
        return;
    }
    snl_post(&l, &c, port, &g.c, g.now);
}

/* A node ARM passes the local ARM's touch check: a gesture dropped since
 * the post (the count 1 on), or a loss notice 1 past the last event taken,
 * refuses it with no ask of the node; the same count, or a notice already
 * taken, lets it ask.  Other commands are not held to it. */
TEST_CASE(an_arm_after_a_touch_loss_is_refused_before_the_node_is_asked)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_ARM;
    CHECK(snl_touch_ok(&c, 5u, 5u, 0u, 0u));
    CHECK(!snl_touch_ok(&c, 5u, 6u, 0u, 0u));
    CHECK(snl_touch_ok(&c, 5u, 5u, 40u, 40u));
    CHECK(!snl_touch_ok(&c, 5u, 5u, 41u, 40u));
    CHECK(snl_touch_ok(&c, 5u, 5u, 39u, 40u));
    c.kind = SERVO_CMD_DISARM;
    CHECK(snl_touch_ok(&c, 5u, 6u, 41u, 40u));
    CHECK(!snl_touch_ok(NULL, 5u, 5u, 0u, 0u));
    up();
    const uint32_t asks = g.c.arm_asks;
    take(SERVO_CMD_ARM, 3u, 5u, 6u, 0u, 0u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(g.c.arm_asks, asks);
    CHECK_EQ(l.refusals, 1u);
    CHECK_EQ(l.refused, 78u);
    take(SERVO_CMD_ARM, 3u, 5u, 5u, 41u, 40u);
    CHECK_EQ(g.c.arm_asks, asks);
    CHECK_EQ(l.refusals, 2u);
    take(SERVO_CMD_ARM, 3u, 5u, 5u, 40u, 40u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK_EQ(g.c.arm_asks, asks + 1u);
    CHECK_EQ(l.refusals, 2u);
    /* A refused ARM leaves a session standing as it is. */
    take(SERVO_CMD_ARM, 4u, 5u, 6u, 0u, 0u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK_EQ(l.port, 3u);
    snl_refuse(NULL, 1u);
}

/* Two sessions with different profiles: the second, after DISARM and ARM
 * again, slews from the node's rest (1500us) in its own profile, not
 * from the first profile's middle.  10ms at 100 units a second is 1us. */
TEST_CASE(a_new_session_starts_from_the_node_rest_not_the_last_profile)
{
    up();
    armed_on_s3();
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_POSITION;
    c.min_us = 1100u;
    c.max_us = 2100u;
    c.value_us = 1600u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    post(SERVO_CMD_DISARM, 0u, 3u);
    s_arm = RCNODE_SRV_SAFE;
    tick(300u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    armed_on_s3();
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    c.min_us = 900u;
    c.max_us = 1900u;
    c.value_us = 1700u;
    c.slew_per_s = 100u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(10u);
    CHECK(snl_output(&l) >= 500u && snl_output(&l) <= 502u);
}

/* A held position goes again 100ms after its last write, not at 99ms, so
 * the node's IOmcu (500ms channel timeout) never lets it go: over 1000ms
 * the node takes the same value 10 times, never 500ms apart. */
TEST_CASE(a_held_output_goes_again_every_100ms_before_the_iomcu_timeout)
{
    up();
    armed_on_s3();
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(1u);
    CHECK_EQ(l.cmds, 1u);
    const uint32_t first = l.sent_ms;
    while (g.now - first < SNL_REFRESH_MS - 1u) {
        tick(1u);
    }
    CHECK_EQ(l.cmds, 1u);
    tick(1u);
    CHECK_EQ(l.cmds, 2u);
    CHECK_EQ(l.sent_ms - first, SNL_REFRESH_MS);
    CHECK_EQ(l.sent, 800u);
    const unsigned at = g.nw;
    tick(1000u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, at), 10u);
    uint32_t prev = g.now - 1000u;
    for (unsigned i = at; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_CMD) {
            CHECK_EQ(g.w[i].cmd[2], 800u);
            CHECK(g.w_ms[i] - prev < OUT_DEFAULT_TIMEOUT_MS);
            prev = g.w_ms[i];
        }
    }
    /* A HOLD of a sweep holds by the same refresh. */
    servo_cmd_t c = sine_cmd(500u, 5u);
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(300u);
    c.kind = SERVO_CMD_HOLD;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    const unsigned held = g.nw;
    tick(500u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_CMD, held) >= 4u);
}

/* The screen's and the Dial's ARMED: the local outputs for a local
 * target; a session ARMED on any node port for every target. */
TEST_CASE(an_armed_node_session_reads_armed_for_every_target)
{
    CHECK(snl_servo_armed(true, 0u, SNL_IDLE));
    CHECK(!snl_servo_armed(false, 0u, SNL_IDLE));
    CHECK(!snl_servo_armed(true, 3u, SNL_IDLE));
    CHECK(!snl_servo_armed(true, 3u, SNL_ASKED));
    /* ARMED on a node port, whatever the target is by now. */
    for (unsigned target = 0u; target <= 9u; ++target) {
        CHECK(snl_servo_armed(false, target, SNL_ARMED));
    }
}

int main(void)
{
    RUN(a_servo_run_arms_surfaces_only_and_arm_node_every_role);
    RUN(a_running_node_sweep_is_watched_and_a_stall_stop_ends_it);
    RUN(a_full_ring_ends_the_session_for_every_sweep_stop);
    RUN(a_refused_replacement_stops_the_running_sweep_where_it_is);
    RUN(the_same_curve_restated_under_new_speed_keeps_its_phase);
    RUN(a_new_pulse_range_keeps_the_output_pulse_and_slews_from_it);
    RUN(an_arm_after_a_touch_loss_is_refused_before_the_node_is_asked);
    RUN(a_new_session_starts_from_the_node_rest_not_the_last_profile);
    RUN(a_held_output_goes_again_every_100ms_before_the_iomcu_timeout);
    RUN(an_armed_node_session_reads_armed_for_every_target);
    return test_summary("servo_node_run");
}
