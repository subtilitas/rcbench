/**
 * @file
 * @brief The panel's THROTTLE and BENCH subscription to the servo node
 *        (srv_thr.h).
 *
 * SPDX-License-Identifier: MIT
 */

#include "srv_thr.h"

#include <string.h>

#include "link_page_ids.h"
#include "link_pages_bench.h"
#include "link_pages_sense.h"

_Static_assert(SRV_THR_SLOT < RCNODE_SUB_SLOTS, "the slot is one of the node's");
_Static_assert(LINK_BN_COUNT <= RCNODE_SUB_COUNT_MAX,
               "the BENCH page fits one slot");
_Static_assert(SRV_THR_SENSE_SLOT < RCNODE_SUB_SLOTS
               && SRV_THR_SENSE_SLOT != SRV_THR_SLOT,
               "the SENSE slot is another of the node's");

/**
 * @brief A slot's state: the BENCH slot's or the SENSE slot's.
 * @param t The writer.  @param slot The slot.  @return Its srv_sub_st_t.
 */
static uint8_t *st_of(srv_thr_t *t, uint8_t slot)
{
    return slot == SRV_THR_SENSE_SLOT ? &t->sense : &t->sub;
}

/**
 * @brief A slot's refusal time.
 * @param t The writer.  @param slot The slot.
 * @return A pointer to the slot's time, ms.
 */
static uint32_t *ms_of(srv_thr_t *t, uint8_t slot)
{
    return slot == SRV_THR_SENSE_SLOT ? &t->sense_ms : &t->sub_ms;
}

/**
 * @brief A slot's state when the subscriptions are (no longer) wanted.
 * @param st   Its state.  @param want Whether they are.
 * @return The new state.
 */
static uint8_t st_want(uint8_t st, bool want)
{
    if (want) {
        return (uint8_t)SRV_SUB_OWED;
    }
    return st == SRV_SUB_ON || st == SRV_SUB_SENT ? (uint8_t)SRV_SUB_END
                                                  : (uint8_t)SRV_SUB_OFF;
}

/** @brief The central's status for a write that timed out. */
#define STATUS_TIMEOUT 0xFFFFu

/**
 * @brief The way for a value closes: the node takes a 0 first.
 * @param t The writer.
 */
static void shut(srv_thr_t *t)
{
    t->open = false;
    t->zero_ok = false;
    t->ok_any = false;
}

/**
 * @brief The way opens once the node took a 0 and the run asks 0, or its
 *        entry value at the run's start.
 * @param t The writer.
 */
static void try_open(srv_thr_t *t)
{
    if (t->run && t->zero_ok
        && (t->thr == 0u || (t->entry && !t->opened))) {
        t->open = true;
        t->opened = true;
    }
}

/**
 * @brief Whether no THROTTLE reached the node for so long that it holds 0.
 * @param t The writer.  @param now_ms The clock, ms.
 * @return true when no THROTTLE reached the node for so long that it holds 0.
 */
static bool gone(const srv_thr_t *t, uint32_t now_ms)
{
    return t->ok_any
           && (uint32_t)(now_ms - t->ok_ms) >= RCNODE_THR_AGE_MS;
}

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
    t->sense = t->sub;
    t->have_sense = false;
    t->op_known = false;
    shut(t);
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
    if (run && (!t->run || mask != t->mask)) {
        shut(t);
        t->opened = false;
    }
    t->run = run;
    t->mask = run ? mask : t->mask;
    t->thr = (!run) ? 0u : (thr > RCNODE_THR_MAX ? (uint16_t)RCNODE_THR_MAX : thr);
    try_open(t);
}

void srv_thr_entry(srv_thr_t *t, bool entry)
{
    if (t != NULL) {
        t->entry = entry;
    }
}

bool srv_thr_waits(const srv_thr_t *t)
{
    return t != NULL && t->run && !t->open && t->thr != 0u
           && !(t->entry && !t->opened);
}

