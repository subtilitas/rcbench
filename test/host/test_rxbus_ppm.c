/**
 * @file
 * @brief The PPM (pulse-position modulation) sum signal behind the receiver bus
 *         interface (rxbus_ppm.c): the bus's table row, the pairing of the edge
 *         bytes, the frame's channels, the raw view as widths, the counters,
 *         the resync and the count of frames cut by it, and the reset.
 *
 * The edges are built here from slot widths, a mark and a sync slot; the
 * decoder's own rules are protocols/ppmin's tests.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rxbus_set.h"

#define MARK 300u
#define SYNC 9000u

/* One edge as the two bytes the line carries: the interval's low byte, then
 * its bits 8 to 14 with the level in bit 7. */
static void edge_bytes(uint8_t *at, bool level, unsigned delta)
{
    at[0] = (uint8_t)(delta & 0xFFu);
    at[1] = (uint8_t)(((delta >> 8) & 0x7Fu) | (level ? 0x80u : 0u));
}

/* A run of frames of @p n channels, each channel @p w_us wide, as edges: a
 * first rise, then for every slot and the sync slot a fall after the mark and
 * a rise after the rest.  Returns the bytes written. */
static size_t stream(uint8_t *out, unsigned frames, unsigned n, unsigned w_us,
                     bool first)
{
    size_t at = 0u;

    if (first) {
        edge_bytes(out, true, 32767u);
        at = 2u;
    }
    for (unsigned f = 0u; f < frames; ++f) {
        for (unsigned i = 0u; i <= n; ++i) {
            const unsigned slot = i < n ? w_us : SYNC;

            edge_bytes(out + at, false, MARK);
            edge_bytes(out + at + 2u, true, slot - MARK);
            at += 4u;
        }
    }
    return at;
}

/* Feeds bytes; returns the frames that came out and keeps the last. */
static unsigned feed(rxbus_t *b, const uint8_t *d, size_t n, rxbus_frame_t *last)
{
    unsigned got = 0u;

    for (size_t i = 0u; i < n; ++i) {
        rxbus_frame_t f;

        if (b->ops->byte(b, d[i], 12345u, &f)) {
            ++got;
            *last = f;
        }
    }
    return got;
}

static uint8_t g_buf[1024];

TEST_CASE(the_ppm_row_has_no_characters_no_failsafe_and_the_100ms_silence)
{
    CHECK_EQ((unsigned)RXBUS_PPM, 7u);
    CHECK_EQ((unsigned)RXBUS_COUNT, 8u);
    CHECK(strcmp(rxbus_name(RXBUS_PPM), "PPM") == 0);
    CHECK(rxbus_decoded(RXBUS_PPM));
    CHECK_EQ(rxbus_silent_ms(RXBUS_PPM), 100u);
    CHECK_EQ(rxbus_char_us(RXBUS_PPM), 0u);
    CHECK_EQ(rxbus_gap_us(RXBUS_PPM), 0u);
    CHECK(!rxbus_tail_is_crc(RXBUS_PPM));
    CHECK(!rxbus_digital(RXBUS_PPM));
    CHECK(!rxbus_has_link(RXBUS_PPM));
    CHECK_EQ(rxbus_resolve(8u), RXBUS_PPM);
    CHECK_EQ(rxbus_resolve(9u), RXBUS_SBUS);
}

TEST_CASE(a_stream_of_8_channels_is_shown_from_the_third_frame)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    unsigned got;
    const size_t n = stream(g_buf, 6u, 8u, 1500u, true);

    CHECK(b != NULL);
    CHECK_EQ(b->id, RXBUS_PPM);
    memset(&f, 0, sizeof(f));
    got = feed(b, g_buf, n, &f);
    /* 6 frames, the last one's confirming edge is in the stream; 2 frames
     * lock the count, so the first shown is the 3rd. */
    CHECK_EQ(got, 3u);
    CHECK_EQ(f.n, 8u);
    for (unsigned i = 0u; i < 8u; ++i) {
        CHECK_EQ(f.us[i], 1500u);
    }
    CHECK_EQ(f.us[8], 0u);
    CHECK(!f.failsafe && !f.frame_lost && !f.ch17 && !f.ch18 && !f.has_raw);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, got);
    CHECK_EQ(st.resyncs, 0u);
    CHECK_EQ(st.bad_tail, 0u);
    CHECK_EQ(st.cut, 0u);
}

