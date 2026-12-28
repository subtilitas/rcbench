/**
 * @file
 * @brief The test seam of rio_esc.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "rio_esc.h"

/**
 * @brief The node's ESC wire target on S @p k: its OUTPUTS slot that
 *        renders a throttle on S<k>'s GPIO, else its DShot programming port
 *        on that GPIO (LINK_EW_TARGET_PORT and the port).
 * @param s     The snapshot; OUTPUTS, CHAN_CFG and PROG read.
 * @param board The node IOmcu's board.
 * @param k     1 to 9.
 * @return LINK_EW_W_TARGET's value; RIO_ESC_NO_TARGET for none, a page not
 *         read, a board or @p k without a GPIO, or NULL.
 */
uint16_t rio_esc_target_of(const rio_snap_t *s, uint8_t board, unsigned k);

/**
 * @brief The node's YGE port on S @p k: its programming port on S<k>'s
 *        GPIO (rio_prog_port_of()).
 * @param s     The snapshot; PROG read.
 * @param board The node IOmcu's board.
 * @param k     1 to 9.
 * @return 0 to LINK_PG_PORTS_MAX - 1; RIO_ESC_NO_PORT for none.
 */
uint8_t rio_esc_yge_port_of(const rio_snap_t *s, uint8_t board, unsigned k);

/**
 * @brief Why an OPEN on a page's node port does not go now.
 * @param p   The module.
 * @param r   The context.
 * @param in  What the other tasks say.
 * @param yge The YGE page's, else ESC wire's.
 * @return rio_esc_why_t; RIO_ESC_NO_NODE for a NULL argument.
 */
uint8_t rio_esc_why(const rio_esc_t *p, const rio_t *r,
                    const rio_esc_in_t *in, bool yge);
