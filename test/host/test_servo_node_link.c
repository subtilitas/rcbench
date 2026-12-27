/**
 * @file test_servo_node_link.c
 * @brief LIVE, SWEEP and RUDDER on a servo node port (servo_node_link.h)
 *        over the scripted node of srv_rig.h: the ARM through the bench's
 *        one state, no CMD before the node's ARMED nor after any end, the
 *        CMD's cadence and age, the pulse on the node channel's range, the
 *        card's waits, the sweep's rate floor and its curve.
 *
 * The failures this is about: a CMD sent while the node's card waits, or
 * after a STOP, a SAFE, an error or the link's end; a frame from before a
 * SAFE taken for the run's ARMED; a refused ARM that leaves the screen
 * waiting; a CMD every step rather than on change, or one 150ms old; a
 * pulse past the node channel's range; a sweep faster than the node's 20
 * commands a second; the clock's wrap during the card's wait.
 *
 * Cases:
 * - a_node_run_asks_surface_roles_and_sends_no_cmd_before_armed
 * - the_cmd_goes_on_change_and_at_most_every_50ms
 * - a_cmd_150ms_old_is_not_sent_one_149ms_old_is
 * - a_safe_drops_the_cmd_owed
 * - the_end_drops_a_cmd_still_waiting_for_the_writer
 * - a_cmd_dropped_unsent_for_its_age_goes_again
 * - the_pulse_maps_onto_the_node_channel_range_with_none_elsewhere
 * - every_end_stops_the_cmds
 * - the_stream_ends_the_run_at_300ms_not_at_299
 * - the_card_wait_ends_refused_at_its_limits
 * - the_card_wait_rides_the_clock_wrap
 * - a_node_armed_all_along_counts_after_1000ms_and_never_from_before_a_safe
 * - the_arm_goes_through_the_bench_pair
 * - a_sweep_under_1000ms_is_refused_and_one_of_1000ms_runs
 * - speed_slews_the_output_and_another_port_arm_sends_safe_first
 * - an_armed_read_at_the_card_waits_end_is_given_up
 * - a_programming_port_is_set_up_before_the_card_and_takes_the_output
 * - a_programming_port_not_set_up_opens_no_card
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_control.h"
#include "snl_rig.h"

TEST_CASE(a_node_run_asks_surface_roles_and_sends_no_cmd_before_armed)
{
    up();
    clear_writes(&g);
    post(SERVO_CMD_ARM, 0u, 3u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK_EQ(g.c.arm_roles, LINK_ARM_SURFACE);
    /* A position while the card waits is not driven. */
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(150u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(300u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK_EQ(g.w[g.nw - 1u].op == RCNODE_OP_SRV_ARM ? 0u : 1u, 1u);
    s_arm = RCNODE_SRV_ARMED;
    tick(100u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    /* ARMED at the node's rest: nothing commanded, nothing sent. */
    tick(200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
    CHECK_EQ(snl_output(&l), RCNODE_CMD_NONE);
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(SNL_REFRESH_MS - 10u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 1u);
    const rcnode_ctl_t *w = last_cmd();
    CHECK(w != NULL);
    for (unsigned k = 0; w != NULL && k < RCNODE_SRV_CH; ++k) {
        CHECK_EQ(w->cmd[k], k == 2u ? 800u : RCNODE_CMD_NONE);
    }
    /* A position for another port is not this run's: S3 holds 800. */
    post(SERVO_CMD_POSITION, 1000u, 4u);
    tick(300u);
    CHECK_EQ(distinct_cmds(0u), 1u);
    w = last_cmd();
    CHECK(w != NULL && w->cmd[2] == 800u && w->cmd[3] == RCNODE_CMD_NONE);
}

TEST_CASE(the_cmd_goes_on_change_and_at_most_every_50ms)
{
    up();
    armed_on_s3();
    post(SERVO_CMD_POSITION, 1200u, 3u);
    tick(1u);
    CHECK_EQ(l.cmds, 1u);
    const uint32_t sent = l.sent_ms;
    /* Unchanged: nothing more before SNL_REFRESH_MS. */
    tick(SNL_REFRESH_MS - 10u);
    CHECK_EQ(l.cmds, 1u);
    post(SERVO_CMD_POSITION, 1300u, 3u);
    tick(1u);
    CHECK_EQ(l.cmds, 2u);
    const uint32_t second = l.sent_ms;
    CHECK(second - sent >= SRV_CMD_MS);
    /* A change 1ms after a send waits until 50ms have passed: held at
     * 49ms, sent at 50ms. */
    post(SERVO_CMD_POSITION, 1400u, 3u);
    while (g.now - second < 49u) {
        tick(1u);
    }
    CHECK_EQ(l.cmds, 2u);
    tick(1u);
    CHECK_EQ(l.cmds, 3u);
    CHECK_EQ(l.sent_ms - second, SRV_CMD_MS);
    CHECK_EQ(l.sent, 400u);
}

TEST_CASE(a_cmd_150ms_old_is_not_sent_one_149ms_old_is)
{
    /* The CMD goes 1ms after the panel is alive again: its age then is
     * the gap plus 1ms. */
    static const struct {
        uint32_t ms;     /* the panel not alive this long */
        unsigned sent;   /* CMD writes after it */
    } k_cases[] = { { RCNODE_CMD_STALE_MS - 2u, 1u },
                    { RCNODE_CMD_STALE_MS - 1u, 0u } };
    for (size_t i = 0; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
        up();
        clear_writes(&g);
        uint16_t cmd[RCNODE_SRV_CH];
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            cmd[k] = RCNODE_CMD_NONE;
        }
        cmd[0] = 0u;
        g.alive = false;
        CHECK(srv_node_cmd(&g.c, cmd, g.now));
        run(&g, k_cases[i].ms);
        g.alive = true;
        run(&g, 1u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), k_cases[i].sent);
    }
}

TEST_CASE(a_safe_drops_the_cmd_owed)
{
    up();
    clear_writes(&g);
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = RCNODE_CMD_NONE;
    }
    cmd[2] = 700u;
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    CHECK(srv_node_safe(&g.c));
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
}

