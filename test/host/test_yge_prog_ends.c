/**
 * @file
 * @brief How a session of programming for YGE ESCs ends, as the model
 *         (shared/bench/yge_prog.c) says it: each way the link ends a request
 *         (refused, NACK, no answer, restarted, dropped), each result of the
 *         page (no line, a session error, BY HAND run out, the pin not back), a
 *         stop or an ARM between two steps of CONNECT, a command that never
 *         reaches the link's task, READ and CLOSE on their own and their
 *         refusals, the link's state in place of a good word, and NULL taken
 *         everywhere.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_yge.h"
#include "yge_prog_rig.h"

/* Every way the link ends a request has its own word, and ends the flow. */
TEST_CASE(each_way_a_request_ends_has_its_word)
{
    uint16_t detail = 0u;
    static yge_prog_cmd_t c;

    rig_up();
    model_up();
    /* REFUSED: the page takes OPEN, then refuses ENTER with no PD mini. */
    g.v.online = false;
    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_REFUSED);
    CHECK_EQ(detail, LINK_YGE_REF_NO_SUPPLY);
    CHECK_EQ(refusal(), LINK_YGE_REF_NO_SUPPLY);
    CHECK(!prog_slot_busy(&g_m.s));
    CHECK_EQ(commands_of(LINK_YGE_OP_READ), 0);
    CHECK(!g.v.asked_on);
    g.v.online = true;
    CHECK_EQ(yge_prog_enter_again(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    /* NACK: the command frame refused. */
    g_nack_cmd = 1;
    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    model_run(100u);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_NACK);
    CHECK_EQ(detail, LINK_NACK_BUSY);
    CHECK(!prog_slot_busy(&g_m.s));
    /* RESTARTED: another writer moves the SEQ under a running read. */
    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    model_run(20u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_RUN);
    (void)cmd(LINK_YGE_OP_READ);
    model_run(100u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_RESTARTED);
    CHECK(!prog_slot_busy(&g_m.s));
    model_run(30000u);
    /* NO_ANSWER: 10 failed reads over a hold; an error, and the STOP the
     * link sends for it, which does not replace the word. */
    const uint32_t faults = page_req_faults(&g_l.req);

    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    model_run(10u);
    g_drop_status = 10;
    model_run(100u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK_EQ(page_req_faults(&g_l.req), faults + 1u);
    model_run(100u);
    CHECK(flag(LINK_YP_F_STOPPED));
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK_ALL_OFF();
    CHECK(yge_prog_holds_port(&g_m));
    /* DROPPED: a stop before the OPEN went; the page stays free. */
    CHECK_EQ(yge_prog_leave(&g_m), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    const int opens = commands_of(LINK_YGE_OP_OPEN);

    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    CHECK(yge_prog_next_cmd(&g_m, &c));
    carry_out(&c);
    page_req_stop(&g_l.req);
    model_run(600u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_DROPPED);
    CHECK(!prog_slot_busy(&g_m.s));
    CHECK_EQ(commands_of(LINK_YGE_OP_OPEN), opens);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
}

/* Each result of the page that is not DONE has its own word. */
TEST_CASE(each_result_of_the_page_has_its_word)
{
    uint16_t detail = 0u;
    yge_prog_connect_t hand = k_conn;

    rig_up();
    model_up();
    /* NO_LINE: the line gets no resources, the pin goes back. */
    g.take_ok = false;
    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_LINE);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    CHECK_EQ(commands_of(LINK_YGE_OP_ENTER), 0);
    CHECK(!yge_prog_holds_port(&g_m));
    g.take_ok = true;
    /* SESSION: an ESC that never answers; the supply off. */
    sim.silent = true;
    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, &detail), PROG_MSG_SESSION);
    CHECK_EQ(detail, OY_SILENT);
    CHECK_EQ(commands_of(LINK_YGE_OP_READ), 0);
    CHECK_ALL_OFF();
    sim.silent = false;
    /* NOT_BACK: the port does not take the pin back at the CLOSE. */
    g.give_refused = true;
    CHECK_EQ(yge_prog_leave(&g_m), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NOT_BACK);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_NOT_BACK);
    CHECK(yge_prog_holds_port(&g_m));
    g.give_refused = false;
    model_run(1500u);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    /* TIMEOUT: BY HAND with no battery; the page's fault says it, with no
     * request running. */
    hand.power.power = LINK_YGE_BY_HAND;
    const int ons = g.ons;

    CHECK_EQ(yge_prog_connect(&g_m, &hand), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_HAND_WAIT);
    model_run(60000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_TIMEOUT);
    CHECK(flag(LINK_YP_F_FAULT));
    CHECK_EQ(g.ons, ons);
}

