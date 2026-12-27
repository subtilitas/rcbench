/**
 * @file node_srv_pw.c
 * @brief The screen's switch of the rail and the ports (node_srv_pw.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_pw.h"

#include <string.h>

#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_power.h"
#include "link_pages_supply.h"
#include "node_srv.h"

/** @brief The target bits a post takes. */
#define NSP_TARGETS ((uint16_t)(NODE_SRV_PW_RAIL | LINK_PW_PORT_ALL))

void nsp_init(nsp_t *s)
{
    memset(s, 0, sizeof *s);
}

void nsp_board(nsp_t *s, uint16_t board, uint8_t pw_count, uint16_t minor)
{
    s->known = true;
    s->board = board;
    s->pw_count = pw_count;
    s->port_bits = minor >= LINK_MINOR_PORT_BITS;
}

/**
 * @brief Record how the ON ended.
 * @param s The state.  @param result node_srv_pwr_t.  @param why For a refusal.
 * @param nack For a NACK.  @param what The target.
 */
static void end(nsp_t *s, uint8_t result, uint8_t why, uint8_t nack, uint16_t what)
{
    s->end.result = result;
    s->end.why = why;
    s->end.nack = nack;
    s->end.what = what;
    ++s->end.seq;
}

/**
 * @brief Board 3's RAIL ON failed after the PD mini step: the PD mini off
 *        when the node switched it on.
 * @param s The state.
 */
static void owe_supply_off(nsp_t *s)
{
    if (s->sup_mine) {
        s->off_what |= NODE_SRV_PW_SUPPLY;
    }
}

void nsp_post_off(nsp_t *s, uint16_t what)
{
    what = (uint16_t)(what & NSP_TARGETS);
    if (what == 0u) {
        return;
    }
    s->off_what |= what;
    if ((what & s->on_what) != 0u) {
        s->on_what = 0u;
    }
    if ((what & NODE_SRV_PW_RAIL) != 0u) {
        s->waiting = false;
        owe_supply_off(s);
    }
}

void nsp_post_on(nsp_t *s, uint16_t what, node_srv_pw_why_t why)
{
    what = (uint16_t)(what & NSP_TARGETS);
    if (what == 0u) {
        return;
    }
    if (why == NODE_SRV_PW_OK && nsp_busy(s)) {
        /* One ON at a time: the one on its way goes on, this one ends
         * refused, so whoever asked for it reads its end. */
        end(s, NODE_SRV_PWR_REFUSED, NODE_SRV_PW_ON_BUSY, 0u, what);
        return;
    }
    if (why != NODE_SRV_PW_OK || (s->off_what & what) != 0u) {
        /* Refused, or an OFF of it is still on its way. */
        end(s, NODE_SRV_PWR_REFUSED,
            (uint8_t)(why != NODE_SRV_PW_OK ? why : NODE_SRV_PW_OFF_OWED), 0u, what);
        return;
    }
    s->on_what = what;
}

void nsp_forget(nsp_t *s)
{
    s->known = false;
    s->sup_seen = false;
}

void nsp_supply_taken(nsp_t *s)
{
    s->sup_seen = true;
}

bool nsp_busy(const nsp_t *s)
{
    return s->on_what != 0u || s->waiting;
}

uint16_t nsp_target(const nsp_t *s)
{
    return s->waiting ? (uint16_t)NODE_SRV_PW_RAIL : s->on_what;
}

bool nsp_drop(nsp_t *s, node_srv_pw_why_t why)
{
    if (!nsp_busy(s)) {
        return false;
    }
    const uint16_t what = nsp_target(s);
    if (s->waiting) {
        owe_supply_off(s);
    }
    s->on_what = 0u;
    s->waiting = false;
    end(s, NODE_SRV_PWR_REFUSED, (uint8_t)why, 0u, what);
    return true;
}

bool nsp_rail_busy(const nsp_t *s)
{
    return s->waiting || (s->on_what & NODE_SRV_PW_RAIL) != 0u;
}

