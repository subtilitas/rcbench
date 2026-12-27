/**
 * @file
 * @brief JETI EX Bus, fed the byte streams a receiver and a noisy line produce.
 *
 * The packets with literal bytes are the ones the specification (version 1.21)
 * prints, CRC included, so the decoder is held to the document and not to its
 * own encoder.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "exbus.h"

/* The specification's channel packet: 16 channels of 0x1F82 = 8066 counts
 * (1008.25us), packet id 6, CRC 0xE24F. */
static const uint8_t k_ch[] = {
    0x3E, 0x03, 0x28, 0x06, 0x31, 0x20,
    0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F,
    0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F,
    0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F, 0x82, 0x1F,
    0x4F, 0xE2
};
/* The telemetry request, CRC 0x8198. */
static const uint8_t k_tel[] = { 0x3D, 0x01, 0x08, 0x06, 0x3A, 0x00, 0x98, 0x81 };
/* The JETIBOX request with the buttons 0xF0, CRC 0x24A3. */
static const uint8_t k_box[] = { 0x3D, 0x01, 0x09, 0x88, 0x3B, 0x01, 0xF0, 0xA3,
                                 0x24 };
/* The slave's telemetry answer, CRC 0xD691: not a master packet. */
static const uint8_t k_slave[] = {
    0x3B, 0x01, 0x20, 0x08, 0x3A, 0x18, 0x9F, 0x56, 0x00, 0xA4, 0x51, 0x55,
    0xEE, 0x11, 0x30, 0x20, 0x21, 0x00, 0x40, 0x34, 0xA3, 0x28, 0x00, 0x41,
    0x00, 0x00, 0x51, 0x18, 0x00, 0x09, 0x91, 0xD6
};

static int feed(exbus_decoder_t *d, const uint8_t *b, size_t n,
                exbus_packet_t *out)
{
    int got = 0;

    for (size_t i = 0; i < n; ++i) {
        if (exbus_decode_byte(d, b[i], out)) {
            ++got;
        }
    }
    return got;
}

static uint16_t crc_all(const uint8_t *b, size_t n)
{
    uint16_t crc = 0u;

    for (size_t i = 0; i < n; ++i) {
        crc = exbus_crc16(crc, b[i]);
    }
    return crc;
}

TEST_CASE(the_crc_matches_every_packet_the_specification_prints)
{
    CHECK_EQ(crc_all(k_ch, sizeof(k_ch) - 2u), 0xE24Fu);
    CHECK_EQ(crc_all(k_tel, sizeof(k_tel) - 2u), 0x8198u);
    CHECK_EQ(crc_all(k_box, sizeof(k_box) - 2u), 0x24A3u);
    CHECK_EQ(crc_all(k_slave, sizeof(k_slave) - 2u), 0xD691u);
    CHECK_EQ(exbus_crc16(0u, 0u), 0u);
}

TEST_CASE(the_printed_channel_packet_decodes_to_16_channels_of_1008us)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint16_t c[EXBUS_CH_MAX];

    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_ch, sizeof(k_ch), &p), 1);
    CHECK_EQ(p.len, 40u);
    CHECK_EQ(p.bytes[3], 0x06u);
    CHECK_EQ(exbus_channels(&p, c, EXBUS_CH_MAX), 16u);
    for (unsigned i = 0; i < 16u; ++i) {
        CHECK_EQ(c[i], 8066u);
        CHECK_EQ(exbus_to_us(c[i]), 1008u);
    }
    CHECK_EQ(d.packets, 1u);
    CHECK_EQ(d.bad_crc, 0u);
    CHECK_EQ(d.resyncs, 0u);
}

TEST_CASE(the_printed_requests_decode_and_carry_no_channels)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t n = 99u;
    const uint8_t *b;

    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_tel, sizeof(k_tel), &p), 1);
    CHECK_EQ(exbus_channels(&p, NULL, 0u), 0u);
    b = exbus_block(&p, EXBUS_ID_TELEMETRY, &n);
    CHECK(b != NULL);
    CHECK_EQ(n, 0u);
    CHECK(exbus_block(&p, EXBUS_ID_CHANNELS, &n) == NULL);
    CHECK_EQ(feed(&d, k_box, sizeof(k_box), &p), 1);
    b = exbus_block(&p, EXBUS_ID_JETIBOX, &n);
    CHECK(b != NULL);
    CHECK_EQ(n, 1u);
    CHECK_EQ(b[0], 0xF0u);
    CHECK_EQ(d.packets, 2u);
}

TEST_CASE(the_slaves_answer_is_not_a_packet_and_costs_its_bytes)
{
    exbus_decoder_t d;
    exbus_packet_t p;

    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, k_slave, sizeof(k_slave), &p), 0);
    CHECK_EQ(d.packets, 0u);
    CHECK(d.resyncs > 0u);
}

