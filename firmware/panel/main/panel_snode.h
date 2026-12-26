/**
 * @file panel_snode.h
 * @brief LIVE, SWEEP and RUDDER on a servo node port, on the panel: the
 *        SERVO screen's commands for a node target carried from the frame
 *        task to the `blec` task, which runs the session
 *        (servo_node_link.h) on the servo node's controller, and the
 *        session's state back to the screen.
 *
 * The frame task routes each command of the SERVO screen
 * (panel_snode_route()): for a node target it goes here and not to the
 * control task; a DISARM goes to both.  While a session lives a HOLD, a
 * RELEASE and a drive go to it whatever the target is by then.  A DISARM never waits behind a
 * full queue: it is owed and applied after the queue.  The `blec` task,
 * in each poll of the node's client before the bench's pair state takes
 * the asks (panel_snode_blec()), applies them, steps the session and
 * publishes it.  The frame task tells the screen the node's ARMED, an
 * ARM refused and a sweep's start and hold (panel_snode_frame(),
 * panel_snode_armed()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "servo_cmd.h"
#include "srv_node.h"

/**
 * @brief Frame task: a command of the SERVO screen.  Pressed for
 *        a node port (servo_cmd_t at) it is queued for the node, whatever the
 *        target is by now; the `blec` task refuses an ARM or a drive whose
 *        target moved.  A DISARM is queued as well while a run on the node
 *        or an order for it lives.  A sweep too fast for a node
 *        port is refused here with its line.  It carries the touch
 *        stream's stamps as a local command does: the `blec` task refuses
 *        an ARM the stream has invalidated since (snl_touch_ok()).
 * @param sv       The command.
 * @param loss_gen The render loop's dropped gestures, counted, now.
 * @param consumed The last touch event it took.
 * @param seq      panel_srv_stop_seq() before the command was asked: an ARM
 *                 is refused when it has moved.
 * @return true when it is the node's alone; false for one pressed for the
 *         bench and for a DISARM, which the control task takes as well.
 */
bool panel_snode_route(const servo_cmd_t *sv, uint32_t loss_gen,
                       uint32_t consumed, uint32_t seq);

/**
 * @brief Frame task: whether the SERVO screen's surfaces are ARMED.
 * @param local The local bench's answer: armed for the surfaces.
 * @return true while a session on any node port reads ARMED, whatever the
 *         target is; else @p local for a local target and false for a node
 *         target.
 */
bool panel_snode_armed(bool local);

/**
 * @brief Whether the render loop's watchdog and the Dial's loss watch for
 *        a node run: a session asking or running (snl_watched()), commands
 *        still owed to it, or a SERVO NODE > TEST run past PREP
 *        (panel_srv_test_watched()).  Any task.
 * @return true while it is watched.
 */
bool panel_snode_watched(void);

/**
 * @brief Frame task, each frame: the page tunnel's snapshot to the port's
 *        checks, the session's refusals and sweep acknowledgements to the
 *        screen, SOURCE BENCH asks to the `blec` task.
 */
void panel_snode_frame(void);

/**
 * @brief `blec` task, each poll of the node's client, before the bench's
 *        pair state: the queued commands, the session's step, its state
 *        published.
 * @param c   The controller.
 * @param now The clock.
 */
void panel_snode_blec(srv_node_t *c, uint32_t now);
