/**
 * @file
 * @brief The SERVO screen's runs on a servo node port; see
 *        servo_node_link.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_node_link.h"
#include "servo_node_link_test.h"

#include <string.h>

#include "link_pages_control.h"
#include "rcnode.h"
#include "srv_win.h"
#include "touch_loss.h"

/** @brief The output's span in thousandths of a unit: 1,000 units. */
#define SNL_SPAN_MU 1000000

void snl_init(snl_t *l)
{
    if (l != NULL) {
        memset(l, 0, sizeof(*l));
    }
}

uint16_t snl_us_to_cmd(uint16_t us, uint16_t min_us, uint16_t max_us)
{
    if (max_us <= min_us) {
        return (uint16_t)(RCNODE_CMD_MAX / 2u);
    }
    if (us <= min_us) {
        return 0u;
    }
    if (us >= max_us) {
        return (uint16_t)RCNODE_CMD_MAX;
    }
    const uint32_t span = (uint32_t)max_us - min_us;
    const uint32_t at = (uint32_t)us - min_us;
    return (uint16_t)((at * RCNODE_CMD_MAX + span / 2u) / span);
}

bool snl_sweep_too_fast(uint16_t mhz)
{
    return mhz > SNL_SWEEP_MHZ_MAX;
}

void snl_set_range(snl_t *l, const snl_range_t *r)
{
    /* A programming port keeps the range it was set up with. */
    if (l == NULL || (l->pport != 0u && l->st != (uint8_t)SNL_IDLE)) {
        return;
    }
    if (r == NULL || !r->ok || r->max_us <= r->min_us) {
        memset(&l->range, 0, sizeof(l->range));
        return;
    }
    l->range = *r;
}

snl_state_t snl_state(const snl_t *l)
{
    return l != NULL ? (snl_state_t)l->st : SNL_IDLE;
}

/**
 * @brief The profile's range the output is counted in: the command's, else
 *        the node channel's.
 * @param l The session.  @param lo Receives its low end.
 * @param hi Receives its high end.
 */
static void profile(const snl_t *l, uint16_t *lo, uint16_t *hi)
{
    if (l->cmd_max_us > l->cmd_min_us) {
        *lo = l->cmd_min_us;
        *hi = l->cmd_max_us;
    } else {
        *lo = l->range.min_us;
        *hi = l->range.max_us;
    }
}

/**
 * @brief The output as a pulse.
 * @param l The session.  @return The pulse, µs.
 */
static uint16_t output_us(const snl_t *l)
{
    uint16_t lo;
    uint16_t hi;
    profile(l, &lo, &hi);
    const int64_t span = (int64_t)hi - (int64_t)lo;
    const int64_t us = (int64_t)lo
                       + ((int64_t)l->at_mu * span + SNL_SPAN_MU / 2)
                             / SNL_SPAN_MU;
    return (uint16_t)us;
}

uint16_t snl_output(const snl_t *l)
{
    if (l == NULL || !l->range.ok || !l->at_set
        || l->drv == (uint8_t)SNL_DRV_REST) {
        return (uint16_t)RCNODE_CMD_NONE;
    }
    return snl_us_to_cmd(output_us(l), l->range.min_us, l->range.max_us);
}

/**
 * @brief End the session: no CMD goes after it, the one the controller
 *        still holds for its writer included.
 * @param l The session.  @param c The controller; NULL has none to drop.
 * @param why How it ended.
 */
static void end(snl_t *l, srv_node_t *c, snl_end_t why)
{
    srv_node_cmd_drop(c);
    if (l->st == (uint8_t)SNL_ASKED) {
        l->refused = l->ask;
        ++l->refusals;
    }
    l->st = (uint8_t)SNL_IDLE;
    l->prep = false;
    l->end = (uint8_t)why;
    l->drv = (uint8_t)SNL_DRV_REST;
    l->at_set = false;
    l->sent_any = false;
    sweep_stop(&l->sw);
}

/**
 * @brief SAFE to the node, and the session ends.
 * @param l The session.  @param c The controller.  @param why How it ended.
 */
static void safe_end(snl_t *l, srv_node_t *c, snl_end_t why)
{
    (void)srv_node_safe(c);
    ++l->safes_sent;
    end(l, c, why);
}

