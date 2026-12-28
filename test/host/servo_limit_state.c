/**
 * @file
 * @brief See servo_limit_state.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limit_state.h"

#include "servo_state_test.h"

servo_limrun_t *limit_state(void)
{
    return servo_state_lim();
}
