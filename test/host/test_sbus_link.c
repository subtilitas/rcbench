/*
 * The panel's half of the SBUS_CTL page (protocol 4.52, sbus_link.c) against
 * the IOmcu's page code (sbus_page.c) behind a modelled bus.
 *
 * Under test: nothing sent to an IOmcu that reports no LINK_CAP_SBUS_OUT or
 * is older than 4.52, and the S.BUS entries offered only to one that does;
 * FLAGS written when the wanted value changes and again after
 * SBUS_LINK_PERIOD_MS across the wrap of the 32-bit millisecond clock; a
 * write the IOmcu refuses not sent again until the value changes; a write
 * whose answer is lost sent again; the frame and not-sent counts read back,
 * 16-bit values across 65535; and the state after the IOmcu comes up again
 * or the link is lost.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "tick_wrap.h"

#include "link_host.h"
#include "link_msg.h"
#include "link_pages.h"
#include "link_port.h"
#include "out_bind.h"
#include "sbus_link.h"
#include "sbus.h"
#include "sbus_page.h"

/* ------------------------------------------------------------ the far end */

static struct {
    sbus_page_t page;
    uint16_t    frames, not_sent;
    unsigned    writes, reads;
    bool        quiet;          /**< nothing answers                   */
    bool        refuse;         /**< every FLAGS write is refused      */
    bool        refuse_servo;   /**< every SERVO write is refused      */
    unsigned    servo_writes;   /**< writes that reached SERVO         */
    unsigned    flag_writes;    /**< writes that reached FLAGS         */
} iomcu;

static uint32_t s_now;

static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return s_now;
}

static bool port_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    (void)ctx;
    if (iomcu.quiet) {
        link_host_abandon(h);
        return false;
    }
    link_msg_t part;
    memset(&part, 0, sizeof(part));
    part.page   = req->page;
    part.offset = req->offset;
    if (req->page != LINK_PAGE_SBUS_CTL) {
        part.op = LINK_OP_NACK;
        part.count = 1u;
        part.regs[0] = (uint16_t)LINK_NACK_BAD_PAGE;
    } else if (req->op == LINK_OP_WRITE) {
        ++iomcu.writes;
        iomcu.servo_writes += (req->offset == LINK_SB_SERVO) ? 1u : 0u;
        iomcu.flag_writes += (req->offset == LINK_SB_FLAGS) ? 1u : 0u;
        const uint8_t why = (iomcu.refuse && req->offset == LINK_SB_FLAGS)
                            || (iomcu.refuse_servo
                                && req->offset == LINK_SB_SERVO)
            ? (uint8_t)LINK_NACK_BAD_VALUE
            : sbus_page_write(&iomcu.page, req->offset, req->count, req->regs);
        if (why != 0u) {
            part.op = LINK_OP_NACK;
            part.count = 1u;
            part.regs[0] = why;
        } else {
            part.op = LINK_OP_ACK;
            part.count = req->count;
            memcpy(part.regs, req->regs, (size_t)req->count * sizeof(uint16_t));
        }
    } else {
        ++iomcu.reads;
        part.op = LINK_OP_DATA;
        part.count = req->count;
        sbus_page_read(&iomcu.page, iomcu.frames, iomcu.not_sent, req->offset,
                       req->count, part.regs);
    }
    return link_host_accept(h, &part, s_now, reply);
}

/* The SERVO value the passes ask for. */
static uint8_t           g_servo;
static link_host_t       host;
static sbus_link_t       sl;
static const link_port_t k_port = { port_exchange, port_now, NULL, NULL };

static void fresh(uint32_t now)
{
    memset(&iomcu, 0, sizeof(iomcu));
    sbus_page_init(&iomcu.page);
    g_servo = 0u;
    s_now = now;
    link_host_init(&host, s_now);
    sbus_link_init(&sl);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS, (uint16_t)LINK_CAP_SBUS_OUT);
}

static void pass(uint32_t at, uint8_t want)
{
    s_now = at;
    sbus_link_service(&sl, &host, &k_port, s_now, want, g_servo);
}

