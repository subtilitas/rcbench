/**
 * @file rxu_ring.c
 * @brief The reader of the receiver line's DMA ring; see rxu_ring.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxu_ring.h"

/** @brief The mask that wraps an entry's index. */
#define RING_MASK (RXU_RING_ENTRIES - 1u)

_Static_assert((RXU_RING_ENTRIES & (RXU_RING_ENTRIES - 1u)) == 0u,
               "the ring's size is a power of 2");

/**
 * @brief The number of ones in a byte.
 * @param v the byte
 * @return 0 to 8
 */
static unsigned ones(uint32_t v)
{
    unsigned n = 0u;

    for (v &= 0xFFu; v != 0u; v &= v - 1u) {
        ++n;
    }
    return n;
}

void rxu_ring_init(rxu_ring_t *r, bool nine, const uint32_t *stamps)
{
    if (r == NULL) {
        return;
    }
    r->tail = 0u;
    r->laps = 0u;
    r->lost_entries = 0u;
    r->parity = 0u;
    r->framing = 0u;
    r->nine = nine;
    r->lost = false;
    r->last_stamp = stamps != NULL ? stamps[RING_MASK] : 0u;
}

/**
 * @brief One word as a byte.
 * @param r the reader, which counts the faults
 * @param w the word
 * @param e takes the byte, its flags and not its stamp
 */
static void decode(rxu_ring_t *r, uint32_t w, rxu_ev_t *e)
{
    uint8_t flags = 0u;

    if (r->nine) {
        e->byte = (uint8_t)(w >> RXU_W_DATA_SHIFT_9);
        if (((ones(e->byte) + ((w >> RXU_W_PARITY_BIT) & 1u)) & 1u) != 0u) {
            flags |= RXU_EV_PARITY;
            ++r->parity;
        }
    } else {
        e->byte = (uint8_t)(w >> RXU_W_DATA_SHIFT_8);
    }
    if (((w >> RXU_W_STOP_BIT) & 1u) == 0u) {
        flags |= RXU_EV_FRAMING;
        ++r->framing;
    }
    e->flags = flags;
}

void rxu_ring_skip(rxu_ring_t *r, const uint32_t *stamps, uint32_t head)
{
    if (r == NULL || stamps == NULL) {
        return;
    }
    head &= RING_MASK;
    r->lost_entries += (head - (r->tail & RING_MASK)) & RING_MASK;
    r->tail = head;
    r->last_stamp = stamps[(head - 1u) & RING_MASK];
    r->lost = true;
}

bool rxu_ring_lapped(rxu_ring_t *r, const uint32_t *stamps, uint32_t head)
{
    if (r == NULL || stamps == NULL) {
        return false;
    }
    head &= RING_MASK;
    r->tail &= RING_MASK;
    /* The entry before the tail was the last one read.  The line writes its
     * slot again only after it has written every other slot, so a stamp that
     * is not the one read says the ring was written right round since:
     * everything in it is given up and the reader jumps to the head.  The
     * reader writes nothing into the ring. */
    if (stamps[(r->tail - 1u) & RING_MASK] == r->last_stamp) {
        return false;
    }
    r->tail = head;
    r->last_stamp = stamps[(head - 1u) & RING_MASK];
    r->lost = true;
    r->lost_entries += RXU_RING_ENTRIES;
    ++r->laps;
    return true;
}

size_t rxu_ring_take(rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max)
{
    size_t n = 0u;
    uint32_t pending;

    if (r == NULL || words == NULL || stamps == NULL || out == NULL) {
        return 0u;
    }
    head &= RING_MASK;
    if (rxu_ring_lapped(r, stamps, head)) {
        return 0u;
    }
    pending = (head - r->tail) & RING_MASK;
    while (n < max && n < pending) {
        const uint32_t at = (r->tail + (uint32_t)n) & RING_MASK;

        decode(r, words[at], &out[n]);
        out[n].stamp_us = stamps[at];
        ++n;
    }
    if (n > 0u) {
        r->last_stamp = out[n - 1u].stamp_us;
    }
    r->tail = (r->tail + (uint32_t)n) & RING_MASK;
    return n;
}

bool rxu_ring_take_lost(rxu_ring_t *r)
{
    const bool lost = r != NULL && r->lost;

    if (r != NULL) {
        r->lost = false;
    }
    return lost;
}
