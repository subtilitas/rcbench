/**
 * @file
 * @brief The receiver bus interface (rxbus.h) and the S.BUS decoder behind it
 *         (rxbus_sbus.c): timeouts, character times and names per bus, the
 *         setting's AUTO value, frames at the gap, the failsafe and frame-lost
 *         flags, the newest frame's bytes, the counters and the resync.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rxbus_set.h"
#include "sumd.h"

TEST_CASE(the_silence_timeouts_are_per_bus_in_ms)
{
    CHECK_EQ(rxbus_silent_ms(RXBUS_SBUS), 100u);
    CHECK_EQ(rxbus_silent_ms(RXBUS_IBUS), 100u);
    CHECK_EQ(rxbus_silent_ms(RXBUS_SUMD), 100u);
    CHECK_EQ(rxbus_silent_ms(RXBUS_SRXL2), 100u);
    CHECK_EQ(rxbus_silent_ms(RXBUS_CRSF), 250u);
    CHECK_EQ(rxbus_silent_ms(RXBUS_EXBUS), 200u);
    CHECK_EQ(rxbus_silent_ms(RXBUS_EXBUS_FAST), 200u);
    CHECK_EQ(rxbus_silent_ms((rxbus_id_t)RXBUS_COUNT), 100u);
}

TEST_CASE(a_character_takes_its_bits_over_the_baud_rounded_up)
{
    CHECK_EQ(rxbus_char_us(RXBUS_SBUS), 120u);
    CHECK_EQ(rxbus_char_us(RXBUS_IBUS), 87u);
    CHECK_EQ(rxbus_char_us(RXBUS_CRSF), 25u);
    CHECK_EQ(rxbus_char_us(RXBUS_EXBUS_FAST), 40u);
    CHECK_EQ(rxbus_char_us((rxbus_id_t)RXBUS_COUNT), 0u);
}

TEST_CASE(the_gap_and_the_tail_label_follow_the_bus)
{
    /* The gaps are the decoders' own. */
    CHECK_EQ(rxbus_gap_us(RXBUS_SBUS), (uint32_t)SBUS_GAP_US);
    CHECK_EQ(rxbus_gap_us(RXBUS_SUMD), (uint32_t)SUMD_GAP_US);
    CHECK_EQ(rxbus_gap_us(RXBUS_CRSF), 0u);
    CHECK_EQ(rxbus_gap_us((rxbus_id_t)RXBUS_COUNT), 0u);
    CHECK(!rxbus_tail_is_crc(RXBUS_SBUS));
    CHECK(rxbus_tail_is_crc(RXBUS_SUMD));
    CHECK(!rxbus_tail_is_crc((rxbus_id_t)RXBUS_COUNT));
    CHECK(rxbus_digital(RXBUS_SBUS));
    CHECK(!rxbus_digital(RXBUS_SUMD));
    CHECK(!rxbus_digital((rxbus_id_t)RXBUS_COUNT));
    for (unsigned id = 0u; id <= (unsigned)RXBUS_COUNT; ++id) {
        CHECK_EQ(rxbus_on_iomcu((rxbus_id_t)id),
                 id == (unsigned)RXBUS_SUMD || id == (unsigned)RXBUS_CRSF);
    }
    CHECK(rxbus_has_link(RXBUS_CRSF));
    CHECK(!rxbus_has_link(RXBUS_SBUS));
    CHECK(!rxbus_has_link(RXBUS_SUMD));
    CHECK(!rxbus_has_link((rxbus_id_t)RXBUS_COUNT));
    CHECK(rxbus_tail_is_crc(RXBUS_CRSF));
}

