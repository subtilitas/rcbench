/**
 * @file
 * @brief One bench state across the local IOmcu and the servo node's
 *        (bench_pair.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "bench_pair.h"

#include <stddef.h>
#include <string.h>

#include "link_pages_control.h"
#include "link_pages_power.h"

_Static_assert(PAIR_PW_STATE_RUN == LINK_PW_STATE_RUN,
               "the pair reads board 4's STATE RUN");
_Static_assert(PAIR_PW_STATE_FAULT == LINK_PW_STATE_FAULT,
               "the pair reads board 4's STATE FAULT");
_Static_assert((PAIR_PW_PORTS & PAIR_PW_RAIL) == 0u,
               "the rail's bit is no port's");

/**
 * @brief Whether the node's frame shows it ARMED or switching to it.
 * @param n The node.
 * @return true when the node's frame shows it ARMED or switching to it.
 */
static bool node_drives(const pair_node_t *n)
{
    return n->up
           && (n->arm == PAIR_NARM_SWITCHING || n->arm == PAIR_NARM_ARMED);
}

/**
 * @brief Whether the node's frame shows an output live: ARMED or a switch
 *        to it, the rail on, a port on.
 * @param n The node.  @return true when the node's frame shows an output live.
 */
static bool node_live(const pair_node_t *n)
{
    return node_drives(n) || n->rail || (n->port_on & PAIR_PW_PORTS) != 0u;
}

/**
 * @brief Whether the pair holds the node ARMED.
 * @param st The state.  @return true in LOCAL, POWER and ARMED.
 */
static bool held(pair_state_t st)
{
    return st == PAIR_LOCAL || st == PAIR_POWER || st == PAIR_ARMED;
}

/**
 * @brief Enter a state.
 * @param p The pair.  @param st The state.  @param now_ms The clock, ms.
 */
static void enter(bench_pair_t *p, pair_state_t st, uint32_t now_ms)
{
    p->st = st;
    p->t = now_ms;
}

/**
 * @brief Back to IDLE, the panel's SAFE or stop settling on the node.
 * @param p The pair.  @param now_ms The clock, ms.
 */
static void to_idle(bench_pair_t *p, uint32_t now_ms)
{
    enter(p, PAIR_IDLE, now_ms);
    p->settle = true;
    p->settle_ms = now_ms;
}

/**
 * @brief The OFF of the power the ARM switched on, sent once.
 * @param p The pair.  @param act The actions.
 */
static void power_off(bench_pair_t *p, pair_act_t *act)
{
    if (p->pw_mask != 0u) {
        act->power_off = true;
        act->pw_off = p->pw_mask;
        p->pw_mask = 0u;
    }
}

/**
 * @brief An ARM or ACCEPT not taken, or a wait ended without it.
 * @param p The pair.  @param why Why.  @param act The actions.
 * @return @p why.
 */
static pair_why_t refuse(bench_pair_t *p, pair_why_t why, pair_act_t *act)
{
    ++p->refusals;
    p->why = why;
    p->why_arm = 0u;
    act->refused = true;
    return why;
}

/**
 * @brief A card ended by the node (PAIR_CARD_END): when the frames' events
 *        carry ARM failed, the node's reason goes with the refusal.
 * @param p    The pair.
 * @param node The node.
 * @param act  The actions.
 */
static void refuse_card_end(bench_pair_t *p, const pair_node_t *node,
                            pair_act_t *act)
{
    (void)refuse(p, PAIR_CARD_END, act);
    if ((node->events & PAIR_EV_ARM_FAILED) != 0u) {
        p->why_arm = node->arm_why;
    }
}

/**
 * @brief One error, once an episode: IDLE, the power the ARM switched on
 *        forgotten (the stop that follows switches every output off).
 * @param p      The pair.
 * @param err    Its kind.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void error(bench_pair_t *p, pair_err_t err, uint32_t now_ms,
                  pair_act_t *act)
{
    if (p->episode) {
        return;
    }
    p->episode = true;
    ++p->errors;
    p->err = err;
    p->err_why = 0u;
    p->lost = err == PAIR_ERR_NODE_LOST;
    act->error = true;
    p->pw_mask = 0u;
    to_idle(p, now_ms);
}

/**
 * @brief The union of two SRV_ARM values: every role when either names
 *        every role.
 * @param a One.  @param b The other.  @return The union.
 */
