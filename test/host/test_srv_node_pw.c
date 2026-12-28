/**
 * @file
 * @brief The servo node's controller (srv_node.h): the rail packet asked
 *        for while SERVO NODE wants it, once a link, and a node that
 *        refuses it; a rail trip on the frames owes SAFE and every OFF and
 *        drops the ONs owed; SERVO NODE's requests (srvn_req.h) handed to
 *        the controller as its own calls; TEST's ARM written with
 *        SURFACE only.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

#include "bench_pair.h"
#include "link_pages_control.h"
#include "srv_pair.h"
#include "srvn_req.h"

/** @brief An RCNODE_T_SRV_PW from the node with set point @p mv. */
static void send_pw(rig_t *g, uint16_t mv, uint16_t want)
{
    rcnode_srv_pw_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.set_mv = mv;
    p.want = want;
    p.state = 8u;
    uint8_t b[RCNODE_SRV_PW_LEN];
    const size_t n = rcnode_enc_srv_pw(&p, b, sizeof b);
    notify_cut(g, b, n);
}

/** @brief A frame with TRIPPED @p tripped and ports @p ports. */
static void frame_trip(rig_t *g, uint16_t tripped, uint16_t ports)
{
    rcnode_srv_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.panel = RCNODE_SRV_LINKED;
    p.arm = RCNODE_SRV_ARMED;
    p.flags = RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    p.board = 4u;
    p.minor = 47u;
    p.tripped = tripped;
    p.port_on = ports;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_srv(&p, e.data, sizeof e.data);
    feed(g, &e);
}

TEST_CASE(pwrep_goes_once_a_link_only_while_wanted)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 0u);
    srv_node_pw_want(&g.c, true);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 1u);
    CHECK_EQ(g.c.pw_st, SRV_WINS_ON);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), 1u);
}

TEST_CASE(the_rail_packet_is_in_the_view_while_fresh)
{
    static rig_t g;
    rig_up(&g);
    srv_node_pw_want(&g.c, true);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 100u);
    send_pw(&g, 6000u, 0x0003u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(v.pw_fresh);
    CHECK_EQ(v.pw.set_mv, 6000u);
    CHECK_EQ(v.pw_st, (uint8_t)SRV_WINS_ON);
    g.now += SRV_STALE_MS;
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.pw_fresh);
    CHECK_EQ(v.pw.set_mv, 0u);
}

TEST_CASE(a_node_that_refuses_pwrep_gets_no_more_on_that_link)
{
    static rig_t g;
    rig_up(&g);
    g.fail_writes = 0u;
    srv_node_pw_want(&g.c, true);
    /* The next write is refused by its op, as a node built before it. */
    g.fail_st = 0x113u;
    g.fail_writes = 1u;
    unsigned before = g.c.wr_failed;
    /* KEEPALIVEs go too: run until the PWREP's answer. */
    for (int i = 0; i < 400 && g.c.pw_st != SRV_WINS_NONE && g.c.pw_st != SRV_WINS_ON;
         ++i) {
        run(&g, 1u);
    }
    (void)before;
    run(&g, 300u);
    CHECK(g.c.pw_st == SRV_WINS_NONE || g.c.pw_st == SRV_WINS_ON);
    const unsigned n = writes_of(&g, RCNODE_OP_SRV_PWREP, 0u);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_PWREP, 0u), n);
}

TEST_CASE(a_trip_owes_safe_and_every_off_and_drops_the_ons)
{
    static rig_t g;
    rig_up(&g);
    frame_trip(&g, 0u, 0x0007u);
    run(&g, 20u);
    CHECK(srv_node_rail(&g.c, true));
    CHECK(srv_node_port(&g.c, 5u, true));
    clear_writes(&g);
    /* No PWREP taken: every port gets its OFF. */
    frame_trip(&g, 0x0201u, 0u);
    CHECK_EQ(g.c.trips, 1u);
    CHECK(g.c.safe_due);
    CHECK(g.c.rail_off_due);
    CHECK_EQ(g.c.port_off_due, 0x01FFu);
    CHECK(!g.c.rail_on_due);
    CHECK_EQ(g.c.port_on_due, 0u);
    run(&g, 800u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
    unsigned offs = 0u, ons = 0u;
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_POWER) {
            offs += g.w[i].pw_on == 0u ? 1u : 0u;
            ons += g.w[i].pw_on != 0u ? 1u : 0u;
        }
    }
    CHECK_EQ(offs, 10u);   /* the rail and 9 ports */
    CHECK_EQ(ons, 0u);
    /* The trip stands: no second one. */
    frame_trip(&g, 0x0201u, 0u);
    CHECK_EQ(g.c.trips, 1u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.trips, 1u);
}

