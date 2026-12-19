/**
 * @file
 * @brief CRSF frame decoder and encoder.  See crsf.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "crsf.h"

#include <string.h>

uint8_t crsf_crc8(uint8_t crc, uint8_t value)
{
    crc = (uint8_t)(crc ^ value);
    for (unsigned i = 0u; i < 8u; ++i) {
        crc = (uint8_t)((crc & 0x80u) != 0u
                            ? (uint8_t)((crc << 1) ^ CRSF_CRC_POLY)
                            : (uint8_t)(crc << 1));
    }
    return crc;
}

void crsf_decoder_reset(crsf_decoder_t *d)
{
    if (d != NULL) {
        memset(d, 0, sizeof(*d));
    }
}

/**
 * @brief Drops the first held byte and counts it.
 * @param d The decoder.
 */
static void drop_first(crsf_decoder_t *d)
{
    --d->len;
    memmove(d->buf, d->buf + 1, d->len);
    ++d->resyncs;
}

bool crsf_decode_byte(crsf_decoder_t *d, uint8_t byte, crsf_frame_t *out)
{
    if (d == NULL) {
        return false;
    }
    d->buf[d->len++] = byte;
    while (d->len > 0u) {
        unsigned total;
        uint8_t crc = 0u;

        if (d->buf[0] != CRSF_SYNC) {
            drop_first(d);
            continue;
        }
        if (d->len < 2u) {
            break;
        }
        if (d->buf[1] < CRSF_LEN_MIN || d->buf[1] > CRSF_LEN_MAX) {
            drop_first(d);
            continue;
        }
        total = 2u + d->buf[1];
        if (d->len < total) {
            break;
        }
        /* The frame is whole; after a wrong CRC the buffer may hold more. */
        for (unsigned i = 2u; i + 1u < total; ++i) {
            crc = crsf_crc8(crc, d->buf[i]);
        }
        if (crc == d->buf[total - 1u]) {
            if (out != NULL) {
                memset(out, 0, sizeof(*out));
                out->type = d->buf[2];
                out->len = (uint8_t)(total - 4u);
                memcpy(out->payload, d->buf + 3, out->len);
            }
            memcpy(d->last, d->buf, total);
            d->last_len = (uint8_t)total;
            ++d->frames;
            d->len = (uint8_t)(d->len - total);
            memmove(d->buf, d->buf + total, d->len);
            return true;
        }
        ++d->bad_crc;
        drop_first(d);
    }
    return false;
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
