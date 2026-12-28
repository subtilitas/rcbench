/**
 * @file
 * @brief The test seam of copy_pick.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "copy_pick.h"

/**
 * @brief The catalogue entry the list is for.
 * @return The entry, or -1 while no list is open.
 */
int copy_pick_index(void);

/**
 * @brief The list's box.
 * @return The box, empty while no list is open.
 */
gfx_rect_t copy_pick_rect(void);

/**
 * @brief Row @p row of the open list.
 * @param row 0 to OUTBIND_COPY_CHANNELS - 1 for CH 1 to CH 8, COPY_PICK_REMOVE
 *            for REMOVE.
 * @return Its box, empty while no list is open or past the rows.
 */
gfx_rect_t copy_pick_row(unsigned row);
