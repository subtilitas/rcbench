/**
 * @file
 * @brief The servo programmers on the servo node's ports (rio_prog.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rio_prog.h"
#include "rio_prog_test.h"

#include <string.h>

#include "link_page_ids.h"
#include "link_pages_hitec.h"
#include "link_pages_identity.h"
#include "link_pages_kst.h"
#include "link_port.h"
#include "out_bind.h"
#include "port_ref_node.h"

_Static_assert(RIO_PROG_NO_PORT == RIO_NO_PPORT, "one value for no port");

void rio_prog_init(rio_prog_t *p)
{
    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof(*p));
    kst_link_init(&p->kst);
    hitec_link_init(&p->hitec);
    hitec_rx_link_init(&p->rx);
}

void rio_prog_on_claim(rio_prog_t *p, rio_prog_claim_fn fn, void *ctx)
{
    if (p == NULL) {
        return;
    }
    p->claim = fn;
    p->claim_ctx = ctx;
}

/**
 * @brief The PIN of the node's programming port @p port, as the snapshot
 *        reads it.
 * @param s    The snapshot.
 * @param port 0 to LINK_PG_PORTS_MAX - 1.
 * @return The GPIO; LINK_PG_PIN_NONE for none or a port the page has not.
 */
static uint16_t snap_pin(const rio_snap_t *s, uint8_t port)
{
    if (!s->have_prog || port >= s->prog[LINK_PG_COUNT]
        || (s->prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(port)) != 0u) {
        return LINK_PG_PIN_NONE;
    }
    return s->prog[LINK_PG_REG(port, LINK_PG_PIN)];
}

uint8_t rio_prog_port_of(const rio_snap_t *s, uint8_t board, unsigned k)
{
    if (s == NULL) {
        return RIO_PROG_NO_PORT;
    }
    const uint8_t gpio = port_ref_node_gpio(board, k);
    if (gpio == PORT_REF_NO_GPIO) {
        return RIO_PROG_NO_PORT;
    }
    return rio_snap_pport(s, gpio);
}

/**
 * @brief Whether the node's programming port @p port is a DShot throttle.
 * @param s The snapshot.  @param port The port.
 * @return true when the node's programming port @p port is a DShot throttle.
 */
