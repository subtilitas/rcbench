/**
 * @file
 * @brief The S.BUS decoder behind the receiver bus interface (rxbus.h).
 *
 * Wraps protocols/sbus: the frame is found on the 2ms gap, the header and the
 * footer confirm it, and each complete frame is reported in microseconds
 * with its two digital channels and its FAILSAFE and FRAME LOST flags.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_SBUS_H
#define RCBENCH_RXBUS_SBUS_H

#include "rxbus.h"
#include "sbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief An S.BUS bus: the interface first, then its decoder. */
typedef struct {
    rxbus_t        base;                  /**< the interface; first        */
    sbus_decoder_t dec;                   /**< the decoder                 */
    uint8_t        raw[SBUS_FRAME_BYTES]; /**< the newest complete frame   */
    unsigned       raw_len;               /**< bytes of it held, 0 or 25   */
    sbus_frame_t   last;                  /**< that frame, decoded         */
    uint8_t        scale;                 /**< the convention that turns a
                                               count into a pulse, an
                                               sbus_scale_t; 0 is FUTABA     */
} rxbus_sbus_t;

/**
 * @brief Sets an S.BUS bus up, counters cleared.
 * @param s The bus.  NULL is ignored.
 * @return The interface to hand to rx_link_init(), or NULL for NULL.
 */
rxbus_t *rxbus_sbus_init(rxbus_sbus_t *s);

/**
 * @brief Chooses the convention that turns a count into a pulse width.  It
 *        applies from the next frame; the counters and the held frame stay.
 * @param s     The bus.  NULL is ignored.
 * @param scale An sbus_scale_t; a value past SBUS_SCALE_COUNT selects
 *              SBUS_SCALE_DEFAULT.
 */
void rxbus_sbus_scale(rxbus_sbus_t *s, unsigned scale);

/**
 * @brief The newest frame as the screen's S.BUS types.
 * @param s     The bus.
 * @param frame Receives the frame, if not NULL.
 * @param dec   Receives a copy of the decoder, if not NULL.
 * @param raw   Receives the frame's bytes, if not NULL; 25 bytes of room.
 * @return Bytes of @p raw filled, 0 before the first frame.
 */
unsigned rxbus_sbus_view(const rxbus_sbus_t *s, sbus_frame_t *frame,
                         sbus_decoder_t *dec, uint8_t *raw);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_SBUS_H */