/* A stop or an ARM between OPEN and ENTER ends CONNECT: no ENTER goes. */
TEST_CASE(a_stop_or_an_arm_between_two_steps_ends_connect)
{
    for (int arm = 0; arm < 2; ++arm) {
        rig_up();
        model_up();
        CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
        model_run(5u);
        CHECK_EQ(commands_of(LINK_YGE_OP_OPEN), 1);
        g_stopped = arm == 0;
        g_armed = arm != 0;
        model_run(500u);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL),
                 arm != 0 ? PROG_MSG_ARMED : PROG_MSG_STOPPED);
        CHECK(!prog_slot_busy(&g_m.s));
        CHECK_EQ(commands_of(LINK_YGE_OP_ENTER), 0);
        CHECK_EQ(g.ons, 0);
        CHECK_EQ(yge_port_state(&g_p), LINK_YGE_OPEN);
        /* The pin goes back under the stop. */
        CHECK_EQ(yge_prog_leave(&g_m), PROG_MSG_NONE);
        model_run(500u);
        CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    }
}

/* A command the link's task never took: still waited for at 1999ms, given
 * up at 2000ms with its pass taken back, so it is never carried out. */
TEST_CASE(a_command_that_never_reaches_the_link_is_taken_back)
{
    static yge_prog_cmd_t c;
    yge_prog_feed_t f;

    rig_up();
    model_up();
    connected();
    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    CHECK(yge_prog_next_cmd(&g_m, &c));
    f = g_f;
    f.now_ms = g_m.s.wait_ms + PROG_CMD_WAIT_MS - 1u;
    yge_prog_feed(&g_m, &f);
    CHECK(prog_slot_busy(&g_m.s));
    f.now_ms = g_m.s.wait_ms + PROG_CMD_WAIT_MS;
    yge_prog_feed(&g_m, &f);
    CHECK(!prog_slot_busy(&g_m.s));
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK(!prog_gate_claim(&g_gate, c.h.id));
    const int before = g_commands;

    carry_out(&c);
    model_run(100u);
    CHECK_EQ(g_commands, before);
}

