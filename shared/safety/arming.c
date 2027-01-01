/**
 * @file
 * @brief The arming policy: when the bench may be armed, the stop latch the panel
 *        keeps and the line the IOmcu is told about it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "arming.h"

#include <string.h>

#include "heartbeat.h"
#include "link_pages_status.h"
#include "mstime.h"

/* The window outlasts the IOmcu's ceiling twice over, so its monitor has
 * doubted the line and latched before the line edges again. */
_Static_assert(ARMING_STOP_WITHHOLD_MS >= 2u * HEARTBEAT_MAX_GAP_MS,
               "ARMING_STOP_WITHHOLD_MS must outlast HEARTBEAT_MAX_GAP_MS");
_Static_assert(ARMING_DISARM_INHIBIT_MS == 2u * HEARTBEAT_MAX_GAP_MS,
               "ARMING_DISARM_INHIBIT_MS is twice HEARTBEAT_MAX_GAP_MS");

void arming_init(arming_t *a, uint32_t now_ms, uint32_t settle_ms)
{
    if (a == NULL) {
        return;
    }
    memset(a, 0, sizeof(*a));
    a->settle_ms     = settle_ms;
    a->last_touch_ms = now_ms;
}

void arming_set_line_wait(arming_t *a, uint32_t wait_ms)
{
    if (a != NULL) {
        a->line_wait_ms = wait_ms;
    }
}

bool arming_line_wanted(const arming_t *a, uint32_t now_ms)
{
    return a != NULL && a->arming && a->line_wait_ms != 0u
           && !a->line_trusted && mstime_reached(now_ms, a->settle_until_ms)
           && !mstime_past(now_ms, a->settle_until_ms + a->line_wait_ms);
}

void arming_line_nobody(arming_t *a)
{
    if (a != NULL) {
        a->line_nobody = true;
    }
}

void arming_line_report(arming_t *a, bool trusted)
{
    if (a != NULL && a->arming) {
        a->line_trusted = trusted;
    }
}

void arming_touch_seen(arming_t *a, uint32_t now_ms)
{
    if (a != NULL) {
        a->last_touch_ms = now_ms;
    }
}

bool arming_touch_dead(const arming_t *a, uint32_t now_ms)
{
    if (a == NULL) {
        return true;
    }
    return (uint32_t)(now_ms - a->last_touch_ms) >= ARMING_TOUCH_DEAD_MS;
}

void arming_stop(arming_t *a)
{
    if (a == NULL) {
        return;
    }
    a->stopped  = true;
    a->far_only = false;
    ++a->stops;
    /* A stop during the settle wins: the arm is abandoned, not deferred to
     * whenever the line happens to become trustworthy. */
    a->arming   = false;
}

bool arming_stopped(const arming_t *a)
{
    return a != NULL && a->stopped;
}

uint32_t arming_stop_count(const arming_t *a)
{
    return (a != NULL) ? a->stops : 0u;
}

void arming_stop_pressed(arming_t *a)
{
    if (a == NULL) {
        return;
    }
    arming_stop(a);
    ++a->pressed;
    a->held = true;
}

bool arming_held(const arming_t *a)
{
    return a != NULL && a->held;
}

void arming_stop_release(arming_t *a)
{
    if (a == NULL) {
        return;
    }
    /* An armed bench is not undone here: a stop that stands has disarmed
     * it at the step after it (ARMING_ACT_DISARM), and the reset is
     * confirmed only on a bench that reads SAFE. */
    a->held     = false;
    a->stopped  = false;
    a->far_only = false;
    a->arming   = false;
}

uint32_t arming_pressed_count(const arming_t *a)
{
    return (a != NULL) ? a->pressed : 0u;
}

void arming_request_arm(arming_t *a, uint32_t now_ms)
{
    arming_request_arm_roles(a, now_ms, ARMING_ROLES_ALL);
}

uint8_t arming_roles(const arming_t *a)
{
    return (a != NULL) ? a->roles : 0u;
}

void arming_request_arm_roles(arming_t *a, uint32_t now_ms, uint8_t roles)
{
    arming_request_arm_ask(a, now_ms, roles, 0u);
}

void arming_request_arm_ask(arming_t *a, uint32_t now_ms, uint8_t roles,
                            uint32_t ask)
{
    arming_request_arm_owner(a, now_ms, roles, ask, ARMING_OWNER_OTHER);
}

arming_owner_t arming_owner(const arming_t *a)
{
    if (a == NULL || !(a->armed || a->arming)) {
        return ARMING_OWNER_NONE;
    }
    return (arming_owner_t)a->owner;
}

uint32_t arming_ask(const arming_t *a)
{
    return (a != NULL && (a->armed || a->arming)) ? a->ask : 0u;
}

