/*
 * The servo node's controller on the panel (srv_node.h): the servo role's
 * handler on the rcnode central, over a scripted host stack and node.
 *
 * The failures this is about: a KEEPALIVE sent while the panel is not
 * alive, or without STOP while it stands stopped (the node's heartbeat
 * would edge under a stopped panel); a STOP that waits behind a KEEPALIVE,
 * an ARM or a SAFE, or that is lost with a failed write; an ARM sent while
 * stopped, without a node or after a STOP; a live node's loss not taken as
 * an error, or taken twice; frames of another role, protocol or board
 * taken; a stale frame shown as current; LANG sent again to a node that
 * refused it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_rig.h"

TEST_CASE(null_arguments_do_nothing)
{
    srv_view_t v;
    bleu_act_t a;
    srv_node_init(NULL);
    srv_node_config(NULL, NULL, 0u);
    srv_node_radio(NULL, IMU_RADIO_READY, 0u);
    srv_node_panel(NULL, true, false, 0u);
    srv_node_event(NULL, NULL, 0u);
    CHECK_EQ(srv_node_scan(NULL, false, 0u), SRV_SCAN_NOT_READY);
    CHECK(!srv_node_bind(NULL, 0u, 0u));
    CHECK(!srv_node_unbind(NULL, 0u));
    CHECK(!srv_node_step(NULL, 0u, false, &a));
    CHECK_EQ(srv_node_arm(NULL, 0u), SRV_ARM_NO_NODE);
    CHECK(!srv_node_safe(NULL));
    CHECK_EQ(srv_node_errors(NULL), 0u);
    CHECK(!srv_node_frame_live(NULL));
    CHECK_EQ(srv_node_link(NULL, 0u), SRV_LINK_OFF);
    memset(&v, 0x5A, sizeof v);
    srv_node_view(NULL, 0u, &v);
    CHECK_EQ(v.link, SRV_LINK_OFF);
    CHECK(!v.fresh);
    srv_node_view(NULL, 0u, NULL);
}

TEST_CASE(a_keepalive_goes_every_50ms_while_the_panel_is_alive)
{
    static rig_t g;
    rig_up(&g);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_QUIET);
    clear_writes(&g);
    run(&g, 1000u);
    const unsigned n = writes_of(&g, RCNODE_OP_SRV_KA, 0u);
    CHECK(n >= 19u && n <= 21u);
    for (unsigned i = 1u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_KA) {
            CHECK_EQ(g.w[i].ka, 0u);
        }
    }
    /* No two KEEPALIVEs closer than 50ms, none further apart than 51ms. */
    uint32_t last = 0u;
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op != RCNODE_OP_SRV_KA) {
            continue;
        }
        if (last != 0u) {
            CHECK(g.w_ms[i] - last >= SRV_KA_MS);
            CHECK(g.w_ms[i] - last <= SRV_KA_MS + 1u);
        }
        last = g.w_ms[i];
    }
}

TEST_CASE(a_panel_that_is_not_alive_sends_no_keepalive)
{
    static rig_t g;
    rig_up(&g);
    g.alive = false;
    run(&g, 1u);
    clear_writes(&g);
    run(&g, 1000u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_KA, 0u), 0u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK(!v.ka_flowing);
    CHECK(!v.alive);
    g.alive = true;
    run(&g, 100u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 2u);
}

TEST_CASE(a_stopped_panel_sends_keepalives_with_stop)
{
    static rig_t g;
    rig_up(&g);
    g.stopped = true;
    run(&g, 1u);
    clear_writes(&g);
    run(&g, 500u);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 9u);
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_KA) {
            CHECK_EQ(g.w[i].ka, RCNODE_KA_STOP);
        }
    }
    CHECK(g.c.ka_stops >= 9u);
}

TEST_CASE(a_new_stop_writes_stop_first)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    clear_writes(&g);
    const uint32_t stops = g.c.stops;
    /* The first look took the count: no STOP for the value it found. */
    CHECK_EQ(stops, 0u);
    ++g.stop_seq;
    run(&g, 1u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 1u);
}

TEST_CASE(a_stop_waits_only_for_the_write_in_flight)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 100u);
    /* A KEEPALIVE in flight, unanswered: hold its answer by stepping the
     * controller alone. */
    bleu_act_t a;
    g.now += SRV_KA_MS;
    srv_node_panel(&g.c, true, false, 0u);
    CHECK(srv_node_step(&g.c, g.now, false, &a));
    CHECK_EQ(a.data[0], RCNODE_OP_SRV_KA);
    srv_node_panel(&g.c, true, false, 1u);
    bleu_act_t b;
    CHECK(!srv_node_step(&g.c, g.now, false, &b));
    clear_writes(&g);
    g.stop_seq = 1u;
    act(&g, &a);        /* the KEEPALIVE answered */
    step(&g);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_KA);
    CHECK(g.nw >= 2u);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_STOP);
}

