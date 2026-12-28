/**
 * @file
 * @brief The test seam of servo_label_rows.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_label_rows.h"

/**
 * @brief SERVO ID's choice list as it stands: NONE, the ids, TYPE ID.
 * @return Its rows, 2 to 8.
 */
int servo_label_choices(void);

/**
 * @brief How many repaints servo_label_tick() asked, for the tests.
 * @return The count.
 */
uint32_t servo_label_repaints(void);
