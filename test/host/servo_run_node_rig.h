/**
 * @file servo_run_node_rig.h
 * @brief A caller of servo_run.h on a servo node port: the configurations,
 *        the start by the caller's hold and the node's card, and the bench
 *        after a run, judged by the node's IOmcu (node_run_rig.h,
 *        servo_run_rig.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "node_run_rig.h"
#include "servo_run_rig.h"

#include "servo_active.h"
#include "servo_rudder_auto.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief S@p k with a servo, the person on another target, the caller in
 *         front.  @param bound the port's pin is a PROG PORT */
static inline void caller_up(unsigned k, bool bound)
{
    run_fresh(k);
    run.turned = true;          /* along the hinge on Y, as cfg_of() says */
    if (bound) {
        CHECK_EQ(run_bind_port(k), OUTPUTS_OK);
    }
    run_up(SERVO_FN_RAUTO);
    servo_screen_set_node_axis((uint8_t)settings_get_int(SET_NOD_AXIS),
                               settings_get_int(SET_NOD_SIGN) == 1);
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_AS5600);
    go(SERVO_FN_HUB);
    run_probe_mark();
    CHECK(servo_active_set("OWN_ONE-00001", SERVO_ACTIVE_PICK, false));
    scr->leave();
    run_for(1000u);
    hl_fresh();
    scr = &hl_screen;
    run_for(200u);
    run_probe(&person);
}

/** @brief A configuration of @p kind for S@p k with the angle node. */
static inline servo_run_cfg_t cfg_of(servo_run_kind_t kind, unsigned k)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = kind;
    c.node = true;
    c.port = (uint8_t)k;
    snprintf(c.servo_id, sizeof(c.servo_id), "KST_X10-0000A");
    if (kind == SERVO_RUN_RAUTO) {
        c.goal_deg[0] = c.goal_deg[1] = 20.0f;
        c.reserve_pct = 10u;
        c.tol_deg = 0.5f;
    }
    c.angle = (servo_run_angle_t){ true, (uint8_t)SERVO_ANGLE_NODE, 1u,
                                   true };
    c.profile = (servo_run_profile_t){ true, 0u, 1000u, 1500u, 2000u, 50u };
    return c;
}

/** @brief started() asks after the first move. */
static bool asks_move;

/** @brief @p kind started on S@p k by the caller's hold and the node's
 *         card; whether it goes. */
static inline bool started(servo_run_kind_t kind, unsigned k)
{
    caller_up(k, true);
    servo_run_cfg_t c = cfg_of(kind, k);
    c.ask_move = asks_move;
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    run_for(300u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(hl_lists(TR(RA_NO_ZERO)));
        CHECK(servo_run_zero());
    }
    CHECK_EQ(hl_refusals(true), 0);
    hl_press(false);
    run_for(2300u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 100 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        run_for(100u);
    }
    return hl_state() == SERVO_RUN_ST_RUNNING;
}

/** @brief The bench after a run: SAFE and the pin quiet, no pulse beside a
 *         frame and none on another port. */
static inline void quiet(unsigned k)
{
    CHECK_EQ(nio_pulse_us(k), 0u);
    CHECK(!outputs_driving(&nio.bank));
    CHECK_EQ(ble_session()->st, SNL_IDLE);
    CHECK_EQ(run.clash, 0u);
    CHECK_EQ(run.other, 0u);
}

/** @brief The configuration released and the person's values back. */
static inline void given_back(void)
{
    servo_run_release();
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        run_for(100u);
    }
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
}
