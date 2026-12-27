/**
 * @file
 * @brief A sensor's sample clock timed against the host's (vibe_clock.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "vibe_clock.h"

#include <string.h>

void vibe_clock_init(vibe_clock_t *c, uint32_t nominal_mhz)
{
    memset(c, 0, sizeof(*c));
    c->nominal_mhz = nominal_mhz ? nominal_mhz : 1u;
}

/**
 * @brief The oldest kept mark.
 *
 * @param c  The state, with at least one mark.
 * @return   A pointer to the mark.
 */
static const vibe_clock_mark_t *oldest(const vibe_clock_t *c)
{
    const uint32_t i = (c->at + VIBE_CLOCK_MARKS - c->count) % VIBE_CLOCK_MARKS;
    return &c->m[i];
}

/**
 * @brief The newest kept mark.
 *
 * @param c  The state, with at least one mark.
 * @return   A pointer to the mark.
 */
static const vibe_clock_mark_t *newest(const vibe_clock_t *c)
{
    return &c->m[(c->at + VIBE_CLOCK_MARKS - 1u) % VIBE_CLOCK_MARKS];
}

/**
 * @brief Keeps a mark, dropping the oldest when the ring is full.
 *
 * @param c     The state.
 * @param n     The sample number.
 * @param t_us  The stamp, us.
 */
static void keep(vibe_clock_t *c, uint32_t n, uint64_t t_us)
{
    c->m[c->at].n = n;
    c->m[c->at].t_us = t_us;
    c->at = (c->at + 1u) % VIBE_CLOCK_MARKS;
    if (c->count < VIBE_CLOCK_MARKS) {
        ++c->count;
    }
}

uint32_t vibe_clock_rate_mhz(const vibe_clock_t *c)
{
    if (c->count < 2u) {
        return c->nominal_mhz;
    }
    const vibe_clock_mark_t *a = oldest(c);
    const vibe_clock_mark_t *b = newest(c);
    const uint64_t dt = b->t_us - a->t_us;
    if (dt < VIBE_CLOCK_SPAN_MIN_US) {
        return c->nominal_mhz;
    }
    const uint64_t dn = (uint32_t)(b->n - a->n);
    return (uint32_t)((dn * 1000000000ull + dt / 2u) / dt);
}

vibe_clock_res_t vibe_clock_mark(vibe_clock_t *c, uint32_t n, uint64_t t_us)
{
    if (c->count == 0u) {
        keep(c, n, t_us);
        return VIBE_CLOCK_TAKEN;
    }
    const vibe_clock_mark_t *b = newest(c);
    const int32_t dn = (int32_t)(n - b->n);
    if (dn <= 0 || t_us <= b->t_us) {
        return VIBE_CLOCK_REFUSED;
    }
    /* Where the rate so far puts this mark, in samples. */
    const uint64_t rate = vibe_clock_rate_mhz(c);
    const uint64_t want = ((t_us - b->t_us) * rate + 500000000ull) / 1000000000ull;
    const uint64_t got = (uint64_t)dn;
    const uint64_t off = got > want ? got - want : want - got;
    if (off > VIBE_CLOCK_GAP_SAMPLES) {
        const uint32_t nominal = c->nominal_mhz;
        const uint32_t gaps = c->gaps + 1u;
        vibe_clock_init(c, nominal);
        c->gaps = gaps;
        keep(c, n, t_us);
        return VIBE_CLOCK_GAP;
    }
    keep(c, n, t_us);
    return VIBE_CLOCK_TAKEN;
}

uint64_t vibe_clock_time(const vibe_clock_t *c, uint32_t n)
{
    if (c->count == 0u) {
        return 0u;
    }
    const vibe_clock_mark_t *b = newest(c);
    const int32_t dn = (int32_t)(n - b->n);
    const uint64_t rate = vibe_clock_rate_mhz(c);
    const uint64_t mag = (uint64_t)(dn < 0 ? -(int64_t)dn : dn);
    const uint64_t dt = (mag * 1000000000ull + rate / 2u) / rate;
    return dn < 0 ? b->t_us - dt : b->t_us + dt;
}
