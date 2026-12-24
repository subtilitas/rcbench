/*
 * The servo node's controller on the panel with the channel stream
 * (srv_node.h, srv_win.h): WINREP, the KEEPALIVE with the panel's clock,
 * the stream's loss while ARMED, and the channel writes of the SERVO NODE
 * screens, over the scripted node of srv_rig.h.
 *
 * The failures this is about: a stall of the stream while ARMED not taken
 * as an error, or taken at every frame after it; the 10 packets a second
 * fallback taken as a loss; an older node sent KAT, which it refuses, so
 * its heartbeat stops; an OFF that waits behind a KEEPALIVE or is lost
 * with a timed-out write; an OFF the node refuses sent again and again,
 * which would hold the KEEPALIVE back; an ON or a CMD sent twice, or after
 * a stop; a stale CMD sent; an earlier source tap that wins over a later
 * one; an ARM sent on a stream 300ms old; a stream-rate change that timed
 * out taken as sent, or one the node refused sent again and again.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

/* A node with the stream, linked, INFO read, streaming every @p ms. */
static void up_streaming(rig_t *g, uint32_t ms, uint8_t steps)
{
    rig_init(g);
    g->old_node = false;
    g->stream_ms = ms;
    srv_node_win_rate(&g->c, steps);
    run(g, 300u);
}

/* Run @p ms with a frame of @p arm every 100ms. */
static void run_framed(rig_t *g, uint32_t ms, uint8_t arm)
{
    for (uint32_t t = 0; t < ms; ++t) {
        if (g->now % 100u == 0u) {
            frame(g, arm, 0u, 0u);
        }
        run(g, 1u);
    }
}

/* The index of the first write of @p op from @p from on; g->nw for none. */
static unsigned first_of(const rig_t *g, uint8_t op, unsigned from)
{
    for (unsigned i = from; i < g->nw; ++i) {
        if (g->w[i].op == op) {
            return i;
        }
    }
    return g->nw;
}

TEST_CASE(winrep_goes_once_and_the_keepalive_carries_the_clock)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WINREP, 0u), 1u);
    const unsigned at = first_of(&g, RCNODE_OP_SRV_WINREP, 0u);
    CHECK_EQ(g.w[at].win, 1u);
    CHECK_EQ(g.c.win_st, SRV_WINS_ON);
    /* After it every KEEPALIVE is a KAT with the clock of its send. */
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_KA, at + 1u), 0u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, at + 1u) >= 4u);
    const unsigned k = first_of(&g, RCNODE_OP_SRV_KAT, 0u);
    CHECK_EQ(g.w[k].ka_ms, (uint16_t)g.w_ms[k]);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.win_st, SRV_WINS_ON);
    CHECK(v.win_fresh);
    CHECK(v.w.wins >= 4u);
    CHECK_EQ(v.w.gaps, 0u);
    CHECK(v.w.rtt_ok);
    CHECK_EQ(v.w.peak_ma[0], 700);
    CHECK_EQ(g.c.as.broken, 0u);
}

TEST_CASE(an_older_node_keeps_ka_and_takes_no_channel_write)
{
    static rig_t g;
    rig_up(&g);           /* old_node: WINREP refused by its op */
    run(&g, 200u);
    CHECK_EQ(g.c.win_st, SRV_WINS_NONE);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_KAT, 0u), 0u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 3u);
    CHECK_EQ(g.c.wr_failed, 0u);
    CHECK(!srv_node_setmv(&g.c, 5000u, false));
    CHECK(!srv_node_source(&g.c, 1u, RCNODE_SSRC_PASS));
    CHECK(!srv_node_peaks(&g.c, RCNODE_SPK_PEAKS));
    const uint16_t cmd[RCNODE_SRV_CH] = { 500u, 500u, 500u, 500u, 500u,
                                          500u, 500u, 500u, 500u };
    CHECK(!srv_node_cmd(&g.c, cmd, g.now));
    /* The rail's switch is #1152's write: it goes either way. */
    CHECK(srv_node_rail(&g.c, false));
    /* And a stalled stream is no loss: there is none. */
    run_framed(&g, 1000u, RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
}

