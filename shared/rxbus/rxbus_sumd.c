/**
 * @file
 * @brief The SUMD decoder behind the receiver bus interface.
 *        See rxbus_sumd.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_sumd.h"

#include <string.h>

/**
 * @brief The adapter behind an interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_sumd_t: base is the first member
 */
static rxbus_sumd_t *self(rxbus_t *b)
{
    return (rxbus_sumd_t *)b;
}

/**
 * @brief The adapter behind a const interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_sumd_t
 */
static const rxbus_sumd_t *self_c(const rxbus_t *b)
{
    return (const rxbus_sumd_t *)b;
}

/**
 * @brief Takes one byte; see rxbus_ops_t.
 * @param b      The bus.
 * @param byte   The byte.
 * @param now_us The time it arrived, us.
 * @param out    Receives a complete frame.
 * @return true when @p out holds a frame.
 */
static bool sumd_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                      rxbus_frame_t *out)
{
    rxbus_sumd_t *s = self(b);
    sumd_frame_t f;

    if (!sumd_decode_byte(&s->dec, byte, now_us, &f)) {
        return false;
    }
    s->raw_len = s->dec.last_len;
    memcpy(s->raw, s->dec.last, s->raw_len);
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        out->n = f.n < RXBUS_CH_MAX ? f.n : (uint8_t)RXBUS_CH_MAX;
        out->n_sent = f.n;
        for (unsigned i = 0u; i < out->n; ++i) {
            out->us[i] = sumd_to_us(f.value[i]);
        }
        out->failsafe = f.failsafe;
    }
    return true;
}

/**
 * @brief Forgets the half-collected frame.
 * @param b The bus.
 */
static void sumd_resync(rxbus_t *b)
{
    rxbus_sumd_t *s = self(b);

    s->dec.len = 0u;
    s->dec.have_time = false;
}

/**
 * @brief Forgets everything.
 * @param b The bus.
 */
static void sumd_reset(rxbus_t *b)
{
    rxbus_sumd_t *s = self(b);

    sumd_decoder_reset(&s->dec);
    s->raw_len = 0u;
}

/**
 * @brief Reads the counters.
 * @param b   The bus.
 * @param out Receives them.
 */
static void sumd_stats(const rxbus_t *b, rxbus_stats_t *out)
{
    const rxbus_sumd_t *s = self_c(b);

    out->frames = s->dec.frames;
    out->resyncs = s->dec.resyncs;
    out->bad_tail = s->dec.bad_crc;
    out->cut = 0u;
}

/**
 * @brief Copies the newest frame's bytes.
 * @param b   The bus.
 * @param out Receives them.
 * @param max Room in @p out.
 * @return Bytes copied.
 */
static unsigned sumd_raw(const rxbus_t *b, uint8_t *out, unsigned max)
{
    const rxbus_sumd_t *s = self_c(b);
    const unsigned n = s->raw_len < max ? s->raw_len : max;

    memcpy(out, s->raw, n);
    return n;
}

/** @brief What the SUMD bus implements. */
static const rxbus_ops_t k_ops = {
    .byte = sumd_byte,
    .resync = sumd_resync,
    .reset = sumd_reset,
    .stats = sumd_stats,
    .raw = sumd_raw,
};

rxbus_t *rxbus_sumd_init(rxbus_sumd_t *s)
{
    if (s == NULL) {
        return NULL;
    }
    memset(s, 0, sizeof(*s));
    s->base.id = RXBUS_SUMD;
    s->base.ops = &k_ops;
    sumd_decoder_reset(&s->dec);
    return &s->base;
}
