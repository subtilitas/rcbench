/**
 * @file
 * @brief SUMD (Graupner HoTT), fed the byte streams a receiver and a noisy line
 *         produce.
 *
 * The frame layout, the status values, the channel-word mapping and the CRC
 * function are those of the published specification; the frames below with
 * literal bytes were computed apart from this module (a bitwise CRC-16 with
 * the polynomial 0x1021 in a script), so the decoder is not held to its own
 * encoder alone.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "sumd.h"
#include "sumd_model.h"

/* 8 channels: 1500, 1100, 1900, 900, 2100 and three of 1500us; status 0x01;
 * CRC 0x17C9 computed with seed 0. */
static const uint8_t k_frame8[] = {
    0xA8, 0x01, 0x08, 0x2E, 0xE0, 0x22, 0x60, 0x3B, 0x60, 0x1C, 0x20, 0x41,
    0xA0, 0x2E, 0xE0, 0x2E, 0xE0, 0x2E, 0xE0, 0x17, 0xC9
};
/* 2 channels of 1500us, status 0x81 (failsafe); CRC 0x6E43. */
static const uint8_t k_fs2[] = {
    0xA8, 0x81, 0x02, 0x2E, 0xE0, 0x2E, 0xE0, 0x6E, 0x43
};

/* Feeds bytes 87us apart (10 bits at 115200 baud) from *t; counts frames. */
static int feed(sumd_decoder_t *d, const uint8_t *b, size_t n, uint32_t *t,
                sumd_frame_t *out)
{
    int got = 0;

    for (size_t i = 0; i < n; ++i) {
        if (sumd_decode_byte(d, b[i], *t, out)) {
            ++got;
        }
        *t += 87u;
    }
    return got;
}

TEST_CASE(the_crc_update_gives_the_xmodem_check_value)
{
    uint16_t crc = 0u;

    for (const char *p = "123456789"; *p != '\0'; ++p) {
        crc = sumd_crc16(crc, (uint8_t)*p);
    }
    CHECK_EQ(crc, 0x31C3u);
    CHECK_EQ(sumd_crc16(0u, 0x00u), 0u);
    CHECK_EQ(sumd_crc16(0xFFFFu, 0x00u), 0xE1F0u);
}

/* The table against the steps: every register with every high byte's index, and
 * 65536 registers with a byte of their own. */
TEST_CASE(the_crc_table_equals_the_polynomial_step_by_step)
{
    unsigned wrong = 0u;

    for (unsigned c = 0u; c < 65536u; ++c) {
        const uint8_t v = (uint8_t)(c * 167u + (c >> 7));

        wrong += sumd_crc16((uint16_t)c, v) != sumd_model_crc((uint16_t)c, v);
        wrong += sumd_crc16((uint16_t)(c & 0xFFu), (uint8_t)(c >> 8))
                 != sumd_model_crc((uint16_t)(c & 0xFFu), (uint8_t)(c >> 8));
    }
    CHECK_EQ(wrong, 0u);
}

/* 2,000,000 bytes of streams that stress the search: the same frames at the
 * same bytes, and the same counters. */
TEST_CASE(the_decoder_equals_its_description_on_streams_that_look_like_frames)
{
    static sumd_decoder_t d;
    static sumd_model_t m;
    sumd_noise_t s = { .rnd = 7u };
    unsigned wrong = 0u;

    sumd_decoder_reset(&d);
    memset(&m, 0, sizeof(m));
    for (unsigned i = 0u; i < 2000000u; ++i) {
        const uint8_t b = sumd_noise_next(&s);
        sumd_frame_t x, y;
        bool gx, gy;

        if (sumd_noise_roll(&s, 5000u) == 0u) {
            d.len = 0u;                 /* rxbus_sumd.c's resync */
            m.len = 0u;
        }
        gx = sumd_decode_byte(&d, b, s.us, &x);
        gy = sumd_model_byte(&m, b, s.us, &y);
        wrong += gx != gy || d.len != m.len;
        if (gx && gy) {
            wrong += x.n != y.n || x.failsafe != y.failsafe
                     || memcmp(x.value, y.value, sizeof(x.value)) != 0
                     || d.last_len != m.last_len
                     || memcmp(d.last, m.last, m.last_len) != 0;
        }
    }
    CHECK_EQ(wrong, 0u);
    CHECK_EQ(d.frames, m.frames);
    CHECK_EQ(d.resyncs, m.resyncs);
    CHECK_EQ(d.bad_crc, m.bad_crc);
    CHECK(m.frames > 10000u);
    CHECK(m.bad_crc > 10000u);
}

