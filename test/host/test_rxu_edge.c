/**
 * @file
 * @brief The edge reader of the PPM (pulse-position modulation) line
 *         (protocols/rxuart/rxu_edge.c), on rings the test fills the way the
 *         two DMA (direct memory access) channels do: the word channel first
 *         (bit 0 the level after the edge), then the stamp channel, the stamp
 *         channel's write position the head.
 *
 * Under test: the 2 bytes of an edge (interval low byte, then the high 7 bits
 * with the level in bit 7), both with the edge's stamp; the first edge's
 * interval; the cut at 32767us; the stamps across the timer's wrap; the tail
 * across the end of the ring; only whole edges read (an odd room is used as the
 * even number below it, a room under 2 reads nothing and keeps nothing); a
 * ring written right round (the lap) and a loss the ring reader counted: the
 * next edge has no edge before it and the loss is reported once; a loss after
 * a read with room for 3, a burst closed between two reads, and room from 1 to
 * 7 with a burst close, each leaving every record of whole edges that decodes
 * from its first byte; a 16-channel frame through the burst and the
 * block queue, in records of whole edges, and the bytes decoded by
 * protocols/ppmin to the slots sent; arguments.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ppmin.h"
#include "rxu_block.h"
#include "rxu_burst.h"
#include "rxu_cfg.h"
#include "rxu_edge.h"

static uint32_t words[RXU_RING_ENTRIES];
static uint32_t stamps[RXU_RING_ENTRIES];
static rxu_ring_t r;
static rxu_edge_t e;

static void fresh(void)
{
    memset(words, 0, sizeof(words));
    memset(stamps, 0, sizeof(stamps));
    rxu_ring_init(&r, false, stamps);
    rxu_edge_init(&e);
}

/* The line wrote entry @p at: the word, then the stamp. */
static void line_writes(uint32_t at, bool level, uint32_t stamp)
{
    words[at & (RXU_RING_ENTRIES - 1u)] = level ? 1u : 0u;
    stamps[at & (RXU_RING_ENTRIES - 1u)] = stamp;
}

TEST_CASE(an_edge_is_two_bytes_the_interval_low_first_and_the_level_in_bit_7)
{
    rxu_ev_t ev[8];

    fresh();
    line_writes(0, true, 1000u);
    line_writes(1, false, 1300u);
    line_writes(2, true, 2500u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 8u), 6u);
    /* The first edge has no edge before it: the largest interval, level high. */
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0xFFu);
    /* 300us = 0x012C, level low. */
    CHECK_EQ(ev[2].byte, 0x2Cu);
    CHECK_EQ(ev[3].byte, 0x01u);
    /* 1200us = 0x04B0, level high. */
    CHECK_EQ(ev[4].byte, 0xB0u);
    CHECK_EQ(ev[5].byte, 0x84u);
    for (unsigned i = 0; i < 6u; ++i) {
        CHECK_EQ(ev[i].stamp_us, i < 2u ? 1000u : i < 4u ? 1300u : 2500u);
        CHECK_EQ(ev[i].flags, 0u);
    }
    CHECK_EQ(r.tail, 3u);
    CHECK_EQ(r.last_stamp, 2500u);
    /* Nothing more waits. */
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 8u), 0u);
    CHECK(!rxu_ring_take_lost(&r));
}

TEST_CASE(an_interval_past_32767us_is_cut_to_it)
{
    rxu_ev_t ev[8];

    fresh();
    line_writes(0, false, 100u);
    line_writes(1, true, 100u + 32766u);
    line_writes(2, false, 100u + 32766u + 32767u);
    line_writes(3, true, 100u + 32766u + 32767u + 32768u);
    line_writes(4, false, 100u + 32766u + 32767u + 32768u + 1000000u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 5u, ev, 8u), 8u);
    /* 8 bytes fit: the first 4 edges. */
    CHECK_EQ(ev[2].byte, 0xFEu);
    CHECK_EQ(ev[3].byte, 0xFFu);        /* 32766, high */
    CHECK_EQ(ev[4].byte, 0xFFu);
    CHECK_EQ(ev[5].byte, 0x7Fu);        /* 32767, low */
    CHECK_EQ(ev[6].byte, 0xFFu);
    CHECK_EQ(ev[7].byte, 0xFFu);        /* 32768 is cut to 32767, high */
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 5u, ev, 8u), 2u);
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0x7Fu);        /* 1000000us is cut, low */
}

