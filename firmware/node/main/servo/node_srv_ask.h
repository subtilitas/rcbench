/**
 * @file
 * @brief The servo node's ARM request: an ARM over Bluetooth LE arms
 *        nothing by itself.  It opens the ARM card on the node's screen,
 *        and only a 2s hold on that card hands the ARM to the policy
 *        (node_srv_pol_arm()).  Pure C, under the host suite
 *        (test_node_srv_ask).
 *
 * Any central in range can write RCNODE_OP_SRV_ARM; the hold on the
 * node's own glass is what a person beside the outputs gives.  A bonded
 * central while APP MODE is on arms without the card (nsg_arm(),
 * node_srv_grant.h).
 *
 * | Event | Result |
 * | --- | --- |
 * | RCNODE_OP_SRV_ARM | the card opens with the roles and the central's address; a new ARM while it is open takes its roles and address and starts the 10s again |
 * | a 2s hold on the card | the card closes; node_srv_ask_confirm() hands the roles to node_srv_pol_arm() |
 * | a press that ends before 2s | the card closes: NSA_END_RELEASED |
 * | NSA_OPEN_MS (10s) without the hold | NSA_END_TIMEOUT |
 * | the link ends, or the panel's KEEPALIVE is older than NODE_SRV_KA_MS | NSA_END_LINK |
 * | STOP, or a KEEPALIVE with the STOP flag | NSA_END_STOP: the caller's nsa_close() for a STOP taken, nsa_step() for the flag |
 * | SAFE from the panel | NSA_END_SAFE |
 *
 * RCNODE_OP_SRV_ACCEPT opens the same card as an ACCEPT card: its 2s hold
 * accepts the link and ends a latch (node_srv_pol_accept_card()) and arms
 * nothing; every close above applies to it alike.
 *
 * Each card has its number (seq); a hold confirms only the card it
 * started on, so a hold across a closed and a reopened card arms nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv_policy.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief How long the card waits for its hold, ms. */
#define NSA_OPEN_MS 10000u

/** @brief How a card closed. */
typedef enum {
    NSA_END_NONE = 0,  /**< open, or none yet */
    NSA_END_HELD,      /**< the 2s hold: the ARM went to the policy */
    NSA_END_RELEASED,  /**< the press ended before 2s */
    NSA_END_TIMEOUT,   /**< NSA_OPEN_MS without the hold */
    NSA_END_LINK,      /**< the link or the KEEPALIVE ended */
    NSA_END_STOP,      /**< STOP */
    NSA_END_SAFE,      /**< SAFE from the panel */
    NSA_END_APP,       /**< a bonded central in APP MODE armed without the card (nsg_arm()) */
} nsa_end_t;

/** @brief The card. */
typedef struct {
    bool     open;     /**< the card shows */
    bool     accept;   /**< an ACCEPT card (RCNODE_OP_SRV_ACCEPT): its hold accepts the link and arms nothing */
    bool     run;      /**< a RUN card (RCNODE_OP_SRV_RUN): its hold arms and grants the run (node_srv_grant.h) */
    uint8_t  seq;      /**< counts the cards opened */
    uint16_t roles;    /**< the ARM value asked for */
    uint8_t  addr[6];  /**< the asking central's address, least significant byte first */
    uint32_t t_open;   /**< when it opened, or took its last ARM */
    uint8_t  last;     /**< nsa_end_t of the last close */
} nsa_t;

/**
 * @brief No card.
 * @param a The card.
 */
void nsa_init(nsa_t *a);

/**
 * @brief An ARM from a central: opens the card, or renews an open one.
 * @param a      The card.
 * @param roles  The ARM value.
 * @param addr   The central's address; NULL gives zeros.
 * @param now_ms The clock, ms.
 */
void nsa_request(nsa_t *a, uint16_t roles, const uint8_t addr[6],
                 uint32_t now_ms);

/**
 * @brief A run's ARM from a central (RCNODE_OP_SRV_RUN) without the
 *        run's grant: opens the RUN card, or renews an open RUN card of
 *        the same roles and central.  A card of another kind open before
 *        is replaced by a new card (a new seq).
 * @param a      The card.
 * @param roles  The ARM value.
 * @param addr   The central's address; NULL gives zeros.
 * @param now_ms The clock, ms.
 */
void nsa_request_run(nsa_t *a, uint16_t roles, const uint8_t addr[6],
                     uint32_t now_ms);

/**
 * @brief An ACCEPT from a central (RCNODE_OP_SRV_ACCEPT): opens the ACCEPT
 *        card, or renews an open ACCEPT card of the same central.  An ARM
 *        card open before is replaced by a new card (a new seq), and the
 *        reverse.
 * @param a      The card.
 * @param addr   The central's address; NULL gives zeros.
 * @param now_ms The clock, ms.
 */
void nsa_request_accept(nsa_t *a, const uint8_t addr[6], uint32_t now_ms);

/**
 * @brief Close an open card.  A closed card stays closed.
 * @param a   The card.
 * @param why NSA_END_RELEASED, NSA_END_STOP, NSA_END_SAFE, NSA_END_LINK or
 *            NSA_END_APP.
 * @return true when a card closed.
 */
bool nsa_close(nsa_t *a, nsa_end_t why);

/**
 * @brief The clock and the link: the 10s, a link that ended, the STOP flag
 *        on the last KEEPALIVE.  A STOP latched before the card opened
 *        does not close it: ending that latch is what its ARM is for.
 * @param a      The card.
 * @param p      The policy, after its step.
 * @param now_ms The clock, ms.
 * @return The close this step made, NSA_END_NONE when none.
 */
nsa_end_t nsa_step(nsa_t *a, const node_srv_pol_t *p, uint32_t now_ms);

/**
 * @brief The 2s hold on card seq: closes it and hands its roles to
 *        node_srv_pol_arm(), or for an ACCEPT card calls
 *        node_srv_pol_accept_card().
 * @param a      The card.
 * @param p      The policy.
 * @param seq    The card the hold started on.
 * @param now_ms The clock, ms.
 * @return node_srv_pol_arm()'s answer; NODE_SRV_ARM_NO_PANEL when no card
 *         or another card is open.
 */
node_srv_arm_why_t node_srv_ask_confirm(nsa_t *a, node_srv_pol_t *p,
                                        uint8_t seq, uint32_t now_ms);

/**
 * @brief The seconds the card has left, rounded up, for its countdown.
 * @param a      The card.
 * @param now_ms The clock, ms.
 * @return 0 without a card, else 1 to 10.
 */
unsigned nsa_left_s(const nsa_t *a, uint32_t now_ms);

#ifdef __cplusplus
}
#endif
