/**
 * @file
 * @brief The servo node's ports S1 to S9 as SERVO's target: when the
 *        target lists show them, when a pick takes one and when ARM is
 *        refused on one.
 *
 * The lists show NODE S1 to S9 while SERVO NODE is ON in SETUP > WIRELESS
 * (SET_SNODE_EN).  A pick takes one only with a current frame from the
 * node (SRV_STALE_MS, 500ms) whose IOmcu is board 4 (the rsn9 carrier,
 * OUTBIND_BOARD_RSN9); a board 3 node keeps SERVO NODE and WIRELESS and
 * its ports are not offered here.  Every pick is refused under SERVO's
 * TARGET lock (ARMED, ARM asked, a run, a programmer holding a port).
 *
 * A stored node target never falls back to a local output: with the node
 * absent, OFF or not on board 4 it stays NODE S<k>, the port line shows it
 * in the warning colour and ARM is refused with the reason.  LIVE, SWEEP
 * and RUDDER drive a node port (servo_node_drive.h, servo_node_link.h):
 * ARM is refused there until the port takes commands.  Every other SERVO
 * function screen drives local ports only and refuses ARM on a node
 * target.
 *
 * State: none of its own; it reads SET_SERVO_TARGET, SET_SNODE_EN and the
 * node's view (wireless_srv_view()).  The UI task's alone.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "order_target.h"
#include "prog_link.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Whether the target lists show NODE S1 to S9: SERVO NODE ON.
 * @return true when the target lists show NODE S1 to S9
 */
bool servo_node_target_listed(void);

/**
 * @brief Why node port S @p k is not offered for a pick, as a line for
 *        the alert band: `NODE S3: NO SERVO NODE LINKED`, or not on
 *        board 4.
 * @param k   1 to 9.
 * @param buf Receives the line; "" when offered.
 * @param n   Its size.
 * @return true when refused
 */
bool servo_node_target_refusal(unsigned k, char *buf, size_t n);

/**
 * @brief The node port SET_SERVO_TARGET holds.
 * @return 1 to 9; 0 for a local target
 */
unsigned servo_node_target(void);

/**
 * @brief A value of SET_SERVO_TARGET as an order names it.  Any task.
 * @param t     The value.
 * @param board The board of the node's IOmcu, 0 not known; counts for a node
 *              port only.
 * @return The target, its pin not known.
 */
order_target_t servo_order_at(int t, uint8_t board);

/**
 * @brief SERVO's target now, as an order names it: SET_SERVO_TARGET, lent
 *        values included.  Render loop: it reads the settings model.
 * @param board The board of the node's IOmcu, 0 not known; counts for a node
 *              port only.
 * @return The target, its pin not known.
 */
order_target_t servo_order_now(uint8_t board);

/**
 * @brief servo_order_at() for the bench, with the GPIO of a programming port
 *        as its page reads.  Control task.
 * @param t    The value of SET_SERVO_TARGET last published.
 * @param prog The programming ports' page (prog_link_pin()).
 * @return The target; its pin not known for the standard outputs, a servo
 *         node's port and a port whose page is not read.
 */
order_target_t servo_order_bench(int t, const prog_link_t *prog);

/**
 * @brief Picks node port S @p k as SERVO's target, with a save asked.
 * @param k      1 to 9.
 * @param locked SERVO's TARGET lock (prog_choice_locked()).
 * @return true when the setting holds it now; false when refused
 *         (servo_node_target_refusal(), @p locked, a programmer holding
 *         the setting) or @p k is out of range
 */
bool servo_node_target_pick(unsigned k, bool locked);

/**
 * @brief Why the stored node port cannot be driven: the pick's reasons, and
 *        on LIVE, SWEEP and RUDDER the port's own.  The PORT button and the
 *        port line take the warning colour from it, and from it alone: on
 *        the hub, TEST, KST and HITEC a port that is there warns of nothing.
 * @return The line, valid until the next call of this or of
 *         servo_node_target_arm_refusal(); NULL for a local target
 */
const char *servo_node_target_port_refusal(void);

/**
 * @brief Why ARM is refused on the stored target: the pick's reasons;
 *        on LIVE, SWEEP and RUDDER (servo_screen_fn()) the port's
 *        (servo_node_drive_refusal()); elsewhere
 *        `NODE S3: THIS SCREEN DRIVES LOCAL PORTS ONLY`.
 * @return The line, valid until the next call; NULL for a local target
 */
const char *servo_node_target_arm_refusal(void);

/**
 * @brief The one gate every SERVO ARM, start and ready card goes through:
 *        what refuses an ARM on the target now.  A run's released
 *        configuration whose values are not back yet (servo_run.h) comes
 *        first, then a node target's refusal
 *        (servo_node_target_arm_refusal()), then an output the
 *        receiver pass-through feeds (rxp_servo_refusal()): the receiver is
 *        the only writer of such an output, so no run may arm the surface
 *        role under it.  Last a programming port that cannot give the pulse
 *        (svs_port_refusal()).  post() of SERVO_CMD_ARM, svs_arm_locked() and the
 *        four *_hold_blocked() of the screens read it, and nothing else
 *        decides this.
 * @return The text naming why, in a static buffer; NULL when ARM may go on.
 */
const char *servo_arm_refusal(void);

#ifdef __cplusplus
}
#endif
