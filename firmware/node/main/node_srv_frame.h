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
 * | RCNODE_OP_SRV_ARM | node_srv_post_arm(value, the central's address): the ARM card on the node's screen, armed only by its 2s hold (node_srv_ask.h) |
 * | RCNODE_OP_SRV_SAFE | node_srv_post_safe() |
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
} node_srv_sink_t;

/**
 * @brief One decoded control write of the panel.
 * @param c    The write; NULL takes nothing.
 * @param addr The writing central's address, for the ARM card; NULL gives
 *             zeros.
 * @param sink Where it goes; NULL takes nothing.
 * @return true for the four servo operations, posted; false for every
 *         other one, which goes the node task's way (LANG).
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
