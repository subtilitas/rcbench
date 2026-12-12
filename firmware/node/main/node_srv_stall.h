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
 * | a new sense window: a channel of the mask with current samples and a mean at the threshold or above | its row counts 1 more |
 * | a new sense window: under the threshold, or without current samples | its row starts again at 0 |
 * | a row reaches the windows asked | a stall: the rule ends, the caller stops (node_srv_pol_stall()) |
 * | windows the poll did not read between two it did | neither count nor break a row |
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
    bool     seen;      /**< a window number taken under this rule */
    uint16_t win;       /**< the last one */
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

#ifdef __cplusplus
}
#endif
