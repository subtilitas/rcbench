/**
 * @file
 * @brief SUMD frame decoder and encoder.  See sumd.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sumd.h"

#include <string.h>

/**
 * @brief Eight steps of the polynomial SUMD_CRC_POLY (0x1021) on a register
 *        that holds the index in its high byte.  test_sumd compares every
 *        entry with the steps.
 */
static const uint16_t k_crc[256] = {
    0x0000u, 0x1021u, 0x2042u, 0x3063u, 0x4084u, 0x50A5u, 0x60C6u, 0x70E7u,
    0x8108u, 0x9129u, 0xA14Au, 0xB16Bu, 0xC18Cu, 0xD1ADu, 0xE1CEu, 0xF1EFu,
    0x1231u, 0x0210u, 0x3273u, 0x2252u, 0x52B5u, 0x4294u, 0x72F7u, 0x62D6u,
    0x9339u, 0x8318u, 0xB37Bu, 0xA35Au, 0xD3BDu, 0xC39Cu, 0xF3FFu, 0xE3DEu,
    0x2462u, 0x3443u, 0x0420u, 0x1401u, 0x64E6u, 0x74C7u, 0x44A4u, 0x5485u,
    0xA56Au, 0xB54Bu, 0x8528u, 0x9509u, 0xE5EEu, 0xF5CFu, 0xC5ACu, 0xD58Du,
    0x3653u, 0x2672u, 0x1611u, 0x0630u, 0x76D7u, 0x66F6u, 0x5695u, 0x46B4u,
    0xB75Bu, 0xA77Au, 0x9719u, 0x8738u, 0xF7DFu, 0xE7FEu, 0xD79Du, 0xC7BCu,
    0x48C4u, 0x58E5u, 0x6886u, 0x78A7u, 0x0840u, 0x1861u, 0x2802u, 0x3823u,
    0xC9CCu, 0xD9EDu, 0xE98Eu, 0xF9AFu, 0x8948u, 0x9969u, 0xA90Au, 0xB92Bu,
    0x5AF5u, 0x4AD4u, 0x7AB7u, 0x6A96u, 0x1A71u, 0x0A50u, 0x3A33u, 0x2A12u,
    0xDBFDu, 0xCBDCu, 0xFBBFu, 0xEB9Eu, 0x9B79u, 0x8B58u, 0xBB3Bu, 0xAB1Au,
    0x6CA6u, 0x7C87u, 0x4CE4u, 0x5CC5u, 0x2C22u, 0x3C03u, 0x0C60u, 0x1C41u,
    0xEDAEu, 0xFD8Fu, 0xCDECu, 0xDDCDu, 0xAD2Au, 0xBD0Bu, 0x8D68u, 0x9D49u,
    0x7E97u, 0x6EB6u, 0x5ED5u, 0x4EF4u, 0x3E13u, 0x2E32u, 0x1E51u, 0x0E70u,
    0xFF9Fu, 0xEFBEu, 0xDFDDu, 0xCFFCu, 0xBF1Bu, 0xAF3Au, 0x9F59u, 0x8F78u,
    0x9188u, 0x81A9u, 0xB1CAu, 0xA1EBu, 0xD10Cu, 0xC12Du, 0xF14Eu, 0xE16Fu,
    0x1080u, 0x00A1u, 0x30C2u, 0x20E3u, 0x5004u, 0x4025u, 0x7046u, 0x6067u,
    0x83B9u, 0x9398u, 0xA3FBu, 0xB3DAu, 0xC33Du, 0xD31Cu, 0xE37Fu, 0xF35Eu,
    0x02B1u, 0x1290u, 0x22F3u, 0x32D2u, 0x4235u, 0x5214u, 0x6277u, 0x7256u,
    0xB5EAu, 0xA5CBu, 0x95A8u, 0x8589u, 0xF56Eu, 0xE54Fu, 0xD52Cu, 0xC50Du,
    0x34E2u, 0x24C3u, 0x14A0u, 0x0481u, 0x7466u, 0x6447u, 0x5424u, 0x4405u,
    0xA7DBu, 0xB7FAu, 0x8799u, 0x97B8u, 0xE75Fu, 0xF77Eu, 0xC71Du, 0xD73Cu,
    0x26D3u, 0x36F2u, 0x0691u, 0x16B0u, 0x6657u, 0x7676u, 0x4615u, 0x5634u,
    0xD94Cu, 0xC96Du, 0xF90Eu, 0xE92Fu, 0x99C8u, 0x89E9u, 0xB98Au, 0xA9ABu,
    0x5844u, 0x4865u, 0x7806u, 0x6827u, 0x18C0u, 0x08E1u, 0x3882u, 0x28A3u,
    0xCB7Du, 0xDB5Cu, 0xEB3Fu, 0xFB1Eu, 0x8BF9u, 0x9BD8u, 0xABBBu, 0xBB9Au,
    0x4A75u, 0x5A54u, 0x6A37u, 0x7A16u, 0x0AF1u, 0x1AD0u, 0x2AB3u, 0x3A92u,
    0xFD2Eu, 0xED0Fu, 0xDD6Cu, 0xCD4Du, 0xBDAAu, 0xAD8Bu, 0x9DE8u, 0x8DC9u,
    0x7C26u, 0x6C07u, 0x5C64u, 0x4C45u, 0x3CA2u, 0x2C83u, 0x1CE0u, 0x0CC1u,
    0xEF1Fu, 0xFF3Eu, 0xCF5Du, 0xDF7Cu, 0xAF9Bu, 0xBFBAu, 0x8FD9u, 0x9FF8u,
    0x6E17u, 0x7E36u, 0x4E55u, 0x5E74u, 0x2E93u, 0x3EB2u, 0x0ED1u, 0x1EF0u,
};