TEST_CASE(the_interval_is_taken_across_the_wrap_of_the_timer)
{
    rxu_ev_t ev[4];

    fresh();
    line_writes(0, true, 0xFFFFFF00u);
    line_writes(1, false, 0x00000064u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 2u, ev, 4u), 4u);
    /* 0x164 = 356us. */
    CHECK_EQ(ev[2].byte, 0x64u);
    CHECK_EQ(ev[3].byte, 0x01u);
    CHECK_EQ(ev[2].stamp_us, 0x64u);
}

TEST_CASE(the_tail_goes_round_the_end_of_the_ring)
{
    static rxu_ev_t big[2u * RXU_RING_ENTRIES];
    rxu_ev_t ev[8];
    uint32_t t = 5000u;

    fresh();
    /* Read up to entry 2045, then 4 edges across the end. */
    for (uint32_t i = 0; i < RXU_RING_ENTRIES - 2u; ++i) {
        line_writes(i, (i & 1u) != 0u, t);
        t += 100u;
    }
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, RXU_RING_ENTRIES - 2u, big,
                           2u * RXU_RING_ENTRIES),
             2u * (RXU_RING_ENTRIES - 2u));
    t -= 100u;                          /* the stamp of the last edge read */
    for (uint32_t i = 0; i < 4u; ++i) {
        t += 250u;
        line_writes(RXU_RING_ENTRIES - 2u + i, (i & 1u) == 0u, t);
    }
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 2u, ev, 8u), 8u);
    for (unsigned i = 0; i < 4u; ++i) {
        CHECK_EQ(ev[2u * i].byte, 250u);
        CHECK_EQ(ev[2u * i + 1u].byte, (i & 1u) == 0u ? 0x80u : 0x00u);
    }
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 2u, ev, 8u), 0u);
    CHECK_EQ(r.tail, 2u);
    CHECK_EQ(r.laps, 0u);
}

TEST_CASE(only_whole_edges_are_read_an_odd_room_is_used_as_the_even_number_below)
{
    rxu_ev_t ev[4];

    fresh();
    line_writes(0, true, 1000u);
    line_writes(1, false, 1500u);
    line_writes(2, true, 1800u);
    /* Room for 3: edge 0 only. */
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 3u), 2u);
    CHECK_EQ(r.tail, 1u);
    /* Room for 1 or 0: nothing, and nothing is kept. */
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 1u), 0u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 0u), 0u);
    CHECK_EQ(r.tail, 1u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 2u), 2u);
    CHECK_EQ(ev[0].byte, 0xF4u);        /* 500 = 0x01F4, low byte first */
    CHECK_EQ(ev[1].byte, 0x01u);
    CHECK_EQ(ev[0].stamp_us, 1500u);
    CHECK_EQ(ev[1].stamp_us, 1500u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 3u), 2u);
    CHECK_EQ(ev[0].byte, 0x2Cu);        /* 300 = 0x012C */
    CHECK_EQ(ev[1].byte, 0x81u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 4u), 0u);
}

TEST_CASE(a_ring_written_right_round_is_given_up_and_the_next_edge_has_no_edge_before)
{
    rxu_ev_t ev[4];

    fresh();
    line_writes(0, true, 1000u);
    line_writes(1, false, 1300u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 2u, ev, 4u), 4u);
    /* The line wrote every slot again: the stamp before the tail changed. */
    stamps[1] = 99999u;
    line_writes(2, true, 100000u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 3u, ev, 4u), 0u);
    CHECK_EQ(r.laps, 1u);
    CHECK_EQ(r.lost_entries, RXU_RING_ENTRIES);
    CHECK(rxu_ring_take_lost(&r));
    CHECK(!rxu_ring_take_lost(&r));
    line_writes(3, false, 100400u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 4u, ev, 4u), 2u);
    /* Entry 3 follows the lap: no edge before it known. */
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0x7Fu);
}