TEST_CASE(a_channel_packet_with_the_answer_header_decodes_too)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t w[EXBUS_LEN_MAX];
    uint16_t in[3] = { 8000u, 12000u, 16000u };
    uint16_t out[3];
    size_t n = exbus_encode_channels(EXBUS_KIND_ANSWER, 0x44u, in, 3u, w,
                                     sizeof(w));

    CHECK_EQ(n, 14u);
    CHECK_EQ(w[0], 0x3Eu);
    CHECK_EQ(w[1], 0x01u);
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, n, &p), 1);
    CHECK_EQ(exbus_channels(&p, out, 3u), 3u);
    CHECK_EQ(memcmp(in, out, sizeof(in)), 0);
    CHECK_EQ(exbus_to_us(out[1]), 1500u);
}

TEST_CASE(the_packet_length_is_held_to_8_to_128)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t w[EXBUS_LEN_MAX + 1u];
    uint8_t blk[EXBUS_LEN_MAX];
    size_t n;

    memset(blk, 0x5A, sizeof(blk));
    /* 8 is the smallest packet; 128 is the largest. */
    n = exbus_encode(EXBUS_HEAD_REQUEST, EXBUS_KIND_ANSWER, 1u,
                     EXBUS_ID_TELEMETRY, NULL, 0u, w, sizeof(w));
    CHECK_EQ(n, 8u);
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, n, &p), 1);
    n = exbus_encode(EXBUS_HEAD_REQUEST, EXBUS_KIND_ANSWER, 1u, 0x77u, blk,
                     120u, w, sizeof(w));
    CHECK_EQ(n, 128u);
    CHECK_EQ(w[2], 128u);
    CHECK_EQ(feed(&d, w, n, &p), 1);
    CHECK_EQ(p.len, 128u);
    CHECK_EQ(exbus_encode(EXBUS_HEAD_REQUEST, EXBUS_KIND_ANSWER, 1u, 0x77u,
                          blk, 121u, w, sizeof(w)), 0u);
    /* A length byte of 7 and of 129 is no packet. */
    {
        const uint8_t seven[] = { 0x3E, 0x03, 0x07, 0x00, 0x31, 0x00, 0x00 };
        const uint8_t big[] = { 0x3E, 0x03, 0x81 };

        exbus_decoder_reset(&d);
        CHECK_EQ(feed(&d, seven, sizeof(seven), &p), 0);
        CHECK_EQ(feed(&d, big, sizeof(big), &p), 0);
        CHECK_EQ(d.packets, 0u);
        CHECK(d.resyncs >= 3u);
    }
}

TEST_CASE(a_flipped_bit_in_a_channel_packet_never_gives_a_packet)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t w[sizeof(k_ch)];

    for (unsigned bit = 0; bit < sizeof(w) * 8u; ++bit) {
        memcpy(w, k_ch, sizeof(w));
        w[bit / 8u] ^= (uint8_t)(1u << (bit % 8u));
        exbus_decoder_reset(&d);
        CHECK_EQ(feed(&d, w, sizeof(w), &p), 0);
    }
    memcpy(w, k_ch, sizeof(w));
    w[9] ^= 0x04u;
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, sizeof(w), &p), 0);
    CHECK_EQ(d.bad_crc, 1u);
}

TEST_CASE(a_packet_with_a_right_crc_whose_blocks_do_not_fill_it_is_refused)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t w[EXBUS_LEN_MAX];
    const uint8_t blk[4] = { 1, 2, 3, 4 };
    size_t n = exbus_encode(EXBUS_HEAD_CHANNELS, EXBUS_KIND_NO_ANSWER, 1u,
                            EXBUS_ID_CHANNELS, blk, sizeof(blk), w, sizeof(w));
    uint16_t crc;

    CHECK_EQ(n, 12u);
    /* The block says 5 bytes where 4 are left; the CRC is made right again. */
    w[5] = 5u;
    crc = crc_all(w, n - 2u);
    w[n - 2u] = (uint8_t)crc;
    w[n - 1u] = (uint8_t)(crc >> 8);
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, n, &p), 0);
    CHECK_EQ(d.bad_form, 1u);
    CHECK_EQ(d.bad_crc, 0u);
    /* A block of 3 where 4 are left leaves a byte over. */
    w[5] = 3u;
    crc = crc_all(w, n - 2u);
    w[n - 2u] = (uint8_t)crc;
    w[n - 1u] = (uint8_t)(crc >> 8);
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, n, &p), 0);
    CHECK_EQ(d.bad_form, 1u);
}

