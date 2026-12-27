/**
 * @file
 * @brief A fake of the S.BUS pin driver (protocols/sbus/rp2350/out_sbus.h) for
 *         the host suites that build firmware/iomcu/src/outputs_hw.c: it
 *         records what the output layer asks of the driver.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef OUT_SBUS_FAKE_H
#define OUT_SBUS_FAKE_H

#include <stdbool.h>
#include <stdint.h>

#include "sbus.h"

/** What the output layer asked of the fake driver. */
typedef struct {
    int     binds;                        /**< out_sbus_bind() calls */
    int     releases;                     /**< out_sbus_release() calls */
    int     sends;                        /**< out_sbus_send() calls */
    uint8_t pin;                          /**< the pin of the last call */
    uint8_t frame[SBUS_FRAME_BYTES];      /**< the frame of the last send */
    bool    refuse_bind;                  /**< out_sbus_bind() returns false */
    bool    refuse_send;                  /**< out_sbus_send() returns false */
} out_sbus_fake_t;

extern out_sbus_fake_t g_out_sbus;

#endif /* OUT_SBUS_FAKE_H */
