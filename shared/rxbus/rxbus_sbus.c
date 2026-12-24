/**
 * @file
 * @brief The S.BUS decoder behind the receiver bus interface.
 *        See rxbus_sbus.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_sbus.h"

#include <string.h>

/**
 * @brief The adapter behind an interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_sbus_t: base is the first member
 */
static rxbus_sbus_t *self(rxbus_t *b)
{
    return (rxbus_sbus_t *)b;
}

/**
 * @brief The adapter behind a const interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_sbus_t
 */
static const rxbus_sbus_t *self_c(const rxbus_t *b)
{
    return (const rxbus_sbus_t *)b;
}

/**
 * @brief Takes one byte; see rxbus_ops_t.
 * @param b      The bus.
 * @param byte   The byte.
 * @param now_us The time it arrived, us.
 * @param out    Receives a complete frame.
 * @return true when @p out holds a frame.
 */
static bool sbus_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                      rxbus_frame_t *out)
{
    rxbus_sbus_t *s = self(b);
    sbus_frame_t f;

    if (!sbus_decode_byte(&s->dec, byte, now_us, &f)) {
        return false;
    }
    memcpy(s->raw, s->dec.buf, sizeof(s->raw));
    s->last = f;
    s->raw_len = SBUS_FRAME_BYTES;
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            out->us[i] = sbus_to_us((sbus_scale_t)s->scale, f.channel[i]);
            out->raw[i] = f.channel[i];
        }
        out->has_raw = true;
        out->n = (uint8_t)SBUS_CHANNELS;
        out->n_sent = out->n;
        out->ch17 = f.ch17;
        out->ch18 = f.ch18;
        out->failsafe = f.failsafe;
        out->frame_lost = f.frame_lost;
    }
    return true;
}

/**
 * @brief Forgets the half-collected frame.
 * @param b The bus.
 */
static void sbus_resync(rxbus_t *b)
{
    rxbus_sbus_t *s = self(b);

    s->dec.len = 0u;
    s->dec.have_time = false;
}

/**
 * @brief Forgets everything.
 * @param b The bus.
 */
static void sbus_reset(rxbus_t *b)
{
    rxbus_sbus_t *s = self(b);

    sbus_decoder_reset(&s->dec);
    s->raw_len = 0u;
}

/**
 * @brief Reads the counters.
 * @param b   The bus.
 * @param out Receives them.
 */
static void sbus_stats(const rxbus_t *b, rxbus_stats_t *out)
{
    const rxbus_sbus_t *s = self_c(b);

    out->frames = s->dec.frames;
    out->resyncs = s->dec.resyncs;
    out->bad_tail = s->dec.bad_footer;
    out->cut = 0u;
}

/**
 * @brief Copies the newest frame's bytes.
 * @param b   The bus.
 * @param out Receives them.
 * @param max Room in @p out.
 * @return Bytes copied.
 */
static unsigned sbus_raw(const rxbus_t *b, uint8_t *out, unsigned max)
{
    const rxbus_sbus_t *s = self_c(b);
    const unsigned n = s->raw_len < max ? s->raw_len : max;

    memcpy(out, s->raw, n);
    return n;
}

/** @brief What the S.BUS bus implements. */
static const rxbus_ops_t k_ops = {
    .byte = sbus_byte,
    .resync = sbus_resync,
    .reset = sbus_reset,
    .stats = sbus_stats,
    .raw = sbus_raw,
};

rxbus_t *rxbus_sbus_init(rxbus_sbus_t *s)
{
    if (s == NULL) {
        return NULL;
    }
    memset(s, 0, sizeof(*s));
    s->base.id = RXBUS_SBUS;
    s->base.ops = &k_ops;
    sbus_decoder_reset(&s->dec);
    return &s->base;
}

void rxbus_sbus_scale(rxbus_sbus_t *s, unsigned scale)
{
    if (s != NULL) {
        s->scale = (uint8_t)(scale < (unsigned)SBUS_SCALE_COUNT
                                 ? scale : (unsigned)SBUS_SCALE_DEFAULT);
    }
}

unsigned rxbus_sbus_view(const rxbus_sbus_t *s, sbus_frame_t *frame,
                         sbus_decoder_t *dec, uint8_t *raw)
{
    if (s == NULL) {
        return 0u;
    }
    if (dec != NULL) {
        *dec = s->dec;
    }
    if (raw != NULL && s->raw_len != 0u) {
        memcpy(raw, s->raw, s->raw_len);
    }
    if (frame != NULL) {
        *frame = s->last;
    }
    return s->raw_len;
}
