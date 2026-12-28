/**
 * @file
 * @brief The test seam of imu_ctl.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "imu_ctl.h"

/**
 * @brief The link state of @p c (imu_view_t.link).
 * @param c The controller; NULL is IMU_LINK_OFF.
 * @return The state.
 */
imu_link_t imu_ctl_link(const imu_ctl_t *c);