static uint16_t roles_union(uint16_t a, uint16_t b)
{
    const uint16_t u = (uint16_t)(a | b);
    return (u & LINK_ARM_ALL) != 0u ? (uint16_t)LINK_ARM_ALL : u;
}

/**
 * @brief Whether the roles @p held cover @p need.
 * @param held The roles held.  @param need The roles asked.
 * @return true when nothing new is asked.
 */
static bool roles_cover(uint16_t held, uint16_t need)
{
    return (held & LINK_ARM_ALL) != 0u || (need & (uint16_t)~held) == 0u;
}

/**
 * @brief Every IOmcu the run uses is ARMED: the run's power on after the
 *        ARM's hold, or ARMED.
 * @param p      The pair.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void all_armed(bench_pair_t *p, const pair_node_t *node,
                      uint32_t now_ms, pair_act_t *act)
{
    const uint16_t want = (uint16_t)((p->need.rail_mv != 0u ? PAIR_PW_RAIL
                                                            : 0u)
                                     | (p->need.ports & PAIR_PW_PORTS));
    if (want == 0u || (p->pw_mask & want) == want) {
        enter(p, PAIR_ARMED, now_ms);
        return;
    }
    act->power_on = true;
    act->pw_on = want;
    p->pw_want = want;
    p->pw_mask |= want;
    p->pw_acked = false;
    p->pw_acks = node->pw_acks;
    enter(p, PAIR_POWER, now_ms);
}

/**
 * @brief The node ARMED: the run's local arm, or straight to all_armed().
 * @param p      The pair.
 * @param local  The local bench.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void node_armed(bench_pair_t *p, const pair_local_t *local,
                       const pair_node_t *node, uint32_t now_ms,
                       pair_act_t *act)
{
    if (p->need.local_roles != 0u && !local->armed) {
        act->local_arm = true;
        act->local_roles = p->need.local_roles;
        enter(p, PAIR_LOCAL, now_ms);
        return;
    }
    all_armed(p, node, now_ms, act);
}

void bench_pair_init(bench_pair_t *p)
{
    if (p != NULL) {
        memset(p, 0, sizeof(*p));
    }
}

pair_why_t bench_pair_ready(const pair_need_t *need, const pair_local_t *local,
                            const pair_node_t *node)
{
    if (need == NULL || local == NULL || node == NULL) {
        return PAIR_NO_NODE;
    }
    if (node->off_late) {
        return PAIR_OFF_LATE;
    }
    if (need->node_roles == 0u) {
        return local->stopped ? PAIR_STOPPED : PAIR_OK;
    }
    if (!node->up) {
        return PAIR_NO_NODE;
    }
    if (!node->win_on || node->win_age_ms >= PAIR_WIN_STALE_MS) {
        return PAIR_NO_STREAM;
    }
    if (!node->iomcu) {
        return PAIR_NO_IOMCU;
    }
    if (need->board4 ? node->board != 4u
                     : (node->board != 3u && node->board != 4u)) {
        return PAIR_BOARD;
    }
    if (local->stopped) {
        return PAIR_STOPPED;
    }
    /* The rail's set point is the node's, as it reports it: unread, over
     * PAIR_RAIL_MAX_MV or other than the run's, no power by ARM. */
    if ((need->rail_mv != 0u || need->ports != 0u)
        && (node->set_mv == 0u || node->set_mv > PAIR_RAIL_MAX_MV
            || need->rail_mv > PAIR_RAIL_MAX_MV
            || (need->rail_mv != 0u && need->rail_mv != node->set_mv))) {
        return PAIR_RAIL_MV;
    }
    return PAIR_OK;
}

