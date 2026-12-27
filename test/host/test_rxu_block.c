/**
 * @file
 * @brief The block queue of the receiver line (protocols/rxuart/rxu_block.c):
 *         the layout of a record and of a block, where a record that does not
 *         fit goes, the block being filled kept open while sealed blocks wait
 *         and sealed at an acknowledgement, the queue of RXU_BLOCK_RING sealed
 *         blocks, a full queue dropping and saying so, the acknowledgement of
 *         the oldest block, a late, repeated and wrong one, and the sequence
 *         number across its wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rxu_block.h"

static rxu_block_t b;

static rxu_rec_t rec(uint8_t len, uint8_t flags, uint32_t stamp, uint8_t fill)
{
    rxu_rec_t r;

    memset(&r, 0, sizeof(r));
    r.len = len;
    r.flags = flags;
    r.stamp_us = stamp;
    for (unsigned i = 0; i < len; ++i) {
        r.data[i] = (uint8_t)(fill + i);
    }
    return r;
}

/* The front block's bytes. */
static uint8_t front_byte(unsigned i, uint16_t *seq)
{
    uint16_t regs[RXU_BLOCK_REGS];

    *seq = rxu_block_front(&b, regs);
    return (uint8_t)(regs[1u + i / 2u] >> ((i % 2u) * 8u));
}

TEST_CASE(a_record_is_6_bytes_of_header_and_its_data)
{
    uint16_t regs[RXU_BLOCK_REGS];
    const rxu_rec_t r = rec(3u, RXU_F_PARITY | RXU_F_LOST, 0x04030201u, 0x10u);

    rxu_block_init(&b);
    CHECK(rxu_block_put(&b, &r));
    CHECK_EQ(rxu_block_front(&b, regs), 0u);      /* not sealed yet */
    rxu_block_seal(&b);
    CHECK_EQ(rxu_block_front(&b, regs), 1u);
    CHECK_EQ(regs[0], 1u);
    /* Length, flags, the stamp least significant byte first, the data. */
    CHECK_EQ(regs[1], 3u | ((RXU_F_PARITY | RXU_F_LOST) << 8));
    CHECK_EQ(regs[2], 0x0201u);
    CHECK_EQ(regs[3], 0x0403u);
    CHECK_EQ(regs[4], 0x1110u);
    CHECK_EQ(regs[5], 0x0012u);                  /* the end: 0 */
    for (unsigned i = 6u; i < RXU_BLOCK_REGS; ++i) {
        CHECK_EQ(regs[i], 0u);
    }
    CHECK_EQ(RXU_BLOCK_REGS, 32u);
}

TEST_CASE(records_fill_a_block_to_its_last_byte_and_the_next_opens_another)
{
    uint16_t seq;
    const rxu_rec_t a = rec(25u, 0u, 1u, 0u);       /* 31 bytes */
    const rxu_rec_t c = rec(1u, 0u, 3u, 9u);

    rxu_block_init(&b);
    CHECK(rxu_block_put(&b, &a));
    CHECK(rxu_block_put(&b, &a));                    /* 62: exactly full */
    CHECK_EQ(b.cur_used, RXU_BLOCK_BYTES);
    CHECK_EQ(b.count, 0u);                           /* not sealed by a fit */
    CHECK(rxu_block_put(&b, &c));                    /* seals, opens another */
    CHECK_EQ(b.count, 1u);
    CHECK_EQ(b.cur_used, RXU_REC_HEAD + 1u);
    CHECK_EQ(front_byte(0u, &seq), 25u);
    CHECK_EQ(seq, 1u);
    CHECK_EQ(front_byte(31u, &seq), 25u);            /* the 2nd record */
    CHECK_EQ(front_byte(61u, &seq), 24u);            /* its last data byte */
    rxu_block_seal(&b);
    CHECK_EQ(b.count, 1u);                           /* a block waits: open */
    rxu_block_flush(&b);
    CHECK_EQ(b.count, 2u);
}

TEST_CASE(a_record_of_56_bytes_fills_a_block_and_57_is_refused)
{
    rxu_rec_t big = rec(RXU_REC_DATA_MAX, 0u, 5u, 0u);

    rxu_block_init(&b);
    CHECK_EQ(RXU_REC_DATA_MAX, 56u);
    CHECK(rxu_block_put(&b, &big));
    CHECK_EQ(b.cur_used, RXU_BLOCK_BYTES);
    big.len = (uint8_t)(RXU_REC_DATA_MAX + 1u);
    CHECK(!rxu_block_put(&b, &big));
    big.len = 0u;
    CHECK(!rxu_block_put(&b, &big));
    CHECK(!rxu_block_put(NULL, &big));
    CHECK(!rxu_block_put(&b, NULL));
    /* A bad record is no drop. */
    CHECK_EQ(b.dropped, 0u);
}

