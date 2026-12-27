/**
 * @file
 * @brief The servo node's throttle and page subscriptions on the air
 *         (protocols/rcnode/rcnode_sub.c): RCNODE_OP_SRV_THR, RCNODE_OP_SRV_SUB
 *         and RCNODE_T_SRV_PAGE.
 *
 * The failures this is about: a THROTTLE over 10000 or with no channel or
 * a channel past S9 that reaches the node; slot 4, 0 or 33 registers, a
 * period of 21 steps, or a range past register 255 taken; a period of 0
 * refused when it ends a slot; a page packet whose length does not follow
 * its register count, or registers sent with a status that has none.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rcnode.h"
#include "rcnode_sub.h"

#include <string.h>

/** @brief A THROTTLE write. */
static rcnode_ctl_t thr(uint8_t seq, uint16_t value, uint16_t mask)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_THR;
    c.thr_seq = seq;
    c.thr = value;
    c.thr_mask = mask;
    return c;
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

/** @brief Whether a write encodes, and decodes to itself. */
static bool round_trips(const rcnode_ctl_t *c)
{
    uint8_t b[RCNODE_CTL_MAX];
    const size_t n = rcnode_enc_ctl(c, b, sizeof b);
    if (n != 6u) {
        return false;
    }
    rcnode_ctl_t d;
    if (rcnode_dec_ctl(b, n, &d) != RCNODE_OK) {
        return false;
    }
    return memcmp(&d, c, sizeof d) == 0;
}

TEST_CASE(the_numbers_are_the_plans)
{
    CHECK_EQ(RCNODE_OP_SRV_THR, 0x20u);
    CHECK_EQ(RCNODE_OP_SRV_SUB, 0x21u);
    CHECK_EQ(RCNODE_T_SRV_PAGE, 0x55u);
    CHECK_EQ(RCNODE_SF_THR_AGED, 0x0100u);
    CHECK_EQ(RCNODE_THR_AGE_MS, 150u);
    CHECK_EQ(RCNODE_PAGE_MAX, 78u);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_THR));
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_SUB));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_SRV_THR));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_ANGLE, RCNODE_OP_SRV_SUB));
}

/* SRV_RUN: 4 bytes; a begin carries roles, an end 0; any other pairing,
 * a byte 1 over 1 and another length are refused. */