/**
 * @brief The node channel's position for @p us in the profile's range,
 *        thousandths of a unit, held to the range.
 * @param l The session.  @param us The pulse.  @return Thousandths of a unit.
 */
static int32_t mu_of_us(const snl_t *l, uint16_t us)
{
    uint16_t lo;
    uint16_t hi;
    profile(l, &lo, &hi);
    if (hi <= lo || us <= lo) {
        return hi <= lo ? SNL_SPAN_MU / 2 : 0;
    }
    if (us >= hi) {
        return SNL_SPAN_MU;
    }
    return (int32_t)(((int64_t)us - lo) * SNL_SPAN_MU / ((int64_t)hi - lo));
}

/**
 * @brief The ARM to the bench's one state.
 * @param l The session, its ask stamped.  @param c The controller.
 * @param now_ms The clock, ms.
 * @return false when the controller refused it.
 */
static bool arm_go(snl_t *l, srv_node_t *c, uint32_t now_ms)
{
    if (srv_node_arm_run(c, LINK_ARM_SURFACE, true, now_ms) != SRV_ARM_OK) {
        return false;
    }
    l->prep = false;
    l->arm_ms = now_ms;
    l->arms = c->arms;
    l->safes = c->safes;
    return true;
}

/**
 * @brief The ARM: SAFE first for another port's session, then the ask.  A
 *        programming port is set up first, the node SAFE.
 * @param l The session.  @param cmd The command.  @param port The port.
 * @param c The controller.  @param now_ms The clock, ms.
 */
static void arm(snl_t *l, const servo_cmd_t *cmd, unsigned port,
                srv_node_t *c, uint32_t now_ms)
{
    if (l->st != (uint8_t)SNL_IDLE) {
        if (port == l->port) {
            return;                 /* this port's run stands already */
        }
        safe_end(l, c, SNL_END_PORT);
    }
    l->ask = cmd->ask;
    l->port = (uint8_t)port;
    const bool stream = c != NULL && c->win_st == SRV_WINS_ON;
    l->st = (uint8_t)SNL_ASKED;     /* a refusal is counted by end() */
    l->ask_ms = now_ms;
    l->pport = l->range.pport;
    l->prep = l->pport != 0u;
    l->pulse_st = (uint8_t)RIO_PULSE_IDLE;
    if (l->prep) {
        ++l->pulse_seq;
    }
    if (port < 1u || port > RCNODE_SRV_CH || !stream || !l->range.ok
        || (!l->prep && !arm_go(l, c, now_ms))) {
        end(l, c, SNL_END_REFUSED);
        return;
    }
    l->card = false;
    l->seen_ask = false;
    l->seen_off = false;
    l->stop_seq = c->stop_seq;
    l->cmd_gaps = c->cmd_gaps;
    l->drv = (uint8_t)SNL_DRV_REST;
    l->at_set = false;
    l->sent_any = false;
    /* A new session's output is in the node's own range until its first
     * command brings a profile: none carries over from the last one. */
    l->cmd_min_us = 0u;
    l->cmd_max_us = 0u;
}

/**
 * @brief A sweep command: a start, a repeat or a resume.
 * @param l The session.  @param cmd It.  @param now_ms The clock, ms.
 */
static void sweep(snl_t *l, const servo_cmd_t *cmd, uint32_t now_ms)
{
    if (cmd->resume && l->drv == (uint8_t)SNL_DRV_HOLD
        && sweep_resume(&l->sw, now_ms)) {
        l->drv = (uint8_t)SNL_DRV_SWEEP;
        l->start_seq = cmd->start_seq;
        l->start_ms = l->sw.start_ms;
        l->start_from = (uint8_t)SERVO_SWEEP_RESUMED;
        ++l->starts;
        return;
    }
    const sweep_cfg_t cfg = {
        .kind = (sweep_kind_t)cmd->sweep_kind,
        .mhz = cmd->sweep_mhz,
        .amplitude = cmd->sweep_span,
        .dwell_ms = cmd->sweep_dwell_ms,
        .moves = 0u,
    };
    const bool running = l->drv == (uint8_t)SNL_DRV_SWEEP;
    if (running && (cmd->start_seq == l->start_seq
                    || (cfg.kind == l->sw.cfg.kind && cfg.mhz == l->sw.cfg.mhz
                        && cfg.amplitude == l->sw.cfg.amplitude
                        && cfg.dwell_ms == l->sw.cfg.dwell_ms))) {
        /* A repeat, or the same curve restated under a new SPEED or range:
         * it carries on at its phase, as the local IOmcu's does. */
        return;
    }
    if (snl_sweep_too_fast(cfg.mhz) || !sweep_start(&l->sw, &cfg, now_ms)) {
        /* Refused: a running curve stops too, held where it is, so the
         * node does not go on with a sweep the screen shows ended. */
        if (running) {
            sweep_stop(&l->sw);
            l->drv = (uint8_t)SNL_DRV_HOLD;
        }
        return;
    }
    l->start_from = (uint8_t)(l->drv == (uint8_t)SNL_DRV_SWEEP
                                  ? SERVO_SWEEP_FROM_HERE
                                  : SERVO_SWEEP_FROM_REST);
    l->drv = (uint8_t)SNL_DRV_SWEEP;
    l->start_seq = cmd->start_seq;
    l->start_ms = now_ms;
    ++l->starts;
}