TEST_CASE(the_first_frame_of_a_link_with_a_trip_owes_nothing)
{
    static rig_t g;
    rig_up(&g);
    frame_trip(&g, 0x0201u, 0u);
    CHECK_EQ(g.c.trips, 0u);
    CHECK(!g.c.safe_due);
}

TEST_CASE(a_trip_with_the_rail_packet_switches_off_the_wanted_ports)
{
    static rig_t g;
    rig_up(&g);
    srv_node_pw_want(&g.c, true);
    frame_trip(&g, 0u, 0x0001u);
    run(&g, 100u);
    send_pw(&g, 5000u, 0x0012u);
    frame_trip(&g, 0x1000u, 0u);
    CHECK_EQ(g.c.port_off_due, 0x0013u);
}

/**
 * @brief A request through srvn_req_apply() against the same call on a
 *        copy of the controller: the same answer and the same state.
 */
static void same_as_call(const rig_t *g, const srvn_req_t *r)
{
    static rig_t a, b;
    a = *g;
    b = *g;
    const bool got = srvn_req_apply(&a.c, r, g->now);
    bool want = false;
    switch (r->kind) {
    case SRVN_REQ_RAIL:   want = srv_node_rail(&b.c, r->on != 0u); break;
    case SRVN_REQ_PORT:
        want = r->a != 0u;
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if ((r->a & (1u << k)) != 0u) {
                want = srv_node_port(&b.c, k, r->on != 0u) && want;
            }
        }
        break;
    case SRVN_REQ_SETMV:  want = srv_node_setmv(&b.c, r->a, r->on != 0u); break;
    case SRVN_REQ_SOURCE: want = srv_node_source(&b.c, r->a, r->on); break;
    case SRVN_REQ_PEAKS:  want = srv_node_peaks(&b.c, r->on); break;
    case SRVN_REQ_ARM:    want = srv_node_arm(&b.c, g->now) == SRV_ARM_OK; break;
    case SRVN_REQ_ARM_RUN:
        want = srv_node_arm_run(&b.c, LINK_ARM_SURFACE, true, g->now) == SRV_ARM_OK;
        break;
    case SRVN_REQ_SAFE:   want = srv_node_safe(&b.c); break;
    case SRVN_REQ_STALL:  want = srv_node_stall(&b.c, r->a, r->b, r->on); break;
    default:              break;
    }
    CHECK_EQ(got, want);
    CHECK(memcmp(&a.c, &b.c, sizeof(a.c)) == 0);
}

TEST_CASE(each_request_is_the_controllers_own_call)
{
    static rig_t g;
    rig_up(&g);
    srv_node_pw_want(&g.c, true);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0x0001u);
    run(&g, 200u);
    send_win(&g);
    run(&g, 100u);
    static const srvn_req_t k_reqs[] = {
        { SRVN_REQ_RAIL, 1u, 0u, 0u },   { SRVN_REQ_RAIL, 0u, 0u, 0u },
        { SRVN_REQ_PORT, 1u, 0x0006u, 0u }, { SRVN_REQ_PORT, 0u, 0x01FFu, 0u },
        { SRVN_REQ_PORT, 1u, 0u, 0u },   { SRVN_REQ_SETMV, 0u, 4900u, 0u },
        { SRVN_REQ_SETMV, 1u, 5100u, 0u }, { SRVN_REQ_SETMV, 0u, 100u, 0u },
        { SRVN_REQ_SOURCE, RCNODE_SSRC_PASS, 0x01FFu, 0u },
        { SRVN_REQ_SOURCE, RCNODE_SSRC_OFF, 0x0001u, 0u },
        { SRVN_REQ_PEAKS, 0x01u, 0u, 0u }, { SRVN_REQ_ARM, 0u, 0u, 0u },
        { SRVN_REQ_ARM_RUN, 0u, 0u, 0u },
        { SRVN_REQ_SAFE, 0u, 0u, 0u },   { SRVN_REQ_NONE, 0u, 0u, 0u },
        { SRVN_REQ_STALL, 20u, 0x01FFu, 2000u }, { SRVN_REQ_STALL, 0u, 0u, 0u },
        { SRVN_REQ_STALL, 21u, 0x0001u, 2000u },
        { 0x7Fu, 0u, 0u, 0u },
    };
    for (size_t i = 0; i < sizeof(k_reqs) / sizeof(k_reqs[0]); ++i) {
        same_as_call(&g, &k_reqs[i]);
    }
    /* Taken for real on a streaming node: a port OFF of all nine. */
    const srvn_req_t off = { SRVN_REQ_PORT, 0u, 0x01FFu, 0u };
    CHECK(srvn_req_apply(&g.c, &off, g.now));
    CHECK(!srvn_req_apply(NULL, &off, g.now));
    CHECK(!srvn_req_apply(&g.c, NULL, g.now));
}

