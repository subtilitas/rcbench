/**
 * @file panel_settings.h
 * @brief panel_settings.c: the settings the control task and the logger
 *        follow.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>

#include "endpoints_link.h"
#include "settings.h"
#include "tone_link.h"

/**
 * @brief The throttle endpoints the IOmcu holds (endpoints_link.h): owed, held
 *        disarmed at a link-up, the pair and the time of the last edit.  The
 *        debt is paid once the pair has rested ENDPOINTS_SETTLE_MS, and a
 *        switch to ARMED with the link up is refused while it stands.
 *
 * The pair and the debt written by the render loop (publish_endpoints()), read
 * by the control task and the `rio` task; the hold and the debt's payment are
 * the control task's; its members are atomics.
 */
extern endpoints_debt_t s_endpoints;

tone_setup_t    tone_wanted(void);

/**
 * @brief The settings model's observer for values: hands the changed one
 *        to the code that follows it.
 * @param id The setting that changed.
 */
void settings_changed(setting_id_t id);

/**
 * @brief The settings model's observer for texts: a log folder to the log
 *        writer (publish_log_folder()), the IMU's bound sensor to its task
 *        (panel_imu_text_changed()).
 * @param id The text setting that changed.
 */
void settings_text_changed(setting_text_id_t id);

/**
 * @brief Hands a log folder to the log writer.
 * @param id The text setting that changed.
 */
void publish_log_folder(setting_text_id_t id);

/** @brief Each value once, at the start-up, whatever the observer was
 *         told. */
void publish_poles(void);

/**
 * @brief Publishes the throttle's pulse endpoints (Idle pulse, Full pulse) to
 *        the control task.
 */
void publish_endpoints(void);

/** @brief Publishes the PD mini's wiring to the control task. */
void publish_pdmini(void);

/** @brief Publishes the phase tap's set-up to the control task. */
void publish_tone(void);

/** @brief Publishes the AUTO LOGS setting to the control task. */
void publish_log_auto(void);

/** @brief Publishes the Hitec receive set-up to the control task. */
void publish_hitec_rx(void);

/**
 * @brief The time zone setting to the C library: setenv("TZ") and
 *        tzset(), so FatFs's file stamps and localtime() read it from the
 *        next call.  At the start-up before the card mounts.
 */
void publish_time_zone(void);

/**
 * @brief Two console lines at the start-up on the clock: the slow clock
 *        the RTC (real-time clock) timer counts, crystal or RC fallback,
 *        and the time kept across a software restart, or "not set" after
 *        a power-on.
 */
void log_clock_at_start(void);

/**
 * @brief AUTO LOGS, for log_follow_runs() (main.c).
 *
 * Written by the render loop, read by the control task; atomic.
 */
extern atomic_bool s_log_auto;
