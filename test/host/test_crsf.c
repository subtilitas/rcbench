/**
 * @file
 * @brief CRSF, fed the byte streams a receiver and a noisy line produce.
 *
 * The CRC is held to the check value of CRC-8 with the polynomial 0xD5 and to
 * the two frames the specification prints (its type 0x32 examples, CRC 0x06
 * and 0x8E).  The RC frame and the link statistics frame below carry literal
 * bytes packed and summed apart from this module (a script), so the decoder is
 * not held to its own encoder alone.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "crsf.h"

/* 16 channels: 172, 1811, 0, 2047, then 992 (1500us), and 1500 in channel 16. */
static const uint8_t k_rc[] = {
    0xC8, 0x18, 0x16, 0xAC, 0x98, 0x38, 0x00, 0xFE, 0x0F, 0x3E, 0xF0, 0x81,
    0x0F, 0x7C, 0xE0, 0x03, 0x1F, 0xF8, 0xC0, 0x07, 0x3E, 0xF0, 0x81, 0x8F,
    0xBB, 0xAC
};
/* Link statistics: RSSI -40 and 0, LQ 100, SNR 8, antenna 0, profile 2,
 * power 3, downlink RSSI -38, LQ 99, SNR -4. */
static const uint8_t k_link[] = {
    0xC8, 0x0C, 0x14, 0x28, 0x00, 0x64, 0x08, 0x00, 0x02, 0x03, 0x26, 0x63,
    0xFC, 0x11
};

static int feed(crsf_decoder_t *d, const uint8_t *b, size_t n,
                crsf_frame_t *out)
{
    int got = 0;

    for (size_t i = 0; i < n; ++i) {
        if (crsf_decode_byte(d, b[i], out)) {
            ++got;
        }
    }
    return got;
}

TEST_CASE(the_crc_is_the_polynomial_0xd5_with_start_0)
{
    uint8_t crc = 0u;
    const uint8_t ex1[] = { 0x32, 0xEE, 0x13, 0x13, 0x01, 0x66 };
    const uint8_t ex2[] = { 0x32, 0xEE, 0x13, 0x13, 0x02, 0x12 };

    for (const char *p = "123456789"; *p != '\0'; ++p) {
        crc = crsf_crc8(crc, (uint8_t)*p);
    }
    CHECK_EQ(crc, 0xBCu);
    crc = 0u;
    for (unsigned i = 0; i < sizeof(ex1); ++i) {
        crc = crsf_crc8(crc, ex1[i]);
    }
    CHECK_EQ(crc, 0x06u);
    crc = 0u;
    for (unsigned i = 0; i < sizeof(ex2); ++i) {
        crc = crsf_crc8(crc, ex2[i]);
    }
    CHECK_EQ(crc, 0x8Eu);
    CHECK_EQ(crsf_crc8(0u, 0u), 0u);
}

/* The polynomial step by step, as the specification writes it. */
static uint8_t crc_steps(uint8_t crc, uint8_t value)
{
    crc = (uint8_t)(crc ^ value);
    for (unsigned i = 0u; i < 8u; ++i) {
        crc = (uint8_t)((crc & 0x80u) != 0u
                            ? (uint8_t)((crc << 1) ^ CRSF_CRC_POLY)
                            : (uint8_t)(crc << 1));
    }
    return crc;
}

static uint32_t g_rnd = 1u;

static uint8_t rnd8(void)
{
    g_rnd = g_rnd * 1103515245u + 12345u;
    return (uint8_t)(g_rnd >> 16);
}

/* The table against the steps: every register with every byte, and 20000 random
 * strings of 0 to 63 bytes. */
TEST_CASE(the_crc_table_equals_the_polynomial_step_by_step)
{
    unsigned wrong = 0u;

    for (unsigned c = 0u; c < 256u; ++c) {
        for (unsigned v = 0u; v < 256u; ++v) {
            wrong += crsf_crc8((uint8_t)c, (uint8_t)v)
                     != crc_steps((uint8_t)c, (uint8_t)v);
        }
    }
    CHECK_EQ(wrong, 0u);
    for (unsigned t = 0u; t < 20000u; ++t) {
        uint8_t a = 0u, b = 0u;

        for (unsigned n = rnd8() % 64u; n != 0u; --n) {
            const uint8_t v = rnd8();

            a = crsf_crc8(a, v);
            b = crc_steps(b, v);
        }
        wrong += a != b;
    }
    CHECK_EQ(wrong, 0u);
}

