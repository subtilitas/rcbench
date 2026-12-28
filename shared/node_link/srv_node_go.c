/**
 * @file
 * @brief The servo node's controller on the panel: what a completed 2s hold
 *        here gives the node, a run's grant and a hold for an ON
 *        (srv_node.h).  Each marks a write owed; srv_node.c's step sends it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_node.h"
#include "srv_node_int.h"

#include <string.h>

#include "link_pages_control.h"

void srv_node_run_scope(srv_node_t *c, bool on)
{
    if (c == NULL || c->run_scope == on) {
        return;
    }
    c->run_scope = on;
    /* A run's end is a bonded link's write (RCNODE_BOND_PANEL). */
    if (!on && c->linked && c->bonded) {
        c->run_end_due = true;
        c->run_next = false;
    }
}

void srv_node_run_go(srv_node_t *c, const srv_go_t *go)
{
    if (c == NULL || go == NULL) {
        return;
    }
    if (go->run == c->go.run) {
        c->go.word = go->word;
        return;
    }
    /* A run's end is a bonded link's write; it goes before the next one's
     * grant, also where the row's scope stands on. */
    if (c->go.run != 0u && c->linked && c->bonded) {
        c->run_next = c->run_scope && !c->run_end_due;
        c->run_end_due = true;
    }
    c->on_go_due = false;         /* a run's own grant does it too */
    c->go = *go;
    c->go_wait = false;
    c->go_out = false;
    c->go_dead = !c->linked || !c->bonded || c->stopped || c->stop_due;
    c->go_due = go->run != 0u && !c->go_dead;
}

void srv_node_held(srv_node_t *c, uint16_t run, uint8_t port, uint16_t what,
                   uint32_t now_ms)
{
    const uint16_t need = RCNODE_SF_RUN_FREE | RCNODE_SF_ACCEPTED;
    if (c == NULL || run == 0u || !c->go_worked || c->run_scope || c->go.run != 0u
        || !srv_node_fresh(c, now_ms) || (c->frame.flags & need) != need
        || c->frame.arm != RCNODE_SRV_SAFE || !c->have_pw
        || c->pw.set_mv == 0u) {
        return;
    }
    /* Two holds before the first went: one number for both. */
    c->on_go_for = (uint16_t)((c->on_go_due ? c->on_go_for : 0u) | what);
    memset(&c->on_go, 0, sizeof(c->on_go));
    c->on_go.run = run;
    c->on_go.port = port;
    c->on_go.roles = LINK_ARM_SURFACE;
    c->on_go.mv[0] = c->pw.set_mv;
    c->on_go_due = true;
}

/** @brief What a hold's number can go before, and is still to go.
 *  @param c The controller.  @return RCNODE_SPT_RAIL, ports, SRV_HELD_MV. */
static uint16_t to_go(const srv_node_t *c)
{
    return (uint16_t)((c->rail_on_due ? RCNODE_SPT_RAIL : 0u) | c->port_on_due
                      | (c->mv_due ? SRV_HELD_MV : 0u));
}

void srv_node_held_follow(srv_node_t *c)
{
    c->on_go_for &= to_go(c);
    c->on_go_due = c->on_go_due && c->on_go_for != 0u;
}

bool srv_node_run_ended(srv_node_t *c, uint32_t now_ms)
{
    const uint16_t st = c->b.wr_status;
    const bool out = c->run_end_out;
    c->run_end_out = false;
    if (!out || c->b.wr == BLEU_WR_OK || srv_node_refused(st)) {
        return out;             /* the node has it, or takes none */
    }
    c->run_end_due = true;
    c->run_end_wait = st != BLEU_STATUS_TIMEOUT;
    c->run_end_ms = now_ms;
    return true;
}
