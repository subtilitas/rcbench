/**
 * @file
 * @brief The panel's THROTTLE and BENCH subscription to the servo node:
 *        the writes RCNODE_OP_SRV_THR and RCNODE_OP_SRV_SUB and the packet
 *        RCNODE_T_SRV_PAGE (rcnode_sub.h), for a MOTOR & ESC run on a node
 *        output.  Pure C, on the task that runs the node's controller
 *        (srv_node.h), which hands it its writes' turns and its packets.
 *
 * The rules:
 *
 * - THROTTLE: while the run drives (srv_thr_set()'s run), one write every
 *   SRV_THR_MS (50ms) with the throttle the run commands, 0 to 10000
 *   hundredths of a percent, and the outputs it drives (the node's
 *   throttle outputs, bit k S<k+1>).  seq counts up by one a write and
 *   wraps 255 to 0.  The first write of a run goes at once.
 * - A stop (the panel stands stopped, or a STOP is owed) and the run's
 *   end make the value 0 at once: one THROTTLE of 0 is owed and goes as
 *   the next write after the controller's STOP, SAFE and OFFs, with no
 *   wait for the 50ms; no value but 0 goes while the panel is stopped.  A
 *   THROTTLE of 0 that timed out is owed again; the node writes 0 at
 *   150ms without one (RCNODE_THR_AGE_MS).
 * - BENCH subscription: while wanted (srv_thr_want()), slot
 *   SRV_THR_SLOT reads the IOmcu's BENCH page, registers 0 to 12, every
 *   50ms.  A SUB the node refuses (no card held on the link yet) is asked
 *   again SRV_THR_SUB_RETRY_MS (250ms) after the refusal, one that timed
 *   out at once; a NACK of the IOmcu ends it until it is wanted again.
 *   No longer wanted, an end (period 0) goes once.  A new link owes the
 *   SUB again; its packets are the new link's.
 * - A SUB or its end that is due gets the turn after a THROTTLE of the run,
 *   once, when that THROTTLE is due as well: on a link whose writes take
 *   50ms or more the run's THROTTLE would take every turn.  A THROTTLE of
 *   0 owed never gives way.
 * - The BENCH registers (srv_thr_bench()) come from the last DATA packet
 *   of the slot, with their age: the time since the packet arrived plus
 *   the node's age_ms in it.
 *
 * Times are unsigned differences of a free-running 32-bit ms clock.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "link_pages.h"
#include "rcnode.h"
#include "rcnode_sub.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Times and the slot. @{ */
#define SRV_THR_MS            50u /**< a THROTTLE this often while the run drives */
#define SRV_THR_SUB_RETRY_MS 250u /**< a refused SUB is asked again after this */
#define SRV_THR_SLOT           0u /**< the BENCH page's slot */
#define SRV_THR_PERIOD         1u /**< its period, steps of 50ms */
/** @} */

/** @brief Where the BENCH subscription stands on this link. */
typedef enum {
    SRV_SUB_OFF = 0, /**< not wanted, none running */
    SRV_SUB_OWED,    /**< wanted, its SUB owed */
    SRV_SUB_SENT,    /**< its SUB in flight */
    SRV_SUB_ON,      /**< taken: packets come */
    SRV_SUB_REFUSED, /**< the node refused it: asked again after 250ms */
    SRV_SUB_NACK,    /**< the IOmcu refused the read: ended */
    SRV_SUB_END,     /**< not wanted: its end owed */
} srv_sub_st_t;

/** @brief The writer.  Its members are private but for the tests. */
typedef struct {
    bool     run;       /**< the run drives the node's throttle */
    uint16_t mask;      /**< the outputs it drives, bit k S<k+1> */
    uint16_t thr;       /**< the THROTTLE it commands, 0 to RCNODE_THR_MAX */
    bool     stopped;   /**< the panel stands stopped or a STOP is owed */
    bool     any;       /**< a THROTTLE went on this link */
    uint8_t  seq;       /**< the last THROTTLE's seq */
    uint32_t sent_ms;   /**< when it went */
    uint16_t last;      /**< its value */
    uint16_t last_mask; /**< its outputs */
    bool     zero_due;  /**< a THROTTLE of 0 is owed at once */
    uint8_t  wr_op;     /**< this writer's write in flight, 0 none */
    uint16_t wr_thr;    /**< its THROTTLE */
    bool     thr_last;  /**< this writer's last write was a THROTTLE */
    uint32_t thrs;      /**< THROTTLE writes handed over, counted */
    uint32_t zeros;     /**< of them with 0 */
    bool     want;      /**< the BENCH subscription is wanted */
    uint8_t  sub;       /**< srv_sub_st_t */
    uint32_t sub_ms;    /**< when it was refused */
    uint8_t  why;       /**< the last refusal's RCNODE_SOY_* or NACK code */
    bool     have_page; /**< page holds a DATA packet of this link */
    rcnode_page_t page; /**< it */
    uint32_t page_ms;   /**< its arrival */
    uint32_t pages;     /**< DATA packets taken, counted */
} srv_thr_t;

