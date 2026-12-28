/**
 * @file
 * @brief SERVO NODE through the router for its suites (test_srvn_screen.c,
 *        test_srvn_off.c): a node's view, the screen opened from the hub,
 *        taps and holds on its parts, and the requests it hands out.  Only
 *        static inline helpers.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "nav_rig.h"
#include "srvn_push.h"

#include "link_pages_power.h"
#include "srvn_screen.h"
#include "srvn_model.h"
#include "ui_text.h"
#include "../../shared/ui/servo/servo_screen_test.h"
#include "../../shared/ui/servo_node/srvn_int.h"
#include "../../shared/ui/servo_node/srvn_screen_test.h"

/** @brief A frame at 60 frames a second. */
#define DT (1.0f / 60.0f)

/** @brief The node's view: linked, the stream fresh, SAFE, accepted.
 *  @param v Receives it.  @param rail The rail on. */
static inline void node(srv_view_t *v, bool rail)
{
    memset(v, 0, sizeof(*v));
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->win_fresh = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->pw_fresh = true;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->w.have_win = true;
    v->f.arm = RCNODE_SRV_SAFE;
    v->f.flags = RCNODE_SF_ACCEPTED | RCNODE_SF_IOMCU | (rail ? RCNODE_SF_RAIL : 0u);
    v->f.fitted = 0x01FFu;
    v->f.port_on = rail ? 0x0001u : 0u;
    v->pw.state = rail ? LINK_PW_STATE_RUN : LINK_PW_STATE_OFF;
    v->pw.set_mv = 5000u;
    v->w.win.flags = RCNODE_SWF_PASS;
    v->w.win.active = 0x0007u;
}

/** @brief Drop every request queued. */
static inline void drain(void)
{
    while (srvn_screen_take(NULL)) {
    }
}

/** @brief SERVO NODE on top from the hub's tile, with view @p v. */
static inline void open(const srv_view_t *v)
{
    settings_set_store(NULL);
    settings_init();
    fresh();
    to_overview();
    settings_set(SET_SNODE_EN, 1.0f);
    settings_set_text(SET_TEXT_SNODE_ADDR, "D4:F9:8D:12:5B:20 P");
    settings_set_text(SET_TEXT_SNODE_NAME, "rcbench-srv-5B20");
    srvn_screen_set_view(v, 1000u);
    ui_router_goto(SCREEN_SERVO);
    const gfx_rect_t r = servo_hub_tile_rect(SERVO_HUB_NODE_TILE);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
    ui_router_tick(DT);
    ui_router_set_alert(NULL);
    drain();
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

/** @brief Press a part with contact @p id for @p s seconds; release when
 *         @p up. */
static inline void hold(srvn_part_t p, int k, float s, uint8_t id, bool up)
{
    int x = 0, y = 0;
    center(p, k, &x, &y);
    touch(x, y, TOUCH_EVENT_DOWN, id);
    for (int i = 0; i < (int)(s * 60.0f + 0.5f); ++i) {
        ui_router_tick(DT);
    }
    if (up) {
        touch(x, y, TOUCH_EVENT_UP, id);
        ui_router_tick(DT);
    }
}

/** @brief The next request, kind NONE for none. */
static inline srvn_req_t next(void)
{
    srvn_req_t r = { 0u, 0u, 0u, 0u };
    (void)srvn_screen_take(&r);
    return r;
}
