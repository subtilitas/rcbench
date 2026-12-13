/**
 * @file panel_node_motor.h
 * @brief MOTOR & ESC on the servo node's outputs on the panel
 *        (node_motor.h): three tasks, each with its own part.
 *
 * - The frame task (panel_node_motor_frame()): the node's throttle outputs
 *   from the remote IOmcu's snapshot, the run's board, the node's rail
 *   packet; to MOTOR & ESC and ESC STICK, and published for the others.
 * - The `blec` task (panel_node_motor_blec()): the run's THROTTLE and the
 *   BENCH subscription to the node's controller (srv_thr.h); the node's
 *   BENCH page published for the control task.
 * - The control task: ARM of a run on the node (panel_node_motor_arm()),
 *   through the bench's one state (panel_pair.h); once a pass
 *   (panel_node_motor_service()) what the run drives and the judgement of
 *   the BENCH page's gaps, each failed run one error
 *   (panel_node_motor_errors(), counted through panel_srv_errors()); the
 *   node's readings into the bench state (panel_node_motor_bench()).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bench_state.h"
#include "srv_node.h"
#include "srv_thr.h"

/**
 * @brief Frame task, every frame: the node's outputs and the run's board
 *        to the screens and the other tasks.
 * @param v The servo node's view as last published.
 */
void panel_node_motor_frame(const srv_view_t *v);

/**
 * @brief `blec` task, each poll: the run to the writer, the BENCH page to
 *        the control task.
 * @param t   The writer the controller uses.
 * @param now The clock.
 */
void panel_node_motor_blec(srv_thr_t *t, uint32_t now);

/**
 * @brief Whether the node's rail packet is wanted for the run's BEC check.
 * @return true while the run's motors are on the node.
 */
bool panel_node_motor_pw_want(void);

/**
 * @brief Control task: a MOTOR & ESC ARM.  A run on the bench's IOmcu alone
 *        is left to the caller; a run with motors on the node is judged
 *        (nmot_ready()) and handed to the bench's one state, or refused
 *        under @p ask with the band's line.
 * @param ask The screen's stamp.
 * @return true when the ARM was taken or refused here.
 */
bool panel_node_motor_arm(uint32_t ask);

/**
 * @brief Control task, once a pass after panel_pair_service(): what the
 *        run drives on the node, and its BENCH page's gaps.
 */
void panel_node_motor_service(void);

/**
 * @brief Control task, after the bench's BENCH page: the node's readings
 *        while the run's motors are on the node.
 * @param b The bench state.
 */
void panel_node_motor_bench(bench_state_t *b);

/**
 * @brief Any task: runs on the node failed on their BENCH page's gaps,
 *        counted.
 * @return The count.
 */
uint32_t panel_node_motor_errors(void);