/* A CMD handed to the controller while a write is in flight still waits
 * for the writer when the stream turns 300ms old: at 299ms it is owed, at
 * 300ms the run ends and drops it, and no CMD goes once the write is
 * done.  The other ends drop it the same way (stop, link, the frame). */
TEST_CASE(the_end_drops_a_cmd_still_waiting_for_the_writer)
{
    up();
    armed_on_s3();
    g.stream_hold = true;
    const uint32_t last = g.stream_last;
    while (g.now - last < 200u) {
        tick(1u);
    }
    g.wr_delay = 200u;                  /* the next write waits 200ms */
    for (unsigned t = 0; t < 60u && !g.wr_held; ++t) {
        tick(1u);                       /* the next KEEPALIVE goes, held */
    }
    CHECK(g.wr_held);
    CHECK(g.now - last < SNL_WIN_STALE_MS - 1u);
    post(SERVO_CMD_POSITION, 1900u, 3u);
    tick(1u);
    CHECK_EQ(l.cmds, 1u);
    CHECK(g.c.cmd_due);
    const unsigned at = g.nw;
    while (g.now - last < SNL_WIN_STALE_MS - 1u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    CHECK(g.c.cmd_due);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_STREAM);
    CHECK(!g.c.cmd_due);
    g.wr_delay = 0u;
    tick(400u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, at), 0u);
    srv_node_cmd_drop(NULL);
}

/* A write in flight 149ms with the session not stepped meanwhile (its
 * 100ms refresh cannot come): the CMD handed before goes at its end.
 * 150ms: the controller drops it for its age; the session's next step
 * hands the same value again with a new age and it reaches the node. */