TEST_CASE(a_loss_the_ring_reader_counted_gives_the_next_edge_no_edge_before)
{
    rxu_ev_t ev[4];

    fresh();
    line_writes(0, true, 1000u);
    line_writes(1, false, 1300u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 2u, ev, 3u), 2u);
    CHECK(e.have_prev);
    /* The line lost a word somewhere: the reader gives up what waits. */
    line_writes(2, true, 1400u);
    rxu_ring_skip(&r, stamps, 3u);
    rxu_edge_lost(&e);
    CHECK(!e.have_prev);
    CHECK(rxu_ring_take_lost(&r));
    line_writes(3, false, 1900u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 4u, ev, 4u), 2u);
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0x7Fu);
    /* The next one has its interval again. */
    line_writes(4, true, 2400u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 5u, ev, 4u), 2u);
    CHECK_EQ(ev[0].byte, 0xF4u);
    CHECK_EQ(ev[1].byte, 0x81u);        /* 500us, high */
}

/* One PPM frame as edges from @p t: @p n slots of @p slot_us (a mark of
 * @p mark_us, the mark high), then a sync slot of @p sync_us.  The edges are
 * written from entry @p at on; returns the edges. */
static uint32_t write_frame(uint32_t at, uint32_t *t, const uint16_t *slot,
                            unsigned n, uint32_t sync_us, uint32_t mark_us)
{
    uint32_t k = 0;

    for (unsigned i = 0; i <= n; ++i) {
        const uint32_t us = i < n ? slot[i] : sync_us;

        line_writes(at + k++, true, *t);
        line_writes(at + k++, false, *t + mark_us);
        *t += us;
    }
    return k;
}

typedef struct {
    uint8_t len;
    uint8_t flags;
    uint32_t stamp;
    uint8_t data[RXU_REC_DATA_MAX];
} rec_t;

/* The sealed blocks' records. */
static unsigned records(rxu_block_t *blocks, rec_t *out, unsigned max)
{
    unsigned n = 0;

    for (;;) {
        uint16_t regs[RXU_BLOCK_REGS];
        uint8_t raw[RXU_BLOCK_BYTES];
        unsigned at = 0;
        uint16_t seq;

        rxu_block_seal(blocks);
        seq = rxu_block_front(blocks, regs);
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
            memcpy(out[n].data, &raw[at + RXU_REC_HEAD], raw[at]);
            at += RXU_REC_HEAD + raw[at];
            ++n;
        }
        CHECK(rxu_block_ack(blocks, seq));
    }
    return n;
}

TEST_CASE(a_16_channel_frame_is_records_of_whole_edges_that_ppmin_decodes)
{
    static rxu_block_t blocks;
    static rxu_burst_t bur;
    static rxu_ev_t ev[200];
    static rec_t rec[16];
    static uint8_t stream[512];
    uint16_t slot[16];
    uint32_t t = 10000u;
    uint32_t edges = 0;
    unsigned nrec = 0;
    unsigned bytes = 0;
    unsigned have = 0;
    unsigned shown = 0;
    ppmin_t d;
    ppmin_frame_t f;

    for (unsigned i = 0; i < 16u; ++i) {
        slot[i] = (uint16_t)(700u + 100u * i);
    }
    fresh();
    rxu_block_init(&blocks);
    rxu_burst_init(&bur, &blocks, rxu_gap_us(rxu_cfg_get(RXU_BUS_PPM)));
    /* Six frames of 16 channels, mark 300us, sync slot 3000us: 34 edges, 68
     * bytes each; a burst is a frame, as the gap after the sync slot's mark is
     * 2700us. */
    for (unsigned k = 0; k < 6u; ++k) {
        size_t got;

        edges += write_frame(edges, &t, slot, 16u, 3000u, 300u);
        got = rxu_edge_take(&e, &r, words, stamps, edges, ev, 200u);
        CHECK_EQ(got, 68u);
        for (size_t i = 0; i < got; ++i) {
            rxu_burst_byte(&bur, &ev[i]);
            stream[bytes++] = ev[i].byte;
        }
        nrec += records(&blocks, &rec[nrec], 16u - nrec);
    }
    rxu_burst_idle(&bur, t + 100000u);
    nrec += records(&blocks, &rec[nrec], 16u - nrec);
    /* A frame is a record of 56 bytes and one of 12 that continues it: whole
     * edges, so every record starts at a low byte. */
    CHECK_EQ(nrec, 12u);
    for (unsigned i = 0; i < nrec; ++i) {
        CHECK_EQ(rec[i].len, (i & 1u) == 0u ? 56u : 12u);
        CHECK_EQ(rec[i].flags & RXU_F_CONT, (i & 1u) == 0u ? 0u : RXU_F_CONT);
        CHECK(memcmp(rec[i].data, &stream[have], rec[i].len) == 0);
        have += rec[i].len;
    }
    CHECK_EQ(have, bytes);
    /* A record's stamp is its first edge's: the 28th edge of a frame for the
     * second record. */
    CHECK_EQ(rec[0].stamp, 10000u);
    /* protocols/ppmin decodes the bytes, as the pairs (interval, level). */
    ppmin_init(&d);
    for (unsigned i = 0; i + 1u < bytes; i += 2u) {
        const uint16_t delta = (uint16_t)(stream[i]
                                          | ((stream[i + 1u] & 0x7Fu) << 8));
        const bool level = (stream[i + 1u] & RXU_EDGE_LEVEL_BIT) != 0u;

        if (ppmin_edge(&d, level, delta, &f)) {
            ++shown;
            CHECK_EQ(f.n, 16u);
            for (unsigned c = 0; c < 16u; ++c) {
                CHECK_EQ(f.slot_us[c], slot[c]);
            }
            CHECK_EQ(f.mark_us, 300u);
            CHECK(!f.negative);
        }
    }
    /* The first frame is partial, the second locks the count, the 3rd to the
     * 5th are shown; the 6th's sync slot has no end in the stream. */
    CHECK_EQ(shown, 3u);
    CHECK_EQ(RXU_EDGE_DELTA_MAX, PPMIN_DELTA_MAX);
}

