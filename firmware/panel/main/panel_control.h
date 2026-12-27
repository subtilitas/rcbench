/**
 * @file panel_control.h
 * @brief panel_control.c: the control task and its pump, and the pump's flag
 *        of main.c.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdbool.h>

/**
 * @brief The control task's period; see "the two loops' plumbing" in main.c.
 */
#define CONTROL_PERIOD_MS 5u

/**
 * @brief The panel's die temperature, degrees Celsius; NAN until it is read.
 *
 * Control task only.
 */
extern float s_mcu_c;

/**
 * @brief False until the control task owns the safety state.
 *
 * Written once by the control task as it starts; bring-up reads it before
 * that; plain.
 */
extern bool s_pump_live;

/* The safety loop, from the top of the control task and from inside every
 * exchange. */
void control_pump(void);

/** @brief Set the heartbeat's pin up as an output, low. */
void heartbeat_init(void);

/** @brief Start the die temperature sensor. */
void tsens_init(void);

/**
 * @brief The control task; app_main creates it on core 1.
 * @param arg Unused.
 */
void control_task(void *arg);

/**
 * @brief Whether a STOP is drawn to press, for the control task's hit test.
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_bool s_stop_live;
