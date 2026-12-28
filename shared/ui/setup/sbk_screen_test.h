/**
 * @file
 * @brief The test seam of sbk_screen.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sbk_screen.h"

/** @brief The file chosen, an index of sbk_files(). @return It; -1 none. */
int sbk_screen_chosen(void);

/**
 * @brief Whether HOLD 2s TO LOAD takes a press now.
 * @return true when HOLD 2s TO LOAD takes a press now.
 */
bool sbk_screen_hold_ready(void);
