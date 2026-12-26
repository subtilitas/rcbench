/**
 * @file node_srv_subq.h
 * @brief The glue of a central's THROTTLE (node_srv_thr.h) and page
 *        subscriptions (node_srv_sub.h) on the `srv` task: the GATT
 *        callback's mailboxes, the judgement at the pump, one read a turn
 *        and the pushes on STREAM as RCNODE_T_SRV_PAGE.  Internal to the
 *        servo role.
 *
 * A THROTTLE waits in a mailbox of one, the newest replacing an older one
 * not yet taken, and is judged at the next pump with the time it arrived;
 * a SUB waits in its slot's mailbox.  The link's end empties both, ends
 * every slot and forgets the last seq.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_policy.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------- node_srv_link.c lends */

/**
 * @brief One read of the IOmcu for a subscription, given way as a poll
 *        read is.
 * @param page The page.  @param off The first register.
 * @param n The count, 1 to 32.  @param regs Receives the registers.
 * @param nack Receives the NACK's code with RCNODE_SOR_NACK.
 * @return RCNODE_SOR_TAKEN, _NACK or _NO_ANSWER (unanswered, given way,
 *         or fewer registers than asked).
 */
uint8_t node_srv_link_read(uint8_t page, uint8_t off, uint8_t n,
                           uint16_t *regs, uint8_t *nack);

/* ------------------------------------------------- node_srv_chan.c lends */

/**
 * @brief Name an operation's end in RCNODE_T_SRV_WIN's op fields (nsw_end()).
 * @param op RCNODE_OP_SRV_*.  @param res RCNODE_SOR_*.
 * @param why RCNODE_SOY_* or a NACK code.
 */
void node_srv_chan_end(uint8_t op, uint8_t res, uint8_t why);

/* ----------------------------------------------------- node_srv_subq.c */

/**
 * @brief From the GATT callback: a THROTTLE into its mailbox.
 * @param c The write, RCNODE_OP_SRV_THR, decoded.
 */
void node_srv_post_thr(const rcnode_ctl_t *c);

/**
 * @brief From the GATT callback: a SUB into its slot's mailbox.
 * @param c The write, RCNODE_OP_SRV_SUB, decoded.
 */
void node_srv_post_sub(const rcnode_ctl_t *c);

/**
 * @brief From the pump: a THROTTLE judged and handed to the policy, the
 *        SUBs taken, both ended with the link.
 * @param p        The policy (`srv`'s own).
 * @param ble_up   The link stands.
 * @param accepted The link took a hold on the node's card (p->card).
 * @param granted  nsg_thr_ok(): a THROTTLE may be taken.
 * @param now      The clock, ms.
 */
void node_srv_subq_pump(node_srv_pol_t *p, bool ble_up, bool accepted,
                        bool granted, uint32_t now);

/**
 * @brief The task's turn: the read of the slot most overdue, pushed; after
 *        a read, the turn goes to a due regular row first (nsub_give_way()).
 * @param poll_due A row of the regular poll is due.
 * @return true when a read ran.
 */
bool node_srv_subq_work(bool poll_due);

#ifdef __cplusplus
}
#endif
