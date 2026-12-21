/**
 * @file rxu_edge.h
 * @brief The edge reader: the words of the PPM (pulse-position modulation)
 *        line's ring as the bytes a host decodes.
 *
 * On an edge bus (RXU_BUS_PPM) the state machine pushes one word for each
 * change of the pin, and the DMA (direct memory access) channels write the
 * word and the 1us timer into the two rings of rxu_ring.h.  Bit 0 of a word is
 * the level of the pin after the change.  This reader turns each entry into
 * 2 bytes, low byte first, both with the entry's stamp:
 *
 *   byte 0     bits 0 to 7 of the interval
 *   byte 1     bits 8 to 14 of the interval, and in bit 7 the level after the
 *              edge (1 is high)
 *
 * The interval is the time since the edge before, in us, the difference of
 * two stamps modulo 2^32, cut to RXU_EDGE_DELTA_MAX.  The first edge after
 * rxu_edge_init(), a lap of the ring or a loss has no edge before it: its
 * interval is RXU_EDGE_DELTA_MAX.  This is the form protocols/ppmin takes
 * (ppmin_edge(): the level and the interval).
 *
 * The bytes go to the burst and block queue of rxu_burst.h as the bytes of a
 * UART bus do.  An edge is 2 bytes with one stamp, so a burst starts at a
 * low byte and a record, 56 bytes at most, holds whole edges; a record that
 * follows a loss starts at a low byte as well.
 *
 * The module includes nothing outside the C standard headers and its own
 * folder, and holds no global state.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_EDGE_H
#define RXU_EDGE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "rxu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The largest interval an edge carries, us: 15 bits. */
#define RXU_EDGE_DELTA_MAX 32767u
/** @brief The level after the edge, in the second byte. */
#define RXU_EDGE_LEVEL_BIT 0x80u
/** @brief Bytes of one edge. */
#define RXU_EDGE_BYTES 2u

/** @brief What the reader keeps between calls. */
typedef struct {
    uint32_t prev_us;   /**< the stamp of the last edge read                  */
    uint32_t half_us;   /**< the stamp of the edge whose second byte waits    */
    uint8_t  hi;        /**< that second byte                                 */
    bool     have_prev; /**< an edge was read since the start or a loss       */
    bool     half;      /**< the second byte of an edge waits for room        */
} rxu_edge_t;

/**
 * @brief Start with no edge read.
 * @param e the reader; NULL is ignored
 */
void rxu_edge_init(rxu_edge_t *e);

/**
 * @brief Forget the edge before: the next edge has the interval
 *        RXU_EDGE_DELTA_MAX, and a byte waiting for room is dropped.
 *
 * Call it with every loss the ring reader reports (rxu_ring_skip()); a lap
 * found by rxu_edge_take() is handled inside it.
 *
 * @param e the reader; NULL is ignored
 */
void rxu_edge_lost(rxu_edge_t *e);

/**
 * @brief Take the edges the line has completed since the last call, as bytes.
 *
 * An entry is complete when the stamp channel has written it, that is, below
 * @p head.  The ring's position and its laps are the ring reader's @p r; a
 * ring written right round is given up as rxu_ring_take() does, with no
 * byte returned.  When @p max is odd or runs out between the two bytes of an
 * edge, the second byte waits and comes out first in the next call.
 *
 * @param e      the edge reader
 * @param r      the ring reader (position and laps); started with
 *               rxu_ring_init()
 * @param words  the ring of words; not written
 * @param stamps the ring of stamps; not written
 * @param head   the entry the stamp channel writes next, 0 to
 *               RXU_RING_ENTRIES - 1
 * @param out    takes the bytes, with flags 0
 * @param max    room in @p out
 * @return bytes written to @p out, at most @p max; 0 for a NULL
 */
size_t rxu_edge_take(rxu_edge_t *e, rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max);

#ifdef __cplusplus
}
#endif

#endif /* RXU_EDGE_H */