TEST_CASE(names_and_the_auto_choice)
{
    CHECK(strcmp(rxbus_name(RXBUS_SBUS), "S.BUS") == 0);
    CHECK(strcmp(rxbus_name((rxbus_id_t)RXBUS_COUNT), "?") == 0);
    CHECK(strcmp(rxbus_name(RXBUS_SUMD), "SUMD") == 0);
    CHECK(strcmp(rxbus_name(RXBUS_EXBUS), "EX125") == 0);
    CHECK(strcmp(rxbus_name(RXBUS_EXBUS_FAST), "EX250") == 0);
    CHECK(rxbus_decoded(RXBUS_EXBUS));
    CHECK(rxbus_decoded(RXBUS_EXBUS_FAST));
    CHECK(rxbus_decoded(RXBUS_SBUS));
    CHECK(rxbus_decoded(RXBUS_SUMD));
    CHECK(rxbus_decoded(RXBUS_CRSF));
    CHECK(!rxbus_decoded(RXBUS_SRXL2));
    CHECK(!rxbus_decoded((rxbus_id_t)RXBUS_COUNT));
    /* AUTO and a bus nobody decodes open S.BUS; a decoded bus is itself. */
    CHECK_EQ(rxbus_resolve(RXBUS_CHOICE_AUTO), RXBUS_SBUS);
    CHECK_EQ(rxbus_resolve(1u), RXBUS_SBUS);
    CHECK_EQ(rxbus_resolve(2u), RXBUS_SBUS);   /* iBUS: no decoder */
    CHECK_EQ(rxbus_resolve(3u), RXBUS_SUMD);
    CHECK_EQ(rxbus_resolve(4u), RXBUS_CRSF);
    CHECK_EQ(rxbus_resolve(5u), RXBUS_SBUS);   /* SRXL2: no decoder */
    CHECK_EQ(rxbus_resolve(6u), RXBUS_EXBUS);
    CHECK_EQ(rxbus_resolve(7u), RXBUS_EXBUS_FAST);
    CHECK_EQ(rxbus_resolve(99u), RXBUS_SBUS);
}

/* Feeds one frame from @p at_us; returns the frames it completed. */
static unsigned feed_frame(rxbus_t *b, uint32_t at_us, const uint8_t *raw,
                           rxbus_frame_t *out)
{
    unsigned n = 0u;

    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        if (b->ops->byte(b, raw[i], at_us + i * 120u, out)) {
            ++n;
        }
    }
    return n;
}

TEST_CASE(a_frame_comes_out_in_microseconds_with_its_flags)
{
    rxbus_sbus_t s;
    rxbus_t *b = rxbus_sbus_init(&s);
    sbus_frame_t f;
    uint8_t raw[SBUS_FRAME_BYTES];
    rxbus_frame_t out = { .n = 0 };
    uint8_t got[RXBUS_RAW_MAX];

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = sbus_from_us(SBUS_SCALE_FUTABA, (uint16_t)(1000u + 50u * i));
    }
    f.ch17 = true;
    f.failsafe = true;
    CHECK(sbus_encode(&f, raw));
    CHECK_EQ(b->id, RXBUS_SBUS);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
    CHECK_EQ(feed_frame(b, 1000u, raw, &out), 1u);
    CHECK_EQ(out.n, 16u);
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        CHECK_EQ(out.us[i], sbus_to_us(SBUS_SCALE_FUTABA, f.channel[i]));
    }
    CHECK(out.ch17 && !out.ch18);
    CHECK(out.failsafe && !out.frame_lost);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), SBUS_FRAME_BYTES);
    CHECK_EQ(memcmp(got, raw, SBUS_FRAME_BYTES), 0);
    /* A short buffer takes what fits. */
    CHECK_EQ(b->ops->raw(b, got, 4u), 4u);
}

/*
 * Pins: the S.BUS decoder reads counts in the scale it was given, from the
 * next frame on, and keeps the bus's own count beside the pulse.  The
 * counts are those a transmitter at 988, 1500 and 2012us gave three
 * receivers.
 */