bool arming_disarm_pending(bool disarm_request, arming_owner_t owner,
                           uint32_t ask, uint32_t cancel_upto)
{
    return disarm_request
           || (owner == ARMING_OWNER_RECEIVER && ask != 0u
               && ask <= cancel_upto);
}

void arming_request_arm_owner(arming_t *a, uint32_t now_ms, uint8_t roles,
                              uint32_t ask, arming_owner_t owner)
{
    if (a == NULL || roles == 0u || arming_touch_dead(a, now_ms)
        || a->held) {
        return;
    }
    a->ask = ask;
    a->owner = (uint8_t)owner;
    /* Other roles than the bench is armed for: a disarm first, so nothing
     * of the old roles is still driving when the new ones start. */
    if (a->armed && roles != a->roles) {
        a->switching = true;
    }
    a->roles = roles;
    /*
     * A latch the far end, the link or a handshake set clears here, before
     * the write, so the heartbeat resumes and
     * the IOmcu can come to trust it.  Clearing it only after a
     * successful write deadlocks: the write needs the line, the line needs
     * the latch cleared.
     */
    a->stopped         = false;
    a->far_only        = false;
    a->arming          = true;
    a->settle_until_ms = now_ms + a->settle_ms;
    /* The far end's word is asked for afresh: one given for an earlier arm
     * says nothing about a line that has been withheld since. */
    a->line_trusted    = false;
}

void arming_request_disarm(arming_t *a)
{
    if (a == NULL) {
        return;
    }
    /* An arm cancelled before it landed is an end the screen that asked it
     * can read: its stamp is refused, as a refusal's is. */
    if (a->arming && !a->armed && a->ask != 0u) {
        a->refused_ask = a->ask;
    }
    a->arming = false;
    a->armed  = false;
}

/**
 * @brief The ask stamped @p ask is refused.  An ask without a stamp, 0,
 *        names nothing and leaves the newest stamped refusal standing.
 * @param a Policy state.
 * @param ask The stamp.
 */
static void note_refused(arming_t *a, uint32_t ask)
{
    if (ask != 0u) {
        a->refused_ask = ask;
    }
}

void arming_refused(arming_t *a)
{
    if (a != NULL) {
        a->arming = false;
        a->armed  = false;
        note_refused(a, a->ask);
    }
}

void arming_refuse_ask(arming_t *a, uint32_t ask)
{
    if (a != NULL) {
        note_refused(a, ask);
    }
}

uint32_t arming_refused_ask(const arming_t *a)
{
    return (a != NULL) ? a->refused_ask : 0u;
}

/**
 * @brief A stop the far end, the link or a handshake makes: latched, the bank
 *        and an arm waiting given up.  Any of them but the IOmcu's own
 *        refusal withholds the heartbeat until an arm or the reset.
 * @param a Policy state; nothing for NULL.
 * @param refused true for the IOmcu's refusal of ARM, the one stop whose
 *        line goes again after ARMING_STOP_WITHHOLD_MS
 */
static void stop_far(arming_t *a, bool refused)
{
    if (a != NULL) {
        /* A latch that already stands for another reason keeps it: the
         * refusal on top of a lost link withholds for ever as well. */
        a->far_only = refused && (!a->stopped || a->far_only);
        a->stopped  = true;
        ++a->stops;
        a->arming   = false;
        a->armed    = false;
    }
}

void arming_stop_from_far_end(arming_t *a)
{
    stop_far(a, true);
}

bool arming_handshake_open(arming_t *a, uint32_t now_ms, bool cleared)
{
    if (a == NULL || !a->armed) {
        return false;
    }
    if (!a->handshake_bounded || !mstime_past(now_ms, a->handshake_until_ms)) {
        return true;
    }
    if (cleared) {
        /* The far end's latch is released and nothing on the wire sets it
         * again: the line is withheld, and its monitor does. */
        stop_far(a, false);
    } else {
        arming_refused(a);
    }
    return false;
}

bool arming_write_failed(arming_t *a, bool answered)
{
    if (a == NULL) {
        return false;
    }
    if (answered) {
        arming_refused(a);
        return false;
    }
    stop_far(a, false);
    return true;
}

