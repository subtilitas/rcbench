/**
 * @file test_srvn_test.c
 * @brief SERVO NODE > TEST's engine (srvn_test.c, srvn_test_report.c): the
 *        run against srvn_test_sim.h's model of the node that takes the run's requests, at its limits:
 *        the default channel list (switch, no BEC, no throttle); the rail
 *        at the step under 3000ms and the error at 3000ms; 50mV from the
 *        step; SAG LIMIT 0.50V with a sag of 0.49V and 0.50V and SAG LIMIT
 *        OFF; a stall on one channel ending the whole run, the node's stall
 *        stop and the panel's own two windows past the node's rule; late
 *        window gaps at 149/150ms, a second at 9999ms and 10000ms, a gap of
 *        300ms; the node's card closed and its 11000ms; PREP's 3000ms; the
 *        sources as they were after the run; NOT MEASURABLE, FAIL and the
 *        brown-out walk; the files' lines in their order, the rows a full
 *        ring drops, the report's ABORTED line for every end.  The tab is
 *        test_srvn_test_tab.c's.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_test_sim.h"

/* ------------------------------------------------------------- the start */

TEST_CASE(the_default_channels_have_a_switch_no_bec_and_no_throttle)
{
    sim_init();
    g.v.f.fitted = 0x01EFu;        /* S5 has no switch */
    g.v.pw.bec = 0x0004u;          /* S3 a BEC */
    CHECK_EQ(snt_default_chans(&g.v, 0x00FFu), 0x00EBu);   /* S9 a throttle */
    g.v.pw_fresh = false;          /* a BEC not known: not judged */
    CHECK_EQ(snt_default_chans(&g.v, 0x01FFu), 0x01EFu);
    CHECK_EQ(snt_default_chans(NULL, 0x01FFu), 0u);
}

TEST_CASE(start_is_refused_with_its_first_reason)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    unsigned bad = 99u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, &bad), SNT_WHY_OK);
    CHECK_EQ(snt_why(NULL, &c, &g.v, 0u, NULL), SNT_WHY_NO_NODE);
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x0005u, &bad), SNT_WHY_NO_SLOT);
    CHECK_EQ(bad, 1u);             /* S2 */
    g.v.pw.bec = 0x0004u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, &bad), SNT_WHY_BEC);
    CHECK_EQ(bad, 2u);
    g.v.pw.bec = 0u;
    c.chans = 0u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_CHANS);
    c = cfg_short();
    c.steps_mv[0] = 7400u;         /* HV without HV SERVO */
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_STEPS);
    c.hv = true;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_OK);
    c = cfg_short();
    g.v.pw.set_mv = 0u;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_SET);
    g.v.pw.set_mv = 5000u;
    g.v.f.arm = RCNODE_SRV_ARMED;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NOT_SAFE);
    g.v.f.arm = RCNODE_SRV_SAFE;
    g.v.stopped = true;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_STOPPED);
    g.v.stopped = false;
    g.v.win_fresh = false;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_STREAM);
    g.v.fresh = false;
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_NO_NODE);
    g.v.fresh = true;
    g.v.win_fresh = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(snt_why(&run, &c, &g.v, 0x01FFu, NULL), SNT_WHY_RUNNING);
    char t[128];
    for (int w = SNT_WHY_OK; w <= SNT_WHY_NO_SET; ++w) {
        (void)snt_why_text((snt_why_t)w, 2u, t, sizeof(t));
        CHECK(w == SNT_WHY_OK ? t[0] == '\0' : t[0] != '\0');
    }
    (void)snt_why_text(SNT_WHY_NO_SLOT, 99u, t, sizeof(t));
    CHECK(strstr(t, "S1") != NULL);
}

TEST_CASE(prep_sets_bench_and_the_set_point_then_asks_arm)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const srvn_req_t *src = last(SRVN_REQ_SOURCE);
    CHECK(src != NULL && src->on == RCNODE_SSRC_BENCH && src->a == 0x0007u);
    const srvn_req_t *mv = last(SRVN_REQ_SETMV);
    CHECK(mv != NULL && mv->a == 4800u && mv->on == 0u);   /* rail off: no hold */
    CHECK_EQ(count(SRVN_REQ_ARM_RUN, 0), 0);
    sim_run(50u);
    CHECK_EQ(count(SRVN_REQ_ARM_RUN, 0), 1);
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    CHECK_EQ(g.ncmd, 0);           /* no command before ARMED */
}

TEST_CASE(prep_not_read_back_in_3000ms_ends_with_nothing_on)
{
    sim_init();
    g.sources = false;             /* the node takes no SOURCE */
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const uint32_t t0 = g.now;
    sim_quiet(2999u);
    CHECK_EQ(run.st, (uint8_t)SNT_PREP);
    sim_quiet(1u);
    CHECK_EQ(g.now - t0, 3000u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_PREP);
    CHECK_EQ(count(SRVN_REQ_ARM_RUN, 0), 0);
    CHECK_EQ(count(SRVN_REQ_SAFE, 0), 0);
    CHECK_EQ(count(SRVN_REQ_RAIL, 0), 0);
    CHECK_EQ(run.errors, 0u);
}

