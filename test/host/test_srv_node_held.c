/**
 * @file
 * @brief A person's completed 2s hold for an ON or a set point as the panel's
 *        controller gives it to the node (srv_node_held(), srv_node_go.c),
 *        the requests that carry its number (srvn_req.h), and a run's end
 *        that did not arrive, over the scripted node of srv_rig.h.
 *
 * The rules: one GRANT with the hold's number and its end go before the ON,
 * once; nothing that dropped the ON leaves the GRANT behind; a hold from
 * before a stop has no number; a run's end that got lost goes again before
 * anything that follows it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

#include "srvn_req.h"
#include "../../shared/ui/node_link/srv_node_test.h"

#define FLAGS (RCNODE_SF_BEAT | RCNODE_SF_RUN_FREE | RCNODE_SF_ACCEPTED)

/** @brief Run @p n by the hold here: S3 at 5.00V. */
static srv_go_t go_of(uint16_t n)
{
    const srv_go_t o = { .run = n, .roles = 0x0002u, .mv = { 5000u, 4800u },
                         .port = 3u, .word = 1u };
    return o;
}

/** @brief The index of the first write of @p op; the count for none. */
static unsigned first_of(const rig_t *g, uint8_t op)
{
    unsigned i = 0u;
    while (i < g->nw && g->w[i].op != op) {
        ++i;
    }
    return i;
}

/** @brief The GRANTs that arrived. */
static unsigned grants(const rig_t *g)
{
    return writes_of(g, RCNODE_OP_SRV_GRANT, 0u);
}

/** @brief The node SAFE and accepted, its set point 5.00V read. */
static void fresh(rig_t *g)
{
    frame(g, RCNODE_SRV_SAFE, FLAGS, 0u);
    g->c.have_pw = true;
    g->c.pw.set_mv = 5000u;
}

/** @brief A link with the stream that had run 7 and its end. */
static void worked(rig_t *g)
{
    rig_init(g);
    g->old_node = false;
    g->stream_ms = 50u;
    run(g, 300u);
    const srv_go_t o = go_of(7u), none = go_of(0u);
    fresh(g);
    srv_node_run_go(&g->c, &o);
    run(g, 100u);
    CHECK_EQ(grants(g), 1u);
    srv_node_run_go(&g->c, &none);
    run(g, 100u);
    fresh(g);
    clear_writes(g);
}

/** @brief A request as the screen's, its hold's number @p b. */
static void asked(rig_t *g, uint8_t kind, uint16_t a, uint16_t b)
{
    const srvn_req_t r = { kind, 1u, a, b };
    CHECK(srvn_req_apply(&g->c, &r, g->now));
}

/** @brief A frame that shows the rail tripped. */
static void trip_frame(rig_t *g)
{
    rcnode_srv_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = g->seq++;
    p.hdr.t_node = g->now * 1000u;
    p.panel = RCNODE_SRV_LINKED;
    p.flags = FLAGS | RCNODE_SF_IOMCU;
    p.board = 4u;
    p.minor = 47u;
    p.tripped = RCNODE_SPT_RAIL;
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    e.len = (uint8_t)rcnode_enc_srv(&p, e.data, sizeof e.data);
    feed(g, &e);
}

/** @brief Hold 9's GRANT for S@p port, its end, then @p op. */
static void went(const rig_t *g, uint8_t port, uint8_t op)
{
    const unsigned at = first_of(g, RCNODE_OP_SRV_GRANT);
    const unsigned end = first_of(g, RCNODE_OP_SRV_RUN);
    CHECK_EQ(grants(g), 1u);
    CHECK_EQ(writes_of(g, RCNODE_OP_SRV_RUN, 0u), 1u);
    CHECK(at < end && end < first_of(g, op));
    CHECK(first_of(g, op) < g->nw);
    CHECK_EQ(g->w[at].run, 9u);
    CHECK_EQ(g->w[at].run_port, port);
    CHECK_EQ(g->w[at].run_mv[0], 5000u);
    CHECK_EQ(g->w[at].run_mv[1], 0u);
    CHECK_EQ(g->w[end].run_on, RCNODE_RUN_END);
}

