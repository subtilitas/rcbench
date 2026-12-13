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
 * - a_new_pulse_range_keeps_the_output_pulse_and_slews_from_it
 * - a_new_session_starts_from_the_node_rest_not_the_last_profile
 * - a_held_output_goes_again_every_100ms_before_the_iomcu_timeout
 * - the_target_armed_state_is_the_node_session_on_that_port
 * - an_arm_after_a_touch_loss_is_refused_before_the_node_is_asked
 * - a_refused_replacement_stops_the_running_sweep_where_it_is
 * - the_same_curve_restated_under_new_speed_keeps_its_phase
 * - a_servo_run_arms_surfaces_only_and_arm_node_every_role
 * - a_running_node_sweep_is_watched_and_a_stall_stop_ends_it
 * - a_full_ring_ends_the_session_for_every_sweep_stop
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

#include "bench_pair.h"
#include "outputs.h"
#include "servo_node_link.h"
#include "srv_pair.h"

/** @brief The rig, the session and the arm state the node's frames show. */
static rig_t   g;
static snl_t   l;
static uint8_t s_arm;
static uint16_t s_ports; /**< the node's powered ports, bit k-1 port k */

/** @brief A node with the stream at 50ms, SAFE, and a session with the
 *         range 1000 to 2000us; the clock starts at @p t0. */
static void up_at(uint32_t t0)
{
    memset(&g, 0, sizeof g);
    g.now = t0;
    g.proto = RCNODE_PROTO;
    g.role = RCNODE_ROLE_SERVO;
    g.board = RCNODE_BOARD_ES3C28P;
    g.alive = true;
    g.old_node = false;
    g.stream_ms = 50u;
    srv_node_init(&g.c);
    config(&g, true, AR_ADDR);
    srv_node_radio(&g.c, IMU_RADIO_READY, g.now);
    srv_node_win_rate(&g.c, 1u);
    s_arm = RCNODE_SRV_SAFE;
    s_ports = 0u;
    snl_init(&l);
    const snl_range_t r = { true, 1000u, 2000u };
    snl_set_range(&l, &r);
    for (unsigned t = 0; t < 300u; ++t) {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, 0u, s_ports);
        }
        run(&g, 1u);
    }
}

/** @brief up_at() at 1000ms. */
static void up(void) { up_at(1000u); }

/** @brief @p ms of the rig with a frame every 100ms and the session's
 *         step after each ms. */
static void tick(uint32_t ms)
{
    for (uint32_t t = 0; t < ms; ++t) {
        if (g.now % 100u == 0u) {
            frame(&g, s_arm, 0u, s_ports);
        }
        run(&g, 1u);
        snl_step(&l, &g.c, g.now);
    }
}

/** @brief A command of @p kind for port @p port. */
static void post(servo_cmd_kind_t kind, uint16_t us, unsigned port)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = kind;
    c.value_us = us;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.ask = 77u;
    snl_post(&l, &c, port, &g.c, g.now);
}

/** @brief ARM on port 3, the node's card confirmed: the session ARMED. */
static void armed_on_s3(void)
{
    post(SERVO_CMD_ARM, 0u, 3u);
    tick(150u);
    s_arm = RCNODE_SRV_ARM_ASK;
    tick(200u);
    s_arm = RCNODE_SRV_ARMED;
    tick(150u);
}

/** @brief The values S3's SRV_CMDs took from write @p from on, counted
 *         once each: 1 for a held output however often it is refreshed. */
static unsigned distinct_cmds(unsigned from)
{
    uint16_t seen[64];
    unsigned n = 0u;
    for (unsigned i = from; i < g.nw; ++i) {
        if (g.w[i].op != RCNODE_OP_SRV_CMD) {
            continue;
        }
        bool have = false;
        for (unsigned k = 0; k < n; ++k) {
            have = have || seen[k] == g.w[i].cmd[2];
        }
        if (!have && n < 64u) {
            seen[n++] = g.w[i].cmd[2];
        }
    }
    return n;
}

/** @brief The last SRV_CMD the node took, at index found; NULL none. */
static const rcnode_ctl_t *last_cmd(void)
{
    for (unsigned i = g.nw; i > 0u; --i) {
        if (g.w[i - 1u].op == RCNODE_OP_SRV_CMD) {
            return &g.w[i - 1u];
        }
    }
    return NULL;
}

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
    const pair_local_t loc = { false, false, false, 0u };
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
    const pair_local_t armed = { true, false, false, 0u };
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
    const pair_local_t loc = { false, false, false, 0u };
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
    const pair_local_t loc = { false, false, false, 0u };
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

static servo_cmd_t sine_cmd(uint16_t mhz, uint16_t seq);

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

/** @brief A sine of @p mhz, 400 units, on S3, start sequence @p seq. */
static servo_cmd_t sine_cmd(uint16_t mhz, uint16_t seq)
{
    servo_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = SERVO_CMD_SWEEP;
    c.min_us = 1000u;
    c.max_us = 2000u;
    c.sweep_kind = SWEEP_SINE;
    c.sweep_mhz = mhz;
    c.sweep_span = 400u;
    c.start_seq = seq;
    return c;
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
 * target; a session ARMED on the target's own port for a node one. */
TEST_CASE(the_target_armed_state_is_the_node_session_on_that_port)
{
    CHECK(snl_target_armed(true, 0u, SNL_IDLE, 0u));
    CHECK(!snl_target_armed(false, 0u, SNL_ARMED, 3u));
    CHECK(snl_target_armed(false, 3u, SNL_ARMED, 3u));
    CHECK(!snl_target_armed(true, 3u, SNL_IDLE, 3u));
    CHECK(!snl_target_armed(true, 3u, SNL_ASKED, 3u));
    CHECK(!snl_target_armed(false, 4u, SNL_ARMED, 3u));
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

int main(void)
{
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
    RUN(a_new_pulse_range_keeps_the_output_pulse_and_slews_from_it);
    RUN(a_new_session_starts_from_the_node_rest_not_the_last_profile);
    RUN(a_held_output_goes_again_every_100ms_before_the_iomcu_timeout);
    RUN(the_target_armed_state_is_the_node_session_on_that_port);
    RUN(an_arm_after_a_touch_loss_is_refused_before_the_node_is_asked);
    RUN(a_refused_replacement_stops_the_running_sweep_where_it_is);
    RUN(the_same_curve_restated_under_new_speed_keeps_its_phase);
    RUN(a_servo_run_arms_surfaces_only_and_arm_node_every_role);
    RUN(a_running_node_sweep_is_watched_and_a_stall_stop_ends_it);
    RUN(a_full_ring_ends_the_session_for_every_sweep_stop);
    return test_summary("servo_node_link");
}