pair_why_t bench_pair_arm(bench_pair_t *p, const pair_need_t *need,
                          const pair_local_t *local, const pair_node_t *node,
                          uint32_t now_ms, pair_act_t *act)
{
    if (act == NULL) {
        return PAIR_NO_NODE;
    }
    memset(act, 0, sizeof(*act));
    if (p == NULL || need == NULL || local == NULL || node == NULL) {
        return PAIR_NO_NODE;
    }
    if (need->node_roles == 0u && need->local_roles == 0u) {
        return refuse(p, PAIR_NONE, act);
    }
    if (node->off_late) {
        return refuse(p, PAIR_OFF_LATE, act);
    }
    if (p->st == PAIR_CARD && need->node_roles != 0u
        && roles_cover(p->roles, need->node_roles)) {
        return PAIR_WAITING;   /* one SRV_ARM a hold */
    }
    if (p->st != PAIR_IDLE && p->st != PAIR_ARMED) {
        return refuse(p, PAIR_BUSY, act);
    }
    if (need->node_roles == 0u) {
        /* The local arm as it always is; a node held ARMED stays so. */
        if (local->stopped) {
            return refuse(p, PAIR_STOPPED, act);
        }
        act->local_arm = true;
        act->local_roles = need->local_roles;
        return PAIR_OK;
    }
    const pair_why_t why = bench_pair_ready(need, local, node);
    if (why != PAIR_OK) {
        return refuse(p, why, act);
    }
    p->episode = false;
    p->late_any = false;
    p->in_gap = false;
    if (p->st == PAIR_ARMED && roles_cover(p->roles, need->node_roles)) {
        /* The node stands ARMED for these roles: no SRV_ARM, no card. */
        p->need = *need;
        node_armed(p, local, node, now_ms, act);
        return PAIR_OK;
    }
    if (local->armed || local->arming) {
        /* The node's card is never held with a local output ARMED. */
        return refuse(p, PAIR_LOCAL_FIRST, act);
    }
    uint16_t roles = need->node_roles;
    if (p->st == PAIR_ARMED) {
        /* Other roles: the node to SAFE first, then the card again for
         * the union; what the last ARM switched on goes off. */
        roles = roles_union(p->roles, need->node_roles);
        act->srv_safe = true;
        power_off(p, act);
    }
    /* The frame the ARM was judged on counts as the card's SAFE: it is
     * within SRV_STALE_MS (bench_pair_ready()), and a confirmation
     * can end before the next look at the node.  Not when the node was
     * held ARMED: then a SAFE after the SRV_SAFE must come first. */
    const bool safe_now = node->up && (node->arm == PAIR_NARM_SAFE
                                       || node->arm == PAIR_NARM_ASK);
    p->seen_safe = p->st != PAIR_ARMED && safe_now;
    p->need = *need;
    p->roles = roles;
    p->settle = false;
    p->card_linked = false;
    act->srv_arm = true;
    act->arm_roles = roles;
    ++p->arms;
    enter(p, PAIR_CARD, now_ms);
    return PAIR_OK;
}

pair_why_t bench_pair_accept(bench_pair_t *p, const pair_local_t *local,
                             const pair_node_t *node, uint32_t now_ms,
                             pair_act_t *act)
{
    if (act == NULL) {
        return PAIR_NO_NODE;
    }
    memset(act, 0, sizeof(*act));
    if (p == NULL || local == NULL || node == NULL) {
        return PAIR_NO_NODE;
    }
    if (p->st == PAIR_ACCEPT) {
        return PAIR_WAITING;
    }
    if (p->st != PAIR_IDLE) {
        return refuse(p, PAIR_BUSY, act);
    }
    if (node->off_late) {
        return refuse(p, PAIR_OFF_LATE, act);
    }
    if (!node->up) {
        return refuse(p, PAIR_NO_NODE, act);
    }
    if (!node->iomcu) {
        return refuse(p, PAIR_NO_IOMCU, act);
    }
    if (local->stopped) {
        return refuse(p, PAIR_STOPPED, act);
    }
    if (node->accepted && node->panel == PAIR_NPANEL_LINKED) {
        return PAIR_OK;   /* nothing to accept */
    }
    act->srv_accept = true;
    ++p->accepts;
    enter(p, PAIR_ACCEPT, now_ms);
    return PAIR_OK;
}

void bench_pair_disarm(bench_pair_t *p, const pair_local_t *local,
                       const pair_node_t *node, uint32_t now_ms,
                       pair_act_t *act)
{
    if (act == NULL) {
        return;
    }
    memset(act, 0, sizeof(*act));
    if (p == NULL || local == NULL || node == NULL) {
        return;
    }
    act->srv_safe = p->st != PAIR_IDLE
                    || (node->up && (node->arm != PAIR_NARM_SAFE
                                     || node->accept_ask));
    act->local_disarm = local->armed || local->arming;
    power_off(p, act);
    to_idle(p, now_ms);
}

