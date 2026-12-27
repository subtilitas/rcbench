/**
 * @file panel_limit.h
 * @brief panel_limit.c: the SENSE_LIMIT page (4.27).
 *
 * SETUP > SENSORS' LIMIT rows are taken on app_main by publish_limits(); the
 * control task serves the page.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdatomic.h>
#include <stdint.h>

/** @brief Takes the LIMIT and WATCHES rows for the control task; app_main,
 *         from the SENSORS observer. */
void publish_limits(void);

/**
 * @brief The link came up; control task.
 * @param minor the IOmcu's protocol minor; below 27 nothing is sent to
 *              SENSE_LIMIT.
 */
void sense_limit_came_up(uint16_t minor);

/** @brief The link went; control task.  Clears s_sense_limits. */
void sense_limit_lost(void);

/** @brief Serves SENSE_LIMIT, at most 2 exchanges, and sends the next band
 *         alert; control task, every poll. */
void sense_limit_service(void);

/**
 * @brief sensors_rows_set_limits()'s word.
 *
 * Written by the control task, read by the render loop; atomic.
 */
extern atomic_uint s_sense_limits;
