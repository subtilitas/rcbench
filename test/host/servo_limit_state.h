/**
 * @file
 * @brief LIMIT RUN's state as the SERVO screen holds it, for the card's suite:
 *        servo_screen_int.h's names clash with the suite's own layout.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_limrun.h"

/**
 * @brief The screen's limit run.
 * @return its state, the screen's own
 */
servo_limrun_t *limit_state(void);