TEST_CASE(the_card_closed_or_11000ms_ends_the_run_safe)
{
    sim_init();
    g.card_ms = 0u;                /* nobody holds the card */
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    sim_run(50u);
    const uint32_t ask = g.now;
    while (g.now - ask < 10950u) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_CARD);
    CHECK_EQ(count(SRVN_REQ_SAFE, 0), 1);
    CHECK_EQ(count(SRVN_REQ_RAIL, 0), 0);
    /* The card shown and closed without its hold. */
    sim_init();
    g.card_ms = 0u;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    sim_run(200u);
    CHECK_EQ(g.v.f.arm, RCNODE_SRV_ARM_ASK);
    g.arm_asked = false;
    g.v.f.arm = RCNODE_SRV_SAFE;
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_CARD);
}

/* -------------------------------------------------------------- the rail */

TEST_CASE(the_rail_at_the_step_under_3000ms_runs_and_at_3000ms_is_an_error)
{
    sim_init();
    g.rail_ms = 5000u;             /* the rail comes late */
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_POWER; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_POWER);
    const int from = g.nreq;
    const uint32_t t0 = run.t0;
    CHECK(last(SRVN_REQ_RAIL) != NULL && last(SRVN_REQ_RAIL)->on == 1u);
    const srvn_req_t *p = last(SRVN_REQ_PORT);
    CHECK(p != NULL && p->on == 1u && p->a == 0x0007u);
    const srvn_req_t *st = last(SRVN_REQ_STALL);
    CHECK(st != NULL && st->a == 0x0007u && st->b == 2000u && st->on == 20u);
    CHECK(g.ncmd >= 1);
    CHECK_EQ(g.cmd[0], 500u);
    CHECK_EQ(g.cmd[3], RCNODE_CMD_NONE);
    wins_to(t0 + 2950u);
    g.now += 49u;
    sim_quiet(0u);
    CHECK_EQ(g.now - t0, 2999u);
    CHECK_EQ(run.st, (uint8_t)SNT_POWER);
    g.rail_ms = 0u;                /* ready exactly at 3000ms: too late */
    sim_quiet(1u);
    CHECK_EQ(g.now - t0, 3000u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_RAIL);
    CHECK_EQ(run.errors, 1u);
    CHECK_EQ(run.err_end, (uint8_t)SNT_END_RAIL);
    all_off_since(from, 0x0007u);
    /* Ready at 2999ms: the step runs. */
    sim_init();
    g.rail_ms = 5000u;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_POWER; ++i) {
        sim_run(50u);
    }
    const uint32_t t1 = run.t0;
    wins_to(t1 + 2950u);
    g.now += 48u;
    g.rail_ms = 0u;
    sim_quiet(1u);
    CHECK_EQ(g.now - t1, 2999u);
    CHECK_EQ(run.st, (uint8_t)SNT_SETTLE);
    CHECK_EQ(run.errors, 0u);
}

TEST_CASE(the_rail_within_50mv_of_the_step_is_at_it_and_51mv_is_not)
{
    sim_init();
    g.rail_off_mv = -50;
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_init();
    g.rail_off_mv = 51;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    sim_run(4000u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_RAIL);
    CHECK_EQ(run.errors, 1u);
}

/* --------------------------------------------------------------- the run */

TEST_CASE(a_whole_run_passes_and_restores_the_sources)
{
    sim_init();
    g.v.w.win.src = 0x15555u & ~(3u << 2u);   /* S2 OFF, the rest PASS */
    snt_cfg_t c = cfg_short();
    c.n_steps = 2u;
    c.steps_mv[1] = 6000u;
    start_to_settle(&c);
    CHECK(run.steps[0].run);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK(run.steps[1].run);
    for (unsigned k = 0; k < 3u; ++k) {
        CHECK_EQ(run.verdict[k], (uint8_t)SNT_V_PASS);
        /* 2 moves ONE BY ONE and 2 ALL TOGETHER a step, all seen. */
        CHECK_EQ(run.steps[0].c[k].moves, 4u);
        CHECK_EQ(run.steps[0].c[k].seen, 4u);
        CHECK(run.steps[0].c[k].idle_ok);
        CHECK_EQ(run.steps[0].c[k].idle_ma, 20);
        CHECK_EQ(run.steps[0].c[k].hold_ma, 40);
        CHECK_EQ(run.steps[0].c[k].peak_ma, 310);
    }
    CHECK_EQ(run.verdict[3], (uint8_t)SNT_V_NONE);
    CHECK(!run.run_fail);
    CHECK_EQ(run.stall_rule, 2u);
    CHECK_EQ(run.steps[1].mv, 6000u);
    /* A raise with the rail on carries the run's hold. */
    bool raised = false;
    for (int i = 0; i < g.nreq; ++i) {
        raised = raised || (g.req[i].kind == SRVN_REQ_SETMV && g.req[i].a == 6000u
                            && g.req[i].on == 1u);
    }
    CHECK(raised);
    /* The end: OFFs, then SAFE read, then the sources as they were. */
    CHECK_EQ(run.st, (uint8_t)SNT_END);
    const int before = g.nreq;
    sim_run(50u);
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 2);
    bool off = false, pass = false;
    for (int i = before; i < g.nreq; ++i) {
        const srvn_req_t *r = &g.req[i];
        off = off || (r->kind == SRVN_REQ_SOURCE && r->on == RCNODE_SSRC_OFF && r->a == 0x0002u);
        pass = pass || (r->kind == SRVN_REQ_SOURCE && r->on == RCNODE_SSRC_PASS
                        && r->a == 0x0005u);
    }
    CHECK(off);
    CHECK(pass);
    sim_run(500u);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 2);   /* once */
}

