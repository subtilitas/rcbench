/**
 * @file node_srv_tun.c
 * @brief The servo node's page tunnel: one batch, its judgement and its
 *        run (node_srv_tun.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_tun.h"

#include <string.h>

#include "link_can.h"
#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_esc.h"
#include "link_pages_hitec.h"
#include "link_pages_kst.h"
#include "link_pages_yge.h"

/** @brief One allowed range: registers first to last of a page. */
typedef struct {
    uint8_t page;  /**< the page */
    uint8_t first; /**< its first allowed register */
    uint8_t last;  /**< its last allowed register */
} ntun_range_t;

/** @brief The last register of a page. */
#define PAGE_LAST ((uint8_t)(LINK_MAX_REGS - 1))

/** @brief The registers a central may write through the tunnel. */
static const ntun_range_t k_allowed[] = {
    { LINK_PAGE_CONTROL, LINK_CT_MOTOR_POLES, LINK_CT_MOTOR_POLES },
    { LINK_PAGE_OUTPUTS, 0u, PAGE_LAST },
    { LINK_PAGE_OUTPUTS_HI, 0u, PAGE_LAST },
    { LINK_PAGE_CHAN_CFG, 0u, PAGE_LAST },
    { LINK_PAGE_CHAN_CFG_HI, 0u, PAGE_LAST },
    { LINK_PAGE_BIND_CFG, 0u, PAGE_LAST },
    { LINK_PAGE_BIND_OUT, 0u, PAGE_LAST },
    { LINK_PAGE_BIND, 0u, PAGE_LAST },
    { LINK_PAGE_BIND_CFG_HI, 0u, PAGE_LAST },
    { LINK_PAGE_BIND_OUT_HI, 0u, PAGE_LAST },
    { LINK_PAGE_KST, 0u, PAGE_LAST },
    { LINK_PAGE_PROG, 0u, PAGE_LAST },
    { LINK_PAGE_HITEC, 0u, PAGE_LAST },
    { LINK_PAGE_SENSE_LIMIT, 0u, PAGE_LAST },
    { LINK_PAGE_ESC_WIRE, 0u, PAGE_LAST },
    { LINK_PAGE_ESC_DATA, 0u, PAGE_LAST },
    { LINK_PAGE_YGE_PROG, 0u, PAGE_LAST },
    { LINK_PAGE_YGE_DATA, 0u, PAGE_LAST },
};

bool ntun_allowed(uint8_t page, uint8_t off, uint8_t count)
{
    if (count == 0u) {
        return false;
    }
    const unsigned last = (unsigned)off + count - 1u;
    for (size_t k = 0; k < sizeof k_allowed / sizeof k_allowed[0]; ++k) {
        const ntun_range_t *r = &k_allowed[k];
        if (r->page == page && off >= r->first && last <= r->last) {
            return true;
        }
    }
    return false;
}

bool ntun_powers(const link_msg_t *req)
{
    if (req->op != LINK_OP_WRITE || req->offset != 0u || req->count == 0u) {
        return false;           /* the command is register 0 of its page */
    }
    const uint16_t cmd = req->regs[0];
    switch (req->page) {
    case LINK_PAGE_KST:
        return (cmd & 0xFu) == (unsigned)LINK_KST_OP_ENTER
               || (cmd & 0xFu) == (unsigned)LINK_KST_OP_REBOOT;
    case LINK_PAGE_HITEC:
        return (cmd & 0xFu) == (unsigned)LINK_HITEC_OP_POWER;
    case LINK_PAGE_ESC_WIRE:
        return cmd == (unsigned)LINK_ESC_OP_ENTER;
    case LINK_PAGE_YGE_PROG:
        return cmd == (unsigned)LINK_YGE_OP_ENTER;
    default:
        return false;
    }
}

void ntun_init(ntun_t *t)
{
    memset(t, 0, sizeof *t);
}

/**
 * @brief Fill a batch's answer.
 * @param tag    Its tag.
 * @param n      The answers.
 * @param ans    They.
 * @param status RCNODE_TUN_*.
 * @param end    Receives the answer.
 */
static void fill(uint8_t tag, uint8_t n, const rcnode_tun_frame_t *ans,
                 uint8_t status, rcnode_tans_t *end)
{
    memset(end, 0, sizeof *end);
    end->hdr.type = RCNODE_T_SRV_TANS;
    end->tag = tag;
    end->n = n;
    end->status = status;
    if (n > 0u) {
        memcpy(end->f, ans, (size_t)n * sizeof ans[0]);
    }
}

/**
 * @brief End the batch in flight.
 * @param t      The tunnel.
 * @param status RCNODE_TUN_*.
 * @param end    Receives its answer.
 */
static void finish(ntun_t *t, uint8_t status, rcnode_tans_t *end)
{
    fill(t->b.tag, t->done, t->ans, status, end);
    t->busy = false;
    t->gen = (uint8_t)(t->gen + 1u);
    ++t->ends[status];
}

void ntun_busy(ntun_t *t, uint8_t tag, rcnode_tans_t *end)
{
    fill(tag, 0u, NULL, RCNODE_TUN_BUSY, end);
    if (t != NULL) {
        ++t->ends[RCNODE_TUN_BUSY];
    }
}