TEST_CASE(a_stop_that_fails_is_owed_again)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 100u);
    g.fail_writes = 1u;
    g.fail_st = BLEU_STATUS_TIMEOUT;
    clear_writes(&g);
    ++g.stop_seq;
    run(&g, 1u);
    CHECK_EQ(g.c.wr_failed, 1u);
    /* The failed STOP went again, first: the node took that one. */
    CHECK_EQ(g.c.stops, 2u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_STOP);
}

TEST_CASE(arm_needs_a_current_frame_a_live_panel_and_no_stop)
{
    static rig_t g;
    rig_up(&g);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    g.stopped = true;
    run(&g, 1u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_STOPPED);
    g.stopped = false;
    g.alive = false;
    run(&g, 1u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_DEAD);
    CHECK_EQ(g.c.arm_refused, 3u);
    g.alive = true;
    run(&g, 1u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    clear_writes(&g);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    run(&g, 60u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_ARM) {
            /* LINK_ARM_ALL, the one value the node's policy takes for
             * every role; 0xFFFF would be refused as ROLES. */
            CHECK_EQ(g.w[i].arm, 0x0001u);
        }
    }
    /* A frame 500ms old is no node to arm. */
    run(&g, SRV_STALE_MS);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
}

/** @brief Run @p n by the hold here: S3 at 5.00V.  @param word Its steps. */
static srv_go_t go_of(uint16_t n, uint32_t word)
{
    const srv_go_t o = { .run = n, .roles = 0x0002u, .mv = { 5000u, 4800u },
                         .port = 3u, .word = word };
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

/* The hold here: one GRANT, before the ON and the ARM asked
 * with it, and the run's ARMs name its number and no roles. */
TEST_CASE(a_grant_goes_before_everything_its_run_asks)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    clear_writes(&g);
    CHECK_EQ(srv_node_arm_roles(&g.c, 0x0002u, g.now), SRV_ARM_OK);
    CHECK(srv_node_rail(&g.c, true));
    const srv_go_t o = go_of(7u, 1u);
    srv_node_run_scope(&g.c, true);
    srv_node_run_go(&g.c, &o);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), 1u);
    const unsigned at = first_of(&g, RCNODE_OP_SRV_GRANT);
    CHECK(at < first_of(&g, RCNODE_OP_SRV_RUN));
    CHECK(at < first_of(&g, RCNODE_OP_SRV_POWER));
    CHECK(first_of(&g, RCNODE_OP_SRV_POWER) < g.nw);
    CHECK_EQ(g.w[at].run, 7u);
    CHECK_EQ(g.w[at].run_port, 3u);
    CHECK_EQ(g.w[at].arm, 0x0002u);
    CHECK_EQ(g.w[at].run_mv[0], 5000u);
    CHECK_EQ(g.w[at].run_mv[1], 4800u);
    const unsigned arm = first_of(&g, RCNODE_OP_SRV_RUN);
    CHECK(arm < g.nw);
    CHECK_EQ(g.w[arm].run_on, RCNODE_RUN_GRANTED);
    CHECK_EQ(g.w[arm].run, 7u);
    CHECK_EQ(g.w[arm].arm, 0u);
    /* Its end, and the next run's grant after it. */
    clear_writes(&g);
    const srv_go_t none = go_of(0u, 1u);
    srv_node_run_scope(&g.c, false);
    srv_node_run_go(&g.c, &none);
    const srv_go_t next = go_of(8u, 1u);
    srv_node_run_scope(&g.c, true);
    srv_node_run_go(&g.c, &next);
    run(&g, 200u);
    CHECK(first_of(&g, RCNODE_OP_SRV_RUN) < first_of(&g, RCNODE_OP_SRV_GRANT));
    CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_RUN)].run_on, RCNODE_RUN_END);
    /* A row's next port: the end of the one before goes with the scope on. */
    run(&g, 100u);
    clear_writes(&g);
    const srv_go_t third = go_of(9u, 1u);
    srv_node_run_go(&g.c, &third);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 1u);
    CHECK(first_of(&g, RCNODE_OP_SRV_RUN) < first_of(&g, RCNODE_OP_SRV_GRANT));
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), 1u);
}

/** @brief The node's power report: the set point 5.00V. */
static void power_read(rig_t *g)
{
    g->c.have_pw = true;
    g->c.pw.set_mv = 5000u;
}

/* A hold for an ON: its GRANT and its end before the ON, once; nothing on a
 * link without a grant before, with the node not SAFE or in a run; a stop
 * between drops it with the ON; a write that fails is not sent again. */
