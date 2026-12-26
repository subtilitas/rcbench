/**
 * @file node_srv_frame.h
 * @brief The servo node's side of protocols/rcnode: the panel's control
 *        writes into the `srv` task's posts, and the view into the
 *        RCNODE_T_SRV frame on STREAM.  Pure C, under the host suite
 *        (test_node_srv_frame).
 *
 * The panel's operations (docs/Nodes-servo.md, "The panel's link"):
 *
 * | Operation | Post |
 * | --- | --- |
 * | RCNODE_OP_SRV_KA, flags 0 | node_srv_post_keepalive(false) |
 * | RCNODE_OP_SRV_KA, RCNODE_KA_STOP | node_srv_post_keepalive(true): a STOP, latched |
 * | RCNODE_OP_SRV_STOP | node_srv_post_stop() |
 * | RCNODE_OP_SRV_ARM | node_srv_post_arm(value, the central's address): the ARM card on the node's screen, armed only by its 2s hold (node_srv_ask.h); from a bonded link the sink's node_srv_post_arm_bonded(), which arms without the card while APP MODE is on (nsg_arm()) |
 * | RCNODE_OP_SRV_SAFE | node_srv_post_safe() |
 * | RCNODE_OP_SRV_PWREP | RCNODE_T_SRV_PW on this link from now on |
 * | RCNODE_OP_SRV_POWER | node_srv_post_power_ble(): an ON judged as the screen's ON, an OFF owed at once |
 * | RCNODE_OP_SRV_KAT | node_srv_post_keepalive() as SRV_KA, then node_srv_post_chan() with its clock |
 * | RCNODE_OP_SRV_WINREP, _SETMV, _SOURCE, _PEAKS, _CMD | node_srv_post_chan(): judged and done by `srv` (node_srv_win.h) |
 * | RCNODE_OP_SRV_ACCEPT | node_srv_post_accept(the central's address): the ACCEPT card, which arms nothing |
 * | RCNODE_OP_SRV_WHO | node_srv_post_who(name): the screen names the panel |
 * | RCNODE_OP_SRV_RUN, _GRANT | node_srv_post_run(the write, the central's address): a run's ARM under its grant, the RUN card, or a panel's grant (node_srv_grant.h) |
 * | RCNODE_OP_SRV_THR | node_srv_post_thr(): judged at the pump (node_srv_thr.h) |
 * | RCNODE_OP_SRV_SUB | node_srv_post_sub(): a slot of the page subscriptions (node_srv_sub.h) |
 * | RCNODE_OP_SRV_STALL | node_srv_post_stall(): the stall stop's rule (node_srv_stall.h) |
 * | RCNODE_OP_SRV_TUN (node_srv_frame_tunnel()) | its clock as SRV_KAT's, node_srv_post_keepalive() with its STOP flag, then node_srv_post_tun() |
 *
 * The GATT callback hands them over at once, beside the node task's
 * queue: a STOP never waits behind another operation.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "node_srv.h"
#include "rcnode.h"
#include "rcnode_tun.h"

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Where node_srv_frame_control() posts: node_srv_post_*() on the
 *         node, a recorder in the host suite. */
typedef struct {
    void (*keepalive)(bool stop); /**< node_srv_post_keepalive() */
    void (*stop)(void);           /**< node_srv_post_stop() */
    void (*arm)(uint16_t roles, const uint8_t addr[6]); /**< node_srv_post_arm() */
    void (*safe)(void);           /**< node_srv_post_safe() */
    void (*pwrep)(void);          /**< RCNODE_T_SRV_PW on this link from now on */
    void (*power)(bool on, uint16_t what); /**< node_srv_post_power_ble() */
    void (*chan)(const rcnode_ctl_t *c); /**< node_srv_post_chan(): the channel operations and KAT's clock */
    void (*accept)(const uint8_t addr[6]); /**< node_srv_post_accept(): the ACCEPT card */
    void (*tun)(const rcnode_tun_t *t);    /**< node_srv_post_tun(): a tunnel batch */
    void (*thr)(const rcnode_ctl_t *c);    /**< node_srv_post_thr(): a THROTTLE */
    void (*sub)(const rcnode_ctl_t *c);    /**< node_srv_post_sub(): a page subscription */
    void (*stall)(const rcnode_ctl_t *c);  /**< node_srv_post_stall(): the stall stop's rule */
    void (*who)(const char *name);         /**< node_srv_post_who(): the panel's name */
    void (*run)(const rcnode_ctl_t *c, const uint8_t addr[6]); /**< node_srv_post_run(): a run's ARM, its end or its grant */
} node_srv_sink_t;

/**
 * @brief Whether a control write carries the writing central's address to
 *        its post: SRV_ARM, SRV_ACCEPT, SRV_RUN and SRV_GRANT.
 * @param op RCNODE_OP_*.
 * @return true for those four.
 */
bool node_srv_frame_wants_addr(uint8_t op);

/**
 * @brief Whether a control write's post depends on the writing link's bond
 *        (node_srv_ble_control()): the same four.  A write whose bond is not
 *        asked goes as one without.
 * @param op RCNODE_OP_*.
 * @return true for those four.
 */