TEST_CASE(the_sbus_decoder_reads_counts_in_the_scale_chosen)
{
    static const uint16_t cnt[3][3] = { { 205, 1024, 1841 },
                                        { 172, 992, 1811 },
                                        { 171, 1023, 1874 } };
    static const uint16_t want[3][3] = { { 988, 1500, 2011 },
                                         { 988, 1500, 2012 },
                                         { 988, 1500, 2012 } };
    rxbus_sbus_t s;
    rxbus_t *b = rxbus_sbus_init(&s);
    rxbus_frame_t out = { .n = 0 };
    uint32_t t = 1000u;

    for (unsigned sc = 0; sc < 3u; ++sc) {
        sbus_frame_t f;
        uint8_t raw[SBUS_FRAME_BYTES];

        rxbus_sbus_scale(&s, sc);
        memset(&f, 0, sizeof(f));
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            f.channel[i] = cnt[sc][i % 3u];
        }
        CHECK(sbus_encode(&f, raw));
        CHECK_EQ(feed_frame(b, t, raw, &out), 1u);
        t += 20000u;
        CHECK(out.has_raw);
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            CHECK_EQ(out.raw[i], cnt[sc][i % 3u]);
            CHECK_EQ(out.us[i], want[sc][i % 3u]);
        }
    }
    /* A value past the table is the default; NULL is ignored. */
    rxbus_sbus_scale(&s, (unsigned)SBUS_SCALE_COUNT);
    CHECK_EQ(s.scale, (unsigned)SBUS_SCALE_DEFAULT);
    rxbus_sbus_scale(&s, 7u);
    CHECK_EQ(s.scale, (unsigned)SBUS_SCALE_DEFAULT);
    rxbus_sbus_scale(&s, (unsigned)SBUS_SCALE_COUNT - 1u);
    CHECK_EQ(s.scale, (unsigned)SBUS_SCALE_COUNT - 1u);
    rxbus_sbus_scale(NULL, 1u);
    /* A reset keeps the choice; a new bus starts on the default. */
    rxbus_sbus_scale(&s, 2u);
    b->ops->reset(b);
    CHECK_EQ(s.scale, 2u);
    (void)rxbus_sbus_init(&s);
    CHECK_EQ(s.scale, 0u);
    {
        rxbus_set_t set;

        rxbus_set_init(&set);
        rxbus_set_sbus_scale(&set, 1u);
        CHECK_EQ(set.sbus.scale, 1u);
        rxbus_set_sbus_scale(NULL, 1u);
    }
}

TEST_CASE(the_gap_at_2000us_is_the_frame_boundary)
{
    rxbus_sbus_t s;
    rxbus_t *b = rxbus_sbus_init(&s);
    sbus_frame_t f;
    uint8_t raw[SBUS_FRAME_BYTES];
    rxbus_frame_t out = { .n = 0 };
    rxbus_stats_t st;

    memset(&f, 0, sizeof(f));
    CHECK(sbus_encode(&f, raw));
    /* Half a frame, a gap of 1999us (not a boundary), the rest: the frame
     * is whole.  A gap of 2000us drops the half. */
    for (unsigned i = 0; i < 10u; ++i) {
        CHECK(!b->ops->byte(b, raw[i], 100u + i * 120u, &out));
    }
    {
        const uint32_t t = 100u + 9u * 120u + 1999u;
        unsigned n = 0u;

        for (unsigned i = 10u; i < SBUS_FRAME_BYTES; ++i) {
            n += b->ops->byte(b, raw[i], t + (i - 10u) * 120u, &out) ? 1u : 0u;
        }
        CHECK_EQ(n, 1u);
    }
    b->ops->reset(b);
    for (unsigned i = 0; i < 10u; ++i) {
        CHECK(!b->ops->byte(b, raw[i], 100u + i * 120u, &out));
    }
    {
        const uint32_t t = 100u + 9u * 120u + 2000u;
        unsigned n = 0u;

        for (unsigned i = 10u; i < SBUS_FRAME_BYTES; ++i) {
            n += b->ops->byte(b, raw[i], t + (i - 10u) * 120u, &out) ? 1u : 0u;
        }
        CHECK_EQ(n, 0u);
    }
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK(st.resyncs >= 1u);
}

TEST_CASE(a_wrong_tail_is_counted_and_the_clock_wraps_without_a_split)
{
    rxbus_sbus_t s;
    rxbus_t *b = rxbus_sbus_init(&s);
    sbus_frame_t f;
    uint8_t raw[SBUS_FRAME_BYTES];
    rxbus_frame_t out = { .n = 0 };
    rxbus_stats_t st;

    memset(&f, 0, sizeof(f));
    CHECK(sbus_encode(&f, raw));
    /* The 32-bit microsecond clock wraps inside the frame. */
    CHECK_EQ(feed_frame(b, 0xFFFFFFFFu - 1000u, raw, &out), 1u);
    raw[SBUS_FRAME_BYTES - 1u] = 0x55u;
    CHECK_EQ(feed_frame(b, 50000u, raw, &out), 0u);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 1u);
    CHECK_EQ(st.bad_tail, 1u);
}

