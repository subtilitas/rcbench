/**
 * @file
 * @brief The grouping of received bytes into records
 *         (protocols/rxuart/rxu_burst.c) into the block queue (rxu_block.c):
 *         the gap that ends a burst at 1us under, at and over, a burst of 56,
 *         57, 112 and 113 bytes, the stamps across the timer's wrap, the idle
 *         close, a loss, the flags of a byte, and a record the queue refused.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rxu_burst.h"

#define GAP 480u        /* S.BUS: 4 characters of 120us */

static rxu_block_t blocks;
static rxu_burst_t bur;

static void fresh(void)
{
    rxu_block_init(&blocks);
    rxu_burst_init(&bur, &blocks, GAP);
}

static void byte_at(uint32_t stamp, uint8_t v, uint8_t flags)
{
    const rxu_ev_t ev = { stamp, v, flags };

    rxu_burst_byte(&bur, &ev);
}

/* The sealed blocks' records, in order: len, flags, stamp of each. */
typedef struct {
    uint8_t len;
    uint8_t flags;
    uint32_t stamp;
    uint8_t first;
} rec_t;

static unsigned records(rec_t *out, unsigned max)
{
    unsigned n = 0;

    for (;;) {
        uint16_t regs[RXU_BLOCK_REGS];
        uint8_t raw[RXU_BLOCK_BYTES];
        uint16_t seq;
        unsigned at = 0;

        rxu_block_seal(&blocks);
        seq = rxu_block_front(&blocks, regs);

        if (seq == 0u) {
            break;
        }
        for (unsigned i = 0; i < RXU_BLOCK_BYTES / 2u; ++i) {
            raw[2u * i] = (uint8_t)regs[1u + i];
            raw[2u * i + 1u] = (uint8_t)(regs[1u + i] >> 8);
        }
        while (at + RXU_REC_HEAD < RXU_BLOCK_BYTES && raw[at] != 0u && n < max) {
            out[n].len = raw[at];
            out[n].flags = raw[at + 1u];
            out[n].stamp = (uint32_t)raw[at + 2u] | ((uint32_t)raw[at + 3u] << 8)
                           | ((uint32_t)raw[at + 4u] << 16)
                           | ((uint32_t)raw[at + 5u] << 24);
            out[n].first = raw[at + RXU_REC_HEAD];
            at += RXU_REC_HEAD + raw[at];
            ++n;
        }
        CHECK(rxu_block_ack(&blocks, seq));
    }
    return n;
}

TEST_CASE(bytes_less_than_the_gap_apart_are_one_burst)
{
    rec_t r[4] = { { 0u, 0u, 0u, 0u } };

    fresh();
    byte_at(1000u, 0x0Fu, 0u);
    byte_at(1120u, 0x01u, 0u);
    byte_at(1120u + GAP - 1u, 0x02u, 0u);       /* 1us under the gap */
    rxu_burst_idle(&bur, 1120u + GAP - 1u + GAP);
    CHECK_EQ(records(r, 4u), 1u);
    CHECK_EQ(r[0].len, 3u);
    CHECK_EQ(r[0].stamp, 1000u);
    CHECK_EQ(r[0].first, 0x0Fu);
    CHECK_EQ(r[0].flags, 0u);
    CHECK_EQ(bur.bursts, 1u);
    CHECK_EQ(bur.bytes, 3u);
}

TEST_CASE(a_byte_at_the_gap_or_later_starts_the_next_burst)
{
    rec_t r[4] = { { 0u, 0u, 0u, 0u } };

    fresh();
    byte_at(1000u, 0xA1u, 0u);
    byte_at(1000u + GAP, 0xB1u, 0u);            /* exactly the gap */
    byte_at(1000u + GAP + GAP + 1u, 0xC1u, 0u); /* 1us over */
    rxu_burst_idle(&bur, 1000u + 3u * GAP + 1u);
    CHECK_EQ(records(r, 4u), 3u);
    CHECK_EQ(r[0].first, 0xA1u);
    CHECK_EQ(r[1].first, 0xB1u);
    CHECK_EQ(r[1].stamp, 1000u + GAP);
    CHECK_EQ(r[2].first, 0xC1u);
    CHECK_EQ(r[1].flags & RXU_F_CONT, 0u);
    CHECK_EQ(bur.bursts, 3u);
}