/* ----------------------------------------------------------------- tests */

TEST_CASE(an_iomcu_without_the_capability_is_sent_nothing_and_offers_no_entry)
{
    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS, 0u);
    CHECK(!outbind_proto_offered(OUTBIND_PROTO_SBUS));
    CHECK(!outbind_proto_offered(OUTBIND_PROTO_SBUS + 1u));
    CHECK(outbind_proto_offered(OUTBIND_PROTO_SBUS - 1u));
    pass(1000u, LINK_SB_F_CH17);
    pass(5000u, LINK_SB_F_CH17);
    CHECK_EQ(iomcu.flag_writes, 0u);
    CHECK_EQ(iomcu.reads, 0u);
    /* The capability bit on an IOmcu older than 4.52 does not count. */
    sbus_link_came_up(&sl, LINK_MINOR_SBUS - 1u, (uint16_t)LINK_CAP_SBUS_OUT);
    CHECK(!outbind_proto_offered(OUTBIND_PROTO_SBUS));
    /* One that reports it. */
    sbus_link_came_up(&sl, LINK_MINOR_SBUS, (uint16_t)LINK_CAP_SBUS_OUT);
    CHECK(outbind_proto_offered(OUTBIND_PROTO_SBUS));
    CHECK(outbind_proto_offered(OUTBIND_PROTO_SBUS + 1u));
    CHECK_EQ(outbind_list_cols(), 2u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS, 0u);
    CHECK_EQ(outbind_list_cols(), 1u);
}

TEST_CASE(the_flags_are_written_when_they_change_and_each_period_after)
{
    fresh(1000u);
    pass(1000u, 0u);
    CHECK_EQ(iomcu.flag_writes, 1u);
    CHECK_EQ(iomcu.page.flags, 0u);
    /* Unchanged: nothing until the period is over. */
    pass(1500u, 0u);
    pass(1000u + SBUS_LINK_PERIOD_MS - 1u, 0u);
    CHECK_EQ(iomcu.flag_writes, 1u);
    pass(1000u + SBUS_LINK_PERIOD_MS, 0u);
    CHECK_EQ(iomcu.flag_writes, 2u);
    /* A change goes at once. */
    pass(2100u, LINK_SB_F_CH17);
    CHECK_EQ(iomcu.flag_writes, 3u);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), SBUS_FLAG_CH17);
    pass(2101u, LINK_SB_F_CH17 | LINK_SB_F_CH18);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page),
             SBUS_FLAG_CH17 | SBUS_FLAG_CH18);
    pass(2102u, 0u);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), 0u);
    /* Bits that are no flag are not sent. */
    pass(2103u, 0xFCu);
    CHECK_EQ(iomcu.page.flags, 0u);
}

TEST_CASE(the_period_holds_across_the_wrap_of_the_millisecond_clock)
{
    for (unsigned k = 0; k < 2u; ++k) {
        const uint32_t t0 = (k == 0u) ? 5000u : 0xFFFFFFFFu - 300u;
        fresh(t0);
        pass(t0, 0u);
        CHECK_EQ(iomcu.flag_writes, 1u);
        pass(t0 + 999u, 0u);
        CHECK_EQ(iomcu.flag_writes, 1u);
        pass(t0 + 1000u, 0u);      /* 2^32 - 301 + 1000 wraps to 699 */
        CHECK_EQ(iomcu.flag_writes, 2u);
    }
}

TEST_CASE(a_refused_write_is_not_sent_again_until_the_value_changes)
{
    fresh(1000u);
    iomcu.refuse = true;
    pass(1000u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.flag_writes, 1u);
    pass(1001u, LINK_SB_F_CH18);
    pass(3000u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.flag_writes, 1u);
    /* Another value is tried; so is the first again once it is back. */
    iomcu.refuse = false;
    pass(3001u, 0u);
    CHECK_EQ(iomcu.flag_writes, 2u);
    pass(3002u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.flag_writes, 3u);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), SBUS_FLAG_CH18);
}

