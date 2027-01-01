/**
 * @file
 * @brief The band's supply chip: its facts from the links.
 *
 * SPDX-License-Identifier: MIT
 */
#include "band_supply_src.h"
#include "band_supply_src_test.h"

#include <math.h>
#include <string.h>

#include "link_pages_supply.h"
#include "rcnode.h"

void band_supply_from_page(const supply_link_t *l, uint32_t offs,
                           uint32_t now_ms, band_supply_in_t *in)
{
    if (in == NULL) {
        return;
    }
    memset(in, 0, sizeof(*in));
    if (l == NULL) {
        return;
    }
    const uint16_t f = l->regs[LINK_SP_FLAGS];
    const bool online = (f & LINK_SP_ONLINE) != 0u;
    const bool on     = (f & LINK_SP_ON) != 0u;
    const bool live   = on || (f & LINK_SP_LIVE) != 0u;

    /* The registers outlast a lost link: a page that had a module wired
     * stays a supply until a read shows it without one. */
    in->fitted = l->want.en || live || l->regs[LINK_SP_ENABLE] != 0u;
    in->due    = l->read_any;
    in->fresh  = l->read_any
                 && (uint32_t)(now_ms - l->read_ms) < SUPPLY_LINK_STALE_MS
                 && (online || !live);
    in->on     = live;
    in->port   = (f & LINK_SP_PORT) != 0u;
    in->mv     = l->regs[LINK_SP_V_MV];
    /* An ON not yet read back has no voltage of its own: a reading of 0
     * is the one from before it. */
    in->has_mv = (on || in->mv != 0u)
                 && (uint32_t)(now_ms - l->sample_ms) < SUPPLY_LINK_STALE_MS;
    in->offs   = offs;
}

bool band_supply_page_in_use(const supply_link_t *l, bool enabled)
{
    if (enabled || l == NULL) {
        return enabled;
    }
    /* A live output outlasts the switch in SETUP, and a lost link too.  A
     * wiring read off is the page's for as long as reads say so. */
    return (l->regs[LINK_SP_FLAGS] & (LINK_SP_ON | LINK_SP_LIVE)) != 0u
           || (l->read_any && l->regs[LINK_SP_ENABLE] != 0u);
}

void band_supply_from_model(const supply_state_t *m, bool link_up,
                            band_supply_in_t *in)
{
    if (in == NULL) {
        return;
    }
    memset(in, 0, sizeof(*in));
    if (m == NULL) {
        return;
    }
    in->fitted = !link_up;
    in->fresh  = true;
    in->on     = m->output;
    in->has_mv = true;
    in->mv     = (uint16_t)lroundf(fmaxf(m->v, 0.0f) * 1000.0f);
}

void band_supply_main(const supply_link_t *l, bool enabled,
                      const supply_state_t *m, bool link_up, uint32_t offs,
                      uint32_t now_ms, band_supply_in_t *in)
{
    if (band_supply_page_in_use(l, enabled)) {
        band_supply_from_page(l, offs, now_ms, in);
    } else {
        band_supply_from_model(m, link_up, in);
    }
}

void band_supply_from_prog(const prog_supply_link_t *l, uint32_t offs,
                           bool link_up, band_supply_in_t *in)
{
    if (in == NULL) {
        return;
    }
    memset(in, 0, sizeof(*in));
    if (l == NULL) {
        return;
    }
    const bool read = l->page && l->read_once;
    /* Fitted too while the page is there and no read of it was answered. */
    in->fitted   = !link_up || (l->page && (l->fitted || !l->answered));
    in->due      = link_up && read && l->fitted;
    in->fresh    = link_up && read && l->fitted && l->answered;
    in->on       = l->on;
    in->port     = l->port;
    in->has_mv   = true;
    in->nominal  = true;
    in->mv       = 5000u;
    in->grace_ms = BAND_SUPPLY_PROG_GRACE_MS;
    in->offs     = offs;
}

void band_supply_from_node(const srv_node_t *c, bool held, uint32_t offs,
                           uint32_t now_ms, band_supply_in_t *in)
{
    if (in == NULL) {
        return;
    }
    memset(in, 0, sizeof(*in));
    if (c == NULL) {
        return;
    }
    const srv_link_t link = srv_node_link(c, now_ms);
    /* Without a bound node no rail is there, also while a scan runs or the
     * C6 does not answer. */
    in->fitted = link != SRV_LINK_OFF && c->core.b.bound;
    /* The frame's rail is its IOmcu's only while the node has that one:
     * without it every word of POWER is sent as 0. */
    in->fresh  = link == SRV_LINK_UP
                 && (c->frame.flags & (RCNODE_SF_IOMCU | RCNODE_SF_IOMCU_LOST))
                        == RCNODE_SF_IOMCU;
    in->on     = (c->frame.flags & RCNODE_SF_RAIL) != 0u;
    /* A session's power cycle switches port k's own switch where there is
     * one and leaves the rail on; without the switches it is the rail's
     * (prog_rail.h, rsn9_prog.h). */
    in->port   = held && c->frame.fitted == 0u;
    in->mv     = c->frame.rail_mv;
    in->has_mv = in->mv != 0u;
    in->offs   = offs;
}
