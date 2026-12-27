/**
 * @file
 * @brief The receiver link module (rx_link.h) against a scripted IOmcu page:
 *         what it does with page states and answers the real page does not
 *         reach in the other suites.
 *
 * The script returns the registers it is given for RX_CTL, answers writes with
 * a chosen result and counts the commands by operation.  A hook runs when a
 * command is written.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_page_ids.h"
#include "link_pages_rx.h"
#include "rx_link_rig.h"

#include "rx_auto.h"

static struct {
    uint16_t regs[LINK_RC_COUNT]; /**< what a read of RX_CTL returns */
    int      write_result;        /**< the result of every write */
    unsigned ops[8];              /**< commands written, by operation */
    void   (*on_cmd)(unsigned op);/**< runs when a command is written */
    uint32_t t;                   /**< the panel's clock, ms */
} sc;

static int script(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    if (x->write) {
        if (x->off == LINK_RC_W_CMD && x->regs[0] < 8u) {
            ++sc.ops[x->regs[0]];
            if (sc.on_cmd != NULL) {
                sc.on_cmd(x->regs[0]);
            }
        }
        return sc.write_result;
    }
    memset(regs, 0, LINK_RD_COUNT * sizeof(regs[0]));
    if (x->page == LINK_PAGE_RX_CTL) {
        memcpy(regs, sc.regs, sizeof(sc.regs));
    }
    return RX_LINK_ACK;
}

/* A page in @p state on port 0 with the bus S.BUS, @p t_ms in the state. */
static void page(unsigned state, unsigned t_ms)
{
    memset(sc.regs, 0, sizeof(sc.regs));
    sc.regs[LINK_RC_STATE] = (uint16_t)state;
    sc.regs[LINK_RC_PORT] = 0u;
    sc.regs[LINK_RC_BUS] = (uint16_t)RXBUS_SBUS;
    sc.regs[LINK_RC_T_MS] = (uint16_t)t_ms;
}

static void fresh_script(void)
{
    rig_fresh(RXBUS_SBUS);
    memset(&sc, 0, sizeof(sc));
    sc.t = 1000u;
    sc.write_result = RX_LINK_ACK;
    page(LINK_RX_RUN, 500u);
}

/* The panel's pass every 5ms for @p ms. */
static void run(unsigned ms)
{
    for (unsigned i = 0u; i < ms; i += 5u) {
        sc.t += 5u;
        (void)rx_link_service(&g_l, sc.t, script, NULL);
    }
}

static rx_link_feed_t sfeed(void)
{
    rx_link_feed_t f;

    rx_link_feed(&g_l, sc.t, &f);
    return f;
}

TEST_CASE(a_module_without_a_decoder_or_a_pointer_takes_every_call_without_harm)
{
    rx_link_t l;

    rx_link_init(&l, NULL);
    CHECK_EQ(l.want_bus, 0u);
    rx_link_want(&l, true, 1u, NULL);
    CHECK(l.want_open);
    CHECK_EQ(l.want_port, 1u);
    CHECK_EQ(l.want_bus, 0u);
    CHECK(l.tok);                          /* the open edge is an ask */
    rx_link_want(&l, true, 1u, NULL);      /* the same ask again: no token */
    l.tok = false;
    rx_link_want(&l, true, 1u, NULL);
    CHECK(!l.tok);
    rx_link_step(&l, NULL);
    rx_link_want(NULL, true, 0u, NULL);
    rx_link_step(NULL, NULL);
    rx_link_restart(NULL);
    rx_link_resume(NULL);
    rx_link_init(NULL, NULL);
}