TEST_CASE(a_write_whose_answer_is_lost_is_sent_again)
{
    fresh(1000u);
    iomcu.quiet = true;
    pass(1000u, LINK_SB_F_CH17);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), 0u);
    iomcu.quiet = false;
    pass(1001u, LINK_SB_F_CH17);
    CHECK_EQ(iomcu.flag_writes, 1u);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), SBUS_FLAG_CH17);
}

TEST_CASE(the_counts_are_read_with_the_pass_and_wrap_at_65536)
{
    fresh(1000u);
    uint16_t frames = 0u, not_sent = 0u;
    CHECK(!sbus_link_counts(&sl, &frames, &not_sent));
    iomcu.frames   = 65535u;
    iomcu.not_sent = 3u;
    pass(1000u, 0u);
    CHECK(sbus_link_counts(&sl, &frames, &not_sent));
    CHECK_EQ(frames, 65535u);
    CHECK_EQ(not_sent, 3u);
    iomcu.frames = (uint16_t)(iomcu.frames + 2u);     /* wraps to 1 */
    pass(1000u + SBUS_LINK_PERIOD_MS, 0u);
    CHECK(sbus_link_counts(&sl, &frames, &not_sent));
    CHECK_EQ(frames, 1u);
    /* A pass for a changed value reads nothing more while the counts are
     * known. */
    const unsigned reads = iomcu.reads;
    pass(2100u, LINK_SB_F_CH17);
    CHECK_EQ(iomcu.reads, reads);
    /* The link lost: the counts are not shown. */
    sbus_link_lost(&sl);
    CHECK(!sbus_link_counts(&sl, &frames, &not_sent));
    /* And back: the value is written again, the counts read again. */
    pass(2200u, LINK_SB_F_CH17);
    CHECK(sbus_link_counts(&sl, &frames, &not_sent));
    CHECK(sbus_link_counts(&sl, NULL, NULL));
}

TEST_CASE(an_iomcu_that_restarted_holds_the_flags_again_within_a_period)
{
    fresh(1000u);
    pass(1000u, LINK_SB_F_CH17 | LINK_SB_F_CH18);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page),
             SBUS_FLAG_CH17 | SBUS_FLAG_CH18);
    sbus_page_init(&iomcu.page);                    /* the IOmcu restarts */
    pass(1000u + SBUS_LINK_PERIOD_MS - 1u,
         LINK_SB_F_CH17 | LINK_SB_F_CH18);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), 0u);
    pass(1000u + SBUS_LINK_PERIOD_MS, LINK_SB_F_CH17 | LINK_SB_F_CH18);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page),
             SBUS_FLAG_CH17 | SBUS_FLAG_CH18);
}

TEST_CASE(the_servo_is_written_when_it_changes_apart_from_the_flags)
{
    fresh(1000u);
    g_servo = 3u;
    pass(1000u, 0u);
    CHECK_EQ(iomcu.page.servo, 3u);
    CHECK_EQ(iomcu.writes, 2u);                  /* FLAGS and SERVO */
    CHECK_EQ(iomcu.servo_writes, 1u);
    /* A new servo writes SERVO alone; new flags write FLAGS alone. */
    g_servo = 5u;
    pass(1100u, 0u);
    CHECK_EQ(iomcu.page.servo, 5u);
    CHECK_EQ(iomcu.writes, 3u);
    pass(1200u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.writes, 4u);
    CHECK_EQ(iomcu.page.servo, 5u);
    /* Nothing more until the period is over, then both again. */
    pass(1300u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.writes, 4u);
    pass(1200u + SBUS_LINK_PERIOD_MS, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.writes, 6u);
    /* 0 goes back to every surface; a value past 16 is sent as 0. */
    g_servo = 0u;
    pass(2300u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.page.servo, 0u);
    g_servo = 3u;
    pass(2400u, LINK_SB_F_CH18);
    g_servo = 200u;
    pass(2500u, LINK_SB_F_CH18);
    CHECK_EQ(iomcu.page.servo, 0u);
}

