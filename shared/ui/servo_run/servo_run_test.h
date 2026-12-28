/**
 * @file
 * @brief The test seam of servo_run.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_run.h"

/** @brief Whether that port is the bound node's.
 *  @return true when that port is the bound node's. */
bool servo_run_node_here(void);
