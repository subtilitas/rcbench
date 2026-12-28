/**
 * @file
 * @brief The test seam of rx_pick.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "rx_pick.h"

/**
 * @brief Row @p row of the open list.
 * @param row 0 to 15 for CH 1 to CH 16, RX_PICK_REVERSE or RX_PICK_REMOVE.
 * @return Its box; empty while none is open or past the rows.
 */
gfx_rect_t rx_pick_row(unsigned row);