TEST_CASE(a_full_queue_drops_records_and_the_next_one_stored_says_so)
{
    uint16_t seq;
    const rxu_rec_t big = rec(RXU_REC_DATA_MAX, 0u, 5u, 0u);

    rxu_block_init(&b);
    /* RXU_BLOCK_RING blocks sealed, one more being filled. */
    for (unsigned i = 0; i < RXU_BLOCK_RING + 1u; ++i) {
        CHECK(rxu_block_put(&b, &big));
    }
    CHECK_EQ(b.count, RXU_BLOCK_RING);
    CHECK_EQ(b.cur_used, RXU_BLOCK_BYTES);
    /* The next record has no block to go to. */
    CHECK(!rxu_block_put(&b, &big));
    CHECK(!rxu_block_put(&b, &big));
    CHECK_EQ(b.dropped, 2u);
    /* Sealing waits for room. */
    rxu_block_seal(&b);
    rxu_block_flush(&b);
    CHECK_EQ(b.count, RXU_BLOCK_RING);
    CHECK_EQ(b.sealed, RXU_BLOCK_RING);
    /* The host acknowledges the oldest; the block in hand is sealed and the
     * next record stored carries DROP. */
    CHECK_EQ(front_byte(0u, &seq), 56u);
    CHECK_EQ(seq, 1u);
    CHECK(rxu_block_ack(&b, 1u));
    CHECK(rxu_block_put(&b, &big));
    CHECK_EQ(b.count, RXU_BLOCK_RING);
    CHECK_EQ(b.cur[1], RXU_F_DROP);
    CHECK(!b.drop_next);
    /* Only that one record. */
    CHECK(rxu_block_ack(&b, 2u));
    CHECK(rxu_block_put(&b, &big));
    CHECK_EQ(b.cur[1], 0u);
}

TEST_CASE(an_acknowledgement_releases_the_oldest_block_and_nothing_else)
{
    uint16_t seq;
    const rxu_rec_t a = rec(2u, 0u, 1u, 0u);

    rxu_block_init(&b);
    CHECK(!rxu_block_ack(&b, 1u));                   /* nothing held */
    CHECK_EQ(b.stale_acks, 1u);
    for (unsigned i = 0; i < 3u; ++i) {
        CHECK(rxu_block_put(&b, &a));
        rxu_block_flush(&b);
    }
    CHECK_EQ(b.count, 3u);
    /* A late or wrong sequence number releases nothing. */
    CHECK(!rxu_block_ack(&b, 2u));
    CHECK(!rxu_block_ack(&b, 0u));
    CHECK(!rxu_block_ack(&b, 0xFFFFu));
    CHECK_EQ(b.stale_acks, 4u);
    CHECK_EQ(b.count, 3u);
    CHECK_EQ(front_byte(6u, &seq), 0u);
    CHECK_EQ(seq, 1u);
    /* The right one, and the same again: the second is late. */
    CHECK(rxu_block_ack(&b, 1u));
    CHECK(!rxu_block_ack(&b, 1u));
    CHECK_EQ(b.acked, 1u);
    CHECK_EQ(rxu_block_front(&b, (uint16_t[RXU_BLOCK_REGS]){ 0 }), 2u);
    CHECK(rxu_block_ack(&b, 2u));
    CHECK(rxu_block_ack(&b, 3u));
    CHECK_EQ(b.count, 0u);
    CHECK(!rxu_block_ack(NULL, 3u));
}

TEST_CASE(the_sequence_number_wraps_from_65535_to_1)
{
    uint16_t regs[RXU_BLOCK_REGS];
    const rxu_rec_t a = rec(1u, 0u, 1u, 0u);

    rxu_block_init(&b);
    b.next_seq = 0xFFFEu;
    for (unsigned i = 0; i < 3u; ++i) {
        CHECK(rxu_block_put(&b, &a));
        rxu_block_flush(&b);
    }
    CHECK_EQ(rxu_block_front(&b, regs), 0xFFFEu);
    CHECK(rxu_block_ack(&b, 0xFFFEu));
    CHECK_EQ(rxu_block_front(&b, regs), 0xFFFFu);
    CHECK(rxu_block_ack(&b, 0xFFFFu));
    CHECK_EQ(rxu_block_front(&b, regs), 1u);          /* never 0 */
    CHECK_EQ(b.next_seq, 2u);
}

