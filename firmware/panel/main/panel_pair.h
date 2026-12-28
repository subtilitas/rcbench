/**
 * @file
 * @brief The bench's one state across the local IOmcu and the servo node
 *        (bench_pair.h) on the panel: the control task runs the pair, the
 *        `blec` task hands it the node and performs its writes.
 *
 * The `blec` task, at the end of each poll of the servo node's client
 * (panel_pair_blec()): the ARM, ACCEPT and SAFE other callers asked of the
 * controller (srv_pair_take()), the pair's own writes, then the node's
 * frame for the control task.  The control task, once a pass at the start
 * of service_arming() (panel_pair_service()): those asks to the pair, the
 * pair's pass, its local actions (the local arm, the local DISARM) and its
 * errors, counted for srv_faults_follow().  Every local DISARM
 * (disarm_here()) tells the pair first (panel_pair_local_disarm()), so
 * SRV_SAFE goes in the same pass.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_pair.h"
#include "srv_node.h"

/**
 * @brief `blec` task, after the client's queue: the asks of other callers
 *        to the control task, the pair's writes to the controller, the
 *        node's frame to the control task.
 * @param c   The controller.
 * @param now The clock, ms.
 */
void panel_pair_blec(srv_node_t *c, uint32_t now);

/**
 * @brief Control task, once a pass, at the start of service_arming(): the
 *        asks, the pair's pass and its actions.
 */
void panel_pair_service(void);

/**
 * @brief Control task: a MOTOR & ESC run's ARM with its motors on the
 *        node (node_motor.h): the node first, then the local arm under
 *        the screen's @p ask; a refusal refuses @p ask with the band's
 *        line.
 * @param need The run.
 * @param ask  The screen's stamp.
 * @return bench_pair_arm()'s answer.
 */
pair_why_t panel_pair_arm_run(const pair_need_t *need, uint32_t ask);

/**
 * @brief Control task: where a run of panel_pair_arm_run() stands.
 * @return The pair's state; PAIR_IDLE while it holds no such run.
 */
pair_state_t panel_pair_run_state(void);

/**
 * @brief Frame task: whether the screen shown needs the node's page tunnel
 *        (srv_accept_need()).  The control task asks the node's ACCEPT card
 *        for it, once a need, by srv_accept_step()'s rules.
 * @param need It does.
 */
void panel_pair_set_tun_need(bool need);

/** @brief Frame task: a person asks for that ACCEPT card once more
 *         (srv_accept_again()). */
void panel_pair_accept_again(void);

/**
 * @brief Any task: whether the servo node counts as armed for the render
 *        loop's watchdog and the Dial's loss (srv_pair_node_live()), as of
 *        the control task's last pass: a node ARMED by ARM NODE alone, with
 *        the local bench SAFE, included.
 * @return true while the node counts as armed.
 */
bool panel_pair_node_live(void);

/**
 * @brief Control task: a local switch to SAFE (disarm_here()), before it
 *        acts.  SRV_SAFE and the OFF of what the ARM switched on follow in
 *        this pass when the switch takes the node (bench_pair_local_safe()).
 */
void panel_pair_local_disarm(void);

/**
 * @brief Control task, every pump: the stops and errors counted (the node's
 *        stop_seq) and the servo node controller's own errors.
 * @param stop_seq The panel's stops and errors acted on, counted.
 * @param lost     panel_srv_errors(): a node lost with an output live.
 */
void panel_pair_seq(uint32_t stop_seq, uint32_t lost);

/**
 * @brief Control task: the pair's errors, counted; each new one is an
 *        error of the bench (srv_faults_follow()).
 * @return The count.
 */
uint32_t panel_pair_errors(void);

/**
 * @brief Control task: the band's line for the error just counted: the
 *        pair's own when its count moved since the last call, else the
 *        node controller's (panel_srv_alert(): a page tunnel session cut or
 *        ALERT_SRV_LOST).
 * @return The line, in the language showing.
 */
const char *panel_pair_alert(void);

/**
 * @brief Frame task: what the band's arm chip adds for the node.  A word for
 *        the band alone (test_pair_chip.py): a state is panel_pair_waits()'s
 *        or panel_pair_quiet()'s.
 * @return UI_NODE_* (ui_screen.h).
 */
uint8_t panel_pair_chip(void);

/**
 * @brief Frame task: whether a card of the node waits, or the node drives
 *        (bench_pair_waits()).
 * @return pair_waits_t.
 */
uint8_t panel_pair_waits(void);

/**
 * @brief Any task: whether nothing of the node is on, waits or failed
 *        (bench_pair_quiet()).
 * @return true then, and before the pair's first step.
 */
bool panel_pair_quiet(void);
