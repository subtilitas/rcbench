/**
 * @file
 * @brief The ports of the servo node's IOmcu (input/output microcontroller):
 *        their count and the GPIO (general-purpose input/output) of each,
 *        from the catalogue of its board (out_bind.h).  port_ref.h has a
 *        port's reference and its names.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The node's servo outputs: S1 to S9. */
#define PORT_REF_NODE_PORTS 9u
/** @brief No GPIO: a board or a port the catalogue does not name. */
#define PORT_REF_NO_GPIO 0xFFu

/**
 * @brief The GPIO of node port S @p k on node board @p board, from the
 *        board's catalogue.
 * @param board The node IOmcu's board: 3 or 4 (outbind_board_id_t).
 * @param k     1 to 9.
 * @return The GPIO; PORT_REF_NO_GPIO for another board or @p k.
 */
uint8_t port_ref_node_gpio(uint8_t board, unsigned k);

#ifdef __cplusplus
}
#endif