TEST_CASE(the_sources_wait_for_the_stop_to_end_and_go_with_the_link)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.v.stopped = true;
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STOP);
    CHECK_EQ(run.errors, 0u);       /* the panel's own stop counts there */
    const int before = g.nreq;
    sim_run(500u);
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 0);   /* stopped: later */
    g.v.stopped = false;
    sim_run(50u);
    CHECK_EQ(count(SRVN_REQ_SOURCE, before), 1);
    /* The link ends before the stop does: nothing restored. */
    sim_init();
    start_to_settle(&c);
    g.v.stopped = true;
    sim_run(500u);
    g.v.fresh = false;
    sim_quiet(50u);
    g.v.fresh = true;
    g.v.stopped = false;
    const int n = g.nreq;
    sim_run(100u);
    CHECK_EQ(count(SRVN_REQ_SOURCE, n), 0);
}

TEST_CASE(sag_limit_050v_passes_049v_fails_050v_and_off_checks_none)
{
    static const struct { uint16_t drop, limit; bool fail; } k[] = {
        { 490u, 500u, false }, { 500u, 500u, true }, { 900u, 0u, false },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        sim_init();
        g.drop_mv = k[i].drop;
        snt_cfg_t c = cfg_short();
        c.chans = 0x0001u;
        c.move = SNT_MOVE_ALL;
        c.sag_mv = k[i].limit;
        start_to_settle(&c);
        sim_to_end();
        CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
        CHECK_EQ(run.steps[0].sag_mv, k[i].drop);
        CHECK_EQ(run.sag_fail, k[i].fail);
        CHECK_EQ(run.run_fail, k[i].fail);
        CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_PASS);
    }
}

TEST_CASE(an_unseen_move_is_not_measurable_and_idle_over_its_limit_fails)
{
    sim_init();
    g.dead_mv[1] = 9000u;          /* S2 never moves */
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ALL;
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_PASS);
    CHECK_EQ(run.verdict[1], (uint8_t)SNT_V_UNSEEN);
    CHECK_EQ(run.steps[0].c[1].seen, 0u);
    CHECK(!run.run_fail);
    sim_init();
    c.idle_max_ma = 19u;
    c.hold_max_ma = 40u;           /* at its limit: not over */
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_FAIL);
    CHECK_EQ(run.fails[0], SNT_F_IDLE);
    CHECK(run.run_fail);
}

TEST_CASE(the_brown_out_walk_finds_where_each_servo_stops_moving)
{
    sim_init();
    g.dead_mv[1] = 4200u;          /* S2 moves down to 4.50V, not at 4.00V */
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ALL;
    c.brownout = true;
    c.bo_floor_mv = 3000u;
    c.bo_step_mv = 500u;
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.n_bo, 5u);        /* 5.00, 4.50, 4.00, 3.50, 3.00V */
    CHECK_EQ(run.bo_mv[0], 0u);    /* moved at every voltage */
    CHECK_EQ(run.bo_mv[1], 4000u);
    CHECK_EQ(run.verdict[1], (uint8_t)SNT_V_PASS);
    /* A floor off the grid is the last voltage itself. */
    sim_init();
    c.bo_step_mv = 700u;
    g.dead_mv[0] = 9000u;
    g.dead_mv[1] = 9000u;          /* both gone at the first voltage */
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.n_bo, 4u);        /* 5.00, 4.30, 3.60, 3.00V */
    CHECK_EQ(run.bo_mv[0], 5000u);
    CHECK_EQ(run.bo_k, 0u);        /* the walk stops when all are gone */
}

/* ------------------------------------------------------------ the stops */

TEST_CASE(a_stall_on_one_channel_ends_the_whole_run)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    const int from = g.nreq;
    /* The node's stall stop on S2: its STOP, the channel in the op fields. */
    g.v.f.arm = RCNODE_SRV_SAFE;
    g.arm_asked = false;
    g.v.w.win.op = RCNODE_OP_SRV_STALL;
    g.v.w.win.op_res = RCNODE_SOR_TAKEN;
    g.v.w.win.op_why = 2u;
    ++g.v.w.win.op_seq;
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STALL);
    CHECK_EQ(run.end_ch, 2u);
    CHECK_EQ(run.errors, 0u);      /* the node's STOP is the pair's error */
    all_off_since(from, 0x0007u);
    /* The node does not stop: the panel's own, 2 windows past its rule. */
    sim_init();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;          /* at the threshold */
    const uint32_t t0 = g.now;
    sim_run((uint32_t)(run.stall_wins + SNT_STALL_EXTRA - 1u) * 50u);
    CHECK(snt_running(&run));
    sim_run(50u);
    CHECK_EQ(g.now - t0, 22u * 50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STALL_P);
    CHECK_EQ(run.end_ch, 1u);
    CHECK_EQ(run.errors, 1u);
    CHECK(run.fails[0] & SNT_F_STALL);
    /* 1mA under it: no stop, no fail. */
    sim_init();
    start_to_settle(&c);
    g.stall_ma[0] = 1999;
    sim_run(2000u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.fails[0], 0u);
}

TEST_CASE(the_node_refusing_the_stall_rule_is_named_in_the_report)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_POWER; ++i) {
        sim_run(50u);
    }
    g.v.w.win.op_res = RCNODE_SOR_REFUSED;
    g.v.w.win.op_why = RCNODE_SOY_NO_PANEL;
    sim_run(50u);
    CHECK_EQ(run.stall_rule, 3u);
    char line[SNT_LINE_MAX];
    bool named = false;
    for (unsigned i = 0; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        named = named || strstr(line, "4.00A critical limit was the only") != NULL;
    }
    CHECK(named);
}

