/**
 * @file node_srv_stall.c
 * @brief The servo node's stall stop (node_srv_stall.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_stall.h"

#include <string.h>

#include "link_pages.h"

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

int nstall_take(nstall_t *s, const node_srv_view_t *v)
{
    if (!s->on) {
        return -1;
    }
    if (s->id_gen != v->id_gen) {
        /* A new IDENTITY: the window numbers start again. */
        memset(s->row, 0, sizeof s->row);
        s->seen = false;
        s->id_gen = v->id_gen;
    }
    if (!v->linked || (v->win_a[LINK_SX_FLAGS] & LINK_SX_HAVE) == 0u) {
        return -1;
    }
    const uint16_t win = v->win_a[LINK_SX_WINDOW];
    if (s->seen && win == s->win) {
        return -1;
    }
    s->seen = true;
    s->win = win;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((s->mask & (1u << k)) == 0u) {
            continue;
        }
        const bool cur = (sx(v, k, LINK_SX_E_FLAGS) & LINK_SX_E_CURRENT) != 0u;
        const int32_t mean = (int16_t)sx(v, k, LINK_SX_E_MEAN_MA);
        if (!cur || mean < (int32_t)s->ma) {
            s->row[k] = 0u;
            continue;
        }
        if (s->row[k] < UINT8_MAX) {
            ++s->row[k];
        }
    }
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((s->mask & (1u << k)) != 0u && s->row[k] >= s->wins) {
            s->on = false;
            ++s->stops;
            return (int)k;
        }
    }
    return -1;
}
