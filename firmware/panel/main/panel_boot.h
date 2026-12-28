/**
 * @file
 * @brief panel_boot.c: the start-up.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

#include "panel_snap.h"

/**
 * @brief Bring the board up and report each step to the splash.
 * @return false when a step the bench cannot run without failed (no
 *         display, no touch, an IOmcu that speaks another protocol); the
 *         splash names it.
 */
bool bring_up(void);

/**
 * @brief The start-up's CAN (Controller Area Network) echo test passed; until
 *        it says otherwise, true.
 *
 * Render loop only.
 */
extern bool s_bus_ok;

/** @brief touch_init() answered.  Render loop only. */
extern bool s_touch_ok;

/**
 * @brief What the start check found, for the band once the splash has gone.
 *
 * Render loop only.
 */
extern char s_boot_alert[ALERT_MAX];
/**
 * @brief s_boot_alert reports a success: the green band (start_note_show()).
 *
 * Render loop only.
 */
extern bool s_boot_good;