uint16_t sumd_crc16(uint16_t crc, uint8_t value)
{
    return (uint16_t)((crc << 8) ^ k_crc[(uint8_t)((crc >> 8) ^ value)]);
}

uint16_t sumd_to_us(uint16_t value)
{
    return (uint16_t)(((uint32_t)value + 4u) / 8u);
}

uint16_t sumd_from_us(uint16_t us)
{
    return us > 8191u ? 65535u : (uint16_t)(us * 8u);
}

void sumd_decoder_reset(sumd_decoder_t *d)
{
    if (d != NULL) {
        memset(d, 0, sizeof(*d));
        d->seed = (uint16_t)SUMD_CRC_SEED;
    }
}

void sumd_decoder_seed(sumd_decoder_t *d, uint16_t seed)
{
    if (d != NULL) {
        d->seed = seed;
    }
}

/**
 * @brief Drops the first held byte and counts it.  The bytes behind it stay
 *        where they are.
 * @param d The decoder.
 */
static void drop_first(sumd_decoder_t *d)
{
    --d->len;
    ++d->head;
    ++d->resyncs;
}

/**
 * @brief The CRC over a frame's header and data.
 * @param crc The register's start.
 * @param p   The vendor byte.
 * @param n   Bytes of both.
 * @return The register.
 */
static uint16_t crc_of(uint16_t crc, const uint8_t *p, unsigned n)
{
    for (const uint8_t *e = p + n; p != e; ++p) {
        crc = (uint16_t)((crc << 8) ^ k_crc[(crc >> 8) ^ *p]);
    }
    return crc;
}

/**
 * @brief Unpacks a complete frame.
 * @param b   Its bytes.
 * @param out Receives it; may be NULL.
 */
static void unpack(const uint8_t *b, sumd_frame_t *out)
{
    const unsigned n = b[2];

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->n = (uint8_t)n;
    out->failsafe = b[1] == SUMD_STATUS_FAILSAFE;
    for (unsigned i = 0u; i < n; ++i) {
        out->value[i] = (uint16_t)(((unsigned)b[SUMD_HEADER_BYTES + 2u * i] << 8)
                                   | b[SUMD_HEADER_BYTES + 2u * i + 1u]);
    }
}

bool sumd_decode_byte(sumd_decoder_t *d, uint8_t byte, uint32_t now_us,
                      sumd_frame_t *out)
{
    if (d == NULL) {
        return false;
    }
    if (d->have_time && d->len > 0u
        && (uint32_t)(now_us - d->last_byte_us) >= SUMD_GAP_US) {
        d->resyncs += d->len;
        d->len = 0u;
    }
    d->last_byte_us = now_us;
    d->have_time = true;
    if (d->len == 0u) {
        d->head = 0u;
    }
    if ((unsigned)d->head + d->len >= sizeof(d->buf)) {
        /* The held bytes, under SUMD_FRAME_MAX, go to the front: once in
         * SUMD_FRAME_MAX dropped bytes at most. */
        memmove(d->buf, d->buf + d->head, d->len);
        d->head = 0u;
    }
    d->buf[d->head + d->len] = byte;
    ++d->len;

    while (d->len > 0u) {
        const uint8_t *const b = d->buf + d->head;
        unsigned need;

        if (b[0] != SUMD_VENDOR) {
            drop_first(d);
            continue;
        }
        if (d->len >= 2u && b[1] != SUMD_STATUS_LIVE
            && b[1] != SUMD_STATUS_FAILSAFE) {
            drop_first(d);
            continue;
        }
        if (d->len < SUMD_HEADER_BYTES) {
            break;
        }
        if (b[2] < SUMD_CH_MIN || b[2] > SUMD_CH_MAX) {
            drop_first(d);
            continue;
        }
        need = SUMD_HEADER_BYTES + 2u * b[2] + SUMD_CRC_BYTES;
        if (d->len < need) {
            break;
        }
        /* The frame is whole; after a wrong CRC the buffer may hold more. */
        if (crc_of(d->seed, b, need - SUMD_CRC_BYTES)
            == (uint16_t)(((unsigned)b[need - 2u] << 8) | b[need - 1u])) {
            unpack(b, out);
            memcpy(d->last, b, need);
            d->last_len = (uint8_t)need;
            ++d->frames;
            d->len = (uint8_t)(d->len - need);
            d->head = (uint8_t)(d->head + need);
            return true;
        }
        ++d->bad_crc;
        drop_first(d);
    }
    return false;
}

size_t sumd_encode(const sumd_frame_t *f, uint8_t *out, size_t cap)
{
    unsigned at = 0u;
    uint16_t crc;
    size_t total;

    if (f == NULL || out == NULL || f->n < SUMD_CH_MIN || f->n > SUMD_CH_MAX) {
        return 0u;
    }
    total = SUMD_HEADER_BYTES + 2u * (size_t)f->n + SUMD_CRC_BYTES;
    if (cap < total) {
        return 0u;
    }
    out[at++] = (uint8_t)SUMD_VENDOR;
    out[at++] = f->failsafe ? (uint8_t)SUMD_STATUS_FAILSAFE
                            : (uint8_t)SUMD_STATUS_LIVE;
    out[at++] = f->n;
    for (unsigned i = 0u; i < f->n; ++i) {
        out[at++] = (uint8_t)(f->value[i] >> 8);
        out[at++] = (uint8_t)(f->value[i] & 0xFFu);
    }
    crc = (uint16_t)SUMD_CRC_SEED;
    for (unsigned i = 0u; i < at; ++i) {
        crc = sumd_crc16(crc, out[i]);
    }
    out[at++] = (uint8_t)(crc >> 8);
    out[at++] = (uint8_t)(crc & 0xFFu);
    return at;
}