TEST_CASE(a_hold_for_an_on_goes_before_it_as_a_grant_that_ends)
{
    enum { WELL, NO_GRANT_YET, ARMED, IN_A_RUN, NO_SET_POINT, OLDER, STOPPED,
           CASES };
    const uint16_t flags = RCNODE_SF_BEAT | RCNODE_SF_RUN_FREE
                           | RCNODE_SF_ACCEPTED;
    for (int k = 0; k < (int)CASES; ++k) {
        static rig_t g;
        rig_up(&g);
        frame(&g, RCNODE_SRV_SAFE, flags, 0u);
        power_read(&g);
        const srv_go_t o = go_of(7u, 1u), none = go_of(0u, 1u);
        if (k != (int)NO_GRANT_YET) {
            srv_node_run_go(&g.c, &o);
            run(&g, 200u);
            srv_node_run_go(&g.c, &none);
            run(&g, 200u);
        }
        frame(&g, k == (int)ARMED ? RCNODE_SRV_ARMED : RCNODE_SRV_SAFE,
              k == (int)OLDER ? RCNODE_SF_BEAT | RCNODE_SF_ACCEPTED : flags, 0u);
        power_read(&g);
        g.c.pw.set_mv = k == (int)NO_SET_POINT ? 0u : 5000u;
        if (k == (int)IN_A_RUN) {
            srv_node_run_scope(&g.c, true);
        }
        clear_writes(&g);
        CHECK(srv_node_rail(&g.c, true));
        srv_node_held(&g.c, 9u, 1u, g.now);
        g.stop_seq += k == (int)STOPPED ? 1u : 0u;
        run(&g, 200u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), k == (int)WELL);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u) != 0u,
                 k != (int)STOPPED);
        if (k == (int)WELL) {
            const unsigned at = first_of(&g, RCNODE_OP_SRV_GRANT);
            const unsigned end = first_of(&g, RCNODE_OP_SRV_RUN);
            CHECK(at < end && end < first_of(&g, RCNODE_OP_SRV_POWER));
            CHECK_EQ(g.w[at].run, 9u);
            CHECK_EQ(g.w[at].run_port, 1u);
            CHECK_EQ(g.w[at].run_mv[0], 5000u);
            CHECK_EQ(g.w[at].run_mv[1], 0u);
            CHECK_EQ(g.w[end].run_on, RCNODE_RUN_END);
            run(&g, 6000u);             /* no word: it is no run */
            CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), 1u);
        }
    }
}

/* The run's word: the same GRANT every 5000ms while the run steps; a run
 * that hangs sends none. */
TEST_CASE(a_grant_goes_again_only_while_the_run_steps)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    srv_node_run_scope(&g.c, true);
    uint32_t word = 0u;
    const uint32_t from = g.c.goes;
    for (uint32_t ms = 0u; ms < 21000u; ms += 100u) {
        const srv_go_t o = go_of(7u, ++word);
        srv_node_run_go(&g.c, &o);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
        clear_writes(&g);
        run(&g, 100u);
        for (unsigned i = 0u; i < g.nw; ++i) {
            CHECK(g.w[i].op != RCNODE_OP_SRV_GRANT || g.w[i].run_mv[1] == 4800u);
        }
    }
    CHECK_EQ(g.c.goes - from, 5u);              /* 0, 5, 10, 15 and 20s */
    for (uint32_t ms = 0u; ms < 30000u; ms += 100u) {
        const srv_go_t o = go_of(7u, word);     /* it hangs */
        srv_node_run_go(&g.c, &o);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
        clear_writes(&g);
        run(&g, 100u);
    }
    CHECK(g.c.goes - from <= 6u);               /* the word of its last step */
}

/* A stop, the link's end and the bond's end: that number never goes again,
 * while the run still asks and steps. */
TEST_CASE(a_stop_or_a_lost_link_ends_the_grant_here_for_good)
{
    for (unsigned k = 0u; k < 3u; ++k) {
        static rig_t g;
        rig_up(&g);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
        srv_node_run_scope(&g.c, true);
        srv_go_t o = go_of(7u, 1u);
        srv_node_run_go(&g.c, &o);
        run(&g, 100u);
        CHECK_EQ(g.c.goes, 1u);
        if (k == 0u) {
            ++g.stop_seq;                       /* pressed and let go */
        } else if (k == 1u) {
            bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
            e.status = 0x208u;
            feed(&g, &e);
        } else {
            srv_node_bonded(&g.c, false);
            srv_node_bonded(&g.c, true);
        }
        run(&g, 10u);
        CHECK(g.c.go_dead);
        for (uint32_t ms = 0u; ms < 12000u; ms += 100u) {
            ++o.word;
            srv_node_run_go(&g.c, &o);
            clear_writes(&g);
            frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
            run(&g, 100u);
        }
        CHECK_EQ(g.c.goes, 1u);
        /* A hold taken while the panel stands stopped gives none. */
        g.stopped = true;
        run(&g, 10u);
        o = go_of(8u, 1u);
        srv_node_run_go(&g.c, &o);
        CHECK(!g.c.go_due);
    }
}