bool ntun_take(ntun_t *t, const rcnode_tun_t *b, rcnode_tans_t *end)
{
    if (t->busy) {
        ntun_busy(t, b->tag, end);
        return false;
    }
    t->b = *b;
    t->done = 0u;
    t->busy = true;
    t->gen = (uint8_t)(t->gen + 1u);
    ++t->batches;
    return true;
}

bool ntun_live(const ntun_t *t, uint8_t gen)
{
    return t != NULL && t->busy && t->gen == gen;
}

bool ntun_drop(ntun_t *t, rcnode_tans_t *end)
{
    if (!t->busy) {
        return false;
    }
    finish(t, RCNODE_TUN_DROPPED, end);
    return true;
}

unsigned ntun_pump(ntun_t *t, bool live, bool stop, const rcnode_tun_t *in,
                   rcnode_tans_t end[2])
{
    unsigned n = 0u;
    if ((!live || stop) && ntun_drop(t, &end[n])) {
        ++n;
    }
    if (in == NULL) {
        return n;
    }
    if (!live || stop || (in->ka & RCNODE_KA_STOP) != 0u) {
        fill(in->tag, 0u, NULL, RCNODE_TUN_DROPPED, &end[n]);
        ++t->ends[RCNODE_TUN_DROPPED];
        return n + 1u;
    }
    if (!ntun_take(t, in, &end[n])) {
        ++n;
    }
    return n;
}

/**
 * @brief Judge a frame: a one-frame READ or WRITE, the allowed list, the
 *        gates.
 * @param f   The frame.
 * @param ops The gates.
 * @param req Receives the request.
 * @return RCNODE_TUN_DONE to run it, else RCNODE_TUN_REFUSED or _CLOSED.
 */
static uint8_t judge(const rcnode_tun_frame_t *f, const ntun_ops_t *ops,
                     link_msg_t *req)
{
    link_can_frame_t cf;
    memset(&cf, 0, sizeof cf);
    cf.id = f->id;
    cf.dlc = f->dlc;
    memcpy(cf.data, f->data, sizeof cf.data);
    if (!link_can_decode(&cf, req) || req->count == 0u
        || req->count > LINK_CAN_REGS_PER_FRAME) {
        return RCNODE_TUN_REFUSED;
    }
    if (req->op == LINK_OP_WRITE) {
        if (!ntun_allowed(req->page, req->offset, req->count)) {
            return RCNODE_TUN_REFUSED;
        }
        return ops->may_write(ops->ctx)
                       && (!ntun_powers(req) || ops->may_power(ops->ctx))
                   ? RCNODE_TUN_DONE : RCNODE_TUN_CLOSED;
    }
    if (req->op == LINK_OP_READ) {
        return ops->may_read(ops->ctx) ? RCNODE_TUN_DONE : RCNODE_TUN_CLOSED;
    }
    return RCNODE_TUN_REFUSED;
}

/**
 * @brief An answer as one frame with the central's exchange number.
 * @param reply The answer.
 * @param seq   The central's exchange number.
 * @param out   Receives the frame.
 * @return true when it is one frame.
 */
static bool answer_frame(const link_msg_t *reply, uint8_t seq,
                         rcnode_tun_frame_t *out)
{
    link_msg_t m = *reply;
    m.seq = seq;
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    if (link_can_encode(&m, f, LINK_CAN_MAX_FRAMES) != 1u) {
        return false;
    }
    memset(out, 0, sizeof *out);
    out->id = f[0].id;
    out->dlc = f[0].dlc;
    memcpy(out->data, f[0].data, f[0].dlc);
    return true;
}

ntun_step_t ntun_work(ntun_t *t, const ntun_ops_t *ops, rcnode_tans_t *end)
{
    if (!t->busy) {
        return NTUN_IDLE;
    }
    link_msg_t req;
    memset(&req, 0, sizeof req);
    const uint8_t verdict = judge(&t->b.f[t->done], ops, &req);
    if (verdict != RCNODE_TUN_DONE) {
        finish(t, verdict, end);
        return NTUN_END;
    }
    const uint8_t gen = t->gen;
    const uint32_t t0 = ops->now_ms(ops->ctx);
    link_msg_t reply;
    memset(&reply, 0, sizeof reply);
    const ntun_x_t x = ops->xchg(ops->ctx, &req, &reply);
    const uint32_t took = ops->now_ms(ops->ctx) - t0;
    if (!t->busy || t->gen != gen) {
        return NTUN_STEP;   /* dropped during the exchange: its end went out */
    }
    if (x == NTUN_X_GAVE_WAY) {
        finish(t, RCNODE_TUN_DROPPED, end);
        return NTUN_END;
    }
    if (x != NTUN_X_ANSWERED || took >= RCNODE_TUN_ANSWER_MS
        || !answer_frame(&reply, req.seq, &t->ans[t->done])) {
        finish(t, RCNODE_TUN_NO_ANSWER, end);
        return NTUN_END;
    }
    ++t->done;
    if (reply.op == LINK_OP_NACK || t->done >= t->b.n) {
        finish(t, RCNODE_TUN_DONE, end);
        return NTUN_END;
    }
    return NTUN_STEP;
}
