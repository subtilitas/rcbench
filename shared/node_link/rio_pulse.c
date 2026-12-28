/**
 * @file
 * @brief The servo pulse on a programming port of the servo node's IOmcu
 *        (rio_pulse.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rio_pulse.h"

#include <string.h>

#include "kst_link.h"
#include "link_page_ids.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "port_ref_node.h"
#include "rio_prog.h"

void rio_pulse_init(rio_pulse_t *p)
{
    if (p != NULL) {
        memset(p, 0, sizeof(*p));
    }
}

/**
 * @brief Write @p n registers of PROG.
 * @param r    The context.  @param off The first.  @param n How many.
 * @param regs The values.
 * @return KST_LINK_ACK, the NACK's reason or KST_LINK_NO_ANSWER.
 */
static int put(rio_t *r, unsigned off, uint8_t n, const uint16_t *regs)
{
    return rio_prog_xchg(r, true, LINK_PAGE_PROG, (uint8_t)off, n, regs, NULL);
}

/**
 * @brief The clock after an exchange, which blocks.
 * @param r The context.  @param now The clock before it, ms.  @return ms.
 */
static uint32_t clock_of(const rio_t *r, uint32_t now)
{
    return r->tun.now_ms != NULL ? r->tun.now_ms(r->tun.ctx) : now;
}

/**
 * @brief Whether the PROG page @p g lets the port render the pulse on
 *        S<k>: it holds the pin, bound to the pulse generator.
 * @param g  The page.  @param in What the other tasks say.
 * @return true when the PROG page @p g lets the port render the pulse on S<k>:
 *         it holds the pin, bound to the pulse generator.
 */
static bool port_ok(const uint16_t *g, const rio_pulse_in_t *in)
{
    const uint8_t port = in->ask.port;
    const uint8_t gpio = port_ref_node_gpio(in->board, in->ask.k);
    return port < LINK_PG_PORTS_MAX && port < g[LINK_PG_COUNT]
           && gpio != PORT_REF_NO_GPIO
           && g[LINK_PG_REG(port, LINK_PG_PIN)] == gpio
           && g[LINK_PG_FUNC(port)] == (uint16_t)LINK_PG_FN_SERVO_PWM
           && (g[LINK_PG_FLAGS] & LINK_PG_F_BOUND(port)) != 0u;
}

/**
 * @brief The port set up for the ask: read, its range, its command to the
 *        middle, its pulse switched on.  The node is SAFE.
 * @param p  The module.  @param r The context.
 * @param in What the other tasks say.
 * @return true once the last write was acknowledged.
 */
static bool set_up(rio_pulse_t *p, rio_t *r, const rio_pulse_in_t *in)
{
    uint16_t g[LINK_PG_REGS];
    if (rio_prog_xchg(r, false, LINK_PAGE_PROG, 0u, LINK_PG_REGS, NULL, g)
            != KST_LINK_ACK
        || !port_ok(g, in)) {
        return false;
    }
    const unsigned slew = LINK_PG_REG(in->ask.port, LINK_PG_SLEW);
    /* The window SLEW, MIN_US, MAX_US. */
    uint16_t cfg[3];
    cfg[0] = 0u;
    cfg[LINK_PG_MIN_US - LINK_PG_SLEW] = in->ask.min_us;
    cfg[LINK_PG_MAX_US - LINK_PG_SLEW] = in->ask.max_us;
    /* Kept in the IOmcu's flash: written only where it differs. */
    if (memcmp(&g[slew], cfg, sizeof(cfg)) != 0
        && put(r, slew, 3u, cfg) != KST_LINK_ACK) {
        return false;
    }
    const uint16_t mid = (uint16_t)(LINK_CH_SPAN / 2u);
    const uint16_t bit = (uint16_t)(1u << in->ask.port);
    if (put(r, LINK_PG_REG(in->ask.port, LINK_PG_CMD), 1u, &mid)
        != KST_LINK_ACK) {
        return false;
    }
    p->bit = true;                  /* also when its answer is lost */
    return put(r, LINK_PG_PWM, 1u, &bit) == KST_LINK_ACK;
}

/**
 * @brief The port's command: on a change, and again before the IOmcu lets
 *        the channel go.
 * @param p  The module, READY.  @param r The context.
 * @param in What the other tasks say, the session ARMED.
 */
