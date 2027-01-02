/**
 * @file
 * @brief MOTOR & ESC on the servo node's outputs (node_motor.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "node_motor.h"
#include "node_motor_test.h"

#include <stddef.h>
#include <string.h>

#include "link_pages_bench.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "outputs.h"
#include "port_ref.h"

/** @brief The node's outputs S1 to S9. */
#define NODE_OUTS 9u

/** @brief Board 4, the servo node(9x): the board a run on the node needs. */
#define NODE_BOARD_RSN9 4u

/**
 * @brief Whether a slot renders a channel whose ROLE is the throttle: any
 *        channel from its first, count of them, at least the first.
 * @param cfg   CHAN_CFG then CHAN_CFG_HI.
 * @param range The slot's RANGE.
 * @return true when one does.
 */
static bool range_has_throttle(const uint16_t *cfg, uint16_t range)
{
    const unsigned first = LINK_OS_FIRST(range);
    if (first >= LINK_OUT_CHANNELS_ALL) {
        return cfg[LINK_CC_ROLE] == LINK_CC_ROLE_THROTTLE;
    }
    unsigned n = LINK_OS_CHANNELS(range);
    n = n == 0u ? 1u : n;
    for (unsigned c = first; c < first + n && c < LINK_OUT_CHANNELS_ALL; ++c) {
        if (cfg[(size_t)c * LINK_CC_STRIDE + LINK_CC_ROLE]
            == LINK_CC_ROLE_THROTTLE) {
            return true;
        }
    }
    return false;
}

/**
 * @brief Whether the first slot on @p pin is a throttle.
 * @param sn  The snapshot.
 * @param pin The GPIO.
 * @return true when the first slot on @p pin is a throttle.
 */
static bool slot_throttle(const rio_snap_t *sn, uint8_t pin)
{
    for (unsigned s = 0u; s < LINK_OUT_SLOTS_ALL; ++s) {
        const uint16_t *r = &sn->out[(size_t)s * LINK_OS_STRIDE];
        const uint16_t drv = r[LINK_OS_DRIVER];
        if (drv == (uint16_t)LINK_DRIVER_NONE
            || drv > (uint16_t)LINK_DRIVER_DSHOT_BIDIR || r[LINK_OS_PIN] != pin) {
            continue;
        }
        return drv == (uint16_t)LINK_DRIVER_DSHOT
               || drv == (uint16_t)LINK_DRIVER_DSHOT_BIDIR
               || range_has_throttle(sn->cfg, r[LINK_OS_RANGE]);
    }
    return false;
}

/**
 * @brief Whether a DShot programming port drives @p pin.
 * @param sn  The snapshot.
 * @param pin The GPIO.
 * @return true when one does, not refused.
 */
static bool port_throttle(const rio_snap_t *sn, uint8_t pin)
{
    unsigned ports = sn->prog[LINK_PG_COUNT];
    ports = ports > LINK_PG_PORTS_MAX ? LINK_PG_PORTS_MAX : ports;
    for (unsigned q = 0u; q < ports; ++q) {
        const bool refused = (sn->prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(q)) != 0u;
        if (!refused && sn->prog[LINK_PG_REG(q, LINK_PG_PIN)] == pin
            && LINK_PG_FN_IS_DSHOT(sn->prog[LINK_PG_FUNC(q)])) {
            return true;
        }
    }
    return false;
}

uint16_t nmot_node_mask(const rio_snap_t *sn, bool *known)
{
    const uint16_t board = sn != NULL ? sn->id[LINK_ID_HARDWARE] : 0u;
    const bool k = sn != NULL && sn->have_id && sn->have_out && sn->have_cfg
                   && sn->have_prog
                   && port_ref_node_gpio((uint8_t)board, 1u) != PORT_REF_NO_GPIO;
    if (known != NULL) {
        *known = k;
    }
    if (!k) {
        return 0u;
    }
    uint16_t m = 0u;
    for (unsigned i = 0u; i < NODE_OUTS; ++i) {
        const uint8_t pin = port_ref_node_gpio((uint8_t)board, i + 1u);
        if (pin != PORT_REF_NO_GPIO
            && (slot_throttle(sn, pin) || port_throttle(sn, pin))) {
            m |= (uint16_t)(1u << i);
        }
    }
    return m;
}

nmot_target_t nmot_target(bool local, uint16_t node)
{
    if (node == 0u) {
        return local ? NMOT_LOCAL : NMOT_NONE;
    }
    return local ? NMOT_BOTH : NMOT_NODE;
}

