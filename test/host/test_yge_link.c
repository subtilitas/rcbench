/**
 * @file
 * @brief The panel's half of the YGE_PROG pages, shared/bench/yge_link.c: what
 *         it sends to whom, and when.
 *
 * Under test: an IOmcu below 4.42 is sent nothing; the CLOSE at link-up after
 * a panel restart and only then, with its retries every 1000ms on WRITING and
 * NOT_BACK; a link that came back closes nothing; the key goes with ENTER and
 * WRITE only; a stop is the STOP operation, drops what has not gone, and cuts
 * a write; 9 failed reads of the page keep a request, the 10th ends it, and
 * over a hold that is an error and the STOP goes; a FAULT counted on its edge
 * and followed to every output off; a command unanswered goes again as it
 * was and the page takes it once.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <string.h>

#include "error_sites.h"
#include "link_pages_yge.h"
#include "yge_link_rig.h"

TEST_CASE(an_older_iomcu_is_sent_nothing)
{
    page_req_xfer_t x;
    page_req_outcome_t o;
    yge_link_readout_t r;
    uint16_t port = 0u;

    rig_up();
    yge_link_init(&g_l);
    CHECK(!page_req_next(&g_l.req, 0u, &x));
    CHECK_EQ(yge_link_open(&g_l, 0u, 1u), PAGE_REQ_START_DOWN);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_DOWN);
    yge_link_came_up(&g_l, LINK_MINOR_YGE - 1u);
    CHECK(!page_req_has_page(&g_l.req));
    CHECK(!page_req_next(&g_l.req, 0u, &x));
    CHECK_EQ(yge_link_open(&g_l, 0u, 1u), PAGE_REQ_START_NO_PAGE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_NO_PAGE);
    page_req_stop(&g_l.req);
    CHECK(!page_req_next(&g_l.req, 0u, &x));
    /* NULLs. */
    yge_link_init(NULL);
    yge_link_lost(NULL);
    yge_link_came_up(NULL, 42u);
    page_req_stop(NULL);
    page_req_stop_follow(NULL, 1u);
    page_req_abort(NULL);
    yge_link_done(NULL, 0, NULL);
    yge_link_readout(NULL, &r);
    CHECK(!page_req_has_page(NULL));
    CHECK(!page_req_next(NULL, 0u, &x));
    CHECK(!page_req_outcome(NULL, &o));
    CHECK(!page_req_not_back(NULL, &port));
    CHECK(!page_req_not_back(&g_l.req, NULL));
    CHECK_EQ(page_req_phase(NULL), PAGE_REQ_DOWN);
    CHECK_EQ(yge_link_open(NULL, 0u, 1u), PAGE_REQ_START_ARG);
    CHECK_EQ(yge_link_enter(&g_l, NULL, 1u), PAGE_REQ_START_ARG);
    CHECK_EQ(yge_link_write(&g_l, NULL, 1u, 0u, 0u, 1u), PAGE_REQ_START_ARG);
    CHECK(yge_link_image(NULL) == NULL);
    CHECK_EQ(page_req_faults(NULL), 0u);
    CHECK_EQ(yge_link_service(&g_l, 0u, NULL, NULL), 0u);
}

TEST_CASE(a_start_on_a_free_page_sends_no_command)
{
    yge_link_readout_t r;

    rig_up();
    link_up();
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    CHECK_EQ(g_commands, 0);
    CHECK_EQ(reg(LINK_YP_SEQ), 0u);
    yge_link_readout(&g_l, &r);
    CHECK(r.known);
    CHECK(!r.held);
    CHECK_EQ(r.port, 0xFFu);
    CHECK_EQ(r.gpio, 0xFFu);
    /* A free page is read every 500ms, a held one every 100ms. */
    int before = g_exchanges;

    link_run(1000u);
    CHECK_EQ(g_exchanges - before, 2);
    link_ready(0u);
    before = g_exchanges;
    link_run(1000u);
    CHECK_EQ(g_exchanges - before, 10);
    yge_link_readout(&g_l, &r);
    CHECK(r.held);
    CHECK(r.ours);
    CHECK_EQ(r.port, 0u);
    CHECK_EQ(r.gpio, 13u);
    CHECK_EQ(r.line, LINK_YGE_LINE_LISTEN);
    CHECK_EQ(r.state, LINK_YGE_READY);
}