/* Feed the edges of the ring to a burst, taking @p max bytes a call. */
static unsigned feed(rxu_burst_t *bur, uint32_t head, size_t max)
{
    rxu_ev_t ev[8];
    unsigned total = 0;

    for (;;) {
        const size_t got = rxu_edge_take(&e, &r, words, stamps, head, ev, max);

        for (size_t i = 0; i < got; ++i) {
            rxu_burst_byte(bur, &ev[i]);
        }
        total += (unsigned)got;
        if (got == 0u) {
            return total;
        }
    }
}

TEST_CASE(a_loss_after_a_read_with_room_for_3_leaves_records_of_whole_edges)
{
    static rxu_block_t blocks;
    static rxu_burst_t bur;
    rxu_ev_t ev[3];
    static rec_t rec[4];
    unsigned n;

    fresh();
    rxu_block_init(&blocks);
    rxu_burst_init(&bur, &blocks, RXU_EDGE_GAP_US);
    /* Two edges waiting, one read with room for 3, then a loss. */
    line_writes(0, true, 1000u);
    line_writes(1, false, 1100u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 2u, ev, 3u), 2u);
    for (unsigned i = 0; i < 2u; ++i) {
        rxu_burst_byte(&bur, &ev[i]);
    }
    rxu_burst_lost(&bur);
    rxu_ring_skip(&r, stamps, 2u);
    rxu_edge_lost(&e);
    /* Two more after the loss. */
    line_writes(2, true, 5000u);
    line_writes(3, false, 5100u);
    CHECK_EQ(feed(&bur, 4u, 3u), 4u);
    rxu_burst_idle(&bur, 100000u);
    n = records(&blocks, rec, 4u);
    CHECK_EQ(n, 2u);
    CHECK_EQ(rec[0].len, 2u);
    CHECK_EQ(rec[1].len, 4u);
    CHECK_EQ(rec[1].flags & RXU_F_LOST, RXU_F_LOST);
    /* The first edge after the loss has no edge before it: 32767, high. */
    CHECK_EQ(rec[1].data[0], 0xFFu);
    CHECK_EQ(rec[1].data[1], 0xFFu);
    CHECK_EQ(rec[1].data[2], 100u);
    CHECK_EQ(rec[1].data[3], 0x00u);
}

