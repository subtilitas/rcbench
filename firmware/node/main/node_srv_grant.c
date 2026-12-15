/**
 * @file node_srv_grant.c
 * @brief The servo node's run grant (node_srv_grant.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_grant.h"

#include <string.h>

#include "mstime.h"

void nsg_init(nsg_t *g)
{
    memset(g, 0, sizeof *g);
}

bool nsg_end(nsg_t *g, nsg_end_t why)
{
    if (!g->on || why == NSG_END_NONE) {
        return false;
    }
    g->on = false;
    g->last = (uint8_t)why;
    return true;
}

nsg_end_t nsg_step(nsg_t *g, const node_srv_pol_t *p, uint32_t now_ms)
{
    if (!g->on) {
        return NSG_END_NONE;
    }
    nsg_end_t why = NSG_END_NONE;
    if (p->panel == NODE_SRV_STOPPED || p->ka_stop) {
        why = NSG_END_STOP;
    } else if (p->panel != NODE_SRV_LINKED || !p->ble || !p->card) {
        why = NSG_END_LINK;
    } else if (p->iomcu_lost) {
        why = NSG_END_IOMCU;
    } else if (p->arm == NODE_SRV_SAFE) {
        if (!g->safe) {
            g->safe = true;
            g->safe_ms = now_ms;
        } else if (mstime_elapsed(now_ms, g->safe_ms, NSG_SAFE_MS)) {
            why = NSG_END_SAFE;
        }
    } else {
        g->safe = false;
    }
    (void)nsg_end(g, why);
    return why;
}

node_srv_arm_why_t nsg_run(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                           uint16_t roles, const uint8_t addr[6],
                           uint32_t now_ms, bool *carded)
{
    uint8_t who[6] = {0};
    if (addr != NULL) {
        memcpy(who, addr, sizeof who);
    }
    node_srv_pol_arm_asked(p);
    (void)nsg_step(g, p, now_ms);
    if (g->on && (g->roles != roles || memcmp(g->addr, who, sizeof who) != 0)) {
        (void)nsg_end(g, NSG_END_OTHER);
    }
    if (!g->on) {
        nsa_request_run(a, roles, who, now_ms);
        if (carded != NULL) {
            *carded = true;
        }
        return NODE_SRV_ARM_OK;
    }
    if (carded != NULL) {
        *carded = false;
    }
    const node_srv_arm_why_t why = node_srv_pol_arm(p, now_ms, roles);
    if (why != NODE_SRV_ARM_OK) {
        node_srv_pol_arm_failed(p, why);
        (void)nsg_end(g, NSG_END_REFUSED);
    } else {
        ++g->arms;
        g->safe = false;
    }
    return why;
}

nsg_arm_t nsg_arm(nsg_t *g, nsa_t *a, node_srv_pol_t *p, uint16_t roles,
                  const uint8_t addr[6], bool bonded, bool app_mode,
                  uint32_t now_ms, node_srv_arm_why_t *why)
{
    /* An ARM outside a run never uses the run's grant. */
    node_srv_pol_arm_asked(p);
    (void)nsg_end(g, NSG_END_OTHER);
    if (!bonded || !app_mode) {
        nsa_request(a, roles, addr, now_ms);
        if (why != NULL) {
            *why = NODE_SRV_ARM_OK;
        }
        return NSG_ARM_CARD;
    }
    const node_srv_arm_why_t w = node_srv_pol_arm(p, now_ms, roles);
    if (why != NULL) {
        *why = w;
    }
    if (w != NODE_SRV_ARM_OK) {
        node_srv_pol_arm_failed(p, w);
        return NSG_ARM_REFUSED;
    }
    (void)nsa_close(a, NSA_END_APP);
    return NSG_ARM_TAKEN;
}

node_srv_arm_why_t nsg_hold(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                            uint8_t seq, uint32_t now_ms)
{
    const bool run = a->open && a->seq == seq && a->run;
    const uint16_t roles = a->roles;
    uint8_t who[6];
    memcpy(who, a->addr, sizeof who);
    const node_srv_arm_why_t why = node_srv_ask_confirm(a, p, seq, now_ms);
    node_srv_pol_arm_failed(p, why);
    if (run && why == NODE_SRV_ARM_OK) {
        g->on = true;
        g->roles = roles;
        memcpy(g->addr, who, sizeof g->addr);
        g->safe = false;
        g->arms = 0u;
        g->last = NSG_END_NONE;
    }
    return why;
}
