/**
 * @file
 * @brief The panel's half of the ESC_WIRE pages: what it sends to whom, and
 *         when.
 *
 * Under test: an IOmcu below 4.34 is sent nothing; a CLOSE after a panel restart
 * and only then, with its retries and with NOT_BACK; a link that came back closes
 * nothing; a stop is the STOP operation and drops what has not gone; a command
 * unanswered goes again as it was and the page takes it once; errors counted on
 * their edge.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stddef.h>
#include <string.h>

#include "esc_link_rig.h"
#include "esc_prog.h"
#include "link_pages_esc.h"

/* An operation that stages registers goes by its own call alone: the plain one
 * refuses it, in any state, and asks nothing of the page. */
TEST_CASE(a_plain_request_refuses_an_operation_that_stages_registers)
{
    static const uint8_t k_staged[] = { LINK_ESC_OP_OPEN, LINK_ESC_OP_ENTER,
                                        LINK_ESC_OP_WRITE, LINK_ESC_OP_RESTORE };

    rig_up();
    link_up();
    for (size_t i = 0u; i < sizeof(k_staged); ++i) {
        CHECK_EQ(page_req_plain(&g_l.req, k_staged[i], 1u), PAGE_REQ_START_ARG);
        CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    }
    const prog_cmd_t open = { .kind = (uint8_t)PROG_CMD_OPEN, .id = 1u };

    CHECK_EQ(prog_cmd_send(&open, &g_l.req, LINK_ESC_OP_LEAVE), PAGE_REQ_START_ARG);
}

TEST_CASE(an_older_iomcu_is_sent_nothing)
{
    page_req_xfer_t x;
    page_req_outcome_t o;
    esc_link_readout_t r;

    up_am_rig();
    esc_link_init(&g_l);
    CHECK(!page_req_next(&g_l.req, 0u, &x));
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_DOWN);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_DOWN);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE - 1u);
    CHECK(!page_req_has_page(&g_l.req));
    CHECK(!page_req_next(&g_l.req, 0u, &x));
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_NO_PAGE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_NO_PAGE);
    /* NULLs. */
    esc_link_init(NULL);
    esc_link_lost(NULL);
    esc_link_came_up(NULL, 34u);
    page_req_stop(NULL);
    page_req_abort(NULL);
    esc_link_done(NULL, 0, NULL);
    esc_link_readout(NULL, &r);
    CHECK(!page_req_has_page(NULL));
    CHECK(!page_req_next(NULL, 0u, &x));
    CHECK(!page_req_outcome(NULL, &o));
    CHECK_EQ(page_req_phase(NULL), PAGE_REQ_DOWN);
    CHECK_EQ(esc_link_open(NULL, 2u, 1u), PAGE_REQ_START_ARG);
    CHECK_EQ(esc_link_enter(&g_l, NULL, 1u), PAGE_REQ_START_ARG);
    CHECK_EQ(esc_link_write(&g_l, NULL, 1u, 0u, 0u, 1u), PAGE_REQ_START_ARG);
    CHECK_EQ(esc_link_restore(&g_l, esc.am, 1u, NULL, 0u, 0u, 1u),
             PAGE_REQ_START_ARG);
    CHECK(esc_link_image(NULL) == NULL);
    CHECK_EQ(page_req_faults(NULL), 0u);
    CHECK_EQ(esc_link_service(&g_l, 0u, NULL, NULL), 0u);
}

TEST_CASE(a_start_on_a_free_page_sends_no_command)
{
    up_am_rig();
    link_up();
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    CHECK_EQ(g_commands, 0);
    CHECK_EQ(reg(LINK_EW_SEQ), 0u);
    /* A free page is read every 500ms, a held one every 100ms. */
    const int before = g_exchanges;

    link_run(1000u);
    CHECK_EQ(g_exchanges - before, 2);
    link_ready(2u);
    const int held = g_exchanges;

    link_run(1000u);
    CHECK_EQ(g_exchanges - held, 10);
}

/*
 * Nothing of a session stands after the link: not known, not held, on the
 * readout the ports' hold reads, until a read says what the page holds.
 */
TEST_CASE(a_hold_ends_with_the_link_and_a_free_page_read_is_no_hold)
{
    esc_link_readout_t r;

    up_am_rig();
    link_up();
    link_ready(2u);
    esc_link_readout(&g_l, &r);
    CHECK(esc_prog_port_taken(&r));
    esc_link_lost(&g_l);
    esc_link_readout(&g_l, &r);
    CHECK(!r.known);
    CHECK(!esc_prog_port_taken(&r));
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    esc_link_readout(&g_l, &r);
    CHECK(!esc_prog_port_taken(&r));
    /* An IOmcu that started again: a free page. */
    up_am_rig();
    link_up();
    esc_link_readout(&g_l, &r);
    CHECK(r.known);
    CHECK(!esc_prog_port_taken(&r));
}