TEST_CASE(a_refused_servo_is_not_sent_again_and_a_restart_brings_it_back)
{
    fresh(1000u);
    iomcu.refuse_servo = true;
    g_servo = 4u;
    pass(1000u, 0u);
    const unsigned first = iomcu.servo_writes;
    pass(1100u, 0u);
    pass(1200u, 0u);
    CHECK_EQ(iomcu.servo_writes, first);
    iomcu.refuse_servo = false;
    g_servo = 6u;
    pass(1300u, 0u);
    CHECK_EQ(iomcu.page.servo, 6u);
    /* The IOmcu restarted: SERVO is 0 and is written again in a period. */
    sbus_page_init(&iomcu.page);
    pass(1300u + SBUS_LINK_PERIOD_MS, 0u);
    CHECK_EQ(iomcu.page.servo, 6u);
    /* And after the link was lost. */
    sbus_link_lost(&sl);
    sbus_page_init(&iomcu.page);
    pass(1400u + SBUS_LINK_PERIOD_MS, 0u);
    CHECK_EQ(iomcu.page.servo, 6u);
}

TEST_CASE(the_acknowledged_servo_is_the_last_one_the_iomcu_took)
{
    uint8_t got = 99u;
    fresh(1000u);
    CHECK(!sbus_link_servo_acked(&sl, &got));
    g_servo = 2u;
    pass(1000u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 2u);
    /* A write whose answer is lost leaves the old value acknowledged. */
    iomcu.quiet = true;
    g_servo = 5u;
    pass(1100u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 2u);
    iomcu.quiet = false;
    pass(1200u, 0u);
    CHECK(sbus_link_servo_acked(&sl, NULL));
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 5u);
    /* A refused write too. */
    iomcu.refuse_servo = true;
    g_servo = 7u;
    pass(1300u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 5u);
    /* A lost link and an IOmcu that came up again acknowledge nothing. */
    sbus_link_lost(&sl);
    CHECK(!sbus_link_servo_acked(&sl, &got));
    iomcu.refuse_servo = false;
    g_servo = 8u;
    pass(1400u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 8u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS, (uint16_t)LINK_CAP_SBUS_OUT);
    CHECK(!sbus_link_servo_acked(&sl, &got));
    CHECK(!sbus_link_servo_acked(NULL, &got));
}

TEST_CASE(null_arguments_change_nothing)
{
    fresh(1000u);
    sbus_link_service(NULL, &host, &k_port, 1u, 0u, 0u);
    sbus_link_service(&sl, NULL, &k_port, 1u, 0u, 0u);
    sbus_link_service(&sl, &host, NULL, 1u, 0u, 0u);
    sbus_link_init(NULL);
    sbus_link_came_up(NULL, 0u, 0u);
    sbus_link_lost(NULL);
    CHECK(!sbus_link_counts(NULL, NULL, NULL));
    CHECK_EQ(iomcu.flag_writes, 0u);
}

int main(void)
{
    RUN(an_iomcu_without_the_capability_is_sent_nothing_and_offers_no_entry);
    RUN(the_flags_are_written_when_they_change_and_each_period_after);
    RUN(the_period_holds_across_the_wrap_of_the_millisecond_clock);
    RUN(a_refused_write_is_not_sent_again_until_the_value_changes);
    RUN(a_write_whose_answer_is_lost_is_sent_again);
    RUN(the_counts_are_read_with_the_pass_and_wrap_at_65536);
    RUN(an_iomcu_that_restarted_holds_the_flags_again_within_a_period);
    RUN(the_servo_is_written_when_it_changes_apart_from_the_flags);
    RUN(a_refused_servo_is_not_sent_again_and_a_restart_brings_it_back);
    RUN(the_acknowledged_servo_is_the_last_one_the_iomcu_took);
    RUN(null_arguments_change_nothing);
    outbind_set_sbus(false);
    return test_summary("sbus_link");
}