TEST_CASE(a_step_gives_a_token_only_to_a_line_that_runs_unparked_and_without_one)
{
    rxbus_t *sumd;

    fresh_script();
    sumd = rxbus_set_get(&g_set, RXBUS_SUMD);
    /* The screen's ask is not open. */
    rx_link_step(&g_l, sumd);
    CHECK(!g_l.tok);
    /* Open, the page not yet read. */
    rx_link_want(&g_l, true, 0u, g_bus);
    g_l.tok = false;
    CHECK(!g_l.known);
    rx_link_step(&g_l, sumd);
    CHECK(!g_l.tok);
    /* The page is read, and it is parked. */
    page(LINK_RX_STOPPED, 500u);
    run(20u);
    CHECK(g_l.known);
    rx_link_step(&g_l, sumd);
    CHECK(!g_l.tok);
    /* It runs, and a token is out already: it stays as it is. */
    page(LINK_RX_RUN, 500u);
    rx_link_resume(&g_l);
    run(5u);
    CHECK(g_l.known);
    CHECK(!rx_link_parked(&g_l));
    g_l.tok = true;
    g_l.tok_tries = 2u;
    rx_link_step(&g_l, g_bus);
    CHECK_EQ(g_l.tok_tries, 2u);
    /* It runs, nothing is out: the step gives one. */
    g_l.tok = false;
    g_l.parked = false;
    rx_link_step(&g_l, sumd);
    CHECK(g_l.tok);
    CHECK_EQ(g_l.tok_tries, 0u);
}

TEST_CASE(a_reformat_the_page_refuses_while_it_runs_is_shown_and_asked_again_after_1000ms)
{
    fresh_script();
    page(LINK_RX_RUN, 500u);
    sc.regs[LINK_RC_RESULT] = (uint16_t)(LINK_RX_REF_UNSAFE << 8);
    rx_link_want(&g_l, true, 0u, rxbus_set_get(&g_set, RXBUS_SUMD));
    run(100u);
    CHECK_EQ(sc.ops[LINK_RX_OP_REFORMAT], 1u);
    CHECK(g_l.refused);
    run(800u);
    CHECK_EQ(sc.ops[LINK_RX_OP_REFORMAT], 1u);      /* not before 1000ms */
    run(300u);
    CHECK_EQ(sc.ops[LINK_RX_OP_REFORMAT], 2u);
}

TEST_CASE(a_parked_page_that_enters_the_state_again_cancels_the_ask_made_since)
{
    fresh_script();
    rx_link_want(&g_l, true, 0u, g_bus);
    page(LINK_RX_STOPPED, 500u);
    run(30u);
    CHECK(rx_link_parked(&g_l));
    CHECK_EQ(sc.ops[LINK_RX_OP_REFORMAT], 0u);
    /* The user asks; before the status is read the page has entered STOPPED
     * again (its time in the state is shorter): that is a stop after the ask. */
    sc.write_result = RX_LINK_NO_ANSWER;
    page(LINK_RX_STOPPED, 20u);
    rx_link_restart(&g_l);
    CHECK(!rx_link_parked(&g_l));
    run(30u);
    CHECK(rx_link_parked(&g_l));
    CHECK(!g_l.tok);
    CHECK_EQ(sc.ops[LINK_RX_OP_REFORMAT], 0u);
}

TEST_CASE(a_page_that_gives_the_line_up_is_a_stop_unless_an_ask_is_out)
{
    fresh_script();
    rx_link_want(&g_l, true, 0u, g_bus);
    run(30u);                                /* RUN, the bus as asked: no command */
    CHECK(!g_l.tok);
    CHECK(!rx_link_parked(&g_l));
    page(LINK_RX_FREE, 0u);
    run(120u);                               /* a status read is due every 100ms */
    CHECK(rx_link_parked(&g_l));
    CHECK_EQ(sfeed().status, RX_LINK_S_STOPPED);
    CHECK_EQ(sc.ops[LINK_RX_OP_OPEN], 0u);
    /* From a parked page too. */
    fresh_script();
    rx_link_want(&g_l, true, 0u, g_bus);
    page(LINK_RX_STOPPED, 500u);
    run(30u);
    page(LINK_RX_FREE, 0u);
    run(120u);
    CHECK(rx_link_parked(&g_l));
    CHECK_EQ(sfeed().status, RX_LINK_S_STOPPED);
    /* A page that was not back is no stop when it reads free. */
    fresh_script();
    rx_link_want(&g_l, true, 0u, g_bus);
    page(LINK_RX_NOT_BACK, 100u);
    run(120u);
    page(LINK_RX_FREE, 0u);
    run(120u);
    CHECK(!rx_link_parked(&g_l));
    /* A page that frees itself after the screen left is no stop either: the
     * CLOSE went unanswered, so its state read last is still the held one. */
    fresh_script();
    rx_link_want(&g_l, true, 0u, g_bus);
    run(120u);
    sc.write_result = RX_LINK_NO_ANSWER;
    rx_link_want(&g_l, false, 0u, g_bus);
    run(5u);
    page(LINK_RX_FREE, 0u);
    g_l.poll_now = true;
    run(120u);
    CHECK(!rx_link_parked(&g_l));
    /* An ask that is out when the page lets go is served by an OPEN. */
    fresh_script();
    rx_link_want(&g_l, true, 0u, rxbus_set_get(&g_set, RXBUS_SUMD));
    sc.write_result = RX_LINK_NO_ANSWER;
    run(5u);
    CHECK(g_l.tok);
    g_l.tok_tries = 0u;                      /* the sends so far are not the test's */
    page(LINK_RX_FREE, 0u);
    g_l.poll_now = true;
    run(5u);
    CHECK(!rx_link_parked(&g_l));
    CHECK(sc.ops[LINK_RX_OP_OPEN] >= 1u);
}

