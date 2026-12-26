/**
 * @file node_srv_ask.c
 * @brief The servo node's ARM request and its 2s hold on the node's
 *        screen (node_srv_ask.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_ask.h"

#include <string.h>

#include "mstime.h"

void nsa_init(nsa_t *a)
{
    memset(a, 0, sizeof *a);
}

/**
 * @brief Open a card, or renew an open one of the same kind, roles and
 *        central.
 * @param a      The card.
 * @param accept An ACCEPT card.
 * @param run    A RUN card (RCNODE_OP_SRV_RUN): its hold grants the run.
 * @param roles  The ARM value; 0 for ACCEPT.
 * @param addr   The central's address; NULL gives zeros.
 * @param now_ms The clock.
 */
static void request(nsa_t *a, bool accept, bool run, uint16_t roles,
                    const uint8_t addr[6], uint32_t now_ms)
{
    uint8_t who[6] = {0};
    if (addr != NULL) {
        memcpy(who, addr, sizeof who);
    }
    /* A request of the other kind, for other roles or from another
     * central is a new card: a hold begun on the old one never confirms
     * it. */
    const bool same = a->open && a->accept == accept && a->run == run
                      && a->roles == roles
                      && memcmp(a->addr, who, sizeof who) == 0;
    if (!same) {
        a->open = true;
        a->seq = (uint8_t)(a->seq + 1u);
        a->last = NSA_END_NONE;
    }
    a->accept = accept;
    a->run = run;
    a->roles = roles;
    memcpy(a->addr, who, sizeof a->addr);
    a->t_open = now_ms;
}

void nsa_request(nsa_t *a, uint16_t roles, const uint8_t addr[6],
                 uint32_t now_ms)
{
    request(a, false, false, roles, addr, now_ms);
}

void nsa_request_run(nsa_t *a, uint16_t roles, const uint8_t addr[6],
                     uint32_t now_ms)
{
    request(a, false, true, roles, addr, now_ms);
}

void nsa_request_accept(nsa_t *a, const uint8_t addr[6], uint32_t now_ms)
{
    request(a, true, false, 0u, addr, now_ms);
}

bool nsa_close(nsa_t *a, nsa_end_t why)
{
    if (!a->open) {
        return false;
    }
    a->open = false;
    a->last = (uint8_t)why;
    return true;
}

nsa_end_t nsa_step(nsa_t *a, const node_srv_pol_t *p, uint32_t now_ms)
{
    if (!a->open) {
        return NSA_END_NONE;
    }
    nsa_end_t why = NSA_END_NONE;
    /* A STOP latched before the card is what the card's ARM ends; a STOP
     * taken while it shows closes it through nsa_close(). */
    if (p->ka_stop) {
        why = NSA_END_STOP;
    } else if (!p->ble || !p->ka_seen
               || mstime_elapsed(now_ms, p->ka_ms, NODE_SRV_KA_MS)) {
        why = NSA_END_LINK;
    } else if (mstime_elapsed(now_ms, a->t_open, NSA_OPEN_MS)) {
        why = NSA_END_TIMEOUT;
    }
    if (why != NSA_END_NONE) {
        (void)nsa_close(a, why);
    }
    return why;
}

node_srv_arm_why_t node_srv_ask_confirm(nsa_t *a, node_srv_pol_t *p,
                                        uint8_t seq, uint32_t now_ms)
{
    if (!a->open || a->seq != seq) {
        return NODE_SRV_ARM_NO_PANEL;
    }
    /* The step's checks once more at the hold's end: the screen's task
     * saw the card, the link may have ended since. */
    if (nsa_step(a, p, now_ms) != NSA_END_NONE) {
        return p->ka_stop ? NODE_SRV_ARM_STOP : NODE_SRV_ARM_NO_PANEL;
    }
    (void)nsa_close(a, NSA_END_HELD);
    return a->accept ? node_srv_pol_accept_card(p, now_ms)
                     : node_srv_pol_arm(p, now_ms, a->roles);
}

unsigned nsa_left_s(const nsa_t *a, uint32_t now_ms)
{
    if (!a->open) {
        return 0u;
    }
    const uint32_t gone = now_ms - a->t_open;
    if (gone >= NSA_OPEN_MS) {
        return 0u;
    }
    return (unsigned)((NSA_OPEN_MS - gone + 999u) / 1000u);
}
