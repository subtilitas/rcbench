/**
 * @file
 * @brief SERVO NODE's TEST views for tools/render_ui.py (render_srvn.h).
 *
 * The node is a rsn9 on board 4, protocol 4.47, S1 to S9 each with a
 * switch and a SERVO PWM slot of 1000 to 2000us; S4 has a BEC.  A model of
 * the node takes the tab's requests between views: SOURCE, the set point,
 * ARM (its card held after 400ms), the rail (at its set point 200ms after
 * ON), the ports, the stall rule.  Each servo draws 20mA at rest, 300mA
 * for 3 windows after a new command and 40mA at its end; S2 draws 70mA
 * at rest.  IDLE CURRENT is 0.05A, the steps 4.80V and 6.00V, BROWN-OUT
 * off, SETTLE 100ms.
 *
 * - snode-test: TEST, SAFE, the rail off: READY, the default channels.
 * - snode-test-list: the CHANNELS list open, S4 picked (its BEC
 *   refuses START), S7 not.
 * - snode-test-run: a run at 4.80V, S3 moving ONE BY ONE.
 * - snode-test-prep: START held, the sources and the set point asked; the
 *   guide help-servo-node-test-run stands on it.
 * - snode-test-done: the run complete: S2 FAIL on its idle current.
 * - snode-test-steps: after it, S2's figures per step.
 *
 * SPDX-License-Identifier: MIT
 */
#include "render_srvn.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_outputs.h"
#include "link_pages_power.h"
#include "link_version.h"
#include "rio.h"
#include "servo_node_drive.h"
#include "settings.h"
#include "srvn_push.h"
#include "srvn_screen.h"
#include "ui_layout.h"
#include "ui_screen.h"

/** @brief The model: the node's view and what it took. */
static struct {
    srv_view_t v;
    uint32_t   now;
    uint16_t   num;
    uint16_t   cmd[RCNODE_SRV_CH];
    uint8_t    since[RCNODE_SRV_CH];
    bool       arm;
    uint32_t   arm_ms;
    bool       rail;
    uint32_t   rail_ms;
    bool       safe;
} m;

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

/** @brief A 2s hold on a part. */
static void hold(srvn_part_t p, int k)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 1, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(r.y + r.h / 2 + UI_BAND_H),
                                   .strength = 40 } };
    ui_router_event(&e);
    for (int i = 0; i < 130; ++i) {
        ui_router_tick(1.0f / 60.0f);
    }
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
}

/** @brief The tunnel's snapshot: a SERVO PWM slot on each of S1 to S9. */
static void slots(void)
{
    static rio_snap_t snap;
    static const uint8_t k_gpio[RCNODE_SRV_CH] = { 20, 16, 18, 24, 22, 26, 28, 30, 32 };
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.at_ms = m.now;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        uint16_t *o = &snap.out[k * LINK_OS_STRIDE];
        o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        o[LINK_OS_PIN] = k_gpio[k];
        o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        o[LINK_OS_RATE_HZ] = 50u;
        uint16_t *c = &snap.cfg[k * LINK_CC_STRIDE];
        c[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
        c[LINK_CC_MIN_US] = 1000u;
        c[LINK_CC_MAX_US] = 2000u;
    }
    servo_node_drive_set_snap(&snap, m.now);
}

/** @brief The tab's requests and commands into the model. */
static void take(void)
{
    srv_view_t *v = &m.v;
    srvn_req_t r;
    while (srvn_screen_take(&r)) {
        switch (r.kind) {
        case SRVN_REQ_SOURCE:
            for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
                if ((r.a & (1u << k)) != 0u) {
                    v->w.win.src = (v->w.win.src & ~(3u << (2u * k)))
                                   | ((uint32_t)r.on << (2u * k));
                }
            }
            break;
        case SRVN_REQ_SETMV: v->pw.set_mv = r.a; break;
        case SRVN_REQ_ARM_RUN: m.arm = true; m.arm_ms = m.now; break;
        case SRVN_REQ_SAFE:  m.arm = false; m.safe = true; break;
        case SRVN_REQ_RAIL:  m.rail = r.on != 0u; m.rail_ms = m.now; break;
        case SRVN_REQ_PORT:
            v->f.port_on = r.on != 0u ? (uint16_t)(v->f.port_on | r.a)
                                      : (uint16_t)(v->f.port_on & ~r.a);
            break;
        case SRVN_REQ_STALL:
            v->w.win.op = RCNODE_OP_SRV_STALL;
            v->w.win.op_res = RCNODE_SOR_TAKEN;
            v->w.win.op_why = 0u;
            ++v->w.win.op_seq;
            break;
        default:
            break;
        }
    }
    uint16_t cmd[RCNODE_SRV_CH];
    if (srvn_screen_take_cmd(cmd)) {
        for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
            if (cmd[k] != m.cmd[k]) {
                m.since[k] = 0u;
            }
        }
        memcpy(m.cmd, cmd, sizeof(m.cmd));
    }
}