void srv_thr_op(srv_thr_t *t, uint8_t seq, uint8_t op, uint8_t res,
                uint8_t why)
{
    if (t == NULL) {
        return;
    }
    if (t->op_known && t->run && seq != t->op_seq
        && op == RCNODE_OP_SRV_THR && res == RCNODE_SOR_REFUSED
        && why != RCNODE_SOY_THR_AGED) {
        ++t->refusals;
    }
    t->op_known = true;
    t->op_seq = seq;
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
    t->sub = st_want(t->sub, want);
    t->sense = st_want(t->sense, want);
}

/**
 * @brief Whether the run's THROTTLE is due: the run drives, the panel is
 *        not stopped, and none went or the last went SRV_THR_MS ago.
 * @param t The writer.  @param now_ms The clock, ms.  @return true when due.
 */
static bool run_due(const srv_thr_t *t, uint32_t now_ms)
{
    return t->run && !t->stopped
           && (!t->any || (uint32_t)(now_ms - t->sent_ms) >= SRV_THR_MS);
}

/**
 * @brief Whether a slot's SUB or end is due.
 * @param st Its state.  @param ms Its refusal time.  @param want Wanted.
 * @param now_ms The clock, ms.  @return true when a slot's SUB or end is due.
 */
static bool slot_due(uint8_t st, uint32_t ms, bool want, uint32_t now_ms)
{
    return st == SRV_SUB_OWED || st == SRV_SUB_END
           || (st == SRV_SUB_REFUSED && want
               && (uint32_t)(now_ms - ms) >= SRV_THR_SUB_RETRY_MS);
}

/**
 * @brief Whether a SUB or an end of either slot is due.
 * @param t The writer.  @param now_ms The clock, ms.  @return true when due.
 */
static bool sub_due(const srv_thr_t *t, uint32_t now_ms)
{
    return slot_due(t->sub, t->sub_ms, t->want, now_ms)
           || slot_due(t->sense, t->sense_ms, t->want, now_ms);
}

bool srv_thr_due(const srv_thr_t *t, uint32_t now_ms)
{
    return t != NULL && t->wr_op == 0u
           && (t->zero_due || run_due(t, now_ms) || sub_due(t, now_ms));
}

bool srv_thr_first(const srv_thr_t *t, uint32_t now_ms)
{
    return t != NULL && t->wr_op == 0u && !t->thr_last
           && (t->zero_due || run_due(t, now_ms));
}

void srv_thr_other(srv_thr_t *t)
{
    if (t != NULL) {
        t->thr_last = false;
    }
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
    /* A due SUB gets the turn right after a THROTTLE, never after
     * another write; a zero never waits. */
    const bool give_way = t->thr_last && sub_due(t, now_ms);
    if (t->zero_due || (run_due(t, now_ms) && !give_way)) {
        w->op = RCNODE_OP_SRV_THR;
        w->thr_seq = (uint8_t)(t->any ? t->seq + 1u : 0u);
        /* The zero goes to the outputs the last value went to. */
        const bool zero = t->zero_due || t->stopped || !t->run || !t->open
                          || gone(t, now_ms);
        w->thr = zero ? 0u : t->thr;
        w->thr_mask = t->run ? t->mask : t->last_mask;
        return w->thr_mask != 0u;
    }
    if (!sub_due(t, now_ms)) {
        return false;
    }
    /* The BENCH slot first, then the SENSE slot. */
    const bool bench = slot_due(t->sub, t->sub_ms, t->want, now_ms);
    w->op = RCNODE_OP_SRV_SUB;
    w->sub_slot = (uint8_t)(bench ? SRV_THR_SLOT : SRV_THR_SENSE_SLOT);
    if ((bench ? t->sub : t->sense) == SRV_SUB_END) {
        w->sub_period = 0u;
        return true;
    }
    w->sub_page = (uint8_t)(bench ? LINK_PAGE_BENCH : LINK_PAGE_SENSE);
    w->sub_off = (uint8_t)(bench ? 0u : LINK_SN_FLAGS);
    w->sub_count = (uint8_t)(bench ? LINK_BN_COUNT : 1u);
    w->sub_period = (uint8_t)SRV_THR_PERIOD;
    return true;
}

