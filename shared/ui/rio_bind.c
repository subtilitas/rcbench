/**
 * @file
 * @brief OUTPUTS' binding to the servo node's IOmcu (rio_bind.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "rio_bind.h"

#include <string.h>

#include "bind_link.h"
#include "link_pages.h"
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
 * @param now_ms The clock.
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
