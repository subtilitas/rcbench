/**
 * @file
 * @brief The supply's owner, its commands and its holds.  See supply_own.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "supply_own.h"

#include <stddef.h>
#include <string.h>

bool supply_own_port_held(const supply_own_t *o)
{
    return (o->held & (unsigned)SUPPLY_HOLD_PAGE) != 0u
           || (!o->ports_own && (o->held & SUPPLY_HOLD_SERVO) != 0u);
}

bool supply_own_live(const supply_own_t *o)
{
    return o->on || o->on_asked;
}

/**
 * @brief Whether a session of a servo programmer holds the output, and not
 *        only the page's word, which an ESC session sets too.  It counts
 *        until the last word lets go (supply_own_settle()).
 * @param o the model
 * @return true while one does
 */
static bool servo_session(const supply_own_t *o)
{
    return !o->ports_own && o->session;
}

/**
 * @brief Nobody owns an output that is off with no ON on its way, and no
 *        OFF is owed.  One that read off as a port let go may be on: a
 *        session's ON comes before its end, and the reading after it.
 * @param o the model
 */
static void owner_drop(supply_own_t *o)
{
    if (!o->on && !o->on_asked && !o->pending.on && !o->unsure) {
        o->owner    = SUPPLY_BY_NONE;
        o->off_owed = false;
        o->for_good = false;
    }
}

bool supply_own_ask_on(supply_own_t *o, supply_by_t by)
{
    /* An OFF already asked for stands: two touches in one frame must not
     * let an ON land on top of it. */
    if (o->pending.off || supply_own_port_held(o)) {
        return false;
    }
    o->pending.on = true;
    o->on_asked   = true;
    o->off_told   = false;
    o->owner      = by;
    o->off_owed   = false;
    return true;
}

void supply_own_ask_off(supply_own_t *o)
{
    o->pending.off = true;
    o->pending.on  = false;
    ++o->off_asks;
    o->off_told    = o->on;
    o->on_asked    = false;
    o->off_owed    = false;
    o->for_good    = false;
    o->unsure      = false;
    /* Nor is it the live output a port left: no set points are offered
     * back onto it. */
    o->offer       = false;
    /* The OFF is asked: an output still reported on is nobody's to switch
     * off again on a leave. */
    o->owner       = SUPPLY_BY_NONE;
}

void supply_own_ask_reset(supply_own_t *o)
{
    o->pending.reset = true;
}

void supply_own_ask_module_reset(supply_own_t *o)
{
    if (supply_own_port_held(o)) {
        return;
    }
    o->pending.module_reset = true;
    o->pending.off          = true;
}

bool supply_own_poll(supply_own_t *o, bool wait, supply_cmd_t *out)
{
    const bool stays = o->pending.on && wait;
    supply_cmd_t c = o->pending;

    c.on = c.on && !stays;
    if (!(c.on || c.off || c.reset || c.module_reset)) {
        return false;
    }
    if (out != NULL) {
        *out = c;
    }
    memset(&o->pending, 0, sizeof(o->pending));
    o->pending.on = stays;
    return true;
}

bool supply_own_drop_on(supply_own_t *o)
{
    if (!o->pending.on) {
        return false;
    }
    o->pending.on = false;
    o->on_asked   = false;
    return true;
}

bool supply_own_on_coming(supply_own_t *o, bool coming)
{
    const bool ends = !coming && !o->pending.on && o->on_asked;

    if (ends) {
        o->on_asked = false;
    }
    supply_own_settle(o);
    return ends;
}

bool supply_own_reported(supply_own_t *o, bool on)
{
    const bool changed = o->on != on;

    if (on) {
        o->on_asked = false;   /* seen applied */
        o->unsure   = false;
    } else if (changed) {
        ++o->off_count;
        o->off_told = false;
    }
    o->on = on;
    supply_own_settle(o);
    return changed;
}

bool supply_own_stop(supply_own_t *o)
{
    const bool dropped = o->pending.on;

    ++o->stops;
    o->pending.on = false;
    o->on_asked   = false;
    supply_own_settle(o);
    return dropped;
}

void supply_own_settle(supply_own_t *o)
{
    if (!servo_session(o)) {
        owner_drop(o);
        return;
    }
    if (o->off_owed && !o->off_cut
        && (!supply_own_live(o) || o->gave_up)) {
        const supply_by_t by = o->owner;
        const bool good = o->for_good;

        supply_own_ask_off(o);
        o->owner    = by;
        o->off_owed = true;
        o->for_good = good;
        o->off_cut  = true;
    }
}

void supply_own_claim(supply_own_t *o, supply_by_t by)
{
    if (o->owner == SUPPLY_BY_NONE && o->on && !o->pending.off) {
        o->owner = by;
    }
}

void supply_own_entered(supply_own_t *o, supply_by_t by)
{
    if (o->for_good) {
        return;              /* a stop's OFF is nobody's to take back */
    }
    if (o->owner == by) {
        o->off_owed = false;
    }
    if (by == SUPPLY_BY_SERVO) {
        o->gave_up = false;  /* the next session's CONNECT is its own */
    }
}