void nsp_pump(nsp_t *s, node_srv_pol_t *p, uint32_t now)
{
    if (nsp_busy(s)) {
        const node_srv_pw_why_t why = node_srv_pol_power_on(p, now);
        if (why != NODE_SRV_PW_OK) {
            (void)nsp_drop(s, why);
        }
    }
    if (s->all_off_post) {
        s->all_off_post = false;
        node_srv_pol_off_refused(p);
    }
    if (s->off_what != 0u) {
        node_srv_pol_pw_off(p);
    } else {
        node_srv_pol_pw_off_done(p);
    }
}

bool nsp_watch(nsp_t *s, bool rail_reads_on)
{
    if (!s->sup_mine || nsp_rail_busy(s) || rail_reads_on
        || (s->off_what & NODE_SRV_PW_SUPPLY) != 0u) {
        return false;
    }
    /* RAIL cleared by the IOmcu (a trip) or anyone but the screen: the PD
     * mini the node switched on for it goes off too. */
    s->off_what |= NODE_SRV_PW_SUPPLY;
    return true;
}

void nsp_all_off_done(nsp_t *s)
{
    s->off_what = 0u;
    s->sup_mine = false;
    s->waiting = false;
    s->zero_owed = false;
    s->all_off = false;
    s->all_off_post = false;
}

/**
 * @brief An OFF write refused with no safer write after it: the all-off
 *        writes take over, and the OFF writes stop until they are out.
 * @param s The state.  @param nack The refusal.  @param what The target.
 */
static void refuse_all(nsp_t *s, uint8_t nack, uint16_t what)
{
    s->all_off = true;
    s->all_off_post = true;
    end(s, NODE_SRV_PWR_ALL_OFF, 0u, nack, what);
}

/**
 * @brief A port's OFF refused: every port off by PORT_WANT 0, owed from
 *        here on in place of the port's own write.
 * @param s The state.  @param nack The refusal.  @param ports The ports.
 */
static void owe_zero(nsp_t *s, uint8_t nack, uint16_t ports)
{
    s->zero_owed = true;
    end(s, NODE_SRV_PWR_PORTS_OFF, 0u, nack, ports);
}

/**
 * @brief PORT_WANT 0: every IOmcu takes it, any claim it clears is the
 *        panel's OFF.  Refused, the all-off writes follow.
 * @param s The state.  @param ops The exchanges.  @param power POWER's copy.
 */
static void ports_zero(nsp_t *s, const nsp_ops_t *ops, uint16_t *power)
{
    const uint16_t zero = 0u;
    uint8_t nack = 0u;
    if (!ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_PORT_WANT, 1u, &zero, NODE_SRV_X_PW_OFF,
                    false, &nack)) {
        return;     /* owed: again at the next pass */
    }
    if (nack != 0u) {
        refuse_all(s, nack, (uint16_t)(s->off_what & LINK_PW_PORT_ALL));
        return;
    }
    s->zero_owed = false;
    s->off_what &= (uint16_t)~LINK_PW_PORT_ALL;
    power[LINK_PW_PORT_WANT] = 0u;
}

/**
 * @brief A BAD_RANGE to PORT_SET or PORT_CLR: the IOmcu has no such
 *        register, so it runs an image older than 4.45 (it restarted
 *        within the 1000ms the node calls a loss).  Neither goes out again,
 *        and nothing is written until the next IDENTITY (nsp_board()).
 * @param s The state.  @param nack The refusal.
 */
static void bad_range(nsp_t *s, uint8_t nack)
{
    if (nack == LINK_NACK_BAD_RANGE) {
        /* An unseen restart: as a loss, a RAIL ON under way is dropped and
         * the PD mini the node switched on is owed off, still owned. */
        (void)nsp_drop(s, NODE_SRV_PW_NO_IOMCU);
        nsp_forget(s);
        s->port_bits = false;
    }
}