TEST_CASE(a_restart_closes_what_the_first_read_finds)
{
    page_req_outcome_t o;
    esc_link_readout_t r;

    up_am_rig();
    open_target(2u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
    CHECK_EQ(g.gives, 0);
    /* The panel started: a request waits for the CLOSE. */
    esc_link_init(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_SYNC);
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_BUSY);
    link_run(20u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK_EQ(g.gives, 1);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_CLOSE);
    /* Its own: no outcome for a model that asked nothing. */
    CHECK(!page_req_outcome(&g_l.req, &o));
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    esc_link_readout(&g_l, &r);
    CHECK(!r.held);
    /* Once. */
    const int cmds = g_commands;

    link_run(500u);
    CHECK_EQ(g_commands, cmds);
}

TEST_CASE(a_restart_with_a_pin_that_does_not_come_back)
{
    uint16_t target = 0u;

    up_am_rig();
    open_target(2u);
    g.give_refused = true;
    esc_link_init(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    g_commands = 0;
    link_run(20u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_NOT_BACK);
    CHECK(page_req_not_back(&g_l.req, &target));
    CHECK_EQ(target, 2u);
    CHECK(!page_req_not_back(&g_l.req, &target));
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK_EQ(g_commands, 1);
    /* Again, 1000ms on. */
    link_run(900u);
    CHECK_EQ(g_commands, 1);
    link_run(200u);
    CHECK_EQ(g_commands, 2);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_SYNC);
    /* And the output takes it. */
    g.give_refused = false;
    link_run(1100u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    /* NOT_BACK named once per arrival, and its count stands. */
    CHECK(!page_req_not_back(&g_l.req, &target));
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK(!page_req_not_back(NULL, &target));
    CHECK(!page_req_not_back(&g_l.req, NULL));
}

TEST_CASE(a_port_that_does_not_come_back_names_the_port)
{
    uint16_t target = 0u;

    up_am_rig();
    open_target(LINK_EW_TARGET_PORT);
    g.give_refused = true;
    esc_link_init(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    link_run(20u);
    CHECK(page_req_not_back(&g_l.req, &target));
    CHECK_EQ(target, LINK_EW_TARGET_PORT);
}

TEST_CASE(a_link_that_came_back_closes_nothing)
{
    esc_link_readout_t r;

    up_am_rig();
    link_up();
    link_ready(2u);
    esc_link_readout(&g_l, &r);
    CHECK(r.ours);
    esc_link_lost(&g_l);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_DOWN);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    const int cmds = g_commands;

    link_run(100u);
    CHECK_EQ(g_commands, cmds);
    CHECK_EQ(g.gives, 0);
    esc_link_readout(&g_l, &r);
    CHECK(r.held);
    CHECK(!r.ours);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
}

TEST_CASE(a_stop_is_the_stop_operation)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    link_ready(2u);
    const unsigned seq = reg(LINK_EW_SEQ);

    page_req_stop(&g_l.req);
    link_run(5u);
    CHECK_EQ(reg(LINK_EW_SEQ), seq + 1u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
    CHECK(flag(LINK_EW_F_STOPPED));
    /* No fault, and no outcome: no request ran. */
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    CHECK(!page_req_outcome(&g_l.req, &o));
    /* On a free page nothing goes. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLOSE, 9u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 100u));
    const int cmds = g_commands;

    page_req_stop(&g_l.req);
    link_run(600u);
    CHECK_EQ(g_commands, cmds);
    /* ABORT stands over a STOP owed. */
    link_ready(2u);
    page_req_stop(&g_l.req);
    page_req_abort(&g_l.req);
    link_run(5u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_ABORT);
}

/* An error drops an OPEN or an ENTER the page has not taken, and no other
 * operation; an ENTER under way runs on. */
TEST_CASE(an_error_drops_only_a_start_that_has_not_gone)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 7u), PAGE_REQ_START_OK);
    page_req_error(&g_l.req);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DROPPED);
    CHECK(o.error);
    link_run(20u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    /* One the page took runs on. */
    CHECK_EQ(esc_link_open(&g_l, 2u, 8u), PAGE_REQ_START_OK);
    for (unsigned i = 0u; i < 20u && g_l.req.taken == 0u; ++i) {
        page_req_xfer_t x;
        CHECK(page_req_next(&g_l.req, esc.now / 1000u, &x));
        uint16_t regs[LINK_MAX_REGS] = { 0 };
        const int r = link_xchg(NULL, &x, x.write ? NULL : regs);
        esc_link_done(&g_l, r, x.write ? NULL : regs);
    }
    CHECK(g_l.req.taken != 0u);
    CHECK(g_l.req.active != 0u);
    page_req_error(&g_l.req);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK(!o.error);
    CHECK(g_l.req.urgent == 0u);
    link_run(20u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_OPEN);     /* no ABORT */
    link_up();
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLOSE, 9u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 8u), PAGE_REQ_START_OK);
    page_req_error(&g_l.req);
    CHECK(!page_req_outcome(&g_l.req, &o));
    CHECK(link_wait(&o, 30000u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_READY);
    page_req_error(NULL);
}

