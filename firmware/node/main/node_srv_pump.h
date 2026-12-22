/**
 * @file node_srv_pump.h
 * @brief The order in which the servo node's pump takes the panel's
 *        operations (node_srv_evq.h): a STOP or a SAFE goes before every
 *        operation posted before it.  Pure C, under the host suite
 *        (test_node_srv_pump); node_srv_link.c is its glue.
 *
 * node_srv_evq.c counts the STOPs and the SAFEs posted and stamps each
 * queued operation with both counts at its post, before the operation goes
 * into the queue.  The pump reads the counts after each operation it takes
 * from the queue.  A count that moved is a STOP or a SAFE not yet taken: it
 * is taken first.  An operation whose stamp is behind the count was posted
 * before that STOP or SAFE.  The one that arms or switches on is dropped
 * then (nspm_drop()):
 *
 * | Operation | Older than a STOP | Older than a SAFE |
 * | --- | --- | --- |
 * | ARM, RUN, ACCEPT, the card's hold | dropped | dropped |
 * | an ON of the screen or a central | dropped | dropped |
 * | KEEPALIVE, the card's release, RUN's end, RESTART | taken | taken |
 *
 * A STOP or SAFE posted after the counts were read is taken by the next
 * pump, which runs before the next frame to the IOmcu.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_evq.h"
#include "node_srv_grant.h"
#include "node_srv_policy.h"
#include "node_srv_pw.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What came after an operation that arms or switches on. */
typedef enum {
    NSPM_FRESH = 0, /**< nothing: the operation is taken */
    NSPM_STOPPED,   /**< a STOP */
    NSPM_SAFED,     /**< a SAFE and no STOP */
} nspm_late_t;

/** @brief Where the operations go. */
typedef struct {
    /** @brief Take a STOP. */
    void (*stop)(void *ctx);
    /** @brief Take a SAFE. */
    void (*safe)(void *ctx);
    /** @brief Take an operation, or drop it (nspm_drop()) unless @p late
     *         is NSPM_FRESH. */
    void (*event)(void *ctx, const srv_ev_t *ev, nspm_late_t late);
    void *ctx; /**< handed to each */
} nspm_ops_t;

/**
 * @brief One pass: every STOP, SAFE and operation waiting in
 *        node_srv_evq.c, in the order above.
 * @param seen The counts already taken; {0, 0} at the start.
 * @param ops  Where they go.
 * @return true when a STOP was taken.
 */
bool nspm_run(node_srv_mark_t *seen, const nspm_ops_t *ops);

/**
 * @brief Whether an operation is dropped for a STOP or SAFE after it.
 * @param ev  The operation with its stamp.
 * @param now The counts, read after the operation left the queue.
 * @return NSPM_FRESH to take it, else what came after it.
 */
nspm_late_t nspm_late(const srv_ev_t *ev, const node_srv_mark_t *now);

/**
 * @brief The end of a dropped operation.  An ON ends REFUSED with STOP
 *        after a STOP and with OFF OWED after a SAFE.  An ARM or
 *        ACCEPT ends the run's grant, as one taken does.  Older than a
 *        STOP, all but the ACCEPT set arm_why to NODE_SRV_ARM_STOP.  The card is not touched: the STOP
 *        or the SAFE closed it.
 * @param g   The run's grant.
 * @param p   The policy.
 * @param pw  The switch of the rail and the ports.
 * @param ev  The operation.
 * @param why NSPM_STOPPED or NSPM_SAFED.
 * @return RCNODE_SEV_ARM_FAILED for the next frame, or 0.
 */
uint8_t nspm_drop(nsg_t *g, node_srv_pol_t *p, nsp_t *pw, const srv_ev_t *ev,
                  nspm_late_t why);

#ifdef __cplusplus
}
#endif
