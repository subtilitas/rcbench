/**
 * @file
 * @brief BOARD, VOLTAGE FACTOR and CURRENT DIRECTION of a node's SETUP
 *        (node_board_vals.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_board_vals.h"

#include <stdio.h>
#include <stdlib.h>

#include "node_text.h"

unsigned nbv_board(const nst_vals_t *v)
{
    if (v->shunt == NST_SHUNT_UNREAD || v->factor == NST_FACTOR_UNREAD) {
        return INA228_BOARD_COUNT;
    }
    const ina228_front_t f = { .factor_milli = v->factor,
                               .reversed = v->reversed };
    return (unsigned)ina228_board_of(v->shunt, &f);
}

void nbv_board_take(nst_vals_t *v, unsigned board)
{
    const ina228_board_values_t *b = ina228_board_values((ina228_board_t)board);
    if (b == NULL) {
        return;
    }
    v->shunt = b->shunt_uohm;
    v->factor = b->front.factor_milli;
    v->reversed = b->front.reversed;
}

const char *nbv_board_name(uint8_t lang, unsigned board)
{
    static const int k_name[INA228_BOARD_COUNT] = {
        [INA228_BOARD_MATEK] = NS_TX_B_MATEK,
        [INA228_BOARD_XT90]  = NS_TX_B_XT90,
        [INA228_BOARD_OWN]   = NS_TX_B_OWN,
    };
    return ns_text(lang, board < NBV_BOARDS ? k_name[board] : NS_TX_NOT_READ);
}

const char *nbv_dir_name(uint8_t lang, bool reversed)
{
    return ns_text(lang, reversed ? NS_TX_REVERSED : NS_TX_NORMAL);
}

void nbv_factor(uint8_t lang, uint16_t milli, char *buf, size_t n)
{
    if (milli == NST_FACTOR_UNREAD) {
        snprintf(buf, n, "%s", ns_text(lang, NS_TX_NOT_READ));
    } else {
        snprintf(buf, n, "%u.%03u", milli / 1000u, milli % 1000u);
    }
}

void nbv_typed(const char *digits, char *buf, size_t n)
{
    buf[0] = '\0';
    if (digits[0] != '\0') {
        const unsigned long v = strtoul(digits, NULL, 10);
        snprintf(buf, n, "%lu.%03lu", v / 1000u, v % 1000u);
    }
}
