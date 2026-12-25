/**
 * @file knob_task.h
 * @brief The rotary knob's reader: an MT6701 at 0x06 on an I2C
 *        (Inter-Integrated Circuit) bus of its own (BOARD_KNOB_PIN_SDA,
 *        BOARD_KNOB_PIN_SCL), polled from a task of its own.
 *
 * The sensor is registered on the bus once, before the control task
 * starts, and the task reads it only while the setting is on, so a panel
 * with the knob off sends nothing to 0x06.  While the knob has no
 * reference the task probes 0x06 before reading, so a panel with the knob
 * on and no sensor logs nothing per poll.  What it hands over is
 * motion, a count of steps since the last take, never an angle: a knob that
 * stops answering stops adding to it.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/**
 * @brief Set up the knob's bus and register the sensor on it.
 *
 * Call once, before knob_task_start().  Sends nothing.  A bus or a device
 * that does not come up is logged; the task then reads nothing.
 */
void knob_task_attach(void);

/** @brief Create the task.  Call once, after knob_task_attach(). */
void knob_task_start(void);

/**
 * @brief Poll the sensor (true) or leave the bus alone (false).
 * @param on true to poll the sensor, false to leave the bus alone
 */
void knob_task_set_enabled(bool on);

/**
 * @brief The steps turned since the last call, signed; clears the count.
 * @return the steps turned since the last call, signed
 */
int knob_task_take(void);

/**
 * @brief Whether the sensor answered its last poll: false while the
 *        setting is off, before the first poll and after a poll it did not
 *        answer.  Polls run every KNOB_POLL_MS while it answers and every
 *        KNOB_POLL_IDLE_MS while it does not.
 * @return true when the last poll was answered
 */
bool knob_task_answers(void);
