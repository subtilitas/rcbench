/**
 * @file
 * @brief The remote IOmcu context (rio.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "rio.h"
#include "rio_test.h"

#include <string.h>

#include "link_page_ids.h"

_Static_assert(sizeof(((rcnode_tun_frame_t *)0)->data)
                   == sizeof(((link_can_frame_t *)0)->data),
               "a tunnel frame carries a CAN frame's payload");

/** @brief The snapshot pass's pages, in order. */
enum {
    STEP_NONE = 0, /**< no pass under way */
    STEP_ID,       /**< IDENTITY */
    STEP_CAT,      /**< CATALOGUE, when wanted */
    STEP_OUT,      /**< OUTPUTS */
    STEP_CFG,      /**< CHAN_CFG */
    STEP_OUT_HI,   /**< OUTPUTS_HI, from 4.41 */
    STEP_CFG_HI,   /**< CHAN_CFG_HI, from 4.41 */
    STEP_PROG,     /**< PROG */
    STEP_END,      /**< the pass completed */
};

bool rio_is_error(uint8_t mode, uint8_t status)
{
    return mode == RIO_SESSION
           && (status == SRV_TUN_TIMEOUT || status == SRV_TUN_NO_ANSWER
               || status == SRV_TUN_LINK_END || status == SRV_TUN_BUSY);
}

/**
 * @brief One job through the tunnel, counted; a session's failure counts
 *        an error.
 * @param r   The context.
 * @param f   The frames.
 * @param n   Their count.
 * @param ans Receives the answers.
 * @param got Receives their count.
 * @return srv_tun_status_t.
 */
static uint8_t carry_job(rio_t *r, const rcnode_tun_frame_t *f, uint16_t n,
                         rcnode_tun_frame_t *ans, uint16_t *got)
{
    *got = 0u;
    uint8_t st = SRV_TUN_NOT_SENT;
    if (r->up && r->tun.run != NULL && n > 0u && n <= SRV_TUN_JOB_MAX) {
        st = r->tun.run(r->tun.ctx, f, n, ans, got);
        if (st >= SRV_TUN_STATUS_COUNT) {
            st = SRV_TUN_TIMEOUT;
        }
        if (*got > n) {
            *got = n;
        }
    }
    ++r->jobs;
    ++r->ends[st];
    r->last = st;
    if (rio_is_error(r->mode, st)) {
        ++r->errors;
    }
    return st;
}

/**
 * @brief The batch port's transport: CAN frames as tunnel frames.
 * @param ctx   The context.
 * @param req   The frames.
 * @param n     Their count, 1 to LINK_CAN_MAX_FRAMES.
 * @param reply Receives the answers.
 * @return The answers, 0 to n.
 */
static uint8_t rio_carry(void *ctx, const link_can_frame_t *req, uint8_t n,
                         link_can_frame_t *reply)
{
    rio_t *r = (rio_t *)ctx;
    rcnode_tun_frame_t f[LINK_CAN_MAX_FRAMES];
    rcnode_tun_frame_t a[LINK_CAN_MAX_FRAMES];
    if (n > LINK_CAN_MAX_FRAMES) {
        n = LINK_CAN_MAX_FRAMES;
    }
    for (uint8_t i = 0u; i < n; ++i) {
        memset(&f[i], 0, sizeof(f[i]));
        f[i].id = req[i].id;
        f[i].dlc = req[i].dlc;
        memcpy(f[i].data, req[i].data, sizeof(f[i].data));
    }
    uint16_t got = 0u;
    (void)carry_job(r, f, n, a, &got);
    for (uint16_t i = 0u; i < got; ++i) {
        memset(&reply[i], 0, sizeof(reply[i]));
        reply[i].id = a[i].id;
        reply[i].dlc = a[i].dlc;
        memcpy(reply[i].data, a[i].data, sizeof(reply[i].data));
    }
    return (uint8_t)got;
}

/**
 * @brief The batch port's clock.
 * @param ctx The context.  @return The tunnel's clock, 0 without one.
 */
