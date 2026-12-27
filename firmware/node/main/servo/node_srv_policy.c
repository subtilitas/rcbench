/**
 * @file
 * @brief The servo node's safety decisions (node_srv_policy.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_policy.h"

#include <string.h>

#include "heartbeat.h"
#include "link_pages_control.h"
#include "link_pages_status.h"
#include "mstime.h"

/**
 * @brief Whether @p ms have passed from @p then_ms to @p now_ms.  A stamp
 *        up to NODE_SRV_AHEAD_MS after @p now_ms is age 0: a THROTTLE or a
 *        KEEPALIVE posted after the caller read its clock is fresh, not
 *        2^32ms old.  Otherwise mstime_elapsed(), wrap-safe.
 * @param now_ms  The clock, ms.
 * @param then_ms The stamp, ms.
 * @param ms      The age asked about.
 * @return true when the stamp is @p ms or more old.
 */
static bool aged(uint32_t now_ms, uint32_t then_ms, uint32_t ms)
{
    const uint32_t ahead = then_ms - now_ms;
    if (ahead != 0u && ahead <= NODE_SRV_AHEAD_MS) {
        return false;
    }
    return mstime_elapsed(now_ms, then_ms, ms);
}

/**
 * @brief Whether an ARM value is one the IOmcu takes: LINK_ARM_ALL, or a
 *        non-empty set of LINK_ARM_ROLES.
 * @param roles The value.
 * @return true when an ARM value is one the IOmcu takes.
 */
static bool roles_valid(uint16_t roles)
{
    if (roles == LINK_ARM_ALL) {
        return true;
    }
    return roles != 0u && (roles & (uint16_t)~LINK_ARM_ROLES) == 0u;
}

/**
 * @brief SAFE: no switch to ARMED, no throttle.  CONTROL's ARM 0 is owed at
 *        once while the Core2350B may hold a non-zero ARM
 *        (node_srv_pol_step()'s ctl_now).
 * @param p The state.
 */
static void disarm(node_srv_pol_t *p)
{
    p->arm = NODE_SRV_SAFE;
    p->thr_seen = false;
    p->thr = 0u;
}

/**
 * @brief Owe the all-off writes again, with a new generation.
 * @param p The state.
 */
static void owe_off(node_srv_pol_t *p)
{
    p->off_owed = true;
    ++p->off_gen;
}

/**
 * @brief A latch: SAFE, the all-off writes, no heartbeat until an ARM.
 * @param p    The state.
 * @param kind NODE_SRV_PANEL_LOST or NODE_SRV_STOPPED.
 * @param ev   The event to report, NODE_SRV_EV_*.
 */
static void latch(node_srv_pol_t *p, node_srv_panel_t kind, uint8_t ev)
{
    disarm(p);
    if (p->panel != kind) {
        p->events |= ev;
        owe_off(p);
    }
    p->panel = kind;
}

void node_srv_pol_init(node_srv_pol_t *p, uint32_t now_ms)
{
    memset(p, 0, sizeof *p);
    p->panel = NODE_SRV_STANDALONE;
    p->arm = NODE_SRV_SAFE;
    p->answer_ms = now_ms;
    p->off_owed = true;
}

void node_srv_pol_stop(node_srv_pol_t *p, uint32_t now_ms)
{
    (void)now_ms;
    latch(p, NODE_SRV_STOPPED, NODE_SRV_EV_STOP);
    p->stop_here = false;
}

void node_srv_pol_stop_here(node_srv_pol_t *p)
{
    p->stop_here = true;
    p->events |= NODE_SRV_EV_STOP;      /* also a second one while STOPPED */
}

void node_srv_pol_stall(node_srv_pol_t *p)
{
    /* A protection: every output off again, even on a latched link. */
    disarm(p);
    owe_off(p);
    p->panel = NODE_SRV_STOPPED;
    p->stop_here = true;
    p->events |= NODE_SRV_EV_STALL;
}

