/**
 * @file
 * @brief The test seam of servo_node_target.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_node_target.h"

/**
 * @brief Why ARM is refused on the stored target: the pick's reasons;
 *        on LIVE, SWEEP and RUDDER (servo_screen_fn()) the port's
 *        (servo_node_drive_refusal()); elsewhere
 *        `NODE S3: THIS SCREEN DRIVES LOCAL PORTS ONLY`.
 * @return The line, valid until the next call; NULL for a local target
 */
const char *servo_node_target_arm_refusal(void);
