/**
 * @file
 * @brief The servo node's run grant (node_srv_grant.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_grant.h"

#include <string.h>

#include "link_pages_power.h"
#include "mstime.h"

void nsg_init(nsg_t *g)
{
    memset(g, 0, sizeof *g);
}

bool nsg_end(nsg_t *g, nsg_end_t why)
{
    g->acc_wait = g->acc_wait && why != NSG_END_STOP;
    if (!g->on || why == NSG_END_NONE) {
        return false;
    }
    g->on = false;
    g->shut = g->shut || (g->by_panel && why != NSG_END_RUN);
    g->off = g->off || g->by_panel;
    g->by_panel = false;
    g->last = (uint8_t)why;
    return true;
}

bool nsg_stop(nsg_t *g)
{
    g->shut = g->shut || g->worked;
    g->row = false;
    return nsg_end(g, NSG_END_STOP);
}

bool nsg_number(nsg_t *g, uint16_t run)
{
    const uint16_t ahead = (uint16_t)(run - g->used);
    const bool fresh = run != 0u && ahead != 0u
                       && (!g->numbered || ahead < 0x8000u);
    if (fresh) {
        g->used = run;
        g->numbered = true;
    }
    return fresh;
}

bool nsg_run_end(nsg_t *g, bool next, uint32_t now_ms)
{
    const bool panel = g->on && g->by_panel;
    g->row = next && panel;
    if (g->row) {
        g->row_port = g->go.port;
        g->row_ms = now_ms;
    }
    return nsg_end(g, NSG_END_RUN);
}

/** @brief What belongs to one link, and the row between two grants.
 *  @param g The grant.  @param p The policy.  @param now_ms The clock, ms. */
static void follow(nsg_t *g, const node_srv_pol_t *p, uint32_t now_ms)
{
    /* A latch between two runs, a stall's or PANEL LOST: as nsg_stop(). */
    g->shut = g->shut || (g->worked && p->panel != NODE_SRV_LINKED);
    if (!p->ble) {
        g->worked = false;
        g->shut = false;
        g->numbered = false;    /* the next link starts where it likes, not at the last */
    }
    g->row = g->row && p->panel == NODE_SRV_LINKED && p->card
             && !p->iomcu_lost && !mstime_elapsed(now_ms, g->row_ms, NSG_ROW_MS);
}

/** @brief The presses older than NSG_OFF_MS go.  @param g The grant.
 *  @param now_ms The clock, ms. */
static void off_age(nsg_t *g, uint32_t now_ms)
{
    for (unsigned i = 0u; g->off_new != 0u && i <= RCNODE_SRV_CH; ++i) {
        const uint16_t bit = i < RCNODE_SRV_CH ? (uint16_t)(1u << i)
                                               : (uint16_t)RCNODE_SPT_RAIL;
        if ((g->off_new & bit) != 0u
            && mstime_elapsed(now_ms, g->off_ms[i], NSG_OFF_MS)) {
            g->off_new &= (uint16_t)~bit;
        }
    }
}

void nsg_off_here(nsg_t *g, node_srv_pol_t *p, uint16_t what, uint16_t thr,
                  uint32_t at_ms)
{
    if ((what & RCNODE_SPT_RAIL) != 0u) {
        what = (uint16_t)(RCNODE_SPT_RAIL | RCNODE_SPT_PORTS);
        thr = what;
    }
    g->off_new |= what;
    for (unsigned i = 0u; i < RCNODE_SRV_CH; ++i) {
        if ((what & (1u << i)) != 0u) {
            g->off_ms[i] = at_ms;
        }
    }
    if ((what & RCNODE_SPT_RAIL) != 0u) {
        g->off_ms[RCNODE_SRV_CH] = at_ms;
    }
    if (g->on) {
        g->off_run |= what;
    }
    if ((what & thr) != 0u) {
        node_srv_pol_thr_shut(p, true);
    }
}

bool nsg_off_keeps(const nsg_t *g, uint16_t what)
{
    return ((g->off_new | (g->on ? g->off_run : 0u)) & what) != 0u;
}

