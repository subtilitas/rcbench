/**
 * @file test_rpbb_ads.c
 * @brief The ADS131M08 frame codec (firmware/rpbb/core/rpbb_ads.c).
 *
 * Under test: the CRC against the CCITT check value (29B1h for
 * "123456789", seed FFFFh) and the data sheet's seed; command words of
 * Table 8-11 and their ranges; RESET, NULL and WREG frames at 30 bytes
 * with 16-bit words MSB aligned and zero padded; parsing of a frame built
 * here (channel codes at +full scale, -full scale, 0 and -1), its CRC
 * over the 27 bytes before the CRC word, a flipped bit anywhere refused;
 * code to microvolts at the full-scale codes.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_ads.h"

TEST_CASE(crc_is_ccitt_with_seed_ffff)
{
    const uint8_t check[] = "123456789";
    CHECK_EQ(rpbb_ads_crc(check, 9, RPBB_ADS_CRC_SEED), 0x29B1);
    CHECK_EQ(rpbb_ads_crc(check, 0, RPBB_ADS_CRC_SEED), 0xFFFF);
    /* a CRC over data and its own CRC, MSB first, is 0 */
    uint8_t buf[11];
    memcpy(buf, check, 9);
    buf[9] = 0x29;
    buf[10] = 0xB1;
    CHECK_EQ(rpbb_ads_crc(buf, 11, RPBB_ADS_CRC_SEED), 0);
}

TEST_CASE(command_words_of_table_8_11)
{
    CHECK_EQ(RPBB_ADS_CMD_RESET, 0x0011);
    CHECK_EQ(RPBB_ADS_RESET_ACK, 0xFF28);
    /* RREG 101a aaaa annn nnnn: ID, one register */
    CHECK_EQ(rpbb_ads_rreg(RPBB_ADS_REG_ID, 1), 0xA000);
    CHECK_EQ(rpbb_ads_rreg(RPBB_ADS_REG_CLOCK, 1), 0xA180);
    CHECK_EQ(rpbb_ads_rreg(0x3F, 128), 0xBFFF);
    /* WREG 011a aaaa annn nnnn */
    CHECK_EQ(rpbb_ads_wreg(RPBB_ADS_REG_CLOCK, 1), 0x6180);
    CHECK_EQ(rpbb_ads_wreg(RPBB_ADS_REG_MODE, 2), 0x6101);
    CHECK_EQ(rpbb_ads_wreg_ack(RPBB_ADS_REG_CLOCK), 0x4180);
    /* out of range: NULL, which the device ignores */
    CHECK_EQ(rpbb_ads_rreg(0x40, 1), 0);
    CHECK_EQ(rpbb_ads_wreg(0, 0), 0);
    CHECK_EQ(rpbb_ads_wreg(0, 129), 0);
    /* the CLOCK value: reset value with the crystal oscillator off */
    CHECK_EQ(RPBB_ADS_CLOCK_RPBB, 0xFF8E);
}

TEST_CASE(frames_are_ten_words_of_24_bits)
{
    CHECK_EQ(RPBB_ADS_FRAME_BYTES, 30);
    uint8_t f[RPBB_ADS_FRAME_BYTES];
    memset(f, 0xAA, sizeof f);
    rpbb_ads_frame_cmd(f, RPBB_ADS_CMD_RESET);
    CHECK_EQ(f[0], 0x00);
    CHECK_EQ(f[1], 0x11);
    for (size_t i = 2; i < sizeof f; ++i) {
        CHECK_EQ(f[i], 0);
    }
    rpbb_ads_frame_wreg1(f, RPBB_ADS_REG_CLOCK, RPBB_ADS_CLOCK_RPBB);
    const uint8_t want[6] = {0x61, 0x80, 0x00, 0xFF, 0x8E, 0x00};
    CHECK(memcmp(f, want, sizeof want) == 0);
    for (size_t i = 6; i < sizeof f; ++i) {
        CHECK_EQ(f[i], 0);
    }
}

/**
 * @brief Build a DOUT frame the way the device sends it.
 * @param out  30 bytes
 * @param resp response word
 * @param ch   8 channel codes
 */
static void device_frame(uint8_t *out, uint16_t resp, const int32_t *ch)
{
    memset(out, 0, RPBB_ADS_FRAME_BYTES);
    out[0] = (uint8_t)(resp >> 8);
    out[1] = (uint8_t)resp;
    for (unsigned c = 0; c < 8; ++c) {
        const uint32_t u = (uint32_t)ch[c] & 0xFFFFFFu;
        out[3 + 3 * c] = (uint8_t)(u >> 16);
        out[4 + 3 * c] = (uint8_t)(u >> 8);
        out[5 + 3 * c] = (uint8_t)u;
    }
    const uint16_t crc = rpbb_ads_crc(out, 27, 0xFFFF);
    out[27] = (uint8_t)(crc >> 8);
    out[28] = (uint8_t)crc;
}

TEST_CASE(parse_splits_a_frame_and_checks_its_crc)
{
    const int32_t ch[8] = {0x7FFFFF, -0x800000, 0, -1, 1, 0x400000,
                           -0x400000, 12345};
    uint8_t in[RPBB_ADS_FRAME_BYTES];
    device_frame(in, 0x0500 | 0xFF, ch);
    rpbb_ads_frame_t f;
    CHECK(rpbb_ads_parse(in, &f));
    CHECK(f.crc_ok);
    CHECK_EQ(f.response, 0x05FF);
    for (unsigned c = 0; c < 8; ++c) {
        CHECK_EQ(f.ch[c], ch[c]);
    }
    /* any flipped bit in the 29 bytes the CRC covers or carries */
    for (unsigned bit = 0; bit < 29u * 8u; ++bit) {
        uint8_t bad[RPBB_ADS_FRAME_BYTES];
        memcpy(bad, in, sizeof bad);
        bad[bit / 8] ^= (uint8_t)(1u << (bit % 8));
        rpbb_ads_frame_t g;
        if (rpbb_ads_parse(bad, &g)) {
            printf("      bit %u flipped, CRC still good\n", bit);
        }
        CHECK(!g.crc_ok);
    }
    /* the padding byte after the CRC word is outside the CRC */
    in[29] = 0x5A;
    CHECK(rpbb_ads_parse(in, &f));
    /* the answer to a RESET */
    device_frame(in, RPBB_ADS_RESET_ACK, ch);
    CHECK(rpbb_ads_parse(in, &f));
    CHECK_EQ(f.response, 0xFF28);
}

TEST_CASE(code_to_microvolts_at_gain_1)
{
    CHECK_EQ(rpbb_ads_uv(0), 0);
    CHECK_EQ(rpbb_ads_uv(0x7FFFFF), 1200000);  /* 1.2V - 1 LSB rounds up */
    CHECK_EQ(rpbb_ads_uv(-0x800000), -1200000);
    CHECK_EQ(rpbb_ads_uv(0x400000), 600000);
    CHECK_EQ(rpbb_ads_uv(1), 0);    /* 0.143uV */
    CHECK_EQ(rpbb_ads_uv(4), 1);    /* 0.572uV */
    CHECK_EQ(rpbb_ads_uv(-4), -1);
    CHECK_EQ(rpbb_ads_uv(6990507), 1000000); /* 1.000000V */
}

int main(void)
{
    RUN(crc_is_ccitt_with_seed_ffff);
    RUN(command_words_of_table_8_11);
    RUN(frames_are_ten_words_of_24_bits);
    RUN(parse_splits_a_frame_and_checks_its_crc);
    RUN(code_to_microvolts_at_gain_1);
    return test_summary("rpbb_ads");
}