/* The page held by another writer (the bench console) before the panel
 * started: the first read is followed by CLOSE, and nothing else is taken
 * until the page is free. */
TEST_CASE(close_at_link_up_after_a_panel_restart)
{
    page_req_outcome_t o;

    rig_up();
    ready_on(0u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    CHECK(g.v.asked_on);
    yge_link_init(&g_l);
    yge_link_came_up(&g_l, LINK_MINOR_YGE);
    link_counts_zero();
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_SYNC);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_READ, 1u), PAGE_REQ_START_BUSY);
    link_run(100u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), 1);
    CHECK_EQ(g_commands, 1);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    CHECK(!g.v.asked_on);
    CHECK(!g.listen);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    /* The CLOSE is the module's own: no outcome, and no error. */
    CHECK(!page_req_outcome(&g_l.req, &o));
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    /* Once only: a later hold is the caller's. */
    link_ready(0u);
    link_run(2000u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), 1);
}

TEST_CASE(a_link_that_came_back_closes_nothing)
{
    yge_link_readout_t r;

    rig_up();
    link_up();
    link_ready(0u);
    yge_link_lost(&g_l);
    yge_link_readout(&g_l, &r);
    CHECK(!r.known);
    CHECK(!r.held);
    yge_link_came_up(&g_l, LINK_MINOR_YGE);
    const int before = g_commands;

    link_run(2000u);
    CHECK_EQ(g_commands, before);
    yge_link_readout(&g_l, &r);
    CHECK(r.held);
    CHECK(!r.ours);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
}

/* A write runs on the page as the panel starts: CLOSE is refused with
 * WRITING, goes again 1000ms later and not before, and frees the page once
 * the write has ended. */
TEST_CASE(the_close_after_a_restart_waits_out_a_write)
{
    rig_up();
    ready_on(0u);
    read_now();
    sim.wlate_n = 100u;
    sim.wlate_us = 300u * MS;
    draft_of(21u, 13u);
    CHECK_EQ(write_table(g_draft), 0u);
    for (int i = 0; i < 5000 && !yge_port_writing(&g_p); ++i) {
        pass();
    }
    CHECK(yge_port_writing(&g_p));
    yge_link_init(&g_l);
    yge_link_came_up(&g_l, LINK_MINOR_YGE);
    link_counts_zero();
    link_run(10u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), 1);
    CHECK_EQ(refusal(), LINK_YGE_REF_WRITING);
    link_run(980u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), 1);
    link_run(30u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), 2);
    for (int i = 0; i < 60 && yge_port_state(&g_p) != LINK_YGE_FREE; ++i) {
        link_run(1000u);
    }
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
}

/* A port that does not take its pin back: an error once, the port handed
 * out once, CLOSE again every 1000ms until it does. */
TEST_CASE(not_back_is_an_error_and_close_goes_again)
{
    page_req_outcome_t o;
    uint16_t port = 0xEEu;

    rig_up();
    link_up();
    link_ready(2u);
    g.give_refused = true;
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLOSE, 3u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.result, LINK_YGE_RESULT_NOT_BACK);
    CHECK_EQ(o.state, LINK_YGE_NOT_BACK);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK(page_req_not_back(&g_l.req, &port));
    CHECK_EQ(port, 2u);
    CHECK(!page_req_not_back(&g_l.req, &port));
    const int before = commands_of(LINK_YGE_OP_CLOSE);

    link_run(990u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), before);
    link_run(20u);
    CHECK_EQ(commands_of(LINK_YGE_OP_CLOSE), before + 1);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    g.give_refused = false;
    link_run(1100u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
}

