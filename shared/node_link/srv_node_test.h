/**
 * @file
 * @brief The test seam of srv_node.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_node.h"

/**
 * @brief ARM for @p roles, as srv_node_arm(): the bench's one state
 *        (bench_pair.h) sends the run's roles.
 * @param c      The controller.
 * @param roles  The ARM value: LINK_ARM_ALL or LINK_ARM_ROLES bits, not 0.
 * @param now_ms The clock, ms.
 * @return As srv_node_arm(); SRV_ARM_NO_NODE for a roles value of 0.
 */
srv_arm_t srv_node_arm_roles(srv_node_t *c, uint16_t roles, uint32_t now_ms);

/**
 * @brief ACCEPT (RCNODE_OP_SRV_ACCEPT), once: the node's accept card,
 *        whose 2s hold accepts this link and ends the node's latch without
 *        arming.  Owed as an ARM is, and dropped by a stop or a SAFE.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return As srv_node_arm().
 */
srv_arm_t srv_node_accept(srv_node_t *c, uint32_t now_ms);