/* READ and CLOSE on their own; LEAVE and CLOSE wait for a flow. */
TEST_CASE(read_and_close_on_their_own)
{
    rig_up();
    model_up();
    connected();
    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    CHECK_EQ(yge_prog_leave(&g_m), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_close(&g_m), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_enter_again(&g_m, &k_conn), PROG_MSG_BUSY);
    model_run(30000u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    CHECK_EQ(commands_of(LINK_YGE_OP_READ), 2);
    /* ENTER again only from OPEN. */
    CHECK_EQ(yge_prog_enter_again(&g_m, &k_conn), PROG_MSG_NOT_READY);
    CHECK_EQ(yge_prog_close(&g_m), PROG_MSG_NONE);
    model_run(500u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_LEFT);
    CHECK_EQ(yge_port_state(&g_p), LINK_YGE_FREE);
    CHECK_EQ(commands_of(LINK_YGE_OP_LEAVE), 0);
    CHECK(!g.v.asked_on);
    CHECK(yge_prog_idle(&g_m));
}

/* A write on an ESC that answered and was not read: nothing goes. */
TEST_CASE(a_write_before_any_read_sends_nothing)
{
    rig_up();
    model_up();
    /* The bench console's session, taken over after it entered. */
    ready_on(0u);
    model_run(600u);
    CHECK_EQ(g_f.rd.state, LINK_YGE_READY);
    CHECK_EQ(yge_prog_write(&g_m, sim.table, 32u, g_f.image.reads,
                            g_f.image.read_crc), PROG_MSG_NOT_READ);
    model_run(100u);
    CHECK_EQ(g_commands, 0);
}

/* The link's state stands in for a good word while the link is gone, and
 * goes when it is back. */
TEST_CASE(the_link_state_stands_in_for_a_good_word)
{
    rig_up();
    model_up();
    connected();
    yge_link_lost(&g_l);
    model_run(5u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_LINK);
    yge_link_came_up(&g_l, LINK_MINOR_YGE);
    model_run(100u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NONE);
    yge_link_lost(&g_l);
    yge_link_came_up(&g_l, LINK_MINOR_YGE - 1u);
    model_run(5u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_PAGE);
}

TEST_CASE(every_call_takes_null)
{
    yge_prog_cmd_t c;

    yge_prog_init(NULL);
    yge_prog_gate_set(NULL, NULL);
    yge_prog_feed(NULL, NULL);
    prog_slot_limits(NULL, 0u, 0u);
    yge_prog_abort(NULL);
    yge_prog_backup_follow(NULL);
    yge_prog_card_done(NULL, 1u, 0u);
    CHECK(!yge_prog_next_cmd(NULL, &c));
    CHECK_EQ(yge_prog_connect_why(NULL, &k_conn), PROG_MSG_RANGE);
    CHECK_EQ(yge_prog_again_why(NULL, &k_conn), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_hand_done(NULL), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_enter_again(NULL, &k_conn), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_read(NULL), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_leave(NULL), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_clear(NULL), PROG_MSG_BUSY);
    CHECK_EQ(yge_prog_close(NULL), PROG_MSG_BUSY);
    CHECK_EQ(prog_slot_message(NULL, NULL), PROG_MSG_NONE);
    CHECK_EQ(yge_prog_bad(NULL), 0u);
    CHECK(!prog_slot_busy(NULL));
    CHECK(!yge_prog_idle(NULL));
    CHECK(!yge_prog_holds_port(NULL));
    CHECK(!yge_prog_port_taken(NULL));
    CHECK_EQ(yge_prog_taken_port(NULL), -1);
    CHECK_EQ(yge_prog_backup_where(NULL), YGE_PROG_BACKUP_NONE);
    CHECK_EQ(yge_prog_backup_text(NULL, NULL, 0u), 0u);
    CHECK(yge_prog_file_draft(NULL, NULL, NULL, NULL) == NULL);
    CHECK(!yge_prog_guard_of(NULL, NULL));
}

/* What ends a start: an error, an OFF of a supply asked at the panel, or an
 * error whose OFF is counted too, which the page puts down to the error. */
enum { BY_ERROR, BY_OFF, BY_BOTH, CAUSES };

static void cut_by(int by)
{
    g_errors += by != BY_OFF ? 1u : 0u;
    g_offs += by != BY_ERROR ? 1u : 0u;
    page_req_error(&g_l.req);
}

/* An error or an OFF after CONNECT's hold, at each 5ms until the page took the
 * ENTER, between the OPEN and the ENTER too: the supply never comes on, and
 * after an OFF the model asks for no ENTER.  A hold after it switches on. */
static unsigned cut_after_the_hold(int by)
{
    unsigned n = 0u;

    for (unsigned at = 0u;; at += 5u) {
        rig_up();
        model_up();
        CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
        CHECK(prog_slot_connecting(&g_m.s));
        model_run(at);
        if (commands_of(LINK_YGE_OP_ENTER) > 0) {
            break;
        }
        cut_by(by);
        const uint32_t id = g_m.s.next_id;
        bool on = false;
        for (unsigned i = 0u; i < 400u; ++i) {
            model_run(5u);
            on = on || g.v.asked_on;
        }
        if (on || prog_slot_message(&g_m.s, NULL)
                      != (by == BY_OFF ? PROG_MSG_OFF_ASKED
                                       : PROG_MSG_ERROR)
            || (by == BY_OFF && g_m.s.next_id != id)) {
            T_FAIL("at %ums: supply %d, message %u", at, on,
                   (unsigned)prog_slot_message(&g_m.s, NULL));
        }
        ++n;
        CHECK_EQ(g_f.rd.held ? yge_prog_enter_again(&g_m, &k_conn)
                             : yge_prog_connect(&g_m, &k_conn),
                 PROG_MSG_NONE);
        model_run(30000u);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_READ_DONE);
    }
    return n;
}