TEST_CASE(resync_forgets_the_half_frame_and_reset_the_counters)
{
    rxbus_sbus_t s;
    rxbus_t *b = rxbus_sbus_init(&s);
    sbus_frame_t f;
    uint8_t raw[SBUS_FRAME_BYTES];
    rxbus_frame_t out = { .n = 0 };
    rxbus_stats_t st;
    uint8_t got[RXBUS_RAW_MAX];

    memset(&f, 0, sizeof(f));
    CHECK(sbus_encode(&f, raw));
    CHECK_EQ(feed_frame(b, 1000u, raw, &out), 1u);
    for (unsigned i = 0; i < 10u; ++i) {
        (void)b->ops->byte(b, raw[i], 20000u + i * 120u, &out);
    }
    b->ops->resync(b);
    /* The rest of that frame is no frame. */
    {
        unsigned n = 0u;

        for (unsigned i = 10u; i < SBUS_FRAME_BYTES; ++i) {
            n += b->ops->byte(b, raw[i], 21200u + (i - 10u) * 120u, &out)
                     ? 1u : 0u;
        }
        CHECK_EQ(n, 0u);
    }
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 1u);
    b->ops->reset(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
    CHECK(rxbus_sbus_init(NULL) == NULL);
}

TEST_CASE(the_view_gives_the_screen_its_s_bus_types)
{
    rxbus_sbus_t s;
    rxbus_t *b = rxbus_sbus_init(&s);
    sbus_frame_t f, back;
    sbus_decoder_t dec;
    uint8_t raw[SBUS_FRAME_BYTES], got[SBUS_FRAME_BYTES];
    rxbus_frame_t out = { .n = 0 };

    memset(&f, 0, sizeof(f));
    f.channel[3] = 1234u;
    f.frame_lost = true;
    CHECK(sbus_encode(&f, raw));
    CHECK_EQ(rxbus_sbus_view(&s, &back, &dec, got), 0u);
    CHECK_EQ(feed_frame(b, 1000u, raw, &out), 1u);
    CHECK_EQ(rxbus_sbus_view(&s, &back, &dec, got), SBUS_FRAME_BYTES);
    CHECK_EQ(back.channel[3], 1234u);
    CHECK(back.frame_lost);
    CHECK_EQ(dec.frames, 1u);
    CHECK_EQ(memcmp(got, raw, SBUS_FRAME_BYTES), 0);
    CHECK_EQ(rxbus_sbus_view(NULL, &back, &dec, got), 0u);
}