TEST_CASE(a_stop_drops_a_request_that_has_not_gone)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 7u), PAGE_REQ_START_OK);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_SENDING);
    page_req_stop(&g_l.req);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DROPPED);
    CHECK_EQ(o.id, 7u);
    CHECK(!o.taken);
    link_run(20u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK_EQ(reg(LINK_EW_SEQ), 0u);
}

/* A page that refuses STOP each time is asked PAGE_REQ_URGENT_TRIES times, with a
 * read of the page between two, and no more. */
TEST_CASE(a_stop_refused_each_time_is_given_up)
{
    page_req_xfer_t x;
    uint16_t regs[32];
    unsigned stops = 0u;
    bool read_since = true;

    up_am_rig();
    link_up();
    link_ready(2u);
    page_req_stop(&g_l.req);
    for (uint32_t i = 0u; i < 100u; ++i) {
        if (!page_req_next(&g_l.req, esc.now / 1000u + i * 10u, &x)) {
            continue;
        }
        if (x.write) {
            CHECK_EQ(x.regs[0], LINK_ESC_OP_STOP);
            CHECK(read_since);
            ++stops;
            read_since = false;
            esc_link_done(&g_l, (int)LINK_NACK_BAD_VALUE, NULL);
        } else {
            const int r = link_xchg(NULL, &x, regs);

            read_since = true;
            esc_link_done(&g_l, r, regs);
        }
    }
    CHECK_EQ(stops, PAGE_REQ_URGENT_TRIES);
}

TEST_CASE(a_stop_after_another_writers_seq_goes_again)
{
    up_am_rig();
    link_up();
    link_ready(2u);
    page_req_stop(&g_l.req);
    /* The console takes a SEQ between the panel's read and its command. */
    (void)cmd(LINK_ESC_OP_READ);
    run_while(LINK_ESC_RUN, 20000u);
    link_run(10u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK(flag(LINK_EW_F_STOPPED));
}

TEST_CASE(an_answer_lost_is_a_command_taken_once)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    /* The answer lost, twice: the same frame, and the page's SEQ moves once. */
    g_drop_cmd = 2;
    CHECK_EQ(esc_link_open(&g_l, 2u, 3u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK(o.taken);
    CHECK_EQ(reg(LINK_EW_SEQ), 1u);
    CHECK_EQ(g_commands, 3);
    /* All 3 answers lost: a read says it was taken. */
    g_drop_cmd = 3;
    g_commands = 0;
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLOSE, 4u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DONE);
    CHECK_EQ(g_commands, 3);
    CHECK_EQ(reg(LINK_EW_SEQ), 2u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
}

TEST_CASE(no_answer_at_all_is_said_as_that)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    /* In a staged frame. */
    g_drop = 3;
    CHECK_EQ(esc_link_open(&g_l, 2u, 3u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK(!o.taken);
    /* In the command: 3 unanswered, and a read shows the page has not moved. */
    g_drop = 0;
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLEAR, 4u), PAGE_REQ_START_OK);
    g_drop = 3;
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK(!o.taken);
    CHECK_EQ(reg(LINK_EW_SEQ), 0u);
    /* The link gone with a request on its way. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    esc_link_lost(&g_l);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(o.id, 5u);
}

TEST_CASE(a_frame_refused_is_said_with_its_reason)
{
    page_req_outcome_t o;
    page_req_xfer_t x;

    up_am_rig();
    link_up();
    /* The page answers BAD_VALUE: another writer's SEQ. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLEAR, 4u), PAGE_REQ_START_OK);
    CHECK(page_req_next(&g_l.req, 1000u, &x));
    CHECK_EQ(x.off, 0u);
    esc_link_done(&g_l, LINK_NACK_BAD_VALUE, NULL);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NACK);
    CHECK_EQ(o.nack, LINK_NACK_BAD_VALUE);
    /* In a staged frame. */
    link_run(5u);
    CHECK_EQ(esc_link_open(&g_l, 2u, 6u), PAGE_REQ_START_OK);
    CHECK(page_req_next(&g_l.req, 2000u, &x));
    CHECK_EQ(x.off, LINK_EW_W_TARGET);
    esc_link_done(&g_l, LINK_NACK_BUSY, NULL);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NACK);
    CHECK_EQ(o.nack, LINK_NACK_BUSY);
    CHECK(!page_req_outcome(&g_l.req, &o));
}

TEST_CASE(a_page_that_moved_under_a_request_is_said)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    link_run(5u);
    /* An IOmcu that started again: its SEQ is 0. */
    rig_up();
    CHECK(link_wait(&o, 100u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_RESTARTED);
    CHECK(o.taken);
}

