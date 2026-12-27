/**
 * @file test_servo_node_gap.c
 * @brief The commands of a SERVO run on a node slot (SRV_CMD) absent while
 *        the node stays ARMED: the panel's controller and session
 *        (srv_node.h, servo_node_link.h) over a link whose writes take a
 *        given time, the node's own policy and command judgement
 *        (node_srv_policy.c, node_srv_win.c) and the IOmcu's bank
 *        (outputs.c) behind them.
 *
 * SPDX-License-Identifier: MIT
 */
#include "snl_rig.h"

#include "heartbeat.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "node_srv_bind.h"
#include "node_srv_policy.h"
#include "node_srv_poll.h"
#include "node_srv_win.h"
#include "outputs_pages.h"

/** @brief S3's channel in the bank. */
#define CH 2u

static node_srv_pol_t  s_pol;    /**< the node's policy */
static node_srv_view_t s_view;   /**< what it read of its IOmcu */
static outputs_t       s_bank;   /**< the IOmcu's outputs */
static unsigned        s_took;   /**< writes of the rig the node acted on */
static unsigned        s_cmds;   /**< commands written to the bank */
static uint32_t        s_ka_at, s_ka_gap;  /**< the longest KEEPALIVE gap */

/** @brief The pulse on S3's pin, us. */
static uint16_t pulse(void) { return outputs_pulse_us(&s_bank, CH); }

/** @brief The node acts on the writes it took. */
static void node_takes(void)
{
    for (; s_took < g.nw; ++s_took) {
        const rcnode_ctl_t *w = &g.w[s_took];
        uint16_t m = 0u;
        switch (w->op) {
        case RCNODE_OP_SRV_KA:
        case RCNODE_OP_SRV_KAT:
            s_ka_gap = g.now - s_ka_at > s_ka_gap ? g.now - s_ka_at : s_ka_gap;
            s_ka_at = g.now;
            node_srv_pol_keepalive(&s_pol, g.now, (w->ka & RCNODE_KA_STOP) != 0u);
            break;
        case RCNODE_OP_SRV_SAFE:
            node_srv_pol_safe(&s_pol);
            break;
        case RCNODE_OP_SRV_STOP:
            node_srv_pol_stop(&s_pol, g.now);
            break;
        case RCNODE_OP_SRV_CMD:
            if (nsw_judge_cmd(&s_view, node_srv_pol_power_on(&s_pol, g.now),
                              w->cmd, 0u, &m) == RCNODE_SOY_OK
                && m == (1u << 2)) {
                CHECK(outputs_set(&s_bank, CH, w->cmd[2], g.now));
                ++s_cmds;
            }
            break;
        default:
            break;
        }
    }
    if (g.nw > AR_WRITES / 2u) {
        clear_writes(&g);
        s_took = 0u;
    }
}

/** @brief @p ms of the panel, the node and its IOmcu. */
static void go(uint32_t ms)
{
    for (uint32_t t = 0u; t < ms; ++t) {
        s_arm = s_pol.arm == NODE_SRV_ARMED ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE;
        tick(1u);
        node_takes();
        node_srv_pol_answer(&s_pol, g.now);
        node_srv_pol_status(&s_pol, g.now, 0u);
        node_srv_out_t o;
        node_srv_pol_step(&s_pol, g.now, &o);
        if (o.off) {
            node_srv_pol_off_done(&s_pol, o.off_gen);
        }
        if (s_pol.arm != NODE_SRV_ARMED && outputs_armed_roles(&s_bank) != 0u) {
            outputs_arm_roles(&s_bank, 0u, g.now);
        }
        outputs_step(&s_bank, g.now);
    }
}

/** @brief Every channel of @p cmd at @p v. */
static void cmds_of(uint16_t *cmd, uint16_t v)
{
    for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = v;
    }
}

