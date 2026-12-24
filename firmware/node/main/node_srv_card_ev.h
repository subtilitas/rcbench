/**
 * @file node_srv_card_ev.h
 * @brief The panel's operations into the ARM card and the run's grant: ARM,
 *        ACCEPT, GRANT, RUN and the card's own hold, with their log lines.
 *        node_srv_link.c's pump calls it with the link's bond and APP MODE of
 *        that moment; the host suite does too (test_node_srv_pump).
 *
 * A bond counts only when the writing link had it at the write (srv_ev_t's
 * bonded) and has it now.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv.h"
#include "node_srv_ask.h"
#include "node_srv_evq.h"
#include "node_srv_grant.h"
#include "node_srv_policy.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the operations act on. */
typedef struct {
    nsg_t                 *grant; /**< the run's grant */
    nsa_t                 *ask;   /**< the ARM card */
    node_srv_pol_t        *pol;   /**< the policy */
    const node_srv_view_t *view;  /**< the IOmcu's pages */
} nce_t;

/** @brief The moment's inputs. */
typedef struct {
    uint32_t          now;      /**< the clock */
    bool              bonded;   /**< the link is a bond now */
    bool              app_mode; /**< APP MODE is on */
    node_srv_pw_why_t gate;     /**< a central's ON rule now */
} nce_in_t;

/**
 * @brief One operation: EV_ARM, _ACCEPT, _GRANT, _RUN, _RUN_GO, _RUN_END,
 *        _ASK_HOLD or _ASK_RELEASE; any other does nothing.
 * @param c  What it acts on.
 * @param ev The operation.
 * @param in The moment's inputs.
 * @return RCNODE_SEV_* for the next frame.
 */
uint8_t nce_event(const nce_t *c, const srv_ev_t *ev, const nce_in_t *in);

/**
 * @brief Log an ARM card that closed without its hold.
 * @param a      The card.
 * @param closed It closed.
 * @param why    The reason, for the log.
 * @return RCNODE_SEV_ASK_END when it closed, else 0.
 */
uint8_t nce_ask_closed(const nsa_t *a, bool closed, const char *why);

/**
 * @brief Log a run grant that ended.
 * @param g     The grant.
 * @param ended It ended.
 * @param why   The reason, for the log.
 */
void nce_grant_ended(const nsg_t *g, bool ended, const char *why);

/**
 * @brief Log how an ACCEPT went.
 * @param a The card.  @param p The policy.  @param r How it went.
 * @return RCNODE_SEV_* for the next frame.
 */
uint8_t nce_accept_went(const nsa_t *a, const node_srv_pol_t *p, nsg_acc_t r);

#ifdef __cplusplus
}
#endif
