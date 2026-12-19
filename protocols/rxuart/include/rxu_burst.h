/**
 * @file rxu_burst.h
 * @brief Received bytes grouped into bursts, and the bursts into records.
 *
 * Bytes less than the gap apart (RXU_GAP_CHARS character times) are one
 * burst.  A byte that follows the gap, or a loss, starts the next.  A burst
 * is stored as one record, or, past RXU_REC_DATA_MAX bytes, as several: the
 * second and later carry RXU_F_CONT.  A record's stamp is the stamp of its
 * first byte.
 *
 * A burst closes when the next byte shows the gap, or when rxu_burst_idle()
 * sees the gap pass with no byte.  The records go to the block queue of
 * rxu_block.h as they close.  The module knows no frame format.
 *
 * Stamps are 32 bits of microseconds and wrap every 71.6 minutes; every
 * difference is taken in unsigned arithmetic.
 *
 * The module includes nothing outside the C standard headers and its own
 * folder, and holds no global state.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_BURST_H
#define RXU_BURST_H

#include <stdbool.h>
#include <stdint.h>

#include "rxu_block.h"
#include "rxu_ring.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The burst being collected and what was counted. */
typedef struct {
    rxu_rec_t    rec;       /**< the record being filled                      */
    rxu_block_t *sink;      /**< where closed records go                      */
    uint32_t     gap_us;    /**< the silence that ends a burst, us            */
    uint32_t     last_us;   /**< the stamp of the last byte                   */
    uint8_t      pend;      /**< flags the next record starts with            */
    bool         open;      /**< a record is being filled                     */
    uint32_t     bytes;     /**< bytes taken                                  */
    uint32_t     bursts;    /**< bursts started                               */
    uint32_t     parity;    /**< bytes with a parity error                    */
    uint32_t     framing;   /**< bytes with a low stop bit                    */
    uint32_t     lost;      /**< losses reported                              */
} rxu_burst_t;

/**
 * @brief Start with nothing collected and the counters at 0.
 * @param b      the burst; NULL is ignored
 * @param sink   the block queue records go to
 * @param gap_us the silence that ends a burst, us; at least 1
 */
void rxu_burst_init(rxu_burst_t *b, rxu_block_t *sink, uint32_t gap_us);

/**
 * @brief Take one byte.
 * @param b  the burst
 * @param ev the byte, its flags and its stamp; RXU_EV_LOST ends the open
 *           burst and marks the next record
 */
void rxu_burst_byte(rxu_burst_t *b, const rxu_ev_t *ev);

/**
 * @brief Close the open burst when the gap has passed since its last byte.
 * @param b      the burst
 * @param now_us the timer now, on the stamps' clock
 */
void rxu_burst_idle(rxu_burst_t *b, uint32_t now_us);

/**
 * @brief Bytes were lost where the line cannot say which: close the open
 *        burst; the next record carries RXU_F_LOST.
 * @param b the burst
 */
void rxu_burst_lost(rxu_burst_t *b);

#ifdef __cplusplus
}
#endif

#endif /* RXU_BURST_H */
