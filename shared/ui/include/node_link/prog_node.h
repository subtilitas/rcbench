/**
 * @file
 * @brief The KST and HITEC screens on a servo node port: the port's name,
 *        why CONNECT is refused, and the ask before a session at another
 *        voltage switches the node's other ports off.
 *
 * While SERVO's target is `NODE S<k>` (SET_SERVO_TARGET 5 to 13) the
 * programmers run their sessions on the node's IOmcu (rio_prog.h).  The
 * screens name the port `NODE S3` (`MODUL S3`), refuse CONNECT with the
 * first reason that holds, and ask first when the session's voltage
 * differs from the rail's set point, or the set point is not read, while
 * other node ports are on: board 4 switches every other port off for such
 * a session and keeps them off until it ends (rsn9_prog.h).  After the
 * session the set point and the ports stay as the session left them.
 *
 * Reasons, in order: the node half's (prog_node_set(): no tunnel, the
 * node's IOmcu not read, not board 4, no programming port on the pin, a
 * DShot port, the STOP, the bench ARMED, the node not SAFE, the other
 * programmer), then a BEC feeding the port (the node's SRV_PW frame).  A
 * session that holds the port is never refused here.
 *
 * State: the node half's last reason and hold, set by the frame task; the
 * node's view (srvn_screen_view()) and SET_SERVO_TARGET are read.  The
 * UI task's alone.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Frame task: the node half's judgment of a start now.
 * @param why  rio_prog_why_t.
 * @param held A session holds a node port.
 */
void prog_node_set(uint8_t why, bool held);

/**
 * @brief The node half's last judgment of a start, as prog_node_set() took
 *        it.
 * @return rio_prog_why_t.
 */
uint8_t prog_node_code(void);

/**
 * @brief The node port SERVO's target names.
 * @return 1 to 9; 0 for a local target.
 */
unsigned prog_node_k(void);

/**
 * @brief The target's compact name, `NODE S3` (`MODUL S3`).
 * @param out  Receives it; "" for a local target.
 * @param size Its size.
 * @return out.
 */
const char *prog_node_name(char *out, size_t size);

/**
 * @brief Why CONNECT on the target's node port is refused.
 * @return The line for the alert band, valid until the next call; NULL
 *         while CONNECT is taken, for a local target, and while a session
 *         holds the port.
 */
const char *prog_node_why(void);

/**
 * @brief The ask before CONNECT: whether a session at @p mv switches
 *        other node ports off.
 * @param who  The programmer's name, `KST` or `HITEC`.
 * @param mv   The session's voltage, mV; 0 not known.
 * @param line Receives `KST AT 5.00V SWITCHES S1, S2, S4 OFF`.
 * @param size Its size.
 * @param set  Receives the rail's set point, mV; 0 not read.
 * @return true when other ports are on and @p mv is not the set point
 *         (or either is not known); false for a local target.
 */
bool prog_node_ask(const char *who, uint16_t mv, char *line, size_t size,
                   uint16_t *set);

/**
 * @brief prog_node_ask() for node port @p k, whichever screen names it.
 * @param k    1 to 9; another value has no ask.
 * @param who  The programmer's name, `ESC` or `YGE`.
 * @param mv   The session's voltage, mV; 0 not known.
 * @param line Receives the ask's line.
 * @param size Its size.
 * @param set  Receives the rail's set point, mV; 0 not read; NULL leaves it.
 * @return As prog_node_ask().
 */
bool prog_node_ask_at(unsigned k, const char *who, uint16_t mv, char *line,
                      size_t size, uint16_t *set);

/**
 * @brief Why a classic Hitec session does not run on the target's node
 *        port: its entry answers the servo's second `+` 250 to 267ms after
 *        the first, which no step through the page tunnel meets.  The
 *        caller asks only for a node IOmcu below 4.47; from 4.47 the node's
 *        page takes both `+` in one step (hitec_prog_joint_entry()).
 * @return The line with the port's name; NULL on a local target.
 */
const char *prog_node_classic_why(void);

/**
 * @brief The carrier's fixed PROG 5V pin as the programmers' session
 *        supply (ui_board_prog_5v_pin()), for a local target only: a node
 *        port runs from the node's rail, whose voltage and current the
 *        programmer sets.
 * @return The pin; -1 on a node target or a panel without one.
 */
int prog_node_fixed_5v(void);

/**
 * @brief The rbmod carrier's low input as it refuses CONNECT
 *        (prog5v_box_input_why()), for a local target only: a session on
 *        a node port runs from the node's rail, not from the carrier's M7.
 * @return The line; NULL on a node target or with the input in range.
 */
const char *prog_node_input_why(void);

/**
 * @brief Whether the target's node port reads on.
 * @return true while its PORT_ON bit is set in a fresh frame.
 */
bool prog_node_port_on(void);

/**
 * @brief An OFF was pressed on the node's own screen: under a CONNECT of any
 *        programmer on a node port the panel asks that port's OFF as well.
 *        The node names its OFF up to 100ms later, and a start its IOmcu
 *        took in between switches the port on after it; the IOmcu holds an
 *        OFF that comes in the session and refuses the port's own ON.
 *        Before a start is taken the count drops it (panel_srv_offs()).
 */
void prog_node_off_pressed(void);

#ifdef __cplusplus
}
#endif