/* Only ENTER and WRITE carry the key, and only when asked. */
TEST_CASE(the_key_goes_with_enter_and_write_only)
{
    page_req_outcome_t o;
    const yge_link_image_t *im = yge_link_image(&g_l);
    uint16_t d[YGE_LINK_VALUES_MAX];

    rig_up();
    link_up();
    link_ready(0u);
    link_read(3u);
    CHECK(im->gen != 0u);
    memcpy(d, im->value, sizeof(d));
    d[21] = 13u;
    CHECK_EQ(yge_link_write(&g_l, d, im->entries, im->reads, im->read_crc, 4u),
             PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 60000u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.result, LINK_YGE_RESULT_DONE);
    CHECK_EQ(sim.table[21], 13u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_LEAVE, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLOSE, 6u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(g_commands, 6);
    for (int i = 0; i < g_commands; ++i) {
        const bool keyed = g_cmd_op[i] == LINK_YGE_OP_ENTER
                           || g_cmd_op[i] == LINK_YGE_OP_WRITE;

        CHECK_EQ(g_cmd_key[i], keyed ? LINK_YGE_KEY : 0u);
    }
    /* A draft of no length that fits is refused here. */
    CHECK_EQ(yge_link_write(&g_l, d, 0u, 0u, 0u, 7u), PAGE_REQ_START_ARG);
    CHECK_EQ(yge_link_write(&g_l, d, YGE_LINK_VALUES_MAX + 1u, 0u, 0u, 7u),
             PAGE_REQ_START_ARG);
}

/* An error drops an OPEN or an ENTER the page has not taken, and no other
 * operation; an ENTER under way runs on. */
TEST_CASE(an_error_drops_only_a_start_that_has_not_gone)
{
    page_req_outcome_t o;

    rig_up();
    link_up();
    CHECK_EQ(yge_link_open(&g_l, 0u, 7u), PAGE_REQ_START_OK);
    page_req_error(&g_l.req);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DROPPED);
    CHECK(o.error);
    link_run(20u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    /* One the page took runs on. */
    CHECK_EQ(yge_link_open(&g_l, 0u, 8u), PAGE_REQ_START_OK);
    for (unsigned i = 0u; i < 20u && g_l.req.taken == 0u; ++i) {
        page_req_xfer_t x;
        CHECK(page_req_next(&g_l.req, now_ms(), &x));
        uint16_t regs[LINK_MAX_REGS] = { 0 };
        const int r = link_xchg(NULL, &x, x.write ? NULL : regs);
        yge_link_done(&g_l, r, x.write ? NULL : regs);
    }
    CHECK(g_l.req.taken != 0u);
    CHECK(g_l.req.active != 0u);
    page_req_error(&g_l.req);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK(!o.error);
    CHECK(g_l.req.urgent == 0u);
    link_run(20u);
    CHECK_EQ(commands_of(LINK_YGE_OP_ABORT), 0);      /* none sent */
    link_up();
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLOSE, 9u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    link_ready(0u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_READ, 8u), PAGE_REQ_START_OK);
    page_req_error(&g_l.req);
    CHECK(!page_req_outcome(&g_l.req, &o));
    CHECK(link_wait(&o, 30000u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_READY);
    page_req_error(NULL);
}

/* A stop before the command went drops it; a stop in a write cuts it, the
 * line parked and the supply off. */
TEST_CASE(a_stop_drops_what_has_not_gone_and_cuts_a_write)
{
    page_req_outcome_t o;
    const yge_link_image_t *im = yge_link_image(&g_l);
    uint16_t d[YGE_LINK_VALUES_MAX];

    rig_up();
    link_up();
    link_ready(0u);
    link_read(3u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_READ, 4u), PAGE_REQ_START_OK);
    page_req_stop(&g_l.req);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DROPPED);
    CHECK_EQ(o.id, 4u);
    CHECK(!o.taken);
    link_run(50u);
    CHECK_EQ(commands_of(LINK_YGE_OP_READ), 1);
    CHECK_EQ(commands_of(LINK_YGE_OP_STOP), 1);
    CHECK(flag(LINK_YP_F_STOPPED));
    CHECK_ALL_OFF();
    /* CLEAR, ENTER again, read, and a write that a stop cuts. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLEAR, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(yge_link_enter(&g_l, &k_pw, 6u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 30000u));
    CHECK_EQ(o.state, LINK_YGE_READY);
    link_read(7u);
    sim.wlate_n = 100u;
    sim.wlate_us = 300u * MS;
    memcpy(d, im->value, sizeof(d));
    d[21] = 13u;
    CHECK_EQ(yge_link_write(&g_l, d, im->entries, im->reads, im->read_crc, 8u),
             PAGE_REQ_START_OK);
    for (int i = 0; i < 400 && !yge_port_writing(&g_p); ++i) {
        link_run(5u);
    }
    CHECK(yge_port_writing(&g_p));
    page_req_stop_follow(&g_l.req, 1u);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.result, LINK_YGE_RESULT_CUT);
    CHECK(flag(LINK_YP_F_CUT_WRITE));
    CHECK_ALL_OFF();
    /* The same count again is no new stop. */
    const int stops = commands_of(LINK_YGE_OP_STOP);

    page_req_stop_follow(&g_l.req, 1u);
    link_run(100u);
    CHECK_EQ(commands_of(LINK_YGE_OP_STOP), stops);
}