arming_hs_t arming_handshake_step(arming_t *a, arming_hs_at_t at,
                                  const arming_hs_facts_t *f,
                                  uint32_t now_ms)
{
    if (a == NULL || f == NULL) {
        return ARMING_HS_CLOSED;
    }
    switch (at) {
    case ARMING_HS_HANDED:
        if (f->port_taken) {
            /* Asked for before the port was taken: the arm is given up
             * with nothing written. */
            arming_refused(a);
            return ARMING_HS_PROG;
        }
        return ARMING_HS_GO;
    case ARMING_HS_PREPARED:
        if (!f->link_up) {
            return ARMING_HS_LOCAL;
        }
        if (f->release_owed) {
            return ARMING_HS_SERVO_HELD;
        }
        if (!f->rate_settled) {
            return ARMING_HS_SERVO_RATE;
        }
        if (f->endpoints_blocked) {
            /* The pair is owed, or the far end refused it or stored
             * another: the frame that arms would run the throttle on
             * whatever range it holds. */
            return ARMING_HS_ENDPOINTS;
        }
        return arming_handshake_open(a, now_ms, false) ? ARMING_HS_GO
                                                       : ARMING_HS_CLOSED;
    case ARMING_HS_ARMED:
        if (f->endpoints_blocked) {
            /* An edit published while the frame that arms was on the
             * wire: the far end runs at rest on the range it held, and
             * the caller writes ARM = 0 in the next exchange.  The bank
             * here never armed: a refusal of the ask. */
            arming_request_disarm(a);
            note_refused(a, a->ask);
            return ARMING_HS_ENDPOINTS;
        }
        return ARMING_HS_GO;
    case ARMING_HS_CLEARED:
    default:
        if (arming_stopped(a) || f->disarm_asked) {
            /* Stopped or disarmed while the clear was in flight. */
            arming_refused(a);
            return ARMING_HS_WITHDRAWN;
        }
        if (f->endpoints_blocked) {
            /* An edit published while CLEAR was on the wire.  CLEAR only
             * lifted the latch; with nothing armed the far end keeps its
             * outputs SAFE, and the next poll pays the debt. */
            arming_refused(a);
            return ARMING_HS_ENDPOINTS;
        }
        return arming_handshake_open(a, now_ms, true) ? ARMING_HS_GO
                                                      : ARMING_HS_CLOSED;
    }
}

bool arming_stop_unserved(const arming_t *a, uint32_t *served)
{
    const uint32_t stops = arming_stop_count(a);
    if (served == NULL || stops == *served) {
        return false;
    }
    *served = stops;
    return true;
}

arming_quiet_t arming_exchange_unanswered(arming_t *a, bool link_up,
                                          bool bank_armed)
{
    if (!link_up) {
        return ARMING_QUIET_NOTHING;
    }
    return arming_link_lost(a, bank_armed) ? ARMING_QUIET_STOP
                                           : ARMING_QUIET_LINK_DOWN;
}

bool arming_link_needed(const arming_t *a, bool bank_armed)
{
    return a != NULL && (bank_armed || a->armed || a->arming);
}

bool arming_reads_safe(const arming_t *a, bool bank_armed,
                       bool disarm_pending, bool state_read, uint16_t state)
{
    return a != NULL && !arming_link_needed(a, bank_armed) && !disarm_pending
           && state_read && state != (uint16_t)LINK_STATE_ARMED;
}

bool arming_link_lost(arming_t *a, bool bank_armed)
{
    if (!arming_link_needed(a, bank_armed)) {
        return false;
    }
    stop_far(a, false);
    return true;
}

bool arming_link_found(arming_t *a, bool bank_armed)
{
    if (a == NULL || !(bank_armed || a->armed)) {
        return false;
    }
    stop_far(a, false);
    return true;
}

void arming_touch_poll(arming_t *a, uint32_t now_ms)
{
    if (a == NULL) {
        return;
    }
    /*
     * Touch that stops answering counts as a stop, once, on the edge.
     *
     * It is not a latch -- it clears by itself when the controller answers
     * again -- but it invalidates a gesture the same way, and for the same
     * reason: a hold advances on frames rather than on touch events, so one
     * left standing when the controller died goes on counting and would arm
     * the bench on recovery without anybody having touched anything since.
     * Counting it means every caller that watches the count abandons the
     * gesture and drops an arm made before it.
     *
     * Sampled here rather than only in arming_step() because the caller that
     * judges touch is not the caller that steps the policy: a link exchange
     * can wait a second, pumping touch the whole time, and a controller that
     * died and recovered inside that wait would leave no trace at all by the
     * time the policy ran again.
     */
    const bool dead = arming_touch_dead(a, now_ms);
    if (dead && !a->touch_was_dead) {
        ++a->stops;
        /* And what is armed comes down, even if the controller answers
         * again before the policy next runs. */
        if (a->armed) {
            a->disarm_pending = true;
        }
        /*
         * And a settle in progress is abandoned, exactly as a stop abandons
         * one.  It is not gated on being armed: an arm that is still settling
         * has nothing to disarm, and the deadline would otherwise be reached
         * with the controller healthy again and arm from a gesture nobody has
         * re-made.  A screen cancelling its hold cannot retract a request the
         * policy already holds.
         */
        a->arming = false;
    }
    a->touch_was_dead = dead;
}