/* The panel's name: once a link, and only to a node that shows it. */
TEST_CASE(the_panels_name_goes_once_to_a_node_that_shows_it)
{
    static rig_t g;
    rig_up(&g);
    memcpy(g.c.cfg.who, "rcbench-1A2B", 13u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    clear_writes(&g);
    run(&g, 300u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WHO, 0u), 0u);     /* an older one */
    for (unsigned i = 0u; i < 5u; ++i) {
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT | RCNODE_SF_RUN_FREE, 0u);
        run(&g, 100u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WHO, 0u), 1u);
    CHECK_STR_EQ(g.w[first_of(&g, RCNODE_OP_SRV_WHO)].name, "rcbench-1A2B");
}

/* A GRANT and a name whose write timed out go again, with the same bytes; a
 * name the node refuses does not. */
TEST_CASE(a_grant_and_a_name_that_did_not_arrive_go_again)
{
    static rig_t g;
    for (unsigned k = 0u; k < 2u; ++k) {
        rig_up(&g);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
        run(&g, 100u);
        const srv_go_t o = go_of(7u, 1u);
        srv_node_run_scope(&g.c, true);
        srv_node_run_go(&g.c, NULL);
        srv_node_run_go(NULL, &o);
        CHECK(!g.c.go_due);
        srv_node_run_go(&g.c, &o);
        for (unsigned ms = 0u; ms < 100u && g.c.wr_op != RCNODE_OP_SRV_GRANT; ++ms) {
            g.wr_delay = 5u;
            run(&g, 1u);
        }
        CHECK_EQ(g.c.wr_op, RCNODE_OP_SRV_GRANT);
        g.fail_writes = 1u;
        g.fail_st = BLEU_STATUS_TIMEOUT;
        g.wr_delay = 0u;
        clear_writes(&g);
        if (k == 1u) {
            ++g.stop_seq;               /* a stop meanwhile: it is over */
        }
        run(&g, SRV_GO_RETRY_MS + 100u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), k == 0u ? 1u : 0u);
    }
    for (unsigned k = 0u; k < 2u; ++k) {
        rig_up(&g);
        run(&g, 100u);
        memcpy(g.c.cfg.who, "rcbench-1A2B", 13u);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT | RCNODE_SF_RUN_FREE, 0u);
        for (unsigned ms = 0u; ms < 100u && g.c.wr_op != RCNODE_OP_SRV_WHO; ++ms) {
            g.wr_delay = 5u;
            run(&g, 1u);
        }
        CHECK_EQ(g.c.wr_op, RCNODE_OP_SRV_WHO);
        g.fail_writes = 1u;
        g.fail_st = k == 0u ? BLEU_STATUS_TIMEOUT : 0x113u;
        g.wr_delay = 0u;
        clear_writes(&g);
        run(&g, 100u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_WHO, 0u), k == 0u ? 1u : 0u);
    }
}

/* Two paired panels: the second is told that the node is taken, in SETUP's
 * line and in the view, tries on, and has the link once it is free. */
TEST_CASE(a_second_panel_reads_that_the_node_is_taken)
{
    static rig_t g;
    rig_up(&g);
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = RCNODE_DISC_TAKEN;
    feed(&g, &e);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_TAKEN);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.link, SRV_LINK_TAKEN);
    CHECK(!v.fresh);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_NO_NODE);
    /* Any other end is no other panel. */
    rig_up(&g);
    e = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    e.status = 0x208u;
    feed(&g, &e);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_CONNECTING);
}

/* A run on a node port: while it stands every ARM goes as SRV_RUN begin
 * with its roles, the pair's too; its end owes one SRV_RUN end, before an
 * ARM owed; outside it an ARM is SRV_ARM again. */
TEST_CASE(a_runs_arms_go_as_run_and_its_end_once)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    srv_node_run_scope(&g.c, true);
    srv_node_run_scope(&g.c, true);         /* no change, nothing owed */
    clear_writes(&g);
    CHECK_EQ(srv_node_arm_roles(&g.c, 0x0002u, g.now), SRV_ARM_OK);
    run(&g, 60u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 1u);
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_RUN) {
            CHECK_EQ(g.w[i].run_on, 1u);
            CHECK_EQ(g.w[i].arm, 0x0002u);
        }
    }
    CHECK_EQ(srv_node_pair_card(&g.c, SRV_PAIR_ARM, 0x0002u, g.now), SRV_ARM_OK);
    run(&g, 60u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 2u);
    /* The end: one SRV_RUN end, then a plain ARM again. */
    clear_writes(&g);
    srv_node_run_scope(&g.c, false);
    CHECK_EQ(srv_node_arm_roles(&g.c, 0x0002u, g.now), SRV_ARM_OK);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 1u);
    CHECK_EQ(g.c.run_ends, 1u);
    unsigned end_at = g.nw, arm_at = g.nw;
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_RUN) {
            CHECK_EQ(g.w[i].run_on, 0u);
            CHECK_EQ(g.w[i].arm, 0u);
            end_at = i;
        } else if (g.w[i].op == RCNODE_OP_SRV_ARM && arm_at == g.nw) {
            arm_at = i;
        }
    }
    CHECK(end_at < arm_at);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    run(&g, 200u);
    CHECK_EQ(g.c.run_ends, 1u);
}