TEST_CASE(a_stall_while_armed_is_one_error_and_ten_a_second_is_none)
{
    static rig_t g;
    up_streaming(&g, 100u, 2u);
    const unsigned at = first_of(&g, RCNODE_OP_SRV_WINREP, 0u);
    CHECK_EQ(g.w[at].win, 2u);
    run_framed(&g, 3000u, RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    CHECK_EQ(g.c.wm.gaps, 0u);
    CHECK(g.c.wm.per_s >= 9u && g.c.wm.per_s <= 10u);
    /* The stream stalls; the frames go on. */
    g.stream_hold = true;
    run_framed(&g, 290u - (g.now - g.stream_last), RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    run_framed(&g, 20u, RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    run_framed(&g, 1000u, RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 1u);      /* once a stall */
    g.stream_hold = false;
    run_framed(&g, 500u, RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    g.stream_hold = true;
    run_framed(&g, 500u, RCNODE_SRV_ARMED);
    CHECK_EQ(srv_node_errors(&g.c), 2u);
}

TEST_CASE(a_stall_while_safe_is_no_error_and_refuses_arm)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    run_framed(&g, 500u, RCNODE_SRV_SAFE);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    g.stream_hold = true;
    run_framed(&g, 1000u, RCNODE_SRV_SAFE);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    /* The frames are current, the stream is not: no ARM. */
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
    g.stream_hold = false;
    run_framed(&g, 100u, RCNODE_SRV_SAFE);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
}

TEST_CASE(an_arm_owed_goes_no_more_once_the_stream_is_stale)
{
    /* Codex #1156: ARM asked with a fresh stream, held behind a slow write
     * until the stream was 300ms old. */
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    run_framed(&g, 200u, RCNODE_SRV_SAFE);
    g.stream_hold = true;
    run_framed(&g, 230u - (g.now - g.stream_last), RCNODE_SRV_SAFE);
    g.wr_delay = 100u;
    for (unsigned t = 0; t < 60u && !g.wr_held; ++t) {
        run_framed(&g, 1u, RCNODE_SRV_SAFE);
    }
    CHECK(g.wr_held);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);   /* fresh when asked */
    clear_writes(&g);
    const uint32_t refused = g.c.arm_refused;
    run_framed(&g, 300u, RCNODE_SRV_SAFE);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(g.c.arm_refused, refused + 1u);
    CHECK_EQ(g.c.arm_why, SRV_ARM_NO_NODE);
    CHECK(!g.c.arm_due);
}

/* ARM asked behind a 100ms write, which ends when the stream is @p age
 * ms old; the stream stalled, the frames go on.  The ARM writes from it. */
static unsigned arm_at_stream_age(rig_t *g, uint32_t age)
{
    up_streaming(g, 50u, 1u);
    run_framed(g, 200u, RCNODE_SRV_SAFE);
    g->stream_hold = true;
    g->wr_delay = 100u;
    for (unsigned t = 0; t < 60u && !g->wr_held; ++t) {
        run_framed(g, 1u, RCNODE_SRV_SAFE);
    }
    CHECK(g->wr_held);
    CHECK_EQ(srv_node_arm(&g->c, g->now), SRV_ARM_OK);
    g->wr_delay = 0u;
    g->wr_due = g->stream_last + age;    /* the write ends at this age */
    CHECK(g->now - g->stream_last < age);
    clear_writes(g);
    run_framed(g, g->wr_due - g->now, RCNODE_SRV_SAFE);
    return writes_of(g, RCNODE_OP_SRV_ARM, 0u);
}

TEST_CASE(an_arm_owed_goes_at_299ms_of_stream_age_and_not_at_300)
{
    static rig_t g;
    CHECK_EQ(arm_at_stream_age(&g, 299u), 1u);
    const unsigned at = first_of(&g, RCNODE_OP_SRV_ARM, 0u);
    CHECK_EQ(g.w_ms[at] - g.stream_last, 299u);
    CHECK(!g.c.arm_due);
    static rig_t h;
    CHECK_EQ(arm_at_stream_age(&h, 300u), 0u);
    CHECK_EQ(h.c.arm_refused, 1u);
    CHECK_EQ(h.c.arm_why, SRV_ARM_NO_NODE);
    CHECK(!h.c.arm_due);
    run_framed(&h, 200u, RCNODE_SRV_SAFE);
    CHECK_EQ(writes_of(&h, RCNODE_OP_SRV_ARM, 0u), 0u);
}

TEST_CASE(a_timed_out_rate_change_goes_again)
{
    /* Codex #1156: a change 1 -> 2 that timed out was taken as sent. */
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    CHECK_EQ(g.c.win_sent, 1u);
    clear_writes(&g);
    const uint32_t failed = g.c.wr_failed;
    g.fail_writes = 1u;
    g.fail_st = BLEU_STATUS_TIMEOUT;
    srv_node_win_rate(&g.c, 2u);
    run(&g, 100u);
    CHECK_EQ(g.fail_writes, 0u);
    CHECK_EQ(g.c.wr_failed, failed + 1u);     /* the first one timed out */
    CHECK_EQ(g.c.win_st, SRV_WINS_ON);
    /* The rig records the answered writes only: this is the retry. */
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WINREP, 0u), 1u);
    const unsigned at = first_of(&g, RCNODE_OP_SRV_WINREP, 0u);
    CHECK_EQ(g.w[at].win, 2u);
    CHECK_EQ(g.c.win_sent, 2u);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WINREP, 0u), 1u);   /* once */
}

