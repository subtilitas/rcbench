/**
 * @file
 * @brief The INA228 boards' values.  See ina228_board.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "ina228_board.h"

#include <stddef.h>

/** @brief The boards' values, by ina228_board_t. */
static const ina228_board_values_t k_boards[INA228_BOARD_OWN] = {
    [INA228_BOARD_MATEK] = { 200u, { INA228_FACTOR_ONE, false } },
    [INA228_BOARD_XT90]  = { 500u, { 4030u, true } },
};

const ina228_board_values_t *ina228_board_values(ina228_board_t board)
{
    return ((unsigned)board < (unsigned)INA228_BOARD_OWN) ? &k_boards[board]
                                                          : NULL;
}

ina228_board_t ina228_board_of(uint32_t shunt_uohm, const ina228_front_t *front)
{
    const uint16_t factor = front->factor_milli != 0u
                                ? front->factor_milli
                                : (uint16_t)INA228_FACTOR_ONE;
    for (unsigned b = 0u; b < (unsigned)INA228_BOARD_OWN; ++b) {
        const ina228_board_values_t *v = &k_boards[b];
        if (shunt_uohm == v->shunt_uohm && factor == v->front.factor_milli
            && front->reversed == v->front.reversed) {
            return (ina228_board_t)b;
        }
    }
    return INA228_BOARD_OWN;
}
