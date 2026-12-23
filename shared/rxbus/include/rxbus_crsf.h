/**
 * @file
 * @brief The CRSF decoder behind the receiver bus interface (rxbus.h).
 *
 * Wraps protocols/crsf: every frame with sync byte 0xC8 and a right CRC is
 * counted by the decoder; the RC channels frame (type 0x16) is reported in
 * microseconds, and the link statistics frame (type 0x14) is kept for
 * rxbus_ops_t::link.  CRSF has no failsafe flag: a receiver in failsafe
 * either stops sending type 0x16, which the screen reads as NO SIGNAL after
 * 250ms, or sends the failsafe values, which the screen reads as LIVE.
 *
 * Source of the format: TBS, Crossfire protocol specification
 * (protocols/crsf/README.md).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RXBUS_CRSF_H
#define RCBENCH_RXBUS_CRSF_H

#include "crsf.h"
#include "rxbus.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief A CRSF bus: the interface first, then its decoder. */
typedef struct {
    rxbus_t        base;                /**< the interface; first          */
    crsf_decoder_t dec;                 /**< the decoder                   */
    uint8_t        raw[CRSF_FRAME_MAX]; /**< the newest RC frame           */
    unsigned       raw_len;             /**< bytes of it held              */
    uint32_t       rc_frames;           /**< RC channels frames taken      */
    crsf_link_t    link;                /**< the newest link statistics    */
    uint32_t       link_seq;            /**< link frames taken, 0: none    */
} rxbus_crsf_t;

/**
 * @brief Sets a CRSF bus up, counters cleared.
 * @param s The bus.  NULL is ignored.
 * @return The interface to hand to rx_link_init(), or NULL for NULL.
 */
rxbus_t *rxbus_crsf_init(rxbus_crsf_t *s);

/**
 * @brief The next channels frame among the bytes held on a line that has gone
 *        idle (crsf_decode_idle()); a link report on the way is taken.
 * @param s   The bus.
 * @param out Receives the frame.
 * @return true for a frame; false when no byte is held any more.
 */
bool rxbus_crsf_idle(rxbus_crsf_t *s, rxbus_frame_t *out);

#ifdef __cplusplus
}
#endif

#endif /* RCBENCH_RXBUS_CRSF_H */
