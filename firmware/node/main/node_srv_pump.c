/**
 * @file node_srv_pump.c
 * @brief The order in which the servo node's pump takes the panel's
 *        operations (node_srv_pump.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_pump.h"

#include "rcnode.h"

nspm_late_t nspm_late(const srv_ev_t *ev, const node_srv_mark_t *now)
{
    switch (ev->kind) {
    case EV_ARM:
    case EV_RUN:
    case EV_ACCEPT:
    case EV_ASK_HOLD:
    case EV_PW_ON:
    case EV_PW_ON_BLE:
        if (ev->mark.stop != now->stop) {
            return NSPM_STOPPED;
        }
        return ev->mark.safe != now->safe ? NSPM_SAFED : NSPM_FRESH;
    default:
        return NSPM_FRESH;
    }
}

/**
 * @brief Take the STOP and the SAFE posted since the last call.
 * @param seen The counts taken; moved to the counts now.
 * @param ops  Where they go.
 * @return true when a STOP was taken.
 */
static bool follow(node_srv_mark_t *seen, const nspm_ops_t *ops)
{
    const node_srv_mark_t now = node_srv_evq_marks();
    const bool stop = now.stop != seen->stop;
    const bool safe = now.safe != seen->safe;
    *seen = now;
    if (stop) {
        ops->stop(ops->ctx);
    }
    if (safe) {
        ops->safe(ops->ctx);
    }
    return stop;
}

bool nspm_run(node_srv_mark_t *seen, const nspm_ops_t *ops)
{
    bool stop = follow(seen, ops);
    srv_ev_t ev;
    while (node_srv_evq_take(&ev)) {
        /* Read after the operation left the queue: its stamp is never
         * ahead of the counts. */
        stop = follow(seen, ops) || stop;
        ops->event(ops->ctx, &ev, nspm_late(&ev, seen));
    }
    return stop;
}

uint8_t nspm_drop(nsg_t *g, node_srv_pol_t *p, nsp_t *pw, const srv_ev_t *ev,
                  nspm_late_t why)
{
    if (ev->kind == EV_PW_ON || ev->kind == EV_PW_ON_BLE) {
        nsp_post_on(pw, ev->value,
                    why == NSPM_STOPPED ? NODE_SRV_PW_STOP : NODE_SRV_PW_OFF_OWED);
        return 0u;
    }
    if (ev->kind == EV_ARM || ev->kind == EV_ACCEPT) {
        (void)nsg_end(g, NSG_END_OTHER);    /* outside the run: as taken */
    }
    if (why != NSPM_STOPPED || ev->kind == EV_ACCEPT) {
        return 0u;
    }
    node_srv_pol_arm_failed(p, NODE_SRV_ARM_STOP);
    return RCNODE_SEV_ARM_FAILED;
}
