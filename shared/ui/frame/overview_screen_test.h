/**
 * @file
 * @brief The test seam of overview_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "overview_screen.h"

/** @brief Marks the whole screen to be drawn again. */
void overview_invalidate(void);

/**
 * @brief Whether the tile in slot @p slot carries the SIMULATED mark now.
 *
 * @param slot the slot, row by row from the top left
 * @return true when the tile shows the mark; false for an empty slot or
 *         one past the grid
 */
bool overview_screen_tile_marked(int slot);

/**
 * @brief The grid's columns: 4.
 *
 * @return the columns
 */
int overview_screen_columns(void);

/**
 * @brief Gives the line under a tile's name in the language in force.
 *
 * @param slot the slot
 * @return the line; NULL for an empty slot
 */
const char *overview_screen_tile_line(int slot);