TEST_CASE(late_window_gaps_ride_once_in_10s_and_300ms_ends_the_run)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.settle_ms = 30000u;          /* long enough for 10s of windows */
    start_to_settle(&c);
    win_at(g.now + 149u);          /* 149ms: not late */
    CHECK_EQ(run.lates, 0u);
    win_at(g.now + 150u);          /* 150ms: late, rides */
    CHECK_EQ(run.lates, 1u);
    CHECK_EQ(run.gap_ms, 150u);    /* for the next row of the CSV */
    const uint32_t first = g.now;
    wins_to(first + 9999u - 150u);
    CHECK(snt_running(&run));
    win_at(first + 9999u);         /* a second, 9999ms after the first */
    CHECK_EQ(run.end, (uint8_t)SNT_END_LATE);
    CHECK_EQ(run.errors, 1u);
    /* At 10000ms it rides. */
    sim_init();
    start_to_settle(&c);
    win_at(g.now + 200u);
    const uint32_t f2 = g.now;
    wins_to(f2 + 10000u - 150u);
    win_at(f2 + 10000u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.lates, 2u);
    /* A late gap within 10s of that one: an error, 299ms long too. */
    win_at(g.now + 299u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_LATE);
    /* 300ms without a window: the stream is lost. */
    sim_init();
    start_to_settle(&c);
    win_at(g.now + 299u);          /* the first late gap: rides */
    CHECK(snt_running(&run));
    win_at(g.now + 300u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STREAM);
    CHECK_EQ(run.errors, 0u);      /* srv_node's error, not this run's */
    /* 100ms windows: late from 250ms. */
    sim_init();
    g.v.win_steps = 2u;
    start_to_settle(&c);
    win_at(g.now + 249u);
    CHECK_EQ(run.lates, 0u);
    win_at(g.now + 250u);
    CHECK_EQ(run.lates, 1u);
}

TEST_CASE(a_view_with_no_window_for_300ms_ends_the_run)
{
    sim_init();
    const snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_quiet(299u);
    CHECK(snt_running(&run));
    sim_quiet(1u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STREAM);
}

TEST_CASE(stop_link_trip_and_leaving_armed_end_the_run_with_every_off)
{
    static const snt_end_t k_end[] = {
        SNT_END_STOP, SNT_END_LINK, SNT_END_TRIP, SNT_END_LEFT, SNT_END_USER, SNT_END_SCREEN,
    };
    for (size_t i = 0; i < sizeof(k_end) / sizeof(k_end[0]); ++i) {
        sim_init();
        const snt_cfg_t c = cfg_short();
        start_to_settle(&c);
        sim_run(1500u);            /* into the moves */
        const int from = g.nreq;
        switch (k_end[i]) {
        case SNT_END_STOP:   g.v.stopped = true; break;
        case SNT_END_LINK:   g.v.fresh = false; break;
        case SNT_END_TRIP:   ++g.v.trips; break;
        case SNT_END_LEFT:   g.v.f.arm = RCNODE_SRV_SAFE; g.arm_asked = false; break;
        default:             snt_abort(&run, k_end[i], g.now); break;
        }
        sim_quiet(1u);
        CHECK_EQ(run.end, (uint8_t)k_end[i]);
        CHECK_EQ(run.errors, 0u);
        all_off_since(from, 0x0007u);
        const int n = g.ncmd;
        sim_run(500u);
        CHECK_EQ(g.ncmd, n);       /* no command after the end */
    }
    /* An abort with no run does nothing. */
    sim_init();
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(g.nreq, 0);
    CHECK_EQ(run.end, (uint8_t)SNT_END_NONE);
    snt_abort(NULL, SNT_END_USER, 0u);
}

/* ------------------------------------------------------------- the files */

TEST_CASE(the_files_go_open_header_rows_report_end_in_that_order)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0005u;
    c.files = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const char *text = NULL;
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_OPEN);
    CHECK(snt_files_busy(&run));
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    CHECK_STR_EQ(text, "time (s);step (V);phase;moving;rail (V);vin (V);window;gap (ms)"
                       ";s1 pulse (us);s1 current (A);s1 max (A);s1 voltage (V)"
                       ";s3 pulse (us);s3 current (A);s3 max (A);s3 voltage (V)");
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_NONE);   /* no row before ARMED */
    for (int i = 0; i < 200 && run.st != (uint8_t)SNT_SETTLE; ++i) {
        sim_run(50u);
        while (snt_peek(&run, &text) == SNT_OUT_CSV) {
            snt_pop(&run);
        }
    }
    sim_run(50u);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    CHECK(strstr(text, ";4.80;settle;0;4.800;12.000;") != NULL);
    CHECK(strstr(text, ";1500;0.020;0.030;4.800;1500;0.020;0.030;4.800") != NULL);
    snt_pop(&run);
    /* A full ring drops the rows the card did not take, and counts them. */
    sim_run((SNT_ROWS + 4u) * 50u);
    CHECK_EQ(run.rows_n, SNT_ROWS);
    CHECK_EQ(run.rows_dropped, 4u);
    snt_abort(&run, SNT_END_USER, g.now);
    unsigned rows = 0u, txt = 0u;
    bool aborted = false;
    while (snt_peek(&run, &text) == SNT_OUT_CSV) {
        ++rows;
        snt_pop(&run);
    }
    uint8_t k;
    CHECK_EQ(rows, SNT_ROWS);
    while ((k = snt_peek(&run, &text)) == SNT_OUT_TXT) {
        aborted = aborted || strcmp(text, "ABORTED: STOP TEST") == 0;
        ++txt;
        snt_pop(&run);
    }
    CHECK(aborted);
    CHECK(txt > 15u);
    CHECK_EQ(k, SNT_OUT_END);
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_NONE);
    CHECK(!snt_files_busy(&run));
    snt_pop(&run);                 /* nothing to pop */
    CHECK_EQ(snt_peek(NULL, NULL), SNT_OUT_NONE);
    snt_pop(NULL);
}

