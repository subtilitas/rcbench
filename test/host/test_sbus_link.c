/**
 * @file
 * @brief The panel's half of the SBUS_CTL page (protocol 4.52, sbus_link.c)
 *         against the IOmcu's page code (sbus_page.c) behind a modelled bus.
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
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_pages_sbus.h"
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
    bool        drop_reply;     /**< the next request is applied, its answer lost */
    bool        drop_request;   /**< the next request never arrives     */
    bool        chaos;          /**< every exchange meets a random fault */
    unsigned    servo_writes;   /**< writes that reached SERVO         */
    unsigned    flag_writes;    /**< writes that reached FLAGS         */
    unsigned    servo_reads;    /**< reads of SERVO alone               */
    bool        nack_write;     /**< this write is refused (chaos)      */
    bool        armed;          /**< the bank is ARMED                  */
    bool        old_flags;      /**< an IOmcu before 4.56: FLAGS above 3 is refused */
} iomcu;

static uint32_t s_now;

/** @brief A xorshift generator: the same faults on every run. */
static unsigned chaos_state = 2463534242u;
static unsigned chaos_next(void)
{
    chaos_state ^= chaos_state << 13;
    chaos_state ^= chaos_state >> 17;
    chaos_state ^= chaos_state << 5;
    return chaos_state;
}

static uint32_t port_now(void *ctx)
{
    (void)ctx;
    return s_now;
}

static bool port_exchange(void *ctx, link_host_t *h, const link_msg_t *req,
                          link_msg_t *reply)
{
    (void)ctx;
    bool lose_reply = iomcu.drop_reply, dup_reply = false;
    iomcu.drop_reply = false;
    if (iomcu.chaos) {
        /* 10% the request is lost, 10% it is applied and the answer is lost,
         * 5% the answer comes twice, 5% the IOmcu refuses a write. */
        const unsigned r = chaos_next() % 100u;
        iomcu.drop_request |= r < 10u;
        lose_reply |= r >= 10u && r < 20u;
        dup_reply = r >= 20u && r < 25u;
        iomcu.nack_write = r >= 25u && r < 30u;
    }
    if (iomcu.quiet || iomcu.drop_request) {
        iomcu.drop_request = false;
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
        const bool flags_reg = req->offset == LINK_SB_FLAGS;
        const bool servo_reg = req->offset == LINK_SB_SERVO;

        iomcu.servo_writes += servo_reg ? 1u : 0u;
        iomcu.flag_writes += flags_reg ? 1u : 0u;

        uint8_t why;

        if (iomcu.nack_write
            || (iomcu.old_flags && flags_reg && req->regs[0] > 3u)
            || (iomcu.refuse && flags_reg)
            || (iomcu.refuse_servo && servo_reg)) {
            why = (uint8_t)LINK_NACK_BAD_VALUE;
        } else {
            why = sbus_page_write(&iomcu.page, req->offset, req->count,
                                  req->regs, iomcu.armed);
        }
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
        iomcu.servo_reads += (req->offset == LINK_SB_SERVO) ? 1u : 0u;
        part.op = LINK_OP_DATA;
        part.count = req->count;
        sbus_page_read(&iomcu.page, iomcu.frames, iomcu.not_sent, req->offset,
                       req->count, part.regs);
    }
    if (lose_reply) {
        link_host_abandon(h);
        return false;
    }
    const bool got = link_host_accept(h, &part, s_now, reply);
    if (dup_reply) {
        link_msg_t again;
        (void)link_host_accept(h, &part, s_now, &again);
    }
    return got;
}

/* The SERVO value the passes ask for. */
static uint8_t           g_servo;
static bool              g_armed;   /**< the panel's bench is ARMED        */
static link_host_t       host;
static sbus_link_t       sl;
static const link_port_t k_port = { port_exchange, port_now, NULL, NULL };

static void fresh(uint32_t now)
{
    memset(&iomcu, 0, sizeof(iomcu));
    sbus_page_init(&iomcu.page);
    g_servo = 0u;
    g_armed = false;
    s_now = now;
    link_host_init(&host, s_now);
    sbus_link_init(&sl);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS, (uint16_t)LINK_CAP_SBUS_OUT);
}