static bool snap_dshot(const rio_snap_t *s, uint8_t port)
{
    const bool func = s->have_id
                      && s->id[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_PROG_FUNC;
    return func && LINK_PG_FN_IS_DSHOT(s->prog[LINK_PG_FUNC(port)]);
}

/**
 * @brief Whether the node's KST page holds a port or runs an operation.
 * @param p The module.
 * @return true when the node's KST page holds a port or runs an operation.
 */
static bool kst_held(const rio_prog_t *p)
{
    kst_link_readout_t rd;
    kst_link_readout(&p->kst, &rd);
    switch (rd.phase) {
    case KST_LINK_SENDING:
    case KST_LINK_RUNNING:
    case KST_LINK_FETCHING:
    case KST_LINK_PLANNING:
        return true;
    case KST_LINK_READY:
        return rd.known && rd.port != LINK_KST_PWM;
    case KST_LINK_NO_PAGE:
        return rd.was_held;
    default:
        return false;
    }
}

/**
 * @brief Whether the node's HITEC page holds a port or runs a request.
 * @param p The module.
 * @return true when the node's HITEC page holds a port or runs a request.
 */
static bool hitec_held(const rio_prog_t *p)
{
    hitec_link_readout_t rd;
    hitec_link_readout(&p->hitec, &rd);
    switch (rd.phase) {
    case HITEC_LINK_READY:
        return rd.known && rd.held;
    case HITEC_LINK_DOWN:
    case HITEC_LINK_NO_PAGE:
    case HITEC_LINK_SYNC:
        return false;
    default:
        return true;
    }
}

bool rio_prog_classic_ok(const rio_prog_t *p)
{
    hitec_link_readout_t rd;
    if (p == NULL) {
        return false;
    }
    hitec_link_readout(&p->hitec, &rd);
    return rd.minor >= LINK_MINOR_HITEC_ENTRY;
}

bool rio_prog_held(const rio_prog_t *p)
{
    return p != NULL && (kst_held(p) || hitec_held(p));
}

/**
 * @brief Why a session on the target's node port does not start, the
 *        other programmer's hold left out.
 * @param r  The context.
 * @param in What the other tasks say.
 * @param in_session A step of the session that holds the port: the
 *        snapshot it paused counts at any age (rio_hold()), as long as
 *        one completed and read the PROG page.
 * @return rio_prog_why_t.
 */
static uint8_t why_node(const rio_t *r, const rio_prog_in_t *in,
                        bool in_session)
{
    if (in->k < 1u || in->k > PORT_REF_NODE_PORTS) {
        return RIO_PROG_NO_TARGET;
    }
    if (!r->up) {
        return RIO_PROG_NO_TUNNEL;
    }
    const bool fresh = in_session ? r->snap.complete
                                  : rio_snap_fresh(&r->snap, in->now);
    if (!fresh || !r->snap.have_prog) {
        return RIO_PROG_NO_SNAP;
    }
    if (in->board != (uint8_t)OUTBIND_BOARD_RSN9) {
        return RIO_PROG_NOT_BOARD;
    }
    const uint8_t port = rio_prog_port_of(&r->snap, in->board, in->k);
    if (port == RIO_PROG_NO_PORT) {
        return RIO_PROG_NO_PORT_PIN;
    }
    if (snap_dshot(&r->snap, port)) {
        return RIO_PROG_PORT_DSHOT;
    }
    if (in->off_late) {
        return RIO_PROG_OFF_LATE;
    }
    if (in->stopped) {
        return RIO_PROG_STOPPED;
    }
    if (in->local_armed) {
        return RIO_PROG_LOCAL_ARMED;
    }
    if (in->node_armed) {
        return RIO_PROG_NODE_ARMED;
    }
    return RIO_PROG_OK;
}

/**
 * @brief rio_prog_why(), the start @p in_session as why_node() takes it.
 * @param p The state.
 * @param r The context.
 * @param in What it sees.
 * @param in_session The snapshot of a step before counts.
 * @return RIO_PROG_*.
 */
static uint8_t why_start(const rio_prog_t *p, const rio_t *r,
                         const rio_prog_in_t *in, bool in_session)
{
    const uint8_t why = why_node(r, in, in_session);
    if (why == RIO_PROG_OK && (kst_held(p) || hitec_held(p) || in->ext_held)) {
        return RIO_PROG_OTHER_HELD;
    }
    return why;
}

uint8_t rio_prog_why(const rio_prog_t *p, const rio_t *r,
                     const rio_prog_in_t *in)
{
    if (p == NULL || r == NULL || in == NULL) {
        return RIO_PROG_NO_TARGET;
    }
    return why_start(p, r, in, false);
}

/**
 * @brief The target's node programming port, or RIO_PROG_NO_PORT.
 * @param r  The context.
 * @param in What the other tasks say.
 * @return The port.
 */
static uint8_t target_port(const rio_t *r, const rio_prog_in_t *in)
{
    return rio_prog_port_of(&r->snap, in->board, in->k);
}

void rio_prog_kst_cmd(rio_prog_t *p, const rio_t *r, const rio_prog_in_t *in,
                      const kst_prog_cmd_t *c)
{
    if (p == NULL || r == NULL || in == NULL || c == NULL) {
        return;
    }
    if (c->kind == KST_PROG_CMD_ABORT) {
        kst_link_abort(&p->kst);
        return;
    }
    if (c->kind == KST_PROG_CMD_FETCH) {
        (void)kst_link_fetch(&p->kst);
        return;
    }
    kst_link_start_t a;
    const bool takes = c->req.op == LINK_KST_OP_ENTER
                       || c->req.op == LINK_KST_OP_REBOOT;
    /* A REBOOT in the session that holds the port is LEAVE's power cycle
     * after a write (kst_prog_leave()): the node's own gates only, the
     * session's hold not counted against it. */
    const bool own = c->req.op == LINK_KST_OP_REBOOT && kst_held(p)
                     && !hitec_held(p);
    const bool second = p->cycle && c->req.op == LINK_KST_OP_ENTER
                        && c->req.port == p->cycle_port && r->gen == p->cycle_gen
                        && in->now - p->cycle_ms < RIO_PROG_CYCLE_MS;
    const uint8_t why = own ? why_node(r, in, true)
                            : why_start(p, r, in, second);
    /* A session is for the port it was pressed for: another one picked, or
     * S<k> on another programming port of the node, starts nothing. */
    const bool moved = c->req.session
                       && (c->at.node != in->k
                           || (why == RIO_PROG_OK
                               && c->req.port != target_port(r, in)));
    if (kst_prog_cmd_late(c, in->errors, in->offs)) {
        a = KST_LINK_START_ERROR;
    } else if (moved) {
        a = KST_LINK_START_MOVED;
    } else if (takes && why != RIO_PROG_OK) {
        a = KST_LINK_START_BUSY;
    } else if (c->req.port != target_port(r, in)) {
        a = KST_LINK_START_ARG;
    } else {
        a = kst_link_start(&p->kst, &c->req);
    }
    p->cycle = c->req.op == LINK_KST_OP_REBOOT && !own
               && a == KST_LINK_START_OK;
    p->cycle_port = c->req.port;
    p->cycle_ms = in->now;
    p->cycle_gen = r->gen;
    p->kst_answer = (uint8_t)a;
    p->kst_answer_id = c->id;
}

/**
 * @brief Whether the setting's receive mode is still to reach the node: a
 *        PRECHARGE or PULL-UP asked and not acknowledged.
 * @param p  The module.
 * @param in What the other tasks say.
 * @return true then: an OPEN waits.
 */
static bool rx_owed(rio_prog_t *p, const rio_prog_in_t *in)
{
    hitec_rx_link_want(&p->rx, in->rx_mode);
    return hitec_rx_link_mark(&p->rx) == HITEC_RX_LINK_PENDING;
}

void rio_prog_hitec_cmd(rio_prog_t *p, const rio_t *r,
                        const rio_prog_in_t *in, const hitec_prog_cmd_t *c)
{
    if (p == NULL || r == NULL || in == NULL || c == NULL) {
        return;
    }
    if (c->kind == HITEC_PROG_CMD_ABORT) {
        hitec_link_abort(&p->hitec);
        return;
    }
    /* A CLOSE takes any port the page holds, as on the local page; an
     * unknown kind and another port than the target's are ARG. */
    const bool other = c->port != target_port(r, in)
                       && c->kind != HITEC_PROG_CMD_CLOSE;
    hitec_link_start_t a = HITEC_LINK_START_ARG;
    /* A classic OPEN on a node IOmcu below 4.47 is ARG: its entry's second
     * `+` comes 250 to 267ms after the first, and no step through the
     * tunnel meets it (prog_node_classic_why()).  From 4.47 the node's
     * page takes both `+` in one step. */
    const bool classic = c->kind == HITEC_PROG_CMD_OPEN
                         && c->family == (uint8_t)HITEC_CLASSIC
                         && !rio_prog_classic_ok(p);
    /* An OPEN takes the receive mode the node holds: none while the
     * setting's is not acknowledged yet (rx_owed()).  A POWER step ends with
     * the supply on: none while an OFF of the node is late. */
    const bool open = c->kind == HITEC_PROG_CMD_OPEN
                      && (rio_prog_why(p, r, in) != RIO_PROG_OK || rx_owed(p, in));
    const bool power = c->kind == HITEC_PROG_CMD_STEP && in->off_late
                       && c->step.kind == HITEC_SES_STEP_POWER;
    /* An OPEN is for the port it was pressed for, as KST's CONNECT. */
    const bool moved = c->kind == HITEC_PROG_CMD_OPEN
                       && (c->at.node != in->k || (!open && other));
    if (hitec_prog_cmd_late(c, in->errors, in->offs)) {
        a = HITEC_LINK_START_ERROR;
    } else if (moved) {
        a = HITEC_LINK_START_MOVED;
    } else if (open || power) {
        a = HITEC_LINK_START_BUSY;
    } else if (!other && !classic) {
        switch (c->kind) {
        case HITEC_PROG_CMD_OPEN:
            a = hitec_link_open(&p->hitec, c->port, c->family, c->drive,
                                c->id);
            break;
        case HITEC_PROG_CMD_STEP:
            a = hitec_link_step(&p->hitec, c->port, &c->step, c->mv, c->ma,
                                c->id);
            break;
        case HITEC_PROG_CMD_CLEAR:
            a = hitec_link_clear(&p->hitec, c->port, c->id);
            break;
        case HITEC_PROG_CMD_CLOSE:
            a = hitec_link_close(&p->hitec, c->port, c->id);
            break;
        default:
            break;
        }
    }
    p->ht_answer = (uint8_t)a;
    p->ht_answer_id = c->id;
}

void rio_prog_busy(rio_prog_t *p, bool hitec, uint32_t id)
{
    if (p == NULL) {
        return;
    }
    if (hitec) {
        p->ht_answer = (uint8_t)HITEC_LINK_START_BUSY;
        p->ht_answer_id = id;
    } else {
        p->kst_answer = (uint8_t)KST_LINK_START_BUSY;
        p->kst_answer_id = id;
    }
}

int rio_prog_xchg(rio_t *r, bool write, uint8_t page, uint8_t off, uint8_t n,
                  const uint16_t *wregs, uint16_t *regs)
{
    link_msg_t reply;
    memset(&reply, 0, sizeof(reply));
    const bool answered =
        write ? link_write_acked(rio_host(r), rio_port(r), page, off, n, wregs,
                                 &reply)
              : link_read_split(rio_host(r), rio_port(r), page, off, n,
                                &reply);
    if (!answered) {
        return KST_LINK_NO_ANSWER;
    }
    if (reply.op == LINK_OP_NACK) {
        return (int)reply.regs[0];
    }
    if (!write) {
        if (reply.op != LINK_OP_DATA || reply.count < n) {
            return KST_LINK_NO_ANSWER;
        }
        memcpy(regs, reply.regs, (size_t)n * sizeof(regs[0]));
    }
    return KST_LINK_ACK;
}

_Static_assert(KST_LINK_ACK == HITEC_LINK_ACK
                   && KST_LINK_NO_ANSWER == HITEC_LINK_NO_ANSWER,
               "one exchange serves both modules");

/**
 * @brief The HITEC module's exchange (hitec_link_xchg_fn).
 * @param ctx  The context.
 * @param x    The exchange.
 * @param regs Receives a read's registers.
 * @return As rio_prog_xchg().
 */
static int hitec_xchg(void *ctx, const hitec_link_xfer_t *x, uint16_t *regs)
{
    return rio_prog_xchg((rio_t *)ctx, x->write, x->page, x->off, x->n,
                         x->regs, regs);
}

/**
 * @brief The link's state: both modules lost or come up; a loss while
 *        held counted.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 */
static void follow_link(rio_prog_t *p, const rio_t *r, const rio_prog_in_t *in)
{
    if (!r->up || (p->came && r->gen != p->gen)) {
        if (p->came) {
            if (p->held && !in->stopped) {
                ++p->errors;
            }
            kst_link_lost(&p->kst);
            hitec_link_lost(&p->hitec);
            hitec_rx_link_lost(&p->rx);
            p->came = false;
        }
        if (!r->up) {
            return;
        }
    }
    if (!p->came && r->snap.have_id) {
        const uint16_t minor = r->snap.id[LINK_ID_PROTOCOL_MINOR];
        kst_link_came_up(&p->kst, minor);
        hitec_link_came_up(&p->hitec, minor);
        hitec_rx_link_came_up(&p->rx, minor);
        p->came = true;
        p->gen = r->gen;
    }
}

/**
 * @brief The node's Hitec receive mode (register 23, hitec_rx_link.h): the
 *        setting's written while owed, one write a pass, before any HITEC
 *        exchange of the pass.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 */
static void rx_service(rio_prog_t *p, rio_t *r, const rio_prog_in_t *in)
{
    uint16_t v = 0u;
    hitec_rx_link_want(&p->rx, in->rx_mode);
    if (hitec_rx_link_next(&p->rx, in->now, &v)) {
        /* rio_prog_xchg()'s ACK 0, NACK reason and NO_ANSWER -1 are
         * hitec_rx_link_done()'s results as they stand. */
        hitec_rx_link_done(&p->rx,
                           rio_prog_xchg(r, true, LINK_PAGE_HITEC,
                                         LINK_HT_W_RX_MODE, 1u, &v, NULL),
                           in->now);
    }
}

void rio_prog_pass(rio_prog_t *p, rio_t *r, const rio_prog_in_t *in)
{
    if (p == NULL || r == NULL || in == NULL) {
        return;
    }
    follow_link(p, r, in);
    if (!p->stops_any || in->stops != p->stops) {
        if (p->stops_any) {
            kst_link_abort(&p->kst);
            hitec_link_abort(&p->hitec);
        }
        p->stops = in->stops;
        p->stops_any = true;
    }
    if (in->errors != p->errors_in || in->offs != p->offs_in) {
        p->errors_in = in->errors;
        p->offs_in = in->offs;
        kst_link_error(&p->kst);
        hitec_link_error(&p->hitec);
    }
    /* The tunnel is held once a snapshot completed on this link: a session
     * found holding a port after a new link lets the pins be read first. */
    bool held = rio_prog_held(p);
    const bool can_hold = r->snap.complete;
    /* An ESC wire or YGE session on a node port (ext_held) keeps the
     * tunnel held through this half's exchanges too. */
    const bool keep = in->ext_held;
    if (p->claim != NULL) {
        p->claim(p->claim_ctx, held);
    }
    if (p->came && (in->k != 0u || held)) {
        rio_hold(r, (held || keep) && can_hold);
        for (unsigned i = 0u; i < RIO_PROG_PASS_MAX; ++i) {
            kst_link_xfer_t x;
            if (!kst_link_next(&p->kst, in->now, &x)) {
                break;
            }
            uint16_t regs[LINK_MAX_REGS];
            const int res = rio_prog_xchg(r, x.write, x.page, x.off, x.n,
                                          x.regs, regs);
            kst_link_done(&p->kst, res,
                          (!x.write && res == KST_LINK_ACK) ? regs : NULL);
            if (res == KST_LINK_NO_ANSWER) {
                break;
            }
            /* An operation that went on its way in this pass holds the
             * tunnel from its next exchange on. */
            rio_hold(r, can_hold && (keep || rio_prog_held(p)));
        }
        rx_service(p, r, in);
        (void)hitec_link_service(&p->hitec, in->now, hitec_xchg, r);
        held = rio_prog_held(p);
    }
    rio_hold(r, (held || keep) && can_hold);
    p->held = held;
}

bool rio_prog_routes(uint8_t k, bool servo_held, bool local)
{
    return servo_held || (k != 0u && !local);
}

uint32_t rio_prog_errors(const rio_prog_t *p)
{
    return p != NULL ? p->errors + kst_link_faults(&p->kst) : 0u;
}

void rio_prog_publish(rio_prog_t *p, const rio_t *r, const rio_prog_in_t *in,
                      rio_prog_pub_t *out)
{
    if (p == NULL || r == NULL || in == NULL || out == NULL) {
        return;
    }
    if (kst_link_outcome(&p->kst, &p->kst_outcome)) {
        ++p->kst_outcomes;
    }
    if (hitec_link_outcome(&p->hitec, &p->ht_outcome)) {
        ++p->ht_outcomes;
    }
    memset(out, 0, sizeof(*out));
    out->k = in->k;
    out->pport = target_port(r, in);
    out->why = rio_prog_why(p, r, in);
    out->held = rio_prog_held(p);
    out->port_on = in->port_on && in->k >= 1u && in->k <= PORT_REF_NODE_PORTS;
    for (uint8_t port = 0u; port < LINK_PG_PORTS_MAX; ++port) {
        const uint16_t pin = snap_pin(&r->snap, port);
        out->pins[port] = pin >= 0xFFu ? 0xFFu : (uint8_t)pin;
    }
    kst_link_readout(&p->kst, &out->kst_rd);
    out->have_image = kst_link_image(&p->kst, &out->image);
    out->have_backup = kst_link_backup(&p->kst, &out->backup);
    out->kst_answer_id = p->kst_answer_id;
    out->kst_answer = p->kst_answer;
    out->kst_outcomes = p->kst_outcomes;
    out->kst_outcome = p->kst_outcome;
    hitec_link_readout(&p->hitec, &out->ht_rd);
    out->ht_answer_id = p->ht_answer_id;
    out->ht_answer = p->ht_answer;
    out->ht_outcomes = p->ht_outcomes;
    out->ht_outcome = p->ht_outcome;
    out->errors = rio_prog_errors(p);
}

/**
 * @brief The target and the pins of a feed.
 * @param pub    The publication.
 * @param target Receives 1 + the port, 0 without one.
 * @param pins   Receives the pins.
 * @param known  Receives which are known.
 */
static void feed_ports(const rio_prog_pub_t *pub, uint8_t *target,
                       uint8_t *pins, uint8_t *known)
{
    *target = pub->pport < LINK_PG_PORTS_MAX ? (uint8_t)(pub->pport + 1u)
                                             : 0u;
    *known = 0u;
    for (uint8_t port = 0u; port < LINK_PG_PORTS_MAX; ++port) {
        pins[port] = pub->pins[port];
        if (pub->pins[port] != 0xFFu) {
            *known |= (uint8_t)(1u << port);
        }
    }
}

void rio_prog_kst_feed(const rio_prog_pub_t *pub, kst_prog_feed_t *f)
{
    if (pub == NULL || f == NULL) {
        return;
    }
    f->rd = pub->kst_rd;
    f->have_image = pub->have_image;
    f->image = pub->image;
    f->have_backup = pub->have_backup;
    f->backup = pub->backup;
    f->answer_id = pub->kst_answer_id;
    f->answer = (kst_link_start_t)pub->kst_answer;
    f->outcomes = pub->kst_outcomes;
    f->outcome = pub->kst_outcome;
    feed_ports(pub, &f->target, f->port_pin, &f->port_pin_known);
    f->node = pub->k;
    f->supply_read = false;
    f->fixed_on = pub->port_on;
}

void rio_prog_kst_begin(const rio_prog_pub_t *pub, kst_prog_feed_t *f)
{
    if (f != NULL) {
        memset(f, 0, sizeof(*f));
        rio_prog_kst_feed(pub, f);
    }
}

void rio_prog_hitec_feed(const rio_prog_pub_t *pub, hitec_prog_feed_t *f)
{
    if (pub == NULL || f == NULL) {
        return;
    }
    f->rd = pub->ht_rd;
    f->answer_id = pub->ht_answer_id;
    f->answer = pub->ht_answer;
    f->outcomes = pub->ht_outcomes;
    f->outcome = pub->ht_outcome;
    feed_ports(pub, &f->target, f->port_pin, &f->port_pin_known);
    f->node = pub->k;
    f->supply_read = false;
    f->fixed_on = pub->port_on;
}

/**
 * @brief Whether an answer is newer than the one a feed carries.
 * @param id   Its command's id; 0 none.
 * @param have The feed's answer_id; 0 none.
 * @return true then; the ids wrap at 2^32.
 */
static bool newer(uint32_t id, uint32_t have)
{
    return id != 0u && (have == 0u || (int32_t)(id - have) > 0);
}

void rio_prog_hitec_answer(hitec_prog_feed_t *f, uint32_t id, uint8_t answer)
{
    if (f != NULL && newer(id, f->answer_id)) {
        f->answer_id = id;
        f->answer = answer;
    }
}

void rio_prog_kst_answer(kst_prog_feed_t *f, uint32_t id, uint8_t answer)
{
    if (f != NULL && newer(id, f->answer_id)) {
        f->answer_id = id;
        f->answer = (kst_link_start_t)answer;
    }
}

void rio_prog_hitec_refusal(hitec_prog_feed_t *f, uint32_t id)
{
    rio_prog_hitec_answer(f, id, (uint8_t)HITEC_LINK_START_BUSY);
}
