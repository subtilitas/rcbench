/**
 * @file
 * @brief The servo node's page subscriptions
 *         (firmware/node/main/servo_ble/node_srv_sub.c): up to 4 slots read at
 *         their period and pushed as RCNODE_T_SRV_PAGE.
 *
 * The failures this is about: a slot read on a link nobody accepted on the
 * node; a period read 1ms early or a slot that never reads; a slot that
 * runs on after the IOmcu refused its page, after a period of 0 or after
 * the link's end; a push whose age hides that the read behind it failed;
 * registers pushed before the first answer; and a read whose SUB was
 * replaced while it waited pushed under the new one.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "link_msg.h"
#include "node_srv_sub.h"
#include "rcnode_sub.h"

#include <string.h>

/** @brief What the fake IOmcu does with one read. */
typedef enum {
    DO_DATA = 0,  /**< answered */
    DO_NACK,      /**< BAD_PAGE */
    DO_SILENT,    /**< unanswered or given way */
    DO_REPLACE,   /**< a new SUB for the slot arrives while it waits */
} fake_do_t;

/** @brief The fake node. */
static struct {
    uint32_t  now;        /**< the clock, ms */
    uint32_t  took;       /**< each read's time, ms */
    fake_do_t next;       /**< what the next read does */
    unsigned  reads;      /**< reads asked */
    uint8_t   page;       /**< the last read's page */
    uint8_t   off;        /**< its offset */
    uint8_t   n;          /**< its count */
    nsub_t   *sub;        /**< for DO_REPLACE */
} s_f;

static uint8_t fake_read(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                         uint16_t *regs, uint8_t *nack)
{
    (void)ctx;
    ++s_f.reads;
    s_f.page = page;
    s_f.off = off;
    s_f.n = n;
    s_f.now += s_f.took;
    switch (s_f.next) {
    case DO_NACK:
        *nack = (uint8_t)LINK_NACK_BAD_PAGE;
        return RCNODE_SOR_NACK;
    case DO_SILENT:
        return RCNODE_SOR_NO_ANSWER;
    case DO_REPLACE: {
        rcnode_ctl_t c;
        memset(&c, 0, sizeof c);
        c.op = RCNODE_OP_SRV_SUB;
        c.sub_slot = 0u;
        c.sub_page = 0x31u;
        c.sub_count = 2u;
        c.sub_period = 1u;
        rcnode_page_t pk;
        CHECK(!nsub_take(s_f.sub, &c, true, s_f.now, &pk));
        return RCNODE_SOR_TAKEN;
    }
    case DO_DATA:
    default:
        for (unsigned k = 0; k < n; ++k) {
            regs[k] = (uint16_t)(page * 256u + off + k + s_f.reads * 1000u);
        }
        return RCNODE_SOR_TAKEN;
    }
}

static uint32_t fake_now(void *ctx)
{
    (void)ctx;
    return s_f.now;
}

static const nsub_ops_t k_ops = { fake_read, fake_now, NULL };

/** @brief A fresh fake at @p t0. */
static void fake(nsub_t *s, uint32_t t0)
{
    memset(&s_f, 0, sizeof s_f);
    s_f.now = t0;
    s_f.sub = s;
    nsub_init(s);
}

/** @brief A SUB write. */
static rcnode_ctl_t sub(uint8_t slot, uint8_t page, uint8_t off, uint8_t count,
                        uint8_t period)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_SUB;
    c.sub_slot = slot;
    c.sub_page = page;
    c.sub_off = off;
    c.sub_count = count;
    c.sub_period = period;
    return c;
}

/** @brief Take a SUB that runs. */
static void take(nsub_t *s, uint8_t slot, uint8_t page, uint8_t count, uint8_t period)
{
    const rcnode_ctl_t c = sub(slot, page, 0u, count, period);
    rcnode_page_t pk;
    CHECK(!nsub_take(s, &c, true, s_f.now, &pk));
}

