/**
 * @file
 * @brief The servo node's controller on the panel: what its parts share
 *        (srv_node.c, srv_node_chan.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "srv_node.h"

/**
 * @brief Whether a node whose INFO stands is linked.
 * @param c The controller.  @return true when it is.
 */
static inline bool srv_node_up(const srv_node_t *c)
{
    return rnode_on(&c->core) && c->linked && c->info_ok;
}

/**
 * @brief Whether a bonded node whose INFO stands is linked: the panel's
 *        own writes may be owed.
 * @param c The controller.  @return true when it is.
 */
static inline bool srv_node_bonded_up(const srv_node_t *c)
{
    return srv_node_up(c) && c->bonded;
}

/**
 * @brief The CMD owed went to the central.
 * @param c The controller.  @param now_ms The clock.
 */
void srv_node_cmd_sent(srv_node_t *c, uint32_t now_ms);

/**
 * @brief The bond went while the link stands: with commands asked and the
 *        node ARMED one error and SAFE, which needs no bond.
 * @param c The controller.
 */
void srv_node_cmd_unbonded(srv_node_t *c);

/**
 * @brief The node took the CMD sent last: the gap counts from its sending.
 * @param c The controller.
 */
void srv_node_cmd_took(srv_node_t *c);

/**
 * @brief The gap in the commands of an ARMED node: at SRV_CMD_GAP_MS, or
 *        SRV_CMD_REST_MS with every servo at its rest, one error, SAFE
 *        owed, no command until the node left ARMED.
 * @param c The controller.  @param now_ms The clock.
 */
void srv_node_cmd_watch(srv_node_t *c, uint32_t now_ms);
