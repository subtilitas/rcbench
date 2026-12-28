/**
 * @file
 * @brief The test seam of imu_sensor.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "imu_sensor.h"

/**
 * @brief Whether the sensor leaves the link alone: no calibration runs and
 *        no command waits to go out.
 * @param s The sensor, not NULL.
 * @return True when the sensor leaves the link alone.
 */
bool imu_sensor_quiet(const imu_sensor_t *s);