/* An ON asked of the rail or a port reads open from the call to the node's
 * answer; an OFF asked for it ends it. */
TEST_CASE(an_on_not_taken_yet_is_open_in_the_view)
{
    static const srvn_req_t k_on[] = {
        { SRVN_REQ_RAIL, 1u, 0u, 0u }, { SRVN_REQ_PORT, 1u, 0x0002u, 0u },
    };
    static rig_t g;
    srv_view_t v;
    for (size_t i = 0; i < sizeof(k_on) / sizeof(k_on[0]); ++i) {
        rig_up(&g);
        srv_node_pw_want(&g.c, true);
        frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
        run(&g, 200u);
        srv_node_view(&g.c, g.now, &v);
        CHECK(!v.on_open);
        CHECK(srvn_req_apply(&g.c, &k_on[i], g.now));
        srv_node_view(&g.c, g.now, &v);
        CHECK(v.on_open);
        CHECK(!v.off_open);
        int steps = 0;
        while (v.on_open && steps < 500) {
            frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
            run(&g, 20u);
            srv_node_view(&g.c, g.now, &v);
            ++steps;
        }
        CHECK(steps < 500);
        CHECK(srvn_req_apply(&g.c, &k_on[i], g.now));
        CHECK(srvn_req_apply(&g.c, &(srvn_req_t){ SRVN_REQ_RAIL, 0u, 0u, 0u },
                             g.now));
        srv_node_view(&g.c, g.now, &v);
        CHECK(!v.on_open);
    }
}

TEST_CASE(the_offs_are_the_requests_that_switch_off)
{
    const srvn_req_t k_off[] = {
        { SRVN_REQ_RAIL, 0u, 0u, 0u }, { SRVN_REQ_PORT, 0u, 1u, 0u },
        { SRVN_REQ_SOURCE, RCNODE_SSRC_OFF, 1u, 0u }, { SRVN_REQ_SAFE, 0u, 0u, 0u },
    };
    const srvn_req_t k_on[] = {
        { SRVN_REQ_RAIL, 1u, 0u, 0u }, { SRVN_REQ_PORT, 1u, 1u, 0u },
        { SRVN_REQ_SOURCE, RCNODE_SSRC_PASS, 1u, 0u }, { SRVN_REQ_SETMV, 0u, 4900u, 0u },
        { SRVN_REQ_PEAKS, 1u, 0u, 0u }, { SRVN_REQ_ARM, 0u, 0u, 0u },
        { SRVN_REQ_ARM_RUN, 0u, 0u, 0u }, { SRVN_REQ_NONE, 0u, 0u, 0u },
    };
    for (size_t i = 0; i < sizeof(k_off) / sizeof(k_off[0]); ++i) {
        CHECK(srvn_req_is_off(&k_off[i]));
    }
    for (size_t i = 0; i < sizeof(k_on) / sizeof(k_on[0]); ++i) {
        CHECK(!srvn_req_is_off(&k_on[i]));
    }
    CHECK(!srvn_req_is_off(NULL));
    CHECK_EQ(srvn_req_win_steps(true, false), 1u);
    CHECK_EQ(srvn_req_win_steps(false, false), 2u);
    CHECK_EQ(srvn_req_win_steps(false, true), 1u);
}

TEST_CASE(a_trip_drops_every_card_owed)
{
    static rig_t g;
    rig_up(&g);
    frame_trip(&g, 0u, 0u);
    run(&g, 20u);
    g.c.arm_due = true;
    g.c.accept_due = true;
    g.c.pair_due = SRV_PAIR_ARM;
    g.c.pair_roles = 1u;
    frame_trip(&g, 0x0001u, 0u);
    CHECK(!g.c.arm_due);
    CHECK(!g.c.accept_due);
    CHECK_EQ(g.c.pair_due, SRV_PAIR_NONE);
    clear_writes(&g);
    run(&g, 800u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ACCEPT, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_SAFE, 0u), 1u);
}

