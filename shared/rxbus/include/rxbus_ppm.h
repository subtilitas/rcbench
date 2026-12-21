/**
 * @file
 * @brief The PPM sum signal behind the receiver bus interface (rxbus.h).
 *
 * Wraps protocols/ppmin.  The bus's bytes are the pin's edges, 2 bytes each
 * (docs/LinkRx.md, "The PPM bus"): the low byte holds bits 0 to 7 of the
 * interval since the edge before, in us; the high byte holds bits 8 to 14 of
 * it and, in bit 7, the level after the edge.  The decoder reads the interval
 * and the level and ignores the stamps, which is why rxbus_char_us() is 0 for
 * this bus.  A frame is the channel slots between two sync slots, 4 to 16 of
 * them, reported in us; there is no failsafe flag, no digital channel and no
 * link report in the signal.
 *
 * The raw view holds the newest frame as widths, not as line bytes: for each
 * of the n slots 2 bytes (low byte first), then the sync slot's 2 bytes, the
 * mark's 2 bytes and one byte for the polarity (1 when the mark is the low
 * level).  That is 5 + 2 * n bytes, 37 at 16 channels, inside
 * RXBUS_RAW_MAX.
 *
 * Source and chosen values: protocols/ppmin/README.md.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_PPM_H
#define RCBENCH_RXBUS_PPM_H

#include "ppmin.h"
#include "rxbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Bytes the raw view of a PPM frame holds at most: 37. */
#define RXBUS_PPM_RAW_MAX (5u + 2u * PPMIN_CH_MAX)

/** @brief A PPM bus: the interface first, then its decoder. */
typedef struct {
    rxbus_t  base;                          /**< the interface; first        */
    ppmin_t  dec;                           /**< the decoder                 */
    uint8_t  low;                           /**< the first byte of an edge   */
    bool     half;                          /**< low holds a byte           */
    uint32_t cut;                           /**< frames cut by a lost record */
    uint8_t  raw[RXBUS_PPM_RAW_MAX];        /**< the newest frame, as widths */
    unsigned raw_len;                       /**< bytes of it held            */
} rxbus_ppm_t;

/**
 * @brief Sets a PPM bus up, counters cleared.
 * @param p The bus.  NULL is ignored.
 * @return The interface to hand to rx_link_init(), or NULL for NULL.
 */
rxbus_t *rxbus_ppm_init(rxbus_ppm_t *p);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_PPM_H */