TEST_CASE(a_refused_rate_change_goes_no_more)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    clear_writes(&g);
    const uint32_t failed = g.c.wr_failed;
    g.fail_writes = 1u;
    g.fail_st = 0x113u;
    srv_node_win_rate(&g.c, 2u);
    run(&g, 200u);
    CHECK_EQ(g.fail_writes, 0u);
    CHECK_EQ(g.c.win_st, SRV_WINS_ON);
    CHECK_EQ(g.c.win_sent, 2u);
    CHECK_EQ(g.c.wr_failed, failed + 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WINREP, 0u), 0u);
}

/* One SRV_PASS from the node, on the STREAM seq. */
static void send_pass(rig_t *g)
{
    rcnode_srv_pass_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    uint8_t b[RCNODE_SRV_PASS_LEN];
    CHECK_EQ(rcnode_enc_srv_pass(&p, b, sizeof b), sizeof b);
    notify_cut(g, b, sizeof b);
}

TEST_CASE(frames_windows_and_pass_share_one_seq_and_lose_nothing)
{
    /* Codex #1156: SRV_WIN and SRV_PASS take the STREAM seq too, so each
     * counted as a lost frame. */
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    for (unsigned s = 0; s < 3u; ++s) {
        run_framed(&g, 1000u, RCNODE_SRV_SAFE);
        send_pass(&g);
        status(&g, 4000u, 0u);         /* STATUS counts its own seq */
    }
    CHECK(g.c.wm.wins >= 50u);
    CHECK(g.c.frames >= 30u);
    CHECK_EQ(g.c.lost, 0u);
    CHECK_EQ(g.c.bad, 0u);
    /* One packet missing, a window between frames: one lost. */
    ++g.seq;
    run_framed(&g, 300u, RCNODE_SRV_SAFE);
    CHECK_EQ(g.c.lost, 1u);
}

