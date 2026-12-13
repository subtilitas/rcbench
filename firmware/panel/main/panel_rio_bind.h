/**
 * @file panel_rio_bind.h
 * @brief OUTPUTS' node view on the panel: its binding written to the servo
 *        node's IOmcu by a service on the `rio` task (rio_bind.h), and the
 *        node IOmcu's snapshot, the tunnel's session state and each
 *        write's result handed to the screen (outputs_node.h) once a frame.
 *
 * One write at a time crosses between the tasks: the screen posts it
 * (outputs_node_set_apply()), the service runs it at its next turn and
 * leaves the result; the frame hands it to the screen.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief Adds the service and sets the screen's hook; before
 *         panel_rio_start(). */
void panel_rio_bind_init(void);

/** @brief app_main, once a frame: snapshot, session and result to the
 *         screen. */
void panel_rio_bind_frame(void);
