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
#include "out_bind.h"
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
    /* A module in use is off once it answers and says so: one that never
     * answered, or whose wiring the page does not hold yet, may be on.  An
     * ON or an OFF still to be written is no off. */
    in->off_known = in->fresh && online && !live && !in->port
                    && l->regs[LINK_SP_OUTPUT] == 0u
                    && (f & LINK_SP_WIRE_WAIT) == 0u && !l->on && !l->off_owed;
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
    in->off_known = link_up || !m->output;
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
        /* A PD mini set to OFF is the page's to tell: until its first read
         * of this link a module left on is not ruled out.  An IOmcu older
         * than protocol 4.3 has no SUPPLY page and the logic analyser image
         * is not asked for it: no read comes, and the German band stays at
         * SIGNAL AUS. */
        in->off_known = in->off_known
                        && (!link_up || (l != NULL && l->read_any));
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
    in->settle_ms = BAND_SUPPLY_SETTLE_MS;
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
    /* A board without the switch or an IOmcu without the page has no such
     * supply; an ON or an OFF still to be written is no off. */
    in->off_known = link_up
                    && (!l->page
                        || (read && l->answered && !l->on && !l->port
                            && !l->on_owed && !l->owed));
}

/**
 * @brief Whether a frame says that nothing on the node is on or coming.
 *
 * SAFE with no STOP and no lost panel latched, no fault and no trip, the
 * rail and the ports off with no RAIL ON under way, and no voltage where
 * the rail is fed.  Board 3 sends its PD mini's output there, which its
 * RAIL does not tell, and 0 for one that never answered: its frame has to say
 * that the PD mini is off as read (sup_off), which an older node does not.
 * Board 4 has no PD mini.  With a page unread on the node (unread) the 0s are
 * no reading.
 * @param f the frame
 * @return true while all of it is off
 */
static bool node_off(const rcnode_srv_t *f)
{
    return (f->flags & (RCNODE_SF_RAIL | RCNODE_SF_RAIL_BUSY)) == 0u
           && (f->port_on & RCNODE_SPT_PORTS) == 0u
           && !f->unread
           && (f->board == (uint8_t)OUTBIND_BOARD_RSN9 || f->sup_off)
           && f->rail_mv < BAND_SUPPLY_NODE_OFF_MV
           && f->arm == RCNODE_SRV_SAFE
           && f->panel != RCNODE_SRV_LOST && f->panel != RCNODE_SRV_STOPPED
           && f->faults == 0u && f->tripped == 0u;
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
    in->off_known = !in->fitted || (in->fresh && !held && node_off(&c->frame));
    /* A node that has taken its IOmcu's IDENTITY sends 0 for each page it
     * has not read yet, and one older than `unread` does not say so. */
    in->settle_ms = in->fitted ? BAND_SUPPLY_SETTLE_MS : 0u;
}
