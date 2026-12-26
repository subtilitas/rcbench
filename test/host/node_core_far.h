/**
 * @file node_core_far.h
 * @brief The servo node's own modules behind the panel's controller of
 *        node_ble_far.h, in place of its scripted node: the queue
 *        (node_srv_evq.c), the pump's order (node_srv_pump.c), the policy, the
 *        card, the panel's grant and the switch (node_srv_card_ev.c), and the
 *        judgement of a set point.  On the panel's side the bench's one state
 *        and the ACCEPT ask, in panel_pair.c's order.
 *
 * What the node lets through goes to ble_on_write()'s suite, as its IOmcu
 * would do it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief What the node let the panel do. */
typedef struct {
    unsigned ons;     /**< the rail or a port switched on */
    uint16_t on;      /**< what they named: RCNODE_SPT_RAIL, port bits */
    unsigned raises;  /**< a higher set point taken */
    unsigned arms;    /**< switches to ARMED begun */
    unsigned accepts; /**< the link accepted anew */
    unsigned cards;   /**< cards opened */
} core_did_t;

/** @brief The node on, paired, APP MODE on, its set point @p mv; the panel's
 *         link as node_ble_far.h has it.  @param mv The set point, mV. */
void core_up(uint16_t mv);

/** @brief The scripted node again. */
void core_down(void);

/** @brief STOP pressed on the node's screen.
 *  @param in_ms This many ms from now. */
void core_stop(uint32_t in_ms);

/** @brief RAIL OFF, PORT OFF or ALL OFF pressed on the node's screen, taken at
 *         its next turn; core_did() counts anew from there.
 *  @param what RCNODE_SPT_RAIL and port bits. */
void core_off(uint16_t what);

/** @brief core_off() later.  @param what RCNODE_SPT_RAIL and port bits.
 *  @param in_ms This many ms from now. */
void core_off_in(uint16_t what, uint32_t in_ms);

/** @brief The radio's way, each direction.
 *  @param ms 0 to 100; a frame is read at the next 100ms after it. */
void core_link(uint32_t ms);

/** @brief The next ON is lost and sent again.  @param ms Later by this. */
void core_late(uint32_t ms);

/** @brief Whether a grant stands at the node. */
bool core_granted(void);

/** @brief Whether the panel's STOP stands for an error, the node's STOP
 *         among them. */
bool core_latched(void);

/** @brief Its reset, a person's 2s hold. */
void core_release(void);

/** @brief APP MODE of the node.  @param on It is on. */
void core_app_mode(bool on);

/** @brief The stall rule the panel asked for last.  @param ms Receives how
 *         long.  @return The threshold, mA. */
uint16_t core_stall_rule(uint32_t *ms);

/** @brief The link is no bond any more, until core_up(). */
void core_unbond(void);

/** @brief The node's IOmcu answers nothing any more, until core_up(). */
void core_iomcu_mum(void);

/** @brief Whether the panel's GRANT writes get lost on the way.
 *  @param on They do. */
void core_mute(bool on);

/** @brief Whether the panel's end of a run gets lost on the way
 *         (RCNODE_OP_SRV_RUN with RCNODE_RUN_END).  @param on It does. */
void core_lose_end(bool on);

/** @brief Whether the panel does not get the count of the OFFs pressed on the
 *         node, as one that reads none.  @param on It does not. */
void core_deaf(bool on);

/** @brief The node's THROTTLE rule now (nsg_thr_ok()). */
bool core_thr_ok(void);

/** @brief The port of the node's RUN page.  @param next Receives whether it
 *         stands between two ports.  @return 1 to 9, 0 without the page. */
uint8_t core_page(bool *next);

/** @brief From the next STOP the node takes, whosever, core_did() counts
 *         anew. */
void core_count_from_stop(void);

/** @brief What it did since core_up(), or that STOP. */
const core_did_t *core_did(void);
