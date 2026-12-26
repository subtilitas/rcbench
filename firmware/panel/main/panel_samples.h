/**
 * @file panel_samples.h
 * @brief main.c: the queues of samples from the control task to the render
 *        loop.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"

#include "sense_link.h"
#include "servo_source.h"
#include "supply.h"

/**
 * @brief The bench samples, bench_state_t, one entry each.
 *
 * Queue, made before the tasks start: the control task sends, the render loop
 * takes and, when it is full, the control task drops the oldest.
 */
extern QueueHandle_t s_sample_q;

/**
 * @brief The output encoder's readings, servo_test_enc_t, each once.
 *
 * Queue, made before the tasks start: the control task sends, the render loop
 * takes and, when it is full, the control task drops the oldest.
 */
extern QueueHandle_t s_enc_q;

/**
 * @brief The INA3221's CH1 windows from the ring, each number once and in
 *        order, each with the servo rail's meter and its change count as
 *        decided in the poll that took it (servo_screen_window()).  Full
 *        means the renderer is SAMPLE_Q_LEN windows behind, and the oldest is
 *        dropped.
 */
typedef struct {
    sense_link_win_t  win;  /**< The window of CH1. */
    /** @brief The servo rail's meter when the poll took the window. */
    servo_source_id_t source;
    /** @brief The meter's change count as of the same poll. */
    uint32_t          changes;
    servo_source_why_t dropped;     /**< why it stopped being the meter */
    /** @brief The change count at which it stopped, as supply_item_t's. */
    uint32_t          dropped_at;
} servo_win_item_t;

/**
 * @brief The windows of CH1, servo_win_item_t.
 *
 * Queue, made before the tasks start: the control task sends, the render loop
 * takes and, when it is full, the control task drops the oldest.
 */
extern QueueHandle_t s_win_q;

/**
 * @brief One window of the INA3221 channel in the ESC's supply line, for a
 *        stick run counting its beeps from them (esc_stick_panel_meter()).
 *
 * Each number once and in order.  Full means the renderer is SAMPLE_Q_LEN
 * windows behind, and the oldest is dropped: the run sees the gap in the
 * numbers.
 */
typedef struct {
    uint8_t  channel;           /**< 0 to 11                              */
    uint16_t window;            /**< the window's number                  */
    int32_t  max_ma;            /**< its highest current, mA; INT16_MAX
                                     for a sample at the range's top      */
    bool     current;           /**< it holds current samples             */
} stick_meter_item_t;

/**
 * @brief The windows of the channel in the ESC's supply line,
 *        stick_meter_item_t.
 *
 * Queue, made before the tasks start: the control task sends, the render loop
 * takes and, when it is full, the control task drops the oldest.
 */
extern QueueHandle_t s_meter_q;

/*
 * The bench page is polled every 50ms, so a sample is 1/20s of plot.  The
 * motor screen scales its time axis by the same number; the two have to
 * agree or the axis lies about how long ago something happened.
 */
#define PANEL_SAMPLE_HZ   20.0f  /**< Bench samples per second. */

/**
 * @brief One entry of s_supply_q: a supply sample with the servo rail's meter
 *        as of the same poll.
 */
typedef struct {
    supply_state_t    st;  /**< The supply's sample. */
    /** @brief The servo rail's meter when the sample was queued. */
    servo_source_id_t source;
    /** @brief The meter's change count as of the same poll. */
    uint32_t          changes;
    /**
     * @brief Why the INA3221 last stopped being the meter, and at which count
     *        (servo_source_dropped()), as of the same poll.
     */
    servo_source_why_t dropped;
    /** @brief The change count at which it stopped. */
    uint32_t          dropped_at;
} supply_item_t;

/**
 * @brief The supply's samples, supply_item_t, one entry each.
 *
 * Queue, made before the tasks start: the control task sends, the render loop
 * takes and, when it is full, the control task drops the oldest.
 */
extern QueueHandle_t s_supply_q;
