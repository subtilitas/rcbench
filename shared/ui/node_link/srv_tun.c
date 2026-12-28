/**
 * @file
 * @brief The panel's end of the servo node's page tunnel (srv_tun.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_tun.h"
#include "srv_tun_test.h"

#include <string.h>

#include "bleuart.h"

_Static_assert(RCNODE_TUN_MAX <= BLEU_WRITE_EXT_MAX,
               "a SRV_TUN is one long write");
_Static_assert(SRV_TUN_ANSWER_MS == RCNODE_TUN_ANSWER_MS,
               "the panel waits as long as the node does for one frame");

void srv_tun_init(srv_tun_t *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof(*t));
    }
}

/**
 * @brief End the job in hand.
 * @param t      The tunnel, with a job.
 * @param status srv_tun_status_t.
 */
static void finish(srv_tun_t *t, uint8_t status)
{
    t->job->status = status;
    t->ended = t->job;
    t->job = NULL;
    t->state = SRV_TUN_IDLE;
    t->chunk = 0u;
    t->busy_any = false;
    ++t->ends[status];
}

/**
 * @brief A write waits for the next KEEPALIVE, from @p now_ms.
 * @param t      The tunnel, with a job.
 * @param now_ms The clock, ms.
 */
static void wait_due(srv_tun_t *t, uint32_t now_ms)
{
    t->state = SRV_TUN_DUE;
    t->due_ms = now_ms;
}

bool srv_tun_put(srv_tun_t *t, srv_tun_job_t *job, uint32_t now_ms)
{
    if (t == NULL || job == NULL || t->job != NULL || t->ended != NULL
        || job->n == 0u || job->n > SRV_TUN_JOB_MAX) {
        return false;
    }
    job->got = 0u;
    job->status = SRV_TUN_DONE;
    t->job = job;
    t->went = false;
    t->busy_any = false;
    wait_due(t, now_ms);
    if (t->none) {
        finish(t, SRV_TUN_NONE);
    } else if (t->stopped) {
        finish(t, SRV_TUN_NOT_SENT);
    }
    return true;
}

bool srv_tun_due(const srv_tun_t *t)
{
    return t != NULL && t->state == SRV_TUN_DUE;
}

uint16_t srv_tun_writes_for(uint16_t n, uint16_t mtu)
{
    const uint8_t per = rcnode_tun_n_for_mtu(mtu != 0u ? mtu : 23u);
    return per == 0u ? 0u : (uint16_t)((n + per - 1u) / per);
}

uint16_t srv_tun_build(srv_tun_t *t, uint8_t ka, uint16_t ka_ms,
                       uint16_t mtu, uint32_t now_ms)
{
    srv_tun_tick(t, now_ms);   /* no write after its deadline */
    if (!srv_tun_due(t)) {
        return 0u;
    }
    const uint8_t per = rcnode_tun_n_for_mtu(mtu != 0u ? mtu : 23u);
    if (per == 0u) {
        finish(t, t->went ? SRV_TUN_DROPPED : SRV_TUN_NOT_SENT);
        return 0u;
    }
    const srv_tun_job_t *j = t->job;
    const uint16_t left = (uint16_t)(j->n - j->got);
    rcnode_tun_t w;
    memset(&w, 0, sizeof(w));
    w.ka = ka;
    w.ka_ms = ka_ms;
    /* A BUSY write goes again with its own tag: the node never ran it. */
    w.tag = t->busy_any ? t->tag : rcnode_tun_tag_next(t->tag);
    w.n = (uint8_t)(left < per ? left : per);
    memcpy(w.f, &j->f[j->got], (size_t)w.n * sizeof(w.f[0]));
    const size_t len = rcnode_enc_tun(&w, t->wire, sizeof(t->wire));
    if (len == 0u) {
        /* A frame the codec refuses: the caller's job is malformed. */
        finish(t, t->went ? SRV_TUN_DROPPED : SRV_TUN_REFUSED);
        return 0u;
    }
    t->wire_len = (uint16_t)len;
    t->chunk = w.n;
    t->tag = w.tag;
    return (uint16_t)len;
}

void srv_tun_sent(srv_tun_t *t, uint32_t now_ms)
{
    (void)now_ms;
    if (!srv_tun_due(t) || t->chunk == 0u) {
        return;
    }
    t->state = SRV_TUN_WRITING;
    t->went_before = t->went;
    t->went = true;
    ++t->writes;
}

void srv_tun_written(srv_tun_t *t, bool ok, uint16_t status,
                     uint32_t now_ms)
{
    if (t == NULL || t->state != SRV_TUN_WRITING) {
        return;
    }
    if (ok) {
        t->state = SRV_TUN_WAITING;
        t->acked_ms = now_ms;
        return;
    }
    if (status == BLEU_STATUS_TIMEOUT) {
        finish(t, SRV_TUN_TIMEOUT);
    } else if (status == BLEU_STATUS_LOST) {
        finish(t, SRV_TUN_LINK_END);
    } else if (status > SRV_TUN_ATT_BASE && status < SRV_TUN_ATT_END) {
        /* The node answered the write with an ATT error: it has no
         * tunnel. */
        t->none = true;
        finish(t, SRV_TUN_NONE);
    } else {
        /* The panel's own stack did not send it (no buffer, busy): the
         * node never saw it.  It goes again at the next KEEPALIVE, within
         * the 1000ms the write has been due. */
        ++t->resends;
        t->went = t->went_before;
        t->state = SRV_TUN_DUE;
    }
}

