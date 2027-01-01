/**
 * @file
 * @brief The servo node's side of protocols/rcnode (node_srv_frame.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_frame.h"

#include <string.h>

#include "link_pages_identity.h"
#include "link_pages_power.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "node_srv_poll.h"

_Static_assert((int)NODE_SRV_LINKED == (int)RCNODE_SRV_LINKED
               && (int)NODE_SRV_PANEL_LOST == (int)RCNODE_SRV_LOST
               && (int)NODE_SRV_STOPPED == (int)RCNODE_SRV_STOPPED,
               "the frame's panel field is the policy's state");
_Static_assert((int)NODE_SRV_ARM_WAIT == (int)RCNODE_SRV_ARM_WAIT
               && (int)NODE_SRV_ARMED == (int)RCNODE_SRV_ARMED,
               "the frame's arm field is the policy's state");
_Static_assert((int)NODE_SRV_ARM_OK == (int)RCNODE_ARMWHY_NONE
               && (int)NODE_SRV_ARM_NO_PANEL == (int)RCNODE_ARMWHY_NO_PANEL
               && (int)NODE_SRV_ARM_STOP == (int)RCNODE_ARMWHY_STOP
               && (int)NODE_SRV_ARM_NO_IOMCU == (int)RCNODE_ARMWHY_NO_IOMCU
               && (int)NODE_SRV_ARM_ROLES == (int)RCNODE_ARMWHY_ROLES
               && (int)NODE_SRV_ARM_OFF_OWED == (int)RCNODE_ARMWHY_OFF_OWED
               && (int)NODE_SRV_ARM_BUSY == (int)RCNODE_ARMWHY_BUSY
               && (int)NODE_SRV_ARM_WAIT_OUT == (int)RCNODE_ARMWHY_WAIT
               && (int)NODE_SRV_ARM_NACK == (int)RCNODE_ARMWHY_NACK
               && (int)NODE_SRV_ARM_NO_GRANT == (int)RCNODE_ARMWHY_GRANT
               && (int)NODE_SRV_ARM_NO_GRANT == (int)RCNODE_ARMWHY_MAX,
               "the frame's arm_why is the policy's");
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
_Static_assert(NODE_SRV_EV_STALL == RCNODE_SEV_STALL
               && (NODE_SRV_EV_STALL & RCNODE_SEV_ASK_END) == 0,
               "the stall stop's event is the frame's");

_Static_assert(NODE_SRV_PW_RAIL == RCNODE_SPT_RAIL
               && LINK_PW_PORT_ALL == RCNODE_SPT_PORTS,
               "SRV_POWER's targets are the screen's");
_Static_assert((int)NODE_SRV_PWR_TAKEN == (int)RCNODE_SPW_TAKEN
               && (int)NODE_SRV_PWR_REFUSED == (int)RCNODE_SPW_REFUSED
               && (int)NODE_SRV_PWR_NACK == (int)RCNODE_SPW_NACK
               && (int)NODE_SRV_PWR_NO_ANSWER == (int)RCNODE_SPW_NO_ANSWER
               && (int)NODE_SRV_PWR_TIMEOUT == (int)RCNODE_SPW_TIMEOUT
               && (int)NODE_SRV_PWR_SUPPLY_OFF == (int)RCNODE_SPW_SUPPLY_OFF
               && (int)NODE_SRV_PWR_PORTS_OFF == (int)RCNODE_SPW_PORTS_OFF
               && (int)NODE_SRV_PWR_ALL_OFF == (int)RCNODE_SPW_ALL_OFF,
               "the rail packet's result is the switch's");
_Static_assert((int)NODE_SRV_PW_OK == (int)RCNODE_SPY_OK
               && (int)NODE_SRV_PW_NO_PANEL == (int)RCNODE_SPY_NO_PANEL
               && (int)NODE_SRV_PW_STOP == (int)RCNODE_SPY_STOP
               && (int)NODE_SRV_PW_NO_IOMCU == (int)RCNODE_SPY_NO_IOMCU
               && (int)NODE_SRV_PW_OFF_OWED == (int)RCNODE_SPY_OFF_OWED
               && (int)NODE_SRV_PW_NO_SUPPLY == (int)RCNODE_SPY_NO_SUPPLY
               && (int)NODE_SRV_PW_SUPPLY_UNSET == (int)RCNODE_SPY_SUPPLY_UNSET
               && (int)NODE_SRV_PW_ON_BUSY == (int)RCNODE_SPY_ON_BUSY
               && (int)NODE_SRV_PW_GRANT == (int)RCNODE_SPY_GRANT,
               "the rail packet's why is the policy's");
_Static_assert(LINK_PW_STATE_FAULT == RCNODE_SPS_MAX,
               "the rail packet's last state is board 4's FAULT");

/** @brief The KEEPALIVE gap's window, ms. */
#define KA_GAP_WIN_MS 1000u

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
    case RCNODE_OP_SRV_PWREP:
        if (sink->pwrep == NULL) {
            return false;
        }
        sink->pwrep();
        return true;
    case RCNODE_OP_SRV_POWER:
        if (sink->power == NULL) {
            return false;
        }
        sink->power(c->pw_on != 0u, c->pw_what);
        return true;
    case RCNODE_OP_SRV_KAT:
        if (sink->chan == NULL) {
            return false;
        }
        /* The clock first: the KEEPALIVE's packet echoes it. */
        sink->chan(c);
        sink->keepalive((c->ka & RCNODE_KA_STOP) != 0u);
        return true;
    case RCNODE_OP_SRV_ACCEPT:
        if (sink->accept == NULL) {
            return false;
        }
        sink->accept(addr != NULL ? addr : k_none);
        return true;
    case RCNODE_OP_SRV_THR:
        if (sink->thr == NULL) {
            return false;
        }
        sink->thr(c);
        return true;
    case RCNODE_OP_SRV_SUB:
        if (sink->sub == NULL) {
            return false;
        }
        sink->sub(c);
        return true;
    case RCNODE_OP_SRV_STALL:
        if (sink->stall == NULL) {
            return false;
        }
        sink->stall(c);
        return true;
    case RCNODE_OP_SRV_WHO:
        if (sink->who == NULL) {
            return false;
        }
        sink->who(c->name);
        return true;
    case RCNODE_OP_SRV_RUN:
    case RCNODE_OP_SRV_GRANT:
        if (sink->run == NULL) {
            return false;
        }
        sink->run(c, addr != NULL ? addr : k_none);
        return true;
    case RCNODE_OP_SRV_WINREP:
    case RCNODE_OP_SRV_SETMV:
    case RCNODE_OP_SRV_SOURCE:
    case RCNODE_OP_SRV_PEAKS:
    case RCNODE_OP_SRV_CMD:
    case RCNODE_OP_SRV_TRIP:
        if (sink->chan == NULL) {
            return false;
        }
        sink->chan(c);
        return true;
    default:
        return false;
    }
}

