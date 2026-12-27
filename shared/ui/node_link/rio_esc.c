/**
 * @file
 * @brief The ESC programmers on the servo node's ports (rio_esc.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rio_esc.h"

#include <string.h>

#include "link_msg.h"
#include "link_pages_esc.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_bind.h"
#include "port_ref.h"
#include "rio_prog.h"

_Static_assert(ESC_LINK_ACK == KST_LINK_ACK && YGE_LINK_ACK == KST_LINK_ACK
                   && ESC_LINK_NO_ANSWER == KST_LINK_NO_ANSWER
                   && YGE_LINK_NO_ANSWER == KST_LINK_NO_ANSWER,
               "rio_prog_xchg() serves the ESC wire and YGE modules");

void rio_esc_init(rio_esc_t *p)
{
    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof(*p));
    esc_link_init(&p->esc);
    yge_link_init(&p->yge);
}

void rio_esc_on_claim(rio_esc_t *p, rio_prog_claim_fn fn, void *ctx)
{
    if (p == NULL) {
        return;
    }
    p->claim = fn;
    p->claim_ctx = ctx;
}

/**
 * @brief Whether OUTPUTS slot @p sl renders a throttle channel on @p gpio.
 * @param s    The snapshot.
 * @param sl   0 to LINK_OUT_SLOTS_ALL - 1.
 * @param gpio The pin.
 * @return true then.
 */
static bool slot_throttle_on(const rio_snap_t *s, unsigned sl, uint8_t gpio)
{
    const uint16_t *o = &s->out[(size_t)sl * LINK_OS_STRIDE];
    if (o[LINK_OS_DRIVER] == (uint16_t)LINK_DRIVER_NONE
        || o[LINK_OS_PIN] != gpio) {
        return false;
    }
    const unsigned first = LINK_OS_FIRST(o[LINK_OS_RANGE]);
    const unsigned n = LINK_OS_CHANNELS(o[LINK_OS_RANGE]);
    for (unsigned c = first; c < first + n && c < LINK_OUT_CHANNELS_ALL; ++c) {
        if (s->cfg[(size_t)c * LINK_CC_STRIDE + LINK_CC_ROLE]
            == (uint16_t)LINK_CC_ROLE_THROTTLE) {
            return true;
        }
    }
    return false;
}

