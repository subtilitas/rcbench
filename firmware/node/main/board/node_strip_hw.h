/**
 * @file node_strip_hw.h
 * @brief The LED strip's hardware behind four calls: node_strip_rmt.c on
 *        the ES3C28P, a recording fake in the host suite.  Only
 *        node_strip.c includes this file and calls them: a frame reaches
 *        strip_hw_send() only through node_strip_show() and its cap.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Take IO44: the RMT TX channel, its encoder, enabled.
 * @return true when the channel runs.
 */
bool strip_hw_init(void);

/**
 * @brief Send one frame: wait for the frame before to end, copy, transmit.
 * @param grb The bytes, G, R, B a LED.
 * @param len Bytes, LS_FRAME_BYTES.
 * @return true when the transmit was queued.
 */
bool strip_hw_send(const uint8_t *grb, size_t len);

/**
 * @brief Wait until the frames sent have gone out, at most 5ms.
 * @return true when the channel is idle.
 */
bool strip_hw_flush(void);

/** @brief Let IO44 go: the channel deleted, IO44 an input with its
 *  pull-down. */
void strip_hw_stop(void);

#ifdef __cplusplus
}
#endif