TEST_CASE(a_cmd_dropped_unsent_for_its_age_goes_again)
{
    static const struct {
        uint32_t held;     /* the write in flight, ms */
        uint32_t resends;  /* CMDs handed again */
    } k_cases[] = { { RCNODE_CMD_STALE_MS - 1u, 0u },
                    { RCNODE_CMD_STALE_MS, 1u } };
    for (size_t i = 0; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
        up();
        armed_on_s3();
        g.wr_delay = k_cases[i].held;
        for (unsigned t = 0; t < 60u && !g.wr_held; ++t) {
            tick(1u);
        }
        CHECK(g.wr_held);
        g.wr_delay = 0u;                /* later writes answered at once */
        const uint32_t held_at = g.wr_due - k_cases[i].held;
        CHECK_EQ(g.now, held_at);
        post(SERVO_CMD_POSITION, 1900u, 3u);
        snl_step(&l, &g.c, g.now);      /* handed now, with the write */
        CHECK_EQ(l.cmds, 1u);
        const unsigned at = g.nw;
        for (uint32_t t = 0; t < k_cases[i].held + 1u; ++t) {
            if (g.now % 100u == 0u) {
                frame(&g, s_arm, 0u, s_ports);
            }
            run(&g, 1u);                /* the rig alone: no session step */
        }
        tick(60u);
        CHECK_EQ(l.resends, k_cases[i].resends);
        CHECK(writes_of(&g, RCNODE_OP_SRV_CMD, at) >= 1u);
        CHECK_EQ(distinct_cmds(at), 1u);
        const rcnode_ctl_t *w = last_cmd();
        CHECK(w != NULL && w->cmd[2] == 900u);
    }
}

TEST_CASE(the_pulse_maps_onto_the_node_channel_range_with_none_elsewhere)
{
    /* The ends and past them, the middle, rounding, a range of 0. */
    CHECK_EQ(snl_us_to_cmd(1000u, 1000u, 2000u), 0u);
    CHECK_EQ(snl_us_to_cmd(999u, 1000u, 2000u), 0u);
    CHECK_EQ(snl_us_to_cmd(2000u, 1000u, 2000u), RCNODE_CMD_MAX);
    CHECK_EQ(snl_us_to_cmd(2500u, 1000u, 2000u), RCNODE_CMD_MAX);
    CHECK_EQ(snl_us_to_cmd(1500u, 1000u, 2000u), 500u);
    CHECK_EQ(snl_us_to_cmd(1001u, 900u, 2100u), 84u);
    CHECK_EQ(snl_us_to_cmd(1500u, 1500u, 1500u), 500u);
    CHECK_EQ(snl_us_to_cmd(1500u, 2000u, 1000u), 500u);
    /* A profile of 900 to 2100us on a node range of 1000 to 2000us: the
     * ends of the profile are held to the node's. */
    up();
    armed_on_s3();
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_POSITION;
    c.min_us = 900u;
    c.max_us = 2100u;
    c.value_us = 2100u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    CHECK_EQ(l.sent, RCNODE_CMD_MAX);
    c.value_us = 900u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    CHECK_EQ(l.sent, 0u);
    /* CENTER keeps the trimmed pulse it names: +100us of trim on a
     * standard profile is 1600us, command 600. */
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.kind = SERVO_CMD_CENTER;
    c.value_us = 1600u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    CHECK_EQ(l.sent, 600u);
    /* RELEASE, and a CENTER that names no pulse: the profile's middle,
     * 1500us. */
    c.kind = SERVO_CMD_RELEASE;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    CHECK_EQ(l.sent, 500u);
    c.kind = SERVO_CMD_CENTER;
    c.value_us = 1700u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    CHECK_EQ(l.sent, 700u);
    c.value_us = 0u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(60u);
    CHECK_EQ(l.sent, 500u);
    /* No range: the session sends nothing and refuses ARM. */
    snl_set_range(&l, NULL);
    CHECK_EQ(snl_output(&l), RCNODE_CMD_NONE);
    CHECK_EQ(snl_output(NULL), RCNODE_CMD_NONE);
    CHECK_EQ(snl_state(NULL), SNL_IDLE);
}

/** @brief What ends the run in every_end_stops_the_cmds. */
typedef enum { E_DISARM, E_STOP, E_SEQ, E_LINK, E_LEFT, E_DEAD } end_kind_t;

