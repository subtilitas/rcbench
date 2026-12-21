/**
 * @file rxu_block.h
 * @brief Records of received bytes packed into blocks of 62 bytes, and the
 *        queue of blocks that waits for the host's acknowledgement.
 *
 * A record is one burst of bytes, or the part of one that fits: 6 bytes of
 * header and 1 to RXU_REC_DATA_MAX bytes of data.
 *
 *   byte 0     the data bytes in the record, 1 to 56
 *   byte 1     RXU_F_* flags
 *   bytes 2-5  the 1us timer when the record's first byte arrived, least
 *              significant byte first
 *   bytes 6 on the data
 *
 * A block holds whole records one after the other.  A byte 0 of 0 after the
 * last record ends the block; the bytes after it are 0.  A record is never
 * cut across two blocks.  The block being filled is sealed at the end of a
 * pass when no sealed block waits (rxu_block_seal()), and at once when the
 * host acknowledges a block or the next record does not fit
 * (rxu_block_flush()).  While sealed blocks wait it stays open, so records
 * of several passes share it: two records of 31 bytes fill one block.  A
 * record in it waits no longer than the blocks ahead of it: the host's
 * acknowledgement of the first of them seals it behind them.
 *
 * The queue holds RXU_BLOCK_RING sealed blocks.  Each has a sequence number,
 * 1 to 65535 and 1 again after it, never 0.  The host reads the oldest and
 * acknowledges its sequence number; only then is the next shown.  A block
 * that does not fit when the queue is full is not stored: its records are
 * dropped and counted, and the next record that is stored carries RXU_F_DROP.
 *
 * The module includes nothing outside the C standard headers and its own
 * folder, and holds no global state.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RXU_BLOCK_H
#define RXU_BLOCK_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes of a block. */
#define RXU_BLOCK_BYTES 62u
/** @brief Blocks the queue holds. */
#define RXU_BLOCK_RING 16u
/** @brief Bytes of a record's header. */
#define RXU_REC_HEAD 6u
/** @brief Data bytes of the longest record. */
#define RXU_REC_DATA_MAX (RXU_BLOCK_BYTES - RXU_REC_HEAD)
/** @brief Registers of a block as the link carries it: the sequence number
 *         and the bytes. */
#define RXU_BLOCK_REGS (1u + RXU_BLOCK_BYTES / 2u)

/** @name A record's flags. */
/** @{ */
#define RXU_F_PARITY  0x01u /**< a byte of the record has a parity error      */
#define RXU_F_FRAMING 0x02u /**< a byte of the record has a low stop bit      */
#define RXU_F_LOST    0x04u /**< bytes before the record were lost on the line */
#define RXU_F_CONT    0x08u /**< the burst of the record before continues     */
#define RXU_F_DROP    0x10u /**< records before this one did not fit the queue */
/** @} */

/** @brief One record. */
typedef struct {
    uint8_t  len;                       /**< data bytes, 1 to RXU_REC_DATA_MAX */
    uint8_t  flags;                     /**< RXU_F_*                          */
    uint32_t stamp_us;                  /**< when the first byte arrived      */
    uint8_t  data[RXU_REC_DATA_MAX];    /**< the bytes                        */
} rxu_rec_t;

/** @brief The block being filled and the queue of sealed ones. */
typedef struct {
    uint8_t  ring[RXU_BLOCK_RING][RXU_BLOCK_BYTES]; /**< sealed blocks        */
    uint16_t seq[RXU_BLOCK_RING];       /**< their sequence numbers           */
    uint8_t  cur[RXU_BLOCK_BYTES];      /**< the block being filled           */
    uint8_t  cur_used;                  /**< bytes of it in use               */
    uint8_t  first;                     /**< the oldest sealed block's slot   */
    uint8_t  count;                     /**< sealed blocks                    */
    uint16_t next_seq;                  /**< the next block's sequence number */
    bool     drop_next;                 /**< the next record stored says DROP */
    uint32_t sealed;                    /**< blocks sealed                    */
    uint32_t acked;                     /**< blocks acknowledged              */
    uint32_t stale_acks;                /**< acknowledgements of no block held */
    uint32_t dropped;                   /**< records not stored               */
    uint32_t dropped_bytes;             /**< data bytes of those records      */
} rxu_block_t;

/**
 * @brief Empty the queue and the block being filled; the counters go to 0.
 * @param b the queue; NULL is ignored
 */
void rxu_block_init(rxu_block_t *b);

/**
 * @brief Add a record to the block being filled.  A record that does not
 *        fit seals that block first; with the queue full it is dropped.
 * @param b   the queue
 * @param rec the record, len 1 to RXU_REC_DATA_MAX
 * @return true when stored; false for a NULL or a bad length, and for a drop
 *         (counted in rxu_block_t::dropped)
 */
bool rxu_block_put(rxu_block_t *b, const rxu_rec_t *rec);

/**
 * @brief The end of a pass: seal the block being filled when it holds a
 *        record and no sealed block waits.  Otherwise it stays open and
 *        takes records until it is full or flushed.
 * @param b the queue
 */
void rxu_block_seal(rxu_block_t *b);

/**
 * @brief Seal the block being filled when it holds a record and the queue
 *        has room, whatever waits ahead of it: at an acknowledgement, and
 *        when the next record does not fit.
 * @param b the queue
 */
void rxu_block_flush(rxu_block_t *b);

/**
 * @brief The oldest sealed block as the link's registers.
 * @param b    the queue
 * @param regs takes RXU_BLOCK_REGS registers: the sequence number, then the
 *             bytes, the low byte of a register first.  All 0 when no block
 *             is sealed.
 * @return the sequence number; 0 when no block is sealed
 */
uint16_t rxu_block_front(const rxu_block_t *b, uint16_t *regs);

/**
 * @brief Release the oldest sealed block.
 * @param b   the queue
 * @param seq the sequence number the host read
 * @return true when it was the oldest block's; false otherwise, counted in
 *         rxu_block_t::stale_acks, and nothing is released
 */
bool rxu_block_ack(rxu_block_t *b, uint16_t seq);

#ifdef __cplusplus
}
#endif

#endif /* RXU_BLOCK_H */