/* The decoder as its description reads: one buffer whose first byte is dropped
 * by moving the rest, the CRC step by step. */
typedef struct {
    uint8_t  buf[CRSF_FRAME_MAX];
    unsigned len;
    uint32_t frames, resyncs, bad_crc;
} model_t;

static bool model_byte(model_t *m, uint8_t byte, crsf_frame_t *out)
{
    m->buf[m->len++] = byte;
    while (m->len != 0u) {
        if (m->buf[0] == CRSF_SYNC) {
            unsigned total;
            uint8_t crc = 0u;

            if (m->len < 2u) {
                return false;
            }
            total = 2u + m->buf[1];
            if (m->buf[1] >= CRSF_LEN_MIN && m->buf[1] <= CRSF_LEN_MAX) {
                if (m->len < total) {
                    return false;
                }
                for (unsigned i = 2u; i + 1u < total; ++i) {
                    crc = crc_steps(crc, m->buf[i]);
                }
                if (crc == m->buf[total - 1u]) {
                    out->type = m->buf[2];
                    out->len = (uint8_t)(total - 4u);
                    memcpy(out->payload, &m->buf[3], out->len);
                    m->len -= total;
                    memmove(m->buf, &m->buf[total], m->len);
                    ++m->frames;
                    return true;
                }
                ++m->bad_crc;
            }
        }
        --m->len;
        memmove(m->buf, &m->buf[1], m->len);
        ++m->resyncs;
    }
    return false;
}

/* 2,000,000 bytes of streams that stress the search: noise of few values, the
 * pair C8 3D, true frames whole and cut, and a decoder told to start afresh:
 * the same frames, at the same bytes, and the same counters. */
TEST_CASE(the_decoder_equals_its_description_on_streams_that_look_like_frames)
{
    static const uint8_t k_v[] = { 0xC8u, 0xC8u, 0x3Du, 0x02u, 0x03u, 0x18u,
                                   0x3Eu, 0x16u, 0x00u, 0xD5u };
    crsf_decoder_t d;
    model_t m;
    unsigned wrong = 0u;

    crsf_decoder_reset(&d);
    memset(&m, 0, sizeof(m));
    for (unsigned at = 0u; at < 2000000u;) {
        uint8_t w[CRSF_FRAME_MAX];
        size_t n = 1u + rnd8() % 64u;
        const unsigned kind = rnd8() % 5u;

        for (size_t i = 0u; i < n; ++i) {
            w[i] = kind == 0u ? rnd8()
                 : kind == 1u ? (i % 2u == 0u ? 0xC8u : 0x3Du)
                              : k_v[rnd8() % sizeof(k_v)];
        }
        if (kind >= 3u) {
            uint8_t p[CRSF_PAYLOAD_MAX];

            memcpy(p, w, sizeof(p) < n ? sizeof(p) : n);
            n = crsf_encode(rnd8(), p, n < 60u ? n : 60u, w, sizeof(w));
            if (kind == 4u) {
                n = 1u + rnd8() % n;
            }
        }
        if (rnd8() == 0u) {
            d.len = 0u;             /* rxbus_crsf.c's resync */
            m.len = 0u;
        }
        for (size_t i = 0u; i < n; ++i, ++at) {
            crsf_frame_t a, b;
            const bool ga = crsf_decode_byte(&d, w[i], &a);
            const bool gb = model_byte(&m, w[i], &b);

            wrong += ga != gb || d.len != m.len;
            if (ga && gb) {
                wrong += a.type != b.type || a.len != b.len
                         || memcmp(a.payload, b.payload, a.len) != 0
                         || d.last_len != a.len + 4u
                         || memcmp(&d.last[3], a.payload, a.len) != 0;
            }
        }
    }
    CHECK_EQ(wrong, 0u);
    CHECK_EQ(d.frames, m.frames);
    CHECK_EQ(d.resyncs, m.resyncs);
    CHECK_EQ(d.bad_crc, m.bad_crc);
    CHECK(m.frames > 5000u);
    CHECK(m.bad_crc > 5000u);
}