TEST_CASE(a_refusal_is_said_as_the_page_says_it)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 100u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_REFUSED);
    CHECK_EQ(o.refusal, LINK_ESC_REF_NOT_OPEN);
    CHECK_EQ(o.id, 5u);
    CHECK(o.taken);
}

TEST_CASE(errors_count_on_their_edge)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    sim_script(&esc, F_DEAD, 0, 1, 0u);
    CHECK_EQ(esc_link_enter(&g_l, &k_pw, 2u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 30000u));
    CHECK_EQ(o.result, LINK_ESC_RESULT_SESSION);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    link_run(500u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    /* One that stands over a link that came back is no new error. */
    esc_link_lost(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    link_run(100u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    CHECK(flag(LINK_EW_F_FAULT));
    /* Cleared, and a new one counts. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLEAR, 3u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 100u));
    CHECK(!flag(LINK_EW_F_FAULT));
    sim_script(&esc, F_DEAD, 0, 1, 0u);
    CHECK_EQ(esc_link_enter(&g_l, &k_pw, 4u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 30000u));
    CHECK_EQ(page_req_faults(&g_l.req), 2u);
    /* One that stands at a panel's start: no new error, and the CLOSE frees it. */
    esc_link_init(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    link_run(20u);
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
}

/* A STOP while a command waits for its answer, the page free in the last read: not
 * dropped, and the command not sent again.  A read says whether it was taken. */
TEST_CASE(a_stop_with_a_command_unanswered)
{
    page_req_outcome_t o;
    page_req_xfer_t x;

    /* Not taken: nothing ran, and nothing goes. */
    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_OK);
    for (int i = 0; i < 8; ++i) {
        const uint32_t t = esc.now / 1000u;

        CHECK(page_req_next(&g_l.req, t, &x));
        if (x.off == 0u) {
            esc_link_done(&g_l, PAGE_REQ_NO_ANSWER, NULL);
            break;
        }
        esc_link_done(&g_l, link_xchg(NULL, &x, NULL), NULL);
    }
    const int cmds = g_commands;

    page_req_stop(&g_l.req);
    CHECK(link_wait(&o, 100u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DROPPED);
    CHECK_EQ(g_commands, cmds);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    /* Taken, the answer lost: the STOP goes to what it took. */
    g_drop_cmd = 1;
    CHECK_EQ(esc_link_open(&g_l, 2u, 2u), PAGE_REQ_START_OK);
    link_run(5u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_STOPPING);
    page_req_stop(&g_l.req);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK(o.taken);
    CHECK(esc_port_state(&g_p) != LINK_ESC_OPEN || flag(LINK_EW_F_STOPPED));
}

/* @p n reads of the page answered with @p result, 5ms apart. */
static void reads_fail(unsigned n, int result)
{
    page_req_xfer_t x;

    for (unsigned i = 0u; i < n; ++i) {
        esc.now += 5000u;
        CHECK(page_req_next(&g_l.req, esc.now / 1000u, &x));
        CHECK(!x.write);
        esc_link_done(&g_l, result, NULL);
    }
}

/* Reads of the page that fail, other pages answering, a session held: an error, and
 * the STOP.  It does not run on to READY with the supply on. */
TEST_CASE(failed_reads_over_a_hold_are_an_error_and_a_stop)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    link_run(5u);
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    reads_fail(PAGE_REQ_STATUS_FAILS - 1u, LINK_NACK_BUSY);
    CHECK(!page_req_outcome(&g_l.req, &o));
    reads_fail(1u, LINK_NACK_BUSY);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(o.nack, 0u);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    /* A second request waits for the STOP. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 6u), PAGE_REQ_START_BUSY);
    link_run(10u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK(flag(LINK_EW_F_STOPPED));
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
    CHECK(!g.v.asked_on);
}

/* A write gets no exception, and the page takes the STOP at its read-back. */
TEST_CASE(failed_reads_over_a_write_are_an_error_and_a_stop)
{
    page_req_outcome_t o;
    static uint8_t pg[ESC_LINK_PAGE_MAX];
    const esc_link_image_t *im = esc_link_image(&g_l);

    up_am_rig();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 20000u));
    link_run(100u);
    memcpy(pg, im->page, im->len);
    pg[0x18] = 48u;
    const int cmds = g_commands;

    CHECK_EQ(esc_link_write(&g_l, pg, im->len, im->reads, im->read_crc, 6u),
             PAGE_REQ_START_OK);
    for (int i = 0; i < 400 && g_commands == cmds; ++i) {
        (void)esc_link_service(&g_l, esc.now / 1000u, link_xchg, NULL);
    }
    CHECK_EQ(g_commands, cmds + 1);
    link_run(5u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_RUN);
    g_drop = 1000000;
    bool got = false;

    for (int ms = 0; ms < 5000 && !got; ms += 5) {
        link_run(5u);
        got = page_req_outcome(&g_l.req, &o);
    }
    CHECK(got);
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    CHECK_EQ(o.op, LINK_ESC_OP_WRITE);
    CHECK_EQ(page_req_faults(&g_l.req), 1u);
    g_drop = 0;
    link_run(10000u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK(flag(LINK_EW_F_STOPPED));
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
}

/* With no hold in the last read: the request ends, and no error is said. */
TEST_CASE(failed_reads_on_a_free_page_end_the_request)
{
    page_req_outcome_t o;
    page_req_xfer_t x;

    up_am_rig();
    link_up();
    /* A CLEAR on a free page, its answer in: the reads fail. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLEAR, 4u), PAGE_REQ_START_OK);
    CHECK(page_req_next(&g_l.req, esc.now / 1000u, &x));
    esc_link_done(&g_l, PAGE_REQ_ACK, NULL);
    reads_fail(PAGE_REQ_STATUS_FAILS, LINK_NACK_BUSY);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NACK);
    CHECK_EQ(o.nack, LINK_NACK_BUSY);
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    link_run(500u);
    /* One read short of the limit, then a good one: the page answers the request. */
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLEAR, 5u), PAGE_REQ_START_OK);
    CHECK(page_req_next(&g_l.req, esc.now / 1000u, &x));
    esc_link_done(&g_l, link_xchg(NULL, &x, NULL), NULL);
    reads_fail(PAGE_REQ_STATUS_FAILS - 1u, PAGE_REQ_NO_ANSWER);
    CHECK(!page_req_outcome(&g_l.req, &o));
    link_run(100u);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_REFUSED);
    CHECK_EQ(g_l.req.status_fails, 0u);
}

