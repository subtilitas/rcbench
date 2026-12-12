/**
 * @file node_srv_sub.c
 * @brief The servo node's page subscriptions (node_srv_sub.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_sub.h"

#include <string.h>

#include "mstime.h"

void nsub_init(nsub_t *s)
{
    memset(s, 0, sizeof *s);
}

void nsub_end_all(nsub_t *s)
{
    for (unsigned k = 0; k < RCNODE_SUB_SLOTS; ++k) {
        s->s[k].on = false;
    }
}

/**
 * @brief A packet without registers.
 * @param out    Receives it.
 * @param slot   The slot.
 * @param status RCNODE_SUB_*.
 * @param why    Its reason.
 * @param page   The page named.
 * @param off    The register named.
 */
static void bare(rcnode_page_t *out, uint8_t slot, uint8_t status, uint8_t why,
                 uint8_t page, uint8_t off)
{
    memset(out, 0, sizeof *out);
    out->slot = slot;
    out->status = status;
    out->why = why;
    out->page = page;
    out->off = off;
}

bool nsub_take(nsub_t *s, const rcnode_ctl_t *c, bool accepted, uint32_t now,
               rcnode_page_t *out)
{
    if (c->sub_slot >= RCNODE_SUB_SLOTS) {
        return false;
    }
    nsub_slot_t *k = &s->s[c->sub_slot];
    if (c->sub_period == 0u) {
        k->on = false;
        bare(out, c->sub_slot, RCNODE_SUB_ENDED, 0u, k->page, k->off);
        return true;
    }
    if (!accepted) {
        k->on = false;
        bare(out, c->sub_slot, RCNODE_SUB_REFUSED, RCNODE_SOY_NO_PANEL,
             c->sub_page, c->sub_off);
        return true;
    }
    const uint8_t gen = (uint8_t)(k->gen + 1u);
    memset(k, 0, sizeof *k);
    k->gen = gen;
    k->on = true;
    k->page = c->sub_page;
    k->off = c->sub_off;
    k->count = c->sub_count;
    k->period = c->sub_period;
    k->first = true;
    k->last_ms = now;
    return false;
}

int nsub_next(const nsub_t *s, uint32_t now)
{
    int best = -1;
    uint32_t best_over = 0u;
    for (unsigned i = 0; i < RCNODE_SUB_SLOTS; ++i) {
        const nsub_slot_t *k = &s->s[i];
        if (!k->on) {
            continue;
        }
        const uint32_t period = (uint32_t)k->period * RCNODE_SUB_STEP_MS;
        if (!k->first && !mstime_elapsed(now, k->last_ms, period)) {
            continue;
        }
        /* First reads before every other; then the longest past due. */
        const uint32_t over = k->first ? UINT32_MAX : (now - k->last_ms) - period;
        if (best < 0 || over > best_over) {
            best = (int)i;
            best_over = over;
        }
    }
    return best;
}

bool nsub_give_way(nsub_t *s, bool poll_due)
{
    if (!s->yield || !poll_due) {
        return false;
    }
    s->yield = false;
    return true;
}

nsub_step_t nsub_work(nsub_t *s, const nsub_ops_t *ops, rcnode_page_t *out)
{
    const int i = nsub_next(s, ops->now_ms(ops->ctx));
    if (i < 0) {
        return NSUB_IDLE;
    }
    s->yield = true;
    nsub_slot_t *k = &s->s[i];
    const uint8_t gen = k->gen;
    k->first = false;
    k->last_ms = ops->now_ms(ops->ctx);
    uint16_t regs[RCNODE_SUB_COUNT_MAX];
    uint8_t nack = 0u;
    const uint8_t res = ops->read(ops->ctx, k->page, k->off, k->count, regs, &nack);
    const uint32_t t = ops->now_ms(ops->ctx);
    if (!k->on || k->gen != gen) {
        /* Ended or replaced while the read waited (the pump runs inside
         * it): nothing of it is pushed. */
        return NSUB_READ;
    }
    if (res == RCNODE_SOR_NACK) {
        ++s->nacks;
        k->on = false;
        bare(out, (uint8_t)i, RCNODE_SUB_NACK, nack, k->page, k->off);
        return NSUB_PUSH;
    }
    if (res == RCNODE_SOR_TAKEN) {
        ++s->reads;
        memcpy(k->regs, regs, (size_t)k->count * sizeof regs[0]);
        k->have = true;
        k->read_ms = t;
    } else {
        ++s->missed;
    }
    if (!k->have) {
        return NSUB_READ;
    }
    bare(out, (uint8_t)i, RCNODE_SUB_DATA, 0u, k->page, k->off);
    out->n = k->count;
    const uint32_t age = t - k->read_ms;
    out->age_ms = (uint16_t)(age > UINT16_MAX ? UINT16_MAX : age);
    memcpy(out->regs, k->regs, (size_t)k->count * sizeof k->regs[0]);
    return NSUB_PUSH;
}