TEST_CASE(two_blocks_in_one_packet_are_both_found)
{
    exbus_packet_t p;
    uint8_t w[EXBUS_LEN_MAX];
    uint8_t n = 0u;
    exbus_decoder_t d;
    uint16_t crc;

    /* id 0x50 length 2, id 0x31 length 4 (2 channels), then the CRC. */
    const uint8_t body[] = { 0x3E, 0x03, 0x10, 0x01, 0x50, 0x02, 0xAA, 0xBB,
                             0x31, 0x04, 0x00, 0x1F, 0x00, 0x2E };
    memcpy(w, body, sizeof(body));
    crc = crc_all(w, sizeof(body));
    w[sizeof(body)] = (uint8_t)crc;
    w[sizeof(body) + 1u] = (uint8_t)(crc >> 8);
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, sizeof(body) + 2u, &p), 1);
    CHECK_EQ(p.len, 16u);
    CHECK(exbus_block(&p, 0x50u, &n) != NULL);
    CHECK_EQ(n, 2u);
    {
        uint16_t c[4];

        CHECK_EQ(exbus_channels(&p, c, 4u), 2u);
        CHECK_EQ(c[0], 0x1F00u);
        CHECK_EQ(c[1], 0x2E00u);
    }
    CHECK(exbus_block(&p, 0x99u, &n) == NULL);
}

TEST_CASE(channels_are_counted_in_full_and_written_up_to_the_room)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t w[EXBUS_LEN_MAX];
    uint16_t in[EXBUS_CH_MAX];
    uint16_t out[4] = { 0xEEEEu, 0xEEEEu, 0xEEEEu, 0xEEEEu };
    size_t n;

    for (unsigned i = 0; i < EXBUS_CH_MAX; ++i) {
        in[i] = (uint16_t)(1000u * i);
    }
    n = exbus_encode_channels(EXBUS_KIND_NO_ANSWER, 1u, in, EXBUS_CH_MAX, w,
                              sizeof(w));
    CHECK_EQ(n, 128u);
    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, w, n, &p), 1);
    CHECK_EQ(exbus_channels(&p, out, 3u), EXBUS_CH_MAX);
    CHECK_EQ(out[2], 2000u);
    CHECK_EQ(out[3], 0xEEEEu);
    CHECK_EQ(exbus_channels(&p, NULL, 0u), EXBUS_CH_MAX);
    CHECK_EQ(exbus_channels(NULL, out, 4u), 0u);
    CHECK_EQ(exbus_encode_channels(EXBUS_KIND_NO_ANSWER, 1u, in,
                                   EXBUS_CH_MAX + 1u, w, sizeof(w)), 0u);
    /* no channels: a packet of 8 bytes with an empty block */
    CHECK_EQ(exbus_encode_channels(EXBUS_KIND_NO_ANSWER, 1u, NULL, 0u, w,
                                   sizeof(w)), 8u);
    CHECK_EQ(feed(&d, w, 8u, &p), 1);
    CHECK_EQ(exbus_channels(&p, out, 4u), 0u);
}

TEST_CASE(the_count_to_microseconds_map_has_its_limits)
{
    CHECK_EQ(exbus_to_us(0u), 0u);
    CHECK_EQ(exbus_to_us(3u), 0u);
    CHECK_EQ(exbus_to_us(4u), 1u);
    CHECK_EQ(exbus_to_us(65535u), 8192u);
    CHECK_EQ(exbus_from_us(1500u), 12000u);
    CHECK_EQ(exbus_from_us(8191u), 65528u);
    CHECK_EQ(exbus_from_us(8192u), 65535u);
    for (unsigned us = 0u; us <= 8191u; ++us) {
        CHECK_EQ(exbus_to_us(exbus_from_us((uint16_t)us)), us);
    }
}

TEST_CASE(garbage_a_cut_packet_and_packets_behind_a_broken_one_are_found)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    uint8_t w[3u * sizeof(k_tel) + 20u];
    const uint8_t junk[] = { 0x00, 0xFF, 0x3E, 0x07, 0x3D, 0x02 };

    exbus_decoder_reset(&d);
    CHECK_EQ(feed(&d, junk, sizeof(junk), &p), 0);
    CHECK_EQ(feed(&d, k_ch, sizeof(k_ch), &p), 1);
    /* A header that claims 40 bytes, 10 filler bytes, then 4 whole requests:
     * the claimed packet fails its CRC at the 40th byte and the 4 behind it
     * are found, one for each byte that arrives; the last of them is
     * returned by the byte after it. */
    exbus_decoder_reset(&d);
    w[0] = 0x3Eu;
    w[1] = 0x03u;
    w[2] = 40u;
    memset(w + 3, 0x55, 7u);
    {
        uint8_t all[10u + 4u * sizeof(k_tel)];

        memcpy(all, w, 10u);
        for (unsigned i = 0; i < 4u; ++i) {
            memcpy(all + 10u + i * sizeof(k_tel), k_tel, sizeof(k_tel));
        }
        CHECK_EQ(feed(&d, all, sizeof(all), &p), 3);
        CHECK_EQ(d.bad_crc, 1u);
        CHECK_EQ(d.len, 8u);
        CHECK(exbus_decode_byte(&d, 0x00u, &p));
        CHECK_EQ(d.packets, 4u);
        CHECK_EQ(d.len, 1u);   /* the byte that returned the 4th */
    }
}