TEST_CASE(a_burst_closed_between_two_calls_never_splits_an_edge)
{
    static rxu_block_t blocks;
    static rxu_burst_t bur;

    fresh();
    rxu_block_init(&blocks);
    rxu_burst_init(&bur, &blocks, RXU_EDGE_GAP_US);
    for (uint32_t i = 0; i < 6u; ++i) {
        line_writes(i, (i & 1u) == 0u, 1000u + 100u * i);
    }
    /* One edge a call with room for 3, the idle close between the calls. */
    for (unsigned k = 0; k < 3u; ++k) {
        rxu_ev_t ev[3];
        const size_t got = rxu_edge_take(&e, &r, words, stamps, 6u, ev, 3u);

        CHECK_EQ(got, 2u);
        for (size_t i = 0; i < got; ++i) {
            rxu_burst_byte(&bur, &ev[i]);
        }
        /* A silence longer than the gap since the last byte closes the
         * burst; the next edge starts a record at its first byte. */
        rxu_burst_idle(&bur, 1000u + 100u * k + RXU_EDGE_GAP_US);
    }
    rxu_burst_idle(&bur, 100000u);
    {
        static rec_t rec[8];
        const unsigned n = records(&blocks, rec, 8u);

        CHECK_EQ(n, 3u);
        for (unsigned i = 0; i < n; ++i) {
            CHECK_EQ(rec[i].len, 2u);
        }
        CHECK_EQ(rec[0].data[0], 0xFFu);
        CHECK_EQ(rec[1].data[0], 100u);
        CHECK_EQ(rec[1].data[1], 0x00u);
        CHECK_EQ(rec[2].data[0], 100u);
        CHECK_EQ(rec[2].data[1], 0x80u);
    }
}

TEST_CASE(odd_room_and_the_burst_close_leave_every_record_whole_edges)
{
    static rxu_block_t blocks;
    static rxu_burst_t bur;

    for (size_t max = 1; max <= 7u; ++max) {
        fresh();
        rxu_block_init(&blocks);
        rxu_burst_init(&bur, &blocks, RXU_EDGE_GAP_US);
        for (uint32_t i = 0; i < 20u; ++i) {
            line_writes(i, (i & 1u) == 0u, 1000u + 150u * i);
        }
        {
            unsigned got = feed(&bur, 20u, max);

            /* Room under 2 reads nothing; else 20 edges of 2 bytes. */
            CHECK_EQ(got, max < 2u ? 0u : 40u);
        }
        rxu_burst_idle(&bur, 100000u);
        if (max >= 2u) {
            static rec_t rec[8];
            const unsigned n = records(&blocks, rec, 8u);
            unsigned total = 0;

            for (unsigned i = 0; i < n; ++i) {
                CHECK_EQ(rec[i].len % 2u, 0u);
                total += rec[i].len;
            }
            CHECK_EQ(total, 40u);
        }
    }
}

TEST_CASE(arguments_that_are_missing_read_nothing)
{
    rxu_ev_t ev[2];

    fresh();
    line_writes(0, true, 5u);
    CHECK_EQ(rxu_edge_take(NULL, &r, words, stamps, 1u, ev, 2u), 0u);
    CHECK_EQ(rxu_edge_take(&e, NULL, words, stamps, 1u, ev, 2u), 0u);
    CHECK_EQ(rxu_edge_take(&e, &r, NULL, stamps, 1u, ev, 2u), 0u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, NULL, 1u, ev, 2u), 0u);
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 1u, NULL, 2u), 0u);
    rxu_edge_init(NULL);
    rxu_edge_lost(NULL);
    CHECK(!rxu_ring_lapped(NULL, stamps, 0u));
    CHECK(!rxu_ring_lapped(&r, NULL, 0u));
    /* The head is taken modulo the ring. */
    CHECK_EQ(rxu_edge_take(&e, &r, words, stamps, 1u + RXU_RING_ENTRIES, ev,
                           2u),
             2u);
}

int main(void)
{
    RUN(an_edge_is_two_bytes_the_interval_low_first_and_the_level_in_bit_7);
    RUN(an_interval_past_32767us_is_cut_to_it);
    RUN(the_interval_is_taken_across_the_wrap_of_the_timer);
    RUN(the_tail_goes_round_the_end_of_the_ring);
    RUN(only_whole_edges_are_read_an_odd_room_is_used_as_the_even_number_below);
    RUN(a_ring_written_right_round_is_given_up_and_the_next_edge_has_no_edge_before);
    RUN(a_loss_the_ring_reader_counted_gives_the_next_edge_no_edge_before);
    RUN(a_loss_after_a_read_with_room_for_3_leaves_records_of_whole_edges);
    RUN(a_burst_closed_between_two_calls_never_splits_an_edge);
    RUN(odd_room_and_the_burst_close_leave_every_record_whole_edges);
    RUN(a_16_channel_frame_is_records_of_whole_edges_that_ppmin_decodes);
    RUN(arguments_that_are_missing_read_nothing);
    return test_summary("rxu_edge");
}
