/**
 * @file node_srv_grant.h
 * @brief The servo node's run grant: one 2s hold on the RUN card arms the
 *        node for one run of the panel, and the run's later ARMs (after
 *        each servo programmer session's SAFE) are taken without a card.
 *        Pure C, under the host suite (test_node_srv_grant).
 *
 * A LIMIT RUN or RUDDER AUTO on a node port goes SAFE for each programmer
 * session and ARMED again after it.  The panel asks each of these ARMs
 * with RCNODE_OP_SRV_RUN (begin) instead of RCNODE_OP_SRV_ARM:
 *
 * | Event | Result |
 * | --- | --- |
 * | RUN begin without a grant | the RUN card opens (nsa_request_run()); its 2s hold arms as the ARM card's does and, when the policy takes the ARM, grants the run to that central and those roles |
 * | RUN begin with the grant, same central and roles | the ARM goes to the policy at once, no card; a refusal ends the grant |
 * | RUN begin from another central or with other roles | the grant ends; the RUN card opens |
 * | RUN end | the grant ends |
 * | SAFE from the panel | ARM 0 as always; the grant stands |
 * | an ARM or an ACCEPT (not RUN) | the grant ends; the card opens as always |
 * | STOP, a KEEPALIVE with the STOP flag, a stall stop | the grant ends |
 * | PANEL LOST, the link's end, the card's acceptance lost | the grant ends |
 * | the IOmcu lost | the grant ends |
 * | SAFE for NSG_SAFE_MS (30000ms) | the grant ends; the next RUN begin opens the card |
 *
 * A grant never ends a latch: every latch ends it first, and the ARM after
 * a latch needs the card again.  The grant arms nothing by itself; every
 * ARM it takes is the policy's ARM with all of its checks.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_ask.h"
#include "node_srv_policy.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief SAFE this long ends the grant, ms. */
#define NSG_SAFE_MS 30000u

/** @brief How a grant ended. */
typedef enum {
    NSG_END_NONE = 0, /**< standing, or none yet */
    NSG_END_RUN,      /**< RUN end from the panel */
    NSG_END_OTHER,    /**< an ARM, ACCEPT or RUN of other roles or another central */
    NSG_END_STOP,     /**< STOP, the STOP flag or a stall stop */
    NSG_END_LINK,     /**< PANEL LOST, the link's end or its acceptance lost */
    NSG_END_IOMCU,    /**< the IOmcu lost */
    NSG_END_REFUSED,  /**< the policy refused a granted ARM */
    NSG_END_SAFE,     /**< SAFE for NSG_SAFE_MS */
} nsg_end_t;

/** @brief The grant. */
typedef struct {
    bool     on;       /**< granted */
    uint16_t roles;    /**< the ARM value it covers */
    uint8_t  addr[6];  /**< the central it covers */
    bool     safe;     /**< the policy SAFE since safe_ms */
    uint32_t safe_ms;  /**< when it went SAFE */
    uint32_t arms;     /**< ARMs taken under it without a card */
    uint8_t  last;     /**< nsg_end_t of the last end */
} nsg_t;

/**
 * @brief No grant.
 * @param g The grant.
 */
void nsg_init(nsg_t *g);

/**
 * @brief End a standing grant.
 * @param g   The grant.
 * @param why The end, not NSG_END_NONE.
 * @return true when a grant ended.
 */
bool nsg_end(nsg_t *g, nsg_end_t why);

/**
 * @brief The policy after its step: every latch, the STOP flag, the link,
 *        the card's acceptance, the IOmcu and NSG_SAFE_MS of SAFE.
 * @param g      The grant.
 * @param p      The policy.
 * @param now_ms The clock.
 * @return The end this step made, NSG_END_NONE when none.
 */
nsg_end_t nsg_step(nsg_t *g, const node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief A RUN begin: with the grant of this central and roles the ARM
 *        goes to the policy; else the grant ends and the RUN card opens.
 * @param g      The grant.
 * @param a      The card.
 * @param p      The policy.
 * @param roles  The ARM value, not 0.
 * @param addr   The central's address; NULL gives zeros.
 * @param now_ms The clock.
 * @param carded Set true when the card opened, false when the grant took
 *               it; may be NULL.
 * @return node_srv_pol_arm()'s answer for a granted ARM; NODE_SRV_ARM_OK
 *         when the card opened.
 */
node_srv_arm_why_t nsg_run(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                           uint16_t roles, const uint8_t addr[6],
                           uint32_t now_ms, bool *carded);

/**
 * @brief The 2s hold on card seq (node_srv_ask_confirm()); a RUN card
 *        whose ARM the policy takes grants the run.
 * @param g      The grant.
 * @param a      The card.
 * @param p      The policy.
 * @param seq    The card the hold started on.
 * @param now_ms The clock.
 * @return node_srv_ask_confirm()'s answer.
 */
node_srv_arm_why_t nsg_hold(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                            uint8_t seq, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