TEST_CASE(every_end_stops_the_cmds)
{
    /* at_once: the end is known in the pass it happens, so the CMD owed
     * then never goes; the others are known with the node's next frame or
     * at the stream's 300ms, and nothing goes after that. */
    static const struct {
        end_kind_t  kind;
        snl_end_t   end;
        unsigned    safes;   /* SAFE writes from the session */
        bool        at_once;
    } k_cases[] = {
        { E_DISARM, SNL_END_DISARM, 1u, true },
        { E_STOP, SNL_END_STOP, 0u, true },
        { E_SEQ, SNL_END_STOP, 0u, true },
        { E_LINK, SNL_END_LINK, 0u, true },
        { E_LEFT, SNL_END_LEFT, 0u, false },
        { E_DEAD, SNL_END_STREAM, 0u, false },
    };
    for (size_t i = 0; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
        up();
        armed_on_s3();
        post(SERVO_CMD_POSITION, 1700u, 3u);
        tick(60u);
        CHECK_EQ(l.cmds, 1u);
        /* A CMD owed at the end: the end drops it. */
        post(SERVO_CMD_POSITION, 1300u, 3u);
        switch (k_cases[i].kind) {
        case E_DISARM: post(SERVO_CMD_DISARM, 0u, 3u); break;
        case E_STOP:   g.stopped = true; break;
        case E_SEQ:    ++g.stop_seq; break;
        case E_LINK:   config(&g, false, AR_ADDR); break;
        case E_LEFT:   s_arm = RCNODE_SRV_SAFE; break;
        case E_DEAD:   g.stream_hold = true; break;
        }
        const unsigned at = g.nw;
        const uint32_t cmds = l.cmds;
        tick(400u);
        CHECK_EQ(snl_state(&l), SNL_IDLE);
        CHECK_EQ(l.end, k_cases[i].end);
        CHECK_EQ(l.safes_sent, k_cases[i].safes);
        if (k_cases[i].kind == E_DISARM) {
            CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, at), 1u);
        }
        if (k_cases[i].at_once) {
            CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, at), 0u);
            CHECK_EQ(l.cmds, cmds);
        }
        /* Nothing after it, whatever the screen posts. */
        const unsigned after = g.nw;
        const uint32_t cmds_after = l.cmds;
        post(SERVO_CMD_POSITION, 1900u, 3u);
        post(SERVO_CMD_SWEEP, 0u, 3u);
        tick(300u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, after), 0u);
        CHECK_EQ(l.cmds, cmds_after);
    }
    /* A DISARM with no run sends nothing. */
    up();
    post(SERVO_CMD_DISARM, 0u, 3u);
    CHECK_EQ(l.safes_sent, 0u);
}

TEST_CASE(the_stream_ends_the_run_at_300ms_not_at_299)
{
    up();
    armed_on_s3();
    g.stream_hold = true;
    const uint32_t last = g.stream_last;
    while (g.now - last < 299u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_STREAM);
    /* ARM without a stream is refused at once. */
    up();
    g.c.win_st = SRV_WINS_NONE;
    post(SERVO_CMD_ARM, 0u, 3u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.refused, 77u);
    CHECK_EQ(l.refusals, 1u);
}

