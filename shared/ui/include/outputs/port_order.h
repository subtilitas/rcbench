/**
 * @file
 * @brief In which order the lists and the grid show the bench's ports and
 *        outputs: by their positions on the board's connectors.
 *
 * The link numbers the programming ports and the servo outputs in an order of
 * its own (outbind_roles_t::prog and ::out).  On a board with connectors a
 * person reads positions, J1-1 to J1-4, so every list and grid takes its rows
 * here.  The order follows from the GPIOs in the board's connector table
 * (outbind_roles_t::conns); no second table says it.  A row keeps the port's
 * number as its value: what is kept, sent and driven stays the port's.
 *
 * A module, whose pins are chosen, and the servo nodes' boards show their
 * ports and outputs in the link's order.
 *
 * Text and tables only, no drawing; UI task.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief port_order_rank() of a pin on no connector for outputs. */
#define PORT_ORDER_NONE 0xFFu

/**
 * @brief The programming port in row @p row of a list of the bench's ports.
 *
 * By position while the board has all its ports on a connector, their
 * positions are known (port_name_j1_known()) and the list holds them all;
 * else row n holds port n + 1.
 *
 * @param row   from 0
 * @param count the ports the list holds
 * @return the port, from 1
 */
uint8_t port_order_port(unsigned row, unsigned count);

/**
 * @brief The catalogue pin in place @p place of the grid of @p board's
 *        outputs: outbind_cell_index()'s cells in the order of the
 *        connectors' positions, one on none after them.
 * @param board the board's identity (outbind_roles())
 * @param place from 0
 * @return the catalogue index; the board's pin count past the last cell
 */
uint8_t port_order_cell(uint16_t board, uint8_t place);

/**
 * @brief The place of GPIO @p gpio among the positions of @p board's output
 *        connectors, to sort outputs by.
 * @param board the board's identity (outbind_roles())
 * @param gpio  the pin
 * @return from 0; PORT_ORDER_NONE for a pin on none, and on a module
 */
uint8_t port_order_rank(uint16_t board, uint8_t gpio);

#ifdef __cplusplus
}
#endif
