/**
 * @file
 * @brief The router's bench status with the bench ARMED or SAFE, for suites
 *        that drive a screen and read what it shows in each state.
 *
 * Two forms: set_armed() writes a status that holds nothing else (no link, no
 * reading), and set_armed_keeping() changes the ARMED flag of the status the
 * router holds.
 *
 * Used by:
 * - test_graph_key.c
 * - test_menu_openers.c
 * - test_settings_keypad.c
 * - test_settings_leave.c
 * - test_wireless_ang.c
 * - test_wireless_bal.c
 * - test_wireless_imu.c
 * - test_wireless_pane.c
 * - test_wireless_pnode.c
 * - test_wireless_pnode_cfg.c
 * - test_wireless_printer.c
 * - test_wireless_printer_drv.c
 * - test_wireless_role.c
 * - test_wl_search.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <string.h>

#include "ui_screen.h"

/** @brief The band's status with the bench ARMED or SAFE and nothing else
 *         set.
 *  @param armed ARMED */
static inline void set_armed(bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof st);
    st.armed = armed;
    ui_router_set_status(&st);
}

/** @brief The status the router holds, with the bench ARMED or SAFE.
 *  @param armed ARMED */
static inline void set_armed_keeping(bool armed)
{
    ui_bench_status_t st = *ui_router_status();
    st.armed = armed;
    ui_router_set_status(&st);
}