TEST_CASE(an_error_or_an_off_after_the_hold_switches_no_supply_on)
{
    for (int by = 0; by < CAUSES; ++by) {
        CHECK(cut_after_the_hold(by) >= 3u);
    }
}

/* CONNECT's port is another one by the time the control task carries it out:
 * the page names it, the port is free, and the next CONNECT goes. */
TEST_CASE(a_connect_whose_port_moved_says_so_and_the_next_one_goes)
{
    rig_up();
    model_up();
    g_moved = true;
    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    model_run(2000u);
    g_moved = false;
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_MOVED);
    CHECK(!prog_slot_connecting(&g_m.s));
    CHECK(!g.v.asked_on);
    CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
    CHECK(prog_slot_connecting(&g_m.s));
}

/* An ABORT not handed out yet: no command takes its place in the slot, each is
 * refused with the ABORT's own word and starts no flow.  Handed out, the next
 * command is taken. */
TEST_CASE(an_abort_not_handed_out_yet_is_not_written_over)
{
    yge_prog_cmd_t c;

    rig_up();
    model_up();
    connected();
    for (int k = 0; k < 7; ++k) {
        prog_msg_t m = PROG_MSG_NONE;

        yge_prog_abort(&g_m);
        switch (k) {
        case 0: m = yge_prog_read(&g_m); break;
        case 1: m = yge_prog_leave(&g_m); break;
        case 2: m = yge_prog_close(&g_m); break;
        case 3: m = yge_prog_clear(&g_m); break;
        case 4: m = yge_prog_enter_again(&g_m, &k_conn); break;
        case 5: m = yge_prog_hand_done(&g_m); break;
        default: m = PROG_MSG_ABORTED; yge_prog_abort(&g_m); break;
        }
        CHECK_EQ(m, PROG_MSG_ABORTED);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_ABORTED);
        CHECK(!prog_slot_busy(&g_m.s));
        CHECK(yge_prog_next_cmd(&g_m, &c));
        CHECK_EQ(c.h.kind, PROG_CMD_ABORT);
        CHECK(!yge_prog_next_cmd(&g_m, &c));
    }
    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    CHECK(yge_prog_next_cmd(&g_m, &c));
    CHECK_EQ(c.h.kind, PROG_CMD_READ);
}

/* A request with no answer PAGE_REQ_RETRIES times asks no STOP and leaves the pin
 * held.  A supply that fails later is not that error's own: the word is the
 * supply's. */
TEST_CASE(a_supply_that_fails_after_no_answer_has_its_own_word)
{
    rig_up();
    model_up();
    connected();
    const uint32_t faults = page_req_faults(&g_l.req);

    CHECK_EQ(yge_prog_read(&g_m), PROG_MSG_NONE);
    g_drop = (int)PAGE_REQ_RETRIES;
    model_run(200u);
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_NO_ANSWER);
    CHECK_EQ(page_req_faults(&g_l.req), faults);
    CHECK(!flag(LINK_YP_F_STOPPED));
    g.dropped = true;
    g.v.on = false;
    g.v.off = true;
    model_run(300u);
    CHECK(flag(LINK_YP_F_FAULT));
    CHECK_EQ(prog_slot_message(&g_m.s, NULL), PROG_MSG_SUPPLY);
}

/* The link gone, or another IOmcu behind it, between the model's word and the
 * link's task: the message names that, and the flow ends. */
TEST_CASE(a_command_the_link_does_not_take_says_why)
{
    static const struct {
        uint16_t minor;     /* what comes up: 0 nothing */
        prog_msg_t says;
    } k_case[] = { { 0u, PROG_MSG_NO_LINK }, { LINK_MINOR_YGE - 1u, PROG_MSG_NO_PAGE } };
    static yge_prog_cmd_t c;

    for (size_t i = 0u; i < sizeof(k_case) / sizeof(k_case[0]); ++i) {
        rig_up();
        model_up();
        CHECK_EQ(yge_prog_connect(&g_m, &k_conn), PROG_MSG_NONE);
        CHECK(yge_prog_next_cmd(&g_m, &c));
        yge_link_lost(&g_l);
        if (k_case[i].minor != 0u) {
            yge_link_came_up(&g_l, k_case[i].minor);
        }
        carry_out(&c);
        feed_now();
        CHECK_EQ(prog_slot_message(&g_m.s, NULL), k_case[i].says);
        CHECK(!prog_slot_busy(&g_m.s));
        CHECK_EQ(g_commands, 0);
    }
}

