/**
 * @file node_srv_ble.c
 * @brief The servo role's part of node_ble.c (node_role_t's `ble`): which
 *        CONTROL writes the link's bond lets through and where they go,
 *        and the security manager's hooks (node_srv_bsec.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"
#include "node_srv_bsec.h"
#include "node_srv_frame.h"

/**
 * @brief The page tunnel (RCNODE_OP_SRV_TUN): its own layout, up to
 *        RCNODE_TUN_MAX bytes; a bonded link's only.
 * @param conn The connection.
 * @param b    The bytes.
 * @param n    Their count.
 * @return NODE_CTL_PASS for every other write.
 */
static node_ctl_ans_t ble_write(uint16_t conn, const uint8_t *b, size_t n)
{
    if (n == 0u || b[0] != RCNODE_OP_SRV_TUN) {
        return NODE_CTL_PASS;
    }
    if (!node_srv_bsec_allows(conn, RCNODE_OP_SRV_TUN, 0u)) {
        return NODE_CTL_BOND;
    }
    const rcnode_err_t e = node_srv_ble_tunnel(b, n);
    return e == RCNODE_OK        ? NODE_CTL_TAKEN
           : e == RCNODE_ERR_LEN ? NODE_CTL_LEN
                                 : NODE_CTL_VALUE;
}

/**
 * @brief Every write by its op and the link's bond: STOP and the OFFs from
 *        any central, the panel's writes from a bond only.  The panel's
 *        KEEPALIVE, STOP, ARM and SAFE go to `srv` at once: none waits
 *        behind the node task's queue.
 * @param conn The connection.
 * @param c    The write.
 * @return NODE_CTL_TAKEN or NODE_CTL_BOND; NODE_CTL_PASS for LANG.
 */
static node_ctl_ans_t ble_control(uint16_t conn, const rcnode_ctl_t *c)
{
    const uint8_t arg = c->op == RCNODE_OP_SRV_POWER    ? c->pw_on
                        : c->op == RCNODE_OP_SRV_SOURCE ? c->src
                        : c->op == RCNODE_OP_SRV_TRIP   ? c->trip_ch
                                                        : 0u;
    if (!node_srv_bsec_allows(conn, c->op, arg)) {
        return NODE_CTL_BOND;
    }
    /* An ARM and an ACCEPT carry the central's address to the node's card. */
    uint8_t addr[6];
    const bool known = node_srv_frame_wants_addr(c->op)
                       && node_srv_bsec_peer(conn, addr);
    /* The bond as the node's own link state has it, judged on this write's
     * link: an ARM, an ACCEPT and a grant of a bond may skip the card in
     * APP MODE. */
    const bool bonded = node_srv_frame_wants_bond(c->op)
                        && node_srv_bsec_bonded(conn);
    return node_srv_ble_control(c, known ? addr : NULL, bonded)
               ? NODE_CTL_TAKEN : NODE_CTL_PASS;
}

const node_role_ble_t node_srv_ble = {
    .write = ble_write,
    .control = ble_control,
    .start = node_srv_bsec_start,
    .connected = node_srv_bsec_connected,
    .link_end = node_srv_bsec_link_end,
    .security = node_srv_bsec_gap,
    .tell_second = true,
};
