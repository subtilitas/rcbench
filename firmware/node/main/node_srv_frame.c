/**
 * @file node_srv_frame.c
 * @brief The servo node's side of protocols/rcnode (node_srv_frame.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_frame.h"

#include <string.h>

_Static_assert((int)NODE_SRV_LINKED == (int)RCNODE_SRV_LINKED
               && (int)NODE_SRV_PANEL_LOST == (int)RCNODE_SRV_LOST
               && (int)NODE_SRV_STOPPED == (int)RCNODE_SRV_STOPPED,
               "the frame's panel field is the policy's state");
_Static_assert((int)NODE_SRV_ARM_WAIT == (int)RCNODE_SRV_ARM_WAIT
               && (int)NODE_SRV_ARMED == (int)RCNODE_SRV_ARMED,
               "the frame's arm field is the policy's state");
_Static_assert(NODE_SRV_EV_STOP == RCNODE_SEV_STOP
               && NODE_SRV_EV_KA_LOST == RCNODE_SEV_KA_LOST
               && NODE_SRV_EV_BLE_LOST == RCNODE_SEV_BLE_LOST
               && NODE_SRV_EV_IOMCU_LOST == RCNODE_SEV_IOMCU_LOST
               && NODE_SRV_EV_ARM_FAILED == RCNODE_SEV_ARM_FAILED
               && NODE_SRV_EV_ARMED == RCNODE_SEV_ARMED,
               "the frame's events are the policy's");
_Static_assert(((NODE_SRV_EV_STOP | NODE_SRV_EV_KA_LOST | NODE_SRV_EV_BLE_LOST
                 | NODE_SRV_EV_IOMCU_LOST | NODE_SRV_EV_ARM_FAILED
                 | NODE_SRV_EV_ARMED) & RCNODE_SEV_ASK_END) == 0,
               "the card's event is none of the policy's");

bool node_srv_frame_control(const rcnode_ctl_t *c, const uint8_t addr[6],
                            const node_srv_sink_t *sink)
{
    static const uint8_t k_none[6];
    if (c == NULL || sink == NULL) {
        return false;
    }
    switch (c->op) {
    case RCNODE_OP_SRV_KA:
        sink->keepalive((c->ka & RCNODE_KA_STOP) != 0u);
        return true;
    case RCNODE_OP_SRV_STOP:
        sink->stop();
        return true;
    case RCNODE_OP_SRV_ARM:
        sink->arm(c->arm, addr != NULL ? addr : k_none);
        return true;
    case RCNODE_OP_SRV_SAFE:
        sink->safe();
        return true;
    default:
        return false;
    }
}

/**
 * @brief A register as 16 bits, 0 for a board that does not serve it.
 * @param on  The board serves it.
 * @param reg The register.
 * @return It, or 0.
 */
static uint16_t reg_if(bool on, uint16_t reg)
{
    return on ? reg : 0u;
}

void node_srv_frame_fill(const node_srv_view_t *v, uint8_t events,
                         rcnode_srv_t *out)
{
    if (out == NULL) {
        return;
    }
    const rcnode_hdr_t hdr = out->hdr;
    memset(out, 0, sizeof *out);
    out->hdr = hdr;
    if (v == NULL) {
        return;
    }
    out->panel = (uint8_t)v->pol.panel;
    out->arm = (uint8_t)v->pol.arm;
    if (v->pol.arm == NODE_SRV_SAFE && v->ask.open) {
        out->arm = RCNODE_SRV_ARM_ASK;
    }
    uint16_t f = 0u;
    f |= v->beat ? RCNODE_SF_BEAT : 0u;
    f |= v->linked ? RCNODE_SF_IOMCU : 0u;
    f |= v->pol.iomcu_lost ? RCNODE_SF_IOMCU_LOST : 0u;
    f |= v->pw_rail_busy ? RCNODE_SF_RAIL_BUSY : 0u;
    f |= v->pol.ka_stop ? RCNODE_SF_KA_STOP : 0u;
    f |= v->pol.accepted ? RCNODE_SF_ACCEPTED : 0u;
    const bool id = v->linked;
    f |= (id && v->power[LINK_PW_RAIL] != 0u) ? RCNODE_SF_RAIL : 0u;
    out->flags = f;
    out->board = (uint8_t)reg_if(id, v->board);
    out->minor = (uint8_t)reg_if(id, v->identity[LINK_ID_PROTOCOL_MINOR]);
    out->faults = reg_if(id, v->status[LINK_ST_FAULTS]);
    out->tripped = reg_if(id, v->power[LINK_PW_TRIPPED]);
    out->fitted = reg_if(id, v->power[LINK_PW_FITTED]);
    out->port_on = reg_if(id, v->power[LINK_PW_PORT_ON]);
    if (id && v->board == NODE_SRV_IOMCU_BOARD_RSN9) {
        out->rail_mv = v->power[LINK_PW_RAIL_V_MV];
        out->vin_mv = v->power[LINK_PW_VIN_MV];
    } else if (id && v->board == NODE_SRV_IOMCU_BOARD) {
        out->rail_mv = v->supply[LINK_SP_V_MV];
        out->vin_mv = v->supply[LINK_SP_VIN_MV];
    }
    out->events = events;
}
