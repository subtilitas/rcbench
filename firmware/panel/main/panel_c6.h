/**
 * @file panel_c6.h
 * @brief panel_c6.c: the C6 radio's update.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>

/**
 * @brief SETUP > UPDATES' C6 RADIO row and the C6 radio's update, once a
 *        frame on app_main, after upd_service().
 * @param armed ARMED, an arm waiting or an ARM queued (arm_live_or_coming())
 */
void c6_service(bool armed);

/**
 * @brief Whether the C6 radio's update runs, a step of it is still in a
 *        call, or its restart is due: Wi-Fi does not start, ARM is refused
 *        and the other updates wait.  Any task.
 * @return true while one of these holds
 */
bool panel_c6_busy(void);
