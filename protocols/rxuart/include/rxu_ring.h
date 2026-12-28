/**
 * @file
 * @brief The ring the receiver line's DMA (direct memory access) channels
 *        fill, and the reader that turns its words into bytes.
 *
 * Two chained channels write each word the PIO (programmable input/output)
 * state machine pushes into a ring of RXU_RING_ENTRIES words, then read the
 * 1us timer into a ring of the same size.  This file reads the two rings
 * from the CPU: it takes each complete entry, checks the character's parity
 * and stop bit, and hands the byte over with its stamp.  The reader writes
 * nothing into the rings.  The channels' write position is an argument, so
 * the host suite runs the reader against rings it fills itself.
 *
 * A ring the line has written right round between two reads (2048 entries or
 * more, a stall of at least 178ms at 87us a character) is a loss: the reader
 * does not trust what is in it.  It jumps to the head, counts the loss
 * (rxu_ring_t::laps, and RXU_RING_ENTRIES in lost_entries: how many entries
 * were written is unknown past a ring, so the whole ring is counted), and
 * reports it once through rxu_ring_take_lost(); the caller ends the burst
 * under way there, so the next byte read starts a new record that carries the
 * LOST mark.  The slot before the reader's tail holds the stamp of the last
 * entry read; that slot changing is how a lap is found.
 *
 * The words as the state machine pushes them (shifting right, so the first
 * bit received is the lowest of those that were shifted in):
 *
 *   8N1  bits 23 to 30 the data, bit 31 the stop bit
 *   8E2  bits 22 to 29 the data, bit 30 the parity bit, bit 31 the first stop
 *        bit
 *
 * Parity is even: the
 * data and the parity bit hold an even number of ones.  The second stop bit
 * of 8E2 is not sampled.
 *
 * The module includes nothing outside the C standard headers and its own
 * folder, and holds no global state.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_RING_H
#define RXU_RING_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Entries of each ring: 8KiB of words and 8KiB of stamps. */
#define RXU_RING_ENTRIES 2048u

/** @brief Where the data starts in a word of 8N1. */
#define RXU_W_DATA_SHIFT_8 23u
/** @brief Where the data starts in a word of 8E2. */
#define RXU_W_DATA_SHIFT_9 22u
/** @brief Where the parity bit is in a word of 8E2. */
#define RXU_W_PARITY_BIT 30u
/** @brief Where the stop bit is in a word. */
#define RXU_W_STOP_BIT 31u

/** @name What an entry says about its byte and what came before it. */
/** @{ */
#define RXU_EV_PARITY  0x01u /**< the parity bit does not match the data      */
#define RXU_EV_FRAMING 0x02u /**< the stop bit was low                        */
#define RXU_EV_LOST    0x04u /**< bytes before this one were lost (set by a
                                  caller; the reader reports a lap through
                                  rxu_ring_take_lost())                      */
/** @} */

/** @brief One received byte. */
typedef struct {
    uint32_t stamp_us; /**< the 1us timer when the word reached the ring      */
    uint8_t  byte;     /**< the data bits                                     */
    uint8_t  flags;    /**< RXU_EV_*                                          */
} rxu_ev_t;

/** @brief The reader's position and what it counted. */
typedef struct {
    uint32_t tail;     /**< the next entry to read                            */
    uint32_t laps;     /**< times the line filled the ring ahead of the reader */
    uint32_t lost_entries; /**< entries given up: RXU_RING_ENTRIES a lap, and
                                those rxu_ring_skip() passed over            */
    uint32_t last_stamp; /**< the stamp of the last entry read                */
    uint32_t parity;   /**< bytes with a parity error                         */
    uint32_t framing;  /**< bytes with a low stop bit                         */
    bool     nine;     /**< 8E2; else 8N1                                     */
    bool     lost;     /**< a loss rxu_ring_take_lost() has not reported      */
} rxu_ring_t;

/**
 * @brief Start a reader on rings the line is about to fill.
 * @param r      the reader
 * @param nine   true for 8E2, false for 8N1
 * @param stamps the ring of stamps as the line starts with it, all 0 (the
 *               reader takes the stamp of the last slot as the last one read);
 *               NULL for 0
 */
void rxu_ring_init(rxu_ring_t *r, bool nine, const uint32_t *stamps);

/**
 * @brief Take the entries the line has completed since the last call.
 *
 * An entry is complete when the stamp channel has written it, that is, below
 * @p head.  A call that finds the ring written right round (see above)
 * returns no byte: the reader has jumped to @p head and the next call reads
 * what the line writes after it.
 *
 * @param r      the reader
 * @param words  the ring of words; not written
 * @param stamps the ring of stamps; not written
 * @param head   the entry the stamp channel writes next, 0 to
 *               RXU_RING_ENTRIES - 1
 * @param out    takes the bytes
 * @param max    room in @p out
 * @return bytes written to @p out, at most @p max; 0 for a NULL
 */
size_t rxu_ring_take(rxu_ring_t *r, const uint32_t *words,
                     const uint32_t *stamps, uint32_t head, rxu_ev_t *out,
                     size_t max);

/**
 * @brief Whether the line wrote the ring right round since the last read,
 *        and if so give the ring up.
 *
 * The test of rxu_ring_take(), for a reader that decodes the words another
 * way (rxu_edge_take()).  On a lap the reader jumps to @p head, counts the lap
 * and RXU_RING_ENTRIES lost entries, and reports a loss through
 * rxu_ring_take_lost().
 *
 * @param r      the reader
 * @param stamps the ring of stamps; not written
 * @param head   the entry the stamp channel writes next
 * @return true when the ring was lapped; false for a NULL
 */
bool rxu_ring_lapped(rxu_ring_t *r, const uint32_t *stamps, uint32_t head);

/**
 * @brief Give up what is waiting: the line lost a character somewhere in it
 *        (the state machine's FIFO stalled, a DMA channel erred) and where is
 *        unknown, so a record built from these entries could span the hole.
 *        The reader jumps to @p head, counts the entries it skips exactly in
 *        lost_entries and reports a loss through rxu_ring_take_lost().
 * @param r      the reader
 * @param stamps the ring of stamps
 * @param head   the entry the stamp channel writes next
 */
void rxu_ring_skip(rxu_ring_t *r, const uint32_t *stamps, uint32_t head);

/**
 * @brief Whether entries were lost since the last call: a lap, or a
 *        rxu_ring_skip().
 * @param r the reader; NULL is false
 * @return true once, however many losses came since the last call
 */
bool rxu_ring_take_lost(rxu_ring_t *r);

#ifdef __cplusplus
}
#endif

#endif /* RXU_RING_H */
