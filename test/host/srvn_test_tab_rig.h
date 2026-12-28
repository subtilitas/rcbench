/**
 * @file
 * @brief SERVO NODE > TEST's tab through the router on srvn_test_sim.h's
 *        model of the node, for its suites (test_srvn_test_tab.c,
 *        test_srvn_test_words.c): the tab opened, taps and holds on its
 *        parts.  Only static inline helpers.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "link_pages_outputs.h"
#include "ui_help.h"
#include "srvn_test_sim.h"

/** @brief The view as the frame task hands it to SERVO NODE. */
static inline void tab_view(void)
{
    srvn_screen_set_view(&g.v, g.now);
}

/** @brief A snapshot with a SERVO PWM slot on each of S1 to S9. */
static inline void slots(void)
{
    static rio_snap_t snap;
    static const uint8_t k_gpio[RCNODE_SRV_CH] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.at_ms = g.now - 100u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint16_t *o = &snap.out[k * LINK_OS_STRIDE];
        o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        o[LINK_OS_PIN] = k_gpio[k];
        o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        o[LINK_OS_RATE_HZ] = 50u;
        uint16_t *cc = &snap.cfg[k * LINK_CC_STRIDE];
        cc[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        cc[LINK_CC_MIN_US] = 1000u;
        cc[LINK_CC_MAX_US] = 2000u;
    }
    servo_node_drive_set_snap(&snap, g.now);
}

/** @brief The center of a part, panel coordinates. */
static inline void center(srvn_part_t p, int k, int *x, int *y)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    *x = r.x + r.w / 2;
    *y = UI_BAND_H + r.y + r.h / 2;
}

/** @brief A tap on a part. */
static inline void tap_part(srvn_part_t p, int k)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    tap(x, y);
    ui_router_tick(DT);
}

/** @brief A 2s hold on a part with contact @p id. */
static inline void hold_part(srvn_part_t p, int k, uint8_t id)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, id);
    for (int i = 0; i < 130; ++i) {
        ui_router_tick(DT);
    }
    touch(x, y, TOUCH_EVENT_UP, id);
    ui_router_tick(DT);
}

/** @brief Whether the alert band holds @p t. */
static inline bool alert_has(const char *t)
{
    return ui_router_alert() != NULL && strstr(ui_router_alert(), t) != NULL;
}

/** @brief A tap on the home tag. */
static inline void home(void)
{
    const gfx_rect_t r = ui_home_tag_rect(ui_router_title(ui_router_current()));
    tap(r.x + r.w / 2, r.y + r.h / 2);
    ui_router_tick(DT);
}

/** @brief Every request the screen queued, dropped. */
static inline void drain(void)
{
    while (srvn_screen_take(NULL)) {
    }
}

/** @brief SERVO NODE's TEST tab on top with the model's node. */
static inline void open_tab(void)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set(SET_LOG_USER, 0.0f);
    sim_init();
    slots();
    tab_view();
    ui_router_goto(SCREEN_SERVO_NODE);
    ui_router_tick(DT);
    ui_router_set_alert(NULL);
    tap_part(SRVN_P_TAB, SRVN_TAB_TEST);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_TEST);
    drain();
}