TEST_CASE(a_stop_drops_an_arm_owed)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    /* Hold the answers: a KEEPALIVE in flight keeps the ARM owed. */
    bleu_act_t a;
    g.now += SRV_KA_MS;
    srv_node_panel(&g.c, true, false, 0u);
    CHECK(srv_node_step(&g.c, g.now, false, &a));
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    g.stop_seq = 1u;
    srv_node_panel(&g.c, true, false, 1u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.stops, 1u);
    clear_writes(&g);
    act(&g, &a);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_STOP, 0u), 1u);
    /* An ARM asked while the STOP is owed is refused. */
    g.stop_seq = 2u;
    srv_node_panel(&g.c, true, false, 2u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_STOPPED);
}

TEST_CASE(safe_is_owed_on_the_press)
{
    static rig_t g;
    rig_init(&g);
    CHECK(!srv_node_safe(&g.c));       /* no link yet */
    run(&g, 50u);
    clear_writes(&g);
    CHECK(srv_node_safe(&g.c));
    run(&g, 1u);
    CHECK(g.nw >= 1u);
    CHECK_EQ(g.w[0].op, RCNODE_OP_SRV_SAFE);
    CHECK_EQ(g.c.safes, 1u);
}

TEST_CASE(a_live_node_lost_is_one_error)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    run(&g, SRV_STALE_MS + 10u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);   /* nothing live: no error */
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_BEAT, 0u);
    CHECK(g.c.live);
    run(&g, SRV_STALE_MS - 1u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
    run(&g, 2u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    run(&g, 1000u);
    CHECK_EQ(srv_node_errors(&g.c), 1u);
    /* A port on, then the link ends. */
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0x0004u);
    bleu_evt_t d = ev(BLEU_EV_DISCONNECT, g.tok_conn);
    d.status = 0x208u;
    feed(&g, &d);
    run(&g, 1u);
    CHECK_EQ(srv_node_errors(&g.c), 2u);
    /* The rail on, then the node unbound. */
    run(&g, 3000u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_RAIL, 0u);
    CHECK(srv_node_unbind(&g.c, g.now));
    CHECK_EQ(srv_node_errors(&g.c), 3u);
}

/* SERVO's guard takes both counts from the view. */
TEST_CASE(the_view_counts_the_nodes_errors_and_the_safes_asked)
{
    static rig_t g;
    rig_up(&g);
    srv_view_t v;
    static const struct {
        uint8_t  ev;
        uint32_t n;
    } t[] = {
        { 0u, 0u },                  { RCNODE_SEV_STOP, 1u },
        { RCNODE_SEV_KA_LOST, 1u },  { RCNODE_SEV_IOMCU_LOST, 1u },
        { RCNODE_SEV_STALL, 1u },    { RCNODE_SEV_ARMED, 0u },
        { RCNODE_SEV_ASK_END, 0u },  { RCNODE_SEV_ARM_FAILED, 0u },
    };
    for (size_t i = 0; i < sizeof t / sizeof t[0]; ++i) {
        srv_node_view(&g.c, g.now, &v);
        const uint32_t was = v.node_errs;
        g.events = t[i].ev;
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
        srv_node_view(&g.c, g.now, &v);
        CHECK_EQ(v.node_errs - was, t[i].n);
    }
    const uint32_t was = v.safe_asks;
    (void)srv_node_safe(&g.c);
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.safe_asks - was, 1u);
}

TEST_CASE(frame_live_names_each_live_output)
{
    rcnode_srv_t f;
    memset(&f, 0, sizeof f);
    CHECK(!srv_node_frame_live(&f));
    f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU;
    CHECK(!srv_node_frame_live(&f));
    f.arm = RCNODE_SRV_ARM_WAIT;
    CHECK(srv_node_frame_live(&f));
    f.arm = RCNODE_SRV_SAFE;
    f.flags = RCNODE_SF_RAIL;
    CHECK(srv_node_frame_live(&f));
    f.flags = RCNODE_SF_RAIL_BUSY;
    CHECK(srv_node_frame_live(&f));
    f.flags = 0u;
    f.port_on = 0x0100u;
    CHECK(srv_node_frame_live(&f));
}

TEST_CASE(info_of_another_role_or_board_takes_no_frame_and_no_write)
{
    static rig_t g;
    rig_init(&g);
    g.board = RCNODE_BOARD_C6_ZERO;
    run(&g, 50u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_BOARD);
    clear_writes(&g);
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    run(&g, 200u);
    CHECK_EQ(g.nw, 0u);
    CHECK(!g.c.have_frame);
    CHECK(g.c.unread >= 1u);

    rig_init(&g);
    g.role = RCNODE_ROLE_ANGLE;
    run(&g, 50u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_WRONG);
    rig_init(&g);
    g.proto = (uint8_t)(RCNODE_PROTO + 1u);
    run(&g, 50u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_WRONG);
}