TEST_CASE(a_burst_of_56_bytes_is_one_record_and_57_continues)
{
    static const unsigned sizes[] = { 55u, 56u, 57u, 112u, 113u, 168u, 169u };
    static const unsigned want[]  = { 1u,  1u,  2u,  2u,   3u,   3u,   4u };

    for (unsigned s = 0; s < sizeof(sizes) / sizeof(sizes[0]); ++s) {
        rec_t r[6] = { { 0u, 0u, 0u, 0u } };
        unsigned total = 0;

        fresh();
        for (unsigned i = 0; i < sizes[s]; ++i) {
            byte_at(5000u + i * 10u, (uint8_t)i, 0u);
        }
        rxu_burst_idle(&bur, 5000u + sizes[s] * 10u + GAP);
        CHECK_EQ(records(r, 6u), want[s]);
        for (unsigned i = 0; i < want[s]; ++i) {
            total += r[i].len;
            /* The second and later records continue the burst, and carry the
             * stamp of their own first byte. */
            CHECK_EQ(r[i].flags & RXU_F_CONT, i == 0u ? 0u : RXU_F_CONT);
            CHECK_EQ(r[i].stamp, 5000u + i * 56u * 10u);
            CHECK_EQ(r[i].first, (uint8_t)(i * 56u));
        }
        CHECK_EQ(total, sizes[s]);
        CHECK_EQ(bur.bursts, 1u);
    }
}

TEST_CASE(the_gap_is_taken_across_the_wrap_of_the_timer)
{
    rec_t r[4] = { { 0u, 0u, 0u, 0u } };

    fresh();
    byte_at(0xFFFFFFA0u, 0x01u, 0u);
    byte_at(0xFFFFFFA0u + 120u, 0x02u, 0u);     /* 0x00000018, wrapped */
    byte_at(0xFFFFFFA0u + 240u, 0x03u, 0u);
    CHECK_EQ(bur.last_us, 0x00000090u);
    byte_at(0x00000090u + GAP, 0x04u, 0u);
    rxu_burst_idle(&bur, 0x00000090u + 2u * GAP);
    CHECK_EQ(records(r, 4u), 2u);
    CHECK_EQ(r[0].len, 3u);
    CHECK_EQ(r[0].stamp, 0xFFFFFFA0u);
    CHECK_EQ(r[1].len, 1u);
    CHECK_EQ(r[1].stamp, 0x00000090u + GAP);
}

TEST_CASE(a_burst_closes_when_the_gap_passes_with_no_byte)
{
    rec_t r[2] = { { 0u, 0u, 0u, 0u } };

    fresh();
    byte_at(1000u, 0x11u, 0u);
    rxu_burst_idle(&bur, 1000u + GAP - 1u);
    rxu_block_seal(&blocks);
    CHECK_EQ(blocks.count, 0u);                 /* still open */
    rxu_burst_idle(&bur, 1000u + GAP);
    CHECK_EQ(records(r, 2u), 1u);
    /* The clock's wrap does not close it early or late. */
    byte_at(0xFFFFFFF0u, 0x22u, 0u);
    rxu_burst_idle(&bur, 0xFFFFFFF0u + GAP - 1u);
    rxu_block_seal(&blocks);
    CHECK_EQ(blocks.count, 0u);
    rxu_burst_idle(&bur, 0xFFFFFFF0u + GAP);
    CHECK_EQ(records(r, 2u), 1u);
    /* Nothing open: nothing to close. */
    rxu_burst_idle(&bur, 5u);
    CHECK_EQ(records(r, 2u), 0u);
}

TEST_CASE(a_bytes_faults_mark_its_record_and_are_counted)
{
    rec_t r[4] = { { 0u, 0u, 0u, 0u } };

    fresh();
    byte_at(100u, 0x01u, RXU_EV_PARITY);
    byte_at(200u, 0x02u, RXU_EV_FRAMING);
    byte_at(300u, 0x03u, RXU_EV_PARITY | RXU_EV_FRAMING);
    byte_at(100u + 10u * GAP, 0x04u, 0u);
    rxu_burst_idle(&bur, 100u + 20u * GAP);
    CHECK_EQ(records(r, 4u), 2u);
    CHECK_EQ(r[0].flags, RXU_F_PARITY | RXU_F_FRAMING);
    CHECK_EQ(r[1].flags, 0u);
    CHECK_EQ(bur.parity, 2u);
    CHECK_EQ(bur.framing, 2u);
}