TEST_CASE(a_published_frame_decodes_to_its_channels)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 1000u;

    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_frame8, sizeof(k_frame8), &t, &f), 1);
    CHECK_EQ(f.n, 8u);
    CHECK(!f.failsafe);
    CHECK_EQ(sumd_to_us(f.value[0]), 1500u);
    CHECK_EQ(sumd_to_us(f.value[1]), 1100u);
    CHECK_EQ(sumd_to_us(f.value[2]), 1900u);
    CHECK_EQ(sumd_to_us(f.value[3]), 900u);
    CHECK_EQ(sumd_to_us(f.value[4]), 2100u);
    CHECK_EQ(d.frames, 1u);
    CHECK_EQ(d.bad_crc, 0u);
    CHECK_EQ(d.resyncs, 0u);
    /* The frame's bytes are kept for the raw view. */
    CHECK_EQ(d.last_len, sizeof(k_frame8));
    CHECK_EQ(memcmp(d.last, k_frame8, sizeof(k_frame8)), 0);
    CHECK_EQ(d.len, 0u);
}

TEST_CASE(status_81_is_the_failsafe_flag_and_other_statuses_are_refused)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;
    uint8_t bad[sizeof(k_fs2)];

    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_fs2, sizeof(k_fs2), &t, &f), 1);
    CHECK(f.failsafe);
    CHECK_EQ(f.n, 2u);
    /* Status 0x00, 0x02, 0x80 and 0xFF are not frames, whatever the CRC. */
    for (unsigned s = 0u; s < 256u; ++s) {
        sumd_frame_t e;
        sumd_frame_t g;

        if (s == SUMD_STATUS_LIVE || s == SUMD_STATUS_FAILSAFE) {
            continue;
        }
        memset(&e, 0, sizeof(e));
        e.n = 2u;
        sumd_decoder_reset(&d);
        CHECK_EQ(sumd_encode(&e, bad, sizeof(bad)), sizeof(bad));
        bad[1] = (uint8_t)s;
        {
            /* recompute the CRC so only the status is wrong */
            uint16_t crc = 0u;

            for (unsigned i = 0u; i + 2u < sizeof(bad); ++i) {
                crc = sumd_crc16(crc, bad[i]);
            }
            bad[sizeof(bad) - 2u] = (uint8_t)(crc >> 8);
            bad[sizeof(bad) - 1u] = (uint8_t)(crc & 0xFFu);
        }
        t = 0u;
        CHECK_EQ(feed(&d, bad, sizeof(bad), &t, &g), 0);
        CHECK_EQ(d.frames, 0u);
    }
}

TEST_CASE(the_channel_count_is_held_to_2_to_32)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint8_t w[SUMD_FRAME_MAX];
    sumd_frame_t e;
    uint32_t t = 0u;
    size_t n;

    /* 2 and 32 channels, the two limits, decode. */
    for (unsigned c = 2u; c <= 32u; c += 30u) {
        memset(&e, 0, sizeof(e));
        e.n = (uint8_t)c;
        for (unsigned i = 0u; i < c; ++i) {
            e.value[i] = (uint16_t)(0x1C20u + i * 100u);
        }
        n = sumd_encode(&e, w, sizeof(w));
        CHECK_EQ(n, 3u + 2u * c + 2u);
        sumd_decoder_reset(&d);
        CHECK_EQ(feed(&d, w, n, &t, &f), 1);
        CHECK_EQ(f.n, c);
        for (unsigned i = 0u; i < c; ++i) {
            CHECK_EQ(f.value[i], e.value[i]);
        }
    }
    CHECK_EQ(n, (size_t)SUMD_FRAME_MAX);
    /* 1 and 33 are refused by the encoder and by the decoder. */
    e.n = 1u;
    CHECK_EQ(sumd_encode(&e, w, sizeof(w)), 0u);
    e.n = 33u;
    CHECK_EQ(sumd_encode(&e, w, sizeof(w)), 0u);
    sumd_decoder_reset(&d);
    {
        const uint8_t one[] = { 0xA8, 0x01, 0x01, 0x2E, 0xE0, 0x00, 0x00 };
        const uint8_t many[] = { 0xA8, 0x01, 33u };

        CHECK_EQ(feed(&d, one, sizeof(one), &t, &f), 0);
        CHECK_EQ(feed(&d, many, sizeof(many), &t, &f), 0);
    }
    CHECK_EQ(d.frames, 0u);
}

TEST_CASE(the_extremes_of_the_channel_word_map_to_microseconds)
{
    CHECK_EQ(sumd_to_us(0u), 0u);
    CHECK_EQ(sumd_to_us(3u), 0u);
    CHECK_EQ(sumd_to_us(4u), 1u);
    CHECK_EQ(sumd_to_us(65535u), 8192u);
    CHECK_EQ(sumd_from_us(1500u), 12000u);
    CHECK_EQ(sumd_from_us(8191u), 65528u);
    CHECK_EQ(sumd_from_us(8192u), 65535u);
    CHECK_EQ(sumd_from_us(65535u), 65535u);
    for (unsigned us = 0u; us <= 8191u; ++us) {
        CHECK_EQ(sumd_to_us(sumd_from_us((uint16_t)us)), us);
    }
}

