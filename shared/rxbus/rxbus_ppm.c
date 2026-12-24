/**
 * @file
 * @brief The PPM sum signal behind the receiver bus interface.
 *        See rxbus_ppm.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxbus_ppm.h"

#include <string.h>

_Static_assert(PPMIN_CH_MAX <= RXBUS_CH_MAX, "a PPM frame fits an rxbus frame");
_Static_assert(RXBUS_PPM_RAW_MAX <= RXBUS_RAW_MAX, "the widths fit the raw view");

/**
 * @brief The adapter behind an interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_ppm_t: base is the first member
 */
static rxbus_ppm_t *self(rxbus_t *b)
{
    return (rxbus_ppm_t *)b;
}

/**
 * @brief The adapter behind a const interface pointer.
 * @param b an interface of a bus this file made
 * @return its rxbus_ppm_t
 */
static const rxbus_ppm_t *self_c(const rxbus_t *b)
{
    return (const rxbus_ppm_t *)b;
}

/**
 * @brief Writes a 16-bit value, low byte first.
 * @param at Where.
 * @param v  The value.
 */
static void put16(uint8_t *at, uint16_t v)
{
    at[0] = (uint8_t)(v & 0xFFu);
    at[1] = (uint8_t)(v >> 8);
}

/**
 * @brief Keeps a decoded frame as the interface's frame and as widths.
 * @param p   The bus.
 * @param f   The frame.
 * @param out Receives the interface's frame, or NULL.
 */
static void take_frame(rxbus_ppm_t *p, const ppmin_frame_t *f,
                       rxbus_frame_t *out)
{
    uint32_t sum = 0u;
    uint8_t *at = p->raw;

    for (unsigned i = 0u; i < f->n; ++i) {
        put16(at, f->slot_us[i]);
        at += 2;
        sum += f->slot_us[i];
    }
    /* frame_us is the slots plus the sync slot, which is two intervals of at
     * most 32767us: the difference fits 16 bits. */
    put16(at, (uint16_t)(f->frame_us - sum));
    put16(at + 2, f->mark_us);
    at[4] = f->negative ? 1u : 0u;
    p->raw_len = 5u + 2u * f->n;
    if (out != NULL) {
        memset(out, 0, sizeof(*out));
        out->n = f->n;
        out->n_sent = f->n;
        for (unsigned i = 0u; i < f->n; ++i) {
            out->us[i] = f->slot_us[i];
        }
    }
}

/**
 * @brief Takes one byte of an edge; see rxbus_ops_t.  The second byte of an
 *        edge completes it: the first is the low byte of the interval, the
 *        second holds its bits 8 to 14 and the level after the edge in bit 7.
 *        The stamp is not read.
 * @param b      The bus.
 * @param byte   The byte.
 * @param now_us Not used.
 * @param out    Receives a complete frame.
 * @return true when @p out holds a frame.
 */
static bool ppm_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                     rxbus_frame_t *out)
{
    rxbus_ppm_t *p = self(b);
    ppmin_frame_t f;

    (void)now_us;
    if (!p->half) {
        p->low = byte;
        p->half = true;
        return false;
    }
    p->half = false;
    if (!ppmin_edge(&p->dec, (byte & 0x80u) != 0u,
                    (uint16_t)(p->low | ((unsigned)(byte & 0x7Fu) << 8)),
                    &f)) {
        return false;
    }
    take_frame(p, &f, out);
    return true;
}

/**
 * @brief Drops the frame in progress and a half edge; see rxbus_ops_t.  A
 *        frame in progress is counted as cut.
 * @param b The bus.
 */
static void ppm_resync(rxbus_t *b)
{
    rxbus_ppm_t *p = self(b);

    if (p->dec.collecting || p->dec.sync_pending) {
        ++p->cut;
    }
    p->half = false;
    ppmin_resync(&p->dec);
}

/**
 * @brief Forgets everything.
 * @param b The bus.
 */
static void ppm_reset(rxbus_t *b)
{
    rxbus_ppm_t *p = self(b);

    ppmin_init(&p->dec);
    p->half = false;
    p->cut = 0u;
    p->raw_len = 0u;
}

/**
 * @brief Reads the counters: RESYNC counts the frames dropped for a glitch
 *        or a missed edge, the last counter the frames dropped for a slot
 *        outside its range or a channel count the lock does not hold.
 * @param b   The bus.
 * @param out Receives them.
 */
static void ppm_stats(const rxbus_t *b, rxbus_stats_t *out)
{
    const rxbus_ppm_t *p = self_c(b);
    ppmin_stats_t st;

    ppmin_stats(&p->dec, &st);
    out->frames = st.frames;
    out->resyncs = st.glitch + st.resync;
    out->bad_tail = st.bad_slot + st.bad_count;
    out->cut = p->cut;
}

/**
 * @brief Copies the newest frame as widths.
 * @param b   The bus.
 * @param out Receives them.
 * @param max Room in @p out.
 * @return Bytes copied.
 */
static unsigned ppm_raw(const rxbus_t *b, uint8_t *out, unsigned max)
{
    const rxbus_ppm_t *p = self_c(b);
    const unsigned n = p->raw_len < max ? p->raw_len : max;

    memcpy(out, p->raw, n);
    return n;
}

/** @brief What the PPM bus implements. */
static const rxbus_ops_t k_ops = {
    .byte = ppm_byte,
    .resync = ppm_resync,
    .reset = ppm_reset,
    .stats = ppm_stats,
    .raw = ppm_raw,
};

rxbus_t *rxbus_ppm_init(rxbus_ppm_t *p)
{
    if (p == NULL) {
        return NULL;
    }
    memset(p, 0, sizeof(*p));
    p->base.id = RXBUS_PPM;
    p->base.ops = &k_ops;
    ppmin_init(&p->dec);
    return &p->base;
}
