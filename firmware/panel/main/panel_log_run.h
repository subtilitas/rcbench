/**
 * @file panel_log_run.h
 * @brief main.c: the control task's side of the run log, which numbers the
 *        runs and posts the rows.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>

#include "log_cadence.h"
#include "log_event.h"
#include "panel_log.h"

/** @brief The run's row counts and cadence.  Control task only. */
extern log_cadence_t s_log_cad;

/** @brief Which kind of run started last.  Control task only. */
extern log_run_kind_t s_log_kind;

/**
 * @brief An automatic servo test, a limit run or AUTO on RUDDER runs.
 *
 * Written by the render loop (the SERVO screen), read by the render loop;
 * atomic.
 */
extern atomic_bool s_servo_testing;

/**
 * @brief A servo run holds the bench, its start's steps and its LEAVE
 *        included, none on a servo node's port.
 *
 * Written by the render loop (the SERVO screen), read by the control task;
 * atomic.
 */
extern atomic_bool s_servo_bench;

/**
 * @brief Queue one row for the logger without waiting; a full queue drops it.
 * @param row the row; its run is set here
 */
void log_post(log_row_t *row);

/** @brief The time stamp of a supply run's next row, s.  Control task only. */
extern float s_log_t;

/**
 * @brief End and start the log's runs as the arm and the supply change;
 *        control task.
 */
void log_follow_runs(void);

/**
 * @brief A STOP or an error at @p site for the run's `event` column: kept
 *        as the run's end when it is the first since the run's start
 *        (log_event_note()).  Control task.
 * @param kind LOG_EVT_STOP or LOG_EVT_ERROR.
 * @param site The error's site; LOG_SITE_NONE for a STOP.
 */
void log_event_here(log_ev_kind_t kind, log_site_t site);