bool snl_watched(uint8_t st)
{
    return st == (uint8_t)SNL_ASKED || st == (uint8_t)SNL_ARMED;
}

bool snl_servo_armed(bool local, unsigned target, uint8_t st)
{
    return st == (uint8_t)SNL_ARMED || (target == 0u && local);
}

bool snl_dial_live(bool local_live, bool node_run)
{
    return local_live || node_run;
}

bool snl_touch_ok(const servo_cmd_t *cmd, uint32_t gen_stamp,
                  uint32_t gen_now, uint32_t notice, uint32_t consumed)
{
    if (cmd == NULL) {
        return false;
    }
    return cmd->kind != SERVO_CMD_ARM
           || arm_watch_take_ok(gen_stamp, gen_now, notice, consumed);
}

void snl_refuse(snl_t *l, uint32_t ask)
{
    if (l == NULL) {
        return;
    }
    l->refused = ask;
    ++l->refusals;
}

bool snl_full_ring_disarms(const servo_cmd_t *cmd, bool refused)
{
    if (cmd == NULL) {
        return false;
    }
    return refused || cmd->kind == SERVO_CMD_DISARM
           || cmd->kind == SERVO_CMD_HOLD || cmd->kind == SERVO_CMD_RELEASE
           || cmd->ends_sweep;
}

void snl_post(snl_t *l, const servo_cmd_t *cmd, unsigned port,
              srv_node_t *c, uint32_t now_ms)
{
    if (l == NULL || cmd == NULL) {
        return;
    }
    if (cmd->kind == SERVO_CMD_ARM) {
        arm(l, cmd, port, c, now_ms);
        return;
    }
    if (cmd->kind == SERVO_CMD_DISARM) {
        if (l->st != (uint8_t)SNL_IDLE) {
            safe_end(l, c, SNL_END_DISARM);
        }
        return;
    }
    if (l->st != (uint8_t)SNL_ARMED || port != l->port) {
        return;                     /* no drive before ARMED */
    }
    if (cmd->max_us > cmd->min_us
        && (cmd->min_us != l->cmd_min_us || cmd->max_us != l->cmd_max_us)) {
        /* The output stays the pulse it is (the node's rest, the middle of
         * its channel range, before the first): only its units change, so
         * SPEED slews from there. */
        const uint16_t us = output_us(l);
        l->cmd_min_us = cmd->min_us;
        l->cmd_max_us = cmd->max_us;
        l->at_mu = mu_of_us(l, us);
    }
    l->slew_per_s = cmd->slew_per_s;
    switch (cmd->kind) {
    case SERVO_CMD_POSITION:
        l->drv = (uint8_t)SNL_DRV_POS;
        l->want_us = cmd->value_us;
        sweep_stop(&l->sw);
        break;
    case SERVO_CMD_CENTER:
    case SERVO_CMD_RELEASE: {
        /* CENTER names the screen's center with its trim
         * (svs_deg_to_us(0)); RELEASE, and a CENTER naming none, the
         * profile's middle. */
        uint16_t lo;
        uint16_t hi;
        profile(l, &lo, &hi);
        const bool named = cmd->kind == SERVO_CMD_CENTER && cmd->value_us != 0u;
        l->drv = (uint8_t)SNL_DRV_POS;
        l->want_us = named ? cmd->value_us
                           : (uint16_t)(((uint32_t)lo + hi) / 2u);
        sweep_stop(&l->sw);
        break;
    }
    case SERVO_CMD_SWEEP:
        sweep(l, cmd, now_ms);
        break;
    case SERVO_CMD_HOLD:
        if (l->drv == (uint8_t)SNL_DRV_SWEEP) {
            sweep_pause(&l->sw, now_ms);
            l->pause_seq = cmd->pause_seq;
            l->kept_ms = l->sw.paused_ms;
            ++l->helds;
        }
        l->drv = (uint8_t)SNL_DRV_HOLD;
        break;
    default:
        break;
    }
}

