/**
 * @file
 * @brief The test seam of scanner_code.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "scanner_code.h"

/**
 * @brief Where a part lies, in the body's coordinates.
 * @param part The part.
 * @return Its rectangle.
 */
gfx_rect_t scanner_code_part(scanner_part_t part);

/**
 * @brief Whether HOLD 2s: FACTORY RESET takes a press now.
 * @return true while SETUP's Scanner row is ON.
 */
bool scanner_code_hold_ready(void);
