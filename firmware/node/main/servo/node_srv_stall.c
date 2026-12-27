/**
 * @file node_srv_stall.c
 * @brief The servo node's stall stop (node_srv_stall.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_stall.h"

#include <string.h>

#include "link_pages_sense_map.h"

void nstall_init(nstall_t *s)
{
    memset(s, 0, sizeof *s);
}

void nstall_end(nstall_t *s)
{
    s->on = false;
}

uint8_t nstall_set(nstall_t *s, const rcnode_ctl_t *c, bool accepted)
{
    if (c->stall_mask == 0u) {
        s->on = false;
        return RCNODE_SOY_OK;
    }
    if (!accepted) {
        return RCNODE_SOY_NO_PANEL;
    }
    const uint32_t stops = s->stops;
    memset(s, 0, sizeof *s);
    s->stops = stops;
    s->on = true;
    s->mask = (uint16_t)(c->stall_mask & RCNODE_SPT_PORTS);
    s->ma = c->stall_ma;
    s->wins = c->stall_wins;
    return RCNODE_SOY_OK;
}

/**
 * @brief Channel @p k's sense window register @p r.
 * @param v The view.  @param k The channel.  @param r LINK_SX_E_*.
 * @return The register.
 */
static uint16_t sx(const node_srv_view_t *v, unsigned k, unsigned r)
{
    const uint16_t *page = k < LINK_SX_PER_PAGE ? v->win_a : v->win_b;
    return page[LINK_SX_E(k % LINK_SX_PER_PAGE, r)];
}

/**
 * @brief Judge the channels of one page when its window number moved.
 * @param s The rule.  @param v The view.  @param pg 0 SENSE_WIN_A, 1 _B.
 */
static void take_page(nstall_t *s, const node_srv_view_t *v, unsigned pg)
{
    const uint16_t *page = pg == 0u ? v->win_a : v->win_b;
    if ((page[LINK_SX_FLAGS] & LINK_SX_HAVE) == 0u) {
        return;
    }
    const uint16_t win = page[LINK_SX_WINDOW];
    if (s->seen[pg] && win == s->win[pg]) {
        return;
    }
    s->seen[pg] = true;
    s->win[pg] = win;
    const unsigned first = pg * LINK_SX_PER_PAGE;
    for (unsigned k = first; k < RCNODE_SRV_CH && k < first + LINK_SX_PER_PAGE; ++k) {
        if ((s->mask & (1u << k)) == 0u) {
            continue;
        }
        const bool cur = (sx(v, k, LINK_SX_E_FLAGS) & LINK_SX_E_CURRENT) != 0u;
        const int32_t mean = (int16_t)sx(v, k, LINK_SX_E_MEAN_MA);
        if (!cur || mean < (int32_t)s->ma) {
            s->row[k] = 0u;
        } else if (s->row[k] < UINT8_MAX) {
            ++s->row[k];
        }
    }
}

int nstall_take(nstall_t *s, const node_srv_view_t *v)
{
    if (!s->on) {
        return -1;
    }
    if (s->id_gen != v->id_gen) {
        /* A new IDENTITY: the window numbers start again. */
        memset(s->row, 0, sizeof s->row);
        s->seen[0] = false;
        s->seen[1] = false;
        s->id_gen = v->id_gen;
    }
    if (!v->linked) {
        return -1;
    }
    /* Each page carries its own window number: S7 to S9 count only a
     * window read anew from SENSE_WIN_B. */
    take_page(s, v, 0u);
    take_page(s, v, 1u);
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((s->mask & (1u << k)) != 0u && s->row[k] >= s->wins) {
            s->on = false;
            ++s->stops;
            return (int)k;
        }
    }
    return -1;
}

bool nstall_stop(node_srv_pol_t *p, nsa_t *ask)
{
    node_srv_pol_stall(p);
    return nsa_close(ask, NSA_END_STOP);
}
