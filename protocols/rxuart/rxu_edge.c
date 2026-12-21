/**
 * @file rxu_edge.c
 * @brief The edge reader of the PPM line's DMA ring; see rxu_edge.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxu_edge.h"

/** @brief The mask that wraps an entry's index. */
#define RING_MASK (RXU_RING_ENTRIES - 1u)

void rxu_edge_init(rxu_edge_t *e)
{
    if (e == NULL) {
        return;
    }
    e->prev_us = 0u;
    e->half_us = 0u;
    e->hi = 0u;
    e->have_prev = false;
    e->half = false;
}

void rxu_edge_lost(rxu_edge_t *e)
{
    if (e == NULL) {
        return;
    }
    e->have_prev = false;
    e->half = false;
}

/**
 * @brief The interval of an edge, cut to RXU_EDGE_DELTA_MAX.
 * @param e     the reader
 * @param stamp the edge's stamp
 * @return the interval, us
 */
static uint32_t interval(const rxu_edge_t *e, uint32_t stamp)
{
    const uint32_t d = stamp - e->prev_us;

    if (!e->have_prev || d > RXU_EDGE_DELTA_MAX) {
        return RXU_EDGE_DELTA_MAX;
    }
    return d;
}

size_t rxu_edge_take(rxu_edge_t *e, rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max)
{
    size_t n = 0u;
    uint32_t pending;

    if (e == NULL || r == NULL || words == NULL || stamps == NULL
        || out == NULL) {
        return 0u;
    }
    head &= RING_MASK;
    if (rxu_ring_lapped(r, stamps, head)) {
        rxu_edge_lost(e);
        return 0u;
    }
    if (e->half && n < max) {
        out[n].stamp_us = e->half_us;
        out[n].byte = e->hi;
        out[n].flags = 0u;
        ++n;
        e->half = false;
    }
    pending = (head - r->tail) & RING_MASK;
    while (n < max && pending > 0u) {
        const uint32_t at = r->tail;
        const uint32_t stamp = stamps[at];
        const uint32_t d = interval(e, stamp);
        const uint8_t lo = (uint8_t)(d & 0xFFu);
        const uint8_t hi = (uint8_t)(((d >> 8) & 0x7Fu)
                                     | ((words[at] & 1u) != 0u
                                            ? RXU_EDGE_LEVEL_BIT : 0u));

        out[n].stamp_us = stamp;
        out[n].byte = lo;
        out[n].flags = 0u;
        ++n;
        if (n < max) {
            out[n].stamp_us = stamp;
            out[n].byte = hi;
            out[n].flags = 0u;
            ++n;
        } else {
            e->hi = hi;
            e->half_us = stamp;
            e->half = true;
        }
        e->prev_us = stamp;
        e->have_prev = true;
        r->last_stamp = stamp;
        r->tail = (at + 1u) & RING_MASK;
        --pending;
    }
    return n;
}