TEST_CASE(a_page_that_did_not_give_the_pin_back_is_closed_for_an_ask)
{
    fresh_script();
    page(LINK_RX_NOT_BACK, 100u);
    rx_link_want(&g_l, true, 0u, g_bus);
    run(30u);
    CHECK(sc.ops[LINK_RX_OP_CLOSE] >= 1u);
    CHECK_EQ(sc.ops[LINK_RX_OP_OPEN], 0u);
}

TEST_CASE(a_stop_the_page_never_takes_is_dropped_after_its_tries_and_parks_nothing)
{
    fresh_script();
    rx_link_want(&g_l, true, 0u, g_bus);
    run(30u);
    sc.write_result = (int)LINK_NACK_BAD_VALUE;
    rx_link_stop(&g_l);
    CHECK(rx_link_parked(&g_l));
    run(300u);
    CHECK_EQ(sc.ops[LINK_RX_OP_STOP], RX_LINK_URGENT_TRIES);
    CHECK(!g_l.stop_owed);
    CHECK(!rx_link_parked(&g_l));
    run(300u);
    CHECK_EQ(sc.ops[LINK_RX_OP_STOP], RX_LINK_URGENT_TRIES);
}

static void leave_on_open(unsigned op)
{
    if (op == (unsigned)LINK_RX_OP_OPEN) {
        rx_link_want(&g_l, false, 0u, g_bus);
    }
}

static void leave_on_fourth_reformat(unsigned op)
{
    if (op == (unsigned)LINK_RX_OP_REFORMAT
        && sc.ops[LINK_RX_OP_REFORMAT] == RX_LINK_CMD_TRIES) {
        rx_link_want(&g_l, false, 0u, g_bus);
    }
}

TEST_CASE(a_refusal_read_after_the_screen_left_asks_for_nothing_again)
{
    fresh_script();
    page(LINK_RX_FREE, 0u);
    sc.regs[LINK_RC_RESULT] = (uint16_t)(LINK_RX_REF_BUSY << 8);
    sc.on_cmd = leave_on_open;
    rx_link_want(&g_l, true, 0u, g_bus);
    run(50u);
    CHECK(!g_l.want_open);
    CHECK(g_l.refused);
    run(1200u);
    CHECK(!g_l.refused);
    CHECK(!g_l.tok);
    CHECK_EQ(sc.ops[LINK_RX_OP_OPEN], 1u);
}

TEST_CASE(a_line_given_up_for_no_answer_is_no_refusal_once_the_screen_left)
{
    fresh_script();
    page(LINK_RX_RUN, 500u);
    sc.on_cmd = leave_on_fourth_reformat;
    rx_link_want(&g_l, true, 0u, rxbus_set_get(&g_set, RXBUS_SUMD));
    sc.write_result = RX_LINK_NO_ANSWER;
    run(400u);
    CHECK_EQ(sc.ops[LINK_RX_OP_REFORMAT], RX_LINK_CMD_TRIES);
    CHECK(!g_l.want_open);
    CHECK(sfeed().status != RX_LINK_S_REFUSED);
}