TEST_CASE(the_sumd_adapter_reports_flags_counters_raw_bytes_and_resyncs)
{
    rxbus_sumd_t s;
    rxbus_t *b = rxbus_sumd_init(&s);
    sumd_frame_t f;
    uint8_t w[SUMD_FRAME_MAX];
    uint8_t got[RXBUS_RAW_MAX];
    rxbus_frame_t out = { .n = 0 };
    rxbus_stats_t st;
    size_t n;
    unsigned frames = 0u;

    CHECK(rxbus_sumd_init(NULL) == NULL);
    CHECK_EQ(b->id, RXBUS_SUMD);
    memset(&f, 0, sizeof(f));
    f.n = 20u;
    f.failsafe = true;
    for (unsigned i = 0; i < 20u; ++i) {
        f.value[i] = sumd_from_us((uint16_t)(900u + 60u * i));
    }
    n = sumd_encode(&f, w, sizeof(w));
    CHECK_EQ(n, 45u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
    for (size_t i = 0; i < n; ++i) {
        frames += b->ops->byte(b, w[i], 1000u + (uint32_t)i * 87u, &out) ? 1u
                                                                         : 0u;
    }
    CHECK_EQ(frames, 1u);
    /* 20 channels: the first 16 are shown, in microseconds. */
    CHECK_EQ(out.n, 16u);
    CHECK_EQ(out.us[0], 900u);
    CHECK_EQ(out.us[15], 1800u);
    CHECK(out.failsafe && !out.frame_lost && !out.ch17 && !out.ch18);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), n);
    CHECK_EQ(memcmp(got, w, n), 0);
    CHECK_EQ(b->ops->raw(b, got, 6u), 6u);
    /* A resync forgets the half frame: the rest of it is no frame. */
    for (size_t i = 0; i < 10u; ++i) {
        (void)b->ops->byte(b, w[i], 50000u + (uint32_t)i * 87u, &out);
    }
    b->ops->resync(b);
    frames = 0u;
    for (size_t i = 10u; i < n; ++i) {
        frames += b->ops->byte(b, w[i], 51000u + (uint32_t)i * 87u, &out) ? 1u
                                                                          : 0u;
    }
    CHECK_EQ(frames, 0u);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 1u);
    CHECK(st.resyncs > 0u);
    w[7] ^= 0x40u;
    for (size_t i = 0; i < n; ++i) {
        (void)b->ops->byte(b, w[i], 90000u + (uint32_t)i * 87u, &out);
    }
    b->ops->stats(b, &st);
    CHECK_EQ(st.bad_tail, 1u);
    b->ops->reset(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(st.bad_tail, 0u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
}

/* The wire bytes of an RC frame of 16 channels at 1000 + 50 i us. */
static size_t crsf_wire(uint8_t *w, size_t cap)
{
    uint16_t t[CRSF_CHANNELS];
    uint8_t pay[CRSF_RC_PAYLOAD];

    for (unsigned i = 0; i < CRSF_CHANNELS; ++i) {
        t[i] = crsf_from_us((uint16_t)(1000u + 50u * i));
    }
    crsf_pack_channels(t, pay);
    return crsf_encode(CRSF_TYPE_RC, pay, sizeof(pay), w, cap);
}

TEST_CASE(the_crsf_adapter_reports_rc_frames_without_a_failsafe_flag)
{
    rxbus_crsf_t s;
    rxbus_t *b = rxbus_crsf_init(&s);
    uint8_t w[CRSF_FRAME_MAX];
    uint8_t got[RXBUS_RAW_MAX];
    rxbus_frame_t out = { .n = 0 };
    rxbus_stats_t st;
    rxbus_link_t link;
    uint32_t seq = 0u;
    size_t n = crsf_wire(w, sizeof(w));
    unsigned frames = 0u;

    CHECK(rxbus_crsf_init(NULL) == NULL);
    CHECK_EQ(b->id, RXBUS_CRSF);
    CHECK_EQ(n, 26u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
    for (size_t i = 0; i < n; ++i) {
        frames += b->ops->byte(b, w[i], 1000u + (uint32_t)i * 25u, &out) ? 1u
                                                                         : 0u;
    }
    CHECK_EQ(frames, 1u);
    CHECK_EQ(out.n, 16u);
    for (unsigned i = 0; i < 16u; ++i) {
        const unsigned want = 1000u + 50u * i;

        CHECK(out.us[i] + 1u >= want && out.us[i] <= want + 1u);
    }
    CHECK(!out.failsafe && !out.frame_lost && !out.ch17 && !out.ch18);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), n);
    CHECK_EQ(memcmp(got, w, n), 0);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 1u);
    CHECK_EQ(st.resyncs, 0u);
    CHECK(!b->ops->link(b, &link, &seq));   /* no link statistics yet */
    b->ops->resync(b);
    b->ops->reset(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
}

TEST_CASE(crsf_link_statistics_are_kept_and_numbered_and_not_aged_by_the_bus)
{
    rxbus_crsf_t s;
    rxbus_t *b = rxbus_crsf_init(&s);
    const uint8_t pay[CRSF_LINK_PAYLOAD] = { 62u, 0u, 97u, 10u, 0u, 2u, 3u,
                                             60u, 96u, 0xFEu };
    uint8_t w[CRSF_FRAME_MAX];
    rxbus_frame_t out;
    rxbus_stats_t st;
    rxbus_link_t link;
    uint32_t seq = 77u;
    const size_t n = crsf_encode(CRSF_TYPE_LINK_STATS, pay, sizeof(pay), w,
                                 sizeof(w));

    memset(&link, 0, sizeof(link));
    CHECK(!b->ops->link(b, &link, &seq));
    CHECK_EQ(seq, 0u);
    for (int round = 1; round <= 2; ++round) {
        for (size_t i = 0; i < n; ++i) {
            /* A link statistics frame is no RC frame: nothing is reported. */
            CHECK(!b->ops->byte(b, w[i], 5000u + (uint32_t)i * 25u, &out));
        }
        CHECK(b->ops->link(b, &link, &seq));
        CHECK_EQ(seq, (uint32_t)round);
    }
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(link.rssi_dbm, -62);
    CHECK_EQ(link.lq, 97u);
    CHECK_EQ(link.snr, 10);
    /* Whatever stamp the next bytes carry, the report stays: the caller ages
     * it on its own clock. */
    (void)b->ops->byte(b, 0x00u, 5000u + 4000000000u, &out);
    CHECK(b->ops->link(b, &link, &seq));
    CHECK_EQ(seq, 2u);
    b->ops->reset(b);
    CHECK(!b->ops->link(b, &link, &seq));
    CHECK_EQ(seq, 0u);
}

