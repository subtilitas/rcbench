/*
 * The panel's end of RX_PASS (rx_pass_link.c) against a scripted IOmcu page:
 * the answers and orders the real page does not produce in
 * test_rx_pass_link.c: null arguments, each condition of the predicates
 * taken false alone, a STOP that passes between two reads of the count, the
 * results of ENABLE and of a map frame that the page gives only on a fault,
 * and the owner flag of the feed.
 *
 * Cases:
 * - null_arguments_change_nothing_and_read_as_false
 * - the_feed_names_the_owner_only_while_the_bench_is_armed
 * - unconfirmed_and_the_servo_block_follow_each_condition_alone
 * - the_arm_is_ok_only_with_every_condition_and_the_maps_equal
 * - an_ask_without_a_map_leaves_the_panels_map_and_an_equal_map_asks_no_read
 * - the_pulses_read_is_dropped_on_no_answer_and_kept_on_an_answer
 * - a_map_frame_with_no_answer_is_neither_refused_nor_acknowledged
 * - an_off_that_the_page_cannot_take_clears_what_the_panel_believed_fed
 * - the_off_is_not_sent_without_a_carrier_a_page_an_owed_off_or_twice_in_1ms
 * - a_pass_makes_4_exchanges_at_most
 * - an_idle_status_is_read_every_500ms_with_nothing_else_due
 * - a_stop_between_the_two_reads_of_the_count_sends_no_enable
 * - an_enable_the_page_refuses_for_the_value_ends_the_ask_refused
 * - a_refused_map_that_the_panel_changed_is_written_again_and_ends_nothing
 * - a_refusal_of_another_map_does_not_end_an_on_whose_map_the_page_holds
 * - the_pulses_are_read_only_when_known_and_100ms_have_passed
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "rx_pass_link.h"

/** @brief The scripted page: what a read returns and what a write answers. */
static struct {
    uint16_t regs[RXP_LINK_STATUS_REGS + LINK_RP_CHANNELS];
    int      read_result;     /**< the result of every read */
    int      enable_result;   /**< the result of a write of ENABLE */
    int      map_result;      /**< the result of a write of the map */
    unsigned exchanges;       /**< exchanges made */
    unsigned writes;          /**< writes among them */
    unsigned enable_writes;   /**< writes of ENABLE */
    unsigned enable_ones;     /**< writes of ENABLE 1 */
    unsigned map_writes;      /**< writes of the map */
    unsigned us_reads;        /**< reads of the pulses */
    unsigned status_reads;    /**< reads of the status */
    void   (*hook)(const rx_link_xfer_t *x); /**< runs on each exchange */
} pg;

static uint32_t g_count;      /**< the panel's count of STOPs */
static unsigned g_count_calls;/**< calls of the count */
static unsigned g_bump_call;  /**< the call after which the count moves, or 0 */
static rx_pass_link_t g_l;
static uint32_t g_t;

static uint32_t count_fn(void)
{
    ++g_count_calls;
    if (g_bump_call != 0u && g_count_calls == g_bump_call) {
        ++g_count;
    }
    return g_count;
}

static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    ++pg.exchanges;
    if (pg.hook != NULL) {
        pg.hook(x);
    }
    if (x->write) {
        ++pg.writes;
        if (x->off == (uint8_t)LINK_RP_ENABLE) {
            ++pg.enable_writes;
            pg.enable_ones += x->regs[0] == 1u;
            if (pg.enable_result == RX_LINK_ACK) {
                pg.regs[LINK_RP_ENABLE] = x->regs[0];
            }
            return pg.enable_result;
        }
        ++pg.map_writes;
        if (pg.map_result == RX_LINK_ACK) {
            memcpy(&pg.regs[x->off], x->regs, x->n * sizeof(x->regs[0]));
        }
        return pg.map_result;
    }
    if (pg.read_result != RX_LINK_ACK) {
        return pg.read_result;
    }
    if (x->off >= (uint8_t)LINK_RP_US) {
        ++pg.us_reads;
    } else {
        ++pg.status_reads;
    }
    memcpy(regs, &pg.regs[x->off], x->n * sizeof(regs[0]));
    return RX_LINK_ACK;
}

static void fresh(void)
{
    memset(&pg, 0, sizeof(pg));
    pg.read_result = RX_LINK_ACK;
    pg.enable_result = RX_LINK_ACK;
    pg.map_result = RX_LINK_ACK;
    g_count = 7u;
    g_count_calls = 0u;
    g_bump_call = 0u;
    g_t = 100000u;
    rx_pass_link_init(&g_l);
    rx_pass_link_set_stop_source(&g_l, count_fn);
    rx_pass_link_came_up(&g_l, RXP_LINK_MINOR, LINK_CAP_RECEIVER);
}

