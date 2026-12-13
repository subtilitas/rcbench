/**
 * @file
 * @brief SERVO NODE > BUS's rows and READ ALL 9 (srvn_bus.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_bus.h"

#include <stdio.h>
#include <string.h>

#include "link_pages.h"
#include "port_ref.h"
#include "srvn_model.h"

/**
 * @brief The bit of port S @p k.
 * @param k 1 to 9.  @return It.
 */
static uint16_t bit_of(unsigned k)
{
    return (uint16_t)(1u << (k - 1u));
}

/**
 * @brief The OUTPUTS slot that drives @p gpio into a row.
 * @param s The snapshot.  @param gpio The pin.  @param out The row.
 */
static void slot_of(const rio_snap_t *s, uint8_t gpio, snb_row_t *out)
{
    for (unsigned i = 0; i < LINK_OUT_SLOTS_ALL; ++i) {
        const uint16_t *r = &s->out[(size_t)i * LINK_OS_STRIDE];
        const uint8_t ch = LINK_OS_FIRST(r[LINK_OS_RANGE]);
        if (r[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE || r[LINK_OS_PIN] != gpio
            || LINK_OS_CHANNELS(r[LINK_OS_RANGE]) == 0u || ch >= LINK_OUT_CHANNELS_ALL) {
            continue;
        }
        out->rate = r[LINK_OS_RATE_HZ];
        out->throttle = true;
        switch (r[LINK_OS_DRIVER]) {
        case LINK_DRIVER_PWM: {
            const uint16_t *cc = &s->cfg[(size_t)ch * LINK_CC_STRIDE];
            out->throttle = cc[LINK_CC_ROLE] != LINK_CC_ROLE_SURFACE;
            out->wire = out->throttle ? (uint8_t)SNB_WIRE_MOTOR_PWM
                                      : (uint8_t)SNB_WIRE_SERVO_PWM;
            out->min_us = cc[LINK_CC_MIN_US];
            out->max_us = cc[LINK_CC_MAX_US];
            break;
        }
        case LINK_DRIVER_PPM:   out->wire = (uint8_t)SNB_WIRE_PPM; break;
        case LINK_DRIVER_DSHOT: out->wire = (uint8_t)SNB_WIRE_DSHOT; break;
        default:                out->wire = (uint8_t)SNB_WIRE_DSHOT_BIDIR; break;
        }
        return;
    }
}

/** @brief No programming port on a pin. */
#define NO_PPORT 0xFFu

/**
 * @brief The node's programming port whose PIN is @p gpio, as the PROG
 *        page reads it: within COUNT, its pin not refused.
 * @param s The snapshot.  @param gpio The pin.
 * @return The port, from 0; NO_PPORT for none.
 */
static uint8_t pport_of(const rio_snap_t *s, uint8_t gpio)
{
    for (uint8_t p = 0u; s->have_prog && p < LINK_PG_PORTS_MAX; ++p) {
        if (p < s->prog[LINK_PG_COUNT] && (s->prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(p)) == 0u
            && s->prog[LINK_PG_REG(p, LINK_PG_PIN)] == gpio) {
            return p;
        }
    }
    return NO_PPORT;
}

void snb_row(const snb_in_t *in, unsigned k, snb_row_t *out)
{
    memset(out, 0, sizeof(*out));
    out->wire = (uint8_t)SNB_WIRE_UNKNOWN;
    if (in == NULL || k < 1u || k > SNB_PORTS) {
        return;
    }
    const uint8_t board = in->v != NULL ? in->v->f.board : 0u;
    const uint8_t gpio = port_ref_node_gpio(board, k);
    if (in->snap_ok && in->snap != NULL && gpio != PORT_REF_NO_GPIO) {
        const rio_snap_t *s = in->snap;
        out->wire = (uint8_t)SNB_WIRE_NONE;
        slot_of(s, gpio, out);
        const uint8_t pp = pport_of(s, gpio);
        if (pp != NO_PPORT) {
            out->prog = true;
            out->pport = pp;
            const uint16_t fn = s->prog[LINK_PG_FUNC(pp)];
            const bool dshot = s->have_id
                               && s->id[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_PROG_FUNC
                               && LINK_PG_FN_IS_DSHOT(fn);
            if (out->wire == (uint8_t)SNB_WIRE_NONE) {
                out->wire = dshot ? (uint8_t)SNB_WIRE_PROG_DSHOT : (uint8_t)SNB_WIRE_PROG;
                out->rate = (uint16_t)LINK_PG_FN_KBIT(fn);
            }
            out->throttle = out->throttle || dshot;
        }
    }
    if (in->sess_k == k && in->sess_wire >= (uint8_t)SNB_WIRE_KST) {
        out->wire = in->sess_wire;
    }
}

uint8_t snb_skip(const snb_in_t *in, unsigned k)
{
    if (in == NULL || in->v == NULL || k < 1u || k > SNB_PORTS) {
        return (uint8_t)SNB_RES_SKIP_NO_PORT;
    }
    const srv_view_t *v = in->v;
    const uint16_t b = bit_of(k);
    if (!v->pw_fresh) {
        return (uint8_t)SNB_RES_SKIP_BEC_UNKNOWN;
    }
    if ((v->pw.bec & b) != 0u) {
        return (uint8_t)SNB_RES_SKIP_BEC;
    }
    snb_row_t r;
    snb_row(in, k, &r);
    if (r.throttle) {
        return (uint8_t)SNB_RES_SKIP_THROTTLE;
    }
    if ((v->f.fitted & b) == 0u) {
        return (uint8_t)SNB_RES_SKIP_NO_SWITCH;
    }
    return r.prog ? (uint8_t)SNB_RES_NONE : (uint8_t)SNB_RES_SKIP_NO_PORT;
}

void snb_init(snb_t *s, const snb_io_t *io)
{
    if (s == NULL) {
        return;
    }
    memset(s, 0, sizeof(*s));
    if (io != NULL) {
        s->io = *io;
    }
}

bool snb_running(const snb_t *s)
{
    return s != NULL && s->st != (uint8_t)SNB_ST_IDLE;
}

/**
 * @brief The end: the session open aborted or left, ports switched off,
 *        SERVO's target put back.
 * @param s The sequence.  @param end snb_end_t.
 */
static void finish(snb_t *s, uint8_t end)
{
    const snb_io_t *io = &s->io;
    const bool cut = end >= (uint8_t)SNB_END_STOP;
    const bool open = s->st == (uint8_t)SNB_ST_CONNECT || s->st == (uint8_t)SNB_ST_LEAVE;
    /* A cut aborts whatever runs; a LEAVE leaves the session open, and a
     * LEAVE on its way goes on. */
    if (open && (cut || (s->st == (uint8_t)SNB_ST_CONNECT && !io->leave(io->ctx, s->fam)))) {
        io->abort(io->ctx, s->fam);
    }
    const bool on_port = s->k != 0u && s->st != (uint8_t)SNB_ST_ALL_OFF;
    if (on_port && s->res[s->k - 1u] == (uint8_t)SNB_RES_NONE) {
        s->res[s->k - 1u] = (uint8_t)SNB_RES_CUT;
    }
    io->end(io->ctx, (unsigned)SNB_FAM_KST);
    io->end(io->ctx, (unsigned)SNB_FAM_HITEC);
    const uint16_t mask = cut ? SNB_ALL : on_port ? bit_of(s->k) : 0u;
    if (mask != 0u) {
        io->ports_off(io->ctx, mask);
    }
    io->target(io->ctx, s->target0);
    s->end = end;
    s->end_k = s->k;
    s->st = (uint8_t)SNB_ST_IDLE;
    ++s->ends;
}

/**
 * @brief The port's OFF, then its wait.
 * @param s The sequence.  @param now The clock.
 */
static void to_off(snb_t *s, uint32_t now)
{
    s->io.ports_off(s->io.ctx, bit_of(s->k));
    s->st = (uint8_t)SNB_ST_OFF;
    s->t0 = now;
}

/**
 * @brief The next port's turn, the skipped ones' results on the way; the
 *        end after S9.
 * @param s The sequence.  @param in What it reads.  @param now The clock.
 */
static void next(snb_t *s, const snb_in_t *in, uint32_t now)
{
    while (s->k < SNB_PORTS) {
        ++s->k;
        const uint8_t skip = snb_skip(in, s->k);
        if (skip != (uint8_t)SNB_RES_NONE) {
            s->res[s->k - 1u] = skip;
            continue;
        }
        if (!s->io.pick(s->io.ctx, s->k)) {
            s->res[s->k - 1u] = (uint8_t)SNB_RES_REFUSED;
            continue;
        }
        s->fam = (uint8_t)SNB_FAM_KST;
        s->hitec_next = false;
        s->st = (uint8_t)SNB_ST_SETTLE;
        s->t0 = now;
        return;
    }
    finish(s, (uint8_t)SNB_END_DONE);
}

/**
 * @brief After a CONNECT's end: LEAVE when a session is open, else HITEC D
 *        or the port's OFF.
 * @param s The sequence.  @param now The clock.
 */
static void after_connect(snb_t *s, uint32_t now)
{
    s->t0 = now;
    if (s->io.leave(s->io.ctx, s->fam)) {
        s->st = (uint8_t)SNB_ST_LEAVE;
    } else if (s->hitec_next) {
        s->hitec_next = false;
        s->fam = (uint8_t)SNB_FAM_HITEC;
        s->st = (uint8_t)SNB_ST_SETTLE;
    } else {
        to_off(s, now);
    }
}

/**
 * @brief SETTLE: CONNECT once the feed names the port.
 * @param s The sequence.  @param now The clock.
 */
static void settle(snb_t *s, uint32_t now)
{
    const snb_io_t *io = &s->io;
    if (!io->settled(io->ctx, s->fam, s->k)) {
        if ((uint32_t)(now - s->t0) >= SNB_SETTLE_MS) {
            s->res[s->k - 1u] = (uint8_t)SNB_RES_NOT_READY;
            to_off(s, now);
        }
        return;
    }
    const char *why = io->why(io->ctx);
    if (why != NULL && io->passing(io->ctx) && (uint32_t)(now - s->t0) < SNB_SNAP_MS) {
        return;   /* the snapshot comes after the session before */
    }
    if (why == NULL && io->connect(io->ctx, s->fam)) {
        s->st = (uint8_t)SNB_ST_CONNECT;
        s->t0 = now;
        return;
    }
    why = io->why(io->ctx);
    snprintf(s->why, sizeof(s->why), "%s", why != NULL ? why : "");
    s->res[s->k - 1u] = (uint8_t)SNB_RES_REFUSED;
    to_off(s, now);
}

/**
 * @brief CONNECT: its end read.
 * @param s The sequence.  @param now The clock.
 */
static void connecting(snb_t *s, uint32_t now)
{
    const snb_io_t *io = &s->io;
    const uint8_t p = io->poll(io->ctx, s->fam);
    uint8_t *res = &s->res[s->k - 1u];
    if (p == (uint8_t)SNB_POLL_OK) {
        io->ident(io->ctx, s->fam, s->ident[s->k - 1u], SNB_IDENT);
        *res = s->fam == (uint8_t)SNB_FAM_KST ? (uint8_t)SNB_RES_KST
                                              : (uint8_t)SNB_RES_HITEC;
        after_connect(s, now);
    } else if (p == (uint8_t)SNB_POLL_FAILED) {
        const bool none = io->no_servo(io->ctx, s->fam);
        s->hitec_next = none && s->fam == (uint8_t)SNB_FAM_KST;
        *res = s->hitec_next ? (uint8_t)SNB_RES_NONE
               : none        ? (uint8_t)SNB_RES_NO_SERVO
                             : (uint8_t)SNB_RES_FAILED;
        after_connect(s, now);
    } else if ((uint32_t)(now - s->t0) >= SNB_STEP_MS) {
        finish(s, (uint8_t)SNB_END_STEP_LATE);
    }
}

bool snb_start(snb_t *s, int target, uint16_t on, uint32_t now)
{
    if (s == NULL || snb_running(s)) {
        return false;
    }
    memset(s->res, 0, sizeof(s->res));
    memset(s->ident, 0, sizeof(s->ident));
    s->why[0] = '\0';
    s->target0 = target;
    s->k = 0u;
    s->end = (uint8_t)SNB_END_NONE;
    s->end_k = 0u;
    s->st = (uint8_t)SNB_ST_ALL_OFF;
    s->t0 = now;
    if ((on & SNB_ALL) != 0u) {
        s->io.ports_off(s->io.ctx, (uint16_t)(on & SNB_ALL));
    }
    return true;
}

void snb_step(snb_t *s, const snb_in_t *in, uint32_t now)
{
    if (!snb_running(s)) {
        return;
    }
    const srv_view_t *v = in != NULL ? in->v : NULL;
    if (v == NULL || !srvn_up(v)) {
        finish(s, (uint8_t)SNB_END_LINK);
        return;
    }
    if (v->stopped) {
        finish(s, (uint8_t)SNB_END_STOP);
        return;
    }
    const uint32_t age = (uint32_t)(now - s->t0);
    if (s->st != (uint8_t)SNB_ST_ALL_OFF && (v->f.port_on & SNB_ALL & ~bit_of(s->k)) != 0u) {
        finish(s, (uint8_t)SNB_END_SECOND);   /* one port on at a time */
        return;
    }
    switch (s->st) {
    case SNB_ST_ALL_OFF:
    case SNB_ST_OFF: {
        const uint16_t want = s->st == (uint8_t)SNB_ST_ALL_OFF ? SNB_ALL : bit_of(s->k);
        if ((v->f.port_on & want) == 0u) {
            next(s, in, now);
        } else if (age >= SNB_OFF_MS) {
            finish(s, (uint8_t)SNB_END_OFF_LATE);
        }
        break;
    }
    case SNB_ST_SETTLE:
        settle(s, now);
        break;
    case SNB_ST_CONNECT:
        connecting(s, now);
        break;
    default: {   /* SNB_ST_LEAVE */
        const uint8_t p = s->io.poll(s->io.ctx, s->fam);
        if (p == (uint8_t)SNB_POLL_BUSY) {
            if (age >= SNB_STEP_MS) {
                finish(s, (uint8_t)SNB_END_STEP_LATE);
            }
        } else if (s->hitec_next) {
            s->hitec_next = false;
            s->fam = (uint8_t)SNB_FAM_HITEC;
            s->st = (uint8_t)SNB_ST_SETTLE;
            s->t0 = now;
        } else {
            to_off(s, now);
        }
        break;
    }
    }
}

void snb_leave(snb_t *s, uint8_t end)
{
    if (snb_running(s)) {
        finish(s, end);
    }
}

void snb_counts(const snb_t *s, unsigned *read, unsigned *skipped)
{
    unsigned r = 0u, sk = 0u;
    for (unsigned i = 0; s != NULL && i < SNB_PORTS; ++i) {
        r += (s->res[i] == (uint8_t)SNB_RES_KST || s->res[i] == (uint8_t)SNB_RES_HITEC) ? 1u : 0u;
        sk += s->res[i] >= (uint8_t)SNB_RES_SKIP_BEC && s->res[i] <= (uint8_t)SNB_RES_SKIP_NO_PORT
                  ? 1u : 0u;
    }
    if (read != NULL) {
        *read = r;
    }
    if (skipped != NULL) {
        *skipped = sk;
    }
}