bool bench_pair_local_safe(const bench_pair_t *p, const pair_local_t *local)
{
    if (p == NULL || local == NULL) {
        return false;
    }
    return local->armed || local->arming || p->st == PAIR_CARD
           || p->st == PAIR_LOCAL || p->st == PAIR_POWER
           || (p->st == PAIR_ARMED && p->need.local_roles != 0u);
}

void bench_pair_lost(bench_pair_t *p, uint32_t now_ms)
{
    if (p == NULL) {
        return;
    }
    p->lost = true;
    p->episode = true;
    p->pw_mask = 0u;
    to_idle(p, now_ms);
}

/**
 * @brief The node's frame, while it is involved: its stops and faults as
 *        errors, at most one an episode.
 * @param p      The pair.
 * @param local  The local bench.
 * @param node   The node, a new frame.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void judge_frame(bench_pair_t *p, const pair_local_t *local,
                        const pair_node_t *node, uint32_t now_ms,
                        pair_act_t *act)
{
    const bool hold = held(p->st);
    const bool involved = hold || p->last_live || node_live(node);
    const uint8_t ev = node->events;
    const bool was_linked = p->last_panel == PAIR_NPANEL_LINKED;
    /* A node that accepts this panel without its card has nobody there to
     * end its STOP: each one, idle and on a new link too, latches the
     * panel's own, whose reset is a person's 2s hold (srv_accept.h).  A
     * PANEL LOST under a link that stands does too; on a new link it is the
     * old one's end. */
    const bool stopped = node->panel == PAIR_NPANEL_STOPPED;
    p->stop_told = p->stop_told && stopped;
    const bool untold = node->accept_free && stopped && !p->stop_told;
    const bool stop = (ev & PAIR_EV_STOP) != 0u
                      || (was_linked && stopped) || untold;
    const bool lost_here = was_linked && node->panel == PAIR_NPANEL_LOST;
    const bool lost = (ev & PAIR_EV_KA_LOST) != 0u || lost_here;
    /* A stall stop latches STOP on the node too: judged first, never the
     * panel's own. */
    const bool stall = (ev & PAIR_EV_STALL) != 0u;
    const bool thr_aged = node->thr_aged && !p->last_thr;
    /* A STOP the panel caused: stopped, the STOP flag on the KEEPALIVE, or
     * a stop counted within the settle. */
    const bool ours = local->stopped || node->ka_stop
                      || (p->settle
                          && (uint32_t)(now_ms - p->stop_ms)
                                 < PAIR_SAFE_SETTLE_MS
                          && p->stop_ms == p->settle_ms);
    const bool answered = involved || local->armed || node->accept_free;
    p->stop_told = stopped && (p->stop_told || local->latched || !ours);
    if (stall && answered) {
        error(p, PAIR_ERR_STALL, now_ms, act);
    } else if (stop && !ours && answered) {
        error(p, PAIR_ERR_NODE_STOP, now_ms, act);
    } else if (lost && (involved || (lost_here && node->accept_free))) {
        error(p, PAIR_ERR_NODE_LOST, now_ms, act);
    } else if (((ev & PAIR_EV_IOMCU_LOST) != 0u && involved)
               || (hold && !node->iomcu)) {
        error(p, PAIR_ERR_IOMCU, now_ms, act);
    } else if ((ev & PAIR_EV_ARM_FAILED) != 0u && hold) {
        const uint32_t before = p->errors;
        error(p, PAIR_ERR_ARM_FAILED, now_ms, act);
        if (p->errors != before) {
            p->err_why = node->arm_why;
        }
    } else if (hold && !node_drives(node)) {
        error(p, PAIR_ERR_LEFT, now_ms, act);
    } else if (involved && (node->tripped & (uint16_t)~p->last_tripped) != 0u) {
        error(p, PAIR_ERR_TRIP, now_ms, act);
    } else if ((hold && node->arm == PAIR_NARM_ARMED
                && p->last_arm == PAIR_NARM_ARMED
                && (node->faults & (uint16_t)~p->last_faults) != 0u)
               || (involved && node->pw_state == PAIR_PW_STATE_FAULT
                   && p->last_pw != PAIR_PW_STATE_FAULT)) {
        error(p, PAIR_ERR_FAULT, now_ms, act);
    } else if (p->st == PAIR_ARMED
               && (((p->pw_mask & PAIR_PW_RAIL) != 0u && !node->rail)
                   || (p->pw_mask & PAIR_PW_PORTS & (uint16_t)~node->port_on)
                          != 0u)) {
        error(p, PAIR_ERR_POWER_OFF, now_ms, act);
    } else if (thr_aged && involved) {
        error(p, PAIR_ERR_THR_AGED, now_ms, act);
    }
}