/** @brief One pass of the panel's service at the clock, then 5ms on. */
static unsigned pass(bool safe, bool line_run)
{
    const unsigned n = rx_pass_link_service(&g_l, g_t, safe, line_run, xchg,
                                            NULL);

    g_t += 5u;
    return n;
}

/** @brief Passes until nothing is exchanged (at most 20). */
static void settle(bool safe, bool line_run)
{
    for (unsigned i = 0u; i < 20u; ++i) {
        if (pass(safe, line_run) == 0u) {
            break;
        }
    }
}

static rx_pass_feed_t feed(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f;
}

static void ask_on(const uint16_t *map)
{
    rx_pass_link_ask(&g_l, 1u, 0u, (uint8_t)RXBUS_SBUS, map, false, g_t);
}

TEST_CASE(null_arguments_change_nothing_and_read_as_false)
{
    const uint16_t map[LINK_RP_CHANNELS] = { 0u };
    rx_pass_feed_t f;

    fresh();
    rx_pass_link_init(NULL);
    rx_pass_link_set_stop_source(NULL, count_fn);
    rx_pass_link_set_armed(NULL, true);
    rx_pass_link_set_owner(NULL, true);
    rx_pass_link_stop(NULL);
    rx_pass_link_came_up(NULL, RXP_LINK_MINOR, LINK_CAP_RECEIVER);
    rx_pass_link_lost(NULL);
    rx_pass_link_ask(NULL, 1u, 0u, 0u, map, false, 0u);
    CHECK(!rx_pass_link_check_stop(NULL));
    CHECK(!rx_pass_link_unconfirmed(NULL));
    CHECK(!rx_pass_link_servo_block(NULL));
    CHECK(!rx_pass_link_arm_ok(NULL));
    CHECK(!rx_pass_link_wants_line(NULL));
    CHECK_EQ(rx_pass_link_map_diff(NULL), 0u);
    CHECK_EQ(rx_pass_link_urgent(NULL, 0u, xchg, NULL), 0u);
    CHECK_EQ(rx_pass_link_service(NULL, 0u, true, true, xchg, NULL), 0u);
    CHECK_EQ(rx_pass_link_service(&g_l, 0u, true, true, NULL, NULL), 0u);
    memset(&f, 0xA5, sizeof(f));
    rx_pass_link_feed(&g_l, NULL);
    rx_pass_link_feed(NULL, &f);
    CHECK(!f.up && !f.has_page && !f.want_on && !f.armed_own);
    CHECK_EQ(f.map_diff, 0u);
    CHECK(g_l.up && g_l.has_page);
    CHECK_EQ(pg.exchanges, 0u);
}

TEST_CASE(the_feed_names_the_owner_only_while_the_bench_is_armed)
{
    fresh();
    rx_pass_link_set_owner(&g_l, true);
    CHECK(!feed().armed_own);                   /* SAFE: nobody owns an arm */
    (void)pass(true, true);
    CHECK(!feed().armed);
    CHECK(!feed().armed_own);
    (void)pass(false, true);                    /* the bench is ARMED */
    CHECK(feed().armed);
    CHECK(feed().armed_own);
    rx_pass_link_set_owner(&g_l, false);        /* armed by the other owner */
    CHECK(feed().armed);
    CHECK(!feed().armed_own);
    rx_pass_link_set_owner(&g_l, true);
    rx_pass_link_set_armed(&g_l, false);
    CHECK(!feed().armed_own);
}

TEST_CASE(unconfirmed_and_the_servo_block_follow_each_condition_alone)
{
    const uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    /* Up, with the page, not read: unconfirmed. */
    CHECK(rx_pass_link_unconfirmed(&g_l));
    CHECK(rx_pass_link_servo_block(&g_l));
    settle(true, true);
    CHECK(feed().known);
    CHECK(!rx_pass_link_unconfirmed(&g_l));
    CHECK(!rx_pass_link_servo_block(&g_l));
    /* An ON not yet read back as enabled. */
    ask_on(map);
    CHECK(rx_pass_link_unconfirmed(&g_l));
    settle(true, true);
    CHECK(!rx_pass_link_unconfirmed(&g_l));     /* enabled and read */
    /* An OFF owed. */
    rx_pass_link_ask(&g_l, 2u, 0u, 0u, NULL, false, g_t);
    CHECK(rx_pass_link_unconfirmed(&g_l));
    settle(true, true);
    CHECK(!rx_pass_link_unconfirmed(&g_l));
    /* No page: nothing is unconfirmed whatever else holds. */
    g_l.has_page = false;
    g_l.known = false;
    g_l.fed_may = 1u;
    CHECK(!rx_pass_link_unconfirmed(&g_l));
    CHECK(!rx_pass_link_servo_block(&g_l));
    /* No link: the same. */
    g_l.has_page = true;
    g_l.up = false;
    CHECK(!rx_pass_link_unconfirmed(&g_l));
    CHECK(!rx_pass_link_servo_block(&g_l));
    /* A link, a page, read, and outputs the panel believes fed. */
    g_l.up = true;
    g_l.known = true;
    CHECK(!rx_pass_link_unconfirmed(&g_l));
    CHECK(rx_pass_link_servo_block(&g_l));
    g_l.fed_may = 0u;
    CHECK(!rx_pass_link_servo_block(&g_l));
}