static void pass(uint32_t at, uint8_t want)
{
    s_now = at;
    sbus_link_service(&sl, &host, &k_port, s_now, want, g_armed, g_servo);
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

TEST_CASE(the_scale_goes_in_flags_bits_2_to_3_to_an_iomcu_of_4_56_and_reads_back)
{
    for (unsigned sc = 0u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
        for (uint8_t dig = 0u; dig < 4u; ++dig) {
            const uint8_t want = (uint8_t)((sc << LINK_SB_F_SCALE_SHIFT) | dig);

            fresh(1000u);
            sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE,
                              (uint16_t)LINK_CAP_SBUS_OUT);
            pass(1000u, want);
            CHECK_EQ(iomcu.page.flags, want);
            CHECK_EQ(sbus_page_scale(&iomcu.page), (uint8_t)sc);
            CHECK_EQ(sbus_page_flag_byte(&iomcu.page), (uint8_t)dig);
            CHECK(!sbus_link_scale_old(&sl));
        }
    }
    /* A scale change goes at once, the flags unchanged. */
    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    pass(1000u, LINK_SB_F_CH17);
    pass(1001u, (uint8_t)(LINK_SB_F_CH17 | (2u << LINK_SB_F_SCALE_SHIFT)));
    CHECK_EQ(iomcu.flag_writes, 2u);
    CHECK_EQ(sbus_page_scale(&iomcu.page), 2u);
    /* A bit the page does not have is dropped before it goes. */
    pass(1002u, 0xF0u);
    CHECK_EQ(iomcu.page.flags, 0u);
}

TEST_CASE(a_scale_change_waits_for_safe_and_the_channels_go_meanwhile)
{
    const uint8_t frsky = (uint8_t)(1u << LINK_SB_F_SCALE_SHIFT);

    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    pass(1000u, 0u);
    CHECK_EQ(iomcu.page.flags, 0u);
    /* ARMED, the row says FRSKY: the scale is not sent, nothing is refused. */
    iomcu.armed = g_armed = true;
    pass(1010u, frsky);
    CHECK_EQ(sbus_page_scale(&iomcu.page), 0u);
    CHECK_EQ(iomcu.flag_writes, 1u);
    CHECK(!sl.refused);
    /* A channel changes: it goes with the scale the IOmcu holds. */
    pass(1020u, (uint8_t)(frsky | LINK_SB_F_CH17));
    CHECK_EQ(iomcu.page.flags, LINK_SB_F_CH17);
    pass(1030u, (uint8_t)(frsky | LINK_SB_F_CH17));
    CHECK_EQ(iomcu.flag_writes, 2u);
    /* The same, a period on, still armed: the held scale again. */
    pass(1020u + SBUS_LINK_PERIOD_MS, (uint8_t)(frsky | LINK_SB_F_CH17));
    CHECK_EQ(sbus_page_scale(&iomcu.page), 0u);
    /* SAFE: the first pass sends it. */
    iomcu.armed = g_armed = false;
    pass(2100u, (uint8_t)(frsky | LINK_SB_F_CH17));
    CHECK_EQ(sbus_page_scale(&iomcu.page), 1u);
    CHECK_EQ(sbus_page_flag_byte(&iomcu.page), SBUS_FLAG_CH17);
    /* ARMED again with the scale unchanged: nothing is held back. */
    iomcu.armed = g_armed = true;
    pass(2110u, frsky);
    CHECK_EQ(iomcu.page.flags, frsky);
}

TEST_CASE(a_busy_answer_is_no_refusal_and_is_not_asked_again_while_armed)
{
    const uint8_t radiolink = (uint8_t)(2u << LINK_SB_F_SCALE_SHIFT);

    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    /* The IOmcu is ARMED and the panel believes SAFE (a race): the scale is
     * asked, the answer is BUSY. */
    iomcu.armed = true;
    pass(1000u, radiolink);
    CHECK_EQ(iomcu.flag_writes, 1u);
    CHECK_EQ(iomcu.page.flags, 0u);
    CHECK(!sl.refused);
    CHECK(sl.busy);
    /* Not again within the period, nor while the panel is ARMED. */
    pass(1010u, radiolink);
    CHECK_EQ(iomcu.flag_writes, 1u);
    g_armed = true;
    pass(1000u + 10u * SBUS_LINK_PERIOD_MS, radiolink);
    /* It read FLAGS first and holds no scale of its own to ask: the period's
     * write carries the IOmcu's scale 0. */
    CHECK_EQ(iomcu.page.flags, 0u);
    CHECK_EQ(iomcu.flag_writes, 2u);
    /* SAFE: then the scale goes. */
    iomcu.armed = g_armed = false;
    pass(1000u + 10u * SBUS_LINK_PERIOD_MS + 1u, radiolink);
    CHECK_EQ(sbus_page_scale(&iomcu.page), 2u);
    CHECK_EQ(iomcu.flag_writes, 3u);
    CHECK_EQ(sl.sent, radiolink);
}

