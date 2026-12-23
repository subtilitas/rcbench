/**
 * @file
 * @brief CRSF frame decoder and encoder.  See crsf.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "crsf.h"

#include <string.h>

/**
 * @brief The register after a byte, by the register XOR the byte: eight steps
 *        of the polynomial CRSF_CRC_POLY (0xD5).  test_crsf compares every
 *        entry with the steps.
 */
static const uint8_t k_crc[256] = {
    0x00u, 0xD5u, 0x7Fu, 0xAAu, 0xFEu, 0x2Bu, 0x81u, 0x54u,
    0x29u, 0xFCu, 0x56u, 0x83u, 0xD7u, 0x02u, 0xA8u, 0x7Du,
    0x52u, 0x87u, 0x2Du, 0xF8u, 0xACu, 0x79u, 0xD3u, 0x06u,
    0x7Bu, 0xAEu, 0x04u, 0xD1u, 0x85u, 0x50u, 0xFAu, 0x2Fu,
    0xA4u, 0x71u, 0xDBu, 0x0Eu, 0x5Au, 0x8Fu, 0x25u, 0xF0u,
    0x8Du, 0x58u, 0xF2u, 0x27u, 0x73u, 0xA6u, 0x0Cu, 0xD9u,
    0xF6u, 0x23u, 0x89u, 0x5Cu, 0x08u, 0xDDu, 0x77u, 0xA2u,
    0xDFu, 0x0Au, 0xA0u, 0x75u, 0x21u, 0xF4u, 0x5Eu, 0x8Bu,
    0x9Du, 0x48u, 0xE2u, 0x37u, 0x63u, 0xB6u, 0x1Cu, 0xC9u,
    0xB4u, 0x61u, 0xCBu, 0x1Eu, 0x4Au, 0x9Fu, 0x35u, 0xE0u,
    0xCFu, 0x1Au, 0xB0u, 0x65u, 0x31u, 0xE4u, 0x4Eu, 0x9Bu,
    0xE6u, 0x33u, 0x99u, 0x4Cu, 0x18u, 0xCDu, 0x67u, 0xB2u,
    0x39u, 0xECu, 0x46u, 0x93u, 0xC7u, 0x12u, 0xB8u, 0x6Du,
    0x10u, 0xC5u, 0x6Fu, 0xBAu, 0xEEu, 0x3Bu, 0x91u, 0x44u,
    0x6Bu, 0xBEu, 0x14u, 0xC1u, 0x95u, 0x40u, 0xEAu, 0x3Fu,
    0x42u, 0x97u, 0x3Du, 0xE8u, 0xBCu, 0x69u, 0xC3u, 0x16u,
    0xEFu, 0x3Au, 0x90u, 0x45u, 0x11u, 0xC4u, 0x6Eu, 0xBBu,
    0xC6u, 0x13u, 0xB9u, 0x6Cu, 0x38u, 0xEDu, 0x47u, 0x92u,
    0xBDu, 0x68u, 0xC2u, 0x17u, 0x43u, 0x96u, 0x3Cu, 0xE9u,
    0x94u, 0x41u, 0xEBu, 0x3Eu, 0x6Au, 0xBFu, 0x15u, 0xC0u,
    0x4Bu, 0x9Eu, 0x34u, 0xE1u, 0xB5u, 0x60u, 0xCAu, 0x1Fu,
    0x62u, 0xB7u, 0x1Du, 0xC8u, 0x9Cu, 0x49u, 0xE3u, 0x36u,
    0x19u, 0xCCu, 0x66u, 0xB3u, 0xE7u, 0x32u, 0x98u, 0x4Du,
    0x30u, 0xE5u, 0x4Fu, 0x9Au, 0xCEu, 0x1Bu, 0xB1u, 0x64u,
    0x72u, 0xA7u, 0x0Du, 0xD8u, 0x8Cu, 0x59u, 0xF3u, 0x26u,
    0x5Bu, 0x8Eu, 0x24u, 0xF1u, 0xA5u, 0x70u, 0xDAu, 0x0Fu,
    0x20u, 0xF5u, 0x5Fu, 0x8Au, 0xDEu, 0x0Bu, 0xA1u, 0x74u,
    0x09u, 0xDCu, 0x76u, 0xA3u, 0xF7u, 0x22u, 0x88u, 0x5Du,
    0xD6u, 0x03u, 0xA9u, 0x7Cu, 0x28u, 0xFDu, 0x57u, 0x82u,
    0xFFu, 0x2Au, 0x80u, 0x55u, 0x01u, 0xD4u, 0x7Eu, 0xABu,
    0x84u, 0x51u, 0xFBu, 0x2Eu, 0x7Au, 0xAFu, 0x05u, 0xD0u,
    0xADu, 0x78u, 0xD2u, 0x07u, 0x53u, 0x86u, 0x2Cu, 0xF9u,
};