void node_srv_pol_accept(node_srv_pol_t *p)
{
    p->accepted = true;     /* the link, never the card: p->card stays */
}

void node_srv_pol_card_lost(node_srv_pol_t *p)
{
    p->card = false;
}

void node_srv_pol_keepalive(node_srv_pol_t *p, uint32_t now_ms, bool stop)
{
    p->ka_seen = true;
    p->ka_ms = now_ms;
    p->ka_stop = stop;
    if (stop) {
        node_srv_pol_stop(p, now_ms);
    } else if (p->panel == NODE_SRV_STANDALONE) {
        p->panel = NODE_SRV_LINKED;
    }
}

void node_srv_pol_ble(node_srv_pol_t *p, uint32_t now_ms, bool up)
{
    (void)now_ms;
    if (!up && p->ble && p->panel == NODE_SRV_LINKED) {
        latch(p, NODE_SRV_PANEL_LOST, NODE_SRV_EV_BLE_LOST);
    }
    if (!up) {
        /* A KEEPALIVE from before the disconnect proves nothing after it,
         * and the next central is a stranger until its ARM is held. */
        p->ka_seen = false;
        p->accepted = false;
        p->card = false;
        p->thr_aged = false;
    }
    p->ble = up;
}

void node_srv_pol_thr_age(node_srv_pol_t *p, uint32_t now_ms)
{
    /* The zero holds until a THROTTLE of 0 arrives, so a radio gap under
     * T_ka never restores the old value in one step. */
    if (p->arm == NODE_SRV_ARMED && p->thr_seen && !p->thr_aged
        && aged(now_ms, p->thr_ms, NODE_SRV_THR_MS)) {
        p->thr_aged = true;
    }
}

void node_srv_pol_thr_shut(node_srv_pol_t *p, bool shut)
{
    if (shut) {
        p->thr = 0u;
    } else if (p->thr_shut) {
        /* Also over an ARM of the roles that stand, which resets nothing. */
        p->thr = 0u;
        p->thr_seen = false;
    }
    p->thr_shut = shut;
}

void node_srv_pol_throttle(node_srv_pol_t *p, uint32_t now_ms, uint16_t value)
{
    if (p->arm != NODE_SRV_ARMED
        || ((p->thr_aged || !p->thr_seen) && value != 0u)) {
        return;
    }
    p->thr_aged = false;
    if (p->thr_shut) {
        value = 0u;
    }
    p->thr = value > LINK_THROTTLE_MAX ? (uint16_t)LINK_THROTTLE_MAX : value;
    p->thr_ms = now_ms;
    p->thr_seen = true;
}

void node_srv_pol_off(node_srv_pol_t *p)
{
    disarm(p);
    owe_off(p);
}

const char *node_srv_arm_why_name(uint8_t why)
{
    static const char *const k_name[] = {
        "none",
        "no panel link or no KEEPALIVE",
        "STOP flag on the KEEPALIVE",
        "IOmcu not answering or not taken",
        "roles not allowed",
        "all-off writes owed",
        "another ARM waits or runs",
        "ARM wait timed out",
        "IOmcu refused the arming frame",
        "no grant for this run, port or voltage",
    };
    return why < sizeof k_name / sizeof k_name[0] ? k_name[why] : "unknown";
}

void node_srv_pol_arm_asked(node_srv_pol_t *p)
{
    p->arm_why = (uint8_t)NODE_SRV_ARM_OK;
}

void node_srv_pol_arm_failed(node_srv_pol_t *p, node_srv_arm_why_t why)
{
    if (why != NODE_SRV_ARM_OK) {
        p->arm_why = (uint8_t)why;
    }
}