TEST_CASE(the_arm_is_ok_only_with_every_condition_and_the_maps_equal)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    map[0] = 1u;
    CHECK(!rx_pass_link_arm_ok(&g_l));          /* not asked */
    ask_on(map);
    CHECK(!rx_pass_link_arm_ok(&g_l));          /* not read: map differs */
    settle(true, true);
    CHECK(rx_pass_link_arm_ok(&g_l));
    CHECK_EQ(rx_pass_link_map_diff(&g_l), 0u);
    g_l.up = false;
    CHECK(!rx_pass_link_arm_ok(&g_l));          /* no link */
    g_l.up = true;
    g_l.want_on = false;
    g_l.may_on = true;
    CHECK(!rx_pass_link_arm_ok(&g_l));          /* no ON, an OFF owed */
    g_l.want_on = true;
    g_l.may_on = true;
    g_l.regs[LINK_RP_ENABLE] = 0u;
    CHECK(!rx_pass_link_arm_ok(&g_l));          /* not enabled */
    g_l.regs[LINK_RP_ENABLE] = 1u;
    g_l.want_map[3] = 2u;                       /* the panel wants another */
    CHECK(!rx_pass_link_arm_ok(&g_l));
    CHECK_EQ(rx_pass_link_map_diff(&g_l), (unsigned)(1u << 3));
    g_l.want_map[3] = 0u;
    CHECK(rx_pass_link_arm_ok(&g_l));
    g_l.known = false;
    CHECK_EQ(rx_pass_link_map_diff(&g_l), 0xFFFFu);
}

TEST_CASE(an_ask_without_a_map_leaves_the_panels_map_and_an_equal_map_asks_no_read)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    map[5] = 3u;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);
    CHECK_EQ(g_l.want_map[5], 3u);
    settle(true, true);
    CHECK_EQ(pg.regs[LINK_RP_MAP + 5], 3u);
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, NULL, false, g_t);   /* no map */
    CHECK_EQ(g_l.want_map[5], 3u);
    g_l.poll_now = false;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);    /* the same map */
    CHECK(!g_l.poll_now);
    map[5] = 4u;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);    /* another */
    CHECK(g_l.poll_now);
    CHECK_EQ(g_l.want_map[5], 4u);
}

TEST_CASE(the_pulses_read_is_dropped_on_no_answer_and_kept_on_an_answer)
{
    fresh();
    settle(true, true);
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, NULL, true, g_t);
    pg.regs[LINK_RP_US] = 1500u;
    g_t += 100u;
    (void)pass(true, true);
    CHECK_EQ(pg.us_reads, 1u);
    CHECK_EQ(g_l.regs[LINK_RP_US], 1500u);
    pg.regs[LINK_RP_US] = 1700u;
    pg.read_result = RX_LINK_NO_ANSWER;
    g_t += 100u;
    (void)pass(true, true);
    CHECK_EQ(g_l.regs[LINK_RP_US], 1500u);      /* the lost read changes none */
}

TEST_CASE(a_map_frame_with_no_answer_is_neither_refused_nor_acknowledged)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    settle(true, true);
    map[1] = 2u;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);
    pg.map_result = RX_LINK_NO_ANSWER;
    (void)pass(true, true);
    CHECK(pg.map_writes >= 1u);
    CHECK(!feed().map_refused);
    CHECK(!g_l.busy);
    /* Refused first, then a lost answer leaves the refusal standing. */
    pg.map_result = (int)LINK_NACK_BAD_VALUE;
    g_l.tries = 0u;
    (void)pass(true, true);
    CHECK(feed().map_refused);
    map[2] = 1u;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);
    pg.map_result = RX_LINK_NO_ANSWER;
    g_l.tries = 0u;
    (void)pass(true, true);
    CHECK(feed().map_refused);
}