TEST_CASE(offs_go_before_the_keepalive_and_are_owed_again)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    run(&g, 40u);
    clear_writes(&g);
    /* The rail's OFF fails: it goes again after one other OFF, before
     * anything else. */
    g.fail_writes = 1u;
    g.fail_st = BLEU_STATUS_TIMEOUT;
    CHECK(srv_node_port(&g.c, 3u, true));
    CHECK(srv_node_rail(&g.c, false));        /* drops the port's ON */
    CHECK(srv_node_port(&g.c, 8u, false));
    CHECK(srv_node_source(&g.c, 0x0011u, RCNODE_SSRC_OFF));
    run(&g, 1u);
    CHECK(g.nw >= 3u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_POWER);
    CHECK_EQ(g.w[0].pw_on, 0u);
    CHECK_EQ(g.w[0].pw_what, 0x0100u);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_POWER);
    CHECK_EQ(g.w[1].pw_what, RCNODE_SPT_RAIL);
    CHECK_EQ(g.w[2].op, RCNODE_OP_SRV_SOURCE);
    CHECK_EQ(g.w[2].src, RCNODE_SSRC_OFF);
    CHECK_EQ(g.w[2].src_mask, 0x0011u);
    CHECK_EQ(g.c.wr_failed, 1u);
    run(&g, 200u);
    unsigned ons = 0u;
    for (unsigned i = 0; i < g.nw; ++i) {
        ons += g.w[i].op == RCNODE_OP_SRV_POWER && g.w[i].pw_on != 0u ? 1u : 0u;
    }
    CHECK_EQ(ons, 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 2u);
    CHECK(!srv_node_port(&g.c, 9u, false));
}

TEST_CASE(ons_and_channel_writes_go_once_in_their_order)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    run(&g, 10u);
    clear_writes(&g);
    CHECK(srv_node_rail(&g.c, true));
    CHECK(srv_node_port(&g.c, 2u, true));
    CHECK(srv_node_setmv(&g.c, 6000u, false));
    CHECK(srv_node_setmv(&g.c, 7400u, true));   /* the newer wins */
    CHECK(srv_node_source(&g.c, 0x0003u, RCNODE_SSRC_PASS));
    CHECK(srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_BENCH)); /* S2's later tap */
    CHECK(g.c.wm.peak_ma[0] == 700);
    CHECK(srv_node_peaks(&g.c, RCNODE_SPK_PEAKS | RCNODE_SPK_COUNTS));
    CHECK_EQ(g.c.wm.peak_ma[0], 0);             /* the panel's at once */
    const uint16_t cmd[RCNODE_SRV_CH] = { 0u, 1000u, RCNODE_CMD_NONE, 500u, 500u,
                                          500u, 500u, 500u, 500u };
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    run(&g, 400u);
    const unsigned r = first_of(&g, RCNODE_OP_SRV_POWER, 0u);
    const unsigned mv = first_of(&g, RCNODE_OP_SRV_SETMV, 0u);
    const unsigned src = first_of(&g, RCNODE_OP_SRV_SOURCE, 0u);
    const unsigned pk = first_of(&g, RCNODE_OP_SRV_PEAKS, 0u);
    const unsigned cm = first_of(&g, RCNODE_OP_SRV_CMD, 0u);
    CHECK(r < mv && mv < src && src < pk && pk < cm && cm < g.nw);
    CHECK_EQ(g.w[r].pw_on, 1u);
    CHECK_EQ(g.w[r].pw_what, RCNODE_SPT_RAIL);
    CHECK_EQ(g.w[r + 1u].pw_what, 0x0004u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 2u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SETMV, 0u), 1u);
    CHECK_EQ(g.w[mv].mv, 7400u);
    CHECK_EQ(g.w[mv].mv_flags, RCNODE_SMV_HOLD);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 2u);
    CHECK_EQ(g.w[src].src, RCNODE_SSRC_PASS);
    CHECK_EQ(g.w[src].src_mask, 0x0001u);
    CHECK_EQ(g.w[src + 1u].src, RCNODE_SSRC_BENCH);
    CHECK_EQ(g.w[src + 1u].src_mask, 0x0002u);
    CHECK_EQ(g.w[pk].peaks, RCNODE_SPK_ALL);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 1u);
    CHECK_EQ(g.w[cm].cmd[1], 1000u);
    CHECK_EQ(g.w[cm].cmd[2], RCNODE_CMD_NONE);
    /* The KEEPALIVE kept its 50ms between them. */
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 7u);
    /* Out of range: refused here. */
    CHECK(!srv_node_setmv(&g.c, 8401u, true));
    CHECK(!srv_node_source(&g.c, 0x0200u, RCNODE_SSRC_PASS));
    CHECK(!srv_node_source(&g.c, 0u, RCNODE_SSRC_PASS));
    CHECK(!srv_node_peaks(&g.c, 0u));
    uint16_t bad[RCNODE_SRV_CH];
    memcpy(bad, cmd, sizeof bad);
    bad[0] = 1001u;
    CHECK(!srv_node_cmd(&g.c, bad, g.now));
}

