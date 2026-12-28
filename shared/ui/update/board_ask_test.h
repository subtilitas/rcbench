/**
 * @file
 * @brief The test seam of board_ask.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "board_ask.h"

/**
 * @brief Where a control lies, in the body's coordinates.
 * @param part The control.
 * @return its rectangle; an empty one outside the enum
 */
gfx_rect_t board_ask_part(board_ask_part_t part);
