/**
 * @file
 * @brief The panel's THROTTLE and BENCH subscription to the servo node
 *        (srv_thr.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_thr.h"

#include <string.h>

_Static_assert(SRV_THR_SLOT < RCNODE_SUB_SLOTS, "the slot is one of the node's");
_Static_assert(LINK_BN_COUNT <= RCNODE_SUB_COUNT_MAX,
               "the BENCH page fits one slot");

/** @brief The central's status for a write that timed out. */
#define STATUS_TIMEOUT 0xFFFFu

void srv_thr_init(srv_thr_t *t)
{
    if (t != NULL) {
        memset(t, 0, sizeof(*t));
    }
}

void srv_thr_link(srv_thr_t *t, bool up)
{
    if (t == NULL) {
        return;
    }
    (void)up;
    /* The node judges seq per link and ends every slot with the link. */
    t->any = false;
    t->zero_due = false;
    t->wr_op = 0u;
    t->thr_last = false;
    t->have_page = false;
    t->sub = t->want ? (uint8_t)SRV_SUB_OWED : (uint8_t)SRV_SUB_OFF;
}

void srv_thr_set(srv_thr_t *t, bool run, uint16_t mask, uint16_t thr)
{
    if (t == NULL) {
        return;
    }
    mask &= (uint16_t)RCNODE_SPT_PORTS;
    run = run && mask != 0u;
    if (t->run && !run && t->any) {
        t->zero_due = true;   /* the run's end: 0 at once */
    }
    t->run = run;
    t->mask = run ? mask : t->mask;
    t->thr = (!run) ? 0u : (thr > RCNODE_THR_MAX ? (uint16_t)RCNODE_THR_MAX : thr);
}

void srv_thr_panel(srv_thr_t *t, bool stopped)
{
    if (t == NULL) {
        return;
    }
    if (stopped && !t->stopped && t->any) {
        t->zero_due = true;   /* a stop: 0 at once */
    }
    t->stopped = stopped;
}

void srv_thr_want(srv_thr_t *t, bool want)
{
    if (t == NULL || want == t->want) {
        return;
    }
    t->want = want;
    if (want) {
        t->sub = (uint8_t)SRV_SUB_OWED;
    } else if (t->sub == SRV_SUB_ON || t->sub == SRV_SUB_SENT) {
        t->sub = (uint8_t)SRV_SUB_END;
    } else {
        t->sub = (uint8_t)SRV_SUB_OFF;
    }
}

/**
 * @brief Whether the run's THROTTLE is due: the run drives, the panel is
 *        not stopped, and none went or the last went SRV_THR_MS ago.
 * @param t The writer.  @param now_ms The clock.  @return true when due.
 */
static bool run_due(const srv_thr_t *t, uint32_t now_ms)
{
    return t->run && !t->stopped
           && (!t->any || (uint32_t)(now_ms - t->sent_ms) >= SRV_THR_MS);
}

/**
 * @brief Whether the SUB or its end is due.
 * @param t The writer.  @param now_ms The clock.  @return true when due.
 */
static bool sub_due(const srv_thr_t *t, uint32_t now_ms)
{
    return t->sub == SRV_SUB_OWED || t->sub == SRV_SUB_END
           || (t->sub == SRV_SUB_REFUSED && t->want
               && (uint32_t)(now_ms - t->sub_ms) >= SRV_THR_SUB_RETRY_MS);
}

bool srv_thr_due(const srv_thr_t *t, uint32_t now_ms)
{
    return t != NULL && t->wr_op == 0u
           && (t->zero_due || run_due(t, now_ms) || sub_due(t, now_ms));
}

bool srv_thr_build(const srv_thr_t *t, uint32_t now_ms, rcnode_ctl_t *w)
{
    if (t == NULL || w == NULL) {
        return false;
    }
    memset(w, 0, sizeof(*w));
    if (t->wr_op != 0u) {
        return false;
    }
    /* A due SUB gets the turn after a THROTTLE; a zero never waits. */
    const bool give_way = t->thr_last && sub_due(t, now_ms);
    if (t->zero_due || (run_due(t, now_ms) && !give_way)) {
        w->op = RCNODE_OP_SRV_THR;
        w->thr_seq = (uint8_t)(t->any ? t->seq + 1u : 0u);
        /* The zero goes to the outputs the last value went to. */
        const bool zero = t->zero_due || t->stopped || !t->run;
        w->thr = zero ? 0u : t->thr;
        w->thr_mask = t->run ? t->mask : t->last_mask;
        return w->thr_mask != 0u;
    }
    if (sub_due(t, now_ms)) {
        w->op = RCNODE_OP_SRV_SUB;
        w->sub_slot = (uint8_t)SRV_THR_SLOT;
        if (t->sub == SRV_SUB_END) {
            w->sub_period = 0u;
            return true;
        }
        w->sub_page = (uint8_t)LINK_PAGE_BENCH;
        w->sub_off = 0u;
        w->sub_count = (uint8_t)LINK_BN_COUNT;
        w->sub_period = (uint8_t)SRV_THR_PERIOD;
        return true;
    }
    return false;
}

