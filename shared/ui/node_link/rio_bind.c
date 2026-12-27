/**
 * @file
 * @brief OUTPUTS' binding to the servo node's IOmcu (rio_bind.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "rio_bind.h"

#include <string.h>

#include "bind_link.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_bind.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "outputs_pages.h"
#include "outputs_screen.h"

/**
 * @brief The tunnel's clock, or @p fallback without one.
 * @param r        The context.
 * @param fallback The clock to use instead.
 * @return ms.
 */
static uint32_t clock_of(const rio_t *r, uint32_t fallback)
{
    return r->tun.now_ms != NULL ? r->tun.now_ms(r->tun.ctx) : fallback;
}

/**
 * @brief Whether a job may go: the gates of rio_bind.h's table.
 * @param r      The context.
 * @param job    The job.
 * @param now_ms The clock, ms.
 * @return RIO_BIND_SENT when it may, else the gate that stops it.
 */
static uint8_t gate_of(const rio_t *r, const rio_bind_job_t *job,
                       uint32_t now_ms)
{
    if (rio_held(r)) {
        return RIO_BIND_SESSION;
    }
    const rio_snap_t *s = &r->snap;
    if (!r->up || !s->have_id || !rio_snap_fresh(s, now_ms)) {
        return RIO_BIND_NO_SNAP;
    }
    const uint16_t board = s->id[LINK_ID_HARDWARE];
    if (board != (uint16_t)OUTBIND_BOARD_RSN9 || job->bind.board != board) {
        return RIO_BIND_BOARD;
    }
    return RIO_BIND_SENT;
}

/**
 * @brief One window written.
 * @param r   The context.  @param b The window.
 * @param out Receives the result and the tunnel's status.
 * @return true when the IOmcu took it.
 */
static bool blk_put(rio_t *r, const rio_bind_blk_t *b, rio_bind_res_t *out)
{
    link_msg_t m;
    const bool ans = link_write_acked(rio_host(r), rio_port(r), b->page,
                                      b->off, b->n, b->v, &m);
    out->status = rio_last(r);
    out->result = (uint8_t)(!ans ? OUTPUTS_NO_LINK
                            : m.op == LINK_OP_NACK ? OUTPUTS_REFUSED
                                                   : OUTPUTS_OK);
    return out->result == (uint8_t)OUTPUTS_OK;
}

/**
 * @brief One register of the PROG page written.
 * @param r   The context.  @param reg The register.  @param v Its value.
 * @param out Receives the result and the tunnel's status.
 * @return true when the IOmcu took it.
 */
static bool prog_put(rio_t *r, unsigned reg, uint16_t v, rio_bind_res_t *out)
{
    const rio_bind_blk_t b = { LINK_PAGE_PROG, (uint8_t)reg, 1u, { v } };
    return blk_put(r, &b, out);
}

/**
 * @brief A port job: the programming port given its pin, or freed; or a
 *        register job.
 * @param r   The context, held.  @param job The job.
 * @param out Receives what became of it.
 */
static void port_run(rio_t *r, const rio_bind_job_t *job, rio_bind_res_t *out)
{
    if (job->kind == (uint8_t)RIO_BIND_REGS) {
        out->result = (uint8_t)OUTPUTS_OK;
        for (unsigned i = 0u; i < job->blks && i < RIO_BIND_BLKS; ++i) {
            if (!blk_put(r, &job->blk[i], out)) {
                return;
            }
        }
        return;
    }
    const rio_snap_t *s = &r->snap;
    if (!s->have_prog || job->port >= LINK_PG_PORTS_MAX
        || job->port >= s->prog[LINK_PG_COUNT]) {
        out->gate = (uint8_t)RIO_BIND_FIT;
        out->result = (uint8_t)OUTPUTS_REFUSED;
        return;
    }
    const unsigned pin = LINK_PG_REG(job->port, LINK_PG_PIN);
    if (job->kind == (uint8_t)RIO_BIND_PORT_ON) {
        if (s->prog[LINK_PG_FUNC(job->port)] == (uint16_t)LINK_PG_FN_SERVO_PWM
            || prog_put(r, LINK_PG_FUNC(job->port),
                        (uint16_t)LINK_PG_FN_SERVO_PWM, out)) {
            (void)prog_put(r, pin, job->gpio, out);
        }
        return;
    }
    const uint16_t bit = (uint16_t)(1u << job->port);
    const uint16_t pwm = s->prog[LINK_PG_PWM];
    if ((pwm & bit) == 0u
        || prog_put(r, LINK_PG_PWM, (uint16_t)(pwm & ~bit), out)) {
        (void)prog_put(r, pin, (uint16_t)LINK_PG_PIN_NONE, out);
    }
}

void rio_bind_run(rio_t *r, const rio_bind_job_t *job, uint16_t min_us,
                  uint16_t max_us, uint32_t now_ms, rio_bind_res_t *out)
{
    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    out->result = (uint8_t)OUTPUTS_NO_LINK;
    out->why = (uint8_t)LINK_BW_NONE;
    out->status = (uint8_t)SRV_TUN_NOT_SENT;
    out->end_ms = now_ms;
    if (r == NULL || job == NULL) {
        out->gate = (uint8_t)RIO_BIND_NO_SNAP;
        return;
    }
    out->seq = job->seq;
    out->gate = gate_of(r, job, now_ms);
    if (out->gate == (uint8_t)RIO_BIND_NO_SNAP) {
        return;
    }
    if (out->gate != (uint8_t)RIO_BIND_SENT) {
        out->result = (uint8_t)OUTPUTS_REFUSED;
        return;
    }
    if (job->kind != (uint8_t)RIO_BIND_SLOTS) {
        rio_hold(r, true);
        port_run(r, job, out);
        rio_hold(r, false);
        out->end_ms = clock_of(r, now_ms);
        return;
    }
    /* The model fills slots 1 to 8; slots 9 to 16 go unbound and channels
     * 9 to 16 at their defaults, as the local binding's. */
    static uint16_t cfg[LINK_CC_ALL];
    static uint16_t slots[LINK_OS_ALL];
    outbind_to_chan_cfg(&job->bind, cfg, min_us, max_us);
    outputs_chan_cfg_defaults(&cfg[(size_t)LINK_CC_COUNT]);
    (void)outbind_to_slots(&job->bind, slots);
    outputs_slots_defaults(&slots[(size_t)LINK_OS_COUNT]);
    const uint16_t minor = r->snap.id[LINK_ID_PROTOCOL_MINOR];
    if (!bind_link_fits(minor, slots)) {
        out->gate = (uint8_t)RIO_BIND_FIT;
        out->result = (uint8_t)OUTPUTS_REFUSED;
        return;
    }
    /* A session's exchanges: a tunnel that fails mid-write is an error,
     * and no snapshot read runs between two of them. */
    rio_hold(r, true);
    const bind_write_t w = bind_link_write_pages(rio_host(r), rio_port(r),
                                                 minor, cfg, slots);
    switch (w) {
    case BIND_WRITTEN: out->result = (uint8_t)OUTPUTS_OK;      break;
    case BIND_REFUSED: out->result = (uint8_t)OUTPUTS_REFUSED; break;
    case BIND_NO_LINK:
    default:           out->result = (uint8_t)OUTPUTS_NO_LINK; break;
    }
    out->status = rio_last(r);
    if (w == BIND_REFUSED) {
        out->why = bind_link_why(rio_host(r), rio_port(r), minor);
    }
    rio_hold(r, false);
    out->end_ms = clock_of(r, now_ms);
}
