/**
 * @file
 * @brief The test seam of iomcu_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "iomcu_screen.h"

/**
 * @brief Where a part lies, in the body's coordinates.
 * @param part The part.
 * @return Its rectangle.
 */
gfx_rect_t iomcu_screen_part(iomcu_part_t part);

/**
 * @brief Whether a part takes a press now.
 * @param part The part.
 * @return true when a part takes a press now.
 */
bool iomcu_screen_ready(iomcu_part_t part);

/**
 * @brief The GPIO PIN shows: one of the view's pins.
 * @return The GPIO; 0xFF while the view has none.
 */
uint8_t iomcu_screen_pin(void);

/**
 * @brief Whether MODE shows RAW 1MHz.
 * @return true for raw mode.
 */
bool iomcu_screen_raw(void);