TEST_CASE(frames_and_status_make_the_view)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_ARMED, RCNODE_SF_BEAT | RCNODE_SF_RAIL, 0x0003u);
    status(&g, 0u, RCNODE_ST_SENSOR);
    run(&g, 1u);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.link, SRV_LINK_UP);
    CHECK(v.fresh);
    CHECK(v.live);
    CHECK_EQ(v.f.arm, RCNODE_SRV_ARMED);
    CHECK_EQ(v.f.port_on, 0x0003u);
    CHECK_EQ(v.f.rail_mv, 6000u);
    CHECK(v.fw_known);
    CHECK_EQ(v.fw[1], 24u);
    CHECK(v.ka_flowing);
    run(&g, SRV_STALE_MS);
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.link, SRV_LINK_QUIET);
    CHECK(!v.fresh);
    CHECK_EQ(v.f.arm, 0u);
    /* A packet of another type counts as bad. */
    bleu_evt_t e = ev(BLEU_EV_NOTIFY, 0u);
    e.h1 = AR_STREAM_VAL;
    rcnode_ang_t a;
    memset(&a, 0, sizeof a);
    a.n = 1u;
    e.len = (uint8_t)rcnode_enc_ang(&a, e.data, sizeof e.data);
    feed(&g, &e);
    CHECK_EQ(g.c.bad, 1u);
    /* A lost frame counts by its seq. */
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    ++g.seq;
    frame(&g, RCNODE_SRV_SAFE, 0u, 0u);
    CHECK_EQ(g.c.lost, 1u);
}

TEST_CASE(lang_goes_once_a_link_and_on_a_change)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 1u);
    g.lang = RCNODE_LANG_DE;
    config(&g, true, AR_ADDR);
    run(&g, 200u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 2u);
    rig_init(&g);
    g.refuse_lang = true;
    run(&g, 500u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 0u);
    CHECK(g.c.lang_none);
    CHECK(writes_of(&g, RCNODE_OP_SRV_KA, 0u) >= 8u);
}

TEST_CASE(a_scan_lists_servo_nodes_and_is_refused_while_armed)
{
    static rig_t g;
    rig_init(&g);
    CHECK_EQ(srv_node_scan(&g.c, true, g.now), SRV_SCAN_ARMED);
    CHECK_EQ(srv_node_unbind(&g.c, g.now), true);
    run(&g, 10u);
    CHECK_EQ(srv_node_scan(&g.c, false, g.now), SRV_SCAN_STARTED);
    step(&g);
    adv(&g, 0x10u, -50, RCNODE_ROLE_SERVO);
    adv(&g, 0x11u, -40, RCNODE_ROLE_ANGLE);
    srv_view_t v;
    srv_node_view(&g.c, g.now, &v);
    CHECK_EQ(v.found_n, 1u);
    CHECK_EQ(v.hidden, 1u);
    CHECK(srv_node_bind(&g.c, 0u, g.now) || v.link == SRV_LINK_SCANNING);
}

TEST_CASE(no_write_while_off_or_unbound)
{
    static rig_t g;
    rig_up(&g);
    config(&g, false, AR_ADDR);
    clear_writes(&g);
    ++g.stop_seq;
    run(&g, 500u);
    CHECK_EQ(g.nw, 0u);
    CHECK_EQ(srv_node_link(&g.c, g.now), SRV_LINK_OFF);
}

/* Writes that complete @p delay ms after they go: ARM and LANG still go
 * within the node's 300ms, and no two KEEPALIVEs reach the node more than
 * 300ms apart. */
static void slow_link(uint32_t delay)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    g.wr_delay = delay;
    run(&g, 300u);
    clear_writes(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    CHECK_EQ(srv_node_arm(&g.c, g.now), SRV_ARM_OK);
    g.lang = 1u;
    config(&g, true, AR_ADDR);
    const uint32_t t0 = g.now;
    for (unsigned k = 0u; k < 20u; ++k) {
        run(&g, 100u);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 1u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_LANG, 0u), 1u);
    uint32_t last_ka = t0;
    uint32_t arm_at = 0u;
    uint32_t lang_at = 0u;
    for (unsigned i = 0u; i < g.nw; ++i) {
        if (g.w[i].op == RCNODE_OP_SRV_KA) {
            CHECK((uint32_t)(g.w_ms[i] - last_ka) < 300u);
            last_ka = g.w_ms[i];
        } else if (g.w[i].op == RCNODE_OP_SRV_ARM) {
            arm_at = g.w_ms[i];
        } else if (g.w[i].op == RCNODE_OP_LANG) {
            lang_at = g.w_ms[i];
        }
    }
    CHECK(arm_at != 0u && (uint32_t)(arm_at - t0) < 300u);
    CHECK(lang_at != 0u && (uint32_t)(lang_at - t0) < 300u + delay);
    CHECK((uint32_t)(g.now - last_ka) < 300u);
}

