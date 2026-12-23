/**
 * @file
 * @brief The ranges a servo run takes, defined once: the settings
 *        (settings_schema.c), a run's configuration (servo_run.h) and a
 *        plane's goals (plane.h) read them here.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief RUDDER AUTO's least throw a side, 0.1°: 0.5°. */
#define SERVO_RANGE_THROW_MIN_DDEG 5u
/** @brief Its largest, 0.1°: 90.0°. */
#define SERVO_RANGE_THROW_MAX_DDEG 900u
/** @brief A surface's least length, mm; 0 stands for no length. */
#define SERVO_RANGE_LENGTH_MIN_MM  10u
/** @brief Its largest, mm. */
#define SERVO_RANGE_LENGTH_MAX_MM  500u

/**
 * @brief Whether TEST has a step of this voltage: 4.8V, 6.0V, 7.4V and 8.4V
 *        are the ones there are.
 * @param mv The voltage, mV.
 * @return true for one of them.
 */
static inline bool servo_range_step_ok(unsigned mv)
{
    return mv == 4800u || mv == 6000u || mv == 7400u || mv == 8400u;
}

#ifdef __cplusplus
}
#endif