bool node_srv_frame_wants_addr(uint8_t op)
{
    return op == RCNODE_OP_SRV_ARM || op == RCNODE_OP_SRV_ACCEPT
           || op == RCNODE_OP_SRV_RUN || op == RCNODE_OP_SRV_GRANT;
}

bool node_srv_frame_wants_bond(uint8_t op)
{
    return node_srv_frame_wants_addr(op);
}

bool node_srv_frame_tunnel(const rcnode_tun_t *t, const node_srv_sink_t *sink)
{
    if (t == NULL || sink == NULL || sink->tun == NULL) {
        return false;
    }
    if (sink->chan != NULL) {
        rcnode_ctl_t c;
        memset(&c, 0, sizeof c);
        c.op = RCNODE_OP_SRV_KAT;
        c.ka = t->ka;
        c.ka_ms = t->ka_ms;
        sink->chan(&c);
    }
    sink->keepalive((t->ka & RCNODE_KA_STOP) != 0u);
    sink->tun(t);
    return true;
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
    out->unread = node_srv_unread(v);
    if (v == NULL) {
        return;
    }
    out->panel = (uint8_t)v->pol.panel;
    out->arm = (uint8_t)v->pol.arm;
    if (v->pol.arm == NODE_SRV_SAFE && v->ask.open && !v->ask.accept) {
        out->arm = RCNODE_SRV_ARM_ASK;
    }
    uint16_t f = 0u;
    f |= v->beat ? RCNODE_SF_BEAT : 0u;
    f |= v->linked ? RCNODE_SF_IOMCU : 0u;
    f |= v->pol.iomcu_lost ? RCNODE_SF_IOMCU_LOST : 0u;
    f |= v->pw_rail_busy ? RCNODE_SF_RAIL_BUSY : 0u;
    f |= v->pol.ka_stop ? RCNODE_SF_KA_STOP : 0u;
    f |= v->ask.open && v->ask.accept ? RCNODE_SF_ACCEPT_ASK : 0u;
    f |= v->pol.accepted ? RCNODE_SF_ACCEPTED : 0u;
    f |= v->pol.thr_aged ? RCNODE_SF_THR_AGED : 0u;
    const bool id = v->linked;
    f |= (id && v->power[LINK_PW_RAIL] != 0u) ? RCNODE_SF_RAIL : 0u;
    const node_srv_hb_t hb = node_srv_hb_seen(v);
    f |= hb != NODE_SRV_HB_UNKNOWN ? RCNODE_SF_HB_KNOWN : 0u;
    f |= hb == NODE_SRV_HB_SEEN ? RCNODE_SF_HB_SEEN : 0u;
    f |= (uint16_t)((v->offs_here << RCNODE_SF_OFFS_SHIFT) & RCNODE_SF_OFFS_MASK);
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
        out->sup_off = node_srv_sup_off(v);
    }
    out->events = events;
    out->arm_why = v->pol.arm_why;
}

