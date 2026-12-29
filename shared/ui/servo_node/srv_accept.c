/**
 * @file
 * @brief When the panel asks the servo node for ACCEPT and for its rail
 *        packets (srv_accept.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_accept.h"
#include "srv_accept_test.h"

#include <stddef.h>

#include "srvn_screen.h"

bool srv_accept_need(const srv_need_in_t *in)
{
    if (in == NULL || !in->node_on) {
        return false;
    }
    switch (in->screen) {
    case SCREEN_OUTPUTS:
        return true;
    case SCREEN_SERVO_LIVE:
    case SCREEN_SERVO_SWEEP:
    case SCREEN_SERVO_RUDDER:
    case SCREEN_SERVO_TEST:
    case SCREEN_SERVO_LIMRUN:
    case SCREEN_SERVO_RAUTO:
    case SCREEN_SERVO_KST:
    case SCREEN_SERVO_HITEC:
    case SCREEN_PLANE:          /* a batch on a node lends its port */
        return in->servo_k != 0u;
    case SCREEN_SERVO_NODE:
        return in->srvn_tab == (uint8_t)SRVN_TAB_TEST
               || in->srvn_tab == (uint8_t)SRVN_TAB_BUS;
    case SCREEN_MOTOR:
        /* Open before a port is picked: the ports offered are read
         * through the tunnel. */
        return in->esc_open || in->yge_open || in->esc_k != 0u
               || in->yge_k != 0u;
    default:
        return false;
    }
}

bool srv_pwrep_need(const srv_need_in_t *in, bool srvn_open)
{
    if (in == NULL || !in->node_on) {
        return false;
    }
    return srvn_open || in->servo_k != 0u || srv_accept_need(in);
}

bool srv_accept_due(const pair_node_t *node, const pair_local_t *local,
                    bool pair_idle)
{
    if (node == NULL || local == NULL) {
        return false;
    }
    const bool held = node->accepted && node->panel == PAIR_NPANEL_LINKED;
    /* The link bonded: an ACCEPT before the stored key's encryption ends
     * would be refused and not asked again. */
    /* Not under the STOP flag of a KEEPALIVE sent before the reset: the node
     * refuses an ACCEPT then. */
    return node->up && node->bonded && node->iomcu && !held && !node->ka_stop
           && !node->off_late
           && node->arm == (uint8_t)PAIR_NARM_SAFE && pair_idle
           && !local->armed && !local->arming && !local->stopped;
}

void srv_accept_init(srv_accept_t *a)
{
    if (a != NULL) {
        *a = (srv_accept_t){ false, false, false };
    }
}

void srv_accept_again(srv_accept_t *a)
{
    if (a != NULL) {
        a->asked = false;
    }
}

/**
 * @brief The panel's STOP: its reset, a person's 2s hold, asks once more.
 * @param a     The ask.
 * @param node  The node.
 * @param local The local bench; NULL changes nothing.
 */
static void follow_stop(srv_accept_t *a, const pair_node_t *node,
                        const pair_local_t *local)
{
    if (local == NULL) {
        return;
    }
    if (a->stopped && !local->latched) {
        a->freed = true;
        a->asked = a->asked && !node->accept_free;
    }
    a->freed = a->freed && !local->stopped && node->up
               && node->panel == (uint8_t)PAIR_NPANEL_STOPPED;
    a->stopped = local->latched;
}

bool srv_accept_step(srv_accept_t *a, bool need, const pair_node_t *node,
                     const pair_local_t *local, bool pair_idle)
{
    if (a == NULL || node == NULL) {
        return false;
    }
    follow_stop(a, node, local);
    /* No need, no link or no bond: the next need, or the next bonded
     * link, asks again; an ACCEPT a lost bond dropped is asked again. */
    if (!need || !node->up || !node->bonded) {
        a->asked = false;
        return false;
    }
    if (node->accept_free && node->panel == (uint8_t)PAIR_NPANEL_STOPPED
        && !a->freed) {
        return false;           /* no answer to a STOP: a person's reset is */
    }
    if (a->asked || !srv_accept_due(node, local, pair_idle)) {
        return false;
    }
    a->asked = true;
    return true;
}
