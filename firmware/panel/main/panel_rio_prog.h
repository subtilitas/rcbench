/**
 * @file
 * @brief The servo and ESC programmers on the servo node's ports, on the
 *        panel: the node halves (shared/ui/include/node_link/rio_prog.h, shared/ui/include/node_link/rio_esc.h)
 *        as a service of the `rio` task (panel_rio.h), their commands from
 *        the control task and their publications back.
 *
 * The KST and HITEC models run in the render loop and hand their commands
 * to the control task.  While SERVO's target is a node port, or
 * a session holds one (panel_rio_prog_routes()), the control task hands
 * them on here instead of to its own link modules, and feeds the models
 * from the publication (panel_rio_prog_pub()).  The local programmers on
 * the control task are not touched.
 *
 * The ESC wire and YGE models route the same way while their own PORT
 * names a node port (panel_rio_prog_esc_node()) or a session holds one
 * (panel_rio_prog_esc_routes()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "esc_prog.h"
#include "hitec_prog.h"
#include "kst_prog.h"
#include "rio_esc.h"
#include "rio_prog.h"
#include "rio_pulse.h"
#include "yge_prog.h"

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
 * @brief Frame task, every frame: the ESC wire and YGE screens' node ports
 *        and the node ports a BEC feeds.
 * @param esc_k ESC wire's node port 1 to 9; 0 a local target.
 * @param yge_k YGE's node port 1 to 9; 0 a local port.
 * @param bec   Bit k - 1 for S<k> a BEC feeds.
 */
void panel_rio_prog_esc_node(uint8_t esc_k, uint8_t yge_k, uint16_t bec);

/**
 * @brief Any task: whether ESC wire's (YGE's) commands go to the node: a
 *        session holding a node port, or a node port named while no local
 *        session holds a pin.
 * @param yge        YGE's, else ESC wire's.
 * @param local_held The local page holds a pin.
 * @return true when they go to the node.
 */
bool panel_rio_prog_esc_routes(bool yge, bool local_held);

/**
 * @brief Any task: the node port picked on the ESC wire or YGE page.
 * @param yge The YGE page's.
 * @return 1 to 9; 0 for a port of the bench.
 */
uint8_t panel_rio_prog_esc_k(bool yge);

/**
 * @brief Any task: whether the KST and HITEC commands go to the node: a KST
 *        or HITEC session holds a node port, or the target is one and no
 *        session holds the bench's (rio_prog_routes()); an ESC wire or YGE
 *        session does not count.
 * @param local A session started on the bench's IOmcu holds its port.
 * @return true when they go to the node.
 */
bool panel_rio_prog_routes(bool local);

/**
 * @brief Control task, every pass: SET_HITEC_RX, the receive mode the node's
 *        Hitec D line is to have before an OPEN.
 * @param mode link_hitec_rx_t.
 */
void panel_rio_prog_rx(uint8_t mode);

/**
 * @brief `blec` task, every pass: what the run on a node port asks of its
 *        programming port (snl_pulse()).
 * @param ask The ask, copied.
 */
void panel_rio_prog_pulse(const rio_pulse_ask_t *ask);

/**
 * @brief `blec` task, every pass: where the port stands
 *        (rio_pulse_state()).
 * @param seq Receives the ask it is of.
 * @return rio_pulse_st_t.
 */
uint8_t panel_rio_prog_pulse_state(uint32_t *seq);

/**
 * @brief Any task: the port's commands refused or not taken, counted
 *        (rio_pulse_errors()); in panel_rio_prog_errors() as well.
 * @return The count.
 */
uint32_t panel_rio_prog_pulse_errors(void);

/**
 * @brief Any task: whether a session of any programmer holds a node port.
 * @return true then: the bench takes no arm.
 */
bool panel_rio_prog_held(void);

/**
 * @brief Any task: whether the node's frame reads other than SAFE.
 * @return true while it reads other than SAFE.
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
 * @brief Control task: an ESC wire command for the node, as
 *        panel_rio_prog_kst().
 * @param c    The command, copied.
 * @param busy Answer it BUSY without carrying it out.
 * @return false when the queue is full.
 */
bool panel_rio_prog_esc(const esc_prog_cmd_t *c, bool busy);

/**
 * @brief Control task: a YGE command for the node, as
 *        panel_rio_prog_kst().
 * @param c    The command, copied.
 * @param busy Answer it BUSY without carrying it out.
 * @return false when the queue is full.
 */
bool panel_rio_prog_yge(const yge_prog_cmd_t *c, bool busy);

/**
 * @brief Any task: the ESC node half's publication as last made.
 * @param out Receives it; NULL does nothing.
 */
void panel_rio_prog_esc_pub(rio_esc_pub_t *out);

/**
 * @brief Any task: ESC wire's (YGE's) pins on the node that did not come
 *        back, counted; each new one gets the alert.
 * @param yge YGE's, else ESC wire's.
 * @param k   Receives the node port of the last; NULL leaves it.
 * @return The count.
 */
uint32_t panel_rio_prog_not_back(bool yge, uint8_t *k);

/**
 * @brief Any task: the publication as last made.
 * @param out Receives it; NULL does nothing.
 */
void panel_rio_prog_pub(rio_prog_pub_t *out);

/**
 * @brief Any task: the node halves' errors, counted (rio_prog_errors(),
 *        rio_esc_errors() and rio_pulse_errors()).
 * @return The count; each new one is an error of the panel.
 */
uint32_t panel_rio_prog_errors(void);