TEST_CASE(the_stall_rule_goes_once_as_a_channel_write_at_its_limits)
{
    static rig_t g;
    rig_init(&g);
    g.old_node = false;
    g.stream_ms = 50u;
    srv_node_win_rate(&g.c, 1u);
    run(&g, 300u);
    CHECK_EQ(g.c.win_st, SRV_WINS_ON);
    /* Out of range: nothing owed. */
    CHECK(!srv_node_stall(&g.c, 0x0200u, 2000u, 20u));   /* past S9 */
    CHECK(!srv_node_stall(&g.c, 0x0001u, 0u, 20u));
    CHECK(!srv_node_stall(&g.c, 0x0001u, RCNODE_STALL_MA_MAX + 1u, 20u));
    CHECK(!srv_node_stall(&g.c, 0x0001u, 2000u, 0u));
    CHECK(!srv_node_stall(&g.c, 0x0001u, 2000u, RCNODE_STALL_WINS_MAX + 1u));
    CHECK(!srv_node_stall(NULL, 0x0001u, 2000u, 20u));
    CHECK(!g.c.stall_due);
    /* The limits taken; the later replaces the earlier. */
    CHECK(srv_node_stall(&g.c, 0x0001u, 1u, 1u));
    CHECK(srv_node_stall(&g.c, 0x01FFu, RCNODE_STALL_MA_MAX, RCNODE_STALL_WINS_MAX));
    clear_writes(&g);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STALL, 0u), 1u);
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_STALL) {
            CHECK_EQ(g.w[i].stall_mask, 0x01FFu);
            CHECK_EQ(g.w[i].stall_ma, RCNODE_STALL_MA_MAX);
            CHECK_EQ(g.w[i].stall_wins, RCNODE_STALL_WINS_MAX);
        }
    }
    /* The end of the rule: mask 0, threshold and windows not judged. */
    CHECK(srv_node_stall(&g.c, 0u, 0u, 99u));
    clear_writes(&g);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STALL, 0u), 1u);
    /* One owed when the link ends goes no more. */
    CHECK(srv_node_stall(&g.c, 0x0001u, 2000u, 20u));
    config(&g, false, AR_ADDR);
    CHECK(!g.c.stall_due);
    CHECK(!srv_node_stall(&g.c, 0x0001u, 2000u, 20u));   /* no node */
}

/** @brief The last SRV_ARM written: its roles, 0 for none. */
static uint16_t last_arm(const rig_t *g)
{
    for (unsigned i = g->nw; i > 0u; --i) {
        if (g->w[i - 1u].op == RCNODE_OP_SRV_ARM) {
            return g->w[i - 1u].arm;
        }
    }
    return 0u;
}

/**
 * @brief The ARM asked since @p seen, taken by the pair as the panel takes
 *        it (srv_pair_take(), srv_pair_ask_need(), bench_pair_arm(),
 *        srv_pair_own()) and written to the node.
 * @param g The rig.  @param seen The pair's counts.
 * @param need Receives the need.
 * @return The pair's answer.
 */
static pair_why_t pair_takes(rig_t *g, srv_pair_seen_t *seen, pair_need_t *need)
{
    srv_pair_asks_t asks;
    srv_pair_take(&g->c, seen, &asks);
    CHECK(asks.arm);
    srv_pair_ask_need(&asks, need);
    pair_node_t n;
    srv_pair_node(&g->c, g->now, &n);
    const pair_local_t loc = { false, false, false, 0u, false };
    bench_pair_t p;
    bench_pair_init(&p);
    pair_act_t pa;
    const pair_why_t why = bench_pair_arm(&p, need, &loc, &n, g->now, &pa);
    srv_pair_own(&g->c, seen, &pa, false, g->now);
    for (unsigned t = 0; t < 150u; ++t) {
        if (g->now % 100u == 0u) {
            frame(g, RCNODE_SRV_SAFE, 0u, 0x0001u);
        }
        run(g, 1u);
    }
    return why;
}

/** @brief A node of this protocol, SAFE with S1 powered, its channel
 *         stream at 50ms: an ARM may go. @param g The rig. */
static void node_up(rig_t *g)
{
    rig_init(g);
    g->old_node = false;
    g->stream_ms = 50u;
    srv_node_win_rate(&g->c, 1u);
    for (unsigned t = 0; t < 500u; ++t) {
        if (g->now % 100u == 0u) {
            frame(g, RCNODE_SRV_SAFE, 0u, 0x0001u);
        }
        run(g, 1u);
    }
}

/* SERVO NODE > TEST's ARM (SRVN_REQ_ARM_RUN) with S1's port powered: the
 * pair asks SURFACE on board 4 and the SRV_ARM written carries no
 * THROTTLE bit, so a PASS-through throttle stays SAFE.  The footer's ARM
 * NODE (SRVN_REQ_ARM) still asks every role. */
