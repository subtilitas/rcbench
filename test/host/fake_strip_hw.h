/**
 * @file
 * @brief A recording fake of the LED strip's hardware (node_strip_hw.h) for
 *         test_node_strip: every frame that would go out on IO44, and the
 *         highest current estimate of all of them.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ledstrip.h"

/** @brief What the fake saw. */
typedef struct {
    unsigned inits;                 /**< strip_hw_init() calls that held */
    unsigned stops;                 /**< strip_hw_stop() calls */
    unsigned sent;                  /**< frames sent */
    bool     on;                    /**< the channel holds IO44 */
    bool     fail_init;             /**< the next inits fail */
    bool     fail_send;             /**< the next sends fail */
    uint8_t  last[LS_FRAME_BYTES];  /**< the last frame sent */
    uint32_t last_ua;               /**< its estimate, µA */
    uint32_t max_ua;                /**< the highest estimate since fake_strip_clear() */
    unsigned bad_len;               /**< sends of another length than LS_FRAME_BYTES */
    unsigned flushes;               /**< strip_hw_flush() calls */
    bool     fail_flush;            /**< the next flushes time out */
    bool     flushed_dark;          /**< the last flush that held ended on an all-off frame */
} fake_strip_t;

/** @brief The fake's record. */
extern fake_strip_t fake_strip;

/** @brief Clear the record. */
void fake_strip_clear(void);