TEST_CASE(a_held_on_or_set_point_goes_after_its_number)
{
    static const struct { uint8_t kind; uint16_t a; uint8_t port, op; } k[] = {
        { SRVN_REQ_RAIL,  0u,      1u, RCNODE_OP_SRV_POWER },
        { SRVN_REQ_PORT,  0x0004u, 3u, RCNODE_OP_SRV_POWER },
        { SRVN_REQ_PORT,  0x0100u, 9u, RCNODE_OP_SRV_POWER },
        { SRVN_REQ_PORT,  0x0060u, 6u, RCNODE_OP_SRV_POWER },
        { SRVN_REQ_SETMV, 6000u,   1u, RCNODE_OP_SRV_SETMV },
    };
    for (unsigned i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        for (unsigned held = 0u; held < 2u; ++held) {
            static rig_t g;
            worked(&g);
            asked(&g, k[i].kind, k[i].a, held != 0u ? 9u : 0u);
            run(&g, 200u);
            CHECK(writes_of(&g, k[i].op, 0u) != 0u);
            if (held != 0u) {
                went(&g, k[i].port, k[i].op);
            } else {
                CHECK_EQ(grants(&g), 0u);
            }
            fresh(&g);
            run(&g, 6000u);             /* no word: it is no run */
            CHECK_EQ(grants(&g), held);
        }
    }
}

/* Where the node would refuse the number or needs none, only the ON goes. */
TEST_CASE(no_number_goes_where_the_node_takes_none)
{
    enum { NEVER, ARMED, SCOPE, RUNS, NO_PW, NO_SET, OLDER, UNACCEPTED, STALE,
           CASES };
    for (int k = 0; k < (int)CASES; ++k) {
        static rig_t g;
        worked(&g);
        uint32_t at = g.now;
        const srv_go_t o = go_of(8u);
        switch (k) {
        case NEVER:      g.c.go_worked = false; break;
        case ARMED:      frame(&g, RCNODE_SRV_ARMED, FLAGS, 0u); break;
        case SCOPE:      srv_node_run_scope(&g.c, true); break;
        case RUNS:       srv_node_run_go(&g.c, &o); break;
        case NO_PW:      g.c.have_pw = false; break;
        case NO_SET:     g.c.pw.set_mv = 0u; break;
        case OLDER:      frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_ACCEPTED, 0u); break;
        case UNACCEPTED: frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_RUN_FREE, 0u); break;
        default:         at += SRV_STALE_MS; break;
        }
        CHECK(srv_node_rail(&g.c, true));
        srv_node_held(&g.c, 9u, 1u, RCNODE_SPT_RAIL, at);
        run(&g, 200u);
        for (unsigned i = 0u; i < g.nw; ++i) {
            if (g.w[i].op == RCNODE_OP_SRV_GRANT && g.w[i].run == 9u) {
                T_FAIL("case %d: a number went", k);
            }
        }
        CHECK(writes_of(&g, RCNODE_OP_SRV_POWER, 0u) != 0u);
    }
    srv_node_held(NULL, 9u, 1u, RCNODE_SPT_RAIL, 0u);
}

/* What drops the ON before it goes drops its number; what leaves another ON
 * of a hold leaves the number. */
TEST_CASE(what_drops_the_on_drops_its_number)
{
    enum { STOP, STANDS, UNBOND, SAFE, RAIL_OFF, PORT_OFF, OTHER_OFF, TWO, TRIP,
           LINK, OWN, CASES };
    for (int k = 0; k < (int)CASES; ++k) {
        static rig_t g;
        worked(&g);
        const bool port = k == (int)PORT_OFF || k == (int)OTHER_OFF || k == (int)TWO;
        asked(&g, port ? SRVN_REQ_PORT : SRVN_REQ_RAIL, 0x0002u, 9u);
        const srv_go_t o = go_of(10u);
        switch (k) {
        case STOP:      ++g.stop_seq; break;
        case STANDS:    g.stopped = true; break;
        case UNBOND:    srv_node_bonded(&g.c, false);
                        srv_node_bonded(&g.c, true); break;
        case SAFE:      CHECK(srv_node_safe(&g.c)); break;
        case RAIL_OFF:  CHECK(srv_node_rail(&g.c, false)); break;
        case PORT_OFF:  CHECK(srv_node_port(&g.c, 1u, false)); break;
        case OTHER_OFF: CHECK(srv_node_port(&g.c, 4u, false)); break;
        case TWO:       asked(&g, SRVN_REQ_PORT, 0x0004u, 11u);
                        CHECK(srv_node_port(&g.c, 2u, false)); break;
        case TRIP:      trip_frame(&g); break;
        case LINK:      { bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
                        e.status = 0x208u;
                        feed(&g, &e); break; }
        default:        srv_node_run_go(&g.c, &o); break;
        }
        const unsigned ons = k == (int)OTHER_OFF || k == (int)TWO ? 1u : 0u;
        if (k == (int)STANDS) {
            run(&g, 5u);
            g.stopped = false;          /* no count: nothing waits for it */
        }
        if (k == (int)OWN) {
            run(&g, 100u);
            CHECK_EQ(grants(&g), 1u);
            CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_GRANT)].run, 10u);
            continue;
        }
        run(&g, 400u);
        CHECK_EQ(grants(&g), ons);
    }
}