TEST_CASE(a_stream_of_alternating_packets_is_all_taken)
{
    exbus_decoder_t d;
    exbus_packet_t p;
    int ch = 0;
    int rq = 0;

    exbus_decoder_reset(&d);
    for (unsigned i = 0; i < 500u; ++i) {
        ch += feed(&d, k_ch, sizeof(k_ch), &p);
        rq += feed(&d, k_tel, sizeof(k_tel), &p);
    }
    CHECK_EQ(ch, 500);
    CHECK_EQ(rq, 500);
    CHECK_EQ(d.resyncs, 0u);
    CHECK(!exbus_decode_byte(NULL, 0u, &p));
    exbus_decoder_reset(NULL);
}

TEST_CASE(the_encoder_refuses_what_it_cannot_write_and_leaves_the_output)
{
    uint8_t w[16];
    uint8_t keep[16];

    memset(w, 0xEE, sizeof(w));
    memcpy(keep, w, sizeof(w));
    CHECK_EQ(exbus_encode(0x3Bu, 0x01u, 1u, 0x3Au, NULL, 0u, w, sizeof(w)), 0u);
    CHECK_EQ(exbus_encode(0x3Eu, 0x02u, 1u, 0x3Au, NULL, 0u, w, sizeof(w)), 0u);
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x3Au, NULL, 3u, w, sizeof(w)), 0u);
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x3Au, NULL, 0u, NULL, 8u), 0u);
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x3Au, NULL, 0u, w, 7u), 0u);
    CHECK_EQ(memcmp(w, keep, sizeof(w)), 0);
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x3Au, NULL, 0u, w, 8u), 8u);
}

TEST_CASE(a_block_length_that_wraps_the_packet_size_is_refused)
{
    uint8_t w[EXBUS_LEN_MAX];
    const uint8_t blk[EXBUS_LEN_MAX] = { 0 };
    uint8_t keep[EXBUS_LEN_MAX];
    /* 8 + blk_len wraps to 7, 0 and 1 for these, below every size check. */
    const size_t wrap[] = { SIZE_MAX, SIZE_MAX - 1u, SIZE_MAX - 7u,
                            SIZE_MAX - 8u, SIZE_MAX / 2u + 1u,
                            (size_t)EXBUS_LEN_MAX - 7u, 200u, 256u, 1000u };

    memset(w, 0xEE, sizeof(w));
    memcpy(keep, w, sizeof(w));
    for (unsigned i = 0; i < sizeof(wrap) / sizeof(wrap[0]); ++i) {
        CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, blk, wrap[i], w,
                              sizeof(w)), 0u);
        CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, blk, wrap[i], w,
                              SIZE_MAX), 0u);
        CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, NULL, wrap[i], w,
                              sizeof(w)), 0u);
    }
    CHECK_EQ(memcmp(w, keep, sizeof(w)), 0);
    /* The boundary: 120 data bytes make the 128 of the largest packet. */
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, blk, 120u, w, sizeof(w)),
             128u);
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, blk, 121u, w, sizeof(w)),
             0u);
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, blk, 120u, w, 127u), 0u);
    /* The 255 of the block length byte is past the room as well. */
    CHECK_EQ(exbus_encode(0x3Eu, 0x01u, 1u, 0x31u, blk, 255u, w, sizeof(w)),
             0u);
}

int main(void)
{
    RUN(the_crc_matches_every_packet_the_specification_prints);
    RUN(the_printed_channel_packet_decodes_to_16_channels_of_1008us);
    RUN(the_printed_requests_decode_and_carry_no_channels);
    RUN(the_slaves_answer_is_not_a_packet_and_costs_its_bytes);
    RUN(a_channel_packet_with_the_answer_header_decodes_too);
    RUN(the_packet_length_is_held_to_8_to_128);
    RUN(a_flipped_bit_in_a_channel_packet_never_gives_a_packet);
    RUN(a_packet_with_a_right_crc_whose_blocks_do_not_fill_it_is_refused);
    RUN(two_blocks_in_one_packet_are_both_found);
    RUN(channels_are_counted_in_full_and_written_up_to_the_room);
    RUN(the_count_to_microseconds_map_has_its_limits);
    RUN(garbage_a_cut_packet_and_packets_behind_a_broken_one_are_found);
    RUN(a_stream_of_alternating_packets_is_all_taken);
    RUN(the_encoder_refuses_what_it_cannot_write_and_leaves_the_output);
    RUN(a_block_length_that_wraps_the_packet_size_is_refused);
    return test_summary("exbus");
}