TEST_CASE(an_off_that_the_page_cannot_take_clears_what_the_panel_believed_fed)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    map[0] = 1u;
    pg.regs[LINK_RP_FED] = 1u;
    ask_on(map);
    settle(true, true);
    CHECK(g_l.may_on);
    CHECK(g_l.fed_may != 0u);
    rx_pass_link_ask(&g_l, 2u, 0u, 0u, NULL, false, g_t);
    pg.enable_result = (int)LINK_NACK_BAD_PAGE;
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t, xchg, NULL), 1u);
    CHECK(!g_l.may_on);
    CHECK_EQ(g_l.fed_may, 0u);
}

TEST_CASE(the_off_is_not_sent_without_a_carrier_a_page_an_owed_off_or_twice_in_1ms)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    map[0] = 1u;
    ask_on(map);
    settle(true, true);
    rx_pass_link_ask(&g_l, 2u, 0u, 0u, NULL, false, g_t);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t, NULL, NULL), 0u);   /* no carrier */
    g_l.has_page = false;
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t, xchg, NULL), 0u);   /* no page */
    g_l.has_page = true;
    g_l.up = false;
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t, xchg, NULL), 0u);   /* no link */
    g_l.up = true;
    pg.enable_result = RX_LINK_NO_ANSWER;
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t, xchg, NULL), 1u);   /* sent, lost */
    CHECK(g_l.may_on);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t, xchg, NULL), 0u);   /* same ms */
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t + 1u, xchg, NULL), 1u);
    pg.enable_result = RX_LINK_ACK;
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t + 2u, xchg, NULL), 1u);
    CHECK(!g_l.may_on);
    CHECK_EQ(rx_pass_link_urgent(&g_l, g_t + 3u, xchg, NULL), 0u);  /* none owed */
}

TEST_CASE(a_pass_makes_4_exchanges_at_most)
{
    uint16_t map[LINK_RP_CHANNELS];

    fresh();
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        map[k] = (uint16_t)(k + 1u);
    }
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);
    CHECK_EQ(pass(true, true), 4u);             /* a read, a frame, twice */
    CHECK_EQ(pg.status_reads, 2u);
    CHECK_EQ(pg.map_writes, 2u);
    for (unsigned i = 0u; i < 6u && rx_pass_link_map_diff(&g_l) != 0u; ++i) {
        CHECK(pass(true, true) <= 4u);
    }
    CHECK_EQ(rx_pass_link_map_diff(&g_l), 0u);
    CHECK_EQ(pg.map_writes, 4u);
}

TEST_CASE(an_idle_status_is_read_every_500ms_with_nothing_else_due)
{
    fresh();
    settle(true, true);
    CHECK_EQ(pg.status_reads, 1u);
    g_t = g_l.status_ms + 499u;
    CHECK_EQ(pass(true, true), 0u);
    g_t = g_l.status_ms + 500u;
    CHECK_EQ(pass(true, true), 1u);             /* 500ms: due */
    CHECK_EQ(pg.status_reads, 2u);
}

/** @brief Moves the count while the status is read. */
static void bump_on_read(const rx_link_xfer_t *x)
{
    if (!x->write) {
        ++g_count;
    }
}

TEST_CASE(a_stop_between_the_two_reads_of_the_count_sends_no_enable)
{
    const uint16_t map[LINK_RP_CHANNELS] = { 0u };

    /* The count moves during the status read: the ON that was accepted
     * before it is stale at the ENABLE and writes none; the next pass ends
     * it with the reason STOP. */
    fresh();
    ask_on(map);
    pg.hook = bump_on_read;
    (void)pass(true, true);
    pg.hook = NULL;
    CHECK_EQ(pg.enable_ones, 0u);
    (void)pass(true, true);
    CHECK_EQ(pg.enable_ones, 0u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, (unsigned)RXP_R_STOP);
    /* The count moves between the check of the pass and the one before the
     * ENABLE: the second check ends the ask and the loop goes on. */
    fresh();
    ask_on(map);
    settle(true, false);                        /* read; line not listening */
    CHECK_EQ(pg.enable_ones, 0u);
    g_count_calls = 0u;
    g_bump_call = 3u;                           /* pass check, stale, check */
    (void)pass(true, true);
    CHECK_EQ(pg.enable_ones, 0u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, (unsigned)RXP_R_STOP);
}

