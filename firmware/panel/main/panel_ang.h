/**
 * @file panel_ang.h
 * @brief The angle node on the panel: the client of the `blec` task that
 *        runs ang_node.h over Bluetooth LE, and the frame task's glue to
 *        SETUP > WIRELESS > ANGLE NODE.
 *
 * The node is a measurement: nothing here drives an output, and its loss
 * is no error.  A scan is refused while ARMED and a running one stops at
 * the switch to ARMED, as the other nodes' do.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "bleuart.h"
#include "servo_test_io.h"
#include "settings.h"

/**
 * @brief Set up the controller and its queue and hand it SETUP's values;
 *        before panel_blec_start().
 */
void panel_ang_start(void);

/**
 * @brief `blec` task: SETUP's values and commands and the Bluetooth state
 *        to the controller.
 * @param now The clock, ms.
 */
void panel_ang_blec_poll(uint32_t now);

/**
 * @brief `blec` task: one host stack event the hub routed to the node.
 * @param e   The event.
 * @param now The clock, ms.
 */
void panel_ang_blec_event(const bleu_evt_t *e, uint32_t now);

/**
 * @brief `blec` task: the controller's next action.
 * @param now The clock, ms.
 * @param out Receives it.
 * @return true when @p out holds one.
 */
bool panel_ang_blec_step(uint32_t now, bleu_act_t *out);

/**
 * @brief `blec` task: the view, published for the frame task.
 * @param now The clock, ms.
 */
void panel_ang_blec_publish(uint32_t now);

/**
 * @brief A setting changed: SET_ANODE_EN, the RUDDER LENGTH and NODE
 *        FILTER go to the controller; NODE AXIS and NODE SIGN to the SERVO
 *        screens.
 * @param id The setting.
 */
void panel_ang_settings_changed(setting_id_t id);

/**
 * @brief A text setting changed: the bound node goes to the controller.
 * @param id The text.
 */
void panel_ang_text_changed(setting_text_id_t id);

/**
 * @brief Frame task, each frame: the view to SETUP, a bind kept, SETUP's
 *        commands to the controller (a scan refused while ARMED).
 * @param armed The bench is ARMED or an arm waits.
 */
void panel_ang_frame(bool armed);

/**
 * @brief Frame task, ANGLE SOURCE NODE: the node's reading as the servo
 *        runs take it (servo_angle_enc()), its NODE AXIS with its NODE
 *        SIGN, each frame once, as panel_imu_angle() hands the IMU's.
 * @param fresh The source just turned to NODE: the next reading goes,
 *              valid or not.
 * @param out   Receives the reading.
 * @return true when @p out holds one.
 */
bool panel_ang_angle(bool fresh, servo_test_enc_t *out);

/**
 * @brief Control task: ARMED or an arm waiting, for the scan's stop.
 * @param live The bench is live.
 */
void panel_ang_set_live(bool live);