/** @brief 50ms of the model: its state, a window, the view handed in. */
static void tick(void)
{
    srv_view_t *v = &m.v;
    m.now += 50u;
    take();
    if (m.safe) {
        m.safe = false;
        v->f.arm = RCNODE_SRV_SAFE;
    } else if (m.arm) {
        v->f.arm = m.now - m.arm_ms >= 400u ? RCNODE_SRV_ARMED : RCNODE_SRV_ARM_ASK;
    }
    const bool on = m.rail && m.now - m.rail_ms >= 200u;
    v->pw.state = on ? LINK_PW_STATE_RUN : m.rail ? 2u : LINK_PW_STATE_OFF;
    v->f.flags = (uint16_t)((v->f.flags & ~RCNODE_SF_RAIL) | (on ? RCNODE_SF_RAIL : 0u));
    v->f.rail_mv = on ? (uint16_t)(v->pw.set_mv + 10u) : 0u;
    if (!m.rail) {
        v->f.port_on = 0u;
    }
    rcnode_srv_win_t w = v->w.win;
    w.num = m.num++;
    w.state = v->f.arm;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        const bool pw = on && (v->f.port_on & (1u << k)) != 0u;
        const bool end = m.cmd[k] != RCNODE_CMD_NONE && m.cmd[k] != RCNODE_CMD_MAX / 2u;
        int16_t ma = (int16_t)(k == 1u ? 70 : end ? 40 : 20);
        if (m.since[k] < 3u) {
            ma = (int16_t)(300 + 20 * (int)k);
        }
        if (m.since[k] < 255u) {
            ++m.since[k];
        }
        w.ch[k].mean_ma = pw ? ma : 0;
        w.ch[k].max_ma = pw ? (int16_t)(ma + 25) : 0;
        w.ch[k].mean_mv = pw ? (uint16_t)(v->f.rail_mv - 60u - 15u * k) : 0u;
        w.ch[k].in_us = 0u;
        w.ch[k].out_us = pw && m.cmd[k] != RCNODE_CMD_NONE ? (uint16_t)(1000u + m.cmd[k]) : 0u;
    }
    srvn_push(v, &w, m.now);
    v->win_fresh = true;
    srvn_screen_set_view(v, m.now);
    ui_router_tick(1.0f / 60.0f);
}

/** @brief The node SAFE, the rail off, streaming. */
static void model(void)
{
    memset(&m, 0, sizeof(m));
    m.now = 600000u;
    m.num = 5000u;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        m.cmd[k] = RCNODE_CMD_NONE;
        m.since[k] = 10u;
    }
    srv_view_t *v = &m.v;
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->alive = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->win_steps = 1u;
    v->pw_st = (uint8_t)SRV_WINS_ON;
    v->pw_fresh = true;
    v->w.have_win = true;
    v->w.per_s = 20u;
    v->w.since_ms = 1000u;
    v->f.panel = RCNODE_SRV_LINKED;
    v->f.arm = RCNODE_SRV_SAFE;
    v->f.flags = RCNODE_SF_BEAT | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    v->f.board = 4u;
    v->f.minor = LINK_PROTOCOL_MINOR;
    v->f.fitted = 0x01FFu;
    v->f.vin_mv = 14950u;
    v->pw.set_mv = 6000u;
    v->pw.bec = 0x0008u;
    v->pw.check = 0x01FFu | LINK_PW_CK_CHECKED | LINK_PW_CK_TESTED;
    v->w.win.flags = RCNODE_SWF_SENSE | RCNODE_SWF_PASS | RCNODE_SWF_IOMCU;
    v->w.win.src = 0x15555u;
    v->w.win.active = 0x01FFu;
    v->w.win.have_i = 0x01FFu;
    v->w.win.have_v = 0x01FFu;
    (void)snprintf(v->bound_name, sizeof(v->bound_name), "rcbench-srv-5B20");
}

void render_srvn_test_pose(const char *view)
{
    settings_set(SET_LOG_USER, 0.0f);
    settings_set(SET_SERVO_BROWNOUT, 0.0f);
    settings_set(SET_SERVO_SETTLE_MS, 100.0f);
    settings_set(SET_SERVO_IDLE_MAX, 0.05f);
    settings_set_text(SET_TEXT_DUT_NAME, "AILERON L");
    model();
    slots();
    for (int i = 0; i < 4; ++i) {
        tick();
    }
    tap(SRVN_P_TAB, SRVN_TAB_TEST);
    if (strcmp(view, "snode-test") == 0) {
        tick();
        return;
    }
    if (strcmp(view, "snode-test-list") == 0) {
        tap(SRVN_P_T_CHANS, 0);
        tap(SRVN_P_T_LIST, 3);     /* S4 in: its BEC refuses START */
        tap(SRVN_P_T_LIST, 6);     /* S7 out */
        tick();
        return;
    }
    tap(SRVN_P_T_CHANS, 0);
    for (int k = 5; k < (int)RCNODE_SRV_CH; ++k) {
        tap(SRVN_P_T_LIST, k);     /* S6 to S9 out: S1 to S3 and S5 run */
    }
    tap(SRVN_P_T_LIST, 0);
    tap(SRVN_P_T_LIST, 0);
    tap(SRVN_P_T_RUN, 0);          /* a press off the list closes it */
    ui_router_set_alert(NULL);
    hold(SRVN_P_T_RUN, 0);
    if (strcmp(view, "snode-test-prep") == 0) {
        return;                    /* STOP TEST, the node not asked yet */
    }
    for (int i = 0; i < 2400 && srvn_screen_test_busy(); ++i) {
        tick();
        if (strcmp(view, "snode-test-run") == 0 && m.v.f.arm == RCNODE_SRV_ARMED
            && m.since[2] == 1u && m.cmd[2] != RCNODE_CMD_MAX / 2u) {
            return;                /* S3 just commanded to its end */
        }
        const char *text = NULL;
        while (srvn_screen_test_peek(&text) != 0u) {
            srvn_screen_test_pop();
        }
    }
    for (int i = 0; i < 4; ++i) {
        tick();
    }
    ui_router_set_alert(NULL);
    if (strcmp(view, "snode-test-steps") == 0) {
        tap(SRVN_P_T_ROW, 1);
    }
}
