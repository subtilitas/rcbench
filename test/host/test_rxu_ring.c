/*
 * The reader of the receiver line's DMA (direct memory access) ring
 * (protocols/rxuart/rxu_ring.c), on rings the test fills the way the two
 * channels do: the word channel first, then the stamp channel, the stamp
 * channel's write position the head.
 *
 * Under test: the bits of a word for 8N1 and 8E2; the parity of every byte
 * value with the parity bit right and wrong; a low stop bit; the tail across
 * the end of the ring; the head at 0 with the tail behind it; a ring the line
 * has filled ahead of the reader (the lap), its loss marked on the next byte;
 * a read with room for less than is there; arguments.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rxu_ring.h"

static uint32_t words[RXU_RING_ENTRIES];
static uint32_t stamps[RXU_RING_ENTRIES];
static rxu_ring_t r;

/* The word an 8N1 character is: data in 23 to 30, the stop bit in 31. */
static uint32_t w8(uint8_t data, bool stop)
{
    return ((uint32_t)data << RXU_W_DATA_SHIFT_8)
           | ((uint32_t)(stop ? 1u : 0u) << RXU_W_STOP_BIT);
}

/* The word an 8E2 character is. */
static uint32_t w9(uint8_t data, bool parity, bool stop)
{
    return ((uint32_t)data << RXU_W_DATA_SHIFT_9)
           | ((uint32_t)(parity ? 1u : 0u) << RXU_W_PARITY_BIT)
           | ((uint32_t)(stop ? 1u : 0u) << RXU_W_STOP_BIT);
}

static bool even_bit(uint8_t v)
{
    unsigned n = 0;

    for (unsigned i = 0; i < 8u; ++i) {
        n += (v >> i) & 1u;
    }
    return (n & 1u) != 0u;      /* the bit that makes the total even */
}

static void fresh(bool nine)
{
    rxu_ring_init(&r, nine, words);
    memset(stamps, 0, sizeof(stamps));
}

/* The line wrote entry @p at: the word, then the stamp. */
static void line_writes(uint32_t at, uint32_t word, uint32_t stamp)
{
    words[at & (RXU_RING_ENTRIES - 1u)] = word;
    stamps[at & (RXU_RING_ENTRIES - 1u)] = stamp;
}

TEST_CASE(a_new_reader_has_an_empty_ring_and_reads_nothing)
{
    rxu_ev_t ev[4];

    fresh(false);
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        CHECK_EQ(words[i], RXU_RING_EMPTY);
    }
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, ev, 4u), 0u);
    CHECK_EQ(r.laps, 0u);
}

TEST_CASE(an_8n1_word_is_a_byte_with_its_stamp)
{
    rxu_ev_t ev[4];

    fresh(false);
    line_writes(0u, w8(0xA5u, true), 1000u);
    line_writes(1u, w8(0x00u, true), 1087u);
    line_writes(2u, w8(0xFFu, true), 0xFFFFFFFFu);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 3u, ev, 4u), 3u);
    CHECK_EQ(ev[0].byte, 0xA5u);
    CHECK_EQ(ev[0].stamp_us, 1000u);
    CHECK_EQ(ev[0].flags, 0u);
    CHECK_EQ(ev[1].byte, 0x00u);
    CHECK_EQ(ev[2].byte, 0xFFu);
    CHECK_EQ(ev[2].stamp_us, 0xFFFFFFFFu);
    /* Taken entries are empty again, and a second read finds nothing. */
    CHECK_EQ(words[0], RXU_RING_EMPTY);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 3u, ev, 4u), 0u);
    /* 8N1 has no parity check, whatever the data holds. */
    CHECK_EQ(r.parity, 0u);
}

TEST_CASE(a_low_stop_bit_is_a_framing_error_and_counted)
{
    rxu_ev_t ev[4];

    fresh(false);
    line_writes(0u, w8(0x12u, false), 5u);
    line_writes(1u, w8(0x34u, true), 6u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 2u, ev, 4u), 2u);
    CHECK_EQ(ev[0].flags, RXU_EV_FRAMING);
    CHECK_EQ(ev[0].byte, 0x12u);
    CHECK_EQ(ev[1].flags, 0u);
    CHECK_EQ(r.framing, 1u);
}