/* SAFE goes first and is taken before a number does; none goes while the
 * control task stands still. */
TEST_CASE(a_number_waits_for_the_safe_and_for_the_panel)
{
    static rig_t g;
    worked(&g);
    g.safe_st = 0x10Eu;
    CHECK(srv_node_safe(&g.c));
    asked(&g, SRVN_REQ_RAIL, 0u, 9u);
    run(&g, 100u);
    CHECK(g.safe_tries > 1u);
    CHECK_EQ(grants(&g), 0u);
    g.safe_st = 0u;
    run(&g, 100u);
    CHECK(first_of(&g, RCNODE_OP_SRV_SAFE) < first_of(&g, RCNODE_OP_SRV_GRANT));
    CHECK_EQ(grants(&g), 1u);

    worked(&g);
    g.alive = false;
    asked(&g, SRVN_REQ_RAIL, 0u, 9u);
    run(&g, 100u);
    CHECK_EQ(grants(&g), 0u);
}

/* A number that did not arrive is not sent again: its end goes, for what the
 * node may have taken, and the ON as one without a hold. */
TEST_CASE(a_lost_number_is_not_sent_again_and_its_end_is)
{
    static const uint16_t k_st[3] = { BLEU_STATUS_TIMEOUT, 0x10Eu, 0x113u };
    for (unsigned i = 0u; i < 3u; ++i) {
        static rig_t g;
        worked(&g);
        g.bad_op = RCNODE_OP_SRV_GRANT;
        g.bad_st = k_st[i];
        g.bad_n = 1u;
        asked(&g, SRVN_REQ_RAIL, 0u, 9u);
        run(&g, 300u);
        CHECK_EQ(g.bad_tries, 1u);
        CHECK_EQ(grants(&g), 0u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 1u);
        CHECK(first_of(&g, RCNODE_OP_SRV_RUN) < first_of(&g, RCNODE_OP_SRV_POWER));
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);
    }
}

/** @brief A hold's GRANT on its way, not answered yet. */
static void in_flight(rig_t *g)
{
    worked(g);
    asked(g, SRVN_REQ_RAIL, 0u, 9u);
    g->wr_delay = 5u;
    for (unsigned i = 0u; i < 200u && !g->c.on_go_out; ++i) {
        run(g, 1u);
    }
    CHECK(g->c.on_go_out);
}

/* The answer to a hold's GRANT is not the one a run waits for: the run's ARM
 * waits for its own, also while that one goes again. */
TEST_CASE(a_holds_answer_lets_nothing_of_a_run_go)
{
    static rig_t g;
    in_flight(&g);
    const srv_go_t o = go_of(10u);
    srv_node_run_scope(&g.c, true);
    srv_node_run_go(&g.c, &o);
    CHECK_EQ(srv_node_arm_roles(&g.c, 0x0002u, g.now), SRV_ARM_OK);
    run(&g, 6u);
    CHECK(!g.c.on_go_out);
    g.wr_delay = 0u;
    g.bad_op = RCNODE_OP_SRV_GRANT;
    g.bad_st = BLEU_STATUS_TIMEOUT;
    g.bad_n = 1u;
    fresh(&g);
    run(&g, 400u);
    CHECK_EQ(g.bad_tries, 1u);
    unsigned grant = g.nw, arm = g.nw;
    for (unsigned i = g.nw; i-- > 0u;) {
        grant = g.w[i].op == RCNODE_OP_SRV_GRANT && g.w[i].run == 10u ? i : grant;
        arm = g.w[i].op == RCNODE_OP_SRV_RUN
                      && g.w[i].run_on == RCNODE_RUN_GRANTED ? i : arm;
    }
    CHECK(grant < arm && arm < g.nw);
}

/* A new link owes nothing of the last one's holds: its first GRANT is its
 * run's, and before that no number goes. */
TEST_CASE(a_new_link_begins_without_the_last_ones_holds)
{
    static rig_t g;
    in_flight(&g);
    CHECK(g.c.go_worked);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    g.wr_held = false;
    g.wr_delay = 0u;
    feed(&g, &e);
    run(&g, 5000u);
    CHECK(g.c.linked);
    CHECK(!g.c.go_worked);
    CHECK(!g.c.on_go_out);
    CHECK(!g.c.run_end_out);
    fresh(&g);
    clear_writes(&g);
    asked(&g, SRVN_REQ_RAIL, 0u, 11u);
    run(&g, 100u);
    CHECK_EQ(grants(&g), 0u);
    const srv_go_t o = go_of(12u);
    srv_node_run_scope(&g.c, true);
    srv_node_run_go(&g.c, &o);
    run(&g, 100u);
    CHECK_EQ(grants(&g), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 0u);     /* no end after it */
}