/* OPEN taken with its answer lost, then reads that fail, and a stop: FREE in the old
 * read does not decide it.  The page's stop latch stands. */
TEST_CASE(a_stop_is_decided_by_a_read_since_the_ask)
{
    page_req_outcome_t o;
    page_req_xfer_t x;

    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_OK);
    g_drop_cmd = 3;
    for (int i = 0; i < 40 && g_drop_cmd > 0; ++i) {
        (void)esc_link_service(&g_l, esc.now / 1000u, link_xchg, NULL);
    }
    CHECK_EQ(g_drop_cmd, 0);
    CHECK(page_req_next(&g_l.req, esc.now / 1000u, &x));
    CHECK(!x.write);
    esc_link_done(&g_l, PAGE_REQ_NO_ANSWER, NULL);
    reads_fail(PAGE_REQ_STATUS_FAILS - 1u, PAGE_REQ_NO_ANSWER);
    CHECK(page_req_outcome(&g_l.req, &o));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_NO_ANSWER);
    /* The last read said FREE: no error; the page runs its OPEN. */
    CHECK_EQ(page_req_faults(&g_l.req), 0u);
    run_ms(200u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_OPEN);
    /* The stop, with reads still failing: asked, kept. */
    page_req_stop(&g_l.req);
    reads_fail(4u, PAGE_REQ_NO_ANSWER);
    CHECK_EQ(g_l.req.urgent, LINK_ESC_OP_STOP);
    CHECK(!flag(LINK_EW_F_STOPPED));
    /* The first read answered decides. */
    link_run(10u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK(flag(LINK_EW_F_STOPPED));
    CHECK_EQ(g_l.req.urgent, 0u);
    /* On a page that is free indeed it goes unsent. */
    up_am_rig();
    link_up();
    const int cmds = g_commands;

    page_req_stop(&g_l.req);
    reads_fail(2u, PAGE_REQ_NO_ANSWER);
    CHECK_EQ(g_l.req.urgent, LINK_ESC_OP_STOP);
    link_run(5u);
    CHECK_EQ(g_l.req.urgent, 0u);
    CHECK_EQ(g_commands, cmds);
}

