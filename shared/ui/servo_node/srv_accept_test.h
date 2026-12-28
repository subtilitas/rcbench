/**
 * @file
 * @brief The test seam of srv_accept.h: what the host tests call of it and no
 *        firmware does.
 *
 * Private to its module, as it stands outside include/: no firmware file
 * includes it (tools/check_layers.py).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "srv_accept.h"

/**
 * @brief Whether an ACCEPT may go now, the need left out: the node up on a
 *        bonded link with its IOmcu, its link holding no card, the node
 *        SAFE, the pair idle,
 *        the local bench neither ARMED nor arming, no STOP latched here and
 *        none in the node's last KEEPALIVE.
 * @param node      The node as the pair reads it.
 * @param local     The local bench.
 * @param pair_idle The pair is PAIR_IDLE.
 * @return true when it may; false for a NULL argument.
 */
bool srv_accept_due(const pair_node_t *node, const pair_local_t *local,
                    bool pair_idle);

/** @brief The ask at its start: nothing asked.  @param a NULL does nothing. */
void srv_accept_init(srv_accept_t *a);