TEST_CASE(the_feed_names_a_parked_line_by_what_the_page_and_the_ask_say)
{
    fresh_script();
    /* Nothing asked, parked, the page not read: idle. */
    rx_link_stop(&g_l);
    CHECK(rx_link_parked(&g_l));
    CHECK_EQ(sfeed().status, RX_LINK_S_IDLE);
    /* Asked, parked, the page not read: stopped. */
    rx_link_want(&g_l, true, 0u, g_bus);
    rx_link_stop(&g_l);
    CHECK(!g_l.known);
    CHECK_EQ(sfeed().status, RX_LINK_S_STOPPED);
    /* Asked, parked, the page runs because the STOP is owed yet: it runs. */
    run(5u);
    CHECK(g_l.known);
    rx_link_stop(&g_l);
    CHECK(rx_link_parked(&g_l));
    CHECK_EQ(sfeed().status, RX_LINK_S_RUN);
}

TEST_CASE(a_feed_of_no_module_is_empty)
{
    rx_link_feed_t f;

    memset(&f, 0x5A, sizeof(f));
    rx_link_feed(NULL, 1000u, &f);
    CHECK_EQ(f.status, RX_LINK_S_DOWN);
    CHECK_EQ(f.open_bus, 0u);
    rx_link_feed(&g_l, 1000u, NULL);
}

TEST_CASE(a_fallback_decoder_serves_a_bus_the_panel_has_none_for)
{
    rx_auto_t a;

    fresh_script();
    rx_auto_init(&a);
    CHECK(rxbus_set_get(&g_set, RXBUS_IBUS) == NULL);
    rx_auto_pass(&a, &g_l, &g_set, true, 0u, (uint8_t)RXBUS_IBUS, 5u);
    CHECK(g_l.bus == rxbus_set_get(&g_set, RXBUS_SBUS));
    CHECK_EQ(g_l.want_bus, (uint8_t)RXBUS_SBUS);
}

TEST_CASE(a_line_runs_only_when_the_page_is_read_in_run_on_that_port_and_bus)
{
    const uint8_t sbus = (uint8_t)RXBUS_SBUS;

    fresh_script();
    CHECK(!rx_link_running(NULL, 0u, sbus));
    CHECK(!rx_link_running(&g_l, 0u, sbus));          /* not read yet */
    page(LINK_RX_RUN, 500u);
    sc.regs[LINK_RC_PORT] = 2u;
    run(20u);
    CHECK(g_l.known);
    CHECK(rx_link_running(&g_l, 2u, sbus));
    CHECK(rx_link_running(&g_l, 6u, sbus));           /* the port is 2 bits */
    CHECK(!rx_link_running(&g_l, 1u, sbus));          /* another port */
    CHECK(!rx_link_running(&g_l, 2u, (uint8_t)RXBUS_SUMD));
    page(LINK_RX_STOPPED, 500u);
    sc.regs[LINK_RC_PORT] = 2u;
    run(200u);
    CHECK(!rx_link_running(&g_l, 2u, sbus));          /* parked */
}

int main(void)
{
    RUN(a_module_without_a_decoder_or_a_pointer_takes_every_call_without_harm);
    RUN(a_step_gives_a_token_only_to_a_line_that_runs_unparked_and_without_one);
    RUN(a_reformat_the_page_refuses_while_it_runs_is_shown_and_asked_again_after_1000ms);
    RUN(a_parked_page_that_enters_the_state_again_cancels_the_ask_made_since);
    RUN(a_page_that_gives_the_line_up_is_a_stop_unless_an_ask_is_out);
    RUN(a_page_that_did_not_give_the_pin_back_is_closed_for_an_ask);
    RUN(a_stop_the_page_never_takes_is_dropped_after_its_tries_and_parks_nothing);
    RUN(a_refusal_read_after_the_screen_left_asks_for_nothing_again);
    RUN(a_line_given_up_for_no_answer_is_no_refusal_once_the_screen_left);
    RUN(the_feed_names_a_parked_line_by_what_the_page_and_the_ask_say);
    RUN(a_feed_of_no_module_is_empty);
    RUN(a_fallback_decoder_serves_a_bus_the_panel_has_none_for);
    RUN(a_line_runs_only_when_the_page_is_read_in_run_on_that_port_and_bus);
    return test_summary("rx_link_script");
}