/**
 * @brief The ports' own OFF: PORT_CLR with their bits (4.45 or later), or
 *        PORT_WANT as the IOmcu holds it now, without their bits.  A copy may carry a bit cleared since.  Unread,
 *        nothing is written and the OFF stays owed: read and written again
 *        at the next pass, and a silence of 1000ms makes the all-off
 *        writes owed, PORT_WANT 0 among them.  Refused, PORT_WANT 0 is
 *        owed in its place.
 * @param s The state.  @param ops The exchanges.  @param power POWER's copy.
 * @param ports The ports.
 */
static void ports_off(nsp_t *s, const nsp_ops_t *ops, uint16_t *power, uint16_t ports)
{
    uint16_t regs[LINK_PW_PORT_WANT + 1u];
    uint8_t nack = 0u;
    if (s->port_bits) {
        /* PORT_CLR: the IOmcu clears the bits itself, nothing read first;
         * the same bits again are harmless, so the link may repeat it. */
        if (!ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_PORT_CLR, 1u, &ports,
                        NODE_SRV_X_PW_OFF, false, &nack)) {
            return;
        }
        if (nack != 0u) {
            bad_range(s, nack);
            owe_zero(s, nack, ports);
            return;
        }
        s->off_what &= (uint16_t)~ports;
        power[LINK_PW_PORT_WANT] &= (uint16_t)~ports;
        return;
    }
    if (!ops->read(ops->ctx, LINK_PAGE_POWER, (uint8_t)(LINK_PW_PORT_WANT + 1u), regs,
                   NODE_SRV_X_PW_READ)
        || ops->yield(ops->ctx)) {
        return;
    }
    const uint16_t want = (uint16_t)(regs[LINK_PW_PORT_WANT] & ~ports);
    if (!ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_PORT_WANT, 1u, &want, NODE_SRV_X_PW_OFF,
                    true, &nack)) {
        return;
    }
    if (nack != 0u) {
        owe_zero(s, nack, ports);
        return;
    }
    s->off_what &= (uint16_t)~ports;
    power[LINK_PW_PORT_WANT] = want;
}

bool nsp_do_off(nsp_t *s, const nsp_ops_t *ops, uint16_t *power)
{
    if (s->all_off || !s->known) {
        return false;   /* the all-off writes do it, or IDENTITY first */
    }
    uint8_t nack = 0u;
    const uint16_t zero = 0u;
    if ((s->off_what & NODE_SRV_PW_RAIL) != 0u
        && ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_RAIL, 1u, &zero, NODE_SRV_X_PW_OFF,
                      false, &nack)) {
        if (nack != 0u) {
            refuse_all(s, nack, NODE_SRV_PW_RAIL);
            return false;
        }
        s->off_what &= (uint16_t)~NODE_SRV_PW_RAIL;
        power[LINK_PW_RAIL] = 0u;
    }
    const uint16_t ports = (uint16_t)(s->off_what & LINK_PW_PORT_ALL);
    if (ports != 0u) {
        if (ops->yield(ops->ctx)) {
            return false;
        }
        if (!s->zero_owed) {
            ports_off(s, ops, power, ports);
        }
        if (s->zero_owed) {
            if (ops->yield(ops->ctx)) {
                return false;
            }
            ports_zero(s, ops, power);
        }
        if (s->all_off) {
            return false;
        }
        if (!s->known) {
            return s->off_what == 0u;   /* the rest after IDENTITY */
        }
    }
    if ((s->off_what & NODE_SRV_PW_SUPPLY) != 0u && (s->off_what & NODE_SRV_PW_RAIL) == 0u) {
        /* After RAIL 0, as the all-off writes. */
        if (ops->yield(ops->ctx)) {
            return false;
        }
        if (ops->write(ops->ctx, LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 1u, &zero, NODE_SRV_X_PW_OFF,
                       false, &nack)) {
            if (nack != 0u) {
                refuse_all(s, nack, NODE_SRV_PW_SUPPLY);
                return false;
            }
            s->off_what &= (uint16_t)~NODE_SRV_PW_SUPPLY;
            s->sup_mine = false;
        }
    }
    return s->off_what == 0u;
}