TEST_CASE(an_enable_the_page_refuses_for_the_value_ends_the_ask_refused)
{
    const uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    ask_on(map);
    pg.enable_result = (int)LINK_NACK_BAD_VALUE;
    settle(true, true);
    CHECK_EQ(pg.enable_ones, 1u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, (unsigned)RXP_R_REFUSED);
    CHECK(!g_l.en_sent);
    CHECK(!g_l.may_on);                         /* as before the send */
    CHECK_EQ(g_l.fed_may, 0u);
}

TEST_CASE(a_refused_map_that_the_panel_changed_is_written_again_and_ends_nothing)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    settle(true, true);
    map[0] = 5u;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);
    pg.map_result = (int)LINK_NACK_BAD_VALUE;
    settle(true, true);
    CHECK(feed().map_refused);
    CHECK_EQ(pg.map_writes, 1u);                /* once, not again */
    /* An ON on another map: the refusal is of the map before it. */
    map[0] = 6u;
    pg.map_result = RX_LINK_ACK;
    ask_on(map);
    (void)pass(true, true);
    CHECK(feed().want_on);
    CHECK_EQ(pg.map_writes, 2u);
    CHECK(!feed().map_refused);
    settle(true, true);
    CHECK_EQ(pg.enable_ones, 1u);
}

TEST_CASE(a_refusal_of_another_map_does_not_end_an_on_whose_map_the_page_holds)
{
    uint16_t map[LINK_RP_CHANNELS] = { 0u };

    fresh();
    settle(true, true);
    map[0] = 5u;
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, map, false, g_t);
    pg.map_result = (int)LINK_NACK_BAD_VALUE;
    settle(true, true);
    CHECK(feed().map_refused);
    /* The page holds another map by now, the one the panel asks next. */
    map[0] = 6u;
    pg.regs[LINK_RP_MAP] = 6u;
    ask_on(map);
    settle(true, false);                        /* the line does not listen */
    CHECK(feed().want_on);
    CHECK(feed().map_refused);                  /* of the map before */
    CHECK_EQ(pg.enable_ones, 0u);
    /* The map the refusal was of ends the ON at once. */
    map[0] = 5u;
    pg.regs[LINK_RP_MAP] = 5u;
    ask_on(map);
    settle(true, false);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, (unsigned)RXP_R_MAP);
}

TEST_CASE(the_pulses_are_read_only_when_known_and_100ms_have_passed)
{
    fresh();
    rx_pass_link_ask(&g_l, 0u, 0u, 0u, NULL, true, g_t);
    pg.read_result = RX_LINK_NO_ANSWER;         /* never known */
    (void)pass(true, true);
    CHECK(!feed().known);
    CHECK_EQ(pg.us_reads, 0u);
    pg.read_result = RX_LINK_ACK;
    g_t += 100u;
    settle(true, true);
    CHECK(feed().known);
    CHECK_EQ(pg.us_reads, 1u);
    g_l.us_ms = g_t;
    g_t += 99u;
    (void)pass(true, true);                     /* 99ms since the last one */
    CHECK_EQ(pg.us_reads, 1u);
    g_t += 1u;
    (void)pass(true, true);                     /* 100ms */
    CHECK_EQ(pg.us_reads, 2u);
}

int main(void)
{
    RUN(null_arguments_change_nothing_and_read_as_false);
    RUN(the_feed_names_the_owner_only_while_the_bench_is_armed);
    RUN(unconfirmed_and_the_servo_block_follow_each_condition_alone);
    RUN(the_arm_is_ok_only_with_every_condition_and_the_maps_equal);
    RUN(an_ask_without_a_map_leaves_the_panels_map_and_an_equal_map_asks_no_read);
    RUN(the_pulses_read_is_dropped_on_no_answer_and_kept_on_an_answer);
    RUN(a_map_frame_with_no_answer_is_neither_refused_nor_acknowledged);
    RUN(an_off_that_the_page_cannot_take_clears_what_the_panel_believed_fed);
    RUN(the_off_is_not_sent_without_a_carrier_a_page_an_owed_off_or_twice_in_1ms);
    RUN(a_pass_makes_4_exchanges_at_most);
    RUN(an_idle_status_is_read_every_500ms_with_nothing_else_due);
    RUN(a_stop_between_the_two_reads_of_the_count_sends_no_enable);
    RUN(an_enable_the_page_refuses_for_the_value_ends_the_ask_refused);
    RUN(a_refused_map_that_the_panel_changed_is_written_again_and_ends_nothing);
    RUN(a_refusal_of_another_map_does_not_end_an_on_whose_map_the_page_holds);
    RUN(the_pulses_are_read_only_when_known_and_100ms_have_passed);
    return test_summary("rx_pass_link_edges");
}