/* What ends the wait for the card under a write: the bench ARMED, the console
 * reading the ESC, or its read come and gone, which makes the draft another
 * read's.  Nothing is written, and the card's answer brings none after it. */
TEST_CASE(a_write_that_waits_for_the_card_ends_with_what_changed)
{
    for (int k = 0; k < 3; ++k) {
        size_t len = 0u;
        yge_prog_feed_t f;

        rig_up();
        model_up();
        connected();
        CHECK_EQ(yge_prog_write(&g_m, draft_with(21u, 13u), 32u, g_f.image.reads,
                                g_f.image.read_crc), PROG_MSG_NONE);
        CHECK(yge_prog_card_waits(&g_m));
        CHECK(yge_prog_card_take(&g_m, g_text, sizeof(g_text), &len, g_tag,
                                 sizeof(g_tag), &g_card_id));
        f = g_f;
        if (k == 0) {
            f.armed = true;
        } else if (k == 1) {
            f.rd.state = LINK_YGE_RUN;
        } else {
            ++f.rd.reads;
            ++f.image.reads;
        }
        yge_prog_feed(&g_m, &f);
        CHECK_EQ(yge_prog_card_waits(&g_m), k == 2);
        yge_prog_card_done(&g_m, g_card_id, YGE_PROG_CARD_OK);
        CHECK_EQ(prog_slot_message(&g_m.s, NULL),
                 k == 0 ? PROG_MSG_ARMED : k == 1 ? PROG_MSG_NOT_READY : PROG_MSG_STALE);
        CHECK(!prog_slot_busy(&g_m.s));
        model_run(500u);
        CHECK_EQ(commands_of(LINK_YGE_OP_WRITE), 0);
        CHECK_EQ(sim.table[21], 12u);
    }
}

/* A copy whose values do not give its CRC, and a session without its backup:
 * neither is written over. */
TEST_CASE(a_torn_copy_or_no_backup_sends_no_write)
{
    rig_up();
    model_up();
    connected();
    const uint16_t *draft = draft_with(21u, 13u);

    g_m.f.image.value[5] ^= 1u;
    CHECK_EQ(yge_prog_write(&g_m, draft, 32u, g_f.image.reads, g_f.image.read_crc),
             PROG_MSG_NOT_READ);
    g_m.f.image.value[5] ^= 1u;
    g_m.backup_state = (uint8_t)YGE_PROG_BACKUP_NONE;
    CHECK_EQ(yge_prog_write(&g_m, draft, 32u, g_f.image.reads, g_f.image.read_crc),
             PROG_MSG_NOT_READ);
    model_run(500u);
    CHECK_EQ(commands_of(LINK_YGE_OP_WRITE), 0);
    CHECK_EQ(sim.table[21], 12u);
}

int main(void)
{
    RUN(a_supply_that_fails_after_no_answer_has_its_own_word);
    RUN(an_error_or_an_off_after_the_hold_switches_no_supply_on);
    RUN(each_way_a_request_ends_has_its_word);
    RUN(each_result_of_the_page_has_its_word);
    RUN(a_stop_or_an_arm_between_two_steps_ends_connect);
    RUN(a_command_that_never_reaches_the_link_is_taken_back);
    RUN(read_and_close_on_their_own);
    RUN(a_write_before_any_read_sends_nothing);
    RUN(the_link_state_stands_in_for_a_good_word);
    RUN(every_call_takes_null);
    RUN(a_connect_whose_port_moved_says_so_and_the_next_one_goes);
    RUN(an_abort_not_handed_out_yet_is_not_written_over);
    RUN(a_command_the_link_does_not_take_says_why);
    RUN(a_write_that_waits_for_the_card_ends_with_what_changed);
    RUN(a_torn_copy_or_no_backup_sends_no_write);
    return test_summary("yge_prog_ends");
}