TEST_CASE(run_begin_and_end_round_trip_and_mixed_values_are_refused)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_RUN;
    c.run_on = 1u;
    c.arm = 0x0002u;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 4u);
    CHECK_EQ(b[0], 0x24u);
    CHECK_EQ(b[1], 1u);
    CHECK_EQ(b[2], 0x02u);
    CHECK_EQ(b[3], 0x00u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 4u, &d), RCNODE_OK);
    CHECK_EQ(memcmp(&d, &c, sizeof d), 0);
    c.run_on = 0u;
    c.arm = 0u;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 4u);
    CHECK_EQ(rcnode_dec_ctl(b, 4u, &d), RCNODE_OK);
    CHECK_EQ(d.run_on, 0u);
    c.arm = 0x0002u;                            /* an end with roles */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c.run_on = 1u;
    c.arm = 0u;                                 /* a begin without */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t two[4] = { RCNODE_OP_SRV_RUN, 2u, 0x02u, 0x01u };
    CHECK_EQ(rcnode_dec_ctl(two, 4u, &d), RCNODE_OK);       /* granted */
    CHECK_EQ(d.run, 0x0102u);
    CHECK_EQ(d.arm, 0u);
    CHECK_EQ(rcnode_enc_ctl(&d, b, sizeof b), 4u);
    CHECK_EQ(memcmp(b, two, 4u), 0);
    const uint8_t none[4] = { RCNODE_OP_SRV_RUN, 2u, 0u, 0u };
    CHECK_EQ(rcnode_dec_ctl(none, 4u, &d), RCNODE_ERR_RANGE);
    const uint8_t three[4] = { RCNODE_OP_SRV_RUN, 3u, 0x02u, 0x00u };
    CHECK_EQ(rcnode_dec_ctl(three, 4u, &d), RCNODE_ERR_RANGE);
    const uint8_t next[4] = { RCNODE_OP_SRV_RUN, RCNODE_RUN_NEXT, 0u, 0u };
    CHECK_EQ(rcnode_dec_ctl(next, 4u, &d), RCNODE_OK);      /* the row goes on */
    CHECK_EQ(d.run_on, 3u);
    CHECK_EQ(rcnode_enc_ctl(&d, b, sizeof b), 4u);
    CHECK_EQ(memcmp(b, next, 4u), 0);
    const uint8_t four[4] = { RCNODE_OP_SRV_RUN, 4u, 0u, 0u };
    CHECK_EQ(rcnode_dec_ctl(four, 4u, &d), RCNODE_ERR_RANGE);
    const uint8_t ok[5] = { RCNODE_OP_SRV_RUN, 1u, 0x02u, 0x00u, 0x00u };
    CHECK_EQ(rcnode_dec_ctl(ok, 3u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(ok, 5u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(ok, 4u, &d), RCNODE_OK);
}

/* SRV_GRANT: 18 bytes; a number, a port S1 to S9, roles and 1 to 6 set
 * points of 800 to 8400mV, none after a 0. */
TEST_CASE(a_grant_round_trips_and_every_value_out_of_range_is_refused)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_GRANT;
    c.run = 0x1234u;
    c.run_port = 9u;
    c.arm = 0x0002u;
    c.run_mv[0] = 800u;
    c.run_mv[1] = 8400u;
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 18u);
    CHECK_EQ(b[0], 0x26u);
    CHECK_EQ(b[1], 0x34u);
    CHECK_EQ(b[3], 9u);
    CHECK_EQ(rcnode_dec_ctl(b, 18u, &d), RCNODE_OK);
    CHECK_EQ(memcmp(&d, &c, sizeof d), 0);
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_ERR_LEN);
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_GRANT));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_SRV_GRANT));
    CHECK_EQ(rcnode_srv_bond_class(RCNODE_OP_SRV_GRANT, 0u), RCNODE_BOND_PANEL);
    for (unsigned i = 0u; i < 8u; ++i) {
        rcnode_ctl_t w = c;
        switch (i) {
        case 0u: w.run = 0u; break;
        case 1u: w.run_port = 0u; break;
        case 2u: w.run_port = 10u; break;
        case 3u: w.arm = 0u; break;
        case 4u: w.run_mv[0] = 0u; break;       /* a set point after a 0 */
        case 5u: w.run_mv[0] = 799u; break;
        case 6u: w.run_mv[1] = 8401u; break;
        default: w.run_mv[3] = 5000u; break;    /* the third is 0 */
        }
        CHECK_EQ(rcnode_enc_ctl(&w, b, sizeof b), 0u);
    }
    c.run_mv[1] = 0u;
    c.run_mv[0] = 0u;                           /* no set point at all */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
}

TEST_CASE(a_panels_name_round_trips_and_only_printable_ones_are_taken)
{
    rcnode_ctl_t c;
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_SRV_WHO;
    uint8_t b[RCNODE_CTL_MAX];
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);      /* nobody */
    memcpy(c.name, "rcbench-1A2B", 13u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 17u);
    CHECK_EQ(b[0], 0x27u);
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_OK);
    CHECK_EQ(memcmp(&d, &c, sizeof d), 0);
    CHECK_EQ(rcnode_dec_ctl(b, 16u, &d), RCNODE_ERR_LEN);
    b[14] = 'x';                                        /* after a 0 */
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_ERR_RANGE);
    b[14] = 0u;
    b[3] = 0x07u;
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_ERR_RANGE);
    memset(b + 1, 'W', 16u);                            /* 16 characters */
    CHECK_EQ(rcnode_dec_ctl(b, 17u, &d), RCNODE_OK);
    CHECK_EQ(d.name[16], '\0');
    CHECK(rcnode_ctl_for_role(RCNODE_ROLE_SERVO, RCNODE_OP_SRV_WHO));
    CHECK(!rcnode_ctl_for_role(RCNODE_ROLE_POWER, RCNODE_OP_SRV_WHO));
    CHECK_EQ(rcnode_srv_bond_class(RCNODE_OP_SRV_WHO, 0u), RCNODE_BOND_PANEL);
}