void srv_thr_sent(srv_thr_t *t, const rcnode_ctl_t *w, uint32_t now_ms)
{
    if (t == NULL || w == NULL) {
        return;
    }
    t->wr_op = w->op;
    t->thr_last = w->op == RCNODE_OP_SRV_THR;
    if (w->op == RCNODE_OP_SRV_THR) {
        t->any = true;
        t->seq = w->thr_seq;
        t->sent_ms = now_ms;
        t->last = w->thr;
        t->last_mask = w->thr_mask;
        t->wr_thr = w->thr;
        t->zero_due = false;
        ++t->thrs;
        t->zeros += w->thr == 0u ? 1u : 0u;
    } else if (w->op == RCNODE_OP_SRV_SUB) {
        t->sub = w->sub_period == 0u ? (uint8_t)SRV_SUB_OFF
                                     : (uint8_t)SRV_SUB_SENT;
    }
}

void srv_thr_written(srv_thr_t *t, bool ok, uint16_t status, uint32_t now_ms)
{
    if (t == NULL || t->wr_op == 0u) {
        return;
    }
    const uint8_t op = t->wr_op;
    t->wr_op = 0u;
    const bool timeout = !ok && status == STATUS_TIMEOUT;
    if (op == RCNODE_OP_SRV_THR) {
        /* A zero that did not reach the node is owed again; a value is
         * not: the next goes in 50ms. */
        if (timeout && t->wr_thr == 0u && (t->stopped || !t->run)) {
            t->zero_due = true;
        }
        return;
    }
    if (op != RCNODE_OP_SRV_SUB || t->sub != SRV_SUB_SENT) {
        return;
    }
    if (ok) {
        t->sub = (uint8_t)SRV_SUB_ON;
    } else if (timeout) {
        t->sub = (uint8_t)SRV_SUB_OWED;
    } else {
        /* Refused by the central or the node: asked again later. */
        t->sub = (uint8_t)SRV_SUB_REFUSED;
        t->sub_ms = now_ms;
    }
}

bool srv_thr_owns(const srv_thr_t *t, uint8_t op)
{
    return t != NULL && t->wr_op != 0u && t->wr_op == op;
}

void srv_thr_page(srv_thr_t *t, const rcnode_page_t *p, uint32_t now_ms)
{
    if (t == NULL || p == NULL || p->slot != SRV_THR_SLOT) {
        return;
    }
    switch (p->status) {
    case RCNODE_SUB_DATA:
        t->page = *p;
        t->page_ms = now_ms;
        t->have_page = true;
        ++t->pages;
        if (t->sub == SRV_SUB_SENT) {
            t->sub = (uint8_t)SRV_SUB_ON;   /* packets before the answer */
        }
        break;
    case RCNODE_SUB_REFUSED:
        t->why = p->why;
        t->have_page = false;
        if (t->want) {
            t->sub = (uint8_t)SRV_SUB_REFUSED;
            t->sub_ms = now_ms;
        }
        break;
    case RCNODE_SUB_NACK:
        t->why = p->why;
        t->have_page = false;
        t->sub = (uint8_t)SRV_SUB_NACK;
        break;
    default:   /* ENDED */
        t->have_page = false;
        if (t->sub == SRV_SUB_ON) {
            t->sub = t->want ? (uint8_t)SRV_SUB_OWED : (uint8_t)SRV_SUB_OFF;
        }
        break;
    }
}

bool srv_thr_bench(const srv_thr_t *t, uint32_t now_ms, uint16_t *regs,
                   uint32_t *age_ms)
{
    if (t == NULL || !t->have_page || t->page.page != LINK_PAGE_BENCH
        || t->page.off != 0u || t->page.n < LINK_BN_COUNT) {
        return false;
    }
    if (regs != NULL) {
        memcpy(regs, t->page.regs, (size_t)LINK_BN_COUNT * sizeof(regs[0]));
    }
    if (age_ms != NULL) {
        *age_ms = (uint32_t)(now_ms - t->page_ms) + t->page.age_ms;
    }
    return true;
}