nmot_route_t nmot_route(nmot_target_t shown, uint16_t shown_mask,
                        nmot_target_t now, uint16_t now_mask)
{
    if (shown != now || shown_mask != now_mask) {
        return NMOT_ROUTE_MOVED;
    }
    return (now == NMOT_NODE || now == NMOT_BOTH) ? NMOT_ROUTE_NODE
                                                  : NMOT_ROUTE_BENCH;
}

nmot_why_t nmot_ready(const nmot_in_t *in)
{
    if (in == NULL || in->target == NMOT_LOCAL || in->target == NMOT_NONE) {
        return NMOT_OK;
    }
    if (!in->bonded) {
        return NMOT_UNBONDED;   /* nothing on the node runs without it */
    }
    if (in->target == NMOT_BOTH) {
        return NMOT_TWO_BOARDS;
    }
    if (in->board != NODE_BOARD_RSN9) {
        return NMOT_BOARD;
    }
    if (!in->poles) {
        return NMOT_POLES;
    }
    if (!in->endpoints) {
        return NMOT_ENDPOINTS;
    }
    if (!in->pw_fresh) {
        return NMOT_NO_RAIL_STATE;
    }
    if ((in->bec & in->mask) != 0u) {
        return NMOT_BEC;
    }
    if (in->src_node
        && (!in->have_page || in->page_age_ms >= NMOT_READING_MS
            || !nmot_ina228(in->page_flags) || !in->have_clip
            || in->clip_age_ms >= NMOT_READING_MS)) {
        return NMOT_NO_READING;
    }
    return NMOT_OK;
}

ui_text_id_t nmot_why_text(nmot_why_t why)
{
    switch (why) {
    case NMOT_TWO_BOARDS:    return TX_NMOT_TWO_BOARDS;
    case NMOT_BOARD:         return TX_PAIR_BOARD;
    case NMOT_POLES:         return TX_NMOT_POLES;
    case NMOT_ENDPOINTS:     return TX_NMOT_ENDPOINTS;
    case NMOT_NO_RAIL_STATE: return TX_NMOT_NO_RAIL;
    case NMOT_BEC:           return TX_NMOT_BEC;
    case NMOT_NO_READING:    return TX_NMOT_NO_READING;
    case NMOT_UNBONDED:      return TX_NMOT_UNBONDED;
    case NMOT_OK:
    default:                 return TX_COUNT;
    }
}

void nmot_need(pair_need_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->local_roles = OUT_ROLE_BIT(OUT_ROLE_THROTTLE);
    out->node_roles = (uint16_t)LINK_ARM_THROTTLE;
    out->board4 = true;
}

void nmot_bench(bench_state_t *b, const uint16_t *regs, uint32_t age_ms,
                bool src_node)
{
    if (b == NULL) {
        return;
    }
    const uint16_t speed = (uint16_t)(LINK_BN_RPM_OK | LINK_BN_TEMP_OK
                                      | LINK_BN_TEMP_MOT_OK
                                      | LINK_BN_RPM_MAX_OVER);
    const uint16_t meter = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                      | LINK_BN_CURRENT_REV | LINK_BN_SENSED);
    uint16_t f = (uint16_t)(b->flags & (uint16_t)~speed);
    if (src_node) {
        /* The bench's totals count the bench's INA228: with the node's
         * current the panel counts its own (bench_totals_count()). */
        f &= (uint16_t)~(uint16_t)(meter | LINK_BN_TOTALS_OK);
        b->from_node = true;
    }
    if (regs == NULL) {
        b->flags = f;
        return;
    }
    uint16_t nf = bench_state_flags_in(regs[LINK_BN_FLAGS]);
    if (age_ms >= NMOT_PAGE_STALE_MS) {
        nf &= (uint16_t)~(uint16_t)(LINK_BN_RPM_OK | meter);
    }
    if (age_ms >= NMOT_TELEM_STALE_MS) {
        nf &= (uint16_t)~(uint16_t)(LINK_BN_TEMP_OK | LINK_BN_TEMP_MOT_OK);
    }
    bench_state_from_regs(b, &regs[LINK_BN_RPM], LINK_BN_RPM, 3u);
    bench_state_from_regs(b, &regs[LINK_BN_RPM_MAX], LINK_BN_RPM_MAX, 1u);
    f |= (uint16_t)(nf & speed);
    if (src_node && (nf & LINK_BN_SENSED) == 0u) {
        /* The ESC's telemetry, the INA228 off: no INA228 reading. */
        nf &= (uint16_t)~meter;
    }
    if (src_node) {
        bench_state_from_regs(b, regs, LINK_BN_VOLTAGE_CV, 3u);
        bench_state_from_regs(b, &regs[LINK_BN_VOLT_MIN_CV],
                              LINK_BN_VOLT_MIN_CV, 3u);
        f |= (uint16_t)(nf & meter);
    }
    b->flags = f;
}

