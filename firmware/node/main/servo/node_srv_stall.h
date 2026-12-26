/**
 * @file node_srv_stall.h
 * @brief The servo node's stall stop (RCNODE_OP_SRV_STALL, rcnode_sub.h):
 *        a central names channels, a current threshold and a count of
 *        windows; the node judges each sense window as the poll reads it
 *        (every 50ms) and stops when a channel stalls.  Pure C, under the
 *        host suite (test_node_srv_stall); node_srv_stallq.c is its glue
 *        on `srv`.
 *
 * | Event | Result |
 * | --- | --- |
 * | an SRV_STALL with a mask on a link that took a hold on the node's card (ARM or ACCEPT) | the rule stands, every row at 0 |
 * | the same on a link without such a hold | refused, RCNODE_SOY_NO_PANEL; no rule |
 * | an SRV_STALL with mask 0 | the rule ends |
 * | a new window on a channel's own page (S1 to S6 SENSE_WIN_A, S7 to S9 SENSE_WIN_B, each page's own WINDOW number): a channel of the mask with current samples and a mean at the threshold or above | its row counts 1 more |
 * | a new window on its page: under the threshold, or without current samples | its row starts again at 0 |
 * | a row reaches the windows asked | a stall: the rule ends, the caller stops (nstall_stop()): STOP latched and an open ARM or ACCEPT card closed |
 * | windows the poll did not read between two it did, and a page read again with the same number | neither count nor break a row |
 * | a new IDENTITY, the IOmcu without a window yet | every row at 0 |
 * | the link's end | the rule ends |
 *
 * The channels are judged in order S1 to S9: of two that reach their
 * count in one window, S1's side is named.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv.h"
#include "rcnode.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rule. */
typedef struct {
    bool     on;        /**< a rule stands */
    uint16_t mask;      /**< its channels, bit k S<k+1> */
    uint16_t ma;        /**< its threshold, mA */
    uint8_t  wins;      /**< its windows in a row */
    uint8_t  row[RCNODE_SRV_CH]; /**< each channel's windows in a row at or above */
    bool     seen[2];   /**< a window number taken under this rule: SENSE_WIN_A, _B */
    uint16_t win[2];    /**< the last one of each page */
    uint16_t id_gen;    /**< the view's id_gen it was taken under */
    uint32_t stops;     /**< stall stops, modulo 2^32 */
} nstall_t;

/**
 * @brief No rule, every count 0.
 * @param s The rule.
 */
void nstall_init(nstall_t *s);

/**
 * @brief The link ended: the rule ends.
 * @param s The rule.
 */
void nstall_end(nstall_t *s);

/**
 * @brief An SRV_STALL from the central.
 * @param s        The rule.
 * @param c        The write, RCNODE_OP_SRV_STALL, decoded (in range).
 * @param accepted The link took a hold on the node's card.
 * @return RCNODE_SOY_OK when taken (a rule set or ended);
 *         RCNODE_SOY_NO_PANEL when refused.
 */
uint8_t nstall_set(nstall_t *s, const rcnode_ctl_t *c, bool accepted);

/**
 * @brief Judge the view's sense windows when their number moved.
 * @param s The rule.
 * @param v The view.
 * @return The channel that stalled, 0 (S1) to 8 (S9); -1 for none.
 */
int nstall_take(nstall_t *s, const node_srv_view_t *v);

/**
 * @brief The stall stop: node_srv_pol_stall() and the ARM or ACCEPT card
 *        closed as for any STOP, so a hold begun before it confirms
 *        nothing after it.
 * @param p   The policy.
 * @param ask The card.
 * @return true when a card was open and closed.
 */
bool nstall_stop(node_srv_pol_t *p, nsa_t *ask);

#ifdef __cplusplus
}
#endif