TEST_CASE(an_earlier_busy_is_stale_once_the_value_was_taken_at_safe)
{
    const uint8_t v5 = (uint8_t)(LINK_SB_F_CH17 | (1u << LINK_SB_F_SCALE_SHIFT));
    const uint8_t v4 = (uint8_t)(1u << LINK_SB_F_SCALE_SHIFT);

    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    /* FLAGS 5 is answered BUSY: the IOmcu is ARMED and the panel does not
     * know (a race), the IOmcu holding scale 0. */
    iomcu.armed = true;
    pass(1000u, v5);
    CHECK(sl.busy);
    CHECK_EQ(iomcu.page.flags, 0u);
    /* SAFE: the value is taken, and the BUSY is gone with it. */
    iomcu.armed = false;
    pass(1000u + SBUS_LINK_PERIOD_MS, v5);
    CHECK_EQ(iomcu.page.flags, v5);
    CHECK(!sl.busy);
    /* ARMED again: the channel goes away and comes back, each taken. */
    iomcu.armed = g_armed = true;
    pass(3000u, v4);
    CHECK_EQ(iomcu.page.flags, v4);
    pass(3010u, v5);
    CHECK_EQ(iomcu.page.flags, v5);
    CHECK(!sl.busy);
}

TEST_CASE(a_lost_link_forgets_what_the_iomcu_answered_busy_to)
{
    const uint8_t v1 = (uint8_t)(1u << LINK_SB_F_SCALE_SHIFT);

    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    iomcu.armed = true;
    pass(1000u, v1);
    CHECK(sl.busy);
    sbus_link_lost(&sl);
    CHECK(!sl.busy);
    /* Back at SAFE with no period gone: it is asked at once. */
    iomcu.armed = false;
    pass(1100u, v1);
    CHECK_EQ(sbus_page_scale(&iomcu.page), 1u);
}

TEST_CASE(a_scale_write_whose_answer_was_lost_is_read_back_before_arm_relies_on_it)
{
    const uint8_t v4 = (uint8_t)(1u << LINK_SB_F_SCALE_SHIFT);
    const uint8_t v5 = (uint8_t)(v4 | LINK_SB_F_CH17);

    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    pass(1000u, 0u);
    CHECK_EQ(iomcu.page.flags, 0u);
    /* FLAGS 4 reaches the IOmcu at SAFE and its answer is lost. */
    iomcu.drop_reply = true;
    pass(1010u, v4);
    CHECK_EQ(iomcu.page.flags, v4);
    /* What the panel believes is what the IOmcu holds, read back. */
    CHECK(sl.sent_valid);
    CHECK_EQ(sl.sent, v4);
    /* ARMED before any retry: CH17 goes with the scale the IOmcu holds, not
     * with the scale the panel held before. */
    iomcu.armed = g_armed = true;
    pass(1020u, v5);
    CHECK_EQ(iomcu.page.flags, v5);
    CHECK(!sl.busy);
}

TEST_CASE(an_unread_iomcu_is_asked_no_scale_while_armed)
{
    const uint8_t v5 = (uint8_t)((1u << LINK_SB_F_SCALE_SHIFT) | LINK_SB_F_CH17);

    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, (uint16_t)LINK_CAP_SBUS_OUT);
    pass(1000u, 0u);
    /* The link drops and returns while the bench is ARMED: the IOmcu holds
     * scale 0 and the panel knows nothing of it. */
    iomcu.armed = g_armed = true;
    sbus_link_lost(&sl);
    iomcu.quiet = true;
    pass(1100u, v5);
    pass(1200u, v5);
    CHECK_EQ(iomcu.page.flags, 0u);
    CHECK_EQ(iomcu.flag_writes, 1u);
    iomcu.quiet = false;
    /* Next period: FLAGS are read, the channel goes, the scale does not. */
    pass(1100u + SBUS_LINK_PERIOD_MS, v5);
    CHECK_EQ(iomcu.page.flags, LINK_SB_F_CH17);
    CHECK(!sl.busy);
    /* SAFE: the scale goes. */
    iomcu.armed = g_armed = false;
    pass(2200u, v5);
    CHECK_EQ(iomcu.page.flags, v5);
}