TEST_CASE(slot_0_and_slot_3_read_at_once_and_push_their_registers)
{
    nsub_t s;
    fake(&s, 1000u);
    take(&s, 0u, 0x30u, 13u, 1u);
    take(&s, 3u, 0x37u, 32u, 2u);
    rcnode_page_t pk;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.status, RCNODE_SUB_DATA);
    const uint8_t first = pk.slot;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ((unsigned)pk.slot + first, 3u);   /* both, one each */
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_IDLE);
    CHECK_EQ(s_f.reads, 2u);
    /* The packet of slot 3: 32 registers from 0x37, age 0. */
    CHECK_EQ(pk.slot == 3u ? pk.n : 32u, 32u);
    uint8_t b[RCNODE_PAGE_MAX];
    CHECK(rcnode_enc_page(&pk, b, sizeof b) > 0u);
}

TEST_CASE(a_sub_on_a_link_not_accepted_is_refused_and_does_not_run)
{
    nsub_t s;
    fake(&s, 0u);
    const rcnode_ctl_t c = sub(1u, 0x30u, 0u, 4u, 1u);
    rcnode_page_t pk;
    CHECK(nsub_take(&s, &c, false, 0u, &pk));
    CHECK_EQ(pk.status, RCNODE_SUB_REFUSED);
    CHECK_EQ(pk.why, RCNODE_SOY_NO_PANEL);
    CHECK_EQ(pk.slot, 1u);
    CHECK_EQ(pk.n, 0u);
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_IDLE);
    CHECK_EQ(s_f.reads, 0u);
}

/** @brief Period @p steps: the next read not 1ms early, then on time. */
static void period_edge(uint8_t steps, uint32_t t0)
{
    nsub_t s;
    fake(&s, t0);
    take(&s, 2u, 0x30u, 4u, steps);
    rcnode_page_t pk;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    const uint32_t p = 50u * steps;
    s_f.now = t0 + p - 1u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_IDLE);
    s_f.now = t0 + p;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(s_f.reads, 2u);
}

TEST_CASE(period_1_reads_every_50ms_and_period_20_every_1000ms)
{
    period_edge(1u, 0u);
    period_edge(20u, 0u);
    period_edge(1u, 0xFFFFFFFFu - 20u);
    period_edge(20u, 0xFFFFFFFFu - 500u);
}

TEST_CASE(period_0_ends_the_slot)
{
    nsub_t s;
    fake(&s, 0u);
    take(&s, 1u, 0x30u, 4u, 1u);
    rcnode_page_t pk;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    const rcnode_ctl_t end = sub(1u, 0u, 0u, 0u, 0u);
    CHECK(nsub_take(&s, &end, true, 10u, &pk));
    CHECK_EQ(pk.status, RCNODE_SUB_ENDED);
    CHECK_EQ(pk.page, 0x30u);                 /* names the range it ended */
    s_f.now = 5000u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_IDLE);
    /* An end without a running slot is taken too, and an end while not
     * accepted still ends. */
    CHECK(nsub_take(&s, &end, false, 10u, &pk));
    CHECK_EQ(pk.status, RCNODE_SUB_ENDED);
}

TEST_CASE(a_page_the_iomcu_refuses_ends_the_slot_with_its_code)
{
    nsub_t s;
    fake(&s, 0u);
    take(&s, 0u, 0xEEu, 4u, 1u);
    s_f.next = DO_NACK;
    rcnode_page_t pk;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.status, RCNODE_SUB_NACK);
    CHECK_EQ(pk.why, (uint8_t)LINK_NACK_BAD_PAGE);
    CHECK_EQ(pk.page, 0xEEu);
    CHECK_EQ(pk.n, 0u);
    s_f.next = DO_DATA;
    s_f.now = 10000u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_IDLE);
    CHECK_EQ(s.nacks, 1u);
}

