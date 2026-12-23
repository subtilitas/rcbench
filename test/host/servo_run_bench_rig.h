/**
 * @file servo_run_bench_rig.h
 * @brief A caller of servo_run.h on the bench's own port: the modelled KST
 *        servo of servo_rauto_kst_rig.h, a configuration for each run, the
 *        caller's hold, and the person's values photographed before it and
 *        compared after it.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "servo_rauto_kst_rig.h"
#include "servo_run_rig.h"

#include "servo_active.h"
#include "servo_node_target.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief The bench SAFE, the caller in front of it, the person's values
 *         marked and photographed. */
static inline void caller_up(void)
{
    ra_setup(true, true);
    settings_set(SET_LOG_USER, 1.0f);
    settings_set(SET_SERVO_TARGET, 0.0f);
    settings_set(SET_INA_W(0), (float)SENS_W_PORT_1);
    go(SERVO_FN_HUB);
    run_probe_mark();
    CHECK(servo_active_set("OWN_ONE-00001", SERVO_ACTIVE_PICK, false));
    ra.armed = false;
    servo_screen_set_armed(false);
    ra_ms(200u);
    scr->leave();
    ra_ms(200u);
    hl_fresh();
    scr = &hl_screen;
    ra.disarms = ra.arms = ra.offs = 0u;
    run_probe(&person);
}

/** @brief LIMIT RUN is to program (SEARCH+PROG). */
static bool to_program;

/** @brief A configuration of @p kind for the rig's port. */
static inline servo_run_cfg_t cfg_of(servo_run_kind_t kind)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = kind;
    c.port = 1u + RIG_PORT;
    snprintf(c.servo_id, sizeof(c.servo_id), "KST_X10-0000A");
    c.supply_mv = 5000u;
    if (kind == SERVO_RUN_RAUTO) {
        c.goal_deg[0] = 18.3f;
        c.goal_deg[1] = 21.7f;
        c.reserve_pct = 10u;
        c.tol_deg = 0.5f;
        c.length_mm = 40.0f;
    }
    c.angle = (servo_run_angle_t){ true, (uint8_t)SERVO_ANGLE_AS5600, 0u,
                                   false };
    /* LIMIT RUN searches inside PULSE MIN and MAX, which have to hold the
     * servo's own pulses. */
    c.profile = (servo_run_profile_t){ true, 0u, 1000u, 1500u, 2000u, 50u };
    if (kind == SERVO_RUN_LIMIT) {
        c.program = to_program;
        c.profile.min_us = 800u;
        c.profile.max_us = 2200u;
    }
    return c;
}

/** @brief @p kind in force and ready: the zero taken. */
static inline void in_force(servo_run_kind_t kind)
{
    caller_up();
    const servo_run_cfg_t c = cfg_of(kind);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    CHECK(servo_run_own());
    ra_ms(200u);
    if (kind == SERVO_RUN_RAUTO) {
        CHECK(hl_lists(TR(RA_NO_ZERO)));
        CHECK(servo_run_zero());
        ra_ms(100u);
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/** @brief The caller's 2s hold, then the steps to the run; whether it
 *         goes. */
static inline bool started(servo_run_kind_t kind)
{
    in_force(kind);
    hl_press(false);
    ra_ms(2100u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    for (int i = 0; i < 400 && hl_state() == SERVO_RUN_ST_STEPS; ++i) {
        ra_ms(20u);
    }
    return hl_state() == SERVO_RUN_ST_RUNNING;
}

/** @brief To the end of the run and of its files; 600s at most. */
static inline void to_done(void)
{
    for (int i = 0; i < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        ra_ms(100u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
}

/** @brief Every output off, the bench SAFE and the port let go. */
static inline void all_off(void)
{
    CHECK(!ra.armed);
    CHECK(!g_rig.sup_on);
    CHECK_EQ(ra.cmd, 1500u);
    CHECK(!servo_screen_rauto_running());
    CHECK(!servo_screen_limit_running());
    CHECK(!svs_seq_busy());
}

/**
 * @brief The configuration released and the person's values back.
 * @param on the supply stays on: the person switched it on, and no run did
 *           anything with it
 */
static inline void given_back_from(bool on)
{
    servo_run_release();
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        ra_ms(50u);
    }
    CHECK(!servo_run_own());
    run_probe_t is;
    run_probe(&is);
    CHECK(run_probe_same(&person, &is));
    if (on) {
        CHECK(g_rig.sup_on);
        CHECK(!ra.armed);
        return;
    }
    all_off();
}

/** @brief given_back_from() after a run: every output off. */
static inline void given_back(void)
{
    given_back_from(false);
}