/**
 * @brief The card's wait (3.1 step 3).
 * @param p      The pair.
 * @param local  The local bench.
 * @param node   The node.
 * @param newf   A new frame came.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void step_card(bench_pair_t *p, const pair_local_t *local,
                      const pair_node_t *node, bool newf, uint32_t now_ms,
                      pair_act_t *act)
{
    if (newf && node->up
        && (node->arm == PAIR_NARM_SAFE || node->arm == PAIR_NARM_ASK)) {
        p->seen_safe = true;
    }
    const bool latched = node->panel == PAIR_NPANEL_STOPPED
                         || node->panel == PAIR_NPANEL_LOST;
    if (local->armed || local->arming) {
        act->srv_safe = true;
        (void)refuse(p, PAIR_LOCAL_FIRST, act);
        to_idle(p, now_ms);
    } else if ((uint32_t)(now_ms - p->t) >= PAIR_CARD_MS) {
        /* The deadline first: an ARMED read at or past it is the node
         * arming late, not the card taken. */
        act->srv_safe = true;
        (void)refuse(p, PAIR_CARD_TIMEOUT, act);
        to_idle(p, now_ms);
        p->settle = false;
    } else if (node->up && p->seen_safe && node->arm == PAIR_NARM_ARMED) {
        node_armed(p, local, node, now_ms, act);
    } else if (newf
               && ((node->events & (PAIR_EV_ASK_END | PAIR_EV_ARM_FAILED
                                    | PAIR_EV_STOP | PAIR_EV_KA_LOST)) != 0u
                   || (p->seen_safe && p->card_linked && latched))) {
        act->srv_safe = true;
        refuse_card_end(p, node, act);
        to_idle(p, now_ms);
    } else if (!node->up || !node->win_on
               || node->win_age_ms >= PAIR_WIN_STALE_MS) {
        act->srv_safe = true;
        (void)refuse(p, PAIR_CARD_LOST, act);
        to_idle(p, now_ms);
    }
    if (p->st == PAIR_CARD && newf && node->up
        && node->panel == PAIR_NPANEL_LINKED) {
        p->card_linked = true;
    }
}

/**
 * @brief The run's power: acknowledged, then RUN and the ports on within
 *        PAIR_RUN_MS (4c).
 * @param p      The pair.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void step_power(bench_pair_t *p, const pair_node_t *node,
                       uint32_t now_ms, pair_act_t *act)
{
    if (!p->pw_acked && node->pw_acks != p->pw_acks) {
        p->pw_acked = true;
        p->pw_ack_ms = now_ms;
    }
    if (!p->pw_acked) {
        if ((uint32_t)(now_ms - p->t) >= PAIR_PW_ACK_MS) {
            error(p, PAIR_ERR_RUN_LATE, now_ms, act);
        }
        return;
    }
    if ((uint32_t)(now_ms - p->pw_ack_ms) >= PAIR_RUN_MS) {
        error(p, PAIR_ERR_RUN_LATE, now_ms, act);
        return;
    }
    const uint16_t ports = (uint16_t)(p->pw_want & PAIR_PW_PORTS);
    const bool rail_ok = (p->pw_want & PAIR_PW_RAIL) == 0u
                         || (node->rail
                             && (node->pw_state == PAIR_PW_STATE_RUN
                                 || node->pw_state == PAIR_PW_STATE_NONE));
    if (node->up && rail_ok && (node->port_on & ports) == ports) {
        enter(p, PAIR_ARMED, now_ms);
    }
}

/**
 * @brief A measuring run's channel stream: one late gap rides in
 *        PAIR_LATE_WINDOW_MS, a second is an error (4d).
 * @param p      The pair.
 * @param node   The node.
 * @param now_ms The clock, ms.
 * @param act    The actions.
 */