TEST_CASE(the_report_names_every_end_and_a_complete_run)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_to_end();
    snt_set_file(&run, "NTEST004.CSV");
    char line[SNT_LINE_MAX];
    unsigned n = 0u;
    bool file = false, step = false, cell = false, verdict = false, ended = false;
    while (snt_report_line(&run, n, line, sizeof(line))) {
        file = file || strcmp(line, "File: NTEST004.CSV") == 0;
        step = step || strncmp(line, "Step 4.80V: lowest rail 4.80V", 29) == 0;
        cell = cell || strcmp(line, "  S2: idle 0.02A, holding 0.04A, peak 0.31A, "
                                    "lowest 4.80V, moves seen 4 of 4") == 0;
        verdict = verdict || strcmp(line, "S3 PASS") == 0;
        ended = ended || strcmp(line, "Ended: COMPLETE") == 0;
        ++n;
    }
    CHECK(file && step && cell && verdict && ended);
    CHECK(!snt_report_line(NULL, 0u, line, sizeof(line)));
    /* Each end's own line, its channel where it names one. */
    for (int e = SNT_END_USER; e < SNT_ENDS; ++e) {
        run.end = (uint8_t)e;
        run.end_ch = e == SNT_END_STALL ? 4u : 0u;
        unsigned i = 0u;
        char want[96];
        snprintf(want, sizeof(want), "ABORTED: %s%s", snt_end_text((snt_end_t)e),
                 e == SNT_END_STALL ? " S4" : "");
        bool seen = false;
        while (snt_report_line(&run, i++, line, sizeof(line))) {
            seen = seen || strcmp(line, want) == 0;
        }
        CHECK(seen);
        CHECK(snt_end_text((snt_end_t)e)[0] != '\0');
    }
    CHECK_STR_EQ(snt_end_text(SNT_END_NONE), "");
    /* The verdict line names a fail's reasons. */
    run.fails[0] = SNT_F_IDLE | SNT_F_HOLD | SNT_F_STALL;
    run.verdict[0] = SNT_V_FAIL;
    run.verdict[1] = SNT_V_UNSEEN;
    run.fails[1] = 0u;
    bool fail = false, unseen = false;
    for (unsigned i = 0; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        fail = fail || strcmp(line, "S1 FAIL: idle current over the limit, holding current "
                                    "over the limit, a window at the stall threshold or "
                                    "over") == 0;
        unseen = unseen || strcmp(line, "S2 NOT MEASURABLE: a move showed no movement") == 0;
    }
    CHECK(fail);
    CHECK(unseen);
}

TEST_CASE(the_csv_row_writes_empty_cells_without_samples)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    start_to_settle(&c);
    srv_win_rec_t r;
    memset(&r, 0, sizeof(r));
    r.ms = run.run_ms + 1234u;
    r.win.num = 77u;
    r.win.ch[0].mean_ma = -12;
    r.win.ch[0].max_ma = -3;
    r.win.have_i = 0x0001u;
    char row[SNT_LINE_MAX];
    (void)snt_csv_row(&run, &r, &g.v, row, sizeof(row));
    CHECK(strstr(row, "1.234;4.80;settle;0;") == row);
    CHECK(strstr(row, ";77;0;;-0.012;-0.003;") != NULL);
    CHECK_EQ(snt_csv_row(NULL, &r, &g.v, row, sizeof(row)), 0u);
    CHECK_EQ(snt_csv_row(&run, &r, &g.v, NULL, 0u), 0u);
    CHECK_EQ(snt_csv_header(&c, NULL, 0u), 0u);
    char small[16];
    CHECK_EQ(snt_csv_header(&c, small, sizeof(small)), 15u);   /* held to the buffer */
}

TEST_CASE(phase_names_and_the_commands_follow_the_state)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ONE;
    start_to_settle(&c);
    CHECK_STR_EQ(snt_phase_name(&run), "settle");
    while (run.st != (uint8_t)SNT_OUT && snt_running(&run)) {
        sim_run(50u);
    }
    CHECK_STR_EQ(snt_phase_name(&run), "move one");
    uint16_t cmd[RCNODE_SRV_CH];
    snt_commands(&run, cmd);
    CHECK_EQ(cmd[0], 900u);        /* 80% of the half travel */
    CHECK_EQ(cmd[1], 500u);
    CHECK_EQ(cmd[2], RCNODE_CMD_NONE);
    CHECK_STR_EQ(snt_phase_name(NULL), "");
    CHECK_EQ(snt_step_mv(NULL), 0u);
    snt_commands(NULL, cmd);
    CHECK_EQ(cmd[0], RCNODE_CMD_NONE);
}

/* ------------------------------------------------------- the review's ends */

