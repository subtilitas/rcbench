/**
 * @file panel_bench.h
 * @brief main.c: the output bank, the arming policy, the throttle and which
 *        arm is in force.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "arming.h"
#include "outputs.h"
#include "panel_time.h"

/**
 * @brief The panel's throttle, as a channel in an output bank.
 *
 * The ramp is a proportion of travel per second rather than a percentage, so
 * the same number means the same speed on an output whose travel is not
 * measured in percent.
 */
#define PANEL_CH_THROTTLE     0u

/** @brief The output bank.  Control task; bring-up before the task starts. */
extern outputs_t s_out;

/**
 * @brief The arming policy's state.
 *
 * Control task; bring-up before the task starts.
 */
extern arming_t s_arm;

/**
 * @brief The throttle command, 0 to LINK_THROTTLE_MAX.
 *
 * Control task; bring-up before the task starts.
 */
extern uint16_t s_throttle_hundredths;

/**
 * @brief A disarm returns the command to zero, here and in the output bank.
 *
 * An arm starts from nothing.  A command kept across a disarm would go out in
 * the transaction that arms next: the bench would go from stopped to whatever
 * was last set, with the ramp on the far side of the arm rather than in front
 * of it.
 */
static inline void throttle_to_zero(void)
{
    s_throttle_hundredths = 0u;
    (void)outputs_set(&s_out, PANEL_CH_THROTTLE, 0u, now_ms());
}

/**
 * @brief Which arm, for the render loop's ack; the snapshot carries it.
 *
 * Control task only.
 */
extern uint32_t s_arm_gen;
