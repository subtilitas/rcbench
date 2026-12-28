/**
 * @file
 * @brief SERVO NODE's BUS views for tools/render_ui.py (render_srvn.h).
 *
 * The node is a rsn9 on board 4, protocol 4.47, its rail on at 5.00V,
 * S3's port on.  The tunnel's snapshot binds a programming port to S1 to
 * S4's pins, a SERVO PWM slot of 1000 to 2000us at 50Hz to S5 (its source
 * PASS-THROUGH), bidirectional DShot600 to S6; S8 has a BEC at 5.12V.
 * The KST and HITEC programmers are idle.
 *
 * - snode-bus: BUS, SAFE, S3 selected.
 * - snode-bus-ask: READ ALL 9 tapped with S3 on: the question first.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_srvn.h"

#include <stdio.h>
#include <string.h>

#include "hitec_panel.h"
#include "kst_panel.h"
#include "link_pages_identity.h"
#include "link_pages_kst.h"
#include "link_pages_outputs.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_version.h"
#include "rio.h"
#include "settings.h"
#include "srvn_bus.h"
#include "srvn_push.h"
#include "srvn_screen.h"
#include "ui_layout.h"
#include "ui_screen.h"

/** @brief Board 4's GPIO of S1 to S9. */
static const uint8_t k_gpio[RCNODE_SRV_CH] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };

/** @brief A tap of contact 1 at the center of a part. */
static void tap(srvn_part_t p, int k)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(r.y + r.h / 2 + UI_BAND_H),
                                   .strength = 40 } };
    ui_router_event(&e);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/** @brief The tunnel's snapshot.  @param now The clock. */
static void snap(uint32_t now)
{
    static rio_snap_t s;
    memset(&s, 0, sizeof(s));
    s.complete = true;
    s.have_out = s.have_cfg = s.have_prog = s.have_id = true;
    s.at_ms = now;
    s.id[LINK_ID_PROTOCOL_MINOR] = 47u;
    s.prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (unsigned p = 0; p < LINK_PG_PORTS_MAX; ++p) {
        s.prog[LINK_PG_REG(p, LINK_PG_PIN)] = k_gpio[p];
    }
    uint16_t *o = &s.out[0];
    o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = k_gpio[4];
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    s.cfg[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    s.cfg[LINK_CC_MIN_US] = 1000u;
    s.cfg[LINK_CC_MAX_US] = 2000u;
    o = &s.out[LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT_BIDIR;
    o[LINK_OS_PIN] = k_gpio[5];
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(1, 1u);
    o[LINK_OS_RATE_HZ] = 600u;
    srvn_bus_set_snap(&s, now);
}

void render_srvn_bus_pose(const char *view)
{
    static srv_view_t v;
    memset(&v, 0, sizeof(v));
    uint32_t now = 700000u;
    v.link = (uint8_t)SRV_LINK_UP;
    v.fresh = true;
    v.alive = true;
    v.win_st = (uint8_t)SRV_WINS_ON;
    v.win_steps = 1u;
    v.pw_st = (uint8_t)SRV_WINS_ON;
    v.pw_fresh = true;
    v.w.have_win = true;
    v.w.per_s = 20u;
    v.w.since_ms = 1000u;
    v.f.panel = RCNODE_SRV_LINKED;
    v.f.arm = RCNODE_SRV_SAFE;
    v.f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED | RCNODE_SF_RAIL;
    v.f.board = 4u;
    v.f.minor = LINK_PROTOCOL_MINOR;
    v.f.fitted = 0x01FFu;
    v.f.port_on = 0x0004u;
    v.f.rail_mv = 5010u;
    v.f.vin_mv = 14950u;
    v.pw.set_mv = 5000u;
    v.pw.state = LINK_PW_STATE_RUN;
    v.pw.bec = 0x0080u;
    v.pw.check = 0x01FFu | LINK_PW_CK_CHECKED | LINK_PW_CK_TESTED;
    if (strcmp(view, "snode-bus-off") == 0) {
        v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
        v.f.port_on = 0u;
        v.f.rail_mv = 0u;
        v.pw.state = LINK_PW_STATE_OFF;
    }
    v.w.win.flags = RCNODE_SWF_SENSE | RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    v.w.win.src = 0x15555u;
    v.w.win.active = 0x01FFu;
    v.w.win.have_i = 0x0084u;
    v.w.win.have_v = 0x0084u;
    (void)snprintf(v.bound_name, sizeof(v.bound_name), "rcbench-srv-5B20");
    snap(now);
    /* The KST and HITEC programmers idle, their ports in PWM. */
    kst_prog_feed_t kf;
    memset(&kf, 0, sizeof(kf));
    kf.rd.phase = KST_LINK_READY;
    kf.rd.known = true;
    kf.rd.port = LINK_KST_PWM;
    kst_panel_feed(&kf);
    hitec_prog_feed_t hf;
    memset(&hf, 0, sizeof(hf));
    hf.rd.phase = HITEC_LINK_READY;
    hf.rd.known = true;
    hitec_panel_feed(&hf);
    for (int i = 0; i < 4; ++i) {
        now += 50u;
        rcnode_srv_win_t w = v.w.win;
        w.num = (uint16_t)(6000 + i);
        w.ch[2].mean_ma = 110;
        w.ch[2].mean_mv = 4990u;
        w.ch[7].mean_mv = 5120u;
        srvn_push(&v, &w, now);
        v.win_fresh = true;
        srvn_screen_set_view(&v, now);
        ui_router_tick(1.0f / 60.0f);
    }
    tap(SRVN_P_TAB, SRVN_TAB_BUS);
    tap(SRVN_P_B_ROW, 2);
    if (strcmp(view, "snode-bus-ask") == 0) {
        tap(SRVN_P_B_READ, 0);
    }
    srvn_screen_set_view(&v, now);
    ui_router_tick(1.0f / 60.0f);
}
