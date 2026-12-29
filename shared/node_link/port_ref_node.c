/**
 * @file
 * @brief The GPIO of the servo node's ports; see port_ref_node.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "port_ref_node.h"

#include <stddef.h>

#include "out_bind.h"

uint8_t port_ref_node_gpio(uint8_t board, unsigned k)
{
    if ((board != (uint8_t)OUTBIND_BOARD_RSN
         && board != (uint8_t)OUTBIND_BOARD_RSN9)
        || k < 1u || k > PORT_REF_NODE_PORTS) {
        return PORT_REF_NO_GPIO;
    }
    const outbind_roles_t *roles = outbind_roles(board);
    if (roles == NULL || k > OUTBIND_FIXED_OUTS) {
        return PORT_REF_NO_GPIO;
    }
    return roles->out[k - 1u];
}