/**
 * @brief The watch while the programming port is set up: the ARM once it
 *        is READY.
 * @param l The session.  @param c The controller.  @param now_ms The clock,
 *                            ms.
 */
static void watch_prep(snl_t *l, srv_node_t *c, uint32_t now_ms)
{
    /* The deadline first: a READY that comes at it or later arms nothing. */
    const bool late = now_ms - l->ask_ms >= SNL_PREP_MS;
    if (l->pulse_st == (uint8_t)RIO_PULSE_READY && !late) {
        if (!arm_go(l, c, now_ms)) {
            end(l, c, SNL_END_REFUSED);
        }
    } else if (l->pulse_st == (uint8_t)RIO_PULSE_REFUSED || late) {
        end(l, c, SNL_END_REFUSED);
    }
}

/**
 * @brief The watch while ASKED: the card's ends and the node's ARMED.
 * @param l The session.  @param c The controller.  @param now_ms The clock,
 *                            ms.
 */
static void watch_ask(snl_t *l, srv_node_t *c, uint32_t now_ms)
{
    const uint8_t arm_now = c->frame.arm;
    const uint32_t age = now_ms - l->arm_ms;
    /* The deadline first: an ARMED that comes at it or later is given up,
     * and the node with it. */
    const bool late = now_ms - l->ask_ms >= SNL_CARD_MS;
    if (late && arm_now == RCNODE_SRV_ARMED) {
        safe_end(l, c, SNL_END_REFUSED);
        return;
    }
    if (arm_now != RCNODE_SRV_ARMED) {
        l->seen_off = true;
    }
    const bool settled = c->safes == l->safes && !c->safe_due
                         && age >= SNL_SETTLE_MS;
    if (arm_now == RCNODE_SRV_ARMED && (l->seen_off || settled)) {
        l->st = (uint8_t)SNL_ARMED;
        l->drv = (uint8_t)SNL_DRV_REST;
        l->at_mu = SNL_SPAN_MU / 2;     /* the node's rest: the middle */
        l->at_set = true;
        l->at_ms = now_ms;
        return;
    }
    if (c->arms != l->arms) {
        l->card = true;
    }
    if (arm_now == RCNODE_SRV_ARM_ASK) {
        l->seen_ask = true;
    }
    if ((!l->card && age >= SNL_CARD_SENT_MS)
        || late
        || (l->seen_ask && arm_now == RCNODE_SRV_SAFE)) {
        end(l, c, SNL_END_REFUSED);
    }
}

/**
 * @brief Whether the session must end, and how.
 * @param l The session.  @param c The controller.  @param now_ms The clock,
 *                            ms.
 * @return The end, SNL_END_NONE for none.
 */
static snl_end_t must_end(const snl_t *l, const srv_node_t *c, uint32_t now_ms)
{
    if (c == NULL || srv_node_link(c, now_ms) != SRV_LINK_UP) {
        return SNL_END_LINK;
    }
    if (c->cmd_gaps != l->cmd_gaps) {
        return SNL_END_CMD;         /* the controller owes SAFE */
    }
    if (c->stopped || c->stop_due || c->stop_seq != l->stop_seq) {
        return SNL_END_STOP;
    }
    if (c->win_st != SRV_WINS_ON || srv_win_age(&c->wm, now_ms) >= SNL_WIN_STALE_MS) {
        return SNL_END_STREAM;
    }
    if (l->st == (uint8_t)SNL_ARMED && c->frame.arm != RCNODE_SRV_ARMED) {
        return SNL_END_LEFT;
    }
    if (l->st == (uint8_t)SNL_ARMED && !c->bonded) {
        return SNL_END_BOND;
    }
    return SNL_END_NONE;
}