TEST_CASE(a_stop_drops_the_ons_owed_and_keeps_the_offs)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    g.alive = false;              /* nothing goes while they are set */
    CHECK(srv_node_rail(&g.c, true));
    CHECK(srv_node_port(&g.c, 1u, true));
    CHECK(srv_node_port(&g.c, 2u, false));
    CHECK(srv_node_setmv(&g.c, 7000u, true));
    CHECK(srv_node_source(&g.c, 0x0001u, RCNODE_SSRC_PASS));
    CHECK(srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_OFF));
    const uint16_t cmd[RCNODE_SRV_CH] = { 500u, 500u, 500u, 500u, 500u,
                                          500u, 500u, 500u, 500u };
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    g.alive = true;
    ++g.stop_seq;
    clear_writes(&g);
    run(&g, 200u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SETMV, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 1u);   /* the OFF */
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);    /* S3's OFF */
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_POWER) {
            CHECK_EQ(g.w[i].pw_on, 0u);
            CHECK_EQ(g.w[i].pw_what, 0x0004u);
        }
        if (g.w[i].op == RCNODE_OP_SRV_SOURCE) {
            CHECK_EQ(g.w[i].src, RCNODE_SSRC_OFF);
        }
    }
}

TEST_CASE(an_off_the_node_refuses_is_not_sent_again)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    clear_writes(&g);
    g.fail_writes = 1u;
    g.fail_st = 0x113u;          /* refused by its op */
    CHECK(srv_node_rail(&g.c, false));
    run(&g, 300u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 0u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 5u);
}

/* A frame of the SAFE node with its flags and ports, then @p ms. */
static void framed(rig_t *g, uint8_t arm, uint16_t flags, uint16_t ports,
                   uint32_t ms)
{
    frame(g, arm, flags, ports);
    run(g, ms);
}

/** @brief The statuses after which the node may not have the OFF: NimBLE's
 *         BLE_HS_ENOMEM, a timeout and an HCI error of the host's own, the
 *         ATT errors of a full buffer, and bleuart.h's. */
static const uint16_t k_again[] = { 6u, 13u, 0x109u, 0x10Eu, 0x111u, 0x200u,
                                    0x208u, BLEU_STATUS_NOMEM,
                                    BLEU_STATUS_TIMEOUT };

TEST_CASE(an_off_that_does_not_reach_the_node_goes_until_it_does)
{
    for (size_t i = 0; i < sizeof k_again / sizeof k_again[0]; ++i) {
        static rig_t g;
        up_streaming(&g, 50u, 1u);
        clear_writes(&g);
        g.fail_writes = 3u;
        g.fail_st = k_again[i];
        CHECK(srv_node_rail(&g.c, false));
        CHECK(srv_node_port(&g.c, 8u, false));
        CHECK(srv_node_source(&g.c, 0x0011u, RCNODE_SSRC_OFF));
        run(&g, 200u);
        /* Each of the three once, and none after it. */
        const unsigned r = first_of(&g, RCNODE_OP_SRV_POWER, 0u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 2u);
        CHECK_EQ(g.w[r].pw_what, RCNODE_SPT_RAIL);
        CHECK_EQ(g.w[r].pw_on, 0u);
        CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_POWER, r + 1u)].pw_what,
                 0x0100u);
        const unsigned s = first_of(&g, RCNODE_OP_SRV_SOURCE, 0u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 1u);
        CHECK_EQ(g.w[s].src_mask, 0x0011u);
        CHECK_EQ(srv_node_errors(&g.c), 0u);
        /* The source's OFF alone fails. */
        clear_writes(&g);
        g.fail_writes = 1u;
        CHECK(srv_node_source(&g.c, 0x0002u, RCNODE_SSRC_OFF));
        run(&g, 100u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 1u);
    }
}

