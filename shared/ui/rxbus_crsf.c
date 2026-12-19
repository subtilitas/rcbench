/**
 * @file
 * @brief The CRSF decoder behind the receiver bus interface.
 *        See rxbus_crsf.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_crsf.h"

#include <string.h>

/** @brief The adapter behind an interface pointer. */
static rxbus_crsf_t *self(rxbus_t *b)
{
    return (rxbus_crsf_t *)b;
}

/** @brief The adapter behind a const interface pointer. */
static const rxbus_crsf_t *self_c(const rxbus_t *b)
{
    return (const rxbus_crsf_t *)b;
}

/**
 * @brief Takes one byte; see rxbus_ops_t.
 * @param b      The bus.
 * @param byte   The byte.
 * @param now_us The time it arrived, us.
 * @param out    Receives an RC channels frame.
 * @return true when @p out holds an RC channels frame.
 */
static bool crsf_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                      rxbus_frame_t *out)
{
    rxbus_crsf_t *s = self(b);
    crsf_frame_t f;
    uint16_t ticks[CRSF_CHANNELS];

    s->last_us = now_us;
    if (!crsf_decode_byte(&s->dec, byte, &f)) {
        return false;
    }
    if (f.type == CRSF_TYPE_LINK_STATS) {
        if (crsf_unpack_link(f.payload, f.len, &s->link)) {
            s->have_link = true;
            s->link_us = now_us;
        }
        return false;
    }
    if (f.type != CRSF_TYPE_RC
        || !crsf_unpack_channels(f.payload, f.len, ticks)) {
        return false;
    }
    /* The complete frame stays in the decoder's buffer until the next byte. */
    s->raw_len = 4u + f.len;
    memcpy(s->raw, s->dec.buf, s->raw_len);
    ++s->rc_frames;
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        out->n = (uint8_t)CRSF_CHANNELS;
        for (unsigned i = 0u; i < CRSF_CHANNELS; ++i) {
            out->us[i] = crsf_to_us(ticks[i]);
        }
    }
    return true;
}

/**
 * @brief Forgets the half-collected frame.
 * @param b The bus.
 */
static void crsf_resync(rxbus_t *b)
{
    self(b)->dec.len = 0u;
}

/**
 * @brief Forgets everything.
 * @param b The bus.
 */
static void crsf_reset(rxbus_t *b)
{
    rxbus_crsf_t *s = self(b);

    crsf_decoder_reset(&s->dec);
    s->raw_len = 0u;
    s->rc_frames = 0u;
    s->have_link = false;
    s->link_us = 0u;
    s->last_us = 0u;
}

/**
 * @brief Reads the counters: RC frames taken, bytes dropped, wrong CRCs.
 * @param b   The bus.
 * @param out Receives them.
 */
static void crsf_stats(const rxbus_t *b, rxbus_stats_t *out)
{
    const rxbus_crsf_t *s = self_c(b);

    out->frames = s->rc_frames;
    out->resyncs = s->dec.resyncs;
    out->bad_tail = s->dec.bad_crc;
}

/**
 * @brief Copies the newest RC frame's bytes.
 * @param b   The bus.
 * @param out Receives them.
 * @param max Room in @p out.
 * @return Bytes copied.
 */
static unsigned crsf_raw(const rxbus_t *b, uint8_t *out, unsigned max)
{
    const rxbus_crsf_t *s = self_c(b);
    const unsigned n = s->raw_len < max ? s->raw_len : max;

    memcpy(out, s->raw, n);
    return n;
}

/**
 * @brief The link statistics, while they are fresh.
 * @param b   The bus.
 * @param out Receives them.
 * @return true when a link statistics frame arrived within 3s of the newest
 *         byte.
 */
static bool crsf_link(const rxbus_t *b, rxbus_link_t *out)
{
    const rxbus_crsf_t *s = self_c(b);

    if (!s->have_link
        || (uint32_t)(s->last_us - s->link_us) > RXBUS_CRSF_LINK_FRESH_US) {
        return false;
    }
    out->rssi_dbm = crsf_rssi_dbm(&s->link);
    out->lq = s->link.up_lq;
    out->snr = s->link.up_snr;
    return true;
}

/** @brief What the CRSF bus implements. */
static const rxbus_ops_t k_ops = {
    .byte = crsf_byte,
    .resync = crsf_resync,
    .reset = crsf_reset,
    .stats = crsf_stats,
    .raw = crsf_raw,
    .link = crsf_link,
};

rxbus_t *rxbus_crsf_init(rxbus_crsf_t *s)
{
    if (s == NULL) {
        return NULL;
    }
    memset(s, 0, sizeof(*s));
    s->base.id = RXBUS_CRSF;
    s->base.ops = &k_ops;
    crsf_decoder_reset(&s->dec);
    return &s->base;
}