/**
 * @brief The output at @p now_ms: the drive's target, chased at SPEED.
 * @param l The session.  @param now_ms The clock, ms.
 */
static void move(snl_t *l, uint32_t now_ms)
{
    int32_t want = l->at_mu;
    if (l->drv == (uint8_t)SNL_DRV_POS) {
        want = mu_of_us(l, l->want_us);
    } else if (l->drv == (uint8_t)SNL_DRV_SWEEP) {
        uint16_t u = (uint16_t)SWEEP_CENTER;
        if (!sweep_step(&l->sw, now_ms, &u)) {
            l->drv = (uint8_t)SNL_DRV_POS;  /* its moves made: the center */
            l->want_us = output_us(l);
        }
        want = (int32_t)u * 1000;
    }
    const uint32_t dt = now_ms - l->at_ms;
    l->at_ms = now_ms;
    if (l->slew_per_s == 0u) {
        l->at_mu = want;
        return;
    }
    const int64_t step = (int64_t)l->slew_per_s * dt;
    const int64_t d = (int64_t)want - l->at_mu;
    l->at_mu = (d > step) ? (int32_t)(l->at_mu + step)
               : (d < -step) ? (int32_t)(l->at_mu - step) : want;
}

void snl_step(snl_t *l, srv_node_t *c, uint32_t now_ms)
{
    if (l == NULL || l->st == (uint8_t)SNL_IDLE) {
        return;
    }
    const snl_end_t why = must_end(l, c, now_ms);
    if (why == SNL_END_BOND) {
        safe_end(l, c, why);        /* the node goes on without it */
        return;
    }
    if (why != SNL_END_NONE) {
        end(l, c, why);
        return;
    }
    if (l->st == (uint8_t)SNL_ASKED) {
        if (l->prep) {
            watch_prep(l, c, now_ms);
        } else {
            watch_ask(l, c, now_ms);
        }
        return;
    }
    if (l->pport != 0u && l->pulse_st == (uint8_t)RIO_PULSE_REFUSED) {
        safe_end(l, c, SNL_END_PULSE);
        return;
    }
    move(l, now_ms);
    if (l->pport != 0u) {
        return;                     /* the port's: snl_pulse() */
    }
    /* A CMD the controller dropped unsent (150ms old behind a write in
     * flight: its last send is older than the hand-over) is not delivered:
     * the value goes again, with a new age. */
    if (l->sent_any && !c->cmd_due
        && (int32_t)(c->cmd_sent_ms - l->sent_ms) < 0) {
        l->sent_any = false;
        ++l->resends;
    }
    const uint16_t v = snl_output(l);
    /* A change goes at most every SRV_CMD_MS; the same value again after
     * SNL_REFRESH_MS, before the node's IOmcu lets the channel go. */
    if (v == (uint16_t)RCNODE_CMD_NONE
        || (l->sent_any
            && (now_ms - l->sent_ms < SRV_CMD_MS
                || (v == l->sent && now_ms - l->sent_ms < SNL_REFRESH_MS)))) {
        return;
    }
    uint16_t cmd[RCNODE_SRV_CH];
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        cmd[k] = (uint16_t)RCNODE_CMD_NONE;
    }
    cmd[l->port - 1u] = v;
    if (srv_node_cmd(c, cmd, now_ms)) {
        l->sent_any = true;
        l->sent = v;
        l->sent_ms = now_ms;
        ++l->cmds;
    }
}

void snl_pulse(const snl_t *l, rio_pulse_ask_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (l == NULL || l->st == (uint8_t)SNL_IDLE || l->pport == 0u) {
        return;
    }
    out->on = true;
    out->k = l->port;
    out->port = (uint8_t)(l->pport - 1u);
    out->min_us = l->range.min_us;
    out->max_us = l->range.max_us;
    out->seq = l->pulse_seq;
    /* Before the first command the output is the port's rest, the middle
     * it was set up at. */
    const uint16_t v = snl_output(l);
    out->drive = l->st == (uint8_t)SNL_ARMED;
    out->cmd = v != (uint16_t)RCNODE_CMD_NONE ? v
                                              : (uint16_t)(RCNODE_CMD_MAX / 2u);
}

void snl_pulse_state(snl_t *l, uint32_t seq, uint8_t st)
{
    if (l != NULL && seq == l->pulse_seq) {
        l->pulse_st = st;
    }
}