uint8_t crsf_crc8(uint8_t crc, uint8_t value)
{
    return k_crc[(uint8_t)(crc ^ value)];
}

void crsf_decoder_reset(crsf_decoder_t *d)
{
    if (d != NULL) {
        memset(d, 0, sizeof(*d));
    }
}

/**
 * @brief Drops the first held byte and counts it.  The bytes behind it stay
 *        where they are.
 * @param d The decoder.
 */
static void drop_first(crsf_decoder_t *d)
{
    --d->len;
    ++d->head;
    ++d->resyncs;
}

/**
 * @brief The CRC of a frame's type and payload.
 * @param p The type byte.
 * @param n Bytes of both.
 * @return The register.
 */
static uint8_t crc_of(const uint8_t *p, unsigned n)
{
    uint8_t crc = 0u;

    for (const uint8_t *e = p + n; p != e; ++p) {
        crc = k_crc[crc ^ *p];
    }
    return crc;
}

/**
 * @brief The first whole frame among the held bytes.
 * @param d    The decoder.
 * @param out  Receives it; may be NULL.
 * @param idle No byte follows: a start whose frame is not whole is dropped.
 * @return     true for a frame with a right CRC.
 */
static bool scan(crsf_decoder_t *d, crsf_frame_t *out, bool idle)
{
    while (d->len > 0u) {
        const uint8_t *const b = d->buf + d->head;
        unsigned total;

        if (b[0] != CRSF_SYNC) {
            drop_first(d);
            continue;
        }
        if (d->len < 2u) {
            if (!idle) {
                break;
            }
            drop_first(d);
            continue;
        }
        if (b[1] < CRSF_LEN_MIN || b[1] > CRSF_LEN_MAX) {
            drop_first(d);
            continue;
        }
        total = 2u + b[1];
        if (d->len < total) {
            if (!idle) {
                break;
            }
            drop_first(d);
            continue;
        }
        /* The frame is whole; after a wrong CRC the buffer may hold more. */
        if (crc_of(b + 2, total - 3u) == b[total - 1u]) {
            if (out != NULL) {
                memset(out, 0, sizeof(*out));
                out->type = b[2];
                out->len = (uint8_t)(total - 4u);
                memcpy(out->payload, b + 3, out->len);
            }
            memcpy(d->last, b, total);
            d->last_len = (uint8_t)total;
            ++d->frames;
            d->len = (uint8_t)(d->len - total);
            d->head = (uint8_t)(d->head + total);
            return true;
        }
        ++d->bad_crc;
        drop_first(d);
    }
    return false;
}

bool crsf_decode_byte(crsf_decoder_t *d, uint8_t byte, crsf_frame_t *out)
{
    if (d == NULL) {
        return false;
    }
    if (d->len == 0u) {
        d->head = 0u;
    }
    if ((unsigned)d->head + d->len >= sizeof(d->buf)) {
        /* The held bytes, under CRSF_FRAME_MAX, go to the front: once in
         * CRSF_FRAME_MAX dropped bytes at most. */
        memmove(d->buf, d->buf + d->head, d->len);
        d->head = 0u;
    }
    d->buf[d->head + d->len] = byte;
    ++d->len;
    return scan(d, out, false);
}

bool crsf_decode_idle(crsf_decoder_t *d, crsf_frame_t *out)
{
    return d != NULL && scan(d, out, true);
}