uint8_t nsp_sup(const uint16_t *sp)
{
    if (sp[LINK_SP_ENABLE] == 0u || (sp[LINK_SP_FLAGS] & LINK_SP_ONLINE) == 0u) {
        return NSP_SUP_NONE;
    }
    if (sp[LINK_SP_OUTPUT] != 0u || (sp[LINK_SP_FLAGS] & LINK_SP_ON) != 0u) {
        return NSP_SUP_ON;
    }
    return sp[LINK_SP_SET_MV] == 0u || sp[LINK_SP_SET_MA] == 0u ? NSP_SUP_UNSET : NSP_SUP_SET;
}

void nsp_wait_init(nsp_wait_t *w, const uint16_t *sp, uint32_t now)
{
    memset(w, 0, sizeof *w);
    w->t0 = now;
    w->want_mv = sp[LINK_SP_SET_MV];
    w->samp_seen = sp[LINK_SP_SAMPLES];
}

uint8_t nsp_wait(nsp_wait_t *w, const uint16_t *sp, uint32_t now)
{
    const bool on = (sp[LINK_SP_FLAGS] & LINK_SP_ON) != 0u;
    if (sp[LINK_SP_OUTPUT] == 0u && !on) {
        return NSP_W_OFF;
    }
    if (sp[LINK_SP_SAMPLES] != w->samp_seen) {
        w->samp_seen = sp[LINK_SP_SAMPLES];
        const uint32_t v = sp[LINK_SP_V_MV];
        const uint32_t lo = w->want_mv > NSP_UNDER_MV ? w->want_mv - NSP_UNDER_MV : 0u;
        const bool at = on && v >= lo && v <= (uint32_t)w->want_mv + NSP_OVER_MV;
        if (!at) {
            w->n_in = 0u;
        } else {
            if (w->n_in == 0u) {
                w->band_t0 = now;
            }
            w->n_in = (uint8_t)(w->n_in < 255u ? w->n_in + 1u : 255u);
            if (w->n_in >= 2u && (uint32_t)(now - w->band_t0) >= NSP_SETTLE_MS) {
                return NSP_W_READY;
            }
        }
    }
    return (uint32_t)(now - w->t0) >= NSP_WAIT_MS ? NSP_W_TIMEOUT : NSP_W_WAIT;
}

/**
 * @brief A refused POWER write: the page read again, so the screen names
 *        REASON as it stands after the refusal.
 * @param s The state.  @param ops The exchanges.  @param power POWER's copy.
 */
static void reread_power(const nsp_t *s, const nsp_ops_t *ops, uint16_t *power)
{
    uint16_t regs[LINK_PW_COUNT_RSN9];
    const uint8_t n = s->pw_count > LINK_PW_COUNT_RSN9 ? LINK_PW_COUNT_RSN9 : s->pw_count;
    if (n > 0u && ops->read(ops->ctx, LINK_PAGE_POWER, n, regs, NODE_SRV_X_PW_READ)) {
        memcpy(power, regs, (size_t)n * sizeof regs[0]);
    }
}

/**
 * @brief RAIL 1, once.  Board 3: a refusal or no answer owes the PD mini
 *        off, no answer RAIL 0 as well.
 * @param s The state.  @param ops The exchanges.  @param power POWER's copy.
 */
static void rail_on(nsp_t *s, const nsp_ops_t *ops, uint16_t *power)
{
    const uint16_t one = 1u;
    uint8_t nack = 0u;
    if (!ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_RAIL, 1u, &one, NODE_SRV_X_POWER, true,
                    &nack)) {
        const node_srv_pw_why_t why = ops->gate(ops->ctx);
        s->off_what |= NODE_SRV_PW_RAIL;    /* it may have been taken */
        owe_supply_off(s);
        end(s, why != NODE_SRV_PW_OK ? NODE_SRV_PWR_REFUSED : NODE_SRV_PWR_NO_ANSWER,
            (uint8_t)why, 0u, NODE_SRV_PW_RAIL);
        return;
    }
    if (nack != 0u) {
        owe_supply_off(s);
        reread_power(s, ops, power);
        end(s, NODE_SRV_PWR_NACK, 0u, nack, NODE_SRV_PW_RAIL);
        return;
    }
    power[LINK_PW_RAIL] = 1u;
    end(s, NODE_SRV_PWR_TAKEN, 0u, 0u, NODE_SRV_PW_RAIL);
}