TEST_CASE(a_literal_rc_frame_decodes_to_its_channels)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    uint16_t t[CRSF_CHANNELS];

    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_rc, sizeof(k_rc), &f), 1);
    CHECK_EQ(f.type, CRSF_TYPE_RC);
    CHECK_EQ(f.len, 22u);
    CHECK(crsf_unpack_channels(f.payload, f.len, t));
    CHECK_EQ(t[0], 172u);
    CHECK_EQ(t[1], 1811u);
    CHECK_EQ(t[2], 0u);
    CHECK_EQ(t[3], 2047u);
    for (unsigned i = 4; i < 15u; ++i) {
        CHECK_EQ(t[i], 992u);
    }
    CHECK_EQ(t[15], 1500u);
    CHECK_EQ(d.frames, 1u);
    CHECK_EQ(d.bad_crc, 0u);
    CHECK_EQ(d.resyncs, 0u);
}

TEST_CASE(the_count_to_microseconds_map_has_its_published_points)
{
    CHECK_EQ(crsf_to_us(992u), 1500u);
    CHECK_EQ(crsf_to_us(172u), 988u);    /* 1500 - 512.5, rounded up */
    CHECK_EQ(crsf_to_us(1811u), 2012u);  /* 1500 + 511.875 */
    CHECK_EQ(crsf_to_us(0u), 880u);
    CHECK_EQ(crsf_to_us(2047u), 2159u);
    CHECK_EQ(crsf_to_us(5000u), 2159u);
    /* one count is 5/8us: neighbours differ by 0 or 1us */
    for (unsigned t = 0; t < 2047u; ++t) {
        const unsigned a = crsf_to_us((uint16_t)t);
        const unsigned b = crsf_to_us((uint16_t)(t + 1u));

        CHECK(b == a || b == a + 1u);
    }
    for (unsigned us = 880u; us <= 2159u; ++us) {
        const unsigned back = crsf_to_us(crsf_from_us((uint16_t)us));

        CHECK(back + 1u >= us && back <= us + 1u);
    }
    CHECK_EQ(crsf_from_us(0u), 0u);
    CHECK_EQ(crsf_from_us(65535u), 2047u);
    CHECK_EQ(crsf_from_us(1500u), 992u);
}

TEST_CASE(the_specifications_type_0x32_examples_decode_as_frames)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    const uint8_t a[] = { 0xC8, 0x07, 0x32, 0xEE, 0x13, 0x13, 0x01, 0x66,
                          0x06 };
    const uint8_t b[] = { 0xC8, 0x07, 0x32, 0xEE, 0x13, 0x13, 0x02, 0x12,
                          0x8E };

    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, a, sizeof(a), &f), 1);
    CHECK_EQ(f.type, 0x32u);
    CHECK_EQ(f.len, 5u);
    CHECK_EQ(feed(&d, b, sizeof(b), &f), 1);
    CHECK_EQ(f.payload[3], 0x02u);
    CHECK_EQ(d.frames, 2u);
}

TEST_CASE(the_link_statistics_frame_gives_rssi_quality_and_snr)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    crsf_link_t l;

    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_link, sizeof(k_link), &f), 1);
    CHECK_EQ(f.type, CRSF_TYPE_LINK_STATS);
    CHECK(crsf_unpack_link(f.payload, f.len, &l));
    CHECK_EQ(l.up_rssi_ant1, 40u);
    CHECK_EQ(l.up_lq, 100u);
    CHECK_EQ(l.up_snr, 8);
    CHECK_EQ(l.rf_profile, 2u);
    CHECK_EQ(l.up_rf_power, 3u);
    CHECK_EQ(l.down_rssi, 38u);
    CHECK_EQ(l.down_lq, 99u);
    CHECK_EQ(l.down_snr, -4);
    CHECK_EQ(crsf_rssi_dbm(&l), -40);
}

