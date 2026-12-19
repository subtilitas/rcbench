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

void rxu_ring_init(rxu_ring_t *r, bool nine, uint32_t *words)
{
    if (r == NULL) {
        return;
    }
    r->tail = 0u;
    r->laps = 0u;
    r->parity = 0u;
    r->framing = 0u;
    r->nine = nine;
    r->lost = false;
    if (words != NULL) {
        for (uint32_t i = 0u; i < RXU_RING_ENTRIES; ++i) {
            words[i] = RXU_RING_EMPTY;
        }
    }
}

/**
 * @brief Everything but one entry given up: the line is ahead of the reader.
 *
 * The line keeps writing while this runs.  An entry it completes after the
 * head was read may be cleared here after it was written; the reader finds it
 * empty and counts it lost (rxu_ring_take()).
 * @param r     the reader
 * @param words the ring of words
 * @param keep  the entry the line is writing, left as it is
 */
static void give_up(rxu_ring_t *r, uint32_t *words, uint32_t keep)
{
    for (uint32_t i = 0u; i < RXU_RING_ENTRIES; ++i) {
        if (i != keep) {
            words[i] = RXU_RING_EMPTY;
        }
    }
    r->tail = keep;
    r->lost = true;
    ++r->laps;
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

size_t rxu_ring_take(rxu_ring_t *r, uint32_t *words, const uint32_t *stamps,
                     uint32_t head, rxu_ev_t *out, size_t max)
{
    size_t n = 0u;
    uint32_t pending;

    if (r == NULL || words == NULL || stamps == NULL || out == NULL) {
        return 0u;
    }
    head &= RING_MASK;
    r->tail &= RING_MASK;
    /* The entry before the tail was read and emptied; the line writes it
     * only after every entry in between. */
    if (words[(r->tail - 1u) & RING_MASK] != RXU_RING_EMPTY) {
        give_up(r, words, head);
    }
    pending = (head - r->tail) & RING_MASK;
    {
        uint32_t used = 0u;

        /* A word of RXU_RING_EMPTY inside the pending range is an entry the
         * recovery of a lap cleared after the line had written it: a real
         * word never has every bit set (the PIO push clears the shift
         * register's low bits), so it is a lost byte, not a 0xFF. */
        while (n < max && used < pending) {
            const uint32_t at = (r->tail + used) & RING_MASK;

            ++used;
            if (words[at] == RXU_RING_EMPTY) {
                r->lost = true;
                continue;
            }
            decode(r, words[at], &out[n]);
            out[n].stamp_us = stamps[at];
            words[at] = RXU_RING_EMPTY;
            ++n;
        }
        r->tail = (r->tail + used) & RING_MASK;
    }
    if (n > 0u && r->lost) {
        out[0].flags |= RXU_EV_LOST;
        r->lost = false;
    }
    return n;
}
