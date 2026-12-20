/**
 * @file
 * @brief The SUMD decoder behind the receiver bus interface (rxbus.h).
 *
 * Wraps protocols/sumd: a frame is taken on its vendor byte, status, channel
 * count and CRC-16, and is reported in microseconds, the first 16 channels of
 * it.  The status 0x81 is the failsafe flag.  The frame's bytes are kept for
 * the raw view; the bytes after RXBUS_RAW_MAX are not shown.
 *
 * Source of the format: Graupner, "HoTT SUMD Data Protocol", revision 01
 * (protocols/sumd/README.md).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_SUMD_H
#define RCBENCH_RXBUS_SUMD_H

#include "rxbus.h"
#include "sumd.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A SUMD bus: the interface first, then its decoder. */
typedef struct {
    rxbus_t        base;                 /**< the interface; first        */
    sumd_decoder_t dec;                  /**< the decoder                 */
    uint8_t        raw[SUMD_FRAME_MAX];  /**< the newest complete frame   */
    unsigned       raw_len;              /**< bytes of it held            */
} rxbus_sumd_t;

/**
 * @brief Sets a SUMD bus up, counters cleared.
 * @param s The bus.  NULL is ignored.
 * @return The interface to hand to rx_link_init(), or NULL for NULL.
 */
rxbus_t *rxbus_sumd_init(rxbus_sumd_t *s);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_SUMD_H */