static void step_gaps(bench_pair_t *p, const pair_node_t *node,
                      uint32_t now_ms, pair_act_t *act)
{
    if (!held(p->st) || !p->need.measure || !node->win_on) {
        p->in_gap = false;
        return;
    }
    const uint32_t steps = node->win_steps == 2u ? 2u : 1u;
    const uint32_t late = 2u * PAIR_WIN_PERIOD_MS * steps + PAIR_WIN_LATE_ADD_MS;
    if (node->win_age_ms < late) {
        p->in_gap = false;
        return;
    }
    if (p->in_gap || node->win_age_ms >= PAIR_WIN_STALE_MS) {
        p->in_gap = true;
        return;
    }
    p->in_gap = true;
    if (p->late_any && (uint32_t)(now_ms - p->late_ms) < PAIR_LATE_WINDOW_MS) {
        error(p, PAIR_ERR_WIN_LATE, now_ms, act);
        return;
    }
    p->late_any = true;
    p->late_ms = now_ms;
    ++p->lates;
}

void bench_pair_step(bench_pair_t *p, const pair_local_t *local,
                     const pair_node_t *node, uint32_t now_ms,
                     pair_act_t *act)
{
    if (act == NULL) {
        return;
    }
    memset(act, 0, sizeof(*act));
    if (p == NULL || local == NULL || node == NULL) {
        return;
    }
    if (!p->init) {
        p->init = true;
        p->stops = local->stops;
        p->frames = node->frames;
        p->last_panel = node->panel;
        p->last_arm = node->arm;
        p->last_live = node->up && node_live(node);
        p->last_tripped = node->tripped;
        p->last_faults = node->faults;
        p->last_pw = node->pw_state;
        p->last_thr = node->thr_aged;
    }
    /* A stop of the panel, counted or standing, ends whatever waits or is
     * held: its SRV_STOP and the KEEPALIVE's STOP flag reach the node
     * (srv_node.h), and every output goes off. */
    const bool stop_new = local->stops != p->stops;
    if (stop_new) {
        p->stops = local->stops;
    }
    if (stop_new || (local->stopped && p->st != PAIR_IDLE)) {
        if (p->st == PAIR_CARD || p->st == PAIR_ACCEPT) {
            act->srv_safe = true;
            p->why = PAIR_CARD_STOP;
        }
        p->pw_mask = 0u;
        to_idle(p, now_ms);
        p->stop_ms = now_ms;
    }
    /* The stop reset: a fault after it is a new one. */
    if (p->was_stopped && !local->stopped) {
        p->episode = false;
    }
    p->was_stopped = local->stopped;
    if (p->lost && !local->stopped && !stop_new
        && (uint32_t)(now_ms - p->settle_ms) >= PAIR_SAFE_SETTLE_MS) {
        p->lost = false;
    }
    const bool newf = node->frames != p->frames;
    p->frames = node->frames;
    if (held(p->st) && !node->up) {
        /* The node controller counts the loss (srv_node_errors()). */
        p->pw_mask = 0u;
        to_idle(p, now_ms);
    }
    if (newf && node->up) {
        judge_frame(p, local, node, now_ms, act);
    }
    switch (p->st) {
    case PAIR_CARD:
        step_card(p, local, node, newf, now_ms, act);
        break;
    case PAIR_LOCAL:
        if (local->armed) {
            all_armed(p, node, now_ms, act);
        } else if (!local->arming) {
            /* The local arm was refused after the node's ARMED: SRV_SAFE
             * in this pass, both SAFE.  SRV_SAFE leaves the node's rail
             * and ports on: what an ARM before switched on goes off. */
            act->srv_safe = true;
            power_off(p, act);
            (void)refuse(p, PAIR_LOCAL_REFUSED, act);
            to_idle(p, now_ms);
        }
        break;
    case PAIR_POWER:
        step_power(p, node, now_ms, act);
        break;
    case PAIR_ACCEPT:
        if (newf && node->up && node->accepted && !node->accept_ask
            && node->panel == PAIR_NPANEL_LINKED) {
            enter(p, PAIR_IDLE, now_ms);
        } else if (newf && (node->events & PAIR_EV_ASK_END) != 0u) {
            refuse_card_end(p, node, act);
            enter(p, PAIR_IDLE, now_ms);
        } else if (!node->up) {
            act->srv_safe = true;
            (void)refuse(p, PAIR_CARD_LOST, act);
            to_idle(p, now_ms);
        } else if ((uint32_t)(now_ms - p->t) >= PAIR_CARD_MS) {
            act->srv_safe = true;
            (void)refuse(p, PAIR_CARD_TIMEOUT, act);
            to_idle(p, now_ms);
        }
        break;
    default:
        break;
    }
    /* 4h: the node ARMED while the pair holds no ARM of it. */
    if (p->settle && (uint32_t)(now_ms - p->settle_ms) >= PAIR_SAFE_SETTLE_MS) {
        p->settle = false;
    }
    if ((p->st == PAIR_IDLE || p->st == PAIR_ACCEPT) && newf
        && node_drives(node) && !p->settle) {
        act->srv_safe = true;
        error(p, PAIR_ERR_UNASKED, now_ms, act);
    }
    step_gaps(p, node, now_ms, act);
    if (newf && node->up) {
        p->last_panel = node->panel;
        p->last_arm = node->arm;
        p->last_live = node_live(node);
        p->last_tripped = node->tripped;
        p->last_faults = node->faults;
        p->last_pw = node->pw_state;
        p->last_thr = node->thr_aged;
    } else if (!node->up) {
        p->stop_told = false;
        p->last_live = false;
        p->last_panel = PAIR_NPANEL_NONE;
    }
    if (p->st == PAIR_IDLE && !p->last_live && !node_drives(node)) {
        p->episode = false;
    }
}