bool node_srv_frame_wants_bond(uint8_t op);

/**
 * @brief A tunnel batch (RCNODE_OP_SRV_TUN) from the GATT callback: its
 *        clock to chan as an SRV_KAT's, its KEEPALIVE with the STOP flag,
 *        then the batch to tun.  The KEEPALIVE goes first, so a STOP flag
 *        latches before the batch is taken and the batch ends DROPPED.
 * @param t    The batch, decoded.
 * @param sink The posts; chan and tun may be NULL.
 * @return false for a NULL argument or a sink without tun.
 */
bool node_srv_frame_tunnel(const rcnode_tun_t *t, const node_srv_sink_t *sink);

/** @brief The longest time between two KEEPALIVEs in the last full second
 *         (RCNODE_T_SRV_PW's ka_gap_ms). */
typedef struct {
    uint32_t last_ms;  /**< the last KEEPALIVE taken */
    uint32_t win_ms;   /**< the running second's start */
    uint32_t max_ms;   /**< the running second's longest gap */
    uint16_t shown;    /**< the last full second's, saturated at 65535 */
    bool     have;     /**< a KEEPALIVE taken since the last reset */
    bool     started;  /**< win_ms is set */
} node_srv_ka_gap_t;

/**
 * @brief A KEEPALIVE taken.
 * @param g  The tracker; NULL does nothing.
 * @param ms Its time, ms.
 */
void node_srv_ka_gap_take(node_srv_ka_gap_t *g, uint32_t ms);

/**
 * @brief The clock: each full second the running longest gap becomes the
 *        one shown and starts again at 0.
 * @param g   The tracker; NULL does nothing.
 * @param now The clock, ms.
 */
void node_srv_ka_gap_step(node_srv_ka_gap_t *g, uint32_t now);

/**
 * @brief The link ended: no gap reaches back over it, and the shown one
 *        is 0.
 * @param g The tracker; NULL does nothing.
 */
void node_srv_ka_gap_reset(node_srv_ka_gap_t *g);

/**
 * @brief The gate of a central's ON (SRV_POWER) on top of the screen's:
 *        only an ARM held on the node's card for this BLE link accepts a
 *        central (node_srv_pol_t's card).  The console's `srv ka on`
 *        accepts the link for the heartbeat and the screen, never for a
 *        central's ON, while it stands and after it ends.
 * @param why  node_srv_pol_power_on()'s answer.
 * @param card The BLE link took an ARM held on the card.
 * @return why, or NODE_SRV_PW_NO_PANEL in its place.
 */
node_srv_pw_why_t node_srv_ble_on_why(node_srv_pw_why_t why, bool card);

/**
 * @brief The bond flags of RCNODE_T_SRV for the link the frame goes on:
 *        RCNODE_SF_BONDED and RCNODE_SF_APP_MODE set or cleared, the
 *        other flags kept.
 * @param f        The frame; NULL does nothing.
 * @param bonded   The node counts the link as bonded (nbd_bonded()).
 * @param app_mode APP MODE is on.
 * @param run_free It takes RCNODE_OP_SRV_GRANT (nsw_can_go()): RCNODE_SF_RUN_FREE,
 *                 on a bonded link in APP MODE alone.
 */
void node_srv_frame_bond(rcnode_srv_t *f, bool bonded, bool app_mode,
                         bool run_free);

/**
 * @brief The view as RCNODE_T_SRV_PW carries it.
 * @param v      The view; NULL gives a packet of zeros, state
 *               RCNODE_SPS_NONE.
 * @param ka_gap The KEEPALIVE gap, ms (node_srv_ka_gap_t's shown).
 * @param out    Receives the packet but its header; NULL does nothing.
 */
void node_srv_frame_fill_pw(const node_srv_view_t *v, uint16_t ka_gap,
                            rcnode_srv_pw_t *out);

/**
 * @brief One decoded control write of the panel.
 * @param c    The write; NULL takes nothing.
 * @param addr The writing central's address, for the ARM card; NULL gives
 *             zeros.
 * @param sink Where it goes; NULL takes nothing.
 * @return true for the servo operations, posted (SRV_PWREP and SRV_POWER
 *         only to a sink that has power and pwrep, KAT and the channel
 *         operations only to one that has chan, SRV_THR, SRV_SUB and SRV_STALL
 *         only to one that has thr, sub and stall); false for every other one, which goes
 *         the node task's way (LANG).
 */
bool node_srv_frame_control(const rcnode_ctl_t *c, const uint8_t addr[6],
                            const node_srv_sink_t *sink);

/**
 * @brief The view as the frame carries it.
 * @param v      The view; NULL gives a frame of zeros.
 * @param events NODE_SRV_EV_* and RCNODE_SEV_ASK_END collected since the
 *               last frame.
 * @param out    Receives the frame but its header; NULL does nothing.
 */
void node_srv_frame_fill(const node_srv_view_t *v, uint8_t events,
                         rcnode_srv_t *out);

#ifdef __cplusplus
}
#endif
