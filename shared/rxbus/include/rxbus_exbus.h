/**
 * @file
 * @brief The JETI EX Bus decoder behind the receiver bus interface
 *        (rxbus.h), at 125000 baud or at 250000 baud.
 *
 * Wraps protocols/exbus: every master packet with a right CRC whose data
 * blocks fill it is counted by the decoder; the channel block (data id 0x31)
 * of a packet is reported in microseconds, the first 16 channels of it.  The
 * adapter reads only: it never builds an answer for the slave side, so a
 * receiver that waits for a slave before it sends channels sends none.  EX
 * Bus has no failsafe flag: a master with no channel values sends no channel
 * packet, which the screen reads as NO SIGNAL after 200ms.
 *
 * Source of the format: JETI model, "EX Bus communication protocol", version
 * 1.21 (protocols/exbus/README.md).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_EXBUS_H
#define RCBENCH_RXBUS_EXBUS_H

#include "exbus.h"
#include "rxbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief An EX Bus bus: the interface first, then its decoder. */
typedef struct {
    rxbus_t         base;               /**< the interface; first         */
    exbus_decoder_t dec;                /**< the decoder                  */
    uint8_t         raw[RXBUS_RAW_MAX]; /**< the newest channel packet    */
    unsigned        raw_len;            /**< bytes of it held             */
    uint32_t        ch_packets;         /**< channel packets taken        */
} rxbus_exbus_t;

/**
 * @brief Sets an EX Bus bus up, counters cleared.
 * @param s  The bus.  NULL is ignored.
 * @param id RXBUS_EXBUS (125000 baud) or RXBUS_EXBUS_FAST (250000 baud);
 *           another id is taken as RXBUS_EXBUS.
 * @return The interface to hand to rx_link_init(), or NULL for NULL.
 */
rxbus_t *rxbus_exbus_init(rxbus_exbus_t *s, rxbus_id_t id);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_EXBUS_H */