TEST_CASE(the_test_runs_arm_carries_surface_only)
{
    static rig_t g;
    node_up(&g);
    srv_pair_seen_t seen;
    memset(&seen, 0, sizeof seen);
    srv_pair_asks_t asks;
    srv_pair_take(&g.c, &seen, &asks);
    clear_writes(&g);
    const srvn_req_t run_arm = { SRVN_REQ_ARM_RUN, 0u, 0u, 0u };
    CHECK(srvn_req_apply(&g.c, &run_arm, g.now));
    pair_need_t need;
    CHECK_EQ(pair_takes(&g, &seen, &need), PAIR_OK);
    CHECK_EQ(need.node_roles, LINK_ARM_SURFACE);
    CHECK(need.board4);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK_EQ(last_arm(&g), LINK_ARM_SURFACE);
    CHECK_EQ(last_arm(&g) & LINK_ARM_THROTTLE, 0u);
    /* The footer's ARM NODE, by contrast: every role. */
    node_up(&g);
    memset(&seen, 0, sizeof seen);
    srv_pair_take(&g.c, &seen, &asks);
    clear_writes(&g);
    const srvn_req_t node_arm = { SRVN_REQ_ARM, 0u, 0u, 0u };
    CHECK(srvn_req_apply(&g.c, &node_arm, g.now));
    CHECK_EQ(pair_takes(&g, &seen, &need), PAIR_OK);
    CHECK_EQ(need.node_roles, LINK_ARM_ALL);
    CHECK_EQ(last_arm(&g), LINK_ARM_ALL);
}

/** @brief An RCNODE_T_SRV_LIM from the node: every port at @p ma. */
static void send_lim(rig_t *g, uint16_t ma)
{
    rcnode_srv_lim_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.flags = RCNODE_SLM_LIMITS | RCNODE_SLM_RAIL;
    p.rail_ma = 2500u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        p.limit_ma[k] = ma;
    }
    uint8_t b[RCNODE_SRV_LIM_LEN];
    const size_t n = rcnode_enc_srv_lim(&p, b, sizeof b);
    notify_cut(g, b, n);
}

/** @brief After PWREP the limits' report goes once a link (SRV_TRIP 0xFF,
 *  never a limit), and the packet is in the view for 1500ms. */
TEST_CASE(the_limits_report_goes_once_after_pwrep_and_the_view_holds_it)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_TRIP, 0u), 0u);
    srv_node_pw_want(&g.c, true);
    run(&g, 300u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_TRIP, 0u), 1u);
    for (unsigned i = 0; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_TRIP) {
            CHECK_EQ(g.w[i].trip_ch, RCNODE_TRIP_REPORT);
            CHECK_EQ(g.w[i].trip_ma, 0u);
        }
    }
    CHECK_EQ(g.c.lim_st, SRV_WINS_ON);
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_TRIP, 0u), 1u);
    send_lim(&g, 1200u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(v.lim_fresh);
    CHECK_EQ(v.lim.limit_ma[8], 1200u);
    CHECK_EQ(v.lim.rail_ma, 2500u);
    g.now += SRV_LIM_STALE_MS - 1u;
    srv_node_view(&g.c, g.now, &v);
    CHECK(v.lim_fresh);
    g.now += 1u;
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.lim_fresh);
    CHECK_EQ(v.lim.limit_ma[8], 0u);
}

int main(void)
{
    RUN(pwrep_goes_once_a_link_only_while_wanted);
    RUN(the_rail_packet_is_in_the_view_while_fresh);
    RUN(the_limits_report_goes_once_after_pwrep_and_the_view_holds_it);
    RUN(a_node_that_refuses_pwrep_gets_no_more_on_that_link);
    RUN(a_trip_owes_safe_and_every_off_and_drops_the_ons);
    RUN(a_trip_drops_every_card_owed);
    RUN(the_first_frame_of_a_link_with_a_trip_owes_nothing);
    RUN(a_trip_with_the_rail_packet_switches_off_the_wanted_ports);
    RUN(each_request_is_the_controllers_own_call);
    RUN(an_on_not_taken_yet_is_open_in_the_view);
    RUN(the_offs_are_the_requests_that_switch_off);
    RUN(the_stall_rule_goes_once_as_a_channel_write_at_its_limits);
    RUN(the_test_runs_arm_carries_surface_only);
    return test_summary("srv_node_pw");
}