TEST_CASE(an_iomcu_before_4_56_is_sent_the_digital_channels_only_and_is_flagged)
{
    for (uint16_t minor = LINK_MINOR_SBUS; minor < LINK_MINOR_SBUS_SCALE;
         ++minor) {
        fresh(1000u);
        iomcu.old_flags = true;
        sbus_link_came_up(&sl, minor, (uint16_t)LINK_CAP_SBUS_OUT);
        pass(1000u, 0u);
        CHECK(!sbus_link_scale_old(&sl));
        for (unsigned sc = 1u; sc < (unsigned)SBUS_SCALE_COUNT; ++sc) {
            const uint8_t want = (uint8_t)((sc << LINK_SB_F_SCALE_SHIFT)
                                           | LINK_SB_F_CH18);

            pass(1100u + sc, want);
            /* The write is the old one: never refused, never a scale. */
            CHECK_EQ(iomcu.page.flags, LINK_SB_F_CH18);
            CHECK_EQ(sbus_page_scale(&iomcu.page), 0u);
            CHECK(sbus_link_scale_old(&sl));
            CHECK(!sl.refused);
        }
        pass(1200u, 0u);
        CHECK(!sbus_link_scale_old(&sl));
    }
    /* Not capable: nothing to warn about. */
    fresh(1000u);
    sbus_link_came_up(&sl, LINK_MINOR_SBUS_SCALE, 0u);
    pass(1000u, (uint8_t)(1u << LINK_SB_F_SCALE_SHIFT));
    CHECK(!sbus_link_scale_old(&sl));
    CHECK(!sbus_link_scale_old(NULL));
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
    /* A write that gets no answer leaves the value unknown. */
    iomcu.quiet = true;
    g_servo = 5u;
    pass(1100u, 0u);
    CHECK(!sbus_link_servo_acked(&sl, &got));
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

/*
 * The IOmcu took SERVO 2 and its answer was lost: it holds 2, and the panel,
 * asked for 1 again, does not take 1 as confirmed.  The register is read
 * back, finds 2, and the write of 1 follows; nothing is confirmed for 1
 * before the IOmcu reads 1.
 */
TEST_CASE(a_lost_answer_does_not_leave_the_old_servo_confirmed)
{
    uint8_t got = 99u;
    fresh(1000u);
    g_servo = 1u;
    pass(1000u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 1u);
    iomcu.drop_reply = true;                  /* applied, answer lost */
    g_servo = 2u;
    pass(1100u, 0u);
    CHECK_EQ(iomcu.page.servo, 2u);
    /* The read after the write found 2: that is what is confirmed. */
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 2u);
    /* The same, with the read lost too: nothing is confirmed. */
    iomcu.drop_reply = true;
    g_servo = 3u;
    pass(1200u, 0u);
    CHECK_EQ(iomcu.page.servo, 3u);
    iomcu.quiet = true;
    g_servo = 1u;
    pass(1300u, 0u);
    CHECK(!sbus_link_servo_acked(&sl, &got));
    iomcu.quiet = false;
    /* Back to 1: written, read back, confirmed. */
    pass(1400u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 1u);
    CHECK_EQ(iomcu.page.servo, 1u);
}

/* A refused write leaves what the IOmcu holds confirmed, and an unknown value
 * is read once a period without a write. */
