/**
 * @file band_rig.h
 * @brief The alert band for suites that drive a screen or a session without
 *        the router: a refusal's notice shows only on a screen with the band
 *        (ui_action_refused()).
 *
 * Used by:
 * - test_analyser_pass_arm.c
 * - test_hitec_connect_grey.c
 * - test_hitec_panel.c
 * - test_hitec_panel_states.c
 * - test_kst_connect_grey.c
 * - test_kst_panel.c
 * - test_kst_panel_leave.c
 * - test_kst_panel_ports.c
 * - test_kst_panel_screen.c
 * - test_servo_hv_on.c
 * - test_supply_on_grey.c
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "splash_screen.h"
#include "ui_screen.h"

/** @brief The router on SUPPLY, a screen with the band, and the band empty.
 *         Called before the rig's own set-up. */
static inline void band_live(void)
{
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_SUPPLY);
    ui_router_set_alert(NULL);
}

/** @brief The alert band's text, "" for none.  @return it */
static inline const char *band(void)
{
    return ui_router_alert() != NULL ? ui_router_alert() : "";
}
