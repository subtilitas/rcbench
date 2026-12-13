/**
 * @file panel_rio_prog.h
 * @brief The servo programmers on the servo node's ports, on the panel:
 *        the node half (shared/ui/rio_prog.h) as a service of the `rio`
 *        task (panel_rio.h), its commands from the control task and its
 *        publication back.
 *
 * The KST and HITEC models run in the render loop and hand their commands
 * to the control task.  While SERVO's target is a node port, or
 * a session holds one (panel_rio_prog_routes()), the control task hands
 * them on here instead of to its own link modules, and feeds the models
 * from the publication (panel_rio_prog_pub()).  The local programmers on
 * the control task are not touched.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "hitec_prog.h"
#include "kst_prog.h"
#include "rio_prog.h"

/** @brief Set up the queue and add the service; before panel_rio_start(). */
void panel_rio_prog_start(void);

/**
 * @brief Frame task, every frame: SERVO's target and the node as its
 *        frame reads.
 * @param k          The target's node port 1 to 9; 0 a local target.
 * @param board      The node IOmcu's board; 0 none.
 * @param node_armed The node's frame reads other than SAFE.
 * @param port_on    The target's node port reads on in that frame.
 */
void panel_rio_prog_node(uint8_t k, uint8_t board, bool node_armed,
                         bool port_on);

/**
 * @brief Control task, every pass: the panel's bench.
 * @param stops   Its stops, counted.
 * @param stopped A STOP latched or touch dead.
 * @param armed   Its own outputs ARMED.
 */
void panel_rio_prog_bench(uint32_t stops, bool stopped, bool armed);

/**
 * @brief Any task: whether the programmers' commands go to the node: a
 *        node target, or a session holding a node port.
 * @return true then.
 */
bool panel_rio_prog_routes(void);

/**
 * @brief Control task, every pass: SET_HITEC_RX, the receive mode the node's
 *        Hitec D line is to have before an OPEN.
 * @param mode link_hitec_rx_t.
 */
void panel_rio_prog_rx(uint8_t mode);

/**
 * @brief Any task: whether a session holds a node port.
 * @return true then: the bench takes no arm.
 */
bool panel_rio_prog_held(void);

/**
 * @brief Any task: whether the node's frame reads other than SAFE.
 * @return true then.
 */
bool panel_rio_prog_node_armed(void);

/**
 * @brief Control task: a KST command for the node.
 * @param c    The command, copied.
 * @param busy Answer it BUSY without carrying it out.
 * @return false when the queue is full: the command is lost, as one the
 *         model gives up.
 */
bool panel_rio_prog_kst(const kst_prog_cmd_t *c, bool busy);

/**
 * @brief Control task: a HITEC command for the node, as
 *        panel_rio_prog_kst().
 * @param c    The command, copied.
 * @param busy Answer it BUSY without carrying it out.
 * @return false when the queue is full.
 */
bool panel_rio_prog_hitec(const hitec_prog_cmd_t *c, bool busy);

/**
 * @brief Any task: the publication as last made.
 * @param out Receives it; NULL does nothing.
 */
void panel_rio_prog_pub(rio_prog_pub_t *out);

/**
 * @brief Any task: the node half's errors, counted (rio_prog_errors()).
 * @return The count; each new one is an error of the panel.
 */
uint32_t panel_rio_prog_errors(void);