TEST_CASE(arm_and_lang_go_on_a_link_that_answers_in_60ms)
{
    slow_link(60u);
}

TEST_CASE(arm_and_lang_go_on_a_link_that_answers_in_100ms)
{
    slow_link(100u);
}

TEST_CASE(a_stop_flag_change_goes_before_an_arm_or_lang_owed)
{
    static rig_t g;
    rig_up(&g);
    run(&g, 200u);
    g.wr_delay = 60u;
    run(&g, 200u);
    g.lang = 1u;
    config(&g, true, AR_ADDR);
    g.stopped = true;
    clear_writes(&g);
    run(&g, 200u);
    /* The write in flight at the change completes first; the next is the
     * KEEPALIVE with STOP, before the LANG owed. */
    CHECK(g.nw >= 3u);
    CHECK_EQ(g.w[1].op, RCNODE_OP_SRV_KA);
    CHECK_EQ(g.w[1].ka, RCNODE_KA_STOP);
    CHECK(g.w[0].op != RCNODE_OP_LANG);
}

/** @brief The frame's flags for @p n OFFs pressed on the node since its
 *         start. */
static uint16_t offs(unsigned n)
{
    return (uint16_t)((n << RCNODE_SF_OFFS_SHIFT) & RCNODE_SF_OFFS_MASK);
}

/** @brief The count in the view. */
static uint32_t seen(rig_t *g)
{
    srv_view_t v;
    srv_node_view(&g->c, g->now, &v);
    CHECK_EQ(v.node_offs, srv_node_offs(&g->c));
    return v.node_offs;
}

/** @brief The link ends and comes back, as after a restart of the node. */
static void link_again(rig_t *g)
{
    bleu_evt_t e = ev(BLEU_EV_DISCONNECT, g->tok_conn);
    e.status = 0x208u;
    feed(g, &e);
    run(g, 5000u);
    CHECK(g->c.linked && g->c.info_ok);
}

TEST_CASE(an_off_pressed_on_the_node_is_counted_from_the_links_first_frame)
{
    static rig_t g;
    CHECK_EQ(srv_node_offs(NULL), 0u);
    rig_up(&g);
    /* The start of the link is whatever the node has counted. */
    frame(&g, RCNODE_SRV_SAFE, offs(3u), 0x001u);
    CHECK_EQ(seen(&g), 0u);
    frame(&g, RCNODE_SRV_SAFE, offs(3u), 0x001u);
    CHECK_EQ(seen(&g), 0u);
    frame(&g, RCNODE_SRV_SAFE, offs(4u), 0u);   /* 3 to 0 */
    CHECK_EQ(seen(&g), 1u);
    /* Two in one frame, and one past frames that were lost. */
    frame(&g, RCNODE_SRV_SAFE, offs(6u), 0u);
    CHECK_EQ(seen(&g), 3u);
    g.seq = (uint8_t)(g.seq + 5u);
    frame(&g, RCNODE_SRV_SAFE, offs(7u), 0u);
    CHECK_EQ(seen(&g), 4u);
}

TEST_CASE(a_node_restarted_or_older_counts_no_off_and_nothing_goes_on)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, offs(2u), 0u);
    /* Restarted: its count begins anew, and so does the panel's. */
    link_again(&g);
    clear_writes(&g);
    frame(&g, RCNODE_SRV_SAFE, offs(0u), 0u);
    CHECK_EQ(seen(&g), 0u);
    /* An older node sends 0 with every other flag. */
    for (unsigned i = 0u; i < 20u; ++i) {
        frame(&g, RCNODE_SRV_SAFE, (uint16_t)(0x3FFFu & (i * 0x0777u)), 0u);
        run(&g, 100u);
    }
    CHECK_EQ(seen(&g), 0u);
    /* Whatever the bits do, no write but the KEEPALIVE and LANG follows. */
    for (unsigned i = 0u; i < 40u; ++i) {
        frame(&g, RCNODE_SRV_SAFE, offs(i * i + (i >> 2)), 0u);
        run(&g, 100u);
    }
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 0u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_ARM, 0u), 0u);
    CHECK_EQ(srv_node_errors(&g.c), 0u);
}

/* A GRANT refused at the write is over, and an ON goes.  A run's first one
 * that timed out goes again after 100ms, and an ON or an ARM asked meanwhile
 * waits for it: the node would take the ON as no run's.  An OFF does not. */
