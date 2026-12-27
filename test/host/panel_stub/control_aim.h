/**
 * @file
 * @brief SERVO's target set and published as the render loop does it, for the
 *         suites whose code judges an order (panel_control_settings.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "panel_control_settings.h"
#include "settings.h"

/** @brief Sets SERVO's target and publishes it.  @param target Its value. */
static inline void control_aim(int target)
{
    settings_set(SET_SERVO_TARGET, (float)target);
    control_settings_edited(SET_SERVO_TARGET);
    control_settings_publish();
}