bool crsf_unpack_channels(const uint8_t *payload, size_t len, uint16_t *ticks)
{
    if (payload == NULL || ticks == NULL || len < CRSF_RC_PAYLOAD) {
        return false;
    }
    for (unsigned ch = 0u; ch < CRSF_CHANNELS; ++ch) {
        const unsigned bit = ch * 11u;
        const unsigned at = bit / 8u;
        const uint32_t win = (uint32_t)payload[at]
                             | ((uint32_t)payload[at + 1u] << 8)
                             | ((uint32_t)(at + 2u < CRSF_RC_PAYLOAD
                                               ? payload[at + 2u] : 0u) << 16);

        ticks[ch] = (uint16_t)((win >> (bit % 8u)) & 0x7FFu);
    }
    return true;
}

void crsf_pack_channels(const uint16_t *ticks, uint8_t *payload)
{
    memset(payload, 0, CRSF_RC_PAYLOAD);
    for (unsigned ch = 0u; ch < CRSF_CHANNELS; ++ch) {
        const unsigned bit = ch * 11u;
        const unsigned at = bit / 8u;
        const uint32_t win = (uint32_t)(ticks[ch] & 0x7FFu) << (bit % 8u);

        payload[at] |= (uint8_t)(win & 0xFFu);
        payload[at + 1u] |= (uint8_t)((win >> 8) & 0xFFu);
        if (at + 2u < CRSF_RC_PAYLOAD) {
            payload[at + 2u] |= (uint8_t)((win >> 16) & 0xFFu);
        }
    }
}

uint16_t crsf_to_us(uint16_t ticks)
{
    const int t = ticks > CRSF_TICKS_MAX ? (int)CRSF_TICKS_MAX : (int)ticks;
    /* (t - 992) * 5 / 8, rounded half up: add 4 and divide toward minus
     * infinity. */
    int v = (t - (int)CRSF_TICKS_CENTER) * 5 + 4;

    v = (v >= 0) ? v / 8 : -((-v + 7) / 8);
    return (uint16_t)(1500 + v);
}

uint16_t crsf_from_us(uint16_t us)
{
    /* (us - 1500) * 8 / 5 + 992, rounded half up. */
    int v = ((int)us - 1500) * 8 + 2;

    v = (v >= 0) ? v / 5 : -((-v + 4) / 5);
    v += (int)CRSF_TICKS_CENTER;
    if (v < 0) {
        return 0u;
    }
    return (uint16_t)(v > (int)CRSF_TICKS_MAX ? (int)CRSF_TICKS_MAX : v);
}

bool crsf_unpack_link(const uint8_t *p, size_t len, crsf_link_t *out)
{
    if (p == NULL || out == NULL || len < CRSF_LINK_PAYLOAD) {
        return false;
    }
    out->up_rssi_ant1 = p[0];
    out->up_rssi_ant2 = p[1];
    out->up_lq = p[2];
    out->up_snr = (int8_t)p[3];
    out->active_ant = p[4];
    out->rf_profile = p[5];
    out->up_rf_power = p[6];
    out->down_rssi = p[7];
    out->down_lq = p[8];
    out->down_snr = (int8_t)p[9];
    return true;
}

int16_t crsf_rssi_dbm(const crsf_link_t *l)
{
    unsigned m;

    if (l == NULL) {
        return 0;
    }
    m = l->up_rssi_ant1;
    if (m == 0u || (l->up_rssi_ant2 != 0u && l->up_rssi_ant2 < m)) {
        m = l->up_rssi_ant2;
    }
    return (int16_t)(-(int)m);
}

size_t crsf_encode(uint8_t type, const uint8_t *payload, size_t len,
                   uint8_t *out, size_t cap)
{
    uint8_t crc;

    if (out == NULL || len > CRSF_PAYLOAD_MAX || cap < len + 4u
        || (payload == NULL && len != 0u)) {
        return 0u;
    }
    out[0] = (uint8_t)CRSF_SYNC;
    out[1] = (uint8_t)(len + 2u);
    out[2] = type;
    if (len != 0u) {
        memcpy(out + 3, payload, len);
    }
    crc = crsf_crc8(0u, type);
    for (size_t i = 0u; i < len; ++i) {
        crc = crsf_crc8(crc, payload[i]);
    }
    out[3u + len] = crc;
    return len + 4u;
}