TEST_CASE(sixteen_channels_and_the_widths_of_a_frame_are_kept_in_the_raw_view)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    uint8_t raw[RXBUS_RAW_MAX];
    unsigned len;
    size_t n = stream(g_buf, 5u, 16u, 1000u, true);

    CHECK_EQ(b->ops->raw(b, raw, sizeof(raw)), 0u);
    CHECK(feed(b, g_buf, n, &f) >= 1u);
    CHECK_EQ(f.n, 16u);
    CHECK_EQ(f.us[15], 1000u);
    len = b->ops->raw(b, raw, sizeof(raw));
    CHECK_EQ(len, 37u);
    /* 16 slots, the sync slot, the mark, the polarity: 2 bytes each, low
     * byte first, and 1 byte for the polarity. */
    CHECK_EQ(raw[0] | (raw[1] << 8), 1000);
    CHECK_EQ(raw[30] | (raw[31] << 8), 1000);
    CHECK_EQ(raw[32] | (raw[33] << 8), (int)SYNC);
    CHECK_EQ(raw[34] | (raw[35] << 8), (int)MARK);
    CHECK_EQ(raw[36], 0u);                 /* the mark is the high level */
    /* A short buffer takes the first bytes only. */
    CHECK_EQ(b->ops->raw(b, raw, 4u), 4u);
}

TEST_CASE(a_negative_signal_reports_its_polarity_in_the_raw_view)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    uint8_t raw[RXBUS_RAW_MAX];
    size_t n = 0u;

    /* The same slots with the levels swapped: the mark is the low level. */
    edge_bytes(g_buf, false, 32767u);
    n = 2u;
    for (unsigned fr = 0u; fr < 5u; ++fr) {
        for (unsigned i = 0u; i <= 4u; ++i) {
            const unsigned slot = i < 4u ? 1200u : SYNC;

            edge_bytes(g_buf + n, true, MARK);
            edge_bytes(g_buf + n + 2u, false, slot - MARK);
            n += 4u;
        }
    }
    CHECK(feed(b, g_buf, n, &f) >= 1u);
    CHECK_EQ(f.n, 4u);
    CHECK_EQ(f.us[0], 1200u);
    CHECK_EQ(b->ops->raw(b, raw, sizeof(raw)), 13u);
    CHECK_EQ(raw[12], 1u);
}

TEST_CASE(the_first_byte_of_an_edge_waits_for_the_second)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    size_t n = stream(g_buf, 5u, 8u, 1500u, true);
    unsigned got = 0u;

    /* Feeding one byte, then the rest in one call, is the same stream. */
    CHECK(!b->ops->byte(b, g_buf[0], 0u, &f));
    got += feed(b, g_buf + 1u, n - 1u, &f);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, got);
    CHECK(got >= 1u);
    /* A NULL frame pointer is allowed when no frame completes. */
    CHECK(!b->ops->byte(b, 0u, 0u, NULL));
}

TEST_CASE(a_resync_drops_a_half_edge_and_counts_the_frame_it_cut)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    size_t n = stream(g_buf, 4u, 8u, 1500u, true);

    /* Nothing in progress: a resync cuts no frame. */
    b->ops->resync(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.cut, 0u);
    /* Half way into the stream: a frame is in progress. */
    (void)feed(b, g_buf, n / 2u + 1u, &f);          /* an odd count: half an edge */
    b->ops->resync(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.cut, 1u);
    /* The half edge is gone: the next byte starts an edge. */
    edge_bytes(g_buf, true, 500u);
    CHECK(!b->ops->byte(b, g_buf[0], 0u, &f));
    CHECK(!b->ops->byte(b, g_buf[1], 0u, &f));
    /* The frame is already dropped: a second resync cuts none. */
    b->ops->resync(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.cut, 1u);
}

TEST_CASE(a_resync_after_the_first_sync_slot_cuts_the_frame_that_has_not_begun_and_counts_it)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    size_t n = 0u;

    /* A reference edge, one short slot to set the first rise, then a sync
     * slot of 3300us: its closing rise is noted and not yet confirmed. */
    edge_bytes(g_buf, true, 32767u);
    edge_bytes(g_buf + 2u, false, MARK);
    edge_bytes(g_buf + 4u, true, 900u);
    edge_bytes(g_buf + 6u, false, MARK);
    edge_bytes(g_buf + 8u, true, 3000u);
    n = 10u;
    CHECK_EQ(feed(b, g_buf, n, &f), 0u);
    b->ops->resync(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.cut, 1u);
}

TEST_CASE(a_frame_that_completes_with_no_frame_pointer_is_counted_and_kept)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_stats_t st;
    uint8_t raw[RXBUS_RAW_MAX];
    const size_t n = stream(g_buf, 5u, 8u, 1500u, true);
    unsigned got = 0u;

    for (size_t i = 0u; i < n; ++i) {
        got += b->ops->byte(b, g_buf[i], 0u, NULL) ? 1u : 0u;
    }
    b->ops->stats(b, &st);
    CHECK(got >= 1u);
    CHECK_EQ(st.frames, got);
    CHECK_EQ(b->ops->raw(b, raw, sizeof(raw)), 21u);
}