/* 9 failed reads of the page keep a request, the 10th ends it: over a hold
 * it is an error and the STOP goes; over a free page neither. */
TEST_CASE(ten_failed_reads_end_a_request)
{
    page_req_outcome_t o;

    rig_up();
    link_up();
    link_ready(0u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_READ, 3u), PAGE_REQ_START_OK);
    link_run(10u);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_RUNNING);
    /* One read every 5ms pass: 9 fail, the request stays. */
    g_drop_status = 9;
    link_run(45u);
    CHECK_EQ(g_drop_status, 0);
    CHECK(!page_req_outcome(&g_l.req, &o));
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_RUNNING);
    /* One answered read counts from 0 again; then the 10th in a row ends
     * it. */
    link_run(5u);
    g_drop_status = 10;
    link_run(45u);
    CHECK(!page_req_outcome(&g_l.req, &o));
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    link_run(5u);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(o.id, 3u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    link_run(50u);
    CHECK_EQ(commands_of(LINK_YGE_OP_STOP), 1);
    CHECK(flag(LINK_YP_F_STOPPED));
    CHECK_ALL_OFF();
    /* Over a free page: the request ends, no error, no STOP. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLOSE, 4u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    link_run(600u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLOSE, 5u), PAGE_REQ_START_OK);
    g_drop_status = 10;
    link_run(50u);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(o.id, 5u);
    link_run(100u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK_EQ(commands_of(LINK_YGE_OP_STOP), 1);
}

/* A FAULT counts once on its edge, not when it stands at the first read after
 * the link came up, and the panel's act on it switches every output off. */
TEST_CASE(a_fault_is_followed_to_all_outputs_off)
{
    page_req_outcome_t o;
    error_watch_t watch = { 0 };
    const error_bench_t armed = {
        .live = true, .supply_on = true, .port_holds = true,
        .supply_real = true, .supply_page = true, .far_minor = LINK_MINOR_YGE,
        .prog_supply = true,
    };

    rig_up();
    link_up();
    link_ready(0u);
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    error_act_t act = error_sites_follow(&watch, page_req_faults(&g_l.req), &armed);

    CHECK(!act.disarm);
    /* The supply goes off under the session: an error of the page. */
    g.dropped = true;
    g.v.on = false;
    g.v.off = true;
    link_run(200u);
    CHECK(flag(LINK_YP_F_FAULT));
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK_ALL_OFF();
    act = error_sites_follow(&watch, page_req_faults(&g_l.req), &armed);
    CHECK(act.disarm);
    CHECK(act.supply_off);
    CHECK(act.cut);
    CHECK(act.prog_off);
    /* Once: the next look acts on nothing. */
    act = error_sites_follow(&watch, page_req_faults(&g_l.req), &armed);
    CHECK(!act.disarm);
    link_run(1000u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    /* Standing at the first read after the link came up: not counted. */
    yge_link_lost(&g_l);
    yge_link_came_up(&g_l, LINK_MINOR_YGE);
    link_run(500u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK(!page_req_outcome(&g_l.req, &o) || o.kind == PAGE_REQ_OUT_NO_ANSWER);
}

/* A command with no answer goes again as it was, 3 times; the page takes it
 * once. */
TEST_CASE(a_command_unanswered_goes_again_as_it_was)
{
    page_req_outcome_t o;

    rig_up();
    link_up();
    CHECK_EQ(yge_link_open(&g_l, 0u, 1u), PAGE_REQ_START_OK);
    /* The two staged frames go; the command's first two tries are lost. */
    link_run(5u);
    g_drop = 2;
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(o.state, LINK_YGE_OPEN);
    CHECK_EQ(reg(LINK_YP_SEQ), 1u);
    /* 3 lost in a row: a read says whether it was taken. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_CLOSE, 2u), PAGE_REQ_START_OK);
    g_drop = 3;
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_OPEN);
    /* A staged frame lost 3 times ends the request. */
    CHECK_EQ(yge_link_enter(&g_l, &k_pw, 3u), PAGE_REQ_START_OK);
    g_drop = 3;
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_OPEN);
}

/* A request the page runs is left alone 1ms short of 90000ms after it was taken,
 * and cut by one ABORT at 90000ms. */
TEST_CASE(a_request_is_cut_at_the_run_limit_and_not_before)
{
    for (uint32_t late = 0u; late < 2u; ++late) {
        uint16_t regs[32] = { 0 };
        page_req_xfer_t x;

        rig_up();
        link_up();
        link_ready(0u);
        CHECK_EQ(page_req_plain(&g_l.req, LINK_YGE_OP_READ, 9u), PAGE_REQ_START_OK);
        for (int i = 0; i < 10 && g_l.req.taken == 0u; ++i) {
            link_run(5u);
        }
        CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_RUNNING);
        memcpy(regs, g_l.req.status, sizeof(g_l.req.status));
        const uint32_t at = g_l.req.taken_ms + 90000u - 1u + late;

        unsigned aborts = 0u;

        /* Every read then finds the page as last read, still running. */
        while (aborts < 2u && page_req_next(&g_l.req, at, &x)) {
            if (x.write) {
                CHECK_EQ(x.regs[0], LINK_YGE_OP_ABORT);
                ++aborts;
            }
            yge_link_done(&g_l, PAGE_REQ_ACK, x.write ? NULL : regs);
        }
        CHECK_EQ(aborts, late);
    }
}

/* A STOP asked over an ABORT that has not gone leaves the ABORT: one command goes,
 * the stronger one. */
TEST_CASE(a_stop_does_not_replace_an_abort_owed)
{
    page_req_xfer_t x;
    uint16_t regs[32];

    rig_up();
    link_up();
    link_ready(0u);
    page_req_abort(&g_l.req);
    page_req_stop(&g_l.req);
    /* A read of the page goes ahead of it. */
    CHECK(page_req_next(&g_l.req, g_l.req.now_ms, &x));
    CHECK(!x.write);
    yge_link_done(&g_l, link_xchg(NULL, &x, regs), regs);
    CHECK(page_req_next(&g_l.req, g_l.req.now_ms, &x));
    CHECK(x.write);
    CHECK_EQ(x.regs[0], LINK_YGE_OP_ABORT);
}

int main(void)
{
    RUN(a_request_is_cut_at_the_run_limit_and_not_before);
    RUN(a_stop_does_not_replace_an_abort_owed);
    RUN(an_older_iomcu_is_sent_nothing);
    RUN(a_start_on_a_free_page_sends_no_command);
    RUN(close_at_link_up_after_a_panel_restart);
    RUN(a_link_that_came_back_closes_nothing);
    RUN(the_close_after_a_restart_waits_out_a_write);
    RUN(not_back_is_an_error_and_close_goes_again);
    RUN(the_key_goes_with_enter_and_write_only);
    RUN(an_error_drops_only_a_start_that_has_not_gone);
    RUN(a_stop_drops_what_has_not_gone_and_cuts_a_write);
    RUN(ten_failed_reads_end_a_request);
    RUN(a_fault_is_followed_to_all_outputs_off);
    RUN(a_command_unanswered_goes_again_as_it_was);
    return test_summary("yge_link");
}