TEST_CASE(nothing_of_a_run_goes_before_its_first_grant_is_out)
{
    static rig_t g;
    for (unsigned k = 0u; k < 2u; ++k) {
        rig_up(&g);
        frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
        run(&g, 100u);
        srv_node_run_scope(&g.c, true);
        const srv_go_t o = go_of(7u, 1u);
        srv_node_run_go(&g.c, &o);
        g.wr_delay = 0u;
        for (unsigned ms = 0u; ms < 100u && !g.c.go_wait && !g.c.go_dead; ++ms) {
            g.wr_delay = 5u;
            run(&g, 1u);
            if (g.c.wr_op == RCNODE_OP_SRV_GRANT) {
                g.fail_writes = 1u;
                g.fail_st = k == 0u ? 0x10Eu : BLEU_STATUS_TIMEOUT;
                g.wr_delay = 0u;
            }
        }
        CHECK_EQ(g.c.go_dead, k == 0u);
        clear_writes(&g);
        const uint32_t at = g.now;
        CHECK(srv_node_rail(&g.c, true));
        if (k == 1u) {
            frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
            CHECK_EQ(srv_node_arm_roles(&g.c, 0x0002u, g.now), SRV_ARM_OK);
            CHECK(srv_node_port(&g.c, 5u, false));
        }
        run(&g, 80u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u);
        CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_POWER)].pw_on, 1u - k);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), 0u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 0u);
        run(&g, 1000u);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_GRANT, 0u), k);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_POWER, 0u), 1u + k);
        CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), k);
        if (k == 1u) {
            const unsigned i = first_of(&g, RCNODE_OP_SRV_GRANT);
            CHECK(g.w_ms[i] - at + 2u >= SRV_GO_RETRY_MS);
            CHECK(i < first_of(&g, RCNODE_OP_SRV_RUN));
        }
    }
}

/* Between two ports of a row the scope stands on: the first port's end says
 * that a next one follows; the row's end, the scope's, ends it. */
TEST_CASE(a_rows_ends_say_whether_a_port_follows)
{
    static rig_t g;
    rig_up(&g);
    frame(&g, RCNODE_SRV_SAFE, RCNODE_SF_BEAT, 0u);
    srv_node_run_scope(&g.c, true);
    const srv_go_t first = go_of(7u, 1u);
    srv_node_run_go(&g.c, &first);
    run(&g, 100u);
    clear_writes(&g);
    const srv_go_t none = go_of(0u, 1u);
    srv_node_run_go(&g.c, &none);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 1u);
    CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_RUN)].run_on, RCNODE_RUN_NEXT);
    const srv_go_t last = go_of(8u, 1u);
    srv_node_run_go(&g.c, &last);
    run(&g, 100u);
    clear_writes(&g);
    srv_node_run_go(&g.c, &none);               /* both in one frame */
    srv_node_run_scope(&g.c, false);
    run(&g, 100u);
    CHECK_EQ(writes_of(&g, RCNODE_OP_SRV_RUN, 0u), 1u);
    CHECK_EQ(g.w[first_of(&g, RCNODE_OP_SRV_RUN)].run_on, RCNODE_RUN_END);
}

int main(void)
{
    RUN(a_rows_ends_say_whether_a_port_follows);
    RUN(nothing_of_a_run_goes_before_its_first_grant_is_out);
    RUN(null_arguments_do_nothing);
    RUN(a_keepalive_goes_every_50ms_while_the_panel_is_alive);
    RUN(a_panel_that_is_not_alive_sends_no_keepalive);
    RUN(a_stopped_panel_sends_keepalives_with_stop);
    RUN(a_new_stop_writes_stop_first);
    RUN(a_stop_waits_only_for_the_write_in_flight);
    RUN(a_stop_that_fails_is_owed_again);
    RUN(arm_needs_a_current_frame_a_live_panel_and_no_stop);
    RUN(arm_and_lang_go_on_a_link_that_answers_in_60ms);
    RUN(arm_and_lang_go_on_a_link_that_answers_in_100ms);
    RUN(a_stop_flag_change_goes_before_an_arm_or_lang_owed);
    RUN(a_grant_goes_before_everything_its_run_asks);
    RUN(the_panels_name_goes_once_to_a_node_that_shows_it);
    RUN(a_grant_and_a_name_that_did_not_arrive_go_again);
    RUN(a_second_panel_reads_that_the_node_is_taken);
    RUN(a_hold_for_an_on_goes_before_it_as_a_grant_that_ends);
    RUN(a_grant_goes_again_only_while_the_run_steps);
    RUN(a_stop_or_a_lost_link_ends_the_grant_here_for_good);
    RUN(a_runs_arms_go_as_run_and_its_end_once);
    RUN(a_stop_drops_an_arm_owed);
    RUN(safe_is_owed_on_the_press);
    RUN(a_live_node_lost_is_one_error);
    RUN(the_view_counts_the_nodes_errors_and_the_safes_asked);
    RUN(frame_live_names_each_live_output);
    RUN(info_of_another_role_or_board_takes_no_frame_and_no_write);
    RUN(frames_and_status_make_the_view);
    RUN(lang_goes_once_a_link_and_on_a_change);
    RUN(a_scan_lists_servo_nodes_and_is_refused_while_armed);
    RUN(no_write_while_off_or_unbound);
    RUN(an_off_pressed_on_the_node_is_counted_from_the_links_first_frame);
    RUN(a_node_restarted_or_older_counts_no_off_and_nothing_goes_on);
    return test_summary("srv_node");
}
