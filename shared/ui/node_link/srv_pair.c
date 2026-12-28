/**
 * @file
 * @brief The servo node's controller seen by the bench's one state
 *        (srv_pair.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "srv_pair.h"
#include "srv_pair_test.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

_Static_assert(PAIR_EV_STOP == RCNODE_SEV_STOP
               && PAIR_EV_KA_LOST == RCNODE_SEV_KA_LOST
               && PAIR_EV_BLE_LOST == RCNODE_SEV_BLE_LOST
               && PAIR_EV_IOMCU_LOST == RCNODE_SEV_IOMCU_LOST
               && PAIR_EV_ARM_FAILED == RCNODE_SEV_ARM_FAILED
               && PAIR_EV_ARMED == RCNODE_SEV_ARMED
               && PAIR_EV_ASK_END == RCNODE_SEV_ASK_END
               && PAIR_EV_STALL == RCNODE_SEV_STALL,
               "the pair reads the frame's events as they are");
_Static_assert(PAIR_PW_PORTS == RCNODE_SPT_PORTS,
               "the pair's ports are the node's");
_Static_assert(PAIR_PW_STATE_NONE == RCNODE_SPS_NONE,
               "the pair reads the rail packet's STATE as it is");

/**
 * @brief The frame's arm field as the pair reads it.
 * @param arm RCNODE_SRV_*.  @return pair_narm_t.
 */
static uint8_t narm(uint8_t arm)
{
    switch (arm) {
    case RCNODE_SRV_SAFE:      return PAIR_NARM_SAFE;
    case RCNODE_SRV_ARM_ASK:   return PAIR_NARM_ASK;
    case RCNODE_SRV_ARMED:     return PAIR_NARM_ARMED;
    default:                   return PAIR_NARM_SWITCHING;
    }
}

/**
 * @brief The frame's panel field as the pair reads it.
 * @param panel RCNODE_SRV_*.  @return pair_npanel_t.
 */
static uint8_t npanel(uint8_t panel)
{
    switch (panel) {
    case RCNODE_SRV_LINKED:  return PAIR_NPANEL_LINKED;
    case RCNODE_SRV_LOST:    return PAIR_NPANEL_LOST;
    case RCNODE_SRV_STOPPED: return PAIR_NPANEL_STOPPED;
    default:                 return PAIR_NPANEL_NONE;
    }
}

void srv_pair_node(srv_node_t *c, uint32_t now_ms, pair_node_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->win_age_ms = UINT32_MAX;
    out->pw_state = PAIR_PW_STATE_NONE;
    if (c == NULL) {
        return;
    }
    out->events = srv_node_take_events(c);
    out->frames = c->frames;
    out->pw_acks = c->on_acks;
    out->up = srv_node_link(c, now_ms) == SRV_LINK_UP;
    out->win_on = c->win_st == SRV_WINS_ON;
    out->win_steps = c->win_sent == 2u ? 2u : 1u;
    out->win_age_ms = srv_win_age(&c->wm, now_ms);
    out->bonded = c->bonded;
    out->off_late = srv_node_off_late(c) != 0u;
    if (!out->up) {
        return;
    }
    const rcnode_srv_t *f = &c->frame;
    out->panel = npanel(f->panel);
    out->arm = narm(f->arm);
    out->arm_why = f->arm_why;
    out->iomcu = (f->flags & RCNODE_SF_IOMCU) != 0u
                 && (f->flags & RCNODE_SF_IOMCU_LOST) == 0u;
    out->accepted = (f->flags & RCNODE_SF_ACCEPTED) != 0u;
    out->accept_ask = (f->flags & RCNODE_SF_ACCEPT_ASK) != 0u;
    out->accept_free = (f->flags & RCNODE_SF_RUN_FREE) != 0u;
    out->ka_stop = (f->flags & RCNODE_SF_KA_STOP) != 0u;
    out->rail = (f->flags & RCNODE_SF_RAIL) != 0u;
    out->board = f->board;
    out->faults = f->faults;
    out->hb_known = (f->flags & RCNODE_SF_HB_KNOWN) != 0u;
    out->hb_seen = out->hb_known && (f->flags & RCNODE_SF_HB_SEEN) != 0u;
    out->tripped = f->tripped;
    out->port_on = (uint16_t)(f->port_on & RCNODE_SPT_PORTS);
    out->thr_aged = (f->flags & RCNODE_SF_THR_AGED) != 0u;
    /* The rail packet's set point and STATE, while it is current. */
    if (c->have_pw && (uint32_t)(now_ms - c->pw_ms) < SRV_STALE_MS) {
        out->set_mv = c->pw.set_mv;
        out->pw_state = c->pw.state;
    }
}