TEST_CASE(the_exbus_adapters_report_channel_packets_and_ignore_requests)
{
    rxbus_exbus_t s;
    rxbus_exbus_t f;
    rxbus_t *b = rxbus_exbus_init(&s, RXBUS_EXBUS);
    rxbus_t *bf = rxbus_exbus_init(&f, RXBUS_EXBUS_FAST);
    uint16_t counts[20];
    uint8_t w[EXBUS_LEN_MAX];
    uint8_t req[EXBUS_LEN_MAX];
    uint8_t got[RXBUS_RAW_MAX];
    rxbus_frame_t out = { .n = 0 };
    rxbus_stats_t st;
    size_t n;
    size_t m;
    unsigned frames = 0u;

    CHECK(rxbus_exbus_init(NULL, RXBUS_EXBUS) == NULL);
    CHECK_EQ(b->id, RXBUS_EXBUS);
    CHECK_EQ(bf->id, RXBUS_EXBUS_FAST);
    CHECK_EQ(rxbus_exbus_init(&s, RXBUS_SBUS)->id, RXBUS_EXBUS);
    for (unsigned i = 0; i < 20u; ++i) {
        counts[i] = exbus_from_us((uint16_t)(1000u + 50u * i));
    }
    n = exbus_encode_channels(EXBUS_KIND_NO_ANSWER, 5u, counts, 20u, w,
                              sizeof(w));
    m = exbus_encode(EXBUS_HEAD_REQUEST, EXBUS_KIND_ANSWER, 5u,
                     EXBUS_ID_TELEMETRY, NULL, 0u, req, sizeof(req));
    CHECK_EQ(n, 48u);
    CHECK_EQ(m, 8u);
    /* a request is a valid packet and is no channel frame */
    for (size_t i = 0; i < m; ++i) {
        CHECK(!b->ops->byte(b, req[i], 100u + (uint32_t)i * 80u, &out));
    }
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
    for (size_t i = 0; i < n; ++i) {
        frames += b->ops->byte(b, w[i], 1000u + (uint32_t)i * 80u, &out) ? 1u
                                                                         : 0u;
    }
    CHECK_EQ(frames, 1u);
    /* 20 channels: the first 16 are shown, in microseconds. */
    CHECK_EQ(out.n, 16u);
    CHECK_EQ(out.us[0], 1000u);
    CHECK_EQ(out.us[15], 1750u);
    CHECK(!out.failsafe && !out.frame_lost && !out.ch17 && !out.ch18);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), n);
    CHECK_EQ(memcmp(got, w, n), 0);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 1u);
    CHECK_EQ(st.resyncs, 0u);
    /* a wrong CRC is counted and gives no frame */
    w[10] ^= 0x01u;
    for (size_t i = 0; i < n; ++i) {
        CHECK(!bf->ops->byte(bf, w[i], 5000u + (uint32_t)i * 40u, &out));
    }
    bf->ops->stats(bf, &st);
    CHECK_EQ(st.bad_tail, 1u);
    CHECK_EQ(st.frames, 0u);
    b->ops->resync(b);
    b->ops->reset(b);
    b->ops->stats(b, &st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(b->ops->raw(b, got, sizeof(got)), 0u);
    CHECK(b->ops->link == NULL);
}

int main(void)
{
    RUN(the_silence_timeouts_are_per_bus_in_ms);
    RUN(a_character_takes_its_bits_over_the_baud_rounded_up);
    RUN(the_gap_and_the_tail_label_follow_the_bus);
    RUN(names_and_the_auto_choice);
    RUN(a_frame_comes_out_in_microseconds_with_its_flags);
    RUN(the_sbus_decoder_reads_counts_in_the_scale_chosen);
    RUN(the_gap_at_2000us_is_the_frame_boundary);
    RUN(a_wrong_tail_is_counted_and_the_clock_wraps_without_a_split);
    RUN(resync_forgets_the_half_frame_and_reset_the_counters);
    RUN(the_view_gives_the_screen_its_s_bus_types);
    RUN(the_sumd_adapter_reports_flags_counters_raw_bytes_and_resyncs);
    RUN(the_crsf_adapter_reports_rc_frames_without_a_failsafe_flag);
    RUN(crsf_link_statistics_are_kept_and_numbered_and_not_aged_by_the_bus);
    RUN(the_exbus_adapters_report_channel_packets_and_ignore_requests);
    return test_summary("rxbus");
}
