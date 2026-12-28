/**
 * @file
 * @brief The test seam of servo_end_ask.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_end_ask.h"

/** @brief The supply while the question waits: off where the bench switched
 *         it off and reads it so; a servo node's rail stays on.
 *  @return its sentence */
const char *ea_supply_text(void);

/** @brief A button's place.
 *  @param area The column.  @param part Which.
 *  @param side SERVO_LIMRUN_LO or SERVO_LIMRUN_HI; no matter for EA_GO.
 *  @return its rectangle; empty for one not offered now */
gfx_rect_t ea_rect(gfx_rect_t area, ea_part_t part, unsigned side);