void node_srv_frame_bond(rcnode_srv_t *f, bool bonded, bool app_mode,
                         bool run_free)
{
    if (f == NULL) {
        return;
    }
    uint16_t g = (uint16_t)(f->flags & ~(RCNODE_SF_BONDED | RCNODE_SF_APP_MODE
                                         | RCNODE_SF_RUN_FREE));
    g |= bonded ? RCNODE_SF_BONDED : 0u;
    g |= app_mode ? RCNODE_SF_APP_MODE : 0u;
    g |= bonded && app_mode && run_free ? RCNODE_SF_RUN_FREE : 0u;
    f->flags = g;
}

void node_srv_ka_gap_take(node_srv_ka_gap_t *g, uint32_t ms)
{
    if (g == NULL) {
        return;
    }
    if (g->have) {
        const uint32_t gap = ms - g->last_ms;
        if (gap > g->max_ms) {
            g->max_ms = gap;
        }
    }
    g->last_ms = ms;
    g->have = true;
}

void node_srv_ka_gap_step(node_srv_ka_gap_t *g, uint32_t now)
{
    if (g == NULL) {
        return;
    }
    if (!g->started) {
        g->win_ms = now;
        g->started = true;
        return;
    }
    if (now - g->win_ms < KA_GAP_WIN_MS) {
        return;
    }
    g->shown = (uint16_t)(g->max_ms > UINT16_MAX ? UINT16_MAX : g->max_ms);
    g->max_ms = 0u;
    g->win_ms = now;
}

void node_srv_ka_gap_reset(node_srv_ka_gap_t *g)
{
    if (g == NULL) {
        return;
    }
    g->have = false;
    g->max_ms = 0u;
    g->shown = 0u;
}

void node_srv_frame_fill_pw(const node_srv_view_t *v, uint16_t ka_gap,
                            rcnode_srv_pw_t *out)
{
    if (out == NULL) {
        return;
    }
    const rcnode_hdr_t hdr = out->hdr;
    memset(out, 0, sizeof *out);
    out->hdr = hdr;
    out->state = RCNODE_SPS_NONE;
    if (v == NULL) {
        return;
    }
    out->ka_gap_ms = ka_gap;
    /* The view's fields read 0 before the first end. */
    out->seq_end = v->pw_seq;
    out->result = v->pw_result;
    out->why = v->pw_why;
    out->nack = v->pw_result == NODE_SRV_PWR_NACK ? v->pw_nack : 0u;
    out->what = v->pw_what;
    if (!v->linked) {
        return;
    }
    out->want = v->power[LINK_PW_PORT_WANT];
    out->bec = v->power[LINK_PW_BEC];
    if (v->board == NODE_SRV_IOMCU_BOARD_RSN9
        && v->identity[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_RSN9_RAIL) {
        /* Registers 6 to 12 exist from 4.44 on; before, they are never
         * read and stay unread here: set_mv 0, state RCNODE_SPS_NONE. */
        out->set_mv = v->power[LINK_PW_RAIL_MV];
        out->state = v->power[LINK_PW_STATE] <= RCNODE_SPS_MAX
                     ? (uint8_t)v->power[LINK_PW_STATE] : RCNODE_SPS_NONE;
        out->reason = (uint8_t)v->power[LINK_PW_REASON];
        out->check = v->power[LINK_PW_CHECK];
    } else if (v->board == NODE_SRV_IOMCU_BOARD) {
        out->set_mv = v->supply[LINK_SP_SET_MV];
    }
}

node_srv_pw_why_t node_srv_ble_on_why(node_srv_pw_why_t why, bool card)
{
    return (why == NODE_SRV_PW_OK && !card) ? NODE_SRV_PW_NO_PANEL : why;
}
