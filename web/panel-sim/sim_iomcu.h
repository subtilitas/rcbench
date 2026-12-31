/**
 * @file
 * @brief The example's IOmcu as its screens are told of it: it answers and
 *        nothing is connected to its ports.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The throttle's protocol to MOTOR & ESC, once. */
void sim_iomcu_init(void);

/**
 * @brief Once a frame: KST, HITEC, RECEIVER, IOMCU, MOTOR & ESC's target
 *        and the servo rail's meter.
 * @param now_ms the clock, ms
 * @param armed  the bench is ARMED
 */
void sim_iomcu_frame(uint32_t now_ms, bool armed);

#ifdef __cplusplus
}
#endif