TEST_CASE(the_sync_slot_of_the_longest_gap_reads_back_in_the_raw_view)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    uint8_t raw[RXBUS_RAW_MAX];
    size_t n = 2u;

    /* Frames of 4 channels whose sync slot is cut at 32767us on the way in:
     * two intervals of 32767us make a slot of 65534us, the most there is. */
    edge_bytes(g_buf, true, 32767u);
    for (unsigned fr = 0u; fr < 5u; ++fr) {
        for (unsigned i = 0u; i < 4u; ++i) {
            edge_bytes(g_buf + n, false, MARK);
            edge_bytes(g_buf + n + 2u, true, 1000u - MARK);
            n += 4u;
        }
        edge_bytes(g_buf + n, false, 32767u);
        edge_bytes(g_buf + n + 2u, true, 32767u);
        n += 4u;
    }
    CHECK(feed(b, g_buf, n, &f) >= 1u);
    CHECK_EQ(b->ops->raw(b, raw, sizeof(raw)), 13u);
    CHECK_EQ(raw[8] | (raw[9] << 8), 65534);
}

TEST_CASE(a_stream_after_a_resync_is_decoded_again)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    size_t n = stream(g_buf, 6u, 8u, 1500u, true);
    unsigned before;
    unsigned after;

    (void)feed(b, g_buf, n, &f);
    b->ops->stats(b, &st);
    before = (unsigned)st.frames;
    b->ops->resync(b);
    n = stream(g_buf, 4u, 8u, 1500u, true);
    after = feed(b, g_buf, n, &f);
    b->ops->stats(b, &st);
    /* The lock on 8 channels is kept: the frame after the next sync shows. */
    CHECK(after >= 1u);
    CHECK_EQ(st.frames, before + after);
    CHECK_EQ(f.n, 8u);
}

TEST_CASE(bad_slots_and_glitches_reach_the_two_counters)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    size_t n = 0u;

    edge_bytes(g_buf, true, 32767u);
    n = 2u;
    /* A frame whose slot is 3000us... no: 2500us, between the two ranges,
     * and one whose edge is 5us after the one before it. */
    edge_bytes(g_buf + n, false, MARK);
    edge_bytes(g_buf + n + 2u, true, 2500u - MARK);
    n += 4u;
    edge_bytes(g_buf + n, false, MARK);
    edge_bytes(g_buf + n + 2u, true, 5u);
    n += 4u;
    edge_bytes(g_buf + n, false, MARK);
    edge_bytes(g_buf + n + 2u, true, SYNC - MARK);
    n += 4u;
    edge_bytes(g_buf + n, false, MARK);
    n += 2u;
    (void)feed(b, g_buf, n, &f);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK(st.resyncs + st.bad_tail >= 1u);
}

TEST_CASE(reset_clears_the_counters_the_half_edge_and_the_raw_view)
{
    rxbus_ppm_t p;
    rxbus_t *b = rxbus_ppm_init(&p);
    rxbus_frame_t f;
    rxbus_stats_t st;
    uint8_t raw[RXBUS_RAW_MAX];
    size_t n = stream(g_buf, 6u, 8u, 1500u, true);

    (void)feed(b, g_buf, n, &f);
    b->ops->resync(b);
    CHECK(!b->ops->byte(b, 1u, 0u, &f));            /* a half edge */
    b->ops->reset(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(st.cut, 0u);
    CHECK_EQ(b->ops->raw(b, raw, sizeof(raw)), 0u);
    /* The next byte is a low byte again, not a high one. */
    n = stream(g_buf, 6u, 8u, 1500u, true);
    CHECK(feed(b, g_buf, n, &f) >= 1u);
}

TEST_CASE(the_set_holds_the_ppm_bus_and_init_refuses_null)
{
    rxbus_set_t set;

    CHECK(rxbus_ppm_init(NULL) == NULL);
    rxbus_set_init(&set);
    CHECK(rxbus_set_get(&set, RXBUS_PPM) == &set.ppm.base);
    CHECK_EQ(rxbus_set_get(&set, RXBUS_PPM)->id, RXBUS_PPM);
    CHECK(rxbus_set_get(&set, RXBUS_PPM)->ops->link == NULL);
}

int main(void)
{
    RUN(the_ppm_row_has_no_characters_no_failsafe_and_the_100ms_silence);
    RUN(a_stream_of_8_channels_is_shown_from_the_third_frame);
    RUN(sixteen_channels_and_the_widths_of_a_frame_are_kept_in_the_raw_view);
    RUN(a_negative_signal_reports_its_polarity_in_the_raw_view);
    RUN(the_first_byte_of_an_edge_waits_for_the_second);
    RUN(a_resync_drops_a_half_edge_and_counts_the_frame_it_cut);
    RUN(a_resync_after_the_first_sync_slot_cuts_the_frame_that_has_not_begun_and_counts_it);
    RUN(a_frame_that_completes_with_no_frame_pointer_is_counted_and_kept);
    RUN(the_sync_slot_of_the_longest_gap_reads_back_in_the_raw_view);
    RUN(a_stream_after_a_resync_is_decoded_again);
    RUN(bad_slots_and_glitches_reach_the_two_counters);
    RUN(reset_clears_the_counters_the_half_edge_and_the_raw_view);
    RUN(the_set_holds_the_ppm_bus_and_init_refuses_null);
    return test_summary("rxbus_ppm");
}
