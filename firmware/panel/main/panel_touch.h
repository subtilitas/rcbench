/**
 * @file panel_touch.h
 * @brief main.c: the touch stream from the control task to the render loop,
 *        its numbers and its losses (touch_loss.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "touch_loss.h"
#include "touch_types.h"

/**
 * @brief One entry of s_touch_q: a touch event with its number, or a loss
 *        notice.
 */
typedef struct {
    touch_event_t evt;  /**< The touch event. */
    /** @brief The number the control task gave it (touch_loss.h). */
    uint32_t      seq;
    bool          lost;    /**< a loss notice, not an event */
} touch_item_t;

/**
 * @brief The touch events, numbered, touch_item_t.
 *
 * Queue, made before the tasks start: the control task sends, the render loop
 * takes and, when it is full, the control task drops the oldest.
 */
extern QueueHandle_t s_touch_q;

/**
 * @brief Events found missing from the driver's touch stream since boot.
 *
 * Written by the control task, read by the control task and the render loop;
 * atomic.
 */
extern atomic_uint s_drv_gaps;

/**
 * @brief The last number offered to s_touch_q, stored after the offer.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_tq_published;

/**
 * @brief s_touch_q's producer: the numbers offered and the last loss notice's
 *        (touch_loss.h).
 *
 * Control task only.
 */
extern touch_seq_tx_t s_tq_tx;

/**
 * @brief The drains of the driver's touch queue that ended, counted: the
 *        render loop stamps an ARM for a servo node with it and `blec` judges
 *        that ARM after a whole drain (arm_pump_judge()).
 *
 * Written by the control task at each control_pump(), read by the render loop
 * and `blec`; atomic.
 */
extern atomic_uint s_pumps;

/**
 * @brief s_tq_tx.lost_notice at that drain's end, stored before s_pumps counts
 *        it: what other tasks read, as s_tq_tx is the control task's alone.
 *
 * Written by the control task, read by `blec`; atomic.
 */
extern atomic_uint s_pump_notice;

/**
 * @brief Times the render loop dropped the screens' gestures for a touch loss.
 *
 * Written by the render loop, read by the control task, `blec` and the render
 * loop; atomic.
 */
extern atomic_uint s_loss_gen;

/**
 * @brief The arm the render loop has seen, set by a frame that began armed and
 *        found no loss.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_arm_ack;

/**
 * @brief The render loop's progress, for the control task's watchdog; see
 *        frame_watch.h and main.c.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_uint s_render_progress;

/**
 * @brief The render task made progress: a pass of its loop, or one card read
 *        inside a pass.  Render task only.
 */
static inline void render_progress(void)
{
    atomic_fetch_add(&s_render_progress, 1u);
}