/** @brief A LIVE run on S3 ARMED, holding 1800us. */
static void live_run(void)
{
    up();
    armed_on_s3();
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    node_srv_out_t o;
    node_srv_pol_init(&s_pol, g.now);
    node_srv_pol_answer(&s_pol, g.now);
    CHECK(node_srv_pol_identity(&s_pol, 4u, 47u, 4u));
    node_srv_pol_step(&s_pol, g.now, &o);
    node_srv_pol_off_done(&s_pol, o.off_gen);
    node_srv_pol_ble(&s_pol, g.now, true);
    node_srv_pol_accept(&s_pol);
    node_srv_pol_keepalive(&s_pol, g.now, false);
    CHECK_EQ(node_srv_pol_arm(&s_pol, g.now, LINK_ARM_SURFACE), NODE_SRV_ARM_OK);
    s_pol.arm = NODE_SRV_ARMED;         /* the arming frame acknowledged */
    memset(&s_view, 0, sizeof s_view);
    s_view.pol.panel = NODE_SRV_LINKED;
    s_view.linked = true;
    s_view.board = NODE_SRV_IOMCU_BOARD_RSN9;
    s_view.identity[LINK_ID_PROTOCOL_MINOR] = 47u;
    s_view.read_rows = 0xFFFFFFFFu;
    for (unsigned k = 0; k < LINK_PA_CHANNELS; ++k) {
        s_view.pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;
    }
    uint16_t *os = &s_view.outputs[CH * LINK_OS_STRIDE];
    os[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    os[LINK_OS_PIN] = nsb_pin(s_view.board, 2u);
    os[LINK_OS_RANGE] = LINK_OS_RANGE_OF(CH, 1u);
    os[LINK_OS_RATE_HZ] = 50u;
    s_view.chan_cfg[CH * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    outputs_init(&s_bank, g.now);
    uint16_t cfg[LINK_CC_ALL];
    outputs_chan_cfg_defaults(cfg);
    outputs_chan_cfg_defaults(&cfg[LINK_CC_COUNT]);
    cfg[CH * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    outputs_chan_cfg_apply(&s_bank, cfg);
    outputs_arm_roles(&s_bank, (uint8_t)OUT_ROLE_BIT(OUT_ROLE_SURFACE), g.now);
    clear_writes(&g);
    s_took = 0u;
    s_cmds = 0u;
    s_ka_at = g.now;
    s_ka_gap = 0u;
    post(SERVO_CMD_POSITION, 1800u, 3u);
    go(300u);
    CHECK_EQ(pulse(), 1800u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
}

/** @brief Until @p ms passed or the servo left 1800us. */
static uint32_t held_for(uint32_t ms)
{
    uint32_t n = 0u;
    while (n < ms && pulse() == 1800u) {
        go(1u);
        ++n;
    }
    return n;
}

/* A link whose writes take 150ms or more: the KEEPALIVE is due again at
 * each answer, so the node stays ARMED and no command goes between.  The
 * servo leaves its position 500ms after the last command; before that the
 * run ends as one error, SAFE goes to the node, and with the link fast
 * again the servo does not jump back. */
TEST_CASE(no_command_between_keepalives_ends_the_run_and_no_jump_follows)
{
    static const uint32_t k_l[] = { 150u, 160u, 200u, 240u };
    for (size_t i = 0; i < sizeof k_l / sizeof k_l[0]; ++i) {
        live_run();
        const unsigned cmds = s_cmds;
        uint32_t ended = 0u;
        g.wr_delay = k_l[i];
        for (uint32_t t = 1u; t <= 600u; ++t) {
            go(1u);
            if (ended == 0u && snl_state(&l) == SNL_IDLE) {
                ended = t;
                CHECK_EQ(pulse(), 1800u);       /* before it left */
            }
        }
        CHECK(ended != 0u && ended <= SRV_CMD_GAP_MS + 1u);
        CHECK_EQ(l.end, SNL_END_CMD);
        CHECK_EQ(s_cmds, cmds);
        CHECK(s_ka_gap < NODE_SRV_KA_MS);       /* never PANEL LOST */
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        CHECK_EQ(g.c.cmd_gaps, 1u);
        /* The link fast again: no command, no jump back. */
        g.wr_delay = 0u;
        for (int t = 0; t < 600; ++t) {
            const bool away = pulse() != 1800u;
            go(1u);
            CHECK(!away || pulse() != 1800u);
        }
        CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
        CHECK_EQ(s_cmds, cmds);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        /* The next run commands again. */
        s_arm = RCNODE_SRV_SAFE;
        armed_on_s3();
        CHECK_EQ(snl_state(&l), SNL_ARMED);
        CHECK(!g.c.cmd_lost);
    }
}

/* Every write at up to 149ms: a command goes between two KEEPALIVEs. */
TEST_CASE(a_link_of_149ms_a_write_keeps_the_run)
{
    for (uint32_t w = 1u; w < 150u; w += w < 140u ? 20u : 1u) {
        live_run();
        g.wr_delay = w;
        CHECK_EQ(held_for(2000u), 2000u);
        CHECK_EQ(snl_state(&l), SNL_ARMED);
        CHECK_EQ(srv_node_errors(&g.c), 0u);
        CHECK_EQ(s_pol.arm, NODE_SRV_ARMED);
    }
}

/* A write of the screens' between two commands, beside the KEEPALIVE: on a
 * link of up to 85ms a write the run goes on, whenever it is asked. */
TEST_CASE(another_write_between_two_commands_keeps_the_run_to_85ms)
{
    for (uint32_t w = 5u; w <= 85u; w += 10u) {
        for (uint32_t phase = 0u; phase < 300u; phase += 11u) {
            live_run();
            g.wr_delay = w;
            go(300u + phase);
            CHECK(srv_node_peaks(&g.c, RCNODE_SPK_PEAKS));
            CHECK_EQ(held_for(1500u), 1500u);
            CHECK_EQ(srv_node_errors(&g.c), 0u);
        }
    }
}

/* One write held up to 299ms, beginning anywhere in the 100ms between two
 * refreshes, on a link of 15ms a write: as long as the node's own 300ms on
 * the KEEPALIVE holds it ARMED, the run goes on and the servo stands. */
TEST_CASE(one_disturbance_within_the_nodes_300ms_ends_nothing)
{
    unsigned rode = 0u, lost = 0u;
    for (uint32_t d = 20u; d < 300u; d += d < 220u ? 40u : 9u) {
        for (uint32_t phase = 0u; phase < 100u; phase += 7u) {
            live_run();
            g.wr_delay = 15u;
            go(200u + phase);
            while (g.wr_held) {
                go(1u);
            }
            g.wr_delay = d;
            while (!g.wr_held) {
                go(1u);
            }
            g.wr_delay = 15u;
            const uint32_t held = held_for(900u);
            if (s_pol.arm == NODE_SRV_ARMED) {
                ++rode;
                CHECK_EQ(held, 900u);
                CHECK_EQ(snl_state(&l), SNL_ARMED);
                CHECK_EQ(srv_node_errors(&g.c), 0u);
            } else {
                ++lost;                 /* PANEL LOST on the node */
            }
        }
    }
    CHECK(rode > 100u);
    CHECK(lost > 0u);
}

/** @brief A run on S3 at 1800us on the bare rig, a write just sent and
 *         held for good, the last command taken sent at the time returned. */
static uint32_t held_write(void)
{
    up();
    armed_on_s3();
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(200u);
    g.wr_delay = 5000u;
    while (!g.wr_held) {
        tick(1u);
    }
    return g.c.cmd_took_ms;
}

/* 449ms after the last command taken was sent the run goes on, at 450ms it
 * ends; a command answered at 450ms does not excuse it, one at 449ms does. */
TEST_CASE(the_gap_is_judged_at_450ms_before_the_answer)
{
    const uint32_t from = held_write();
    while (g.now - from < SRV_CMD_GAP_MS - 1u) {
        tick(1u);
    }
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    tick(1u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK(g.c.safe_due);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_CMD);
    tick(300u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);        /* once */
    for (uint32_t late = 0u; late < 2u; ++late) {
        up();
        armed_on_s3();
        post(SERVO_CMD_POSITION, 1800u, 3u);
        tick(200u);
        while (!g.c.cmd_due) {              /* handed, not sent yet */
            tick(1u);
        }
        const uint32_t took = g.c.cmd_took_ms;
        g.wr_delay = 5000u;
        for (int t = 0; t < 10 && !g.wr_held; ++t) {
            tick(1u);
        }
        CHECK(g.wr_held);
        CHECK_EQ(g.wr_act.data[0], RCNODE_OP_SRV_CMD);
        g.wr_due = took + SRV_CMD_GAP_MS - 1u + late;
        g.wr_delay = 0u;
        while ((int32_t)(g.now - g.wr_due) < 0) {
            tick(1u);
        }
        tick(5u);
        CHECK_EQ(srv_node_errors(&g.c), late);
        CHECK_EQ(snl_state(&l), late != 0u ? SNL_IDLE : SNL_ARMED);
    }
}

/* A sweep is ended the same way. */
TEST_CASE(a_sweep_without_commands_ends_as_well)
{
    live_run();
    const servo_cmd_t c = sine_cmd(500u, 9u);
    snl_post(&l, &c, 3u, &g.c, g.now);
    go(400u);
    CHECK_EQ(l.drv, SNL_DRV_SWEEP);
    const unsigned cmds = s_cmds;
    g.wr_delay = 160u;
    go(600u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_CMD);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(s_cmds, cmds);
}

/* No gap without commands: a run ARMED that commanded nothing yet, a run
 * that ended, a command of no port. */
TEST_CASE(no_commands_asked_is_no_gap)
{
    up();
    armed_on_s3();
    tick(1500u);
    CHECK_EQ(snl_state(&l), SNL_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    uint16_t none[RCNODE_SRV_CH];
    for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
        none[k] = RCNODE_CMD_NONE;
    }
    CHECK(srv_node_cmd(&g.c, none, g.now));
    CHECK(!g.c.cmd_on);
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(100u);
    CHECK(g.c.cmd_on);
    /* DISARM, the node's frame ARMED for another 1000ms. */
    post(SERVO_CMD_DISARM, 0u, 3u);
    CHECK(!g.c.cmd_on);
    tick(1000u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    /* A STOP, the frame ARMED after it. */
    up();
    armed_on_s3();
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(200u);
    g.stopped = true;
    ++g.stop_seq;
    tick(1000u);
    CHECK_EQ(l.end, SNL_END_STOP);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
}

/* A command of the last sender answered after the next one began does not
 * set the next one's count back. */
TEST_CASE(an_answer_from_before_the_commands_began_does_not_count)
{
    up();
    armed_on_s3();
    post(SERVO_CMD_POSITION, 1500u, 3u);
    tick(200u);
    while (!g.c.cmd_due) {
        tick(1u);
    }
    g.wr_delay = 40u;
    while (!g.wr_held) {
        tick(1u);
    }
    CHECK_EQ(g.wr_act.data[0], RCNODE_OP_SRV_CMD);
    srv_node_cmd_drop(&g.c);
    run(&g, 20u);
    uint16_t cmd[RCNODE_SRV_CH];
    cmds_of(cmd, 500u);
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    const uint32_t from = g.now;
    g.wr_delay = 0u;
    while (g.wr_held) {
        run(&g, 1u);
    }
    CHECK_EQ(g.c.cmd_took_ms, from);
}

/** @brief Holds the next CMD in flight, @p at its position, for 40ms. */
static void cmd_in_flight(uint16_t at)
{
    up();
    armed_on_s3();
    post(SERVO_CMD_POSITION, at, 3u);
    tick(200u);
    while (!g.c.cmd_due) {
        tick(1u);
    }
    g.wr_delay = 40u;
    while (!g.wr_held) {
        tick(1u);
    }
    CHECK_EQ(g.wr_act.data[0], RCNODE_OP_SRV_CMD);
}

/** @brief The write in flight answered. */
static void answered(void)
{
    while (g.wr_held) {
        run(&g, 1u);
    }
}

/* The middle asked while a command off it is in flight: the answer is of
 * the one off it, so the servo is away until the middle is taken. */
TEST_CASE(the_middle_asked_behind_a_command_off_it_is_not_there_yet)
{
    cmd_in_flight(1800u);
    uint16_t cmd[RCNODE_SRV_CH];
    cmds_of(cmd, 500u);
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    g.wr_delay = 0u;
    answered();
    CHECK(g.c.cmd_away);
    run(&g, 60u);
    CHECK(!g.c.cmd_due);
    CHECK(!g.c.cmd_away);
}

/* A command off the middle asked while one of the middle is in flight: the
 * answer neither ends its count nor sets it back. */
TEST_CASE(a_command_off_the_middle_counts_on_past_an_older_answer)
{
    cmd_in_flight(1500u);
    CHECK(!g.c.cmd_away);
    run(&g, 20u);
    uint16_t cmd[RCNODE_SRV_CH];
    cmds_of(cmd, 800u);
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    const uint32_t from = g.now;
    CHECK(g.c.cmd_away);
    answered();
    CHECK(g.c.cmd_away);
    CHECK_EQ(g.c.cmd_took_ms, from);
}

/* At their rest the servos are let go unmoved: no command taken for 4000ms
 * is the error, not for 3999.  A command off the rest that waits counts
 * from its ask, 450ms. */
TEST_CASE(at_the_rest_the_limit_is_4000ms_until_a_command_leaves_it)
{
    for (uint32_t late = 0u; late < 2u; ++late) {
        up();
        armed_on_s3();
        g.wr_delay = 160u;            /* KEEPALIVEs alone */
        while (!g.wr_held) {
            tick(1u);
        }
        post(SERVO_CMD_POSITION, 1500u, 3u);
        tick(1u);
        const uint32_t from = g.c.cmd_took_ms;
        while (g.now - from < SRV_CMD_REST_MS - 1u + late) {
            tick(1u);
        }
        CHECK_EQ(srv_node_errors(&g.c), late);
    }
    up();
    armed_on_s3();
    g.wr_delay = 160u;            /* KEEPALIVEs alone */
    while (!g.wr_held) {
        tick(1u);
    }
    post(SERVO_CMD_POSITION, 1500u, 3u);
    tick(1000u);
    post(SERVO_CMD_POSITION, 1800u, 3u);
    tick(1u);
    const uint32_t from = g.c.cmd_took_ms;
    CHECK(g.now - from <= 1u);
    tick(SRV_CMD_GAP_MS - 2u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    tick(2u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
}

/* A run right after another on a node ARMED all along, the servo still off
 * its rest: the count goes on from the last command taken; 1000ms after it
 * the servo has gone and the count begins anew. */
TEST_CASE(a_sender_after_another_without_a_rest_keeps_the_count)
{
    live_run();
    srv_node_cmd_drop(&g.c);
    const uint32_t from = g.c.cmd_took_ms;
    uint16_t cmd[RCNODE_SRV_CH];
    cmds_of(cmd, 500u);
    run(&g, 200u);
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    CHECK(g.c.cmd_away);
    CHECK_EQ(g.c.cmd_took_ms, from);
    run(&g, 60u);                       /* taken: at the rest now */
    CHECK(!g.c.cmd_away);
    live_run();
    srv_node_cmd_drop(&g.c);
    const uint32_t old = g.c.cmd_took_ms;
    while (g.now - old < SRV_CMD_LEFT_MS) {
        run(&g, 1u);
    }
    g.wr_delay = 10000u;
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    CHECK(!g.c.cmd_away);
    CHECK_EQ(g.c.cmd_took_ms, g.now);
}

/* The bond gone while the link stands, under a position and under a sweep:
 * the run ends at once as one error, SAFE goes without a bond, and with the
 * bond back the servo does not jump. */
TEST_CASE(a_bond_lost_under_commands_ends_the_run)
{
    for (int i = 0; i < 2; ++i) {
        live_run();
        if (i == 1) {
            const servo_cmd_t c = sine_cmd(500u, 9u);
            snl_post(&l, &c, 3u, &g.c, g.now);
            go(300u);
        }
        const unsigned cmds = s_cmds;
        g.unbonded = true;
        go(2u);
        CHECK_EQ(snl_state(&l), SNL_IDLE);
        CHECK_EQ(l.end, SNL_END_CMD);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
        go(100u);
        CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
        CHECK_EQ(pulse(), 1500u);
        g.unbonded = false;
        go(1000u);
        CHECK_EQ(pulse(), 1500u);
        CHECK_EQ(s_cmds, cmds);
        CHECK_EQ(srv_node_errors(&g.c), 1u);
    }
    /* No command yet: SAFE, no error; none is taken for later. */
    up();
    armed_on_s3();
    g.unbonded = true;
    tick(2u);
    CHECK_EQ(snl_state(&l), SNL_IDLE);
    CHECK_EQ(l.end, SNL_END_BOND);
    CHECK_EQ(l.safes_sent, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
}

/* A STOP of the panel ends the watch for a sender that is no session too,
 * though the node's frame reads ARMED for another 1000ms. */
TEST_CASE(a_stop_ends_the_watch_of_any_sender)
{
    live_run();
    post(SERVO_CMD_DISARM, 0u, 3u);
    g.c.safe_due = false;
    uint16_t cmd[RCNODE_SRV_CH];
    cmds_of(cmd, 800u);
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    tick(20u);
    CHECK(g.c.cmd_on);
    g.stopped = true;
    ++g.stop_seq;
    s_arm = RCNODE_SRV_ARMED;
    tick(1000u);
    CHECK(!g.c.cmd_on);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
}

/* After a gap a driver that goes on asking gets nothing until the node
 * left ARMED. */
TEST_CASE(a_gap_takes_no_command_until_the_node_left_armed)
{
    const uint32_t from = held_write();
    while (g.now - from < SRV_CMD_GAP_MS) {
        tick(1u);
    }
    g.wr_due = g.now;
    g.wr_delay = 0u;
    const uint16_t cmd[RCNODE_SRV_CH] = { 0u };
    for (int i = 0; i < 20; ++i) {
        CHECK(!srv_node_cmd(&g.c, cmd, g.now));
        tick(20u);
    }
    s_arm = RCNODE_SRV_SAFE;
    tick(200u);
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    CHECK_EQ(g.c.cmd_gaps, 1u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.cmd_gaps, 1u);
}

/* SERVO NODE's TEST hands its commands for every channel every 100ms
 * through the same controller: the same gap, one error, SAFE. */
TEST_CASE(any_sender_of_commands_is_watched)
{
    live_run();
    post(SERVO_CMD_DISARM, 0u, 3u);
    CHECK(g.c.safe_due);
    g.c.safe_due = false;               /* the node ARMED for the TEST */
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = 800u;
    }
    for (uint32_t t = 0u; t < 1000u; ++t) {
        if (t % 100u == 0u) {
            CHECK(srv_node_cmd(&g.c, cmd, g.now));
        }
        go(1u);
    }
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    /* The sender itself silent, the link fine. */
    go(SRV_CMD_GAP_MS - 100u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    CHECK_EQ(pulse(), 1800u);
    go(110u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    CHECK_EQ(s_pol.arm, NODE_SRV_SAFE);
}

int main(void)
{
    RUN(no_command_between_keepalives_ends_the_run_and_no_jump_follows);
    RUN(a_link_of_149ms_a_write_keeps_the_run);
    RUN(another_write_between_two_commands_keeps_the_run_to_85ms);
    RUN(one_disturbance_within_the_nodes_300ms_ends_nothing);
    RUN(the_gap_is_judged_at_450ms_before_the_answer);
    RUN(a_sweep_without_commands_ends_as_well);
    RUN(no_commands_asked_is_no_gap);
    RUN(an_answer_from_before_the_commands_began_does_not_count);
    RUN(the_middle_asked_behind_a_command_off_it_is_not_there_yet);
    RUN(a_command_off_the_middle_counts_on_past_an_older_answer);
    RUN(at_the_rest_the_limit_is_4000ms_until_a_command_leaves_it);
    RUN(a_sender_after_another_without_a_rest_keeps_the_count);
    RUN(a_bond_lost_under_commands_ends_the_run);
    RUN(a_stop_ends_the_watch_of_any_sender);
    RUN(a_gap_takes_no_command_until_the_node_left_armed);
    RUN(any_sender_of_commands_is_watched);
    return test_summary("servo_node_gap");
}
