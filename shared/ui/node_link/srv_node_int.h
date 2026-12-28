/**
 * @file
 * @brief The servo node's controller on the panel: what its parts share
 *        (srv_node.c, srv_node_chan.c, srv_node_view.c).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "srv_node.h"

/**
 * @brief Whether a node whose INFO stands is linked.
 * @param c The controller.
 * @return true when a node whose INFO stands is linked.
 */
static inline bool srv_node_up(const srv_node_t *c)
{
    return rnode_on(&c->core) && c->linked && c->info_ok;
}

/**
 * @brief Whether the last frame is current: this link's, within
 *        SRV_STALE_MS, while the core runs the link and INFO stands.
 * @param c      The controller.
 * @param now_ms The clock, ms.
 * @return true when the last frame is current.
 */
static inline bool srv_node_fresh(const srv_node_t *c, uint32_t now_ms)
{
    return rnode_on(&c->core) && c->linked && c->info_ok && c->have_frame
           && (uint32_t)(now_ms - c->frame_ms) < SRV_STALE_MS;
}

/**
 * @brief The view's OFFs and ONs: one not taken yet, and an OFF taken late.
 * @param c   The controller.  @param out Receives them.
 */
static inline void srv_node_view_off(const srv_node_t *c, srv_view_t *out)
{
    out->off_open = c->off_seen != 0u || c->stop_due || c->safe_due
                    || c->wr_op == RCNODE_OP_SRV_STOP
                    || c->wr_op == RCNODE_OP_SRV_SAFE;
    out->on_open = c->rail_on_due || c->port_on_due != 0u
                   || (c->wr_op == RCNODE_OP_SRV_POWER && c->wr_src == 1u);
    out->off_late = srv_node_off_late(c);
}

/**
 * @brief Whether a bonded node whose INFO stands is linked: the panel's
 *        own writes may be owed.
 * @param c The controller.
 * @return true when a bonded node whose INFO stands is linked.
 */
static inline bool srv_node_bonded_up(const srv_node_t *c)
{
    return srv_node_up(c) && c->bonded;
}

/**
 * @brief An OFF in flight (SRV_POWER OFF, SOURCE OFF) failed.  One the node
 *        refused, an ATT (attribute protocol) error other than the three
 *        that name a passing shortage, goes no more: the next frame says
 *        whether its output is still on (srv_node_off_judge()).  Every other
 *        one is owed again, after SRV_OFF_RETRY_MS unless it timed out, and
 *        so is a late one the node refuses (srv_node_off_watch()).
 * @param c The controller, wr_op and wr_what those of the write.
 * @param now_ms The clock, ms.
 */
void srv_node_off_failed(srv_node_t *c, uint32_t now_ms);

/**
 * @brief Whether an OFF owed again waits for its next try.
 * @param c The controller.  @param now_ms The clock, ms.
 * @return true under SRV_OFF_RETRY_MS after it failed.
 */
bool srv_node_off_waits(srv_node_t *c, uint32_t now_ms);

/**
 * @brief The channels whose SOURCE OFF is late.
 * @param c The controller.  @return Bit k channel k.
 */
uint16_t srv_node_src_late(const srv_node_t *c);

/**
 * @brief The OFF to send next: the rail's, when the last was another's;
 *        else one never sent before one that failed, the ports and the
 *        sources (in one write) in turn.
 * @param c The controller.
 * @return Its off_seen bits; 0 for none owed.
 */
uint32_t srv_node_off_next(const srv_node_t *c);

/**
 * @brief How old the last KEEPALIVE is when the next goes before the OFF due.
 * @param c The controller.
 * @return SRV_KA_RAIL_MS before the rail's first OFF, SRV_KA_SLACK_MS before
 *         another; UINT32_MAX with no OFF owed.
 */
uint32_t srv_node_off_ka_ms(const srv_node_t *c);

/**
 * @brief That OFF went to the central: owed no more, unless it fails.
 * @param c    The controller.
 * @param bits What srv_node_off_next() gave.
 */
void srv_node_off_sent(srv_node_t *c, uint32_t bits);

/**
 * @brief The node took the write in flight.  An OFF is no more late; one
 *        asked for the same output meanwhile counts from now.  After an OFF,
 *        a STOP or a SAFE the 1000ms of every OFF not sent yet begin anew;
 *        STOP and SAFE count SRV_OFF_STOPS times while any OFF is open.
 *        A STOP or a SAFE gives the KEEPALIVE its turn between OFFs again.
 * @param c The controller, wr_op and wr_what those of the write.
 * @param now_ms The clock, ms.
 */
void srv_node_off_took(srv_node_t *c, uint32_t now_ms);

/**
 * @brief Every step, after the write's end is followed: an OFF the node has
 *        not taken SRV_OFF_LATE_MS after it was asked is one error, with
 *        SAFE owed; while one is late no other counts.
 * @param c The controller.  @param now_ms The clock, ms.
 */
void srv_node_off_watch(srv_node_t *c, uint32_t now_ms);

/** @brief A write the node refused for good, and has not taken.
 *  @param st Its status.  @return true when it is refused for good. */
bool srv_node_refused(uint16_t st);

/**
 * @brief An ON or a raise owed was dropped: a hold's GRANT for nothing else
 *        goes with it.
 * @param c The controller.
 */
void srv_node_held_follow(srv_node_t *c);

/**
 * @brief The write in flight ended.  A run's end that did not reach the node
 *        is owed again: without it the grant stands there up to 30000ms.
 * @param c The controller.  @param now_ms The clock, ms.
 * @return true when it was one.
 */
bool srv_node_run_ended(srv_node_t *c, uint32_t now_ms);

/**
 * @brief The first frame after a refused OFF: with the rail or the port still
 *        on, or the node ARMED after a SOURCE OFF, one error.
 * @param c The controller, its frame the new one.
 */
void srv_node_off_judge(srv_node_t *c);

/**
 * @brief A frame takes the last one's place, the OFFs pressed on the node
 *        between the two counted (srv_node_offs()).
 * @param c      The controller, its frame the last one.
 * @param f      The new one.
 * @param now_ms The arrival, ms.
 */
void srv_node_frame_in(srv_node_t *c, const rcnode_srv_t *f, uint32_t now_ms);

/**
 * @brief The CMD owed went to the central.
 * @param c The controller.  @param now_ms The clock, ms.
 */
void srv_node_cmd_sent(srv_node_t *c, uint32_t now_ms);

/**
 * @brief The bond went while the link stands: with commands asked and the
 *        node ARMED one error and SAFE, which needs no bond.
 * @param c The controller.
 */
void srv_node_cmd_unbonded(srv_node_t *c);

/**
 * @brief The node took the CMD sent last: the gap counts from its sending.
 * @param c The controller.
 */
void srv_node_cmd_took(srv_node_t *c);

/**
 * @brief The gap in the commands of an ARMED node: at SRV_CMD_GAP_MS, or
 *        SRV_CMD_REST_MS with every servo at its rest, one error, SAFE
 *        owed, no command until the node left ARMED.
 * @param c The controller.  @param now_ms The clock, ms.
 */
void srv_node_cmd_watch(srv_node_t *c, uint32_t now_ms);
