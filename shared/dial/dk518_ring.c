/**
 * @file
 * @brief The Guition JC3636K518C's encoder edges, the reading side: see
 *        dk518_ring.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dk518_ring.h"

#include <stdbool.h>

/**
 * @brief Start the decode anew at the lines' levels when edges were dropped
 *        and none came since.
 * @param r  the ring
 * @param e  the decode
 * @param io the clock and the lines
 */
static void end_gap(dk518_ring_t *r, dk518_enc_t *e,
                    const dk518_ring_io_t *io)
{
    /* The time before the levels: an edge between the two is not older than
     * the resync, and shows the level read.  Both before the head: an edge
     * put in up to here is in the ring and starts the decode anew itself. */
    const uint64_t us = io->now();
    const uint8_t pair = io->levels();
    const unsigned lost = atomic_load_explicit(&r->lost,
                                               memory_order_acquire);
    if (atomic_load_explicit(&r->head, memory_order_acquire)
        == atomic_load_explicit(&r->tail, memory_order_relaxed)) {
        r->seen = lost;
        dk518_enc_resync(e, pair, us);
    }
}

int dk518_ring_run(dk518_ring_t *r, dk518_enc_t *e, const dk518_ring_io_t *io)
{
    /* Before the ring's head: every edge up to here is in it, or dropped. */
    const uint64_t us = io->now();
    unsigned t = atomic_load_explicit(&r->tail, memory_order_relaxed);
    const unsigned h = atomic_load_explicit(&r->head, memory_order_acquire);
    int d = 0;
    while (t != h) {
        const dk518_edge_t g = r->edge[t % DK518_RING_EDGES];
        atomic_store_explicit(&r->tail, ++t, memory_order_release);
        io->taken(e, &g);
        if (g.lost != r->seen) {
            r->seen = g.lost;
            dk518_enc_resync(e, g.pair, g.us);
        } else {
            d += dk518_enc_edge(e, g.pair, g.us);
        }
    }
    if (atomic_load_explicit(&r->lost, memory_order_acquire) != r->seen) {
        end_gap(r, e, io);
        return d;
    }
    return d + dk518_enc_poll(e, us);
}