TEST_CASE(the_stronger_antenna_gives_the_rssi_and_a_zero_antenna_is_absent)
{
    crsf_link_t l;

    memset(&l, 0, sizeof(l));
    l.up_rssi_ant1 = 70u;
    l.up_rssi_ant2 = 55u;
    CHECK_EQ(crsf_rssi_dbm(&l), -55);
    l.up_rssi_ant1 = 50u;
    CHECK_EQ(crsf_rssi_dbm(&l), -50);
    l.up_rssi_ant1 = 0u;
    CHECK_EQ(crsf_rssi_dbm(&l), -55);
    l.up_rssi_ant2 = 0u;
    CHECK_EQ(crsf_rssi_dbm(&l), 0);
    l.up_rssi_ant1 = 255u;
    CHECK_EQ(crsf_rssi_dbm(&l), -255);
    CHECK_EQ(crsf_rssi_dbm(NULL), 0);
}

TEST_CASE(the_payload_readers_refuse_a_short_payload_and_take_a_long_one)
{
    uint8_t p[CRSF_PAYLOAD_MAX];
    uint16_t t[CRSF_CHANNELS];
    uint16_t keep[CRSF_CHANNELS];
    crsf_link_t l;
    crsf_link_t kl;

    memset(p, 0x55, sizeof(p));
    memset(t, 0xEE, sizeof(t));
    memcpy(keep, t, sizeof(t));
    CHECK(!crsf_unpack_channels(p, 21u, t));
    CHECK_EQ(memcmp(t, keep, sizeof(t)), 0);
    CHECK(crsf_unpack_channels(p, 22u, t));
    CHECK(crsf_unpack_channels(p, 60u, t));
    CHECK(!crsf_unpack_channels(NULL, 22u, t));
    CHECK(!crsf_unpack_channels(p, 22u, NULL));
    memset(&l, 0x77, sizeof(l));
    kl = l;
    CHECK(!crsf_unpack_link(p, 9u, &l));
    CHECK_EQ(memcmp(&l, &kl, sizeof(l)), 0);
    CHECK(crsf_unpack_link(p, 10u, &l));
    CHECK(crsf_unpack_link(p, 60u, &l));
    CHECK(!crsf_unpack_link(NULL, 10u, &l));
    CHECK(!crsf_unpack_link(p, 10u, NULL));
}

TEST_CASE(every_11_bit_value_survives_packing_in_every_channel_position)
{
    uint16_t in[CRSF_CHANNELS];
    uint16_t out[CRSF_CHANNELS];
    uint8_t p[CRSF_RC_PAYLOAD];

    for (unsigned ch = 0; ch < CRSF_CHANNELS; ++ch) {
        for (unsigned v = 0; v <= CRSF_TICKS_MAX; ++v) {
            for (unsigned i = 0; i < CRSF_CHANNELS; ++i) {
                in[i] = (i == ch) ? (uint16_t)v : (uint16_t)((v * 7u + i) & 0x7FFu);
            }
            crsf_pack_channels(in, p);
            CHECK(crsf_unpack_channels(p, sizeof(p), out));
            CHECK_EQ(memcmp(in, out, sizeof(in)), 0);
        }
    }
    /* A value past 11 bits is cut, not carried into the next channel. */
    memset(in, 0, sizeof(in));
    in[3] = 0xFFFFu;
    crsf_pack_channels(in, p);
    CHECK(crsf_unpack_channels(p, sizeof(p), out));
    CHECK_EQ(out[3], 0x7FFu);
    CHECK_EQ(out[2], 0u);
    CHECK_EQ(out[4], 0u);
}