TEST_CASE(a_throttle_round_trips_at_0_and_10000_and_is_refused_at_10001)
{
    rcnode_ctl_t c = thr(255u, 0u, 0x0001u);
    CHECK(round_trips(&c));
    c = thr(0u, 10000u, RCNODE_SPT_PORTS);
    CHECK(round_trips(&c));
    uint8_t b[RCNODE_CTL_MAX];
    c = thr(1u, 10001u, 0x0001u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    /* The same bytes forced: the decoder refuses them too. */
    const uint8_t raw[6] = { RCNODE_OP_SRV_THR, 1u, 0x11u, 0x27u, 0x01u, 0x00u };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(raw, sizeof raw, &d), RCNODE_ERR_RANGE);
    const uint8_t ok[6] = { RCNODE_OP_SRV_THR, 1u, 0x10u, 0x27u, 0x01u, 0x00u };
    CHECK_EQ(rcnode_dec_ctl(ok, sizeof ok, &d), RCNODE_OK);
    CHECK_EQ(d.thr, 10000u);
}

TEST_CASE(a_throttle_needs_a_channel_within_s1_to_s9)
{
    uint8_t b[RCNODE_CTL_MAX];
    rcnode_ctl_t c = thr(1u, 100u, 0u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = thr(1u, 100u, 0x0200u);                /* bit 9: no S10 */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = thr(1u, 100u, 0x0100u);                /* S9 */
    CHECK(round_trips(&c));
    const uint8_t raw[6] = { RCNODE_OP_SRV_THR, 1u, 100u, 0u, 0x00u, 0x02u };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(raw, sizeof raw, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(a_throttle_of_5_or_7_bytes_is_refused_for_its_length)
{
    const uint8_t raw[7] = { RCNODE_OP_SRV_THR, 1u, 0u, 0u, 1u, 0u, 0u };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(raw, 5u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(raw, 7u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_ctl(raw, 6u, &d), RCNODE_OK);
}

TEST_CASE(slot_0_and_3_are_taken_and_4_refused)
{
    rcnode_ctl_t c = sub(0u, 0x30u, 0u, 13u, 1u);
    CHECK(round_trips(&c));
    c = sub(3u, 0x30u, 0u, 13u, 1u);
    CHECK(round_trips(&c));
    uint8_t b[RCNODE_CTL_MAX];
    c = sub(4u, 0x30u, 0u, 13u, 1u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t raw[6] = { RCNODE_OP_SRV_SUB, 4u, 0x30u, 0u, 13u, 1u };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(raw, sizeof raw, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(count_1_and_32_are_taken_and_0_and_33_refused)
{
    rcnode_ctl_t c = sub(1u, 0x30u, 0u, 1u, 2u);
    CHECK(round_trips(&c));
    c = sub(1u, 0x30u, 0u, 32u, 2u);
    CHECK(round_trips(&c));
    rcnode_ctl_t d;
    const uint8_t zero[6] = { RCNODE_OP_SRV_SUB, 1u, 0x30u, 0u, 0u, 2u };
    CHECK_EQ(rcnode_dec_ctl(zero, sizeof zero, &d), RCNODE_ERR_RANGE);
    const uint8_t many[6] = { RCNODE_OP_SRV_SUB, 1u, 0x30u, 0u, 33u, 2u };
    CHECK_EQ(rcnode_dec_ctl(many, sizeof many, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(a_range_ends_at_register_31_at_most)
{
    rcnode_ctl_t c = sub(2u, 0x30u, 0u, 32u, 1u);      /* 0 to 31 */
    CHECK(round_trips(&c));
    c = sub(2u, 0x30u, 31u, 1u, 1u);
    CHECK(round_trips(&c));
    uint8_t b[RCNODE_CTL_MAX];
    c = sub(2u, 0x30u, 1u, 32u, 1u);                   /* to 32 */
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    c = sub(2u, 0x30u, 32u, 1u, 1u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t raw[6] = { RCNODE_OP_SRV_SUB, 2u, 0x30u, 32u, 1u, 1u };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(raw, sizeof raw, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(period_1_and_20_are_taken_0_ends_and_21_is_refused)
{
    rcnode_ctl_t c = sub(0u, 0x30u, 0u, 4u, 1u);
    CHECK(round_trips(&c));
    c = sub(0u, 0x30u, 0u, 4u, 20u);
    CHECK(round_trips(&c));
    /* 0 ends the slot: page, offset and count are not judged. */
    c = sub(0u, 0u, 255u, 0u, 0u);
    CHECK(round_trips(&c));
    c = sub(0u, 0u, 250u, 99u, 0u);
    CHECK(round_trips(&c));
    uint8_t b[RCNODE_CTL_MAX];
    c = sub(0u, 0x30u, 0u, 4u, 21u);
    CHECK_EQ(rcnode_enc_ctl(&c, b, sizeof b), 0u);
    const uint8_t raw[6] = { RCNODE_OP_SRV_SUB, 0u, 0x30u, 0u, 4u, 21u };
    rcnode_ctl_t d;
    CHECK_EQ(rcnode_dec_ctl(raw, sizeof raw, &d), RCNODE_ERR_RANGE);
}

/** @brief A DATA packet of @p n registers. */
static rcnode_page_t data(uint8_t n)
{
    rcnode_page_t p;
    memset(&p, 0, sizeof p);
    p.hdr.seq = 9u;
    p.hdr.t_node = 0x01020304u;
    p.slot = 3u;
    p.status = RCNODE_SUB_DATA;
    p.page = 0x30u;
    p.off = 4u;
    p.n = n;
    p.age_ms = 65535u;
    for (unsigned k = 0; k < n; ++k) {
        p.regs[k] = (uint16_t)(0xA000u + k);
    }
    return p;
}

TEST_CASE(a_page_of_1_and_of_32_registers_round_trips_and_32_is_78_bytes)
{
    static const uint8_t ns[2] = { 1u, 32u };
    for (unsigned i = 0; i < 2u; ++i) {
        const rcnode_page_t p = data(ns[i]);
        uint8_t b[RCNODE_PAGE_MAX];
        const size_t n = rcnode_enc_page(&p, b, sizeof b);
        CHECK_EQ(n, 14u + 2u * ns[i]);
        CHECK_EQ(n, rcnode_page_len(ns[i]));
        CHECK_EQ(b[0], RCNODE_T_SRV_PAGE);
        CHECK_EQ(b[10], ns[i]);              /* the count before byte 40 */
        rcnode_page_t d;
        CHECK_EQ(rcnode_dec_page(b, n, &d), RCNODE_OK);
        CHECK_EQ(d.hdr.type, RCNODE_T_SRV_PAGE);
        CHECK_EQ(d.hdr.seq, 9u);
        CHECK_EQ(d.hdr.t_node, 0x01020304u);
        CHECK_EQ(d.slot, 3u);
        CHECK_EQ(d.page, 0x30u);
        CHECK_EQ(d.off, 4u);
        CHECK_EQ(d.age_ms, 65535u);
        CHECK_EQ(memcmp(d.regs, p.regs, 2u * ns[i]), 0);
    }
    CHECK_EQ(rcnode_page_len(32u), 78u);
    CHECK_EQ(rcnode_page_len(33u), 0u);
    /* A buffer one byte short. */
    const rcnode_page_t p = data(32u);
    uint8_t b[RCNODE_PAGE_MAX];
    CHECK_EQ(rcnode_enc_page(&p, b, 77u), 0u);
}

TEST_CASE(registers_go_with_data_only)
{
    uint8_t b[RCNODE_PAGE_MAX];
    rcnode_page_t p = data(0u);
    CHECK_EQ(rcnode_enc_page(&p, b, sizeof b), 0u);      /* DATA without registers */
    p = data(2u);
    p.status = RCNODE_SUB_NACK;
    CHECK_EQ(rcnode_enc_page(&p, b, sizeof b), 0u);      /* NACK with registers */
    p.n = 0u;
    p.why = 1u;                                          /* BAD_PAGE */
    CHECK_EQ(rcnode_enc_page(&p, b, sizeof b), 14u);
    rcnode_page_t d;
    CHECK_EQ(rcnode_dec_page(b, 14u, &d), RCNODE_OK);
    CHECK_EQ(d.status, RCNODE_SUB_NACK);
    CHECK_EQ(d.why, 1u);
    p.status = RCNODE_SUB_STATUS_MAX + 1u;
    CHECK_EQ(rcnode_enc_page(&p, b, sizeof b), 0u);
    p.status = RCNODE_SUB_ENDED;
    p.slot = 4u;
    CHECK_EQ(rcnode_enc_page(&p, b, sizeof b), 0u);
}

TEST_CASE(a_page_is_refused_by_its_length_type_and_range)
{
    const rcnode_page_t p = data(4u);
    uint8_t b[RCNODE_PAGE_MAX + 2u];
    const size_t n = rcnode_enc_page(&p, b, sizeof b);
    CHECK_EQ(n, 22u);
    rcnode_page_t d;
    CHECK_EQ(rcnode_dec_page(b, n - 1u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_page(b, n + 1u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_page(b, 13u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_page(b, 0u, &d), RCNODE_ERR_LEN);
    CHECK_EQ(rcnode_dec_page(NULL, n, &d), RCNODE_ERR_ARG);
    b[0] = RCNODE_T_SRV_TANS;
    CHECK_EQ(rcnode_dec_page(b, n, &d), RCNODE_ERR_TYPE);
    b[0] = RCNODE_T_SRV_PAGE;
    b[10] = 33u;                       /* a count past 32 */
    CHECK_EQ(rcnode_dec_page(b, n, &d), RCNODE_ERR_RANGE);
    CHECK_EQ(rcnode_dec_page(b, 80u, &d), RCNODE_ERR_LEN);
    b[10] = 4u;
    b[6] = 4u;                         /* slot 4 */
    CHECK_EQ(rcnode_dec_page(b, n, &d), RCNODE_ERR_RANGE);
    b[6] = 3u;
    b[7] = RCNODE_SUB_ENDED;           /* registers with ENDED */
    CHECK_EQ(rcnode_dec_page(b, n, &d), RCNODE_ERR_RANGE);
}

TEST_CASE(a_page_reads_stale_at_2_periods_and_100ms)
{
    CHECK_EQ(rcnode_page_stale_ms(1u), 200u);
    CHECK_EQ(rcnode_page_stale_ms(2u), 300u);
    CHECK_EQ(rcnode_page_stale_ms(20u), 2100u);
    CHECK_EQ(rcnode_page_stale_ms(0u), 0u);
    CHECK_EQ(rcnode_page_stale_ms(21u), 0u);
}

int main(void)
{
    RUN(the_numbers_are_the_plans);
    RUN(run_begin_and_end_round_trip_and_mixed_values_are_refused);
    RUN(a_grant_round_trips_and_every_value_out_of_range_is_refused);
    RUN(a_panels_name_round_trips_and_only_printable_ones_are_taken);
    RUN(a_throttle_round_trips_at_0_and_10000_and_is_refused_at_10001);
    RUN(a_throttle_needs_a_channel_within_s1_to_s9);
    RUN(a_throttle_of_5_or_7_bytes_is_refused_for_its_length);
    RUN(slot_0_and_3_are_taken_and_4_refused);
    RUN(count_1_and_32_are_taken_and_0_and_33_refused);
    RUN(a_range_ends_at_register_31_at_most);
    RUN(period_1_and_20_are_taken_0_ends_and_21_is_refused);
    RUN(a_page_of_1_and_of_32_registers_round_trips_and_32_is_78_bytes);
    RUN(registers_go_with_data_only);
    RUN(a_page_is_refused_by_its_length_type_and_range);
    RUN(a_page_reads_stale_at_2_periods_and_100ms);
    return test_summary("rcnode_sub");
}