// cppcheck-suppress constParameterCallback
static uint32_t rio_now(void *ctx)
{
    const rio_t *r = (const rio_t *)ctx;
    return r->tun.now_ms != NULL ? r->tun.now_ms(r->tun.ctx) : 0u;
}

/**
 * @brief An empty snapshot of link @p gen.
 * @param r   The context.
 * @param gen The link's generation.
 */
static void snap_clear(rio_t *r, uint32_t gen)
{
    memset(&r->snap, 0, sizeof(r->snap));
    r->snap.gen = gen;
    r->snap.status = SRV_TUN_NOT_SENT;
    r->step = STEP_NONE;
    r->pass_any = false;
}

void rio_init(rio_t *r, const rio_tunnel_t *tun)
{
    if (r == NULL) {
        return;
    }
    memset(r, 0, sizeof(*r));
    if (tun != NULL) {
        r->tun = *tun;
    }
    r->batch.carry = rio_carry;
    r->batch.now_ms = rio_now;
    r->batch.ctx = r;
    link_batch_port(&r->port, &r->batch);
    link_host_init(&r->host, 0u);
    r->last = SRV_TUN_NOT_SENT;
    snap_clear(r, 0u);
}

/**
 * @brief End a request with @p res and take it off the queue.
 * @param r   The context.
 * @param res Its result.
 */
static void pop(rio_t *r, const rio_res_t *res)
{
    const rio_req_t req = r->q[0];
    memmove(&r->q[0], &r->q[1], (size_t)(r->qn - 1u) * sizeof(r->q[0]));
    --r->qn;
    if (req.done != NULL) {
        req.done(req.ctx, &req, res);
    }
}

void rio_link(rio_t *r, bool up, uint32_t gen)
{
    if (r == NULL) {
        return;
    }
    if (!up || gen != r->gen) {
        if (r->up || gen != r->gen) {
            snap_clear(r, gen);
            link_host_init(&r->host, 0u);
        }
    }
    r->up = up;
    r->gen = gen;
    if (!up) {
        rio_res_t res;
        memset(&res, 0, sizeof(res));
        res.status = SRV_TUN_NOT_SENT;
        while (r->qn > 0u) {
            pop(r, &res);
        }
    }
}

/**
 * @brief Whether an op fits a page.
 * @param o The op.  @return true for a window of 1 to LINK_MAX_REGS.
 */
static bool op_ok(const rio_op_t *o)
{
    return o->count > 0u && o->count <= LINK_MAX_REGS
           && (unsigned)o->offset + o->count <= LINK_MAX_REGS;
}

bool rio_req_ok(const rio_req_t *req)
{
    if (req == NULL || req->n == 0u || req->n > RIO_OPS_MAX
        || req->mode > RIO_SESSION) {
        return false;
    }
    for (uint8_t i = 0u; i < req->n; ++i) {
        if (!op_ok(&req->op[i])) {
            return false;
        }
    }
    return true;
}

bool rio_submit(rio_t *r, const rio_req_t *req)
{
    if (r == NULL || !rio_req_ok(req) || r->qn >= RIO_Q_MAX) {
        return false;
    }
    /* A session's request goes behind the sessions waiting, before every
     * snapshot one. */
    uint8_t at = r->qn;
    if (req->mode == RIO_SESSION) {
        at = 0u;
        while (at < r->qn && r->q[at].mode == RIO_SESSION) {
            ++at;
        }
    }
    memmove(&r->q[at + 1u], &r->q[at], (size_t)(r->qn - at) * sizeof(r->q[0]));
    r->q[at] = *req;
    ++r->qn;
    return true;
}

/**
 * @brief One op through the link code on the batch port.
 * @param r     The context.
 * @param o     The op.
 * @param reply Receives its answer.
 * @return true when answered.
 */
static bool run_op(rio_t *r, const rio_op_t *o, link_msg_t *reply)
{
    if (o->write) {
        return link_write_acked(&r->host, &r->port, o->page, o->offset,
                                o->count, o->regs, reply);
    }
    return link_read_split(&r->host, &r->port, o->page, o->offset, o->count,
                           reply);
}

