/**
 * @file
 * @brief BOARD, VOLTAGE FACTOR and CURRENT DIRECTION of a node's SETUP: the
 *        values behind the rows and their words, for the display node's
 *        screens (node_setup.h) and the touch nodes' (node_bui.h).  Pure C,
 *        under both screens' host suites.
 *
 * BOARD is a preset over shared/sense's table (ina228_board.h): a pick writes
 * the shunt, the factor and the direction into SETUP's copy, and the row names
 * the board whose three values the copy holds.  OWN VALUES is the name of
 * values that are no board's; picking it changes nothing.  Nothing stores the
 * board.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "ina228_board.h"
#include "node_store.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief BOARD's choices, ina228_board_t's order. */
#define NBV_BOARDS ((unsigned)INA228_BOARD_COUNT)
/** @brief CURRENT DIRECTION's choices: NORMAL, REVERSED. */
#define NBV_DIRS 2u

/**
 * @brief The board whose values these are.
 * @param v The values, edited or in force.
 * @return ina228_board_t; INA228_BOARD_COUNT while the shunt or the factor
 *         cannot be read.
 */
unsigned nbv_board(const nst_vals_t *v);

/**
 * @brief A board picked: its shunt, factor and direction into the values.
 *        INA228_BOARD_OWN and a number past it change nothing.
 * @param v     Receives shunt, factor and direction.
 * @param board The board's number, below NBV_BOARDS.
 */
void nbv_board_take(nst_vals_t *v, unsigned board);

/**
 * @brief A board's name.
 * @param lang  RCNODE_LANG_*.
 * @param board nbv_board()'s answer.
 * @return The name; NOT READABLE for INA228_BOARD_COUNT and past it.
 */
const char *nbv_board_name(uint8_t lang, unsigned board);

/**
 * @brief A direction's word.
 * @param lang     RCNODE_LANG_*.
 * @param reversed The direction.
 * @return NORMAL or REVERSED.
 */
const char *nbv_dir_name(uint8_t lang, bool reversed);

/**
 * @brief A voltage factor as text, "4.030".
 * @param lang  RCNODE_LANG_*.
 * @param milli The factor, 0.001 steps; NST_FACTOR_UNREAD gives NOT READABLE.
 * @param buf   Receives the text.
 * @param n     Its size.
 */
void nbv_factor(uint8_t lang, uint16_t milli, char *buf, size_t n);

/**
 * @brief The keypad's digits as the factor they make, the point three digits
 *        from the right: "4030" is "4.030".
 * @param digits The digits typed, "" gives "".
 * @param buf    Receives the text.
 * @param n      Its size.
 */
void nbv_typed(const char *digits, char *buf, size_t n);

#ifdef __cplusplus
}
#endif
