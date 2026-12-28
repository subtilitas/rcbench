/**
 * @file
 * @brief The test seam of servo_node_drive.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_node_drive.h"

/**
 * @brief The band's line refusing a SYNC of two servos on two boards.
 * @param a One servo's port.
 * @param b The other's.
 * @return The line, or NULL when both are on one IOmcu.
 */
const char *servo_node_drive_sync_refusal(const port_ref_t *a,
                                          const port_ref_t *b);
