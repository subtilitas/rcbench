/**
 * @file
 * @brief The servo node's judgement of a central's THROTTLE
 *        (node_srv_thr.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_thr.h"

#include <string.h>

#include "link_page_ids.h"
#include "link_pages_control.h"
#include "node_srv_bind.h"
#include "node_srv_poll.h"

void nthr_init(nthr_t *t)
{
    memset(t, 0, sizeof *t);
    t->last_why = RCNODE_SOY_OK;
}

/** @brief The rows the throttle outputs are read from: each read (or
 *         found absent) since the last IDENTITY and since the last tunnel
 *         WRITE that may change them (stale_rows). */
#define NTHR_ROWS ((1u << NODE_SRV_ROW_OUTPUTS) | (1u << NODE_SRV_ROW_OUTPUTS_HI) \
                   | (1u << NODE_SRV_ROW_CHAN_CFG) | (1u << NODE_SRV_ROW_CHAN_CFG_HI) \
                   | (1u << NODE_SRV_ROW_PROG))

uint16_t nthr_bound(const node_srv_view_t *v, bool *known)
{
    const bool k = v->linked && v->board != 0u
                   && (v->read_rows & ~v->stale_rows & NTHR_ROWS) == NTHR_ROWS;
    if (known != NULL) {
        *known = k;
    }
    if (!k) {
        return 0u;
    }
    nsb_out_t outs[NSB_OUTS];
    nsb_outputs(v->board, v->outputs, v->chan_cfg, true, outs);
    return (uint16_t)(nsb_throttles(outs) | nsb_prog_throttles(v->board, v->prog));
}

uint32_t nthr_wrote(uint8_t page)
{
    switch (page) {
    case LINK_PAGE_OUTPUTS:
    case LINK_PAGE_OUTPUTS_HI:
    case LINK_PAGE_CHAN_CFG:
    case LINK_PAGE_CHAN_CFG_HI:
    case LINK_PAGE_PROG:
    case LINK_PAGE_BIND_CFG:
    case LINK_PAGE_BIND_OUT:
    case LINK_PAGE_BIND:
    case LINK_PAGE_BIND_CFG_HI:
    case LINK_PAGE_BIND_OUT_HI:
        return NTHR_ROWS;
    default:
        return 0u;
    }
}

/**
 * @brief Whether the policy is ARMED with the throttle among its roles.
 * @param p The policy.
 * @return true when the policy is ARMED with the throttle among its roles.
 */
static bool armed_for_throttle(const node_srv_pol_t *p)
{
    return p->arm == NODE_SRV_ARMED
           && (p->roles == (uint16_t)LINK_ARM_ALL
               || (p->roles & (uint16_t)LINK_ARM_THROTTLE) != 0u);
}

nthr_verdict_t nthr_judge(nthr_t *t, const node_srv_pol_t *p,
                          const node_srv_view_t *v, const rcnode_ctl_t *c,
                          bool granted)
{
    nthr_verdict_t r = { RCNODE_SOY_OK, false, false };
    if (t->have_seq && c->thr_seq == t->seq) {
        ++t->repeats;
        return r;
    }
    t->have_seq = true;
    t->seq = c->thr_seq;
    /* A new run: its first refusal is named, the last run's same one or not. */
    const bool new_run = p->arm == NODE_SRV_ARMED && p->arm_ms != t->run_ms;
    if (new_run) {
        t->run_ms = p->arm_ms;
    }
    bool known = false;
    const uint16_t bound = nthr_bound(v, &known);
    if (!armed_for_throttle(p)) {
        r.why = RCNODE_SOY_NOT_ARMED;
    } else if (!p->ble || !p->card) {
        /* An ARM kept across a disconnect (`srv ka on`) is not this
         * central's: it holds the card itself first. */
        r.why = RCNODE_SOY_NO_PANEL;
    } else if (!granted) {
        r.why = RCNODE_SOY_GRANT;
    } else if (!known || c->thr_mask != bound) {
        r.why = RCNODE_SOY_NOT_THROTTLE;
    } else if (p->thr_aged && c->thr != 0u) {
        r.why = RCNODE_SOY_THR_AGED;
    } else if (!p->thr_seen && c->thr != 0u) {
        /* The slider of a central that delivered none of its zeros. */
        r.why = RCNODE_SOY_THR_FIRST;
    }
    r.take = r.why == RCNODE_SOY_OK;
    r.report = r.why != t->last_why || (new_run && !r.take);
    t->last_why = r.why;
    if (r.take) {
        ++t->taken;
    } else {
        ++t->refused;
    }
    return r;
}
