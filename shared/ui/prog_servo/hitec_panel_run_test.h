/**
 * @file
 * @brief The test seam of hitec_panel_run.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "hitec_panel_run.h"

/** @brief The values the servo holds after the last write's read-back
 *         (hitec_prog_run_values()).
 *  @param value Receives the left and the right travel.
 *  @return false while no read-back stands. */
bool hitec_panel_run_values(uint16_t value[2]);