void supply_own_left(supply_own_t *o, supply_by_t by)
{
    if (by == SUPPLY_BY_SERVO && o->owner == SUPPLY_BY_NONE
        && servo_session(o)) {
        /* A CONNECT whose ON is still to come, or not yet claimed. */
        o->owner = by;
    }
    if (by == SUPPLY_BY_NONE || o->owner != by) {
        return;
    }
    const bool live = supply_own_live(o) || o->pending.on;

    if (supply_own_port_held(o)) {
        /* An OFF now would end the port's session and cut a write on the
         * wire: owed until the port lets go, for an output on, for an
         * ON collected before the port held the supply, which may land
         * after this leave, and for a servo session's power cycle, whose
         * ON the next frame's settling cuts: a screen of the same owner
         * entered in this one takes the OFF back. */
        o->off_owed = live || servo_session(o);
        return;
    }
    if (live || o->unsure) {
        supply_own_ask_off(o);
    }
}

bool supply_own_nobodys(const supply_left_t *l)
{
    return l->on && !l->owned && !l->held && !l->busy && !l->told;
}

bool supply_own_left_nobodys(supply_own_t *o, bool busy)
{
    const supply_left_t l = { o->on, o->owner != SUPPLY_BY_NONE,
                              supply_own_port_held(o), busy, o->off_told };
    if (!supply_own_nobodys(&l)) {
        return false;
    }
    supply_own_ask_off(o);
    return true;
}

void supply_own_off_for_good(supply_own_t *o, supply_by_t by)
{
    supply_own_left(o, by);
    o->for_good = o->off_owed;
}

void supply_own_give_up(supply_own_t *o)
{
    o->gave_up = true;
}

/**
 * @brief What follows when the words on the hold changed.
 * @param o   the model, the new words in it
 * @param was whether a port held the supply before them
 * @return what changed
 */
static supply_hold_change_t held_apply(supply_own_t *o, bool was)
{
    const bool held = supply_own_port_held(o);

    o->session = held && (o->session || (o->held & SUPPLY_HOLD_SERVO) != 0u);
    if (held == was) {
        return SUPPLY_HOLD_SAME;
    }
    o->off_cut  = false;
    /* An older IOmcu takes no OFF under a hold (supply_link_ask_off()). */
    o->off_told = false;
    if (held) {
        /* An ON already collected is on the wire: it stays asked, and its
         * owner with it, until it lands or the application drops it. */
        o->unsure = false;
        o->offer  = false;
        (void)supply_own_drop_on(o);
        owner_drop(o);
        return SUPPLY_HOLD_TAKEN;
    }
    o->gave_up = false;
    if (o->off_owed) {
        /* The screen that switched the output on was left while the port
         * held it: the OFF it owed goes now. */
        supply_own_ask_off(o);
    } else {
        o->unsure = o->owner != SUPPLY_BY_NONE && !o->on;
    }
    return SUPPLY_HOLD_LET_GO;
}

supply_hold_change_t supply_own_hold(supply_own_t *o, supply_hold_t who,
                                     bool held)
{
    const unsigned bit = (unsigned)who;
    const bool was = supply_own_port_held(o);

    if (((o->held & bit) != 0u) != held) {
        /* The page's word is no programmer's: its end, which may come after
         * the programmer's, keeps what the programmer's end said. */
        if (!held && (bit & SUPPLY_HOLD_SERVO) != 0u) {
            o->leave_end = (o->left & bit) != 0u;
        }
        /* A LEAVE counts for the end of the hold it ends: a hold that
         * begins or ends drops it either way. */
        o->left &= ~bit;
        o->held ^= bit;
    }
    return held_apply(o, was);
}

supply_hold_change_t supply_own_ports_own(supply_own_t *o, bool own)
{
    const bool was = supply_own_port_held(o);

    if (own != o->ports_own) {
        o->leave_end = false;
    }
    o->ports_own = own;
    return held_apply(o, was);
}

void supply_own_leave_done(supply_own_t *o, supply_hold_t who)
{
    o->left |= (unsigned)who;
}

/**
 * @brief Whether the output is one the operator's set points can be offered
 *        onto: on, no port holding it, no OFF waiting or owed.
 * @param o the model
 * @return true when the output is one the operator's set points can be offered
 *         onto
 */
static bool offer_fits(const supply_own_t *o)
{
    return !supply_own_port_held(o) && o->on && !o->pending.off
           && !o->off_owed;
}

void supply_own_offer_arm(supply_own_t *o, bool fits)
{
    o->offer       = o->leave_end && fits && offer_fits(o);
    o->leave_end   = false;
    o->offer_stops = o->stops;
    o->offer_offs  = o->off_count;
}

bool supply_own_offer_stands(supply_own_t *o, bool fits)
{
    if (o->stops != o->offer_stops || o->off_count != o->offer_offs || !fits
        || !offer_fits(o)) {
        o->offer = false;
    }
    return o->offer;
}

void supply_own_offer_end(supply_own_t *o)
{
    o->offer = false;
}