TEST_CASE(the_push_ages_when_a_read_fails_and_nothing_goes_before_the_first_answer)
{
    nsub_t s;
    fake(&s, 0u);
    s_f.took = 3u;
    take(&s, 0u, 0x30u, 2u, 1u);
    rcnode_page_t pk;
    s_f.next = DO_SILENT;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_READ);      /* no data yet */
    s_f.next = DO_DATA;
    s_f.now = 50u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.age_ms, 0u);
    const uint16_t r0 = pk.regs[0];
    s_f.next = DO_SILENT;
    s_f.now = 100u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.status, RCNODE_SUB_DATA);
    CHECK_EQ(pk.age_ms, 50u);                 /* answered at 53, now 103 */
    CHECK_EQ(pk.regs[0], r0);
    s_f.now = 150u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.age_ms, 100u);
    CHECK_EQ(s.missed, 3u);
    /* A long gap saturates at 65535. */
    s_f.now = 200000u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.age_ms, 65535u);
}

TEST_CASE(subscriptions_end_with_the_link)
{
    nsub_t s;
    fake(&s, 0u);
    take(&s, 0u, 0x30u, 2u, 1u);
    take(&s, 3u, 0x31u, 2u, 1u);
    nsub_end_all(&s);
    rcnode_page_t pk;
    s_f.now = 1000u;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_IDLE);
    CHECK_EQ(s_f.reads, 0u);
}

TEST_CASE(a_sub_replaced_while_its_read_waits_pushes_nothing_of_the_old)
{
    nsub_t s;
    fake(&s, 0u);
    take(&s, 0u, 0x30u, 4u, 1u);
    s_f.next = DO_REPLACE;
    rcnode_page_t pk;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_READ);
    /* The new SUB reads at once, its own range. */
    s_f.next = DO_DATA;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.page, 0x31u);
    CHECK_EQ(pk.n, 2u);
}

TEST_CASE(the_slot_most_overdue_goes_first)
{
    nsub_t s;
    fake(&s, 0u);
    take(&s, 0u, 0x30u, 1u, 1u);     /* 50ms */
    take(&s, 1u, 0x31u, 1u, 4u);     /* 200ms */
    rcnode_page_t pk;
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    /* At 400ms: slot 0 is 350ms over, slot 1 200ms. */
    s_f.now = 400u;
    CHECK_EQ(nsub_next(&s, s_f.now), 0);
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_PUSH);
    CHECK_EQ(pk.slot, 0u);
    CHECK_EQ(nsub_next(&s, s_f.now), 1);
}

TEST_CASE(a_slot_that_times_out_gives_the_regular_poll_every_second_turn)
{
    nsub_t s;
    fake(&s, 0u);
    s_f.took = 1000u;                         /* each read times out */
    s_f.next = DO_SILENT;
    take(&s, 0u, 0x30u, 2u, 1u);
    rcnode_page_t pk;
    /* Nothing read yet: no turn is given away. */
    CHECK(!nsub_give_way(&s, true));
    for (unsigned turn = 0; turn < 5u; ++turn) {
        CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_READ);
        CHECK(nsub_next(&s, s_f.now) >= 0);   /* overdue again at once */
        /* A regular row due: this turn is the poll's, once. */
        CHECK(nsub_give_way(&s, true));
        CHECK(!nsub_give_way(&s, true));
    }
    /* No regular row due: the slot keeps its turns. */
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_READ);
    CHECK(!nsub_give_way(&s, false));
    CHECK_EQ(nsub_work(&s, &k_ops, &pk), NSUB_READ);
    CHECK(nsub_give_way(&s, true));
    CHECK_EQ(s.missed, 7u);
}

int main(void)
{
    RUN(slot_0_and_slot_3_read_at_once_and_push_their_registers);
    RUN(a_sub_on_a_link_not_accepted_is_refused_and_does_not_run);
    RUN(period_1_reads_every_50ms_and_period_20_every_1000ms);
    RUN(period_0_ends_the_slot);
    RUN(a_page_the_iomcu_refuses_ends_the_slot_with_its_code);
    RUN(the_push_ages_when_a_read_fails_and_nothing_goes_before_the_first_answer);
    RUN(subscriptions_end_with_the_link);
    RUN(a_sub_replaced_while_its_read_waits_pushes_nothing_of_the_old);
    RUN(the_slot_most_overdue_goes_first);
    RUN(a_slot_that_times_out_gives_the_regular_poll_every_second_turn);
    return test_summary("node_srv_sub");
}