/**
 * @brief Board 3's RAIL ON, step 1: the PD mini on with its stored set
 *        points, or found on already; the wait starts.
 * @param s The state.  @param ops The exchanges.  @param supply SUPPLY's copy.
 * @param now The clock.
 */
static void supply_on(nsp_t *s, const nsp_ops_t *ops, uint16_t *supply, uint32_t now)
{
    const uint16_t what = (uint16_t)(NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY);
    if (!ops->read(ops->ctx, LINK_PAGE_SUPPLY, LINK_SP_COUNT, supply, NODE_SRV_X_POWER)) {
        end(s, NODE_SRV_PWR_NO_ANSWER, 0u, 0u, what);
        return;
    }
    s->sup_seen = true;
    switch (nsp_sup(supply)) {
    case NSP_SUP_NONE:
        end(s, NODE_SRV_PWR_REFUSED, NODE_SRV_PW_NO_SUPPLY, 0u, what);
        return;
    case NSP_SUP_UNSET:
        end(s, NODE_SRV_PWR_REFUSED, NODE_SRV_PW_SUPPLY_UNSET, 0u, what);
        return;
    case NSP_SUP_ON:
        break;      /* the panel's: waited for, not owned */
    default: {
        /* OUTPUT with its set points in one frame, as the page takes an ON. */
        const uint16_t on[3] = { 1u, supply[LINK_SP_SET_MV], supply[LINK_SP_SET_MA] };
        uint8_t nack = 0u;
        if (!ops->write(ops->ctx, LINK_PAGE_SUPPLY, LINK_SP_OUTPUT, 3u, on, NODE_SRV_X_POWER, true,
                        &nack)) {
            s->sup_mine = true;     /* it may have been taken */
            owe_supply_off(s);
            const node_srv_pw_why_t why = ops->gate(ops->ctx);
            end(s, why != NODE_SRV_PW_OK ? NODE_SRV_PWR_REFUSED : NODE_SRV_PWR_NO_ANSWER,
                (uint8_t)why, 0u, what);
            return;
        }
        if (nack != 0u) {
            end(s, NODE_SRV_PWR_NACK, 0u, nack, what);
            return;
        }
        s->sup_mine = true;
        supply[LINK_SP_OUTPUT] = 1u;
        break;
    }
    }
    if ((s->off_what & NODE_SRV_PW_RAIL) != 0u) {
        /* A RAIL OFF came while the PD mini's write was answered: no wait. */
        owe_supply_off(s);
        end(s, NODE_SRV_PWR_REFUSED, NODE_SRV_PW_OFF_OWED, 0u, what);
        return;
    }
    nsp_wait_init(&s->w, supply, now);
    s->waiting = true;
}