uint16_t rio_esc_target_of(const rio_snap_t *s, uint8_t board, unsigned k)
{
    if (s == NULL || !s->have_out || !s->have_cfg || !s->have_prog) {
        return RIO_ESC_NO_TARGET;
    }
    const uint8_t gpio = port_ref_node_gpio(board, k);
    if (gpio == PORT_REF_NO_GPIO) {
        return RIO_ESC_NO_TARGET;
    }
    for (unsigned sl = 0u; sl < LINK_OUT_SLOTS_ALL; ++sl) {
        if (slot_throttle_on(s, sl, gpio)) {
            return (uint16_t)sl;
        }
    }
    const uint8_t port = rio_prog_port_of(s, board, k);
    const bool func = s->have_id
                      && s->id[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_PROG_FUNC;
    if (port != RIO_PROG_NO_PORT && func
        && LINK_PG_FN_IS_DSHOT(s->prog[LINK_PG_FUNC(port)])) {
        return (uint16_t)(LINK_EW_TARGET_PORT | port);
    }
    return RIO_ESC_NO_TARGET;
}

uint8_t rio_esc_yge_port_of(const rio_snap_t *s, uint8_t board, unsigned k)
{
    const uint8_t port = rio_prog_port_of(s, board, k);
    return port == RIO_PROG_NO_PORT ? RIO_ESC_NO_PORT : port;
}

/**
 * @brief Whether the node's ESC_WIRE page holds a pin or runs a request.
 * @param p The module.  @return true then.
 */
static bool esc_held(const rio_esc_t *p)
{
    esc_link_readout_t rd;
    esc_link_readout(&p->esc, &rd);
    switch (rd.phase) {
    case ESC_LINK_SENDING:
    case ESC_LINK_RUNNING:
    case ESC_LINK_FETCHING:
        return true;
    case ESC_LINK_READY:
    case ESC_LINK_SYNC:
        return rd.known && rd.held;
    default:
        return false;
    }
}

/**
 * @brief Whether the node's YGE_PROG page holds a pin or runs a request.
 * @param p The module.  @return true then.
 */
static bool yge_held(const rio_esc_t *p)
{
    yge_link_readout_t rd;
    yge_link_readout(&p->yge, &rd);
    switch (rd.phase) {
    case YGE_LINK_SENDING:
    case YGE_LINK_RUNNING:
    case YGE_LINK_FETCHING:
        return true;
    case YGE_LINK_READY:
    case YGE_LINK_SYNC:
        return rd.known && rd.held;
    default:
        return false;
    }
}

bool rio_esc_held(const rio_esc_t *p)
{
    return p != NULL && (esc_held(p) || yge_held(p));
}

/**
 * @brief Whether a page's node port has its target on the node.
 * @param r   The context.
 * @param in  What the other tasks say.
 * @param yge The YGE page's.
 * @return true then.
 */
static bool has_target(const rio_t *r, const rio_esc_in_t *in, bool yge)
{
    return yge ? rio_esc_yge_port_of(&r->snap, in->board, in->yge_k)
                     != RIO_ESC_NO_PORT
               : rio_esc_target_of(&r->snap, in->board, in->esc_k)
                     != RIO_ESC_NO_TARGET;
}

uint8_t rio_esc_why(const rio_esc_t *p, const rio_t *r,
                    const rio_esc_in_t *in, bool yge)
{
    if (p == NULL || r == NULL || in == NULL) {
        return RIO_ESC_NO_NODE;
    }
    const uint8_t k = yge ? in->yge_k : in->esc_k;
    uint8_t why = RIO_ESC_OK;
    if (k < 1u || k > PORT_REF_NODE_PORTS) {
        why = RIO_ESC_NO_NODE;
    } else if (!r->up) {
        why = RIO_ESC_NO_TUNNEL;
    } else if (in->ext_held || esc_held(p) || yge_held(p)) {
        /* Ahead of the snapshot: a session pauses it. */
        why = RIO_ESC_OTHER_HELD;
    } else if (!rio_snap_fresh(&r->snap, in->now) || !r->snap.have_prog) {
        why = RIO_ESC_NO_SNAP;
    } else if (in->board != (uint8_t)OUTBIND_BOARD_RSN9) {
        why = RIO_ESC_NOT_BOARD;
    } else if (!has_target(r, in, yge)) {
        why = RIO_ESC_NO_PIN;
    } else if ((in->bec & (1u << (k - 1u))) != 0u) {
        why = RIO_ESC_BEC;
    } else if (in->off_late) {
        why = RIO_ESC_OFF_LATE;
    } else if (in->stopped) {
        why = RIO_ESC_STOPPED;
    } else if (in->local_armed) {
        why = RIO_ESC_LOCAL_ARMED;
    } else if (in->node_armed) {
        why = RIO_ESC_NODE_ARMED;
    }
    return why;
}

void rio_esc_esc_cmd(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in,
                     const esc_prog_cmd_t *c)
{
    if (p == NULL || r == NULL || in == NULL || c == NULL) {
        return;
    }
    esc_link_start_t a = ESC_LINK_START_ARG;
    esc_link_t *l = &p->esc;
    if (esc_prog_cmd_late(c, in->errors, in->offs)) {
        p->esc_answer = (uint8_t)ESC_LINK_START_ERROR;
        p->esc_answer_id = c->id;
        return;
    }
    switch (c->kind) {
    case ESC_PROG_CMD_OPEN:
        if (c->target != (uint16_t)(ESC_PROG_TARGET_NODE | in->esc_k)) {
            a = ESC_LINK_START_MOVED;   /* another port picked since */
        } else if (rio_esc_why(p, r, in, false) != RIO_ESC_OK) {
            a = ESC_LINK_START_BUSY;
        } else {
            a = esc_link_open(l, rio_esc_target_of(&r->snap, in->board,
                                                   in->esc_k), c->id);
            if (a == ESC_LINK_START_OK) {
                p->esc_k = in->esc_k;
            }
        }
        break;
    case ESC_PROG_CMD_ENTER:
        a = in->off_late ? ESC_LINK_START_BUSY
                         : esc_link_enter(l, &c->power, c->id);
        break;
    case ESC_PROG_CMD_POWERED:
        a = esc_link_powered(l, c->id);
        break;
    case ESC_PROG_CMD_READ:
        a = esc_link_read(l, c->id);
        break;
    case ESC_PROG_CMD_WRITE:
        a = esc_link_write(l, c->draft, c->len, c->reads, c->read_crc, c->id);
        break;
    case ESC_PROG_CMD_RESTORE:
        a = esc_link_restore(l, c->draft, c->len, c->identity, c->reads,
                             c->read_crc, c->id);
        break;
    case ESC_PROG_CMD_LEAVE:
        a = esc_link_leave(l, c->id);
        break;
    case ESC_PROG_CMD_CLEAR:
        a = esc_link_clear(l, c->id);
        break;
    case ESC_PROG_CMD_CLOSE:
        a = esc_link_close(l, c->id);
        break;
    default:
        esc_link_abort(l);
        return;
    }
    p->esc_answer = (uint8_t)a;
    p->esc_answer_id = c->id;
}

void rio_esc_yge_cmd(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in,
                     const yge_prog_cmd_t *c)
{
    if (p == NULL || r == NULL || in == NULL || c == NULL) {
        return;
    }
    yge_link_start_t a = YGE_LINK_START_ARG;
    yge_link_t *l = &p->yge;
    if (yge_prog_cmd_late(c, in->errors, in->offs)) {
        p->yge_answer = (uint8_t)YGE_LINK_START_ERROR;
        p->yge_answer_id = c->id;
        return;
    }
    switch (c->kind) {
    case YGE_PROG_CMD_OPEN:
        if (c->port != (uint8_t)(YGE_PROG_PORT_NODE + in->yge_k)) {
            a = YGE_LINK_START_MOVED;   /* another port picked since */
        } else if (rio_esc_why(p, r, in, true) != RIO_ESC_OK) {
            a = YGE_LINK_START_BUSY;
        } else {
            a = yge_link_open(l, rio_esc_yge_port_of(&r->snap, in->board,
                                                     in->yge_k), c->id);
            if (a == YGE_LINK_START_OK) {
                p->yge_k = in->yge_k;
            }
        }
        break;
    case YGE_PROG_CMD_ENTER:
        a = in->off_late ? YGE_LINK_START_BUSY
                         : yge_link_enter(l, &c->power, c->id);
        break;
    case YGE_PROG_CMD_HAND_DONE:
        a = yge_link_hand_done(l, c->id);
        break;
    case YGE_PROG_CMD_READ:
        a = yge_link_read(l, c->id);
        break;
    case YGE_PROG_CMD_WRITE:
        a = yge_link_write(l, c->draft, c->n, c->reads, c->read_crc, c->id);
        break;
    case YGE_PROG_CMD_LEAVE:
        a = yge_link_leave(l, c->id);
        break;
    case YGE_PROG_CMD_CLEAR:
        a = yge_link_clear(l, c->id);
        break;
    case YGE_PROG_CMD_CLOSE:
        a = yge_link_close(l, c->id);
        break;
    default:
        yge_link_abort(l);
        return;
    }
    p->yge_answer = (uint8_t)a;
    p->yge_answer_id = c->id;
}

void rio_esc_busy(rio_esc_t *p, bool yge, uint32_t id)
{
    if (p == NULL) {
        return;
    }
    if (yge) {
        p->yge_answer = (uint8_t)YGE_LINK_START_BUSY;
        p->yge_answer_id = id;
    } else {
        p->esc_answer = (uint8_t)ESC_LINK_START_BUSY;
        p->esc_answer_id = id;
    }
}

/**
 * @brief The link's state: both modules lost or come up; a loss while
 *        held counted.
 * @param p  The module.
 * @param r  The context.
 * @param in What the other tasks say.
 */
static void follow_link(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in)
{
    if (!r->up || (p->came && r->gen != p->gen)) {
        if (p->came) {
            if (p->held && !in->stopped) {
                ++p->errors;
            }
            esc_link_lost(&p->esc);
            yge_link_lost(&p->yge);
            p->came = false;
        }
        if (!r->up) {
            return;
        }
    }
    if (!p->came && r->snap.have_id) {
        const uint16_t minor = r->snap.id[LINK_ID_PROTOCOL_MINOR];
        esc_link_came_up(&p->esc, minor);
        yge_link_came_up(&p->yge, minor);
        p->came = true;
        p->gen = r->gen;
    }
}

/**
 * @brief Up to RIO_ESC_PASS_MAX exchanges of the ESC wire module.
 * @param p        The module.
 * @param r        The context.
 * @param now      The clock.
 * @param can_hold A snapshot completed on this link.
 * @param keep     Hold the tunnel whatever this module does.
 */
static void esc_turn(rio_esc_t *p, rio_t *r, uint32_t now, bool can_hold,
                     bool keep)
{
    for (unsigned i = 0u; i < RIO_ESC_PASS_MAX; ++i) {
        esc_link_xfer_t x;
        if (!esc_link_next(&p->esc, now, &x)) {
            break;
        }
        /* A request that went on its way holds the tunnel from its first
         * exchange on. */
        rio_hold(r, can_hold && (keep || rio_esc_held(p)));
        uint16_t regs[LINK_MAX_REGS];
        const int res = rio_prog_xchg(r, x.write, x.page, x.off, x.n, x.regs,
                                      regs);
        esc_link_done(&p->esc, res,
                      (!x.write && res == ESC_LINK_ACK) ? regs : NULL);
        if (res == ESC_LINK_NO_ANSWER) {
            break;
        }
    }
}

/**
 * @brief Up to RIO_ESC_PASS_MAX exchanges of the YGE module, as esc_turn().
 * @param p        The module.
 * @param r        The context.
 * @param now      The clock.
 * @param can_hold A snapshot completed on this link.
 * @param keep     Hold the tunnel whatever this module does.
 */
static void yge_turn(rio_esc_t *p, rio_t *r, uint32_t now, bool can_hold,
                     bool keep)
{
    for (unsigned i = 0u; i < RIO_ESC_PASS_MAX; ++i) {
        yge_link_xfer_t x;
        if (!yge_link_next(&p->yge, now, &x)) {
            break;
        }
        rio_hold(r, can_hold && (keep || rio_esc_held(p)));
        uint16_t regs[LINK_MAX_REGS];
        const int res = rio_prog_xchg(r, x.write, x.page, x.off, x.n, x.regs,
                                      regs);
        yge_link_done(&p->yge, res,
                      (!x.write && res == YGE_LINK_ACK) ? regs : NULL);
        if (res == YGE_LINK_NO_ANSWER) {
            break;
        }
    }
}

/**
 * @brief The pins that did not come back, counted once each with the node
 *        port of the session.
 * @param p The module.
 */
static void follow_not_back(rio_esc_t *p)
{
    uint16_t target = 0u;
    if (esc_link_not_back(&p->esc, &target)) {
        ++p->esc_not_back;
        p->esc_nb_k = p->esc_k;
    }
    uint8_t port = 0u;
    if (yge_link_not_back(&p->yge, &port)) {
        ++p->yge_not_back;
        p->yge_nb_k = p->yge_k;
    }
}

void rio_esc_pass(rio_esc_t *p, rio_t *r, const rio_esc_in_t *in)
{
    if (p == NULL || r == NULL || in == NULL) {
        return;
    }
    follow_link(p, r, in);
    esc_link_stop_follow(&p->esc, in->stops);
    yge_link_stop_follow(&p->yge, in->stops);
    if (in->errors != p->errors_in || in->offs != p->offs_in) {
        p->errors_in = in->errors;
        p->offs_in = in->offs;
        esc_link_error(&p->esc);
        yge_link_error(&p->yge);
    }
    const bool can_hold = r->snap.complete;
    if (p->claim != NULL) {
        p->claim(p->claim_ctx, rio_esc_held(p));
    }
    if (p->came) {
        if (in->esc_k != 0u || esc_held(p)) {
            esc_turn(p, r, in->now, can_hold, in->ext_held);
        }
        if (in->yge_k != 0u || yge_held(p)) {
            yge_turn(p, r, in->now, can_hold, in->ext_held);
        }
    }
    follow_not_back(p);
    const bool held = rio_esc_held(p);
    rio_hold(r, can_hold && (held || in->ext_held));
    p->held = held;
}

uint32_t rio_esc_errors(const rio_esc_t *p)
{
    return p != NULL ? p->errors + esc_link_faults(&p->esc)
                           + yge_link_faults(&p->yge)
                     : 0u;
}

void rio_esc_publish(rio_esc_t *p, const rio_t *r, const rio_esc_in_t *in,
                     rio_esc_pub_t *out)
{
    if (p == NULL || r == NULL || in == NULL || out == NULL) {
        return;
    }
    if (esc_link_outcome(&p->esc, &p->esc_outcome)) {
        ++p->esc_outcomes;
    }
    if (yge_link_outcome(&p->yge, &p->yge_outcome)) {
        ++p->yge_outcomes;
    }
    memset(out, 0, sizeof(*out));
    out->esc_k = in->esc_k;
    out->yge_k = in->yge_k;
    out->esc_why = rio_esc_why(p, r, in, false);
    out->yge_why = rio_esc_why(p, r, in, true);
    out->esc_held = esc_held(p);
    out->yge_held = yge_held(p);
    for (unsigned k = 1u; k <= PORT_REF_NODE_PORTS; ++k) {
        if (rio_esc_target_of(&r->snap, in->board, k) != RIO_ESC_NO_TARGET) {
            out->esc_pins |= (uint16_t)(1u << (k - 1u));
        }
        if (rio_esc_yge_port_of(&r->snap, in->board, k) != RIO_ESC_NO_PORT) {
            out->yge_pins |= (uint16_t)(1u << (k - 1u));
        }
    }
    esc_link_readout(&p->esc, &out->esc_rd);
    out->esc_image = *esc_link_image(&p->esc);
    out->esc_answer_id = p->esc_answer_id;
    out->esc_answer = p->esc_answer;
    out->esc_outcomes = p->esc_outcomes;
    out->esc_outcome = p->esc_outcome;
    out->esc_not_back = p->esc_not_back;
    out->esc_nb_k = p->esc_nb_k;
    yge_link_readout(&p->yge, &out->yge_rd);
    out->yge_image = *yge_link_image(&p->yge);
    out->yge_answer_id = p->yge_answer_id;
    out->yge_answer = p->yge_answer;
    out->yge_outcomes = p->yge_outcomes;
    out->yge_outcome = p->yge_outcome;
    out->yge_not_back = p->yge_not_back;
    out->yge_nb_k = p->yge_nb_k;
    out->errors = rio_esc_errors(p);
}

void rio_esc_esc_feed(const rio_esc_pub_t *pub, esc_prog_feed_t *f)
{
    if (pub == NULL || f == NULL) {
        return;
    }
    f->rd = pub->esc_rd;
    f->image = pub->esc_image;
    f->answer_id = pub->esc_answer_id;
    f->answer = pub->esc_answer;
    f->outcomes = pub->esc_outcomes;
    f->outcome = pub->esc_outcome;
}

void rio_esc_yge_feed(const rio_esc_pub_t *pub, yge_prog_feed_t *f)
{
    if (pub == NULL || f == NULL) {
        return;
    }
    f->rd = pub->yge_rd;
    f->image = pub->yge_image;
    f->answer_id = pub->yge_answer_id;
    f->answer = pub->yge_answer;
    f->outcomes = pub->yge_outcomes;
    f->outcome = pub->yge_outcome;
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

void rio_esc_esc_answer(esc_prog_feed_t *f, uint32_t id, uint8_t answer)
{
    if (f != NULL && newer(id, f->answer_id)) {
        f->answer_id = id;
        f->answer = answer;
    }
}

void rio_esc_yge_answer(yge_prog_feed_t *f, uint32_t id, uint8_t answer)
{
    if (f != NULL && newer(id, f->answer_id)) {
        f->answer_id = id;
        f->answer = answer;
    }
}

void rio_esc_esc_refusal(esc_prog_feed_t *f, uint32_t id)
{
    rio_esc_esc_answer(f, id, (uint8_t)ESC_LINK_START_BUSY);
}

void rio_esc_yge_refusal(yge_prog_feed_t *f, uint32_t id)
{
    rio_esc_yge_answer(f, id, (uint8_t)YGE_LINK_START_BUSY);
}