node_srv_arm_why_t node_srv_pol_arm(node_srv_pol_t *p, uint32_t now_ms,
                                    uint16_t roles)
{
    node_srv_pol_arm_asked(p);
    if (!roles_valid(roles)) {
        return NODE_SRV_ARM_ROLES;
    }
    if (!p->ble || !p->ka_seen || aged(now_ms, p->ka_ms, NODE_SRV_KA_MS)) {
        return NODE_SRV_ARM_NO_PANEL;
    }
    if (p->ka_stop) {
        return NODE_SRV_ARM_STOP;
    }
    if (!p->answered || p->iomcu_lost || !p->identity_ok
        || aged(now_ms, p->answer_ms, NODE_SRV_IOMCU_MS)) {
        return NODE_SRV_ARM_NO_IOMCU;
    }
    if (p->arm == NODE_SRV_ARMED) {
        if (roles != p->roles) {
            return NODE_SRV_ARM_BUSY;
        }
        /* A central that holds the card over a running ARM (kept by the
         * console's keepalive after the last central left) takes it on. */
        p->accepted = true;
        p->card = true;
        return NODE_SRV_ARM_OK;
    }
    if (p->arm != NODE_SRV_SAFE) {
        return NODE_SRV_ARM_BUSY;
    }
    if (p->off_owed) {
        return NODE_SRV_ARM_OFF_OWED;
    }
    p->panel = NODE_SRV_LINKED;
    p->stop_here = false;
    p->accepted = true;
    p->card = true;         /* the card's hold, or a bonded central in APP MODE */
    p->arm = NODE_SRV_ARM_WAIT;
    p->arm_ms = now_ms;
    p->roles = roles;
    p->thr_seen = false;
    p->thr = 0u;
    p->thr_aged = false;
    return NODE_SRV_ARM_OK;
}

node_srv_arm_why_t node_srv_pol_accept_card(node_srv_pol_t *p, uint32_t now_ms)
{
    node_srv_pol_arm_asked(p);
    if (!p->ble || !p->ka_seen || aged(now_ms, p->ka_ms, NODE_SRV_KA_MS)) {
        return NODE_SRV_ARM_NO_PANEL;
    }
    if (p->ka_stop) {
        return NODE_SRV_ARM_STOP;
    }
    if (!p->answered || p->iomcu_lost || !p->identity_ok
        || aged(now_ms, p->answer_ms, NODE_SRV_IOMCU_MS)) {
        return NODE_SRV_ARM_NO_IOMCU;
    }
    if (p->off_owed) {
        return NODE_SRV_ARM_OFF_OWED;
    }
    p->panel = NODE_SRV_LINKED;
    p->stop_here = false;
    p->accepted = true;
    p->card = true;         /* the card's hold, or a bond in APP MODE */
    return NODE_SRV_ARM_OK;
}

void node_srv_pol_safe(node_srv_pol_t *p)
{
    disarm(p);
}

void node_srv_pol_answer(node_srv_pol_t *p, uint32_t now_ms)
{
    p->answered = true;
    p->answer_ms = now_ms;
    p->iomcu_lost = false;
    p->run_done = false;
}

bool node_srv_pol_identity(node_srv_pol_t *p, uint16_t major, uint16_t minor,
                           uint16_t hardware)
{
    p->identity_ok = major == NODE_SRV_PROTO_MAJOR
                     && minor >= NODE_SRV_PROTO_MINOR
                     && (hardware == NODE_SRV_IOMCU_BOARD
                         || hardware == NODE_SRV_IOMCU_BOARD_RSN9);
    if (!p->identity_ok && p->arm != NODE_SRV_SAFE) {
        disarm(p);
        owe_off(p);
    }
    return p->identity_ok;
}

void node_srv_pol_status(node_srv_pol_t *p, uint32_t now_ms, uint16_t faults)
{
    p->faults = faults;
    if (p->arm == NODE_SRV_ARM_WAIT
        && aged(now_ms, p->arm_ms, HEARTBEAT_SETTLE_MS)
        && !aged(now_ms, p->arm_ms, NODE_SRV_ARM_WAIT_MS)
        && (faults & (uint16_t)LINK_FAULT_HEARTBEAT) == 0u) {
        p->arm = NODE_SRV_ARM_WRITE;
    }
}