void nsp_do_on(nsp_t *s, const nsp_ops_t *ops, uint16_t *power, uint16_t *supply,
               uint32_t now)
{
    const uint16_t what = s->on_what;
    if (what == 0u || !s->known) {
        return;     /* IDENTITY first: the ON waits for it, or the gate drops it */
    }
    s->on_what = 0u;
    const node_srv_pw_why_t why = ops->gate(ops->ctx);
    if (why != NODE_SRV_PW_OK) {
        end(s, NODE_SRV_PWR_REFUSED, (uint8_t)why, 0u, what);
        return;
    }
    if ((what & NODE_SRV_PW_RAIL) != 0u) {
        if (s->board == NODE_SRV_IOMCU_BOARD) {
            supply_on(s, ops, supply, now);
        } else {
            rail_on(s, ops, power);
        }
        return;
    }
    uint8_t nack = 0u;
    if (s->port_bits) {
        /* PORT_SET: the IOmcu adds the bit itself, judged as a new bit. */
        if (!ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_PORT_SET, 1u, &what,
                        NODE_SRV_X_POWER, true, &nack)) {
            const node_srv_pw_why_t now_why = ops->gate(ops->ctx);
            end(s, now_why != NODE_SRV_PW_OK ? NODE_SRV_PWR_REFUSED : NODE_SRV_PWR_NO_ANSWER,
                (uint8_t)now_why, 0u, what);
            return;
        }
        if (nack != 0u) {
            bad_range(s, nack);
            if (s->known) {
                reread_power(s, ops, power);
            }
            end(s, NODE_SRV_PWR_NACK, 0u, nack, what);
            return;
        }
        power[LINK_PW_PORT_WANT] |= what;
        end(s, NODE_SRV_PWR_TAKEN, 0u, 0u, what);
        return;
    }
    /* An older IOmcu: only the bit added to PORT_WANT as it holds it now. */
    uint16_t regs[LINK_PW_PORT_WANT + 1u];
    if (!ops->read(ops->ctx, LINK_PAGE_POWER, (uint8_t)(LINK_PW_PORT_WANT + 1u), regs,
                   NODE_SRV_X_POWER)) {
        end(s, NODE_SRV_PWR_NO_ANSWER, 0u, 0u, what);
        return;
    }
    const uint16_t want = (uint16_t)(regs[LINK_PW_PORT_WANT] | what);
    if (!ops->write(ops->ctx, LINK_PAGE_POWER, LINK_PW_PORT_WANT, 1u, &want, NODE_SRV_X_POWER,
                    true, &nack)) {
        const node_srv_pw_why_t now_why = ops->gate(ops->ctx);
        end(s, now_why != NODE_SRV_PW_OK ? NODE_SRV_PWR_REFUSED : NODE_SRV_PWR_NO_ANSWER,
            (uint8_t)now_why, 0u, what);
        return;
    }
    if (nack != 0u) {
        reread_power(s, ops, power);
        end(s, NODE_SRV_PWR_NACK, 0u, nack, what);
        return;
    }
    power[LINK_PW_PORT_WANT] = want;
    end(s, NODE_SRV_PWR_TAKEN, 0u, 0u, what);
}

bool nsp_wait_step(nsp_t *s, const nsp_ops_t *ops, uint16_t *power,
                   const uint16_t *supply, uint32_t now)
{
    if (!s->waiting) {
        return false;
    }
    const node_srv_pw_why_t why = ops->gate(ops->ctx);
    if (why != NODE_SRV_PW_OK) {
        (void)nsp_drop(s, why);
        return false;
    }
    const uint16_t what = (uint16_t)(NODE_SRV_PW_RAIL | NODE_SRV_PW_SUPPLY);
    if (!s->sup_seen) {
        /* SUPPLY unread since a forget: the copy decides nothing, only the
         * wait's time runs out. */
        if ((uint32_t)(now - s->w.t0) < NSP_WAIT_MS) {
            return false;
        }
        s->waiting = false;
        owe_supply_off(s);
        end(s, NODE_SRV_PWR_TIMEOUT, 0u, 0u, what);
        return false;
    }
    switch (nsp_wait(&s->w, supply, now)) {
    case NSP_W_READY:
        s->waiting = false;
        rail_on(s, ops, power);
        return true;
    case NSP_W_TIMEOUT:
        s->waiting = false;
        owe_supply_off(s);
        end(s, NODE_SRV_PWR_TIMEOUT, 0u, 0u, what);
        return false;
    case NSP_W_OFF:
        s->waiting = false;
        s->sup_mine = false;    /* off already, by whoever */
        end(s, NODE_SRV_PWR_SUPPLY_OFF, 0u, 0u, what);
        return false;
    default:
        return false;
    }
}