TEST_CASE(parity_is_checked_for_every_byte_value_in_8e2)
{
    rxu_ev_t ev[1];

    for (unsigned v = 0; v < 256u; ++v) {
        const bool right = even_bit((uint8_t)v);

        fresh(true);
        line_writes(0u, w9((uint8_t)v, right, true), 1u);
        CHECK_EQ(rxu_ring_take(&r, words, stamps, 1u, ev, 1u), 1u);
        CHECK_EQ(ev[0].byte, v);
        CHECK_EQ(ev[0].flags, 0u);
        CHECK_EQ(r.parity, 0u);

        fresh(true);
        line_writes(0u, w9((uint8_t)v, !right, true), 1u);
        CHECK_EQ(rxu_ring_take(&r, words, stamps, 1u, ev, 1u), 1u);
        CHECK_EQ(ev[0].byte, v);
        CHECK_EQ(ev[0].flags, RXU_EV_PARITY);
        CHECK_EQ(r.parity, 1u);
    }
}

TEST_CASE(parity_and_framing_together_count_each)
{
    rxu_ev_t ev[1];

    fresh(true);
    line_writes(0u, w9(0x01u, false, false), 1u);   /* 1 one, parity 0: odd */
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 1u, ev, 1u), 1u);
    CHECK_EQ(ev[0].flags, RXU_EV_PARITY | RXU_EV_FRAMING);
    CHECK_EQ(r.parity, 1u);
    CHECK_EQ(r.framing, 1u);
}

TEST_CASE(the_tail_goes_round_the_end_of_the_ring)
{
    rxu_ev_t ev[8];

    fresh(false);
    /* The reader at 2044; the line wrote 2044 to 2047 and 0 to 3. */
    r.tail = 2044u;
    for (unsigned i = 0; i < 8u; ++i) {
        line_writes(2044u + i, w8((uint8_t)(0xA0u + i), true), 7000u + i);
    }
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 4u, ev, 8u), 8u);
    for (unsigned i = 0; i < 8u; ++i) {
        CHECK_EQ(ev[i].byte, 0xA0u + i);
        CHECK_EQ(ev[i].stamp_us, 7000u + i);
    }
    CHECK_EQ(r.tail, 4u);
    CHECK_EQ(r.laps, 0u);
    /* The one before the tail was read; the ring holds nothing else. */
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        CHECK_EQ(words[i], RXU_RING_EMPTY);
    }
}

TEST_CASE(a_read_with_less_room_than_there_is_takes_the_rest_next)
{
    rxu_ev_t ev[3];

    fresh(false);
    for (unsigned i = 0; i < 7u; ++i) {
        line_writes(i, w8((uint8_t)(i + 1u), true), i);
    }
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 7u, ev, 3u), 3u);
    CHECK_EQ(ev[2].byte, 3u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 7u, ev, 3u), 3u);
    CHECK_EQ(ev[0].byte, 4u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 7u, ev, 3u), 1u);
    CHECK_EQ(ev[0].byte, 7u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 7u, ev, 0u), 0u);
}

TEST_CASE(a_ring_the_line_filled_ahead_of_the_reader_is_a_lap)
{
    static rxu_ev_t ev[8];

    fresh(false);
    /* The reader at 0 has read nothing for a whole ring: the line wrote every
     * entry up to the one before the tail (2047) and is on its stamp. */
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        line_writes(i, w8((uint8_t)i, true), 100u + i);
    }
    /* Head 2047: entry 2047's word is in, its stamp not yet. */
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 2047u, ev, 8u), 0u);
    CHECK_EQ(r.laps, 1u);
    CHECK_EQ(r.tail, 2047u);
    /* All the entries but the one in progress are given up. */
    CHECK(words[0] == RXU_RING_EMPTY);
    CHECK(words[2046] == RXU_RING_EMPTY);
    CHECK(words[2047] != RXU_RING_EMPTY);
    /* The line finishes entry 2047 and writes two more; the first byte after
     * the loss says so. */
    stamps[2047] = 9000u;
    line_writes(0u, w8(0x77u, true), 9001u);
    line_writes(1u, w8(0x78u, true), 9002u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 2u, ev, 8u), 3u);
    CHECK_EQ(ev[0].byte, 0xFFu);            /* 2047 & 0xFF */
    CHECK_EQ(ev[0].flags, RXU_EV_LOST);
    CHECK_EQ(ev[1].byte, 0x77u);
    CHECK_EQ(ev[1].flags, 0u);
    CHECK_EQ(r.laps, 1u);
    CHECK(!r.lost);
}

