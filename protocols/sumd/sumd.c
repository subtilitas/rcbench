/**
 * @file
 * @brief SUMD frame decoder and encoder.  See sumd.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "sumd.h"

#include <string.h>

uint16_t sumd_crc16(uint16_t crc, uint8_t value)
{
    crc = (uint16_t)(crc ^ ((uint16_t)value << 8));
    for (unsigned i = 0u; i < 8u; ++i) {
        crc = (uint16_t)((crc & 0x8000u) != 0u
                             ? (uint16_t)((crc << 1) ^ SUMD_CRC_POLY)
                             : (uint16_t)(crc << 1));
    }
    return crc;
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
 * @brief Drops the first held byte and counts it.
 * @param d The decoder.
 */
static void drop_first(sumd_decoder_t *d)
{
    --d->len;
    memmove(d->buf, d->buf + 1, d->len);
    ++d->resyncs;
}

/**
 * @brief The CRC over the first @p n held bytes.
 * @param d The decoder.
 * @param n How many.
 * @return The register.
 */
static uint16_t held_crc(const sumd_decoder_t *d, unsigned n)
{
    uint16_t crc = d->seed;

    for (unsigned i = 0u; i < n; ++i) {
        crc = sumd_crc16(crc, d->buf[i]);
    }
    return crc;
}

/**
 * @brief Unpacks the complete frame held.
 * @param d   The decoder.
 * @param out Receives it; may be NULL.
 */
static void unpack(const sumd_decoder_t *d, sumd_frame_t *out)
{
    const unsigned n = d->buf[2];

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->n = (uint8_t)n;
    out->failsafe = d->buf[1] == SUMD_STATUS_FAILSAFE;
    for (unsigned i = 0u; i < n; ++i) {
        out->value[i] = (uint16_t)(((unsigned)d->buf[SUMD_HEADER_BYTES + 2u * i]
                                    << 8)
                                   | d->buf[SUMD_HEADER_BYTES + 2u * i + 1u]);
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
    d->buf[d->len++] = byte;

    while (d->len > 0u) {
        unsigned need;

        if (d->buf[0] != SUMD_VENDOR) {
            drop_first(d);
            continue;
        }
        if (d->len >= 2u && d->buf[1] != SUMD_STATUS_LIVE
            && d->buf[1] != SUMD_STATUS_FAILSAFE) {
            drop_first(d);
            continue;
        }
        if (d->len < SUMD_HEADER_BYTES) {
            break;
        }
        if (d->buf[2] < SUMD_CH_MIN || d->buf[2] > SUMD_CH_MAX) {
            drop_first(d);
            continue;
        }
        need = SUMD_HEADER_BYTES + 2u * d->buf[2] + SUMD_CRC_BYTES;
        if (d->len < need) {
            break;
        }
        /* The frame is whole; after a wrong CRC the buffer may hold more. */
        if (held_crc(d, need - SUMD_CRC_BYTES)
            == (uint16_t)(((unsigned)d->buf[need - 2u] << 8)
                          | d->buf[need - 1u])) {
            unpack(d, out);
            memcpy(d->last, d->buf, need);
            d->last_len = (uint8_t)need;
            ++d->frames;
            d->len = (uint8_t)(d->len - need);
            memmove(d->buf, d->buf + need, d->len);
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
