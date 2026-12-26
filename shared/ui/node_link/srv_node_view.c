/**
 * @file
 * @brief The servo node's controller on the panel: where the link stands and
 *        what the screens read (srv_node.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_node_int.h"

#include <string.h>

uint32_t srv_node_errors(const srv_node_t *c)
{
    return c != NULL ? c->errors : 0u;
}

srv_link_t srv_node_link(const srv_node_t *c, uint32_t now_ms)
{
    if (c == NULL) {
        return SRV_LINK_OFF;
    }
    const rnode_link_t l = rnode_link(&c->core);
    /* WAITING too: each try links for a moment before the node says it. */
    if (((srv_link_t)l == SRV_LINK_CONNECTING || (srv_link_t)l == SRV_LINK_WAITING)
        && c->b.err == BLEU_ERR_LOST
        && c->b.err_status == (uint16_t)RCNODE_DISC_TAKEN) {
        return SRV_LINK_TAKEN;
    }
    if (l != RNODE_LINK_INFO) {
        return (srv_link_t)l;
    }
    if (c->info_proto != RCNODE_PROTO || c->info_role != RCNODE_ROLE_SERVO) {
        return SRV_LINK_WRONG;
    }
    if (!c->info_ok) {
        return SRV_LINK_BOARD;
    }
    return srv_node_fresh(c, now_ms) ? SRV_LINK_UP : SRV_LINK_QUIET;
}

void srv_node_view(const srv_node_t *c, uint32_t now_ms, srv_view_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL) {
        return;
    }
    out->link = (uint8_t)srv_node_link(c, now_ms);
    rnode_view(&c->core, c->cfg.addr, c->cfg.name, now_ms, &out->rv);
    out->info_role = c->info_role;
    out->info_proto = c->info_proto;
    out->info_board = c->info_board;
    out->fresh = srv_node_fresh(c, now_ms);
    if (out->fresh) {
        out->f = c->frame;
    }
    out->live = c->live;
    out->alive = c->alive;
    out->stopped = c->stopped;
    out->stops = c->stop_seq;
    out->ka_flowing = c->linked && c->ka_any
                      && (uint32_t)(now_ms - c->t_ka) < 3u * SRV_KA_MS;
    out->arm_refused = (uint16_t)c->arm_refused;
    out->arm_why = (uint8_t)c->arm_why;
    out->events = c->linked ? c->events : 0u;
    out->fw_known = c->fw_known && c->linked;
    memcpy(out->fw, c->fw, sizeof(out->fw));
    out->win_st = (uint8_t)c->win_st;
    out->win_steps = c->win_sent == 2u ? 2u : 1u;
    out->win_fresh = srv_win_fresh(&c->wm, now_ms);
    out->win_age_ms = srv_win_age(&c->wm, now_ms);
    out->w = c->wm;
    out->pw_st = (uint8_t)c->pw_st;
    out->pw_fresh = srv_node_up(c) && c->have_pw
                    && (uint32_t)(now_ms - c->pw_ms) < SRV_STALE_MS;
    if (out->pw_fresh) {
        out->pw = c->pw;
    }
    out->lim_fresh = srv_node_up(c) && c->have_lim
                     && (uint32_t)(now_ms - c->lim_ms) < SRV_LIM_STALE_MS;
    if (out->lim_fresh) {
        out->lim = c->lim;
    }
    out->trips = c->trips;
    out->node_offs = c->node_offs;
    out->node_errs = c->node_errs;
    out->safe_asks = c->safe_asks;
    out->cmd_gaps = c->cmd_gaps;
    srv_node_view_off(c, out);
    out->src_late = srv_node_src_late(c);
    out->bond_held = srv_node_bond_held(c);
}