TEST_CASE(the_length_byte_is_held_to_2_to_62)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    uint8_t w[CRSF_FRAME_MAX];
    uint8_t pay[CRSF_PAYLOAD_MAX];
    size_t n;

    memset(pay, 0xC8, sizeof(pay));
    /* 62 is the largest: type + 59 payload + CRC; 2 the smallest: type + CRC. */
    n = crsf_encode(0x7Fu, pay, 59u, w, sizeof(w));
    CHECK_EQ(n, 63u);
    CHECK_EQ(w[1], 61u);
    n = crsf_encode(0x7Fu, pay, 60u, w, sizeof(w));
    CHECK_EQ(n, CRSF_FRAME_MAX);
    CHECK_EQ(w[1], 62u);
    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, n, &f), 1);
    CHECK_EQ(f.len, 60u);
    CHECK_EQ(memcmp(f.payload, pay, 60u), 0);
    n = crsf_encode(0x7Fu, NULL, 0u, w, sizeof(w));
    CHECK_EQ(n, 4u);
    CHECK_EQ(w[1], 2u);
    CHECK_EQ(feed(&d, w, n, &f), 1);
    CHECK_EQ(f.len, 0u);
    /* 1 and 63 are not lengths: the sync byte is dropped. */
    {
        const uint8_t one[] = { 0xC8, 0x01, 0x00 };
        const uint8_t big[] = { 0xC8, 0x3F };

        crsf_decoder_reset(&d);
        CHECK_EQ(feed(&d, one, sizeof(one), &f), 0);
        CHECK_EQ(feed(&d, big, sizeof(big), &f), 0);
        CHECK_EQ(d.frames, 0u);
        CHECK(d.resyncs >= 2u);
    }
    CHECK_EQ(crsf_encode(0x7Fu, pay, 61u, w, sizeof(w)), 0u);
    CHECK_EQ(crsf_encode(0x7Fu, pay, 10u, w, 13u), 0u);   /* 14 needed */
    /* A length near SIZE_MAX makes len + 4 wrap to a small number: refused
     * before the sum is made, whatever the room. */
    CHECK_EQ(crsf_encode(0x7Fu, pay, SIZE_MAX, w, sizeof(w)), 0u);
    CHECK_EQ(crsf_encode(0x7Fu, pay, SIZE_MAX - 3u, w, SIZE_MAX), 0u);
    CHECK_EQ(crsf_encode(0x7Fu, pay, SIZE_MAX - 3u, w, sizeof(w)), 0u);
    CHECK_EQ(crsf_encode(0x7Fu, pay, 61u, w, SIZE_MAX), 0u);
    CHECK_EQ(crsf_encode(0x7Fu, pay, 10u, w, 14u), 14u);
    CHECK_EQ(crsf_encode(0x7Fu, NULL, 1u, w, sizeof(w)), 0u);
    CHECK_EQ(crsf_encode(0x7Fu, pay, 1u, NULL, sizeof(w)), 0u);
}

TEST_CASE(a_flipped_bit_in_a_frame_never_gives_a_frame)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    uint8_t w[sizeof(k_rc)];

    for (unsigned bit = 0; bit < sizeof(w) * 8u; ++bit) {
        memcpy(w, k_rc, sizeof(w));
        w[bit / 8u] ^= (uint8_t)(1u << (bit % 8u));
        crsf_decoder_reset(&d);
        CHECK_EQ(feed(&d, w, sizeof(w), &f), 0);
    }
    memcpy(w, k_rc, sizeof(w));
    w[10] ^= 0x01u;
    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, sizeof(w), &f), 0);
    CHECK_EQ(d.bad_crc, 1u);
}

TEST_CASE(garbage_and_a_cut_frame_are_skipped_and_the_next_frame_is_found)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    const uint8_t junk[] = { 0x00, 0xFF, 0x12, 0x16, 0x14, 0x7E };

    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, junk, sizeof(junk), &f), 0);
    CHECK_EQ(d.resyncs, (uint32_t)sizeof(junk));
    CHECK_EQ(feed(&d, k_rc, sizeof(k_rc), &f), 1);
    /* 10 bytes of a frame, then a whole one: the cut frame swallows the start
     * of the next, fails its CRC, and the decoder finds the next inside the
     * bytes it held. */
    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_rc, 10u, &f), 0);
    CHECK_EQ(feed(&d, k_link, sizeof(k_link), &f), 0);
    CHECK_EQ(feed(&d, k_link, sizeof(k_link), &f), 2);
    CHECK_EQ(f.type, CRSF_TYPE_LINK_STATS);
    CHECK_EQ(d.bad_crc, 1u);
    CHECK_EQ(d.frames, 2u);
}