void srv_pair_take(srv_node_t *c, srv_pair_seen_t *seen, srv_pair_asks_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (c == NULL || seen == NULL) {
        return;
    }
    if (!seen->init) {
        seen->init = true;
        seen->arm = c->arm_asks;
        seen->safe = c->safe_asks;
        seen->accept = c->accept_asks;
        c->arm_due = false;
        c->accept_due = false;
        return;
    }
    if (c->arm_asks != seen->arm) {
        seen->arm = c->arm_asks;
        c->arm_due = false;      /* the pair sends it, or not */
        out->arm = true;
        out->arm_roles = c->arm_roles;
        out->board4 = c->arm_board4;
    }
    if (c->accept_asks != seen->accept) {
        seen->accept = c->accept_asks;
        c->accept_due = false;
        out->accept = true;
    }
    if (c->safe_asks != seen->safe) {
        seen->safe = c->safe_asks;
        out->safe = true;
    }
}

void srv_pair_ask_need(const srv_pair_asks_t *asks, pair_need_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->node_roles = (uint16_t)SRV_ARM_ALL;
    if (asks != NULL && asks->arm_roles != 0u) {
        out->node_roles = asks->arm_roles;
        out->board4 = asks->board4;
    }
}

/**
 * @brief The power writes of @p mask, on or off.
 * @param c The controller.  @param mask PAIR_PW_RAIL and port bits.
 * @param on ON or OFF.
 */
static void power(srv_node_t *c, uint16_t mask, bool on)
{
    if ((mask & PAIR_PW_RAIL) != 0u) {
        (void)srv_node_rail(c, on);
    }
    for (unsigned k = 0u; k < RCNODE_SRV_CH; ++k) {
        if ((mask & (1u << k)) != 0u) {
            (void)srv_node_port(c, k, on);
        }
    }
}

void srv_pair_own(srv_node_t *c, srv_pair_seen_t *seen, const pair_act_t *act,
                  bool safe_asked, uint32_t now_ms)
{
    if (c == NULL || seen == NULL || act == NULL) {
        return;
    }
    pair_act_t keep = *act;
    if (safe_asked) {
        /* A SAFE asked since the batch was made drops its ARM, ACCEPT and
         * ON (bench_pair_merge()'s rule); the pair hears of it next. */
        const pair_act_t safe = { .srv_safe = true };
        bench_pair_merge(&keep, &safe);
        keep.srv_safe = act->srv_safe;
    }
    const pair_act_t *use = &keep;
    if (use->srv_safe) {
        (void)srv_node_safe(c);
    }
    if (use->power_off) {
        power(c, use->pw_off, false);
    }
    if (use->srv_arm) {
        (void)srv_node_pair_card(c, SRV_PAIR_ARM, use->arm_roles, now_ms);
    }
    if (use->srv_accept) {
        (void)srv_node_pair_card(c, SRV_PAIR_ACCEPT, 0u, now_ms);
    }
    if (use->power_on) {
        power(c, use->pw_on, true);
    }
    seen->arm = c->arm_asks;
    seen->safe = c->safe_asks;
    seen->accept = c->accept_asks;
}

