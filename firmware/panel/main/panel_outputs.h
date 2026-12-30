/**
 * @file
 * @brief main.c: what the IOmcu says of its outputs, for the screens and the
 *        control task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>

#include "bind_link.h"

/**
 * @brief What the IOmcu says its outputs are.
 *
 * Written by the control task, read by the render loop and the control task;
 * s_snap_lock.
 */
extern bind_reading_t s_outputs_read;

/**
 * @brief Whether s_outputs_read is a reading the render loop has not taken.
 *
 * Set by the control task, taken by the render loop; s_snap_lock.
 */
extern bool s_outputs_read_fresh;

/**
 * @brief The number of s_outputs_read (rx_pass_rebound()), for
 *        rxp_map_confirm().
 *
 * Set by the control task, read by the render loop; s_snap_lock.
 */
extern uint32_t s_outputs_read_no;

/**
 * @brief State of the last reading of the output pages.
 *
 * Control task only.
 */
extern bind_read_t s_bind_read;

/**
 * @brief GPIOs of the slots the SERVO screen's horn drives, packed in one word
 *        (servo_link_binding()).
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_ullong s_servo_pins;

/**
 * @brief Whether a binding was read.
 *
 * Written by the control task, read by the render loop and the control task;
 * atomic.
 */
extern atomic_bool s_servo_pins_known;

/**
 * @brief For the SERVO screen's runs: the SENSE page holds the encoder
 *        enabled.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_bool s_enc_held;

/**
 * @brief What became of the last output-page write: an outputs_result_t in
 *        bits 7 to 0 and, for a refusal, its link_bind_why_t in bits 15 to 8
 *        (OUTPUTS_RESULT_PACK()).
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_int s_outputs_result;

/** @brief A result and its cause as s_outputs_result holds them. */
#define OUTPUTS_RESULT_PACK(res, why) ((int)(res) | ((int)(why) << 8))
