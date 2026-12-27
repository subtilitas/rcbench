/**
 * @file
 * @brief The reader of the receiver line's DMA (direct memory access) ring
 *         (protocols/rxuart/rxu_ring.c), on rings the test fills the way the
 *         two channels do: the word channel first, then the stamp channel, the
 *         stamp channel's write position the head.
 *
 * Under test: the bits of a word for 8N1 and 8E2; the parity of every byte
 * value with the parity bit right and wrong; a low stop bit; the tail across
 * the end of the ring; the head at 0 with the tail behind it; a ring the line
 * has written right round ahead of the reader (the lap): the reader jumps to
 * the head, writes nothing into the ring and reports the loss once;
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
    memset(stamps, 0, sizeof(stamps));
    rxu_ring_init(&r, nine, stamps);
}

/* The line wrote entry @p at: the word, then the stamp. */
static void line_writes(uint32_t at, uint32_t word, uint32_t stamp)
{
    words[at & (RXU_RING_ENTRIES - 1u)] = word;
    stamps[at & (RXU_RING_ENTRIES - 1u)] = stamp;
}

TEST_CASE(a_new_reader_reads_nothing_and_writes_nothing)
{
    rxu_ev_t ev[4];

    fresh(false);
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
    /* The reader leaves the ring as it is, and a second read finds nothing. */
    CHECK_EQ(words[0], w8(0xA5u, true));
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

/* The line writes @p n entries from @p at on, the stamps 1000 + 87 * i. */
static void line_writes_run(uint32_t at, unsigned n, uint32_t first_stamp)
{
    for (unsigned i = 0; i < n; ++i) {
        line_writes(at + i, w8((uint8_t)(at + i), true), first_stamp + 87u * i);
    }
}

TEST_CASE(a_ring_written_right_round_is_a_lap_the_reader_jumps_to_the_head)
{
    static rxu_ev_t ev[8];

    fresh(false);
    /* The reader at 0 has read nothing for a whole ring: the line wrote every
     * entry, and is on its 2049th: the head is 1 and entry 0 is its. */
    line_writes_run(0u, RXU_RING_ENTRIES, 100u);
    line_writes(0u, w8(0x55u, true), 500000u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 1u, ev, 8u), 0u);
    CHECK_EQ(r.laps, 1u);
    CHECK_EQ(r.lost_entries, RXU_RING_ENTRIES);
    CHECK_EQ(r.tail, 1u);
    /* The ring is not written. */
    CHECK_EQ(words[0], w8(0x55u, true));
    CHECK_EQ(words[7], w8(7u, true));
    /* It is reported once. */
    CHECK(rxu_ring_take_lost(&r));
    CHECK(!rxu_ring_take_lost(&r));
    /* What the line writes after the jump is read, in order, with no mark of
     * its own and no second lap. */
    line_writes(1u, w8(0x77u, true), 500100u);
    line_writes(2u, w8(0x78u, true), 500200u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 3u, ev, 8u), 2u);
    CHECK_EQ(ev[0].byte, 0x77u);
    CHECK_EQ(ev[0].flags, 0u);
    CHECK_EQ(ev[1].byte, 0x78u);
    CHECK_EQ(r.laps, 1u);
}

TEST_CASE(a_ring_written_exactly_round_is_given_up_too)
{
    static rxu_ev_t ev[8];

    fresh(false);
    /* 2048 entries written, none overwritten twice: the head is back at 0. */
    line_writes_run(0u, RXU_RING_ENTRIES, 100u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, ev, 8u), 0u);
    CHECK_EQ(r.laps, 1u);
    CHECK(rxu_ring_take_lost(&r));
}

TEST_CASE(a_lap_found_at_a_read_with_a_byte_after_it_in_the_ring_reads_that_byte_next)
{
    static rxu_ev_t ev[8];

    fresh(false);
    line_writes_run(0u, RXU_RING_ENTRIES, 100u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, ev, 8u), 0u);
    CHECK(rxu_ring_take_lost(&r));
    line_writes(0u, w8(0x42u, true), 900000u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 1u, ev, 8u), 1u);
    CHECK_EQ(ev[0].byte, 0x42u);
    CHECK_EQ(ev[0].stamp_us, 900000u);
    CHECK(!rxu_ring_take_lost(&r));
}