void nmot_clip(bench_state_t *b, bool src_node, bool have, bool clipped,
               uint32_t age_ms)
{
    if (b == NULL || !src_node) {
        return;
    }
    if (have && age_ms < NMOT_PAGE_STALE_MS) {
        b->clipped = clipped;
        return;
    }
    /* A bound not known: the readings are none. */
    b->clipped = false;
    b->flags &= (uint16_t)~(uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                      | LINK_BN_CURRENT_REV | LINK_BN_SENSED);
}

bool nmot_ina228(uint16_t flags)
{
    const uint16_t all = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                    | LINK_BN_SENSED);
    return (flags & all) == all;
}

/**
 * @brief The channels of the snapshot's CHAN_CFG pages the node's IOmcu
 *        has: 8, or 16 from protocol minor 41.
 * @param sn The snapshot.  @return The count.
 */
static unsigned cfg_channels(const rio_snap_t *sn)
{
    return sn->id[LINK_ID_PROTOCOL_MINOR] >= 41u ? LINK_OUT_CHANNELS_ALL
                                                 : LINK_OUT_CHANNELS;
}

bool nmot_endpoints_hold(const rio_snap_t *sn, uint16_t min_us,
                         uint16_t max_us)
{
    if (sn == NULL || !sn->have_cfg || !sn->have_id) {
        return false;
    }
    for (unsigned c = 0u; c < cfg_channels(sn); ++c) {
        const uint16_t *r = &sn->cfg[(size_t)c * LINK_CC_STRIDE];
        if (r[LINK_CC_ROLE] == LINK_CC_ROLE_THROTTLE
            && (r[LINK_CC_MIN_US] != min_us || r[LINK_CC_MAX_US] != max_us)) {
            return false;
        }
    }
    return true;
}

bool nmot_endpoints_page(const rio_snap_t *sn, bool hi, uint16_t min_us,
                         uint16_t max_us, uint16_t *regs)
{
    if (sn == NULL || regs == NULL || !sn->have_cfg || !sn->have_id
        || (hi && cfg_channels(sn) == LINK_OUT_CHANNELS)) {
        return false;
    }
    const uint16_t *page = &sn->cfg[hi ? (size_t)LINK_CC_COUNT : 0u];
    memcpy(regs, page, (size_t)LINK_CC_COUNT * sizeof(regs[0]));
    bool owed = false;
    for (unsigned c = 0u; c < LINK_OUT_CHANNELS; ++c) {
        uint16_t *r = &regs[(size_t)c * LINK_CC_STRIDE];
        if (r[LINK_CC_ROLE] == LINK_CC_ROLE_THROTTLE
            && (r[LINK_CC_MIN_US] != min_us || r[LINK_CC_MAX_US] != max_us)) {
            r[LINK_CC_MIN_US] = min_us;
            r[LINK_CC_MAX_US] = max_us;
            owed = true;
        }
    }
    return owed;
}

uint32_t nmot_poles_gen(uint32_t link_gen, uint32_t id_gen,
                        const nmot_boot_t *b)
{
    return (link_gen << 16) ^ (id_gen << 8) ^ (b != NULL ? b->boots : 0u);
}

void nmot_boot_init(nmot_boot_t *b)
{
    if (b != NULL) {
        memset(b, 0, sizeof(*b));
    }
}

bool nmot_boot_feed(nmot_boot_t *b, uint32_t uptime, uint32_t at_ms)
{
    if (b == NULL) {
        return false;
    }
    bool restart = false;
    if (b->have) {
        const uint32_t expect = b->uptime + (uint32_t)(at_ms - b->at_ms);
        restart = (int32_t)(expect - uptime) > (int32_t)NMOT_BOOT_SLACK_MS;
    }
    if (restart) {
        ++b->boots;
        b->boot_ms = at_ms;
    }
    b->have = true;
    b->uptime = uptime;
    b->at_ms = at_ms;
    return restart;
}

bool nmot_boot_fresh(const nmot_boot_t *b, uint32_t now_ms)
{
    return b != NULL && b->have
           && (uint32_t)(now_ms - b->at_ms) < NMOT_BOOT_FRESH_MS;
}