TEST_CASE(a_failed_off_waits_20ms_and_lets_the_keepalive_pass_and_no_on)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    clear_writes(&g);
    const uint32_t failed = g.c.wr_failed;
    g.fail_writes = 1u;
    g.fail_st = 6u;                          /* the stack's buffers are full */
    CHECK(srv_node_rail(&g.c, false));
    run(&g, 1u);
    CHECK_EQ(g.c.wr_failed, failed + 1u);
    const uint32_t t0 = g.now;
    CHECK(srv_node_port(&g.c, 2u, true));    /* asked after the OFF */
    /* The OFF waits its 20ms; the KEEPALIVE due meanwhile goes. */
    g.c.t_ka = g.now - SRV_KA_MS;
    run(&g, SRV_OFF_RETRY_MS - 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 0u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KAT, 0u) >= 1u);
    run(&g, 100u);
    const unsigned r = first_of(&g, RCNODE_OP_SRV_POWER, 0u);
    CHECK_EQ(g.w_ms[r], t0 + SRV_OFF_RETRY_MS);
    CHECK_EQ(g.w[r].pw_on, 0u);
    CHECK_EQ(g.w[r].pw_what, RCNODE_SPT_RAIL);
    const unsigned on = first_of(&g, RCNODE_OP_SRV_POWER, r + 1u);
    CHECK_EQ(g.w[on].pw_on, 1u);
    CHECK_EQ(g.w[on].pw_what, 0x0004u);
    /* A stack that stays full gets a bounded number of tries. */
    const uint32_t f1 = g.c.wr_failed;
    CHECK(srv_node_rail(&g.c, false));
    g.fail_writes = 100000u;
    run(&g, 1000u);
    CHECK(g.c.wr_failed - f1 >= 40u);
    CHECK(g.c.rail_off_due || g.c.off_wait);
    /* The link's end drops it: the node switches off by itself. */
    srv_node_radio(&g.c, IMU_RADIO_OFF, g.now);
    run(&g, 5u);
    CHECK(!g.c.rail_off_due && !g.c.off_wait);
}

TEST_CASE(an_arm_waits_behind_a_failed_off)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    framed(&g, RCNODE_SRV_SAFE, 0u, 0u, 1u);
    clear_writes(&g);
    g.fail_writes = 1u;
    g.fail_st = 6u;
    CHECK(srv_node_rail(&g.c, false));
    run(&g, 1u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK(first_of(&g, RCNODE_OP_SRV_POWER, 0u)
          < first_of(&g, RCNODE_OP_SRV_ARM, 0u));
}

TEST_CASE(a_refused_off_with_its_output_still_on_is_one_error)
{
    /* 0x113: a node that does not know the write; 0x180: RCNODE_ATT_BOND;
     * the ends of the ATT range. */
    static const uint16_t k_no[] = { 0x100u, 0x10Du, 0x113u, 0x180u, 0x1FFu };
    static const struct { uint8_t what, arm; uint16_t flags, ports; bool err; }
        k[] = {
        { 0u, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u, true },
        { 0u, RCNODE_SRV_SAFE, RCNODE_SF_RAIL_BUSY, 0u, true },
        { 0u, RCNODE_SRV_SAFE, 0u, 0x0004u, false },    /* another output */
        { 1u, RCNODE_SRV_SAFE, 0u, 0x0004u, true },
        { 1u, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0x0002u, false },
        { 2u, RCNODE_SRV_ARMED, 0u, 0u, true },
        { 2u, RCNODE_SRV_SAFE, 0u, 0u, false },
        { 2u, RCNODE_SRV_ARM_ASK, 0u, 0u, false },
    };
    for (size_t n = 0; n < sizeof k_no / sizeof k_no[0]; ++n) {
        for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
            static rig_t g;
            up_streaming(&g, 50u, 1u);
            clear_writes(&g);
            g.fail_writes = 1u;
            g.fail_st = k_no[n];
            CHECK(k[i].what == 0u   ? srv_node_rail(&g.c, false)
                  : k[i].what == 1u ? srv_node_port(&g.c, 2u, false)
                                    : srv_node_source(&g.c, 0x0004u,
                                                      RCNODE_SSRC_OFF));
            run(&g, 30u);
            CHECK_EQ(srv_node_errors(&g.c), 0u);
            framed(&g, k[i].arm, k[i].flags, k[i].ports, 30u);
            CHECK_EQ(srv_node_errors(&g.c), k[i].err ? 1u : 0u);
            CHECK_EQ(g.c.offs_no, k[i].err ? 1u : 0u);
            /* Judged once, and the write goes no more. */
            framed(&g, k[i].arm, k[i].flags, k[i].ports, 30u);
            CHECK_EQ(srv_node_errors(&g.c), k[i].err ? 1u : 0u);
            CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 0u);
            CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SOURCE, 0u), 0u);
        }
    }
}