TEST_CASE(an_entry_the_lap_recovery_cleared_after_the_line_wrote_it_is_lost_not_0xff)
{
    static rxu_ev_t ev[8];

    fresh(false);
    /* The recovery cleared entries 0 and 1 after the line wrote them: the
     * line passed the head it was read at.  Entry 2 is intact. */
    stamps[2] = 300u;
    words[2] = w8(0x42u, true);
    stamps[3] = 400u;
    words[3] = w8(0x43u, true);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 4u, ev, 8u), 2u);
    CHECK_EQ(ev[0].byte, 0x42u);
    CHECK_EQ(ev[0].flags, RXU_EV_LOST);
    CHECK_EQ(ev[1].byte, 0x43u);
    CHECK_EQ(ev[1].flags, 0u);
    CHECK_EQ(r.tail, 4u);
    /* Nothing but cleared entries: no byte, the loss kept for the next. */
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 6u, ev, 8u), 0u);
    CHECK(r.lost);
    CHECK_EQ(r.tail, 6u);
    stamps[6] = 500u;
    words[6] = w8(0x44u, true);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 7u, ev, 8u), 1u);
    CHECK_EQ(ev[0].flags, RXU_EV_LOST);
}

TEST_CASE(a_lap_with_nothing_complete_keeps_its_loss_for_the_next_byte)
{
    rxu_ev_t ev[2];

    fresh(false);
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        line_writes(i, w8(0x11u, true), i);
    }
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, ev, 2u), 0u);
    CHECK(r.lost);
    CHECK_EQ(r.laps, 1u);
    /* Another read before a byte arrives is no second lap. */
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, ev, 2u), 0u);
    CHECK_EQ(r.laps, 1u);
    stamps[0] = 55u;
    words[0] = w8(0x22u, true);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 1u, ev, 2u), 1u);
    CHECK_EQ(ev[0].flags, RXU_EV_LOST);
}

TEST_CASE(arguments_that_are_missing_read_nothing)
{
    rxu_ev_t ev[1];

    fresh(false);
    CHECK_EQ(rxu_ring_take(NULL, words, stamps, 0u, ev, 1u), 0u);
    CHECK_EQ(rxu_ring_take(&r, NULL, stamps, 0u, ev, 1u), 0u);
    CHECK_EQ(rxu_ring_take(&r, words, NULL, 0u, ev, 1u), 0u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, NULL, 1u), 0u);
    rxu_ring_init(NULL, false, words);
    r.tail = 7u;
    rxu_ring_init(&r, false, NULL);       /* no ring to empty */
    CHECK_EQ(r.tail, 0u);
    /* A head past the ring is taken modulo its size. */
    line_writes(0u, w8(0x42u, true), 3u);
    for (unsigned i = 0; i < RXU_RING_ENTRIES; ++i) {
        if (i != 0u) {
            words[i] = RXU_RING_EMPTY;
        }
    }
    CHECK_EQ(rxu_ring_take(&r, words, stamps, RXU_RING_ENTRIES + 1u, ev, 1u),
             1u);
    CHECK_EQ(ev[0].byte, 0x42u);
}

int main(void)
{
    RUN(a_new_reader_has_an_empty_ring_and_reads_nothing);
    RUN(an_8n1_word_is_a_byte_with_its_stamp);
    RUN(a_low_stop_bit_is_a_framing_error_and_counted);
    RUN(parity_is_checked_for_every_byte_value_in_8e2);
    RUN(parity_and_framing_together_count_each);
    RUN(the_tail_goes_round_the_end_of_the_ring);
    RUN(a_read_with_less_room_than_there_is_takes_the_rest_next);
    RUN(a_ring_the_line_filled_ahead_of_the_reader_is_a_lap);
    RUN(an_entry_the_lap_recovery_cleared_after_the_line_wrote_it_is_lost_not_0xff);
    RUN(a_lap_with_nothing_complete_keeps_its_loss_for_the_next_byte);
    RUN(arguments_that_are_missing_read_nothing);
    return test_summary("rxu_ring");
}