nsg_end_t nsg_step(nsg_t *g, const node_srv_pol_t *p, uint32_t now_ms)
{
    off_age(g, now_ms);
    if (!g->on) {
        follow(g, p, now_ms);
    }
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
    } else if (g->by_panel) {
        why = mstime_elapsed(now_ms, g->word_ms, NSG_WORD_MS) ? NSG_END_WORD
                                                               : NSG_END_NONE;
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
    follow(g, p, now_ms);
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
    if (g->on && (g->by_panel || g->roles != roles || memcmp(g->addr, who, sizeof who) != 0)) {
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

/** @brief The run granted to a central.  @param g The grant.
 *  @param roles The ARM value.  @param who The central. */
static void grant(nsg_t *g, uint16_t roles, const uint8_t who[6])
{
    g->on = true;
    g->off_run = 0u;
    g->shut = false;
    g->row = false;
    g->roles = roles;
    memcpy(g->addr, who, sizeof g->addr);
    g->by_panel = false;
    g->safe = false;
    g->arms = 0u;
    g->began = false;
    g->last = NSG_END_NONE;
}

bool nsg_bond(nsg_t *g, node_srv_pol_t *p, bool bonded, bool app_mode)
{
    g->acc_free = g->acc_free && p->card;
    g->row = g->row && bonded && app_mode;
    if (bonded && app_mode) {
        return false;
    }
    const bool gone = g->acc_free;
    g->acc_free = false;
    g->acc_wait = false;
    if (gone) {
        node_srv_pol_card_lost(p);
        p->accepted = false;
        node_srv_pol_off(p);
    }
    return (g->by_panel && nsg_end(g, NSG_END_APP)) || gone;
}

nsg_acc_t nsg_accept(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                     const uint8_t addr[6], bool free_ok, uint32_t now_ms)
{
    (void)nsg_end(g, NSG_END_OTHER);
    g->acc_wait = false;
    g->row = false;
    if (!free_ok || p->stop_here) {     /* a STOP here: a person has to answer */
        nsa_request_accept(a, addr, now_ms);
        return NSG_ACC_CARD;
    }
    g->acc_wait = true;
    g->acc_ms = now_ms;
    return nsg_accept_step(g, a, p, now_ms);
}

nsg_acc_t nsg_accept_step(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                          uint32_t now_ms)
{
    if (!g->acc_wait) {
        return NSG_ACC_NONE;
    }
    if (p->stop_here) {                 /* pressed while the ACCEPT waited */
        g->acc_wait = false;
        return NSG_ACC_REFUSED;
    }
    const node_srv_arm_why_t why = node_srv_pol_accept_card(p, now_ms);
    if (why == NODE_SRV_ARM_OK) {
        g->acc_wait = false;
        g->acc_free = true;
        (void)nsa_close(a, NSA_END_APP);
        return NSG_ACC_TAKEN;
    }
    if ((why != NODE_SRV_ARM_NO_IOMCU && why != NODE_SRV_ARM_OFF_OWED)
        || mstime_elapsed(now_ms, g->acc_ms, NSG_ACCEPT_MS)) {
        g->acc_wait = false;
        return NSG_ACC_REFUSED;
    }
    return NSG_ACC_WAITS;
}

/** @brief Whether two GRANTs name the same.  @param a One.  @param b The
 *         other.  @return true when two GRANTs name the same. */
static bool same_go(const nsg_go_t *a, const nsg_go_t *b)
{
    return a->run == b->run && a->roles == b->roles && a->port == b->port
           && memcmp(a->mv, b->mv, sizeof a->mv) == 0;
}

nsg_gone_t nsg_go(nsg_t *g, const node_srv_pol_t *p, const nsg_go_t *go,
                  const uint8_t addr[6], bool free_ok, bool mv_ok,
                  uint32_t now_ms)
{
    (void)nsg_step(g, p, now_ms);
    const bool ours = g->on && g->by_panel
                      && memcmp(g->addr, addr, sizeof g->addr) == 0;
    if (ours && free_ok && same_go(&g->go, go)) {
        g->word_ms = now_ms;
        return NSG_GO_KEPT;
    }
    const bool fresh = nsg_number(g, go->run);
    /* A new run's grant takes the place of the one before it, at SAFE only;
     * one that differs from the standing run's ends it. */
    (void)nsg_end(g, NSG_END_OTHER);
    if (!fresh || !free_ok || !mv_ok || p->arm != NODE_SRV_SAFE
        || p->panel != NODE_SRV_LINKED || p->ka_stop || !p->ble || !p->card
        || p->iomcu_lost || p->off_owed
        || (g->off_new & (uint16_t)(1u << (go->port - 1u))) != 0u) {
        g->last = (uint8_t)NSG_END_REFUSED;
        g->shut = true;
        return NSG_GO_REFUSED;
    }
    const bool row = g->row;
    grant(g, go->roles, addr);
    g->began = row;             /* the page of the port before stays */
    g->on_ms = now_ms;
    g->by_panel = true;
    g->worked = true;
    g->off = false;
    g->go = *go;
    g->word_ms = now_ms;
    return NSG_GO_TAKEN;
}

/** @brief The highest set point a grant names.  @param g The grant.
 *  @return It, mV. */
static uint16_t top_mv(const nsg_t *g)
{
    uint16_t top = 0u;
    for (unsigned i = 0u; i < RCNODE_GRANT_MVS; ++i) {
        top = g->go.mv[i] > top ? g->go.mv[i] : top;
    }
    return top;
}

bool nsg_on_ok(const nsg_t *g, uint16_t what, uint16_t set_mv)
{
    if (!g->on || !g->by_panel) {
        return !g->shut;
    }
    const uint16_t mine = (uint16_t)(RCNODE_SPT_RAIL | (1u << (g->go.port - 1u)));
    return (what & (uint16_t)~mine) == 0u && set_mv != 0u && set_mv <= top_mv(g);
}

bool nsg_mv_ok(const nsg_t *g, uint16_t mv)
{
    if (g->on && (g->off_run & RCNODE_SPT_RAIL) != 0u) {
        return false;           /* the run's; the rail's OFF was pressed */
    }
    if (!g->on || !g->by_panel) {
        return !g->shut;        /* go is an ended grant's */
    }
    bool ok = false;
    for (unsigned i = 0u; i < RCNODE_GRANT_MVS; ++i) {
        ok = ok || (mv != 0u && g->go.mv[i] == mv);
    }
    return ok;
}

void nsg_began(nsg_t *g)
{
    g->began = true;            /* the next grant() clears it */
}

uint8_t nsg_shown(const nsg_t *g, uint32_t now_ms, bool *next)
{
    const bool runs = g->on && g->by_panel;
    const bool shows = g->began || g->arms != 0u
                       || mstime_elapsed(now_ms, g->on_ms, NSG_SHOW_MS);
    *next = !runs && g->row;
    return runs ? (shows ? g->go.port : 0u) : g->row ? g->row_port : 0u;
}

bool nsg_thr_ok(const nsg_t *g)
{
    return g->on || !g->shut;
}

node_srv_arm_why_t nsg_run_go(nsg_t *g, node_srv_pol_t *p, uint16_t run,
                              const uint8_t addr[6], uint16_t ports_on,
                              uint16_t set_mv, uint32_t now_ms)
{
    node_srv_pol_arm_asked(p);
    (void)nsg_step(g, p, now_ms);
    const bool mine = g->on && g->by_panel && g->go.run == run
                      && memcmp(g->addr, addr, sizeof g->addr) == 0
                      && nsg_on_ok(g, (uint16_t)(ports_on & LINK_PW_PORT_ALL),
                                   set_mv);
    const node_srv_arm_why_t why = mine ? node_srv_pol_arm(p, now_ms, g->roles)
                                        : NODE_SRV_ARM_NO_GRANT;
    if (why != NODE_SRV_ARM_OK) {
        node_srv_pol_arm_failed(p, why);
        (void)nsg_end(g, NSG_END_REFUSED);
    } else {
        ++g->arms;
    }
    return why;
}

bool nsg_take_off(nsg_t *g, const node_srv_pol_t *p)
{
    const bool off = g->off
                     && (p->arm != NODE_SRV_SAFE
                         || g->last == (uint8_t)NSG_END_WORD
                         || g->last == (uint8_t)NSG_END_APP
                         || g->last == (uint8_t)NSG_END_REFUSED);
    g->off = false;
    return off;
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
    const bool held = p->card && !g->acc_free;
    const node_srv_arm_why_t w = node_srv_pol_arm(p, now_ms, roles);
    if (why != NULL) {
        *why = w;
    }
    if (w != NODE_SRV_ARM_OK) {
        node_srv_pol_arm_failed(p, w);
        return NSG_ARM_REFUSED;
    }
    (void)nsa_close(a, NSA_END_APP);
    off_age(g, now_ms);
    if (g->off_new == 0u) {
        node_srv_pol_thr_shut(p, false);
    }
    g->shut = false;
    g->acc_free = !held;        /* no hold on the node on this link yet */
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
    if (why == NODE_SRV_ARM_OK) {
        g->acc_free = false;
        g->shut = false;
        node_srv_pol_thr_shut(p, false);
    }
    if (run && why == NODE_SRV_ARM_OK) {
        grant(g, roles, who);
    }
    return why;
}