TEST_CASE(a_cmd_goes_at_most_every_50ms_and_a_stale_one_not_at_all)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    clear_writes(&g);
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = 500u;
    }
    for (unsigned t = 0; t < 500u; ++t) {
        cmd[0] = (uint16_t)(t % 1000u);
        CHECK(srv_node_cmd(&g.c, cmd, g.now));
        run(&g, 1u);
    }
    const unsigned n = writes_of(&g, RCNODE_OP_SRV_CMD, 0u);
    CHECK(n >= 8u && n <= 10u);
    for (unsigned i = 1; i < g.nw; ++i) {
        for (unsigned j = 0; j < i; ++j) {
            if (g.w[i].op == RCNODE_OP_SRV_CMD && g.w[j].op == RCNODE_OP_SRV_CMD) {
                CHECK(g.w_ms[i] - g.w_ms[j] >= SRV_CMD_MS);
            }
        }
    }
    /* The panel not alive for 200ms: the CMD set before it is stale. */
    run(&g, 100u);
    clear_writes(&g);
    g.alive = false;
    CHECK(srv_node_cmd(&g.c, cmd, g.now));
    run(&g, 200u);
    g.alive = true;
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_CMD, 0u), 0u);
}

TEST_CASE(a_link_end_drops_the_stream_and_the_writes_owed)
{
    static rig_t g;
    up_streaming(&g, 50u, 1u);
    g.alive = false;
    CHECK(srv_node_setmv(&g.c, 5000u, false));
    CHECK(srv_node_rail(&g.c, false));
    config(&g, false, AR_ADDR);          /* OFF: the link ends */
    run(&g, 10u);
    CHECK_EQ(g.c.win_st, SRV_WINS_OWED);
    CHECK(!g.c.mv_due);
    CHECK(!g.c.rail_off_due);
    CHECK(!g.c.wm.have_win);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.win_fresh);
    CHECK_EQ(v.win_age_ms, UINT32_MAX);
}

int main(void)
{
    RUN(winrep_goes_once_and_the_keepalive_carries_the_clock);
    RUN(an_older_node_keeps_ka_and_takes_no_channel_write);
    RUN(a_stall_while_armed_is_one_error_and_ten_a_second_is_none);
    RUN(a_stall_while_safe_is_no_error_and_refuses_arm);
    RUN(an_arm_owed_goes_no_more_once_the_stream_is_stale);
    RUN(an_arm_owed_goes_at_299ms_of_stream_age_and_not_at_300);
    RUN(a_timed_out_rate_change_goes_again);
    RUN(a_refused_rate_change_goes_no_more);
    RUN(frames_windows_and_pass_share_one_seq_and_lose_nothing);
    RUN(offs_go_before_the_keepalive_and_are_owed_again);
    RUN(ons_and_channel_writes_go_once_in_their_order);
    RUN(a_stop_drops_the_ons_owed_and_keeps_the_offs);
    RUN(an_off_the_node_refuses_is_not_sent_again);
    RUN(an_off_that_does_not_reach_the_node_goes_until_it_does);
    RUN(a_failed_off_waits_20ms_and_lets_the_keepalive_pass_and_no_on);
    RUN(an_arm_waits_behind_a_failed_off);
    RUN(a_refused_off_with_its_output_still_on_is_one_error);
    RUN(a_cmd_goes_at_most_every_50ms_and_a_stale_one_not_at_all);
    RUN(a_link_end_drops_the_stream_and_the_writes_owed);
    return test_summary("srv_node_win");
}