static void drive(rio_pulse_t *p, rio_t *r, const rio_pulse_in_t *in)
{
    if (!p->driving) {
        p->driving = true;
        p->sent = false;
        p->cmd_ms = in->now;
    }
    if (p->sent && in->ask.cmd == p->cmd
        && in->now - p->cmd_ms < RIO_PULSE_REFRESH_MS) {
        return;
    }
    const uint16_t cmd = in->ask.cmd;
    const int res = put(r, LINK_PG_REG(in->ask.port, LINK_PG_CMD), 1u, &cmd);
    /* The gap first, whatever the answer: a command taken late finds the
     * channel at rest already, and the run would read that as its pulse. */
    const bool late = clock_of(r, in->now) - p->cmd_ms >= RIO_PULSE_STALE_MS;
    if (res == KST_LINK_ACK && !late) {
        p->sent = true;
        p->cmd = cmd;
        /* From when it was sent: the IOmcu took it no earlier. */
        p->cmd_ms = in->now;
        r->snap.at_ms = in->now;    /* the binding stands while ARMED */
        return;
    }
    if (res == KST_LINK_NO_ANSWER
        && rio_is_error((uint8_t)RIO_SESSION, rio_last(r))) {
        p->st = (uint8_t)RIO_PULSE_REFUSED;     /* counted by the context */
    } else if (res != KST_LINK_NO_ANSWER || late) {
        p->st = (uint8_t)RIO_PULSE_REFUSED;
        ++p->errors;
    }
}

/**
 * @brief No ask: every pulse bit off, this module's and one the snapshot
 *        shows.
 * @param p  The module.  @param r The context.
 * @param in What the other tasks say.
 */
static void settle(rio_pulse_t *p, rio_t *r, const rio_pulse_in_t *in)
{
    const bool seen = in->node_safe && r->snap.have_prog
                      && rio_snap_fresh(&r->snap, in->now)
                      && r->snap.prog[LINK_PG_PWM] != 0u;
    if ((!p->bit && !seen) || in->stopped || rio_held(r)
        || (p->off_any && in->now - p->off_ms < RIO_PULSE_OFF_MS)) {
        return;
    }
    const uint16_t none = 0u;
    if (put(r, LINK_PG_PWM, 1u, &none) == KST_LINK_ACK) {
        p->bit = false;
        r->snap.prog[LINK_PG_PWM] = 0u;
    }
    p->off_any = true;
    p->off_ms = clock_of(r, in->now);
}

bool rio_pulse_driving(const rio_pulse_t *p, const rio_pulse_in_t *in)
{
    return p != NULL && in != NULL && in->ask.on && in->ask.drive
           && !in->stopped && p->any && p->seq == in->ask.seq
           && p->st == (uint8_t)RIO_PULSE_READY;
}

void rio_pulse_pass(rio_pulse_t *p, rio_t *r, const rio_pulse_in_t *in)
{
    if (p == NULL || r == NULL || in == NULL) {
        return;
    }
    if (!r->up || r->gen != p->gen) {
        /* A link that ended: its ask with it; a bit it left shows in the
         * next link's snapshot. */
        p->gen = r->gen;
        p->bit = false;
        if (p->st == (uint8_t)RIO_PULSE_READY) {
            p->st = (uint8_t)RIO_PULSE_REFUSED;
        }
    }
    if (rio_pulse_driving(p, in) && r->up) {
        rio_hold(r, true);
        drive(p, r, in);
        return;
    }
    if (p->driving) {
        p->driving = false;
        rio_hold(r, false);
    }
    if (!in->ask.on) {
        p->st = (uint8_t)RIO_PULSE_IDLE;
        if (r->up) {
            settle(p, r, in);
        }
        return;
    }
    if (p->any && p->seq == in->ask.seq) {
        return;
    }
    const bool can = r->up && !in->stopped;
    if (can && (!in->node_safe || rio_held(r))) {
        return;                     /* a frame or a LEAVE on its way */
    }
    p->any = true;
    p->seq = in->ask.seq;
    p->st = (uint8_t)RIO_PULSE_IDLE;    /* read while the set-up blocks */
    bool ok = false;
    if (can) {
        rio_hold(r, true);
        ok = set_up(p, r, in);
        rio_hold(r, false);
    }
    p->st = (uint8_t)(ok ? RIO_PULSE_READY : RIO_PULSE_REFUSED);
}

uint8_t rio_pulse_state(const rio_pulse_t *p, uint32_t seq)
{
    return (p != NULL && p->any && p->seq == seq) ? p->st
                                                  : (uint8_t)RIO_PULSE_IDLE;
}

uint32_t rio_pulse_errors(const rio_pulse_t *p)
{
    return p != NULL ? p->errors : 0u;
}