TEST_CASE(a_wrong_crc_is_counted_and_nothing_comes_out)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint8_t w[sizeof(k_frame8)];
    uint32_t t = 0u;

    for (unsigned bit = 0u; bit < sizeof(w) * 8u; ++bit) {
        memcpy(w, k_frame8, sizeof(w));
        w[bit / 8u] ^= (uint8_t)(1u << (bit % 8u));
        sumd_decoder_reset(&d);
        t = 0u;
        CHECK_EQ(feed(&d, w, sizeof(w), &t, &f), 0);
        CHECK_EQ(d.frames, 0u);
    }
    /* A flipped data bit is a wrong CRC, counted once. */
    memcpy(w, k_frame8, sizeof(w));
    w[5] ^= 0x01u;
    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, sizeof(w), &t, &f), 0);
    CHECK_EQ(d.bad_crc, 1u);
}

TEST_CASE(a_truncated_frame_is_dropped_at_the_gap_and_the_next_one_decodes)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;

    sumd_decoder_reset(&d);
    (void)feed(&d, k_frame8, 12u, &t, &f);
    CHECK_EQ(d.len, 12u);
    /* 999us after the last byte: still the same frame.  1000us: dropped. */
    {
        uint32_t t2 = t - 87u + (SUMD_GAP_US - 1u);
        CHECK_EQ(feed(&d, k_frame8 + 12, sizeof(k_frame8) - 12u, &t2, &f), 1);
    }
    CHECK_EQ(d.frames, 1u);

    sumd_decoder_reset(&d);
    t = 0u;
    (void)feed(&d, k_frame8, 12u, &t, &f);
    {
        uint32_t t2 = t - 87u + SUMD_GAP_US;
        CHECK_EQ(feed(&d, k_frame8 + 12, sizeof(k_frame8) - 12u, &t2, &f), 0);
        CHECK_EQ(d.resyncs >= 12u, true);
        t2 += 10000u;
        CHECK_EQ(feed(&d, k_frame8, sizeof(k_frame8), &t2, &f), 1);
    }
}

TEST_CASE(garbage_between_frames_is_skipped_and_counted)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;
    const uint8_t junk[] = { 0x00, 0xFF, 0x12, 0x01, 0x81, 0xA8, 0x77 };

    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, junk, sizeof(junk), &t, &f), 0);
    t += 10000u;
    CHECK_EQ(feed(&d, k_frame8, sizeof(k_frame8), &t, &f), 1);
    CHECK_EQ(d.frames, 1u);
    CHECK(d.resyncs >= 5u);
}

TEST_CASE(a_frame_that_starts_inside_a_broken_one_is_found)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;
    /* A header with a count of 20, cut after 3 bytes of data, then a whole
     * frame with no gap: the decoder holds the cut one until its CRC fails
     * and then finds the frame inside the bytes it held. */
    uint8_t w[3u + 6u + sizeof(k_fs2)];

    w[0] = 0xA8u;
    w[1] = 0x01u;
    w[2] = 0x03u;
    memset(w + 3, 0x55, 6u);
    memcpy(w + 9, k_fs2, sizeof(k_fs2));
    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, sizeof(w), &t, &f), 1);
    CHECK(f.failsafe);
    CHECK_EQ(d.bad_crc, 1u);
}

TEST_CASE(frames_behind_a_broken_one_are_all_found_with_no_byte_in_between)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;
    /* A header of 20 channels, 6 filler bytes and 5 whole frames: the broken
     * frame needs 45 bytes, its CRC fails at the 45th, and the 4 frames
     * behind the first are held and found one byte at a time. */
    uint8_t w[3u + 6u + 5u * sizeof(k_fs2)];
    int got;

    w[0] = 0xA8u;
    w[1] = 0x01u;
    w[2] = 20u;
    memset(w + 3, 0x55, 6u);
    for (unsigned i = 0; i < 5u; ++i) {
        memcpy(w + 9u + i * sizeof(k_fs2), k_fs2, sizeof(k_fs2));
    }
    sumd_decoder_reset(&d);
    got = feed(&d, w, sizeof(w), &t, &f);
    CHECK_EQ(got, 5);
    CHECK_EQ(d.frames, 5u);
    CHECK_EQ(d.bad_crc, 1u);
    CHECK_EQ(d.len, 0u);
}