TEST_CASE(the_card_wait_ends_refused_at_its_limits)
{
    /* No card handed out (the controller's ARM taken by nobody): refused
     * at 1000ms, not at 999. */
    up();
    post(SERVO_CMD_ARM, 0u, 3u);
    g.c.arm_due = false;               /* as the pair drops it */
    const uint32_t t0 = l.ask_ms;
    while (g.now - t0 < 999u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    CHECK_EQ(l.refused, 77u);
    /* The card closed without its hold: ARM ASK, then SAFE. */
    up();
    post(SERVO_CMD_ARM, 0u, 3u);
    tick(150u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(300u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    s_arm = RCNODE_SRV_SAFE;
    tick(100u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    /* The card waiting on: asked at 10999ms, refused at 11000ms. */
    up();
    post(SERVO_CMD_ARM, 0u, 3u);
    tick(150u);
    s_arm = RCNODE_SRV_ARM_ASK;
    const uint32_t t1 = l.ask_ms;
    while (g.now - t1 < SNL_CARD_MS - 1u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.refusals, 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
    /* A DISARM while the card waits closes it with SAFE. */
    up();
    post(SERVO_CMD_ARM, 0u, 3u);
    tick(150u);
    post(SERVO_CMD_DISARM, 0u, 3u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.safes_sent, 1u);
    CHECK_EQ(l.refusals, 1u);
    /* The controller refusing the ARM: a panel standing stopped. */
    up();
    g.stopped = true;
    run(&g, 1u);
    post(SERVO_CMD_ARM, 0u, 3u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    /* A port out of range. */
    up();
    post(SERVO_CMD_ARM, 0u, 0u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    post(SERVO_CMD_ARM, 0u, 10u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.refusals, 2u);
}

TEST_CASE(the_card_wait_rides_the_clock_wrap)
{
    up_at(UINT32_MAX - 1000u);
    post(SERVO_CMD_ARM, 0u, 3u);
    tick(150u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(2000u);                        /* past the wrap */
    CHECK(g.now < 5000u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    s_arm = RCNODE_SRV_ARMED;
    tick(150u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    post(SERVO_CMD_POSITION, 2000u, 3u);
    tick(60u);
    CHECK_EQ(l.sent, RCNODE_CMD_MAX);
}

TEST_CASE(a_node_armed_all_along_counts_after_1000ms_and_never_from_before_a_safe)
{
    /* The node ARMED by ARM NODE before the screen's ARM: no card goes
     * (nothing written by the pair), the run counts after 1000ms. */
    up();
    s_arm = RCNODE_SRV_ARMED;
    tick(200u);
    post(SERVO_CMD_ARM, 0u, 3u);
    g.c.arm_due = false;              /* the pair holds it ARMED already */
    const uint32_t t0 = l.ask_ms;
    while (g.now - t0 < SNL_SETTLE_MS - 1u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    /* A SAFE went to the node after the ask while its frames still read
     * ARMED: the run waits for a frame that reads otherwise, then for
     * ARMED again. */
    up();
    s_arm = RCNODE_SRV_ARMED;
    tick(200u);
    post(SERVO_CMD_ARM, 0u, 3u);
    g.c.arm_due = false;
    CHECK(srv_node_safe(&g.c));
    tick(SNL_SETTLE_MS - 200u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    s_arm = RCNODE_SRV_SAFE;
    tick(100u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK(l.seen_off);
}

TEST_CASE(the_arm_goes_through_the_bench_pair)
{
    up();
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);      /* the first call takes the counts */
    bench_pair_t p;
    bench_pair_init(&p);
    clear_writes(&g);
    post(SERVO_CMD_ARM, 0u, 3u);
    /* The pair takes the ask: the controller's own ARM is dropped. */
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(asks.arm);
    CHECK(!g.c.arm_due);
    pair_node_t n;
    srv_pair_node(&g.c, g.now, &n);
    const pair_local_t loc = { false, false, false, 0u, false };
    pair_need_t need;
    srv_pair_ask_need(&asks, &need);
    pair_act_t pa;
    CHECK_EQ(bench_pair_arm(&p, &need, &loc, &n, g.now, &pa), PAIR_OK);
    CHECK(pa.srv_arm);
    CHECK(!pa.local_arm);
    srv_pair_own(&g.c, &seen, &pa, false, g.now);
    tick(150u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(300u);
    s_arm = RCNODE_SRV_ARMED;
    tick(150u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    post(SERVO_CMD_POSITION, 1250u, 3u);
    tick(60u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 1u);
    /* The pair refusing (the local bench ARMED: DISARM first): no card,
     * the screen's ARM ends refused at 1000ms. */
    up();
    memset(&seen, 0, sizeof seen);
    srv_pair_take(&g.c, &seen, &asks);
    bench_pair_init(&p);
    post(SERVO_CMD_ARM, 0u, 3u);
    srv_pair_take(&g.c, &seen, &asks);
    CHECK(asks.arm);
    srv_pair_node(&g.c, g.now, &n);
    const pair_local_t armed = { true, false, false, 0u, false };
    CHECK_EQ(bench_pair_arm(&p, &need, &armed, &n, g.now, &pa),
             PAIR_LOCAL_FIRST);
    CHECK(!pa.srv_arm);
    tick(SNL_CARD_SENT_MS);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
}

TEST_CASE(a_sweep_under_1000ms_is_refused_and_one_of_1000ms_runs)
{
    /* 999ms is 1001 thousandths of a cycle a second, 1000ms 1000. */
    CHECK(snl_sweep_too_fast(1001u));
    CHECK(!snl_sweep_too_fast(1000u));
    CHECK(!snl_sweep_too_fast(SWEEP_MHZ_MIN));
    up();
    armed_on_s3();
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_SWEEP;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.sweep_kind = SWEEP_TRIANGLE;
    c.sweep_mhz = 1001u;
    c.sweep_span = 400u;
    c.start_seq = 5u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.starts, 0u);
    CHECK_EQ(l.drv, SNL_DRV_REST);
    c.sweep_mhz = 1000u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.starts, 1u);
    CHECK_EQ(l.start_seq, 5u);
    CHECK_EQ(l.start_from, SERVO_SWEEP_FROM_REST);
    /* A repeat keeps the curve. */
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.starts, 1u);
    const unsigned at = g.nw;
    tick(1000u);
    /* A triangle of 1s over 400 units: CMDs every 50ms or more, from
     * 100 to 900. */
    const unsigned n = writes_of(&g, RCNODE_OP_SRV_CMD, at);
    CHECK(n >= 15u && n <= 20u);
    uint16_t lo = 1000u;
    uint16_t hi = 0u;
    uint32_t prev = 0u;
    bool first = true;
    for (unsigned i = at; i < g.nw; ++i) {
        if (g.w[i].op != RCNODE_OP_SRV_CMD) {
            continue;
        }
        const uint16_t v = g.w[i].cmd[2];
        lo = v < lo ? v : lo;
        hi = v > hi ? v : hi;
        CHECK(first || g.w_ms[i] - prev >= SRV_CMD_MS);
        prev = g.w_ms[i];
        first = false;
    }
    CHECK(lo <= 150u && hi >= 850u);
    CHECK(lo >= 100u && hi <= 900u);
    /* HOLD: held where it is, its phase acknowledged; no CMD while held. */
    c.kind = SERVO_CMD_HOLD;
    c.pause_seq = 9u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.helds, 1u);
    CHECK_EQ(l.pause_seq, 9u);
    tick(60u);
    const unsigned held = g.nw;
    tick(300u);
    CHECK(distinct_cmds(held) <= 1u);   /* refreshed where it holds */
    /* The resume carries the curve on. */
    c.kind = SERVO_CMD_SWEEP;
    c.resume = true;
    c.start_seq = 6u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.starts, 2u);
    CHECK_EQ(l.start_from, SERVO_SWEEP_RESUMED);
    tick(200u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_CMD, held) >= 2u);
    /* A new curve while sweeping carries on from here. */
    c.resume = false;
    c.start_seq = 7u;
    c.sweep_kind = SWEEP_SINE;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.start_from, SERVO_SWEEP_FROM_HERE);
    /* A HOLD with no sweep holds; a position ends it. */
    post(SERVO_CMD_POSITION, 1500u, 3u);
    c.kind = SERVO_CMD_HOLD;
    snl_post(&l, &c, 3u, &g.c, g.now);
    CHECK_EQ(l.drv, SNL_DRV_HOLD);
    CHECK_EQ(l.helds, 1u);
}

TEST_CASE(speed_slews_the_output_and_another_port_arm_sends_safe_first)
{
    up();
    armed_on_s3();
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_POSITION;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.value_us = 2000u;
    c.slew_per_s = 1000u;        /* the whole range in 1s */
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(100u);
    /* From the rest (500) towards 1000 at 1 unit a ms. */
    CHECK(snl_output(&l) >= 595u && snl_output(&l) <= 605u);
    tick(500u);
    CHECK_EQ(snl_output(&l), RCNODE_CMD_MAX);
    c.value_us = 1000u;
    snl_post(&l, &c, 3u, &g.c, g.now);
    tick(250u);
    CHECK(snl_output(&l) >= 745u && snl_output(&l) <= 755u);
    /* ARM on S4 while S3's run stands: SAFE first, then the ask. */
    const unsigned at = g.nw;
    post(SERVO_CMD_ARM, 0u, 4u);
    CHECK_EQ(l.end, SNL_END_PORT);
    CHECK_EQ(l.safes_sent, 1u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK_EQ(l.port, 4u);
    tick(50u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_SAFE, at) >= 1u);
    /* ARM again on the port whose ask stands: nothing new. */
    const uint32_t asks = g.c.arm_asks;
    post(SERVO_CMD_ARM, 0u, 4u);
    CHECK_EQ(g.c.arm_asks, asks);
    /* NULLs do nothing. */
    snl_post(NULL, &c, 3u, &g.c, g.now);
    snl_post(&l, NULL, 3u, &g.c, g.now);
    snl_step(NULL, &g.c, g.now);
    snl_init(NULL);
    snl_set_range(NULL, NULL);
    snl_step(&l, NULL, g.now);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_LINK);
}

/* The node's ARMED read at 11000ms, not before: refused, and SAFE goes to
 * the node; at 10999ms it counts. */
TEST_CASE(an_armed_read_at_the_card_waits_end_is_given_up)
{
    for (uint32_t late = 0u; late < 2u; ++late) {
        up();
        post(SERVO_CMD_ARM, 0u, 3u);
        tick(150u);
        s_arm = RCNODE_SRV_ARM_ASK;
        tick(300u);
        const uint32_t t0 = l.ask_ms;
        while (g.now - t0 < SNL_CARD_MS - 2u) {
            tick(1u);
        }
        CHECK_EQ(snl_state(&l), SNL_ASKED);
        g.now += 1u + late;
        s_arm = RCNODE_SRV_ARMED;
        frame(&g, s_arm, 0u, s_ports);
        snl_step(&l, &g.c, g.now);
        CHECK_EQ(snl_state(&l), late != 0u ? SNL_IDLE : SNL_ARMED);
        CHECK_EQ(l.safes_sent, late);
        CHECK_EQ(l.refusals, late);
    }
}

/** @brief ARM on S3 with the range 950 to 2050us on programming port 2,
 *         its ask read back. */
static rio_pulse_ask_t port_asked(void)
{
    const snl_range_t r = { true, 950u, 2050u, 2u };
    rio_pulse_ask_t a;
    up();
    clear_writes(&g);
    snl_set_range(&l, &r);
    snl_pulse(&l, &a);
    CHECK(!a.on);
    post(SERVO_CMD_ARM, 0u, 3u);
    snl_pulse(&l, &a);
    return a;
}

/* A run on a programming port: the port is set up before the node's card
 * opens, the output goes to it and never as SRV_CMD, its range stands for
 * the session, and the port refusing a command ends it, SAFE sent. */
TEST_CASE(a_programming_port_is_set_up_before_the_card_and_takes_the_output)
{
    rio_pulse_ask_t a = port_asked();
    CHECK(a.on);
    CHECK(!a.drive);
    CHECK_EQ(a.k, 3u);
    CHECK_EQ(a.port, 1u);
    CHECK_EQ(a.min_us, 950u);
    CHECK_EQ(a.max_us, 2050u);
    CHECK_EQ(a.cmd, 500u);
    tick(200u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    snl_pulse_state(&l, a.seq + 1u, RIO_PULSE_READY);   /* another ask's */
    tick(50u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    snl_pulse_state(&l, a.seq, RIO_PULSE_READY);
    tick(150u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(200u);
    s_arm = RCNODE_SRV_ARMED;
    tick(150u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    snl_pulse(&l, &a);
    CHECK(a.drive);
    CHECK_EQ(a.cmd, 500u);
    /* The range of a later command does not move the port's. */
    const snl_range_t other = { true, 1000u, 2000u, 0u };
    snl_set_range(&l, &other);
    post(SERVO_CMD_POSITION, 2000u, 3u);
    tick(1000u);
    snl_pulse(&l, &a);
    CHECK_EQ(a.cmd, 955u);
    CHECK_EQ(a.max_us, 2050u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
    snl_pulse_state(&l, a.seq, RIO_PULSE_REFUSED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_PULSE);
    CHECK_EQ(l.safes_sent, 1u);
    snl_pulse(&l, &a);
    CHECK(!a.on);
    /* Idle, the next range counts again. */
    snl_set_range(&l, &other);
    CHECK_EQ(l.range.pport, 0u);
}

/* The port not set up: refused, or no answer at 1000ms and not at 999; a
 * STOP or a DISARM before it.  No card opens. */
TEST_CASE(a_programming_port_not_set_up_opens_no_card)
{
    rio_pulse_ask_t a = port_asked();
    snl_pulse_state(&l, a.seq, RIO_PULSE_REFUSED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    CHECK_EQ(l.refused, 77u);
    (void)port_asked();
    const uint32_t t0 = l.ask_ms;
    while (g.now - t0 < SNL_PREP_MS - 1u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    tick(1u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    /* READY at 1000ms, the session's steps held up until then: too late. */
    a = port_asked();
    g.now += SNL_PREP_MS;
    snl_pulse_state(&l, a.seq, RIO_PULSE_READY);
    g.c.frame_ms = g.now;               /* the link and the stream stand */
    g.c.wm.win_ms = g.now;
    snl_step(&l, &g.c, g.now);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    /* READY, but the node's bond gone meanwhile: the ARM is refused. */
    a = port_asked();
    snl_pulse_state(&l, a.seq, RIO_PULSE_READY);
    g.c.bonded = false;
    snl_step(&l, &g.c, g.now);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_REFUSED);
    CHECK(!g.c.arm_due);
    a = port_asked();
    g.stopped = true;
    ++g.stop_seq;
    tick(2u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    snl_pulse(&l, &a);
    CHECK(!a.on);
    (void)port_asked();
    post(SERVO_CMD_DISARM, 0u, 3u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    tick(200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    snl_pulse(NULL, &a);
    CHECK(!a.on);
    /* A session on a slot asks no port. */
    up();
    post(SERVO_CMD_ARM, 0u, 3u);
    CHECK_EQ(snl_state(&l), SNL_ASKED);
    snl_pulse(&l, &a);
    CHECK(!a.on);
    snl_pulse(&l, NULL);
    snl_pulse_state(NULL, 0u, 0u);
}

int main(void)
{
    RUN(a_programming_port_is_set_up_before_the_card_and_takes_the_output);
    RUN(a_programming_port_not_set_up_opens_no_card);
    RUN(an_armed_read_at_the_card_waits_end_is_given_up);
    RUN(a_node_run_asks_surface_roles_and_sends_no_cmd_before_armed);
    RUN(the_cmd_goes_on_change_and_at_most_every_50ms);
    RUN(a_cmd_150ms_old_is_not_sent_one_149ms_old_is);
    RUN(a_safe_drops_the_cmd_owed);
    RUN(the_end_drops_a_cmd_still_waiting_for_the_writer);
    RUN(a_cmd_dropped_unsent_for_its_age_goes_again);
    RUN(the_pulse_maps_onto_the_node_channel_range_with_none_elsewhere);
    RUN(every_end_stops_the_cmds);
    RUN(the_stream_ends_the_run_at_300ms_not_at_299);
    RUN(the_card_wait_ends_refused_at_its_limits);
    RUN(the_card_wait_rides_the_clock_wrap);
    RUN(a_node_armed_all_along_counts_after_1000ms_and_never_from_before_a_safe);
    RUN(the_arm_goes_through_the_bench_pair);
    RUN(a_sweep_under_1000ms_is_refused_and_one_of_1000ms_runs);
    RUN(speed_slews_the_output_and_another_port_arm_sends_safe_first);
    return test_summary("servo_node_link");
}
