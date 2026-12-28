/**
 * @file
 * @brief The test seam of upd_wizard.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "upd_wizard.h"

/**
 * @brief Whether a state blocks the steps after it.
 * @param s the state
 * @return true for OPEN, HELD, RUNNING, PENDING, WAITING and FAILED
 */
bool upd_wiz_blocks(upd_wiz_state_t s);