TEST_CASE(the_csv_header_of_nine_channels_goes_whole)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x01FFu;
    c.files = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const char *text = NULL;
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_OPEN);
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    const size_t n = strlen(text);
    CHECK(n + 1u <= SNT_LINE_MAX);
    CHECK(n >= 13u && strcmp(text + n - 13u, "s9 voltage (V") != 0);
    CHECK(n >= 14u && strcmp(text + n - 14u, "s9 voltage (V)") == 0);
    unsigned fields = 1u;
    for (size_t i = 0; i < n; ++i) {
        fields += text[i] == ';' ? 1u : 0u;
    }
    CHECK_EQ(fields, 8u + 4u * 9u);
    char buf[SNT_LINE_MAX];
    CHECK_EQ(snt_csv_header(&c, buf, sizeof(buf)), n);
}

TEST_CASE(a_window_stamped_before_the_phase_is_not_its_sample)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    /* SETTLE ends on a view without a window: IDLE begins at t0. */
    for (int i = 0; i < 40 && run.st == (uint8_t)SNT_SETTLE; ++i) {
        sim_quiet(10u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE_PH);
    const uint32_t t0 = run.t0;
    /* A window the radio stamped 1ms before IDLE, handed in after it. */
    g.now = t0 - 1u;
    sim_window();
    g.now = t0 + 20u;
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.n[0], 0u);
    CHECK_EQ(run.n[1], 0u);
    /* One stamped at t0 + 150ms is. */
    g.now = t0 + SNT_LAG_MS;
    sim_window();
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.n[0], 1u);
}

TEST_CASE(a_command_lost_on_the_way_goes_again_within_100ms)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_IDLE_PH; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE_PH);
    /* S1's first OUT is lost; the run hands it again. */
    g.drop_cmds = 1;
    for (int i = 0; i < 100 && run.st == (uint8_t)SNT_IDLE_PH; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_OUT);
    CHECK_EQ(g.drop_cmds, 0);
    CHECK(g.cmd[0] != RCNODE_CMD_MAX / 2u);     /* the OUT came again */
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.steps[0].c[0].moves, 4u);
    CHECK_EQ(run.steps[0].c[0].seen, 4u);
    CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_PASS);
    /* While the run drives the commands go at least every 100ms. */
    sim_init();
    start_to_settle(&c);
    const int before = g.ncmd;
    sim_run(500u);
    CHECK(g.ncmd - before >= 5);
}

TEST_CASE(a_step_cut_short_is_judged_on_its_sag)
{
    sim_init();
    g.drop_mv = 600u;   /* each port 0.60V under the rail */
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_run(200u);
    CHECK(snt_running(&run));
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.steps[0].sag_mv, 600u);
    CHECK(run.sag_fail);
    CHECK(run.run_fail);
    /* At 0.40V under it, the 0.50V limit holds. */
    sim_init();
    g.drop_mv = 400u;
    start_to_settle(&c);
    sim_run(200u);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.steps[0].sag_mv, 400u);
    CHECK(!run.sag_fail);
}

/**
 * @brief Whether the report of the run holds @p want as a whole line.
 * @param want The line.  @return true when it does.
 */
static bool report_has(const char *want)
{
    char line[SNT_LINE_MAX];
    for (unsigned i = 0u; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        if (strcmp(line, want) == 0) {
            return true;
        }
    }
    return false;
}

TEST_CASE(an_unwalked_brown_out_is_named_not_reached)
{
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ALL;
    c.brownout = true;
    c.bo_floor_mv = 3000u;
    c.bo_step_mv = 500u;
    /* Stopped in PREP: no brown-out voltage reached. */
    sim_init();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.bo_done, 0u);
    CHECK(report_has("Brown-out S1: not reached, the run ended before it"));
    CHECK(!report_has("Brown-out S1: moved at every voltage"));
    /* Stopped after 2 of 5 voltages: moved down to 4.50V, no lower. */
    sim_init();
    start_to_settle(&c);
    for (int i = 0; i < 2400 && snt_running(&run) && run.bo_done < 2u; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.bo_done, 2u);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.bo_low_mv, 4500u);
    CHECK(report_has("Brown-out S1: moved down to 4.50V, lower voltages not reached"));
    /* The whole walk: moved at every voltage. */
    sim_init();
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.bo_done, 5u);
    CHECK(report_has("Brown-out S1: moved at every voltage"));
}

TEST_CASE(a_negative_current_is_no_stall_as_on_the_node)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.stall_ma = 500u;
    start_to_settle(&c);
    g.stall_ma[0] = -600;          /* past the threshold, negative */
    sim_run(30u * 50u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.stall_row[0], 0u);
    CHECK((run.fails[0] & SNT_F_STALL) == 0u);
    /* +500mA is at it, as the node's signed mean is. */
    g.stall_ma[0] = 500;
    sim_run(50u);
    CHECK_EQ(run.stall_row[0], 1u);
    CHECK(run.fails[0] & SNT_F_STALL);
}

TEST_CASE(the_watchdog_watches_a_run_from_arm_until_idle)
{
    sim_init();
    CHECK(!snt_watched(NULL));
    CHECK(!snt_watched(&run));                 /* IDLE */
    snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(run.st, (uint8_t)SNT_PREP);
    CHECK(!snt_watched(&run));                 /* PREP switches nothing on */
    for (int i = 0; i < 100 && run.st == (uint8_t)SNT_PREP; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    CHECK(snt_watched(&run));
    for (int i = 0; i < 200 && run.st != (uint8_t)SNT_SETTLE; ++i) {
        sim_run(50u);
        CHECK(snt_watched(&run));
    }
    /* The end: watched until the node reads SAFE and the run is IDLE. */
    g.safe_owed = false;
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.st, (uint8_t)SNT_END);
    CHECK(snt_watched(&run));
    sim_run(100u);
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE);
    CHECK(!snt_watched(&run));
}