ui_text_id_t srv_pair_far_stop_text(bool node_live)
{
    return node_live ? TX_ALERT_COPRO_DISARMED_NODE : TX_ALERT_COPRO_DISARMED;
}

bool srv_pair_node_live(const pair_node_t *node, uint8_t pair_st)
{
    if (node == NULL) {
        return false;
    }
    const bool pair_arm = pair_st == (uint8_t)PAIR_CARD
                          || pair_st == (uint8_t)PAIR_LOCAL
                          || pair_st == (uint8_t)PAIR_POWER
                          || pair_st == (uint8_t)PAIR_ARMED;
    const bool frame_arm = node->up && node->arm != (uint8_t)PAIR_NARM_SAFE;
    return pair_arm || frame_arm;
}

ui_text_id_t srv_pair_why_text(pair_why_t why)
{
    switch (why) {
    case PAIR_BUSY:          return TX_PAIR_BUSY;
    case PAIR_NO_NODE:       return TX_SNODE_ARM_NO_NODE;
    case PAIR_NO_STREAM:     return TX_PAIR_NO_STREAM;
    case PAIR_NO_IOMCU:      return TX_PAIR_NO_IOMCU;
    case PAIR_BOARD:         return TX_PAIR_BOARD;
    case PAIR_STOPPED:       return TX_SNODE_ARM_STOPPED;
    case PAIR_LOCAL_FIRST:   return TX_PAIR_LOCAL_FIRST;
    case PAIR_RAIL_MV:       return TX_PAIR_RAIL_MV;
    case PAIR_NONE:          return TX_PAIR_NONE;
    case PAIR_CARD_END:
    case PAIR_CARD_TIMEOUT:  return TX_SNODE_ASK_ENDED;
    case PAIR_CARD_LOST:     return TX_PAIR_CARD_LOST;
    case PAIR_LOCAL_REFUSED: return TX_PAIR_LOCAL_REFUSED;
    case PAIR_OFF_LATE:      return TX_SNODE_ARM_OFF_LATE;
    case PAIR_OK:
    case PAIR_WAITING:
    case PAIR_CARD_STOP:
    default:                 return TX_COUNT;
    }
}

ui_text_id_t srv_pair_err_text(pair_err_t err)
{
    switch (err) {
    case PAIR_ERR_NODE_STOP:  return TX_PAIR_ERR_STOP;
    case PAIR_ERR_NODE_LOST:  return TX_PAIR_ERR_LOST;
    case PAIR_ERR_IOMCU:      return TX_PAIR_ERR_IOMCU;
    case PAIR_ERR_ARM_FAILED: return TX_PAIR_ERR_ARM_FAILED;
    case PAIR_ERR_LEFT:       return TX_PAIR_ERR_LEFT;
    case PAIR_ERR_UNASKED:    return TX_PAIR_ERR_UNASKED;
    case PAIR_ERR_TRIP:       return TX_PAIR_ERR_TRIP;
    case PAIR_ERR_FAULT:      return TX_PAIR_ERR_FAULT;
    case PAIR_ERR_POWER_OFF:  return TX_PAIR_ERR_POWER_OFF;
    case PAIR_ERR_RUN_LATE:   return TX_PAIR_ERR_RUN_LATE;
    case PAIR_ERR_WIN_LATE:   return TX_PAIR_ERR_WIN_LATE;
    case PAIR_ERR_STALL:      return TX_PAIR_ERR_STALL;
    case PAIR_ERR_THR_AGED:   return TX_PAIR_ERR_THR_AGED;
    case PAIR_ERR_NONE:
    default:                  return TX_ALERT_SRV_LOST;
    }
}

/**
 * @brief The text of a failed ARM's reason.
 * @param why The frame's arm_why.
 * @return TX_PAIR_ERR_ARM_*, or TX_COUNT for 0 and a code past the last.
 */