/**
 * @brief Run the first request waiting.
 * @param r The context, with one.
 */
static void run_request(rio_t *r)
{
    const rio_req_t *req = &r->q[0];
    rio_res_t res;
    memset(&res, 0, sizeof(res));
    const uint8_t was = r->mode;
    const uint32_t errs = r->errors;
    r->mode = req->mode;
    res.status = SRV_TUN_DONE;
    for (uint8_t i = 0u; i < req->n; ++i) {
        if (!run_op(r, &req->op[i], &res.reply[i])) {
            res.status = r->last == SRV_TUN_DONE ? SRV_TUN_TIMEOUT : r->last;
            break;
        }
        ++res.done;
        if (res.reply[i].op == LINK_OP_NACK) {
            break;
        }
    }
    r->mode = was;
    res.error = r->errors != errs;
    pop(r, &res);
}

/**
 * @brief Read a whole page of the snapshot.
 * @param r     The context.
 * @param page  The page.
 * @param count Its registers.
 * @param regs  Receives them.
 * @return SRV_TUN_DONE when read; SRV_TUN_REFUSED for a NACK; else the
 *         job's end.
 */
static uint8_t snap_read(rio_t *r, uint8_t page, uint8_t count, uint16_t *regs)
{
    link_msg_t m;
    if (!link_read_split(&r->host, &r->port, page, 0u, count, &m)) {
        return r->last == SRV_TUN_DONE ? SRV_TUN_TIMEOUT : r->last;
    }
    if (m.op != LINK_OP_DATA || m.count < count) {
        return SRV_TUN_REFUSED;
    }
    memcpy(regs, m.regs, (size_t)count * sizeof(regs[0]));
    return SRV_TUN_DONE;
}

/**
 * @brief The next page of the pass after @p step.
 * @param r    The context.
 * @param step The page just read.
 * @return The next step.
 */
static uint8_t snap_next(const rio_t *r, uint8_t step)
{
    const bool hi = r->snap.have_id
                    && r->snap.id[LINK_ID_PROTOCOL_MINOR] >= LINK_MINOR_OUT16;
    switch (step) {
    case STEP_ID:
        return r->snap.have_cat ? STEP_OUT : STEP_CAT;
    case STEP_CFG:
        return hi ? STEP_OUT_HI : STEP_PROG;
    default:
        return (uint8_t)(step + 1u);
    }
}

/**
 * @brief One page of the snapshot pass.
 * @param r      The context, with a pass under way.
 * @param now_ms The clock, ms.
 */