TEST_CASE(the_ring_of_slots_goes_round)
{
    uint16_t regs[RXU_BLOCK_REGS];
    const rxu_rec_t a = rec(1u, 0u, 1u, 0u);

    rxu_block_init(&b);
    /* 2 * RXU_BLOCK_RING + 3 blocks one after the other through the slots. */
    for (unsigned i = 1; i <= 2u * RXU_BLOCK_RING + 3u; ++i) {
        CHECK(rxu_block_put(&b, &a));
        rxu_block_seal(&b);
        CHECK_EQ(rxu_block_front(&b, regs), i);
        CHECK(rxu_block_ack(&b, (uint16_t)i));
    }
    CHECK_EQ(b.sealed, 2u * RXU_BLOCK_RING + 3u);
    CHECK_EQ(b.acked, 2u * RXU_BLOCK_RING + 3u);
    CHECK_EQ(b.count, 0u);
}

TEST_CASE(a_block_stays_open_while_an_older_one_waits_and_an_ack_seals_it)
{
    uint16_t seq;
    const rxu_rec_t a = rec(25u, 0u, 1u, 0u);       /* 31 bytes: S.BUS */

    rxu_block_init(&b);
    /* An empty queue: the end of the pass seals the record alone. */
    CHECK(rxu_block_put(&b, &a));
    rxu_block_seal(&b);
    CHECK_EQ(b.count, 1u);
    CHECK_EQ(b.cur_used, 0u);
    /* A block waits: the next pass's record stays open, and so does the
     * one after it; two fill the block. */
    CHECK(rxu_block_put(&b, &a));
    rxu_block_seal(&b);
    CHECK_EQ(b.count, 1u);
    CHECK_EQ(b.cur_used, 31u);
    CHECK(rxu_block_put(&b, &a));
    rxu_block_seal(&b);
    CHECK_EQ(b.count, 1u);
    CHECK_EQ(b.cur_used, RXU_BLOCK_BYTES);
    /* The acknowledgement of the older one seals it behind, at once. */
    CHECK_EQ(front_byte(0u, &seq), 25u);
    CHECK(rxu_block_ack(&b, seq));
    rxu_block_flush(&b);
    CHECK_EQ(b.count, 1u);
    CHECK_EQ(b.cur_used, 0u);
    CHECK_EQ(front_byte(31u, &seq), 25u);           /* two records */
    CHECK_EQ(seq, 2u);
    /* A record that does not fit seals the open block even while others
     * wait. */
    CHECK(rxu_block_put(&b, &a));
    CHECK(rxu_block_put(&b, &a));
    CHECK(rxu_block_put(&b, &a));
    CHECK_EQ(b.count, 2u);
    CHECK_EQ(b.cur_used, 31u);
    /* Flushing an empty block or a NULL does nothing. */
    CHECK(rxu_block_ack(&b, 2u));
    CHECK(rxu_block_ack(&b, 3u));
    rxu_block_flush(&b);
    CHECK_EQ(b.count, 1u);
    CHECK(rxu_block_ack(&b, 4u));
    rxu_block_flush(&b);
    CHECK_EQ(b.count, 0u);
    rxu_block_flush(NULL);
}

TEST_CASE(sealing_an_empty_block_and_empty_arguments_do_nothing)
{
    uint16_t regs[RXU_BLOCK_REGS];

    rxu_block_init(&b);
    rxu_block_seal(&b);
    CHECK_EQ(b.count, 0u);
    rxu_block_seal(NULL);
    rxu_block_init(NULL);
    CHECK_EQ(rxu_block_front(NULL, regs), 0u);
    CHECK_EQ(rxu_block_front(&b, NULL), 0u);
    regs[0] = 7u;
    CHECK_EQ(rxu_block_front(&b, regs), 0u);
    CHECK_EQ(regs[0], 0u);
}

int main(void)
{
    RUN(a_record_is_6_bytes_of_header_and_its_data);
    RUN(records_fill_a_block_to_its_last_byte_and_the_next_opens_another);
    RUN(a_record_of_56_bytes_fills_a_block_and_57_is_refused);
    RUN(a_full_queue_drops_records_and_the_next_one_stored_says_so);
    RUN(an_acknowledgement_releases_the_oldest_block_and_nothing_else);
    RUN(the_sequence_number_wraps_from_65535_to_1);
    RUN(the_ring_of_slots_goes_round);
    RUN(a_block_stays_open_while_an_older_one_waits_and_an_ack_seals_it);
    RUN(sealing_an_empty_block_and_empty_arguments_do_nothing);
    return test_summary("rxu_block");
}
