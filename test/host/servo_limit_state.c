/**
 * @file
 * @brief See servo_limit_state.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limit_state.h"

#include "servo_screen_core_int.h"

servo_limrun_t *limit_state(void)
{
    return &s.lim;
}
