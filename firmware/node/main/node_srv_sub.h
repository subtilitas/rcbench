/**
 * @file node_srv_sub.h
 * @brief The servo node's page subscriptions (RCNODE_OP_SRV_SUB,
 *        rcnode_sub.h): up to 4 slots, each a page range of the IOmcu the
 *        node reads at its period and pushes as RCNODE_T_SRV_PAGE.  Pure
 *        C, under the host suite (test_node_srv_sub); node_srv_subq.c is
 *        its glue on `srv`.
 *
 * | Event | Result |
 * | --- | --- |
 * | a SUB on a link without a hold on the node's card (ARM or ACCEPT) | REFUSED, why RCNODE_SOY_NO_PANEL; the slot does not run |
 * | a SUB with period 1 to 20 | the slot runs: its first read at once, then one read a period |
 * | a SUB with period 0 | the slot ends: ENDED |
 * | a read answered with DATA | DATA pushed, age_ms from the answer |
 * | a read the IOmcu refuses (NACK, BAD_PAGE included) | NACK pushed with its code; the slot ends |
 * | a read unanswered or given way | the last registers pushed again with their age; nothing before the first answer |
 * | the link's end | every slot ends; nothing is pushed |
 *
 * nsub_work() reads one slot per call, the one most overdue, so the
 * task's other work goes between two reads.  After a read the next turn
 * goes to the regular poll when one of its rows is due (nsub_give_way()):
 * a slot whose read times out (1000ms, over its period) is due again at
 * once and would otherwise hold POWER, the telemetry and the binding rows
 * back for as long as it times out.  Every time is a 32-bit ms
 * clock; every comparison holds across its wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "rcnode.h"
#include "rcnode_sub.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The node's side: one read and the clock. */
typedef struct {
    /** @brief One read of n registers from off: RCNODE_SOR_TAKEN with
     *         regs filled, RCNODE_SOR_NACK with *nack, or
     *         RCNODE_SOR_NO_ANSWER (unanswered or given way). */
    uint8_t  (*read)(void *ctx, uint8_t page, uint8_t off, uint8_t n,
                     uint16_t *regs, uint8_t *nack);
    uint32_t (*now_ms)(void *ctx); /**< the ms clock */
    void      *ctx;                /**< passed to each */
} nsub_ops_t;

/** @brief One slot. */
typedef struct {
    bool     on;      /**< the slot runs */
    uint8_t  gen;     /**< counts the SUBs taken for the slot: a read whose SUB was
                           replaced while it waited pushes nothing */
    uint8_t  page;    /**< its page */
    uint8_t  off;     /**< its first register */
    uint8_t  count;   /**< its registers, 1 to 32 */
    uint8_t  period;  /**< steps of RCNODE_SUB_STEP_MS, 1 to 20 */
    bool     first;   /**< no read since the SUB: due at once */
    uint32_t last_ms; /**< the last read's start */
    bool     have;    /**< a read answered with DATA since the SUB */
    uint32_t read_ms; /**< that answer's time */
    uint16_t regs[RCNODE_SUB_COUNT_MAX]; /**< its registers */
} nsub_slot_t;

/** @brief The subscriptions. */
typedef struct {
    nsub_slot_t s[RCNODE_SUB_SLOTS]; /**< the slots */
    uint32_t    reads;   /**< reads answered with DATA, modulo 2^32 */
    uint32_t    missed;  /**< reads unanswered or given way */
    uint32_t    nacks;   /**< reads refused */
    bool        yield;   /**< a read ran since the regular poll's last turn */
} nsub_t;

/** @brief What nsub_work() did. */
typedef enum {
    NSUB_IDLE = 0, /**< no slot due */
    NSUB_READ,     /**< a read ran; nothing to push (no DATA yet) */
    NSUB_PUSH,     /**< a read ran; *out to push */
} nsub_step_t;

/**
 * @brief No slot runs, every count 0.
 * @param s The subscriptions.
 */
void nsub_init(nsub_t *s);

/**
 * @brief The link ended: every slot ends, nothing to push.
 * @param s The subscriptions.
 */
void nsub_end_all(nsub_t *s);

/**
 * @brief A SUB from the central.
 * @param s        The subscriptions.
 * @param c        The write, RCNODE_OP_SRV_SUB, decoded (in range).
 * @param accepted The link took a hold on the node's card.
 * @param now      The clock, ms.
 * @param out      Receives the packet to push: ENDED or REFUSED.
 * @return true with a packet in *out; false when the slot runs.
 */
bool nsub_take(nsub_t *s, const rcnode_ctl_t *c, bool accepted, uint32_t now,
               rcnode_page_t *out);

/**
 * @brief The slot to read now: the most overdue of those due.
 * @param s   The subscriptions.
 * @param now The clock, ms.
 * @return 0 to 3; -1 when none is due.
 */
int nsub_next(const nsub_t *s, uint32_t now);

/**
 * @brief Whether this turn goes to the regular poll instead: after a read,
 *        once, when a regular row is due.
 * @param s        The subscriptions.
 * @param poll_due A row of the regular poll is due (node_srv_poll_next()).
 * @return true to skip nsub_work() this turn.
 */
bool nsub_give_way(nsub_t *s, bool poll_due);

/**
 * @brief Read the slot most overdue and say what to push.
 * @param s   The subscriptions.
 * @param ops The node's side.
 * @param out Receives the packet with NSUB_PUSH; its header is the
 *            caller's.
 * @return NSUB_IDLE, NSUB_READ or NSUB_PUSH.
 */
nsub_step_t nsub_work(nsub_t *s, const nsub_ops_t *ops, rcnode_page_t *out);

#ifdef __cplusplus
}
#endif