TEST_CASE(entries_short_of_a_lap_are_all_read_up_to_2047)
{
    static rxu_ev_t ev[RXU_RING_ENTRIES];

    fresh(false);
    /* 2047 entries written: the slot before the tail is untouched. */
    line_writes_run(0u, RXU_RING_ENTRIES - 1u, 100u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, RXU_RING_ENTRIES - 1u, ev,
                           RXU_RING_ENTRIES),
             RXU_RING_ENTRIES - 1u);
    CHECK_EQ(r.laps, 0u);
    CHECK(!rxu_ring_take_lost(&r));
    CHECK_EQ(ev[2046].byte, (uint8_t)2046u);
}

TEST_CASE(a_lap_after_a_partial_read_is_found_by_the_last_stamp_read)
{
    static rxu_ev_t ev[8];

    fresh(false);
    line_writes_run(0u, 10u, 100u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 10u, ev, 8u), 8u);
    /* Two entries are left; the line then writes the whole ring over. */
    line_writes_run(10u, RXU_RING_ENTRIES, 200000u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 10u, ev, 8u), 0u);
    CHECK_EQ(r.laps, 1u);
}

TEST_CASE(a_skip_gives_up_what_waits_counts_it_exactly_and_reports_one_loss)
{
    static rxu_ev_t ev[8];

    fresh(false);
    line_writes_run(0u, 5u, 100u);
    rxu_ring_skip(&r, stamps, 5u);
    CHECK_EQ(r.lost_entries, 5u);
    CHECK_EQ(r.tail, 5u);
    CHECK(rxu_ring_take_lost(&r));
    CHECK(!rxu_ring_take_lost(&r));
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 5u, ev, 8u), 0u);
    line_writes(5u, w8(0x66u, true), 7000u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 6u, ev, 8u), 1u);
    CHECK_EQ(ev[0].byte, 0x66u);
    rxu_ring_skip(NULL, stamps, 0u);
    rxu_ring_skip(&r, NULL, 0u);
}

TEST_CASE(arguments_that_are_missing_read_nothing)
{
    rxu_ev_t ev[1];

    fresh(false);
    CHECK_EQ(rxu_ring_take(NULL, words, stamps, 0u, ev, 1u), 0u);
    CHECK_EQ(rxu_ring_take(&r, NULL, stamps, 0u, ev, 1u), 0u);
    CHECK_EQ(rxu_ring_take(&r, words, NULL, 0u, ev, 1u), 0u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, 0u, NULL, 1u), 0u);
    rxu_ring_init(NULL, false, stamps);
    CHECK(!rxu_ring_take_lost(NULL));
    r.tail = 7u;
    rxu_ring_init(&r, false, NULL);       /* the stamps are taken as 0 */
    CHECK_EQ(r.tail, 0u);
    /* A head past the ring is taken modulo its size. */
    line_writes(0u, w8(0x42u, true), 3u);
    CHECK_EQ(rxu_ring_take(&r, words, stamps, RXU_RING_ENTRIES + 1u, ev, 1u),
             1u);
    CHECK_EQ(ev[0].byte, 0x42u);
}

int main(void)
{
    RUN(a_new_reader_reads_nothing_and_writes_nothing);
    RUN(an_8n1_word_is_a_byte_with_its_stamp);
    RUN(a_low_stop_bit_is_a_framing_error_and_counted);
    RUN(parity_is_checked_for_every_byte_value_in_8e2);
    RUN(parity_and_framing_together_count_each);
    RUN(the_tail_goes_round_the_end_of_the_ring);
    RUN(a_read_with_less_room_than_there_is_takes_the_rest_next);
    RUN(a_ring_written_right_round_is_a_lap_the_reader_jumps_to_the_head);
    RUN(a_ring_written_exactly_round_is_given_up_too);
    RUN(a_lap_found_at_a_read_with_a_byte_after_it_in_the_ring_reads_that_byte_next);
    RUN(entries_short_of_a_lap_are_all_read_up_to_2047);
    RUN(a_lap_after_a_partial_read_is_found_by_the_last_stamp_read);
    RUN(a_skip_gives_up_what_waits_counts_it_exactly_and_reports_one_loss);
    RUN(arguments_that_are_missing_read_nothing);
    return test_summary("rxu_ring");
}