TEST_CASE(a_window_without_current_samples_starts_the_stall_row_again)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;              /* at the threshold */
    const unsigned need = run.stall_wins + SNT_STALL_EXTRA;
    /* need - 1 windows, one without S1's samples, need - 1 again: no
     * stop, as the node's count starts again on that window. */
    sim_run((need - 1u) * 50u);
    CHECK_EQ(run.stall_row[0], need - 1u);
    g.v.w.win.have_i &= (uint16_t)~0x0001u;
    sim_run(50u);
    CHECK_EQ(run.stall_row[0], 0u);
    g.v.w.win.have_i |= 0x0001u;
    sim_run((need - 1u) * 50u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.stall_row[0], need - 1u);
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STALL_P);
}

TEST_CASE(a_lost_packet_breaks_every_stall_row)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;              /* at the threshold */
    const unsigned need = run.stall_wins + SNT_STALL_EXTRA;
    /* Every other packet lost, 100ms apart (under the 150ms late gap):
     * the node saw the windows between, so no row builds up. */
    for (unsigned i = 0; i < 2u * need; ++i) {
        ++g.num;                       /* the radio lost one */
        g.now += 100u;
        sim_state();
        sim_window();
        snt_view(&run, &g.v, g.now);
        CHECK(run.stall_row[0] <= 1u);
    }
    CHECK(snt_running(&run));
    CHECK(run.lost > 0u);
}

TEST_CASE(a_window_stamped_before_power_writes_no_row)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.files = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const char *text = NULL;
    while (snt_peek(&run, &text) != SNT_OUT_NONE) {
        snt_pop(&run);
    }
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_ARM; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    /* The node ARMED: POWER begins on a view without a window. */
    g.card_ms = 1u;
    for (int i = 0; i < 40 && run.st == (uint8_t)SNT_ARM; ++i) {
        sim_quiet(10u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_POWER);
    const uint32_t origin = run.run_ms;
    /* A window the radio stamped 1ms before, handed in after. */
    g.now = origin - 1u;
    sim_window();
    g.now = origin + 10u;
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.rows_n, 0u);
    /* The next one is the first row, at 0.050s. */
    g.now = origin + 50u;
    sim_state();
    sim_window();
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    CHECK(strncmp(text, "0.050;", 6) == 0);
}

TEST_CASE(brown_out_back_starts_from_the_level_at_its_voltage)
{
    sim_init();
    g.hold_ma = 200;                   /* the characterization's holding level */
    g.dead_mv[0] = 5500u;              /* S1 browned out at 5.00V */
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    c.move = SNT_MOVE_ALL;
    c.steps_mv[0] = 6000u;
    c.brownout = true;
    c.bo_floor_mv = 4000u;
    c.bo_step_mv = 500u;
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.steps[0].c[0].hold_ma, 200);
    /* A constant idle current at 5.00V is no movement out or back. */
    CHECK_EQ(run.bo_mv[0], 5000u);
}

TEST_CASE(a_zero_volt_window_stays_the_lowest_reading)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    start_to_settle(&c);
    sim_run(100u);
    CHECK(run.steps[0].c[0].low_ok);
    CHECK_EQ(run.steps[0].c[0].low_mv, 4800u);
    /* A window of 0mV on S1 (its port collapsed), then 4.80V again. */
    g.drop_mv = 4800u;
    sim_run(50u);
    CHECK(run.steps[0].c[0].low_ok);
    CHECK_EQ(run.steps[0].c[0].low_mv, 0u);
    g.drop_mv = 0u;
    sim_run(100u);
    CHECK_EQ(run.steps[0].c[0].low_mv, 0u);   /* not replaced by 4.80V */
    /* The step's sag is the whole step: 4.80V, past the 0.50V limit. */
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.steps[0].sag_mv, 4800u);
    CHECK(run.sag_fail);
    char line[SNT_LINE_MAX];
    bool zero = false;
    for (unsigned i = 0u; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        zero = zero || (strncmp(line, "  S1:", 5) == 0 && strstr(line, "lowest 0.00V") != NULL);
    }
    CHECK(zero);
    /* A cell without a voltage reading reads "--". */
    sim_init();
    g.v.w.win.have_v = 0u;
    start_to_settle(&c);
    sim_run(100u);
    CHECK(!run.steps[0].c[0].low_ok);
    snt_abort(&run, SNT_END_USER, g.now);
    bool none = false;
    for (unsigned i = 0u; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        none = none || (strncmp(line, "  S1:", 5) == 0 && strstr(line, "lowest --") != NULL);
    }
    CHECK(none);
    CHECK_EQ(run.steps[0].sag_mv, 0u);
}