bool nmot_boot_after(const nmot_boot_t *b, uint32_t from_ms)
{
    return b == NULL || b->boots == 0u
           || (int32_t)(from_ms - b->boot_ms) > 0;
}

void nmot_poles_init(nmot_poles_t *p)
{
    if (p != NULL) {
        memset(p, 0, sizeof(*p));
    }
}

bool nmot_poles_due(const nmot_poles_t *p, uint16_t poles, uint32_t gen,
                    bool up, bool drives, uint32_t now_ms)
{
    if (p == NULL || !up || drives || p->busy
        || nmot_poles_taken(p, poles, gen)) {
        return false;
    }
    return !p->any || p->sent != poles || p->sent_gen != gen
           || (uint32_t)(now_ms - p->sent_ms) >= NMOT_POLES_RETRY_MS;
}

void nmot_poles_sent(nmot_poles_t *p, uint16_t poles, uint32_t gen,
                     uint32_t now_ms)
{
    if (p == NULL) {
        return;
    }
    p->busy = true;
    p->any = true;
    p->sent = poles;
    p->sent_gen = gen;
    p->sent_ms = now_ms;
}

void nmot_poles_done(nmot_poles_t *p, bool acked)
{
    if (p == NULL || !p->busy) {
        return;
    }
    p->busy = false;
    if (acked) {
        p->ok = true;
        p->ok_poles = p->sent;
        p->ok_gen = p->sent_gen;
    }
}

bool nmot_poles_taken(const nmot_poles_t *p, uint16_t poles, uint32_t gen)
{
    return p != NULL && p->ok && p->ok_poles == poles && p->ok_gen == gen;
}

void nmot_gap_init(nmot_gap_t *g)
{
    if (g != NULL) {
        memset(g, 0, sizeof(*g));
    }
}

void nmot_bond_init(nmot_bond_t *b)
{
    if (b != NULL) {
        memset(b, 0, sizeof(*b));
    }
}

bool nmot_bond_step(nmot_bond_t *b, bool armed, bool bonded)
{
    if (b == NULL) {
        return false;
    }
    if (!armed) {
        b->failed = false;   /* the next run is watched anew */
        return false;
    }
    if (bonded || b->failed) {
        return false;
    }
    b->failed = true;
    ++b->errors;
    return true;
}

bool nmot_gap_step(nmot_gap_t *g, bool drives, bool have, uint32_t age_ms,
                   uint32_t now_ms)
{
    if (g == NULL) {
        return false;
    }
    if (!drives) {
        const uint32_t errors = g->errors;
        const uint32_t lates = g->lates;
        nmot_gap_init(g);
        g->errors = errors;
        g->lates = lates;
        return false;
    }
    if (!g->on) {
        g->on = true;
        g->start_ms = now_ms;
    }
    if (g->failed) {
        return false;
    }
    /* A page counts from the run's start: one read before ARMED is not
     * this run's. */
    if (have && age_ms < NMOT_PAGE_STALE_MS
        && (int32_t)((now_ms - age_ms) - g->start_ms) >= 0
        && (!g->first || (int32_t)((now_ms - age_ms) - g->newest_ms) > 0)) {
        g->first = true;
        g->newest_ms = now_ms - age_ms;
    }
    bool err;
    if (!g->first) {
        err = (uint32_t)(now_ms - g->start_ms) >= NMOT_FIRST_MS;
    } else {
        const uint32_t gap = (uint32_t)(now_ms - g->newest_ms);
        err = gap >= NMOT_GAP_MS;
        if (!err && gap >= NMOT_PAGE_STALE_MS && !g->in_gap) {
            g->in_gap = true;
            if (g->late_any
                && (uint32_t)(now_ms - g->late_ms) < NMOT_LATE_WINDOW_MS) {
                err = true;
            } else {
                g->late_any = true;
                g->late_ms = now_ms;
                ++g->lates;
            }
        } else if (gap < NMOT_PAGE_STALE_MS) {
            g->in_gap = false;
        }
    }
    if (err) {
        g->failed = true;
        ++g->errors;
    }
    return err;
}

void nmot_run_init(nmot_run_t *r)
{
    if (r != NULL) {
        memset(r, 0, sizeof(*r));
    }
}

void nmot_run_take(nmot_run_t *r, uint16_t mask, bool entry)
{
    if (r == NULL || r->held) {
        return;
    }
    nmot_run_init(r);
    r->held = true;
    r->mask = mask;
    r->entry = entry;
}

