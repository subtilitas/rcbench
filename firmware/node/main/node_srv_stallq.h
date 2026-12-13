/**
 * @file node_srv_stallq.h
 * @brief The stall stop's glue on the `srv` task (node_srv_stall.h): the
 *        GATT callback's mailbox, the rule set at the pump, each sense
 *        window judged at the pump, and the stop.  Internal to the servo
 *        role.
 *
 * The rule's set and end are named in RCNODE_T_SRV_WIN's op fields (op
 * RCNODE_OP_SRV_STALL, TAKEN with why 0, or REFUSED with NO PANEL); a stall
 * latches STOP through node_srv_pol_stall() and names the channel there
 * (TAKEN, why 1 for S1 to 9 for S9).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "node_srv_ask.h"
#include "node_srv_policy.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief From the GATT callback: an SRV_STALL into its mailbox, the newest
 *        replacing one not yet taken.
 * @param c The write, RCNODE_OP_SRV_STALL, decoded.
 */
void node_srv_post_stall(const rcnode_ctl_t *c);

/**
 * @brief From the pump: the SRV_STALL waiting taken, the sense windows
 *        judged, the rule ended with the link.
 * @param p        The policy (`srv`'s own).
 * @param ask      The ARM card (`srv`'s own): a stall closes it.
 * @param ble_up   The link stands.
 * @param accepted The link took a hold on the node's card (p->card).
 * @return true when a stall closed an open card.
 */
bool node_srv_stallq_pump(node_srv_pol_t *p, nsa_t *ask, bool ble_up, bool accepted);

#ifdef __cplusplus
}
#endif