TEST_CASE(the_clock_wraps_inside_a_frame_without_a_split)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0xFFFFFFFFu - 500u;

    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_frame8, sizeof(k_frame8), &t, &f), 1);
    CHECK(t < 5000u);
}

TEST_CASE(the_seed_is_settable_and_a_wrong_one_rejects_every_frame)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;

    sumd_decoder_reset(&d);
    CHECK_EQ(d.seed, (uint16_t)SUMD_CRC_SEED);
    sumd_decoder_seed(&d, 0xFFFFu);
    CHECK_EQ(feed(&d, k_frame8, sizeof(k_frame8), &t, &f), 0);
    CHECK_EQ(d.frames, 0u);
    CHECK_EQ(d.bad_crc, 1u);
    sumd_decoder_seed(&d, 0u);
    t += 10000u;
    CHECK_EQ(feed(&d, k_frame8, sizeof(k_frame8), &t, &f), 1);
    sumd_decoder_seed(NULL, 1u);
}

TEST_CASE(the_encoder_refuses_what_it_cannot_write_and_round_trips)
{
    sumd_frame_t e;
    sumd_frame_t g;
    sumd_decoder_t d;
    uint8_t w[SUMD_FRAME_MAX];
    uint8_t keep[SUMD_FRAME_MAX];
    uint32_t t = 0u;

    memset(&e, 0, sizeof(e));
    e.n = 4u;
    e.failsafe = true;
    e.value[0] = 0u;
    e.value[1] = 65535u;
    e.value[2] = 12000u;
    e.value[3] = 1u;
    memset(w, 0xEE, sizeof(w));
    memcpy(keep, w, sizeof(w));
    CHECK_EQ(sumd_encode(&e, w, 12u), 0u);   /* 3 + 8 + 2 = 13 needed */
    CHECK_EQ(memcmp(w, keep, sizeof(w)), 0);
    CHECK_EQ(sumd_encode(NULL, w, sizeof(w)), 0u);
    CHECK_EQ(sumd_encode(&e, NULL, sizeof(w)), 0u);
    CHECK_EQ(sumd_encode(&e, w, 13u), 13u);
    sumd_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, 13u, &t, &g), 1);
    CHECK(g.failsafe);
    CHECK_EQ(g.n, 4u);
    CHECK_EQ(g.value[1], 65535u);
    CHECK_EQ(g.value[3], 1u);
    CHECK(!sumd_decode_byte(NULL, 0u, 0u, &g));
    sumd_decoder_reset(NULL);
    /* the encoder's own bytes match the published frame */
    memset(&e, 0, sizeof(e));
    e.n = 2u;
    e.failsafe = true;
    e.value[0] = 12000u;
    e.value[1] = 12000u;
    CHECK_EQ(sumd_encode(&e, w, sizeof(w)), sizeof(k_fs2));
    CHECK_EQ(memcmp(w, k_fs2, sizeof(k_fs2)), 0);
}

TEST_CASE(a_stream_of_frames_at_10ms_is_a_stream_of_frames)
{
    sumd_decoder_t d;
    sumd_frame_t f;
    uint32_t t = 0u;
    int got = 0;

    sumd_decoder_reset(&d);
    for (unsigned i = 0u; i < 100u; ++i) {
        got += feed(&d, k_frame8, sizeof(k_frame8), &t, &f);
        t += 10000u;
    }
    CHECK_EQ(got, 100);
    CHECK_EQ(d.frames, 100u);
    CHECK_EQ(d.resyncs, 0u);
}

int main(void)
{
    RUN(the_crc_update_gives_the_xmodem_check_value);
    RUN(the_crc_table_equals_the_polynomial_step_by_step);
    RUN(the_decoder_equals_its_description_on_streams_that_look_like_frames);
    RUN(a_published_frame_decodes_to_its_channels);
    RUN(status_81_is_the_failsafe_flag_and_other_statuses_are_refused);
    RUN(the_channel_count_is_held_to_2_to_32);
    RUN(the_extremes_of_the_channel_word_map_to_microseconds);
    RUN(a_wrong_crc_is_counted_and_nothing_comes_out);
    RUN(a_truncated_frame_is_dropped_at_the_gap_and_the_next_one_decodes);
    RUN(garbage_between_frames_is_skipped_and_counted);
    RUN(a_frame_that_starts_inside_a_broken_one_is_found);
    RUN(frames_behind_a_broken_one_are_all_found_with_no_byte_in_between);
    RUN(the_clock_wraps_inside_a_frame_without_a_split);
    RUN(the_seed_is_settable_and_a_wrong_one_rejects_every_frame);
    RUN(the_encoder_refuses_what_it_cannot_write_and_round_trips);
    RUN(a_stream_of_frames_at_10ms_is_a_stream_of_frames);
    return test_summary("sumd");
}