void srv_thr_sent(srv_thr_t *t, const rcnode_ctl_t *w, uint32_t now_ms)
{
    if (t == NULL || w == NULL) {
        return;
    }
    t->wr_op = w->op;
    t->thr_last = w->op == RCNODE_OP_SRV_THR;
    if (w->op == RCNODE_OP_SRV_THR) {
        if (gone(t, now_ms)) {
            shut(t);
        }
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
        t->wr_slot = w->sub_slot;
        *st_of(t, w->sub_slot) = w->sub_period == 0u ? (uint8_t)SRV_SUB_OFF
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
        if (ok && t->run) {
            t->ok_any = true;
            t->ok_ms = now_ms;
            t->zero_ok = t->zero_ok || t->wr_thr == 0u;
            try_open(t);
        }
        /* A zero that did not reach the node is owed again; a value is
         * not: the next goes in 50ms. */
        if (timeout && t->wr_thr == 0u && (t->stopped || !t->run)) {
            t->zero_due = true;
        }
        return;
    }
    uint8_t *st = st_of(t, t->wr_slot);
    if (op != RCNODE_OP_SRV_SUB || *st != SRV_SUB_SENT) {
        return;
    }
    if (ok) {
        *st = (uint8_t)SRV_SUB_ON;
    } else if (timeout) {
        *st = (uint8_t)SRV_SUB_OWED;
    } else {
        /* Refused by the central or the node: asked again later. */
        *st = (uint8_t)SRV_SUB_REFUSED;
        *ms_of(t, t->wr_slot) = now_ms;
    }
}

bool srv_thr_owns(const srv_thr_t *t, uint8_t op)
{
    return t != NULL && t->wr_op != 0u && t->wr_op == op;
}

/**
 * @brief A slot's state on one of its packets that is not DATA.
 * @param t The writer.  @param slot The slot.  @param status Its status.
 * @param now_ms Its arrival, ms.
 */
static void slot_status(srv_thr_t *t, uint8_t slot, uint8_t status,
                        uint32_t now_ms)
{
    uint8_t *st = st_of(t, slot);
    if (status == RCNODE_SUB_DATA) {
        if (*st == SRV_SUB_SENT) {
            *st = (uint8_t)SRV_SUB_ON;   /* packets before the answer */
        }
    } else if (status == RCNODE_SUB_REFUSED) {
        if (t->want) {
            *st = (uint8_t)SRV_SUB_REFUSED;
            *ms_of(t, slot) = now_ms;
        }
    } else if (status == RCNODE_SUB_NACK) {
        *st = (uint8_t)SRV_SUB_NACK;
    } else if (*st == SRV_SUB_ON) {   /* ENDED */
        *st = t->want ? (uint8_t)SRV_SUB_OWED : (uint8_t)SRV_SUB_OFF;
    }
}

void srv_thr_page(srv_thr_t *t, const rcnode_page_t *p, uint32_t now_ms)
{
    if (t == NULL || p == NULL
        || (p->slot != SRV_THR_SLOT && p->slot != SRV_THR_SENSE_SLOT)) {
        return;
    }
    const bool data = p->status == RCNODE_SUB_DATA;
    if (p->status == RCNODE_SUB_REFUSED || p->status == RCNODE_SUB_NACK) {
        t->why = p->why;
    }
    if (p->slot == SRV_THR_SENSE_SLOT) {
        t->have_sense = data && p->page == LINK_PAGE_SENSE
                        && p->off == LINK_SN_FLAGS && p->n >= 1u;
        if (t->have_sense) {
            t->sense_flags = p->regs[0];
            t->sense_at = now_ms;
            t->sense_age = p->age_ms;
        }
    } else {
        t->have_page = data;
        if (data) {
            t->page = *p;
            t->page_ms = now_ms;
            ++t->pages;
        }
    }
    slot_status(t, p->slot, p->status, now_ms);
}

bool srv_thr_clip(const srv_thr_t *t, uint32_t now_ms, bool *clipped,
                  uint32_t *age_ms)
{
    if (t == NULL || !t->have_sense) {
        return false;
    }
    if (clipped != NULL) {
        *clipped = (t->sense_flags & LINK_SN_I228_CLIPPED) != 0u;
    }
    if (age_ms != NULL) {
        *age_ms = (uint32_t)(now_ms - t->sense_at) + t->sense_age;
    }
    return true;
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