/**
 * @brief An answer of the write in hand.
 * @param t      The tunnel, waiting for it.
 * @param a      The answer.
 * @param now_ms The clock, ms.
 */
static void answered(srv_tun_t *t, const rcnode_tans_t *a, uint32_t now_ms)
{
    srv_tun_job_t *j = t->job;
    if (a->status == RCNODE_TUN_BUSY) {
        if (!t->busy_any) {
            t->busy_any = true;
            t->busy_ms = now_ms;
        }
        if ((uint32_t)(now_ms - t->busy_ms) >= SRV_TUN_BUSY_MS) {
            finish(t, SRV_TUN_BUSY);
            return;
        }
        ++t->busies;
        wait_due(t, now_ms);
        return;
    }
    memcpy(&j->ans[j->got], a->f, (size_t)a->n * sizeof(a->f[0]));
    j->got = (uint16_t)(j->got + a->n);
    t->busy_any = false;
    if (a->status != RCNODE_TUN_DONE) {
        finish(t, a->status);
    } else if (a->n < t->chunk || j->got >= j->n) {
        finish(t, SRV_TUN_DONE);     /* a NACK, or the last frame */
    } else if (t->stopped) {
        finish(t, SRV_TUN_DROPPED);  /* the rest goes no more */
    } else {
        wait_due(t, now_ms);
    }
}

bool srv_tun_feed(srv_tun_t *t, const uint8_t *pkt, size_t len,
                  uint32_t now_ms)
{
    if (t == NULL || pkt == NULL || len == 0u
        || pkt[0] != RCNODE_T_SRV_TANS) {
        return false;
    }
    rcnode_tans_t a;
    if (rcnode_dec_tans(pkt, len, &a) != RCNODE_OK) {
        ++t->bad;
        return true;
    }
    const bool mine = (t->state == SRV_TUN_WRITING
                       || t->state == SRV_TUN_WAITING)
                      && a.tag == t->tag;
    if (!mine) {
        ++t->late;
        return true;
    }
    if (t->state == SRV_TUN_WAITING
        && (uint32_t)(now_ms - t->acked_ms) >= SRV_TUN_ANSWER_MS) {
        /* At 1000ms or later: the timeout, whichever came first. */
        ++t->late;
        finish(t, SRV_TUN_TIMEOUT);
        return true;
    }
    if (a.n > t->chunk || (a.status == RCNODE_TUN_BUSY && a.n != 0u)) {
        ++t->bad;
        return true;
    }
    ++t->answers;
    answered(t, &a, now_ms);
    return true;
}

void srv_tun_tick(srv_tun_t *t, uint32_t now_ms)
{
    if (t == NULL) {
        return;
    }
    if (t->state == SRV_TUN_WAITING
        && (uint32_t)(now_ms - t->acked_ms) >= SRV_TUN_ANSWER_MS) {
        finish(t, SRV_TUN_TIMEOUT);
    } else if (t->state == SRV_TUN_DUE && t->busy_any
               && (uint32_t)(now_ms - t->busy_ms) >= SRV_TUN_BUSY_MS) {
        /* BUSY for 1000ms: no retry after it. */
        finish(t, SRV_TUN_BUSY);
    } else if (t->state == SRV_TUN_DUE
               && (uint32_t)(now_ms - t->due_ms) >= SRV_TUN_ANSWER_MS) {
        /* No KEEPALIVE went for 1000ms: the panel did not pass or the
         * stream stopped. */
        finish(t, t->went ? SRV_TUN_TIMEOUT : SRV_TUN_NOT_SENT);
    }
}

void srv_tun_panel(srv_tun_t *t, bool stopped)
{
    if (t == NULL) {
        return;
    }
    t->stopped = stopped;
    if (stopped && t->state == SRV_TUN_DUE) {
        finish(t, t->went ? SRV_TUN_DROPPED : SRV_TUN_NOT_SENT);
    }
}

void srv_tun_link(srv_tun_t *t, bool up)
{
    if (t == NULL) {
        return;
    }
    if (up) {
        t->none = false;
        return;
    }
    if (t->job != NULL) {
        finish(t, t->went ? SRV_TUN_LINK_END : SRV_TUN_NOT_SENT);
    }
}

srv_tun_job_t *srv_tun_take(srv_tun_t *t)
{
    if (t == NULL || t->ended == NULL) {
        return NULL;
    }
    srv_tun_job_t *j = t->ended;
    t->ended = NULL;
    return j;
}

uint32_t srv_tun_job_ms_max(uint16_t n, uint16_t mtu)
{
    const uint32_t writes = srv_tun_writes_for(n, mtu);
    /* A write: 1000ms due, 1000ms to its acknowledgement, 1000ms to its
     * answer; BUSY adds 1000ms of retries and one last write. */
    return writes * (3u * SRV_TUN_ANSWER_MS + SRV_TUN_BUSY_MS
                     + 3u * SRV_TUN_ANSWER_MS);
}

bool srv_tun_usable(const srv_tun_t *t)
{
    return t != NULL && !t->none;
}