static ui_text_id_t arm_why_text(uint8_t why)
{
    switch (why) {
    case RCNODE_ARMWHY_NO_PANEL: return TX_PAIR_ERR_ARM_NO_PANEL;
    case RCNODE_ARMWHY_STOP:     return TX_PAIR_ERR_ARM_STOP;
    case RCNODE_ARMWHY_NO_IOMCU: return TX_PAIR_ERR_ARM_NO_IOMCU;
    case RCNODE_ARMWHY_ROLES:    return TX_PAIR_ERR_ARM_ROLES;
    case RCNODE_ARMWHY_OFF_OWED: return TX_PAIR_ERR_ARM_OFF_OWED;
    case RCNODE_ARMWHY_BUSY:     return TX_PAIR_ERR_ARM_BUSY;
    case RCNODE_ARMWHY_WAIT:     return TX_PAIR_ERR_ARM_WAIT;
    case RCNODE_ARMWHY_NACK:     return TX_PAIR_ERR_ARM_NACK;
    case RCNODE_ARMWHY_GRANT:    return TX_PAIR_ERR_ARM_GRANT;
    default:                     return TX_COUNT;
    }
}

ui_text_id_t srv_pair_err_text_why(pair_err_t err, uint8_t why)
{
    if (err != PAIR_ERR_ARM_FAILED) {
        return srv_pair_err_text(err);
    }
    switch (why) {
    case RCNODE_ARMWHY_STOP:
    case RCNODE_ARMWHY_NO_IOMCU:
    case RCNODE_ARMWHY_ROLES:
    case RCNODE_ARMWHY_NACK:
        return arm_why_text(why);
    default:
        /* The other reasons' texts ask for the next ARM, which an error
         * refuses: it latched the panel's STOP (error_sites_remote()). */
        return srv_pair_err_text(err);
    }
}

ui_text_id_t srv_pair_why_text_arm(pair_why_t why, uint8_t arm_why)
{
    const ui_text_id_t t = why == PAIR_CARD_END ? arm_why_text(arm_why) : TX_COUNT;
    return t != TX_COUNT ? t : srv_pair_why_text(why);
}

srv_err_t srv_err_pick(srv_errs_t *seen, const srv_errs_t *is)
{
    if (seen == NULL || is == NULL) {
        return SRV_ERR_LOST;
    }
    const srv_errs_t was = *seen;
    *seen = *is;
    return is->offs_late != was.offs_late ? SRV_ERR_OFF_LATE
           : is->tunnel != was.tunnel     ? SRV_ERR_TUNNEL
           : is->cmd_gaps != was.cmd_gaps ? SRV_ERR_CMD
           : is->motor != was.motor       ? SRV_ERR_MOTOR
           : is->runs != was.runs         ? SRV_ERR_RUN
           : is->offs != was.offs         ? SRV_ERR_OFF
                                          : SRV_ERR_LOST;
}

void srv_off_late_line(char *out, size_t n, uint16_t what)
{
    if (out == NULL || n == 0u) {
        return;
    }
    if ((what & RCNODE_SPT_RAIL) != 0u) {
        /* Every port is behind the rail. */
        snprintf(out, n, "%s", TR(ALERT_SRV_OFF_LATE_RAIL));
        return;
    }
    char name[3u * RCNODE_SRV_CH + 1u] = "";
    size_t at = 0u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        if ((what & (1u << k)) == 0u) {
            continue;
        }
        unsigned end = k;
        while (end + 1u < RCNODE_SRV_CH && (what & (1u << (end + 1u))) != 0u) {
            ++end;
        }
        const char *sep = at != 0u ? " " : "";
        const int w = end > k + 1u
                          ? snprintf(name + at, sizeof(name) - at, "%sS%u-S%u",
                                     sep, k + 1u, end + 1u)
                          : snprintf(name + at, sizeof(name) - at, "%sS%u",
                                     sep, k + 1u);
        at += w > 0 ? (size_t)w : 0u;
        k = end > k + 1u ? end : k;
    }
    snprintf(out, n, TR(ALERT_SRV_OFF_LATE), name);
}
