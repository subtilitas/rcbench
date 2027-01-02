/**
 * @file
 * @brief SETUP > SENSORS > INA228's Board row: the board the INA228 sits on,
 *        as a preset of its shunt, voltage factor and current direction.
 *
 * The row stands under the enable row while the INA228 is on.  It names the
 * board whose three values stand (ina228_board_of()) and OWN VALUES for any
 * others; a tap opens the list, and a board picked there is written as its
 * three settings.  The row itself is stored nowhere.  The three values stay
 * in rows of their own under it with every board.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "ina228_board.h"
#include "ui_setlist.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The Board row. */
extern const ui_setlist_custom_t sensors_i228_board_row;

/**
 * @brief A board's word on a row, in the language showing: MATEK, XT90 or
 *        OWN VALUES.
 * @param board The board; one out of range gives OWN VALUES.
 * @return The word.
 */
const char *sensors_i228_board_word(ina228_board_t board);

/**
 * @brief The board the wired INA228's settings name.
 * @return The board.
 */
ina228_board_t sensors_i228_board(void);

#ifdef __cplusplus
}
#endif
