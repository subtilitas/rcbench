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
 * then (nspm_drop()).  An OFF pressed on the node goes before every operation
 * taken after it too; what it refuses from then on is node_srv_grant.h's.
 *
 * | Operation | Older than a STOP | Older than a SAFE |
 * | --- | --- | --- |
 * | ARM, RUN, ACCEPT, the card's hold | dropped | dropped |
 * | GRANT | dropped, its number used up | taken |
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

/** @brief Where the operations go.  Each call adds its RCNODE_SEV_* for the
 *         next frame to @p sev. */
typedef struct {
    /** @brief Take a STOP. */
    void (*stop)(uint8_t *sev);
    /** @brief Take a SAFE. */
    void (*safe)(uint8_t *sev);
    /** @brief Take the OFFs pressed on the node (nce_off_here()). */
    void (*off)(void);
    /** @brief Take an operation; never one that is dropped. */
    void (*event)(uint8_t *sev, const srv_ev_t *ev);
    /** @brief An operation was dropped (nspm_drop()): for the log. */
    void (*dropped)(const srv_ev_t *ev, nspm_late_t why);
    nsg_t          *grant; /**< the run's grant, for nspm_drop() */
    node_srv_pol_t *pol;   /**< the policy */
    nsp_t          *pw;    /**< the switch of the rail and the ports */
} nspm_ops_t;

/**
 * @brief One pass: every STOP, SAFE and operation waiting in
 *        node_srv_evq.c, in the order above.  An operation older than a
 *        STOP or SAFE ends in nspm_drop() here and never reaches event().
 * @param seen The counts already taken; all 0 at the start.
 * @param ops  Where they go.
 * @param sev  Receives RCNODE_SEV_* for the next frame, added to its bits.
 * @return true when a STOP was taken.
 */
bool nspm_run(node_srv_mark_t *seen, const nspm_ops_t *ops, uint8_t *sev);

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
 *        STOP, all but the ACCEPT set arm_why to NODE_SRV_ARM_STOP.  An
 *        ACCEPT ends as a card closed without its hold, so its central
 *        waits for no card.  The card is not touched: the STOP or the SAFE
 *        closed it.
 * @param g   The run's grant.
 * @param p   The policy.
 * @param pw  The switch of the rail and the ports.
 * @param ev  The operation.
 * @param why NSPM_STOPPED or NSPM_SAFED.
 * @return RCNODE_SEV_ARM_FAILED or RCNODE_SEV_ASK_END for the next frame,
 *         or 0.
 */
uint8_t nspm_drop(nsg_t *g, node_srv_pol_t *p, nsp_t *pw, const srv_ev_t *ev,
                  nspm_late_t why);

#ifdef __cplusplus
}
#endif
