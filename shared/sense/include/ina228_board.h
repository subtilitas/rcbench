/**
 * @file
 * @brief The INA228 boards a user can name, and the values of each: shunt,
 *        voltage factor and current direction.
 *
 * A board is a preset.  It is written as its three values and read back from
 * them (ina228_board_of()); no setting, page or packet carries the board
 * itself, so the name cannot contradict the values.  The panel's rows for the
 * wired INA228 and for a power node, and a node's own screen, share this
 * table.  The panel's words are TX_I228_BOARD and the entries after it in
 * ui_text.def.
 *
 * The MATEK I2C-INA-BM: 200µΩ, VBUS at the battery.  The XT90 board (BIFRC
 * V1.1): 500µΩ, a divider of 30k over 10k before VBUS, the battery at the
 * left connector.  Its factor is measured on one board against a multimeter
 * with no load: 7.41V against 1.84V is 4.027, 10.91V against 2.71V is 4.026;
 * the divider with the part's 1MΩ input gives 4.03.  Its direction is read on
 * that one board.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "ina228.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The boards, in the order a row offers them. */
typedef enum {
    INA228_BOARD_MATEK = 0, /**< MATEK I2C-INA-BM                       */
    INA228_BOARD_XT90,      /**< the XT90 board, BIFRC V1.1             */
    INA228_BOARD_OWN,       /**< values that are no board's: own values */
    INA228_BOARD_COUNT
} ina228_board_t;

/** @brief What a board sets. */
typedef struct {
    uint16_t       shunt_uohm; /**< its shunt, µΩ                       */
    ina228_front_t front;      /**< its voltage factor and direction    */
} ina228_board_values_t;

/**
 * @brief The values of a board.
 *
 * @param board The board.
 * @return Its values; NULL for INA228_BOARD_OWN and out of range.
 */
const ina228_board_values_t *ina228_board_values(ina228_board_t board);

/**
 * @brief The board whose three values these are.
 *
 * @param shunt_uohm The shunt, µΩ.
 * @param front      The voltage factor, 0 as INA228_FACTOR_ONE, and the
 *                   direction.
 * @return The board; INA228_BOARD_OWN when one value is none of its.
 */
ina228_board_t ina228_board_of(uint32_t shunt_uohm,
                               const ina228_front_t *front);

#ifdef __cplusplus
}
#endif
