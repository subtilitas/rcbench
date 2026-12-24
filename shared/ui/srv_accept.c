/**
 * @file
 * @brief When the panel asks the servo node for ACCEPT and for its rail
 *        packets (srv_accept.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_accept.h"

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
    return node->up && node->bonded && node->iomcu && !held
           && !node->off_late
           && node->arm == (uint8_t)PAIR_NARM_SAFE && pair_idle
           && !local->armed && !local->arming && !local->stopped;
}

void srv_accept_init(srv_accept_t *a)
{
    if (a != NULL) {
        a->asked = false;
    }
}

void srv_accept_again(srv_accept_t *a)
{
    if (a != NULL) {
        a->asked = false;
    }
}

bool srv_accept_step(srv_accept_t *a, bool need, const pair_node_t *node,
                     const pair_local_t *local, bool pair_idle)
{
    if (a == NULL || node == NULL) {
        return false;
    }
    /* No need, no link or no bond: the next need, or the next bonded
     * link, asks again; an ACCEPT a lost bond dropped is asked again. */
    if (!need || !node->up || !node->bonded) {
        a->asked = false;
        return false;
    }
    /* A node that accepts without its card is asked again after each STOP
     * and each loss: no person has to be there. */
    a->asked = a->asked && !node->accept_free;
    if (a->asked || !srv_accept_due(node, local, pair_idle)) {
        return false;
    }
    a->asked = true;
    return true;
}
