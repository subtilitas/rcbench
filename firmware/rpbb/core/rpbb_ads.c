/**
 * @file rpbb_ads.c
 * @brief ADS131M08 frame codec (rpbb_ads.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_ads.h"

#include <string.h>

_Static_assert(RPBB_ADS_FRAME_BYTES ==
                   RPBB_ADS_FRAME_WORDS * RPBB_ADS_WORD_BYTES,
               "10 words of 3 bytes");

/** @brief Highest register address of the 6-bit field. */
#define ADDR_MAX 0x3Fu
/** @brief Most registers one RREG or WREG names. */
#define COUNT_MAX 128u

uint16_t rpbb_ads_crc(const uint8_t *p, size_t n, uint16_t seed)
{
    uint16_t crc = seed;
    for (size_t i = 0; i < n; ++i) {
        crc = (uint16_t)(crc ^ ((unsigned)p[i] << 8));
        for (unsigned b = 0; b < 8u; ++b) {
            const unsigned top = crc & 0x8000u;
            crc = (uint16_t)(((unsigned)crc << 1) ^ (top ? 0x1021u : 0u));
        }
    }
    return crc;
}

/**
 * @brief Register command word: @p op in bits 15:13.
 * @param op    3-bit opcode
 * @param addr  first register
 * @param count registers
 * @return the word, or 0 when out of range
 */
static uint16_t reg_cmd(uint16_t op, uint8_t addr, uint8_t count)
{
    if (addr > ADDR_MAX || count == 0u || count > COUNT_MAX) {
        return RPBB_ADS_CMD_NULL;
    }
    return (uint16_t)((op << 13) | ((uint16_t)addr << 7) | (count - 1u));
}

uint16_t rpbb_ads_rreg(uint8_t addr, uint8_t count)
{
    return reg_cmd(0x5u, addr, count);
}

uint16_t rpbb_ads_wreg(uint8_t addr, uint8_t count)
{
    return reg_cmd(0x3u, addr, count);
}

uint16_t rpbb_ads_wreg_ack(uint8_t addr)
{
    return (uint16_t)(0x4000u | ((uint16_t)(addr & ADDR_MAX) << 7));
}

/**
 * @brief Put a 16-bit word MSB aligned into word slot @p w.
 * @param out frame
 * @param w   word index
 * @param v   value
 */
static void put16(uint8_t *out, unsigned w, uint16_t v)
{
    uint8_t *p = out + (size_t)w * RPBB_ADS_WORD_BYTES;
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
    p[2] = 0;
}

void rpbb_ads_frame_cmd(uint8_t out[RPBB_ADS_FRAME_BYTES], uint16_t cmd)
{
    memset(out, 0, RPBB_ADS_FRAME_BYTES);
    put16(out, 0, cmd);
}

void rpbb_ads_frame_wreg1(uint8_t out[RPBB_ADS_FRAME_BYTES], uint8_t addr,
                          uint16_t val)
{
    rpbb_ads_frame_cmd(out, rpbb_ads_wreg(addr, 1));
    put16(out, 1, val);
}

bool rpbb_ads_parse(const uint8_t in[RPBB_ADS_FRAME_BYTES],
                    rpbb_ads_frame_t *f)
{
    f->response = (uint16_t)(((uint16_t)in[0] << 8) | in[1]);
    for (unsigned c = 0; c < RPBB_ADS_CHANNELS; ++c) {
        const uint8_t *p = in + (size_t)(c + 1u) * RPBB_ADS_WORD_BYTES;
        const uint32_t u = ((uint32_t)p[0] << 16) | ((uint32_t)p[1] << 8) |
                           p[2];
        /* sign-extend bit 23 */
        f->ch[c] = (int32_t)(u ^ 0x800000u) - 0x800000;
    }
    const unsigned crc_at = (RPBB_ADS_FRAME_WORDS - 1u) * RPBB_ADS_WORD_BYTES;
    f->crc = (uint16_t)(((uint16_t)in[crc_at] << 8) | in[crc_at + 1u]);
    f->crc_ok = rpbb_ads_crc(in, crc_at, RPBB_ADS_CRC_SEED) == f->crc;
    return f->crc_ok;
}

int32_t rpbb_ads_uv(int32_t code)
{
    /* 1.2V / 2^23 per code: code x 1200000 / 8388608, rounded half away
     * from zero */
    const int64_t n = (int64_t)code * 1200000;
    const int64_t half = 4194304;
    return (int32_t)(n >= 0 ? (n + half) / 8388608 : (n - half) / 8388608);
}
