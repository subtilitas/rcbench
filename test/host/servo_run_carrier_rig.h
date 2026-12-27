/**
 * @file servo_run_carrier_rig.h
 * @brief A caller of servo_run.h on the rbmod carrier's PROG PORT 1 from
 *        SAFE with PORT PWM and the ports' 5V off: the configurations, the
 *        start by the caller's hold and what stands 10s after an end
 *        (prog5v_page_rig.h, servo_run_rig.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "link_pages_kst.h"
#include "prog5v_page_rig.h"
#include "servo_run_rig.h"

#include "servo_node_target.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief The carrier SAFE with everything off, the caller in front. */
static inline void caller_up(void)
{
    p5_bench(SCREEN_SERVO);
    settings_set(SET_SERVO_PORT_PWM, 0.0f);
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_INA_W(0), (float)SENS_W_PORT_1);
    settings_set(SET_LOG_USER, 1.0f);
    run_probe_mark();
    p5_goto(SCREEN_OVERVIEW);
    p5_ms(300u);
    hl_fresh();
    scr = &hl_screen;
    p5_ms(100u);
    g_p5_rises = 0u;
    ra.arms = 0u;
    run_probe(&person);
}

/** @brief A configuration of @p kind for PROG PORT 1. */
static inline servo_run_cfg_t cfg_of(servo_run_kind_t kind)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = kind;
    c.port = 1u + RIG_PORT;
    if (kind == SERVO_RUN_RAUTO) {
        c.goal_deg[0] = c.goal_deg[1] = 20.0f;
        c.reserve_pct = 10u;
        c.tol_deg = 0.5f;
    }
    c.angle = (servo_run_angle_t){ true, (uint8_t)SERVO_ANGLE_AS5600, 0u,
                                   false };
    c.profile = (servo_run_profile_t){ true, 0u, 800u, 1500u, 2200u, 50u };
    return c;
}

/** @brief @p kind in force on the carrier. */
static inline void in_force(servo_run_kind_t kind)
{
    caller_up();
    const servo_run_cfg_t c = cfg_of(kind);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    p5_ms(300u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(servo_run_zero());
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief The caller's hold and the steps; whether the run goes. */
static inline bool started(servo_run_kind_t kind)
{
    in_force(kind);
    hl_press(false);
    p5_ms(2060u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 200 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        p5_ms(20u);
    }
    return hl_state() == SERVO_RUN_ST_RUNNING;
}

/** @brief After an end: 10s later the 5V is off, the port in PWM, and a
 *         released configuration back with a new one taken. */
static inline void off_for_good(servo_run_kind_t kind, unsigned at)
{
    p5_ms(1000u);
    const unsigned rises = g_p5_rises;
    p5_ms(9000u);
    if (g_p5_page.drive || g_p5_rises != rises || ra.armed
        || kst_port_state(&g_rig.port) != LINK_KST_PWM) {
        T_FAIL("kind %d stopped at %ums: 5V %d, %u ONs after, armed %d, "
               "port %d", (int)kind, at, g_p5_page.drive,
               g_p5_rises - rises, ra.armed,
               (int)kst_port_state(&g_rig.port));
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    servo_run_release();
    p5_ms(1000u);
    if (servo_run_own()) {
        T_FAIL("kind %d stopped at %ums: not released", (int)kind, at);
    }
    CHECK(servo_arm_refusal() == NULL);
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
    const servo_run_cfg_t c = cfg_of(kind);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    servo_run_release();
    p5_ms(500u);
}