/* An end on its way as the link goes is that link's: a write that fails on the
 * next one owes no end there. */
TEST_CASE(an_end_lost_with_its_link_is_not_owed_on_the_next)
{
    static rig_t g;
    worked(&g);
    const srv_go_t o = go_of(8u), none = go_of(0u);
    srv_node_run_go(&g.c, &o);
    run(&g, 100u);
    g.wr_delay = 5u;
    srv_node_run_go(&g.c, &none);
    for (unsigned i = 0u; i < 200u && !g.c.run_end_out; ++i) {
        run(&g, 1u);
    }
    CHECK(g.c.run_end_out);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    g.wr_held = false;
    g.wr_delay = 0u;
    feed(&g, &e);
    clear_writes(&g);
    CHECK(!g.c.run_end_out);
    g.fail_writes = 1u;
    run(&g, 5000u);
    CHECK(g.c.linked);
    CHECK_EQ(g.fail_writes, 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 0u);
}

/* A run's end that did not arrive goes again, a timed-out one at once, one
 * that failed 20ms later, and the next run's GRANT waits for it.  One the node
 * refuses for good goes once. */
TEST_CASE(a_runs_end_that_got_lost_goes_again_before_the_next_grant)
{
    static const uint16_t k_st[3] = { BLEU_STATUS_TIMEOUT, 0x10Eu, 0x113u };
    for (unsigned i = 0u; i < 3u; ++i) {
        static rig_t g;
        worked(&g);
        const srv_go_t o = go_of(8u), next = go_of(9u);
        srv_node_run_scope(&g.c, true);
        srv_node_run_go(&g.c, &o);
        run(&g, 100u);
        clear_writes(&g);
        g.bad_op = RCNODE_OP_SRV_RUN;
        g.bad_st = k_st[i];
        g.bad_n = 3u;
        srv_node_run_go(&g.c, &next);
        const uint32_t from = g.now;
        run(&g, 300u);
        const bool no = i == 2u;
        CHECK_EQ(g.bad_tries, no ? 1u : 3u);
        CHECK_EQ(grants(&g), 1u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), no ? 0u : 1u);
        if (!no) {
            const unsigned end = first_of(&g, RCNODE_OP_SRV_RUN);
            CHECK(end < first_of(&g, RCNODE_OP_SRV_GRANT));
            CHECK_EQ(g.w[end].run_on, RCNODE_RUN_NEXT);
            CHECK(i == 0u || g.w_ms[end] - from >= 3u * SRV_OFF_RETRY_MS);
        }
    }
}

/* A stop or an error between the hold and the controller takes the number,
 * across the count's wrap; STALL's threshold is none. */
TEST_CASE(a_hold_from_before_a_stop_has_no_number)
{
    static const uint8_t k_kind[4] = { SRVN_REQ_RAIL, SRVN_REQ_PORT,
                                       SRVN_REQ_SETMV, SRVN_REQ_STALL };
    for (unsigned i = 0u; i < 4u; ++i) {
        srvn_req_t r = { k_kind[i], 1u, 0x0001u, 9u };
        srvn_req_stops(&r, 4u, 4u);
        CHECK_EQ(r.b, 9u);
        srvn_req_stops(&r, UINT32_MAX, 0u);
        CHECK_EQ(r.b, k_kind[i] == SRVN_REQ_STALL ? 9u : 0u);
        CHECK_EQ(r.on, 1u);
    }
}

int main(void)
{
    RUN(a_held_on_or_set_point_goes_after_its_number);
    RUN(no_number_goes_where_the_node_takes_none);
    RUN(what_drops_the_on_drops_its_number);
    RUN(a_number_waits_for_the_safe_and_for_the_panel);
    RUN(a_lost_number_is_not_sent_again_and_its_end_is);
    RUN(a_holds_answer_lets_nothing_of_a_run_go);
    RUN(a_new_link_begins_without_the_last_ones_holds);
    RUN(an_end_lost_with_its_link_is_not_owed_on_the_next);
    RUN(a_runs_end_that_got_lost_goes_again_before_the_next_grant);
    RUN(a_hold_from_before_a_stop_has_no_number);
    return test_summary("srv_node_held");
}