TEST_CASE(a_stream_of_rc_frames_with_link_statistics_between_is_all_taken)
{
    crsf_decoder_t d;
    crsf_frame_t f;
    int rc = 0;
    int ls = 0;

    crsf_decoder_reset(&d);
    for (unsigned i = 0; i < 500u; ++i) {
        rc += feed(&d, k_rc, sizeof(k_rc), &f);
        if (i % 10u == 0u) {
            ls += feed(&d, k_link, sizeof(k_link), &f);
        }
    }
    CHECK_EQ(rc, 500);
    CHECK_EQ(ls, 50);
    CHECK_EQ(d.frames, 550u);
    CHECK_EQ(d.resyncs, 0u);
    CHECK_EQ(d.bad_crc, 0u);
    CHECK(!crsf_decode_byte(NULL, 0u, &f));
    crsf_decoder_reset(NULL);
}

/* On an idle line the held bytes are looked through: k_rc and k_link behind a
 * length byte that says 62 come out in their order, half a frame goes, and
 * nothing is held after it. */
TEST_CASE(an_idle_line_gives_the_whole_frames_held_and_drops_the_rest)
{
    static const uint8_t lie[] = { 0xC8, 0x3E };
    crsf_decoder_t d;
    crsf_frame_t f;

    crsf_decoder_reset(&d);
    CHECK_EQ(feed(&d, lie, sizeof(lie), &f), 0);
    CHECK_EQ(feed(&d, k_rc, sizeof(k_rc), &f), 0);
    CHECK_EQ(feed(&d, k_link, sizeof(k_link), &f), 0);
    CHECK_EQ(feed(&d, k_rc, 7u, &f), 0);
    CHECK(crsf_decode_idle(&d, &f));
    CHECK_EQ(f.type, CRSF_TYPE_RC);
    CHECK_EQ(d.len, sizeof(k_link) + 7u);
    CHECK(crsf_decode_idle(&d, NULL));
    CHECK_EQ(d.last[2], CRSF_TYPE_LINK_STATS);
    CHECK(!crsf_decode_idle(&d, &f));
    CHECK_EQ(d.len, 0u);
    CHECK_EQ(d.resyncs, sizeof(lie) + 7u);
    CHECK_EQ(d.bad_crc, 0u);
    CHECK(!crsf_decode_idle(&d, &f));
    CHECK(!crsf_decode_idle(NULL, &f));
    /* A lone sync byte, too. */
    CHECK_EQ(feed(&d, lie, 1u, &f), 0);
    CHECK(!crsf_decode_idle(&d, &f));
    CHECK_EQ(d.len, 0u);
}

int main(void)
{
    RUN(the_crc_is_the_polynomial_0xd5_with_start_0);
    RUN(the_crc_table_equals_the_polynomial_step_by_step);
    RUN(the_decoder_equals_its_description_on_streams_that_look_like_frames);
    RUN(a_literal_rc_frame_decodes_to_its_channels);
    RUN(the_count_to_microseconds_map_has_its_published_points);
    RUN(the_specifications_type_0x32_examples_decode_as_frames);
    RUN(the_link_statistics_frame_gives_rssi_quality_and_snr);
    RUN(the_stronger_antenna_gives_the_rssi_and_a_zero_antenna_is_absent);
    RUN(the_payload_readers_refuse_a_short_payload_and_take_a_long_one);
    RUN(every_11_bit_value_survives_packing_in_every_channel_position);
    RUN(the_length_byte_is_held_to_2_to_62);
    RUN(a_flipped_bit_in_a_frame_never_gives_a_frame);
    RUN(garbage_and_a_cut_frame_are_skipped_and_the_next_frame_is_found);
    RUN(a_stream_of_rc_frames_with_link_statistics_between_is_all_taken);
    RUN(an_idle_line_gives_the_whole_frames_held_and_drops_the_rest);
    return test_summary("crsf");
}