/**
 * @brief Whether the node's outputs are gone before its first page shows
 *        that it follows.
 * @param r      The run.  @param in What the pass reads.
 * @param live   The node is ARMED.
 * @param now_ms The clock, ms.
 * @return true when the run must end.
 */
static bool away(nmot_run_t *r, const nmot_run_in_t *in, bool live,
                 uint32_t now_ms)
{
    if (r->gap.first
        || (in->target == NMOT_NODE && in->mask == r->mask)) {
        r->missing = false;
        return false;
    }
    if (!r->missing) {
        r->missing = true;
        r->miss_ms = now_ms;
    }
    return live || in->target != NMOT_NONE
           || (uint32_t)(now_ms - r->miss_ms) >= NMOT_MISS_MS;
}

ui_text_id_t nmot_zero_text(const nmot_run_t *r)
{
    if (r != NULL && r->shut) {
        return TX_NMOT_OFF;
    }
    return r != NULL && r->entry ? TX_NMOT_STICK_0 : TX_NMOT_TO_ZERO;
}

bool nmot_off_step(nmot_off_t *o, const nmot_off_in_t *in, uint32_t now_ms)
{
    const uint16_t mask = in->mask;
    if (!o->any) {
        o->any = true;
        o->offs = in->offs;
    }
    if (in->offs != o->offs) {
        o->offs = in->offs;
        o->press = true;
        o->off_ms = now_ms;
    }
    if ((o->on & mask & ~(unsigned)in->port_on) != 0u) {
        o->fell = true;
        o->fell_ms = now_ms;
    }
    o->on = (uint16_t)(in->port_on & mask);
    o->press = o->press && now_ms - o->off_ms <= NMOT_OFF_SEEN_MS;
    o->fell = o->fell && now_ms - o->fell_ms <= NMOT_OFF_SEEN_MS;
    const bool unplaced =
        !in->known || (in->up && (mask & ~(unsigned)in->port_on) != 0u);
    if (o->press && (mask != 0u || !in->known)
        && (!in->rail || o->fell || unplaced)) {
        o->press = false;
        o->fell = false;
        ++o->hits;
        o->hit_ms = now_ms;
    }
    return o->hits != 0u && now_ms - o->hit_ms < NMOT_OFF_MS;
}

void nmot_run_step(nmot_run_t *r, const nmot_run_in_t *in, uint32_t now_ms,
                   nmot_run_out_t *out)
{
    memset(out, 0, sizeof(*out));
    if (r == NULL || !r->held) {
        return;
    }
    if (in->st == PAIR_IDLE) {
        nmot_run_init(r);   /* the pair ended it: the target is free again */
        return;
    }
    const bool live = in->st == PAIR_LOCAL || in->st == PAIR_POWER
                      || in->st == PAIR_ARMED;
    out->drives = live && in->bonded && in->may;
    if (!r->ref_any) {
        r->ref_any = true;
        r->refusals = in->refusals;
    }
    nmot_err_t err = NMOT_ERR_NONE;
    if (nmot_bond_step(&r->bond, true, in->bonded)) {
        err = NMOT_ERR_BONDED;
    } else if (nmot_gap_step(&r->gap, out->drives, in->have, in->age_ms,
                             now_ms)) {
        err = NMOT_ERR_GAP;
    } else if (away(r, in, live, now_ms)) {
        err = NMOT_ERR_AWAY;
    } else if (in->refusals != r->refusals) {
        err = NMOT_ERR_THR;
    }
    if (err != NMOT_ERR_NONE && !r->failed) {
        r->failed = true;
        out->err = err;
    }
    /* An OFF pressed on the node: 0 until the next ARM, there and here. */
    const bool was_shut = r->shut;
    r->shut = r->shut || (r->off_any ? in->offs != r->offs : in->off_new);
    r->off_any = true;
    r->offs = in->offs;
    /* The slider counts after a reading came and it stood at 0 since. */
    if (live && r->gap.first && in->thr == 0u) {
        r->zeroed = true;
    }
    const bool asks = out->drives && in->st == PAIR_ARMED && in->armed
                      && in->thr != 0u;
    const bool early = asks && !r->entry && !r->zeroed;
    out->thr = (asks && !early && !r->shut) ? in->thr : 0u;
    const bool waits = asks && (early || in->waits || r->shut);
    out->to_zero = waits && (!r->waits || r->shut != was_shut);
    r->waits = waits;
}