static void snap_step(rio_t *r, uint32_t now_ms)
{
    rio_snap_t *s = &r->snap;
    uint16_t id[LINK_ID_COUNT];
    uint8_t st = SRV_TUN_DONE;
    r->mode = RIO_SNAPSHOT;
    switch (r->step) {
    case STEP_ID:
        st = snap_read(r, LINK_PAGE_IDENTITY, LINK_ID_COUNT, id);
        if (st == SRV_TUN_DONE) {
            if (s->have_id && memcmp(id, s->id, sizeof(id)) != 0) {
                ++s->id_gen;     /* another IOmcu: its pins again */
                s->have_cat = false;
            }
            memcpy(s->id, id, sizeof(id));
            s->have_id = true;
        }
        break;
    case STEP_CAT:
        st = snap_read(r, LINK_PAGE_CATALOGUE, LINK_CAT_COUNT, s->cat);
        s->have_cat = st == SRV_TUN_DONE;
        break;
    case STEP_OUT:
        st = snap_read(r, LINK_PAGE_OUTPUTS, LINK_OS_COUNT, s->out);
        s->have_out = st == SRV_TUN_DONE;
        break;
    case STEP_CFG:
        st = snap_read(r, LINK_PAGE_CHAN_CFG, LINK_CC_COUNT, s->cfg);
        s->have_cfg = st == SRV_TUN_DONE;
        break;
    case STEP_OUT_HI:
        st = snap_read(r, LINK_PAGE_OUTPUTS_HI, LINK_OS_COUNT,
                       &s->out[(size_t)LINK_OS_COUNT]);
        s->have_out = s->have_out && st == SRV_TUN_DONE;
        break;
    case STEP_CFG_HI:
        st = snap_read(r, LINK_PAGE_CHAN_CFG_HI, LINK_CC_COUNT,
                       &s->cfg[(size_t)LINK_CC_COUNT]);
        s->have_cfg = s->have_cfg && st == SRV_TUN_DONE;
        break;
    case STEP_PROG:
        st = snap_read(r, LINK_PAGE_PROG, LINK_PG_REGS, s->prog);
        s->have_prog = st == SRV_TUN_DONE;
        break;
    default:
        break;
    }
    /* A page the IOmcu refuses is left out; any other failure ends the
     * pass, and the next starts on time. */
    if (st != SRV_TUN_DONE && st != SRV_TUN_REFUSED) {
        s->status = st;
        r->step = STEP_NONE;
        return;
    }
    r->step = snap_next(r, r->step);
    if (r->step == STEP_END) {
        s->complete = true;
        s->at_ms = now_ms;
        s->from_ms = r->pass_ms;
        s->status = SRV_TUN_DONE;
        r->step = STEP_NONE;
    }
}

bool rio_step(rio_t *r, uint32_t now_ms)
{
    if (r == NULL || !r->up) {
        return false;
    }
    if (r->qn > 0u) {
        run_request(r);
        return true;
    }
    if (r->held) {
        return false;
    }
    if (r->step == STEP_NONE
        && (!r->pass_any || (uint32_t)(now_ms - r->pass_ms) >= RIO_SNAP_MS)) {
        r->step = STEP_ID;
        r->pass_ms = now_ms;
        r->pass_any = true;
    }
    if (r->step == STEP_NONE) {
        return false;
    }
    snap_step(r, now_ms);
    return true;
}

void rio_hold(rio_t *r, bool hold)
{
    if (r != NULL) {
        r->held = hold;
        r->mode = hold ? RIO_SESSION : RIO_SNAPSHOT;
    }
}

uint8_t rio_frames(rio_t *r, const rcnode_tun_frame_t *f, uint16_t n,
                   rcnode_tun_frame_t *ans, uint16_t *got)
{
    if (r == NULL || f == NULL || ans == NULL || got == NULL) {
        if (got != NULL) {
            *got = 0u;
        }
        return SRV_TUN_NOT_SENT;
    }
    return carry_job(r, f, n, ans, got);
}

link_host_t *rio_host(rio_t *r)
{
    return r != NULL ? &r->host : NULL;
}

const link_port_t *rio_port(const rio_t *r)
{
    return r != NULL ? &r->port : NULL;
}

uint8_t rio_last(const rio_t *r)
{
    return r != NULL ? r->last : (uint8_t)SRV_TUN_NOT_SENT;
}

bool rio_held(const rio_t *r)
{
    return r != NULL && r->held;
}

uint32_t rio_errors(const rio_t *r)
{
    return r != NULL ? r->errors : 0u;
}

bool rio_snap_fresh(const rio_snap_t *s, uint32_t now_ms)
{
    return s != NULL && s->complete
           && (uint32_t)(now_ms - s->at_ms) < RIO_SNAP_STALE_MS;
}

uint8_t rio_snap_pport(const rio_snap_t *s, uint8_t gpio)
{
    for (uint8_t p = 0u; s != NULL && s->have_prog && p < LINK_PG_PORTS_MAX;
         ++p) {
        if (p < s->prog[LINK_PG_COUNT]
            && (s->prog[LINK_PG_FLAGS] & LINK_PG_F_REFUSED(p)) == 0u
            && s->prog[LINK_PG_REG(p, LINK_PG_PIN)] == gpio) {
            return p;
        }
    }
    return RIO_NO_PPORT;
}