void node_srv_pol_off_done(node_srv_pol_t *p, uint8_t gen)
{
    if (gen == p->off_gen) {
        p->off_owed = false;
    }
}

void node_srv_pol_ctl_sent(node_srv_pol_t *p, uint16_t arm, uint16_t throttle)
{
    /* Sent is maybe taken: the higher of the two may be in force. */
    if (arm != 0u) {
        p->force_arm = arm;
    }
    if (throttle > p->force_thr) {
        p->force_thr = throttle;
    }
}

void node_srv_pol_ctl_done(node_srv_pol_t *p, uint16_t arm, uint16_t throttle)
{
    p->force_arm = arm;
    p->force_thr = throttle;
}

void node_srv_pol_arm_done(node_srv_pol_t *p, uint32_t now_ms, bool taken)
{
    (void)now_ms;
    if (p->arm != NODE_SRV_ARM_WRITE) {
        /* A STOP, a loss or a SAFE came while CLEAR and the arming frame
         * were on their way; the all-off writes or CONTROL's ARM 0 follow. */
        return;
    }
    if (taken) {
        p->arm = NODE_SRV_ARMED;
        p->events |= NODE_SRV_EV_ARMED;
    } else {
        disarm(p);
        p->events |= NODE_SRV_EV_ARM_FAILED;
        p->arm_why = (uint8_t)NODE_SRV_ARM_NACK;
    }
}

void node_srv_pol_refused(node_srv_pol_t *p)
{
    if (p->arm == NODE_SRV_ARMED) {
        disarm(p);
        owe_off(p);
        p->events |= NODE_SRV_EV_ARM_FAILED;
        p->arm_why = (uint8_t)NODE_SRV_ARM_NACK;
    }
}

void node_srv_pol_off_refused(node_srv_pol_t *p)
{
    disarm(p);
    owe_off(p);
}

void node_srv_pol_step(node_srv_pol_t *p, uint32_t now_ms, node_srv_out_t *out)
{
    memset(out, 0, sizeof *out);
    if (p->panel == NODE_SRV_LINKED && p->ka_seen
        && aged(now_ms, p->ka_ms, NODE_SRV_KA_MS)) {
        latch(p, NODE_SRV_PANEL_LOST, NODE_SRV_EV_KA_LOST);
    }
    if (!p->iomcu_lost && aged(now_ms, p->answer_ms, NODE_SRV_IOMCU_MS)) {
        p->iomcu_lost = true;
        p->identity_ok = false;
        p->events |= NODE_SRV_EV_IOMCU_LOST;
        disarm(p);
        owe_off(p);
    }
    if (!p->run_done && aged(now_ms, p->answer_ms, NODE_SRV_RUN_MS)) {
        p->run_done = true;
        out->run_pulse = true;
    }
    if (p->arm == NODE_SRV_ARM_WAIT
        && aged(now_ms, p->arm_ms, NODE_SRV_ARM_WAIT_MS)) {
        disarm(p);
        p->events |= NODE_SRV_EV_ARM_FAILED;
        p->arm_why = (uint8_t)NODE_SRV_ARM_WAIT_OUT;
    }
    out->beat = p->panel == NODE_SRV_LINKED && p->ble && p->accepted
                && p->ka_seen && !p->ka_stop && p->answered && !p->iomcu_lost
                && p->identity_ok;
    if (!out->beat && p->arm != NODE_SRV_SAFE) {
        /* Every path that ends the beat disarms on its own; this holds the
         * rule for one that does not. */
        disarm(p);
        owe_off(p);
    }
    out->off = p->off_owed;
    out->off_gen = p->off_gen;
    out->arm_write = p->arm == NODE_SRV_ARM_WRITE;
    if (p->arm == NODE_SRV_ARMED) {
        out->arm = p->roles;
        node_srv_pol_thr_age(p, now_ms);
        if (p->thr_seen && !p->thr_aged) {
            out->throttle = p->thr;
        }
    }
    /* Derived, not flagged: whatever path stopped the bench or the motor,
     * the difference between what the Core2350B may hold and what the
     * policy wants says CONTROL is owed now. */
    out->ctl_now = (out->arm == 0u && p->force_arm != 0u)
                   || (out->throttle == 0u && p->force_thr != 0u);
    out->status_fast = p->faults != 0u || p->arm == NODE_SRV_ARM_WAIT;
}