pair_waits_t bench_pair_waits(const bench_pair_t *p,
                              const pair_local_t *local,
                              const pair_node_t *node)
{
    if (p == NULL || local == NULL || node == NULL
        || (local->stopped && p->lost)) {
        return PAIR_WAITS_NONE;
    }
    if (node_drives(node)) {
        return PAIR_WAITS_ARMED;
    }
    return (p->st == PAIR_CARD || p->st == PAIR_ACCEPT
            || (node->up && (node->arm == PAIR_NARM_ASK || node->accept_ask)))
               ? PAIR_WAITS_CARD : PAIR_WAITS_NONE;
}

bool bench_pair_quiet(const bench_pair_t *p, const pair_local_t *local,
                      const pair_node_t *node)
{
    if (p == NULL || local == NULL || node == NULL) {
        return true;
    }
    return !(local->stopped && p->lost)
           && bench_pair_waits(p, local, node) == PAIR_WAITS_NONE
           && !(node->up
                && (node->rail || (node->port_on & PAIR_PW_PORTS) != 0u));
}

pair_chip_t bench_pair_chip(const bench_pair_t *p, const pair_local_t *local,
                            const pair_node_t *node)
{
    if (p == NULL || local == NULL || node == NULL) {
        return PAIR_CHIP_NONE;
    }
    if (local->stopped && p->lost) {
        return PAIR_CHIP_LOST;
    }
    const pair_waits_t waits = bench_pair_waits(p, local, node);
    if (waits == PAIR_WAITS_ARMED) {
        return PAIR_CHIP_NODE;
    }
    /* SAFE with power on comes before a card that waits: what is on stays
     * visible. */
    if (node->up && node->rail) {
        return PAIR_CHIP_RAIL;
    }
    if (waits == PAIR_WAITS_CARD) {
        return PAIR_CHIP_CONFIRM;
    }
    if (node->up && (node->port_on & PAIR_PW_PORTS) != 0u) {
        return PAIR_CHIP_PORT;
    }
    return PAIR_CHIP_NONE;
}

void bench_pair_merge(pair_act_t *into, const pair_act_t *next)
{
    if (into == NULL || next == NULL) {
        return;
    }
    if (next->srv_safe) {
        into->srv_safe = true;
        into->srv_arm = false;
        into->srv_accept = false;
        into->power_on = false;
        into->pw_on = 0u;
    }
    if (next->power_off) {
        into->power_off = true;
        into->pw_off |= next->pw_off;
        into->pw_on &= (uint16_t)~next->pw_off;
        into->power_on = into->pw_on != 0u;
    }
    if (next->srv_arm) {
        into->srv_arm = true;
        into->arm_roles = next->arm_roles;
    }
    if (next->srv_accept) {
        into->srv_accept = true;
    }
    if (next->power_on) {
        into->power_on = true;
        into->pw_on |= next->pw_on;
    }
}

pair_state_t bench_pair_state(const bench_pair_t *p)
{
    return p != NULL ? p->st : PAIR_IDLE;
}

uint32_t bench_pair_errors(const bench_pair_t *p)
{
    return p != NULL ? p->errors : 0u;
}

uint32_t bench_pair_lates(const bench_pair_t *p)
{
    return p != NULL ? p->lates : 0u;
}
