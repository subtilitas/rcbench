/**
 * @file rxu_ring.h
 * @brief The ring the receiver line's DMA (direct memory access) channels
 *        fill, and the reader that turns its words into bytes.
 *
 * Two chained channels write each word the PIO (programmable input/output)
 * state machine pushes into a ring of RXU_RING_ENTRIES words, then read the
 * 1us timer into a ring of the same size.  This file reads the two rings
 * from the CPU: it takes each complete entry, marks the word RXU_RING_EMPTY,
 * checks the character's parity and stop bit, and hands the byte over with
 * its stamp.  The channels' write position is an argument, so the host suite
 * runs the reader against rings it fills itself.
 *
 * The words as the state machine pushes them (shifting right, so the first
 * bit received is the lowest of those that were shifted in):
 *
 *   8N1  bits 23 to 30 the data, bit 31 the stop bit
 *   8E2  bits 22 to 29 the data, bit 30 the parity bit, bit 31 the first stop
 *        bit
 *
 * The bits below are 0, so no word is RXU_RING_EMPTY.  Parity is even: the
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
/** @brief What a word holds before the line writes it and after it is read. */
#define RXU_RING_EMPTY 0xFFFFFFFFu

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
#define RXU_EV_LOST    0x04u /**< bytes before this one were lost             */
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
    uint32_t parity;   /**< bytes with a parity error                         */
    uint32_t framing;  /**< bytes with a low stop bit                         */
    bool     nine;     /**< 8E2; else 8N1                                     */
    bool     lost;     /**< a loss the next byte reports                      */
} rxu_ring_t;

/**
 * @brief Start a reader on rings the line is about to fill.
 * @param r     the reader
 * @param nine  true for 8E2, false for 8N1
 * @param words the ring of words, RXU_RING_ENTRIES of them: all set to
 *              RXU_RING_EMPTY
 */
void rxu_ring_init(rxu_ring_t *r, bool nine, uint32_t *words);

/**
 * @brief Take the entries the line has completed since the last call.
 *
 * An entry is complete when the stamp channel has written it, that is, below
 * @p head.  When the line has written every entry but the one in progress
 * (the entry before the reader's tail is not empty), it has run, or is about
 * to run, ahead of the reader: the entries are dropped, the reader counts a
 * lap and the next byte carries RXU_EV_LOST.
 *
 * @param r      the reader
 * @param words  the ring of words; the entries taken are set to
 *               RXU_RING_EMPTY
 * @param stamps the ring of stamps
 * @param head   the entry the stamp channel writes next, 0 to
 *               RXU_RING_ENTRIES - 1
 * @param out    takes the bytes
 * @param max    room in @p out
 * @return bytes written to @p out, at most @p max; 0 for a NULL
 */
size_t rxu_ring_take(rxu_ring_t *r, uint32_t *words, const uint32_t *stamps,
                     uint32_t head, rxu_ev_t *out, size_t max);

#ifdef __cplusplus
}
#endif

#endif /* RXU_RING_H */
