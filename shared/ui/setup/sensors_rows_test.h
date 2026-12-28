/**
 * @file
 * @brief The test seam of sensors_rows.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sensors_rows.h"

/**
 * @brief Part @p a's state as last set.
 *
 * @param a the part
 * @return its state
 */
sens_part_t sensors_rows_status(int a);

/**
 * @brief Programming port @p port's WATCHED BY label: "INA3221 0x41 CH2"
 *        for the channel watching PORT n, else "INA3221 PROG 5V" for the
 *        one watching the ports' 5V (the rbmod carrier's CH3).
 *
 * @param port the port, 0 to 3.
 * @param buf  where the label goes.
 * @param n    the size of @p buf, bytes.
 * @return @p buf; "" while no channel watches the port, for a port past 3
 *         and for no buffer.
 */
const char *sensors_rows_port_watch(unsigned port, char *buf, size_t n);

/**
 * @brief The IMU's state as last set.
 * @return The link state.
 */
imu_link_t sensors_rows_imu(void);
