/**
 * @file
 * @brief The Guition JC3636K518C's encoder edges on their way from the
 *        interrupt to the decode (dk518_enc.h), and what goes on after
 *        edges a full ring dropped.
 *
 * The interrupt puts every edge of either line into a ring of
 * DK518_RING_EDGES; the input task takes them out every 5ms.  The interrupt
 * can run on the other core while the task takes: one writer, one reader, no
 * lock.
 *
 * A full ring drops the edge.  Each edge carries how many were dropped
 * before it, so the first one after a loss tells the reader where the loss
 * lies: the decode starts anew at that edge's levels and time
 * (dk518_enc_resync()), and every edge after it counts as always.  An open
 * detent, and one that opens with that edge itself, is dropped with the
 * lost edges.  With no edge after the loss the decode starts anew at the
 * lines' levels.  Until then no time is handed to dk518_enc_poll(): a line
 * may have risen in the lost edges.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef DK518_RING_H
#define DK518_RING_H

#include <stdatomic.h>
#include <stdint.h>

#include "dk518_enc.h"

/** @brief Edges the ring holds; a power of 2. */
#define DK518_RING_EDGES 64u

/** @brief One edge: both lines' levels after it and its time. */
typedef struct {
    uint64_t us;   /**< when, us since the start */
    unsigned lost; /**< edges dropped before it since the start */
    uint8_t  pair; /**< (GPIO8 << 1) | GPIO7 */
} dk518_edge_t;

/** @brief The ring; all zero is an empty one. */
typedef struct {
    dk518_edge_t edge[DK518_RING_EDGES]; /**< the edges */
    atomic_uint  head; /**< edges written; the interrupt's alone */
    atomic_uint  tail; /**< edges taken; the task's alone */
    atomic_uint  lost; /**< edges dropped since the start; the interrupt's */
    unsigned     seen; /**< lost as the decode knows it; the task's */
} dk518_ring_t;

/** @brief What dk518_ring_run() reads and tells. */
typedef struct {
    uint64_t (*now)(void);   /**< the time, us since the start */
    uint8_t (*levels)(void); /**< both lines now, as a pair */
    void (*taken)(const dk518_enc_t *e, const dk518_edge_t *g); /**< an
                                  edge taken, the decode as before it */
} dk518_ring_io_t;

/**
 * @brief One edge, from the interrupt.
 * @param r    the ring
 * @param pair both levels after it
 * @param us   its time, us
 */
static inline void dk518_ring_put(dk518_ring_t *r, uint8_t pair, uint64_t us)
{
    const unsigned h = atomic_load_explicit(&r->head, memory_order_relaxed);
    const unsigned t = atomic_load_explicit(&r->tail, memory_order_acquire);
    const unsigned lost = atomic_load_explicit(&r->lost,
                                               memory_order_relaxed);
    if (h - t >= DK518_RING_EDGES) {
        atomic_store_explicit(&r->lost, lost + 1u, memory_order_release);
        return;
    }
    r->edge[h % DK518_RING_EDGES] = (dk518_edge_t){ us, lost, pair };
    atomic_store_explicit(&r->head, h + 1u, memory_order_release);
}

/**
 * @brief Hand the ring's edges to the decode, then the time for a line that
 *        stays low.
 * @param r  the ring
 * @param e  the decode; the caller's task alone changes it
 * @param io the clock, the lines and who is told of each edge
 * @return the detents counted, clockwise positive
 */
int dk518_ring_run(dk518_ring_t *r, dk518_enc_t *e,
                   const dk518_ring_io_t *io);

#endif /* DK518_RING_H */
