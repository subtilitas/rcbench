/**
 * @file panel_servo_orig.h
 * @brief The two stores of what servos held before a failed run
 *        (servo_orig_keep.h): internal memory that a restart leaves, and the
 *        panel's flash (Non-Volatile Storage, NVS).
 *
 * The flash has them as one blob of SERVO_ORIG_BYTES at most under a name of
 * its own.  An older image does not know the name and leaves it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

/** @brief Reads both and hands them on; after the settings, which open the
 *         storage. */
void panel_servo_orig_init(void);

/** @brief app_main, once a frame, after the settings' save.
 *  @param may The frame may write the flash (flash_gate_open(), and no other
 *         writer). */
void panel_servo_orig_frame(bool may);
