/**
 * @file
 * @brief The bench's ports and outputs by their positions; see port_order.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "port_order.h"

#include <stddef.h>

#include "out_bind.h"
#include "port_name.h"
#include "prog_choice.h"
#include "ui_board.h"

/**
 * @brief The port whose wire is GPIO @p gpio.
 * @param gpio the pin
 * @return from 1, 0 for none
 */
static uint8_t port_on(uint8_t gpio)
{
    for (uint8_t n = 1u; n <= OUTBIND_FIXED_PROGS; ++n) {
        if (prog_choice_gpio(n) == gpio) {
            return n;
        }
    }
    return 0u;
}

uint8_t port_order_port(unsigned row, unsigned count)
{
    const outbind_roles_t *r = ui_board_roles();
    uint8_t ports[OUTBIND_FIXED_PROGS];
    unsigned found = 0u;
    for (unsigned k = 0u; r != NULL && port_name_j1_known()
                          && k < r->conn_count; ++k) {
        const outbind_conn_t *c = &r->conns[k];
        for (unsigned p = 0u; c->kind == (uint8_t)OUTBIND_CONN_PROG
                              && p < c->count; ++p) {
            const uint8_t n = port_on(c->gpio[p]);
            if (n != 0u && found < OUTBIND_FIXED_PROGS) {
                ports[found++] = n;
            }
        }
    }
    if (found != OUTBIND_FIXED_PROGS || count != found || row >= found) {
        return (uint8_t)(row + 1u);
    }
    return ports[row];
}

uint8_t port_order_rank(uint16_t board, uint8_t gpio)
{
    const outbind_roles_t *r = outbind_roles(board);
    uint8_t at = 0u;
    for (unsigned k = 0u; r != NULL && k < r->conn_count; ++k) {
        const outbind_conn_t *c = &r->conns[k];
        for (unsigned p = 0u; c->kind == (uint8_t)OUTBIND_CONN_OUT
                              && p < c->count; ++p, ++at) {
            if (c->gpio[p] == gpio) {
                return at;
            }
        }
    }
    return PORT_ORDER_NONE;
}

uint8_t port_order_cell(uint16_t board, uint8_t place)
{
    const outbind_pin_t *pins = outbind_pins(board);
    const uint8_t cells = outbind_cell_count(board);
    if (pins == NULL || outbind_roles(board) == NULL || place >= cells) {
        return outbind_cell_index(board, place);
    }
    for (uint8_t k = 0u; k < cells; ++k) {
        /* The cells before this one: a lower place, or the same one and an
         * earlier cell. */
        const uint8_t i = outbind_cell_index(board, k);
        const uint8_t mine = port_order_rank(board, pins[i].gpio);
        uint8_t before = 0u;
        for (uint8_t j = 0u; j < cells; ++j) {
            const uint8_t rank = port_order_rank(
                board, pins[outbind_cell_index(board, j)].gpio);
            if (rank < mine || (rank == mine && j < k)) {
                ++before;
            }
        }
        if (before == place) {
            return i;
        }
    }
    return outbind_cell_index(board, place);
}