TEST_CASE(a_loss_ends_the_burst_and_marks_the_next_record)
{
    rec_t r[4] = { { 0u, 0u, 0u, 0u } };

    fresh();
    byte_at(1000u, 0x01u, 0u);
    byte_at(1100u, 0x02u, 0u);
    /* The ring lapped: the next byte follows the loss within the gap. */
    byte_at(1200u, 0x03u, RXU_EV_LOST);
    byte_at(1300u, 0x04u, 0u);
    /* The state machine's FIFO stalled: no byte to carry it. */
    rxu_burst_lost(&bur);
    byte_at(1400u, 0x05u, 0u);
    rxu_burst_idle(&bur, 1400u + GAP);
    CHECK_EQ(records(r, 4u), 3u);
    CHECK_EQ(r[0].len, 2u);
    CHECK_EQ(r[0].flags, 0u);
    CHECK_EQ(r[1].len, 2u);
    CHECK_EQ(r[1].flags, RXU_F_LOST);
    CHECK_EQ(r[1].first, 0x03u);
    CHECK_EQ(r[2].len, 1u);
    CHECK_EQ(r[2].flags, RXU_F_LOST);
    CHECK_EQ(bur.lost, 2u);
    CHECK_EQ(bur.bursts, 3u);
    /* A loss with nothing open marks the next record all the same. */
    fresh();
    rxu_burst_lost(&bur);
    byte_at(50u, 0x09u, 0u);
    rxu_burst_idle(&bur, 50u + GAP);
    CHECK_EQ(records(r, 4u), 1u);
    CHECK_EQ(r[0].flags, RXU_F_LOST);
}

TEST_CASE(a_record_the_queue_refused_is_counted_and_the_next_says_so)
{
    rec_t r[RXU_BLOCK_RING + 4u] = { { 0u, 0u, 0u, 0u } };
    unsigned n;

    fresh();
    /* Fill the queue: RXU_BLOCK_RING sealed blocks of one 56-byte record,
     * and one more open block; the burst after that has nowhere to go. */
    for (unsigned k = 0; k < RXU_BLOCK_RING + 2u; ++k) {
        for (unsigned i = 0; i < 56u; ++i) {
            byte_at(10000u * (k + 1u) + i, (uint8_t)i, 0u);
        }
        rxu_burst_idle(&bur, 10000u * (k + 1u) + 56u + GAP);
    }
    CHECK_EQ(blocks.count, RXU_BLOCK_RING);
    CHECK_EQ(blocks.dropped, 1u);
    /* The host takes one block; the next burst is stored with DROP. */
    CHECK(rxu_block_ack(&blocks, 1u));
    byte_at(900000u, 0x42u, 0u);
    rxu_burst_idle(&bur, 900000u + GAP);
    n = records(r, RXU_BLOCK_RING + 4u);
    CHECK_EQ(n, RXU_BLOCK_RING + 1u);
    CHECK_EQ(r[RXU_BLOCK_RING].first, 0x42u);
    CHECK_EQ(r[RXU_BLOCK_RING].flags, RXU_F_DROP);
    CHECK_EQ(bur.bytes, (RXU_BLOCK_RING + 2u) * 56u + 1u);
}

TEST_CASE(arguments_that_are_missing_do_nothing)
{
    const rxu_ev_t ev = { 1u, 2u, 0u };

    fresh();
    rxu_burst_init(NULL, &blocks, GAP);
    rxu_burst_byte(NULL, &ev);
    rxu_burst_byte(&bur, NULL);
    rxu_burst_idle(NULL, 5u);
    rxu_burst_lost(NULL);
    CHECK_EQ(bur.bytes, 0u);
    /* A gap of 0 is taken as 1us. */
    rxu_burst_init(&bur, &blocks, 0u);
    CHECK_EQ(bur.gap_us, 1u);
    /* No queue: the record goes nowhere and the burst goes on. */
    rxu_burst_init(&bur, NULL, GAP);
    byte_at(1u, 1u, 0u);
    rxu_burst_idle(&bur, 1u + GAP);
    CHECK_EQ(bur.bytes, 1u);
}

int main(void)
{
    RUN(bytes_less_than_the_gap_apart_are_one_burst);
    RUN(a_byte_at_the_gap_or_later_starts_the_next_burst);
    RUN(a_burst_of_56_bytes_is_one_record_and_57_continues);
    RUN(the_gap_is_taken_across_the_wrap_of_the_timer);
    RUN(a_burst_closes_when_the_gap_passes_with_no_byte);
    RUN(a_bytes_faults_mark_its_record_and_are_counted);
    RUN(a_loss_ends_the_burst_and_marks_the_next_record);
    RUN(a_record_the_queue_refused_is_counted_and_the_next_says_so);
    RUN(arguments_that_are_missing_do_nothing);
    return test_summary("rxu_burst");
}
