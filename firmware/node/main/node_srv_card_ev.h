/**
 * @file node_srv_card_ev.h
 * @brief The panel's operations into the ARM card and the run's grant: ARM,
 *        ACCEPT, GRANT, RUN and the card's own hold, with their log lines; and
 *        the pump's steps of the policy, the card and the grant.
 *        node_srv_link.c's pump calls it with the link's bond and APP MODE of
 *        that moment; the host suite does too (test_node_srv_pump, and
 *        node_core_far.c behind the panel's own model).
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
#include "node_srv_pw.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What the operations act on. */
typedef struct {
    nsg_t                 *grant; /**< the run's grant */
    nsa_t                 *ask;   /**< the ARM card */
    node_srv_pol_t        *pol;   /**< the policy */
    const node_srv_view_t *view;  /**< the IOmcu's pages */
    nsp_t                 *pw;    /**< the rail and the ports */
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
 * @brief A STOP: the latch, the card, the grant and its row.
 * @param c   What it acts on.
 * @param now The clock.
 * @return RCNODE_SEV_* for the next frame.
 */
uint8_t nce_stop(const nce_t *c, uint32_t now);

/**
 * @brief A SAFE: disarmed, the card closed.  @param c What it acts on.
 * @return RCNODE_SEV_* for the next frame.
 */
uint8_t nce_safe(const nce_t *c);

/**
 * @brief EV_PW_ON or _BLE: judged and handed to the switch.  A central's
 *        needs the card's acceptance and the panel's grant (nsg_on_ok()).
 * @param c   What it acts on.
 * @param ev  The operation.
 * @param now The clock.
 */
void nce_power_on(const nce_t *c, const srv_ev_t *ev, uint32_t now);

/**
 * @brief An OFF pressed on the node (nsg_off_here()): what waits to go on
 *        against it is dropped.
 * @param c    What it acts on.
 * @param what NODE_SRV_PW_RAIL and port bits.
 * @param at   When it was pressed, ms.
 */
void nce_off_here(const nce_t *c, uint16_t what, uint32_t at);

/**
 * @brief Each pump before the policy's step: the bond, APP MODE and an ACCEPT
 *        that waits.
 * @param c  What it acts on.
 * @param in The moment's inputs; gate is not read.
 * @return RCNODE_SEV_* for the next frame.
 */
uint8_t nce_link(const nce_t *c, const nce_in_t *in);

/**
 * @brief Each pump: the policy's step, the card, the grant, the outputs of a
 *        run that lost its grant, and the switch's part.
 * @param c   What it acts on.
 * @param now The clock.
 * @param out Receives what the policy asks.
 * @return RCNODE_SEV_* for the next frame.
 */
uint8_t nce_step(const nce_t *c, uint32_t now, node_srv_out_t *out);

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
