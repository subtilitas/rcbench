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
 * | RUN begin without a grant from a bonded central in APP MODE that this link's card has accepted (nsg_free()) | no card: the ARM goes to the policy and, when it takes it, grants the run |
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
 * An ARM outside a run (RCNODE_OP_SRV_ARM, nsg_arm()) takes no card from
 * a bonded central while APP MODE is on:
 *
 * | The writing link | APP MODE | Result |
 * | --- | --- | --- |
 * | a bond (nbd_bonded(): encrypted, authenticated, keys stored, 16-byte key) at the write and at the pump | on | the ARM goes to the policy at once (node_srv_pol_arm()), with all of its checks; an open card closes (NSA_END_APP) |
 * | a bond | off | the ARM card opens |
 * | no bond: unencrypted, unauthenticated, keys not stored or a shorter key | on or off | the ARM card opens |
 *
 * Such an ARM ends a STOP or PANEL LOST latch as the card's hold does.
 * The policy refuses it while the last KEEPALIVE carries the STOP flag,
 * without a KEEPALIVE in the last NODE_SRV_KA_MS (300ms), without the
 * IOmcu or while the all-off writes are owed; a KEEPALIVE never ends a
 * latch.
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
 *        The policy's arm_why is cleared (node_srv_pol_arm_asked()), and
 *        set to the refusal when the policy refuses.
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
 * @brief Whether a RUN begin takes no card now: the grant stands, or a bonded
 *        central in APP MODE whose ACCEPT or ARM card was held on this link
 *        asks for a new one.  Never over a STOP, the STOP flag, PANEL LOST or
 *        a lost IOmcu, and never after a grant that one of them, or a refused
 *        ARM, ended: the next RUN then opens the card, and its hold makes
 *        this true again.
 * @param g        The grant.
 * @param p        The policy.
 * @param bonded   The link counts as bonded (nbd_bonded()).
 * @param app_mode APP MODE is on.
 * @return true when it does.
 */
bool nsg_free(const nsg_t *g, const node_srv_pol_t *p, bool bonded,
              bool app_mode);

/**
 * @brief nsg_run() for a link that may be bonded: without a grant and with
 *        nsg_free() the ARM goes to the policy at once and grants the run.
 * @param g        The grant.
 * @param a        The card.
 * @param p        The policy.
 * @param roles    The ARM value, not 0.
 * @param addr     The central's address; NULL gives zeros.
 * @param bonded   The link was bonded at the write and is now.
 * @param app_mode APP MODE is on.
 * @param now_ms   The clock.
 * @param carded   Set true when the card opened; may be NULL.
 * @return node_srv_pol_arm()'s answer without the card; NODE_SRV_ARM_OK when
 *         the card opened.
 */
node_srv_arm_why_t nsg_run_bond(nsg_t *g, nsa_t *a, node_srv_pol_t *p,
                                uint16_t roles, const uint8_t addr[6],
                                bool bonded, bool app_mode, uint32_t now_ms,
                                bool *carded);

/** @brief How an ARM outside a run went (nsg_arm()). */
typedef enum {
    NSG_ARM_CARD = 0, /**< the ARM card opened: no bond, or APP MODE off */
    NSG_ARM_TAKEN,    /**< a bond in APP MODE: the policy took the ARM */
    NSG_ARM_REFUSED,  /**< a bond in APP MODE: the policy refused it */
} nsg_arm_t;

/**
 * @brief An ARM outside a run (RCNODE_OP_SRV_ARM): the grant ends; a
 *        bonded central in APP MODE arms without the card, every other
 *        opens the ARM card.  The policy's arm_why is cleared
 *        (node_srv_pol_arm_asked()), and set to the refusal when the
 *        policy refuses.
 * @param g        The grant.
 * @param a        The card.
 * @param p        The policy.
 * @param roles    The ARM value.
 * @param addr     The central's address; NULL gives zeros.
 * @param bonded   The writing link is a bond (nbd_bonded()), as the node
 *                 judged it from its own link state, never from a field
 *                 the central sends.
 * @param app_mode APP MODE is on.
 * @param now_ms   The clock.
 * @param why      Receives node_srv_pol_arm()'s answer; NODE_SRV_ARM_OK
 *                 when the card opened.  May be NULL.
 * @return How it went.
 */
nsg_arm_t nsg_arm(nsg_t *g, nsa_t *a, node_srv_pol_t *p, uint16_t roles,
                  const uint8_t addr[6], bool bonded, bool app_mode,
                  uint32_t now_ms, node_srv_arm_why_t *why);

/**
 * @brief The 2s hold on card seq (node_srv_ask_confirm()); a RUN card
 *        whose ARM the policy takes grants the run.  A refusal is set as
 *        the policy's arm_why (node_srv_pol_arm_failed()).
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
