/**
 * @file touch_hold.h
 * @brief One finger over failed reads of its touch controller: a read that
 *        failed is not a lifted finger.
 *
 * A failed read keeps the last state, a finger at its last place or none,
 * for TOUCH_HOLD_FAILS reads in a row.  The next failed one ends the finger
 * without a lift (TOUCH_HOLD_LOST): the caller drops the gesture, so no tap
 * comes of it.  Pure C; the I2C read is the node core's
 * (firmware/nodecore, nc_touch_poll()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The failed reads in a row that keep the last state. */
#define TOUCH_HOLD_FAILS 3u

/** @brief What one read of the controller gave. */
typedef enum {
    TOUCH_RD_FAILED = 0, /**< no answer: nothing is known of the finger */
    TOUCH_RD_NONE,       /**< it answered: no finger on the glass */
    TOUCH_RD_FINGER,     /**< it answered: a finger and its point */
} touch_rd_t;

/** @brief The finger after a step. */
typedef enum {
    TOUCH_HOLD_UP = 0, /**< no finger; after TOUCH_HOLD_DOWN, a lift */
    TOUCH_HOLD_DOWN,   /**< a finger, read now or kept */
    TOUCH_HOLD_LOST,   /**< the finger ends without a lift, for one step */
} touch_hold_ev_t;

/** @brief The finger kept. */
typedef struct {
    bool     down;  /**< a finger is on the glass */
    unsigned fails; /**< failed reads in a row, up to TOUCH_HOLD_FAILS */
    int      x;     /**< its last column */
    int      y;     /**< its last row */
} touch_hold_t;

/**
 * @brief No finger.
 * @param h the state
 */
void touch_hold_init(touch_hold_t *h);

/**
 * @brief One read.
 * @param h  the state
 * @param rd what the read gave
 * @param x  the column, taken for TOUCH_RD_FINGER; receives the kept one
 *           for a failed read while a finger is down
 * @param y  the row, as @p x
 * @return TOUCH_HOLD_UP, TOUCH_HOLD_DOWN or TOUCH_HOLD_LOST
 */
touch_hold_ev_t touch_hold_step(touch_hold_t *h, touch_rd_t rd, int *x,
                                int *y);

#ifdef __cplusplus
}
#endif