TEST_CASE(ports_outside_the_run_go_off_before_the_shared_rail_changes)
{
    sim_init();
    g.v.f.port_on = 0x0018u;           /* S4 and S5 on, SAFE */
    snt_cfg_t c = cfg_short();         /* S1 to S3 */
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(run.ports_off, 0x0018u);
    int off_at = -1, mv_at = -1;
    for (int i = 0; i < g.nreq; ++i) {
        const srvn_req_t *r = &g.req[i];
        if (off_at < 0 && r->kind == SRVN_REQ_PORT && r->on == 0u && r->a == 0x0018u) {
            off_at = i;
        }
        if (mv_at < 0 && r->kind == SRVN_REQ_SETMV) {
            mv_at = i;
        }
    }
    CHECK(off_at >= 0);
    CHECK(mv_at > off_at);
    CHECK_EQ(g.v.f.port_on & 0x0018u, 0u);
    /* PREP waits for the ports to read off: one switched on again holds it. */
    g.v.f.port_on |= 0x0008u;
    sim_run(200u);
    CHECK_EQ(run.st, (uint8_t)SNT_PREP);
    g.v.f.port_on &= (uint16_t)~0x0008u;
    sim_run(100u);
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK(report_has("Other ports switched off at START (shared rail): S4-S5"));
    /* None on: the line reads --, no port request. */
    sim_init();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(run.ports_off, 0u);
    CHECK_EQ(count(SRVN_REQ_PORT, 0), 0);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK(report_has("Other ports switched off at START (shared rail): --"));
}

TEST_CASE(a_window_from_before_the_steps_set_point_is_not_its_minimum)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    c.move = SNT_MOVE_ALL;
    c.n_steps = 2u;
    c.steps_mv[1] = 6000u;
    start_to_settle(&c);
    /* The frame task views 20ms after each window's stamp, as the panel's
     * publish lag does. */
    for (int i = 0; i < 2400 && snt_running(&run) && run.step == 0u; ++i) {
        g.now += 50u;
        sim_state();
        sim_window();
        snt_view(&run, &g.v, g.now + 20u);
    }
    CHECK_EQ(run.step, 1u);
    CHECK_EQ(run.st, (uint8_t)SNT_SET);
    const uint32_t step_ms = run.step_ms;
    CHECK_EQ(step_ms, g.now + 20u);
    /* SET ends on the next view: the rail reads 6.00V. */
    g.now += 30u;
    sim_state();
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.st, (uint8_t)SNT_SETTLE);
    /* A window at 4.80V stamped 10ms before step 2's set point, handed
     * in after it. */
    const uint16_t rail = g.v.f.rail_mv;
    g.v.f.rail_mv = 4800u;
    g.now = step_ms - 10u;
    sim_window();
    g.v.f.rail_mv = rail;
    g.now = step_ms + 40u;
    snt_view(&run, &g.v, g.now);
    CHECK(snt_running(&run));
    CHECK(!run.steps[1].c[0].low_ok);
    /* One stamped after it counts. */
    g.now = step_ms + 50u;
    sim_window();
    snt_view(&run, &g.v, g.now);
    CHECK(run.steps[1].c[0].low_ok);
    CHECK_EQ(run.steps[1].c[0].low_mv, 6000u);
}

int main(void)
{
    RUN(the_default_channels_have_a_switch_no_bec_and_no_throttle);
    RUN(start_is_refused_with_its_first_reason);
    RUN(prep_sets_bench_and_the_set_point_then_asks_arm);
    RUN(prep_not_read_back_in_3000ms_ends_with_nothing_on);
    RUN(the_card_closed_or_11000ms_ends_the_run_safe);
    RUN(the_rail_at_the_step_under_3000ms_runs_and_at_3000ms_is_an_error);
    RUN(the_rail_within_50mv_of_the_step_is_at_it_and_51mv_is_not);
    RUN(a_whole_run_passes_and_restores_the_sources);
    RUN(the_sources_wait_for_the_stop_to_end_and_go_with_the_link);
    RUN(sag_limit_050v_passes_049v_fails_050v_and_off_checks_none);
    RUN(an_unseen_move_is_not_measurable_and_idle_over_its_limit_fails);
    RUN(the_brown_out_walk_finds_where_each_servo_stops_moving);
    RUN(a_stall_on_one_channel_ends_the_whole_run);
    RUN(the_node_refusing_the_stall_rule_is_named_in_the_report);
    RUN(late_window_gaps_ride_once_in_10s_and_300ms_ends_the_run);
    RUN(a_view_with_no_window_for_300ms_ends_the_run);
    RUN(stop_link_trip_and_leaving_armed_end_the_run_with_every_off);
    RUN(the_files_go_open_header_rows_report_end_in_that_order);
    RUN(the_report_names_every_end_and_a_complete_run);
    RUN(the_csv_row_writes_empty_cells_without_samples);
    RUN(phase_names_and_the_commands_follow_the_state);
    RUN(the_csv_header_of_nine_channels_goes_whole);
    RUN(a_window_stamped_before_the_phase_is_not_its_sample);
    RUN(a_command_lost_on_the_way_goes_again_within_100ms);
    RUN(a_step_cut_short_is_judged_on_its_sag);
    RUN(an_unwalked_brown_out_is_named_not_reached);
    RUN(a_negative_current_is_no_stall_as_on_the_node);
    RUN(the_watchdog_watches_a_run_from_arm_until_idle);
    RUN(a_window_without_current_samples_starts_the_stall_row_again);
    RUN(a_lost_packet_breaks_every_stall_row);
    RUN(a_window_stamped_before_power_writes_no_row);
    RUN(brown_out_back_starts_from_the_level_at_its_voltage);
    RUN(a_zero_volt_window_stays_the_lowest_reading);
    RUN(ports_outside_the_run_go_off_before_the_shared_rail_changes);
    RUN(a_window_from_before_the_steps_set_point_is_not_its_minimum);
    return test_summary("srvn_test");
}