arming_action_t arming_step(arming_t *a, uint32_t now_ms)
{
    if (a == NULL) {
        return ARMING_ACT_NONE;
    }

    arming_action_t act = ARMING_ACT_NONE;

    /* For this step only: a link that comes up before the next one is
     * asked like any other. */
    const bool nobody = a->line_nobody;
    a->line_nobody = false;

    arming_touch_poll(a, now_ms);
    const bool dead = arming_touch_dead(a, now_ms);

    /* An outage the poll saw and this step cannot: see disarm_pending. */
    if (a->disarm_pending) {
        a->disarm_pending = false;
        if (a->armed) {
            a->armed  = false;
            a->arming = false;
            return ARMING_ACT_DISARM;
        }
    }

    /* A request for other roles: the disarm on its own step, and the arm
     * for them from the settle on.  Returned at once so an arm reached in
     * the same step cannot overwrite it. */
    if (a->switching) {
        a->switching = false;
        if (a->armed) {
            a->armed  = false;
            a->in_run = false;
            /* The new arm follows the ARM = 0 write by the settle, not the
             * request: the disarm can come a pass after it. */
            a->settle_until_ms = now_ms + a->settle_ms;
            return ARMING_ACT_DISARM;
        }
    }

    /* Touch that has stopped answering, or a latched stop, disarms. */
    if ((dead || a->stopped) && a->armed) {
        a->armed  = false;
        a->arming = false;
        act = ARMING_ACT_DISARM;
    }

    if (a->arming && mstime_reached(now_ms, a->settle_until_ms)) {
        const bool fit = !a->stopped && !arming_touch_dead(a, now_ms);
        const uint32_t bound = a->settle_until_ms + a->line_wait_ms;
        /*
         * The far end's yes counts up to the bound and not after it.  The
         * question is an exchange that can take 1000ms to come back, and
         * the bound is on when the bench may start driving: a yes that
         * returns past it arms nothing.
         */
        const bool trusted = a->line_wait_ms == 0u || nobody
                             || (a->line_trusted
                                 && !mstime_past(now_ms, bound));
        if (!fit || trusted) {
            a->arming = false;
            if (fit) {
                a->armed = true;
                act = ARMING_ACT_ARM;
                /* The same deadline goes with the arm into its handshake,
                 * unless nobody was asked. */
                a->handshake_until_ms = bound;
                a->handshake_bounded  = a->line_wait_ms != 0u && !nobody;
            }
        } else if (mstime_reached(now_ms, bound)) {
            /* The far end has not come to trust the line in time.  Given up
             * before CLEAR is written, so its latch stays set. */
            a->arming = false;
            note_refused(a, a->ask);
            act = ARMING_ACT_GIVE_UP;
        }
    }

    /* The clock times the run, not the panel: it starts when the bench arms
     * and holds the last run's length once it stops. */
    if (a->armed) {
        /* A flag and not a zero start: tick 0 is a start like any other. */
        if (!a->in_run) {
            a->in_run       = true;
            a->run_start_ms = now_ms;
        }
        a->run_seconds = (uint32_t)(now_ms - a->run_start_ms) / 1000u;
    } else {
        a->in_run = false;
    }

    return act;
}

bool arming_heartbeat(arming_t *a, uint32_t now_ms)
{
    if (a == NULL || arming_touch_dead(a, now_ms) || a->held) {
        return false;
    }
    if (!a->stopped) {
        return true;
    }
    if (!a->far_only) {
        return false;   /* withheld until an arm or the reset */
    }
    /*
     * The IOmcu's refusal of ARM alone: the line is withheld long enough
     * for the IOmcu to fail safe and latch, then edges again.  Withheld for
     * ever, the IOmcu's heartbeat fault never clears -- a hardware stop
     * button pressed under an armed bench is that refusal, and HWSTOP
     * would stand after the release with no way to clear it but an arm.
     */
    if (a->beat_stops != a->stops) {
        a->beat_stops  = a->stops;
        a->beat_off_ms = now_ms;
        return false;
    }
    return (uint32_t)(now_ms - a->beat_off_ms) >= ARMING_STOP_WITHHOLD_MS;
}

uint32_t arming_run_seconds(const arming_t *a)
{
    return (a != NULL) ? a->run_seconds : 0u;
}

void disarm_hold_seen(disarm_hold_t *h, uint32_t now_ms)
{
    if (h != NULL && !h->timing) {
        h->timing = true;
        h->since  = now_ms;
    }
}

bool disarm_hold_ends(disarm_hold_t *h, bool told, uint32_t now_ms)
{
    if (h == NULL) {
        return false;
    }
    const bool timed_out = h->timing
        && (uint32_t)(now_ms - h->since) >= ARMING_DISARM_INHIBIT_MS;
    if (told || timed_out) {
        h->timing = false;
        return true;
    }
    return false;
}