/**
 * @brief The screen's ON gate without the KEEPALIVE's age, which
 *        node_srv_pol_step() turns into the PANEL LOST latch.
 * @param p The state.
 * @return NODE_SRV_PW_OK, or why not.
 */
static node_srv_pw_why_t pw_gate(const node_srv_pol_t *p)
{
    if (p->panel == NODE_SRV_STOPPED || p->ka_stop) {
        return NODE_SRV_PW_STOP;
    }
    if (p->panel != NODE_SRV_LINKED || !p->ble || !p->accepted || !p->ka_seen) {
        return NODE_SRV_PW_NO_PANEL;
    }
    if (!p->answered || p->iomcu_lost || !p->identity_ok) {
        return NODE_SRV_PW_NO_IOMCU;
    }
    return p->off_owed ? NODE_SRV_PW_OFF_OWED : NODE_SRV_PW_OK;
}

node_srv_pw_why_t node_srv_pol_power_on(const node_srv_pol_t *p, uint32_t now_ms)
{
    const node_srv_pw_why_t why = pw_gate(p);
    if (why == NODE_SRV_PW_OK && aged(now_ms, p->ka_ms, NODE_SRV_KA_MS)) {
        return NODE_SRV_PW_NO_PANEL;
    }
    if (why == NODE_SRV_PW_OK && aged(now_ms, p->answer_ms, NODE_SRV_IOMCU_MS)) {
        return NODE_SRV_PW_NO_IOMCU;
    }
    return why;
}

void node_srv_pol_pw_off(node_srv_pol_t *p)
{
    p->pw_off = true;
}

void node_srv_pol_pw_off_done(node_srv_pol_t *p)
{
    p->pw_off = false;
}

bool node_srv_pol_keep(const node_srv_pol_t *p, const node_srv_out_t *out,
                       node_srv_x_t kind, uint16_t arm, uint16_t throttle)
{
    if (kind == NODE_SRV_X_OFF) {
        return true;
    }
    if (out->off || p->off_owed) {
        return false;
    }
    if (kind == NODE_SRV_X_ARMING) {
        return p->arm == NODE_SRV_ARM_WRITE;
    }
    if (kind == NODE_SRV_X_POWER) {
        /* An OFF from the screen pressed while an ON is on its way ends it:
         * the OFF goes next. */
        return pw_gate(p) == NODE_SRV_PW_OK && !p->pw_off;
    }
    if (kind == NODE_SRV_X_PW_OFF || kind == NODE_SRV_X_PW_READ) {
        return !out->ctl_now;
    }
    if (kind == NODE_SRV_X_CONTROL) {
        /* A write that asks for more than the policy wants now ends: a
         * non-zero ARM other than the one wanted, a non-zero THROTTLE once
         * the policy wants 0. */
        return (arm == 0u || arm == out->arm)
               && (throttle == 0u || out->throttle != 0u);
    }
    /* A read waits for nothing the bench needs: CONTROL owed now and the
     * screen's OFF go first. */
    return !out->ctl_now && !p->pw_off;
}

uint8_t node_srv_pol_events(node_srv_pol_t *p)
{
    const uint8_t ev = p->events;
    p->events = 0u;
    return ev;
}