/* A stop in a gap of the link, under the IOmcu's 200ms: it reaches the page after. */
TEST_CASE(a_stop_in_a_gap_of_the_link_reaches_the_page)
{
    up_am_rig();
    link_up();
    link_ready(2u);
    page_req_stop_follow(&g_l.req, 0u);
    run_ms(1u);
    CHECK_EQ(g_l.req.urgent, 0u);
    esc_link_lost(&g_l);
    page_req_stop_follow(&g_l.req, 1u);
    CHECK_EQ(g_l.req.urgent, 0u);
    CHECK_EQ(g_l.req.stops_seen, 0u);
    run_ms(100u);
    CHECK(!flag(LINK_EW_F_STOPPED));
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    page_req_stop_follow(&g_l.req, 1u);
    CHECK_EQ(g_l.req.stops_seen, 1u);
    link_run(10u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    CHECK(flag(LINK_EW_F_STOPPED));
    /* Once. */
    const int cmds = g_commands;

    page_req_stop_follow(&g_l.req, 1u);
    link_run(200u);
    CHECK_EQ(g_commands, cmds);
    /* One owed as the link went stays: the first read after decides. */
    up_am_rig();
    link_up();
    link_ready(2u);
    page_req_stop(&g_l.req);
    esc_link_lost(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE);
    link_run(10u);
    CHECK_EQ(reg(LINK_EW_OP), LINK_ESC_OP_STOP);
    /* To an IOmcu with no page it does not stand. */
    page_req_stop(&g_l.req);
    esc_link_lost(&g_l);
    esc_link_came_up(&g_l, LINK_MINOR_ESC_WIRE - 1u);
    CHECK_EQ(g_l.req.urgent, 0u);
    page_req_stop_follow(NULL, 1u);
}

/* The copy holds the page's blocks and no block from the draft on: the page's last
 * block lands at its own bytes.  The limit of 4 blocks holds against any length the
 * page reports. */
TEST_CASE(the_copy_takes_the_page_blocks_and_stops_before_the_draft)
{
    page_req_outcome_t o;

    up_am_rig();
    link_up();
    link_ready(2u);
    g_blocks = 0u;
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 20000u));
    link_run(200u);
    const esc_link_image_t *im = esc_link_image(&g_l);

    CHECK(im->gen != 0u);
    CHECK_EQ(im->len, EW_MAP_LEN_AM);
    CHECK_EQ(memcmp(im->page, esc.am, EW_MAP_LEN_AM), 0);
    CHECK((g_blocks & (1ul << LINK_ED_DRAFT)) == 0u);
    /* The name went to the name, not over the page's last bytes. */
    CHECK_STR_EQ(im->name, "BOARD_F421");

    /* A length no page has. */
    up_am_rig();
    link_up();
    link_ready(2u);
    g_len_over = (uint16_t)(5u * LINK_ED_BLOCK_BYTES);
    g_blocks = 0u;
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 6u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 20000u));
    link_run(200u);
    CHECK((g_blocks & (1ul << LINK_ED_DRAFT)) == 0u);
    CHECK((g_blocks & (1ul << (LINK_ED_READ + 3u))) != 0u);
}

/* One exchange of the link by hand: asked, made on the rig unless @p lose, and
 * its answer given.  Returns the exchange. */
static page_req_xfer_t one_exchange(bool lose)
{
    page_req_xfer_t x;

    memset(&x, 0, sizeof(x));
    run_ms(5u);
    if (page_req_next(&g_l.req, esc.now / 1000u, &x)) {
        static uint16_t regs[LINK_MAX_REGS];
        const int r = lose ? PAGE_REQ_NO_ANSWER : link_xchg(NULL, &x, regs);

        esc_link_done(&g_l, r, (!x.write && r == PAGE_REQ_ACK) ? regs : NULL);
    }
    return x;
}

/* A fetch keeps the block count of the LEN it started with.  A read in the middle
 * of it that shows a shorter page starts the copy again: the block on its way is
 * not placed by the new length, behind MUSIC and past the module, and no copy is
 * made up of two pages. */
TEST_CASE(a_fetch_keeps_its_length_when_the_page_reports_another)
{
    static uint8_t past[sizeof(g_box.past)];
    page_req_outcome_t o;
    const esc_link_image_t *im = esc_link_image(&g_l);

    up_am_rig();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 20000u));
    /* 3 page blocks, NAME, 2 INFO and 2 of MUSIC are in; the third is chosen. */
    for (int i = 0; i < 400 && !(g_l.req.fetching && g_l.req.fetch_at == 8u
                                 && g_l.req.block_set); ++i) {
        (void)one_exchange(false);
    }
    CHECK(g_l.req.fetching);
    CHECK_EQ(g_l.req.fetch_at, 8u);
    memset(g_box.past, 0xA5, sizeof(g_box.past));
    memcpy(past, g_box.past, sizeof(past));
    g_len_over = 10u;
    g_blocks = 0u;
    page_req_stop(&g_l.req);
    for (int i = 0; i < 6; ++i) {
        (void)one_exchange(false);
        CHECK_EQ(memcmp(past, g_box.past, sizeof(past)), 0);
    }
    link_run(500u);
    CHECK_EQ(g_blocks >> LINK_ED_BACKUP, 0u);
    CHECK_EQ(im->gen, 0u);
    CHECK(page_req_phase(&g_l.req) != PAGE_REQ_FETCHING);
}

/* A copy is named by its READS, its CRC and its LEN: with another LEN under the
 * same two it is fetched again, and given up as one of its own. */