TEST_CASE(an_unknown_servo_is_read_back_once_a_period)
{
    uint8_t got = 99u;
    fresh(1000u);
    g_servo = 4u;
    iomcu.quiet = true;
    pass(1000u, 0u);
    CHECK(!sbus_link_servo_acked(&sl, &got));
    iomcu.quiet = false;
    iomcu.refuse_servo = true;                /* the write is refused */
    pass(1100u, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 0u);                        /* what the IOmcu holds */
    sbus_link_lost(&sl);
    CHECK(!sbus_link_servo_acked(&sl, &got));
    const unsigned reads = iomcu.servo_reads;
    pass(1200u, 0u);                          /* refused value: no write */
    CHECK(!sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(iomcu.servo_reads, reads);       /* not due yet */
    pass(1200u + SBUS_LINK_PERIOD_MS, 0u);
    CHECK(sbus_link_servo_acked(&sl, &got));
    CHECK_EQ(got, 0u);
}

/*
 * Property: over random lost requests, lost and doubled answers, refused
 * writes, restarts the panel is told of, and wanted servos that change at
 * random, a servo the panel reports as acknowledged is the one the modelled
 * IOmcu holds, after every pass.  What a servo command is released against is
 * that report.
 */
TEST_CASE(the_acknowledged_servo_is_never_other_than_the_one_the_iomcu_holds)
{
    unsigned confirmed = 0u, unknown = 0u;
    fresh(1000u);
    iomcu.chaos = true;
    uint32_t now = 1000u;
    for (unsigned i = 0; i < 6000u; ++i) {
        const unsigned r = chaos_next();
        if (r % 7u == 0u) {
            g_servo = (uint8_t)((r >> 8) % 18u);   /* 0 to 17: 17 is sent as 0 */
        }
        if (r % 211u == 0u) {                      /* the IOmcu restarted */
            sbus_page_init(&iomcu.page);
            sbus_link_came_up(&sl, LINK_MINOR_SBUS,
                              (uint16_t)LINK_CAP_SBUS_OUT);
        }
        if (r % 157u == 0u) {
            sbus_link_lost(&sl);
        }
        now += 20u + (r >> 16) % 1500u;
        pass(now, (uint8_t)((r >> 4) & 3u));
        uint8_t got = 0u;
        if (sbus_link_servo_acked(&sl, &got)) {
            ++confirmed;
            if (got != iomcu.page.servo) {
                T_FAIL("pass %u: acknowledged servo %u, the IOmcu holds %u",
                       i, (unsigned)got, (unsigned)iomcu.page.servo);
                return;
            }
        } else {
            ++unknown;
        }
    }
    /* Both states were met, or the run proves nothing. */
    CHECK(confirmed > 500u);
    CHECK(unknown > 500u);
    iomcu.chaos = false;
}

TEST_CASE(null_arguments_change_nothing)
{
    fresh(1000u);
    sbus_link_service(NULL, &host, &k_port, 1u, 0u, false, 0u);
    sbus_link_service(&sl, NULL, &k_port, 1u, 0u, false, 0u);
    sbus_link_service(&sl, &host, NULL, 1u, 0u, false, 0u);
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
    RUN(the_scale_goes_in_flags_bits_2_to_3_to_an_iomcu_of_4_56_and_reads_back);
    RUN(a_scale_change_waits_for_safe_and_the_channels_go_meanwhile);
    RUN(a_busy_answer_is_no_refusal_and_is_not_asked_again_while_armed);
    RUN(an_earlier_busy_is_stale_once_the_value_was_taken_at_safe);
    RUN(a_lost_link_forgets_what_the_iomcu_answered_busy_to);
    RUN(a_scale_write_whose_answer_was_lost_is_read_back_before_arm_relies_on_it);
    RUN(an_unread_iomcu_is_asked_no_scale_while_armed);
    RUN(an_iomcu_before_4_56_is_sent_the_digital_channels_only_and_is_flagged);
    RUN(the_period_holds_across_the_wrap_of_the_millisecond_clock);
    RUN(a_refused_write_is_not_sent_again_until_the_value_changes);
    RUN(a_write_whose_answer_is_lost_is_sent_again);
    RUN(the_counts_are_read_with_the_pass_and_wrap_at_65536);
    RUN(an_iomcu_that_restarted_holds_the_flags_again_within_a_period);
    RUN(the_servo_is_written_when_it_changes_apart_from_the_flags);
    RUN(a_refused_servo_is_not_sent_again_and_a_restart_brings_it_back);
    RUN(the_acknowledged_servo_is_the_last_one_the_iomcu_took);
    RUN(a_lost_answer_does_not_leave_the_old_servo_confirmed);
    RUN(an_unknown_servo_is_read_back_once_a_period);
    RUN(the_acknowledged_servo_is_never_other_than_the_one_the_iomcu_holds);
    RUN(null_arguments_change_nothing);
    outbind_set_sbus(false);
    return test_summary("sbus_link");
}
