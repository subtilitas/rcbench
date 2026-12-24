/**
 * @file
 * @brief The JETI EX Bus decoder behind the receiver bus interface.
 *        See rxbus_exbus.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_exbus.h"

#include <string.h>

/**
 * @brief The adapter behind an interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_exbus_t: base is the first member
 */
static rxbus_exbus_t *self(rxbus_t *b)
{
    return (rxbus_exbus_t *)b;
}

/**
 * @brief The adapter behind a const interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_exbus_t
 */
static const rxbus_exbus_t *self_c(const rxbus_t *b)
{
    return (const rxbus_exbus_t *)b;
}

/**
 * @brief Takes one byte; see rxbus_ops_t.
 * @param b      The bus.
 * @param byte   The byte.
 * @param now_us The time it arrived, us; EX Bus has no timing rule.
 * @param out    Receives a packet's channels.
 * @return true when @p out holds the channels of a packet.
 */
static bool exbus_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                       rxbus_frame_t *out)
{
    rxbus_exbus_t *s = self(b);
    exbus_packet_t p;
    uint16_t counts[RXBUS_CH_MAX];
    unsigned n;

    (void)now_us;
    if (!exbus_decode_byte(&s->dec, byte, &p)) {
        return false;
    }
    n = exbus_channels(&p, counts, RXBUS_CH_MAX);
    if (n == 0u) {
        return false;     /* a request, or a packet with no channel block */
    }
    s->raw_len = p.len < sizeof(s->raw) ? p.len : (unsigned)sizeof(s->raw);
    memcpy(s->raw, p.bytes, s->raw_len);
    ++s->ch_packets;
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        out->n = (uint8_t)(n < RXBUS_CH_MAX ? n : RXBUS_CH_MAX);
        out->n_sent = (uint8_t)n;
        for (unsigned i = 0u; i < out->n; ++i) {
            out->us[i] = exbus_to_us(counts[i]);
        }
    }
    return true;
}

/**
 * @brief Forgets the half-collected packet.
 * @param b The bus.
 */
static void exbus_resync(rxbus_t *b)
{
    self(b)->dec.len = 0u;
}

/**
 * @brief Forgets everything.
 * @param b The bus.
 */
static void exbus_reset(rxbus_t *b)
{
    rxbus_exbus_t *s = self(b);

    exbus_decoder_reset(&s->dec);
    s->raw_len = 0u;
    s->ch_packets = 0u;
}

/**
 * @brief Reads the counters: channel packets taken, bytes dropped, wrong CRCs.
 * @param b   The bus.
 * @param out Receives them.
 */
static void exbus_stats(const rxbus_t *b, rxbus_stats_t *out)
{
    const rxbus_exbus_t *s = self_c(b);

    out->frames = s->ch_packets;
    out->resyncs = s->dec.resyncs;
    out->bad_tail = s->dec.bad_crc;
    out->cut = 0u;
}

/**
 * @brief Copies the newest channel packet's bytes.
 * @param b   The bus.
 * @param out Receives them.
 * @param max Room in @p out.
 * @return Bytes copied.
 */
static unsigned exbus_raw(const rxbus_t *b, uint8_t *out, unsigned max)
{
    const rxbus_exbus_t *s = self_c(b);
    const unsigned n = s->raw_len < max ? s->raw_len : max;

    memcpy(out, s->raw, n);
    return n;
}

/** @brief What the EX Bus bus implements. */
static const rxbus_ops_t k_ops = {
    .byte = exbus_byte,
    .resync = exbus_resync,
    .reset = exbus_reset,
    .stats = exbus_stats,
    .raw = exbus_raw,
};

rxbus_t *rxbus_exbus_init(rxbus_exbus_t *s, rxbus_id_t id)
{
    if (s == NULL) {
        return NULL;
    }
    memset(s, 0, sizeof(*s));
    s->base.id = id == RXBUS_EXBUS_FAST ? RXBUS_EXBUS_FAST : RXBUS_EXBUS;
    s->base.ops = &k_ops;
    exbus_decoder_reset(&s->dec);
    return &s->base;
}