TEST_CASE(a_copy_with_another_length_is_another_copy)
{
    page_req_outcome_t o;
    const esc_link_image_t *im = esc_link_image(&g_l);

    up_am_rig();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 20000u));
    link_run(300u);
    const uint32_t gen = im->gen;

    CHECK(gen != 0u);
    CHECK_EQ(im->len, EW_MAP_LEN_AM);
    /* The same copy is not fetched again. */
    g_blocks = 0u;
    link_run(500u);
    CHECK_EQ(g_blocks, 0u);
    /* Another LEN: its bytes do not have the CRC, so it is given up. */
    g_len_over = 64u;
    link_run(500u);
    CHECK_EQ(g_blocks & 0xFu, 1u);
    CHECK_EQ(im->gen, gen);
    g_blocks = 0u;
    link_run(500u);
    CHECK_EQ(g_blocks, 0u);
    /* The true LEN again: that is the copy held. */
    g_len_over = 0u;
    link_run(500u);
    CHECK_EQ(memcmp(im->page, esc.am, EW_MAP_LEN_AM), 0);
}

/* A command frame lost, the read after the STOP lost as well: the STOP goes with
 * the command's SEQ and the page takes it.  The page took a SEQ once, so it never
 * saw the command, and the request ends as dropped, not as done. */
TEST_CASE(a_stop_taken_in_place_of_a_lost_command_drops_the_request)
{
    page_req_outcome_t o;
    page_req_xfer_t x;

    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_OK);
    for (int i = 0; i < 8; ++i) {
        const uint32_t t = esc.now / 1000u;

        CHECK(page_req_next(&g_l.req, t, &x));
        if (x.off == 0u) {
            esc_link_done(&g_l, PAGE_REQ_NO_ANSWER, NULL);
            break;
        }
        esc_link_done(&g_l, link_xchg(NULL, &x, NULL), NULL);
    }
    const int cmds = g_commands;

    page_req_stop(&g_l.req);
    x = one_exchange(true);
    CHECK(!x.write);
    x = one_exchange(false);
    CHECK(x.write);
    CHECK_EQ(x.regs[LINK_EW_W_CMD], LINK_ESC_OP_STOP);
    CHECK_EQ(g_commands, cmds + 1);
    CHECK(link_wait(&o, 500u));
    CHECK_EQ(o.kind, PAGE_REQ_OUT_DROPPED);
    CHECK_EQ(o.op, LINK_ESC_OP_OPEN);
    CHECK(!o.taken);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
}

/* `ours` goes with a free page: a hold another writer takes after it is not this
 * panel's. */
TEST_CASE(a_free_read_ends_ours)
{
    esc_link_readout_t rd;

    up_am_rig();
    link_up();
    link_ready(2u);
    esc_link_readout(&g_l, &rd);
    CHECK(rd.ours);
    /* The console frees the pin, and takes it again. */
    (void)cmd(LINK_ESC_OP_CLOSE);
    link_run(500u);
    esc_link_readout(&g_l, &rd);
    CHECK(!rd.held);
    CHECK(!rd.ours);
    open_target(2u);
    link_run(100u);
    esc_link_readout(&g_l, &rd);
    CHECK(rd.held);
    CHECK(!rd.ours);
}

/* Why a page is not written reaches the readout. */
TEST_CASE(the_readout_says_why_a_page_is_not_written)
{
    esc_link_readout_t rd;
    page_req_outcome_t o;

    sim_init_am(&esc, 3u, 2u);
    esc.am[1] = 5u;     /* a revision above any written here */
    rig_up();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 5u), PAGE_REQ_START_OK);
    (void)link_wait(&o, 20000u);
    link_run(100u);
    esc_link_readout(&g_l, &rd);
    CHECK_EQ(rd.why, EW_WHY_NEW_REVISION);
    CHECK((rd.flags & LINK_EW_F_WRITABLE) == 0u);
}

/* NOT_BACK from any CLOSE, no restart: the text says CLOSE tries again. */
TEST_CASE(not_back_tries_again_without_a_restart)
{
    page_req_outcome_t o;
    uint16_t target = 0u;

    up_am_rig();
    link_up();
    CHECK_EQ(esc_link_open(&g_l, 2u, 1u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 500u));
    g.give_refused = true;
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLOSE, 2u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 100u));
    CHECK_EQ(o.result, LINK_ESC_RESULT_NOT_BACK);
    CHECK(page_req_not_back(&g_l.req, &target));
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_SYNC);
    const int cmds = g_commands;

    link_run(900u);
    CHECK_EQ(g_commands, cmds);
    link_run(200u);
    CHECK_EQ(g_commands, cmds + 1);
    g.give_refused = false;
    link_run(1100u);
    CHECK_EQ(esc_port_state(&g_p), LINK_ESC_FREE);
    CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_READY);
    CHECK(!page_req_outcome(&g_l.req, &o));
}

/* A copy is its session's: gone when the page has no read, so an ESC with equal
 * bytes brings its own name. */