/** @brief Clear: no run, nothing wanted.  @param t NULL does nothing. */
void srv_thr_init(srv_thr_t *t);

/**
 * @brief The link came up or ended: no THROTTLE or packet of it counts on
 *        the next; the SUB is owed again while wanted.
 * @param t  The writer; NULL does nothing.
 * @param up Whether it came up.
 */
void srv_thr_link(srv_thr_t *t, bool up);

/**
 * @brief The run, once a pass: whether it drives the node's throttle, the
 *        outputs and the value.  A run that ends owes a THROTTLE of 0.
 * @param t    The writer; NULL does nothing.
 * @param run  It drives.
 * @param mask Its outputs, bit k S<k+1>; 0 is no run.
 * @param thr  Its THROTTLE; over RCNODE_THR_MAX reads RCNODE_THR_MAX.
 */
void srv_thr_set(srv_thr_t *t, bool run, uint16_t mask, uint16_t thr);

/**
 * @brief The panel stands stopped, or a STOP is owed: the value is 0 at
 *        once.
 * @param t       The writer; NULL does nothing.
 * @param stopped Whether it does.
 */
void srv_thr_panel(srv_thr_t *t, bool stopped);

/**
 * @brief Whether the BENCH subscription is wanted.
 * @param t    The writer; NULL does nothing.
 * @param want Whether it is.
 */
void srv_thr_want(srv_thr_t *t, bool want);

/**
 * @brief Whether a write of this writer is due now.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock.
 * @return true when srv_thr_build() has one.
 */
bool srv_thr_due(const srv_thr_t *t, uint32_t now_ms);

/**
 * @brief The write due now, in its order: a THROTTLE of 0 owed, a
 *        THROTTLE of the run, the SUB or its end.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock.
 * @param w      Receives the write, cleared first.
 * @return true when there is one; the caller hands it to the central and
 *         then calls srv_thr_sent().
 */
bool srv_thr_build(const srv_thr_t *t, uint32_t now_ms, rcnode_ctl_t *w);

/**
 * @brief The write srv_thr_build() gave went to the central.
 * @param t      The writer; NULL does nothing.
 * @param w      The write.
 * @param now_ms The clock.
 */
void srv_thr_sent(srv_thr_t *t, const rcnode_ctl_t *w, uint32_t now_ms);

/**
 * @brief This writer's write in flight ended.
 * @param t      The writer; NULL does nothing.
 * @param ok     The node acknowledged it.
 * @param status The central's status for a failure: 0xFFFF a timeout.
 * @param now_ms The clock.
 */
void srv_thr_written(srv_thr_t *t, bool ok, uint16_t status, uint32_t now_ms);

/**
 * @brief Whether a write in flight is this writer's.
 * @param t  The writer; NULL is false.
 * @param op The op in flight.
 * @return true for its THROTTLE or SUB.
 */
bool srv_thr_owns(const srv_thr_t *t, uint8_t op);

/**
 * @brief A RCNODE_T_SRV_PAGE packet of this link.
 * @param t      The writer; NULL does nothing.
 * @param p      The packet, decoded.
 * @param now_ms Its arrival.
 */
void srv_thr_page(srv_thr_t *t, const rcnode_page_t *p, uint32_t now_ms);

/**
 * @brief The BENCH registers of the last DATA packet.
 * @param t      The writer; NULL is false.
 * @param now_ms The clock.
 * @param regs   Receives LINK_BN_COUNT registers; NULL writes none.
 * @param age_ms Receives their age: since the packet plus its age_ms;
 *               NULL writes none.
 * @return true with a packet of the BENCH page, registers 0 to 12.
 */
bool srv_thr_bench(const srv_thr_t *t, uint32_t now_ms, uint16_t *regs,
                   uint32_t *age_ms);

#ifdef __cplusplus
}
#endif