TEST_CASE(the_read_copy_goes_with_its_session)
{
    page_req_outcome_t o;
    const esc_link_image_t *im = esc_link_image(&g_l);

    up_am_rig();
    link_up();
    link_ready(2u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 3u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 20000u));
    link_run(100u);
    CHECK(im->gen != 0u);
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_LEAVE, 4u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 5000u));
    CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_CLOSE, 5u), PAGE_REQ_START_OK);
    CHECK(link_wait(&o, 100u));
    link_run(600u);
    CHECK_EQ(im->gen, 0u);
}

/* A request the page runs is left alone 1ms short of 150000ms after it was taken,
 * and cut by one ABORT at 150000ms. */
TEST_CASE(a_request_is_cut_at_the_run_limit_and_not_before)
{
    for (uint32_t late = 0u; late < 2u; ++late) {
        uint16_t regs[32] = { 0 };
        page_req_xfer_t x;

        up_am_rig();
        link_up();
        link_ready(2u);
        CHECK_EQ(page_req_plain(&g_l.req, LINK_ESC_OP_READ, 9u), PAGE_REQ_START_OK);
        for (int i = 0; i < 10 && g_l.req.taken == 0u; ++i) {
            link_run(5u);
        }
        CHECK_EQ(page_req_phase(&g_l.req), PAGE_REQ_RUNNING);
        memcpy(regs, g_l.req.status, sizeof(g_l.req.status));
        const uint32_t at = g_l.req.taken_ms + 150000u - 1u + late;

        unsigned aborts = 0u;

        /* Every read then finds the page as last read, still running. */
        while (aborts < 2u && page_req_next(&g_l.req, at, &x)) {
            if (x.write) {
                CHECK_EQ(x.regs[0], LINK_ESC_OP_ABORT);
                ++aborts;
            }
            esc_link_done(&g_l, PAGE_REQ_ACK, x.write ? NULL : regs);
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

    up_am_rig();
    link_up();
    link_ready(2u);
    page_req_abort(&g_l.req);
    page_req_stop(&g_l.req);
    /* A read of the page goes ahead of it. */
    CHECK(page_req_next(&g_l.req, g_l.req.now_ms, &x));
    CHECK(!x.write);
    esc_link_done(&g_l, link_xchg(NULL, &x, regs), regs);
    CHECK(page_req_next(&g_l.req, g_l.req.now_ms, &x));
    CHECK(x.write);
    CHECK_EQ(x.regs[0], LINK_ESC_OP_ABORT);
}

int main(void)
{
    RUN(a_request_is_cut_at_the_run_limit_and_not_before);
    RUN(a_stop_does_not_replace_an_abort_owed);
    RUN(a_plain_request_refuses_an_operation_that_stages_registers);
    RUN(an_older_iomcu_is_sent_nothing);
    RUN(a_start_on_a_free_page_sends_no_command);
    RUN(a_hold_ends_with_the_link_and_a_free_page_read_is_no_hold);
    RUN(a_restart_closes_what_the_first_read_finds);
    RUN(a_restart_with_a_pin_that_does_not_come_back);
    RUN(a_port_that_does_not_come_back_names_the_port);
    RUN(a_link_that_came_back_closes_nothing);
    RUN(a_stop_is_the_stop_operation);
    RUN(an_error_drops_only_a_start_that_has_not_gone);
    RUN(a_stop_drops_a_request_that_has_not_gone);
    RUN(a_stop_refused_each_time_is_given_up);
    RUN(a_stop_after_another_writers_seq_goes_again);
    RUN(an_answer_lost_is_a_command_taken_once);
    RUN(no_answer_at_all_is_said_as_that);
    RUN(a_frame_refused_is_said_with_its_reason);
    RUN(a_page_that_moved_under_a_request_is_said);
    RUN(a_refusal_is_said_as_the_page_says_it);
    RUN(errors_count_on_their_edge);
    RUN(a_stop_with_a_command_unanswered);
    RUN(the_copy_takes_the_page_blocks_and_stops_before_the_draft);
    RUN(a_fetch_keeps_its_length_when_the_page_reports_another);
    RUN(a_copy_with_another_length_is_another_copy);
    RUN(a_stop_taken_in_place_of_a_lost_command_drops_the_request);
    RUN(a_free_read_ends_ours);
    RUN(the_readout_says_why_a_page_is_not_written);
    RUN(failed_reads_over_a_hold_are_an_error_and_a_stop);
    RUN(failed_reads_over_a_write_are_an_error_and_a_stop);
    RUN(failed_reads_on_a_free_page_end_the_request);
    RUN(a_stop_is_decided_by_a_read_since_the_ask);
    RUN(a_stop_in_a_gap_of_the_link_reaches_the_page);
    RUN(not_back_tries_again_without_a_restart);
    RUN(the_read_copy_goes_with_its_session);
    return test_summary("esc_link");
}
