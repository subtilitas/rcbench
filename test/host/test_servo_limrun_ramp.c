/*
 * The limit run's moves by the ramp (servo_ramp.h).
 *
 * Under test, on the rig of servo_limrun_rig.h: no pulse of a whole run lies
 * more than 25us from the one before; a FOUND, FREE and PASS run returns to
 * PULSE CENTER before its release, a FAIL and an abort end the pulse where
 * it stands with SAFE asked in the same step; a STOP, an error and the
 * bench out of ARMED in the middle of a ramp send nothing after; a step
 * that comes late; the start from a pulse held off the center and from one
 * not known; what the search finds does not depend on the ramp.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

/* The largest step between two pulses: 50ms at 0.5us a ms. */
#define STEP_MAX 25

/* Runs to the end, every pulse against the one before; an ARM puts the
 * pulse at PULSE CENTER. */
static void run_checked(void)
{
    uint16_t last = g.cmd;
    unsigned arms = g.arms;
    for (uint32_t k = 0; k < RUN_MS && servo_limrun_running(&g.run); ++k) {
        tick();
        if (g.arms != arms) {
            arms = g.arms;
            CHECK_EQ(last, CENTER);     /* where the session left it */
        }
        CHECK(abs((int)g.cmd - (int)last) <= STEP_MAX);
        last = g.cmd;
    }
    CHECK(!servo_limrun_running(&g.run));
}

/* A search on the PWM pin at the return from its low end, @p ms into the
 * ramp. */
static bool in_ramp(uint32_t ms)
{
    rig_init(0u, false);
    rig_pin();
    g.cfg.from_us = CENTER;
    if (!start()) {
        return false;
    }
    while (servo_limrun_running(&g.run) && g.run.side != SERVO_LIMRUN_HI) {
        tick();
    }
    idle_for(ms);
    return servo_limrun_running(&g.run) && servo_ramp_moving(&g.run.ramp)
           && g.cmd != CENTER;
}

TEST_CASE(no_move_of_a_run_is_a_jump)
{
    /* Programmed: searches, sessions, probe and check. */
    for (int rev = 0; rev < 2; ++rev) {
        rig_init(rev ? 0u - 60000u : 0u, rev != 0);
        g.cfg.from_us = CENTER;
        CHECK(start());
        run_checked();
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
        CHECK_EQ(g.cmd, CENTER);
        CHECK_EQ(g.disarms, g.run.sessions);
    }
    /* On the PWM pin, search only. */
    rig_init(0u, false);
    rig_pin();
    g.cfg.from_us = CENTER;
    CHECK(start());
    run_checked();
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    CHECK(g.run.first[0].bound && g.run.first[1].bound);
    CHECK_EQ(g.cmd, CENTER);
    CHECK_EQ(g.offs, 0u);
}

TEST_CASE(a_run_that_found_returns_before_it_lets_go)
{
    rig_init(0u, false);
    rig_pin();
    g.cfg.from_us = CENTER;
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_RETURN, RUN_MS));
    CHECK_EQ(g.releases, 0u);
    CHECK(servo_ramp_moving(&g.run.ramp));
    CHECK(g.cmd > CENTER + 200u);
    CHECK(!servo_limrun_switching(&g.run));
    to_arrived();
    CHECK_EQ(g.cmd, CENTER);
    CHECK_EQ(g.releases, 0u);
    const uint32_t at = g.now;
    run_for(1000u);
    CHECK_EQ(g.releases, 1u);
    CHECK_EQ(g.run.end_ms - at, SERVO_RAMP_HOLD_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);

    /* A guard on the way back still ends it: ABORTED, SAFE, output off. */
    for (int k = 0; k < 4; ++k) {
        rig_init(0u, false);
        rig_pin();
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_RETURN, RUN_MS));
        idle_for(100u);
        const uint16_t cmd = g.cmd;
        if (k == 0) {
            g.extra_ma = 3000;
        } else if (k == 1) {
            g.windows = false;
        } else if (k == 2) {
            g.rail_mv = 2000u;
        } else {
            g.live = false;
        }
        run_for(400u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
        CHECK_EQ(g.disarms, 1u);
        CHECK_EQ(g.offs, 1u);
        CHECK(g.cmd < cmd || k >= 2);
        CHECK(g.cmd > CENTER);          /* it ended on the way */
        const uint16_t end = g.cmd;
        idle_for(2000u);
        CHECK_EQ(g.cmd, end);
    }
}

TEST_CASE(a_stop_and_an_error_in_a_ramp_end_the_pulse_at_once)
{
    static const servo_test_abort_t k_why[] = {
        SERVO_TEST_AB_STOP,  SERVO_TEST_AB_OPERATOR, SERVO_TEST_AB_LINK,
        SERVO_TEST_AB_TOUCH, SERVO_TEST_AB_TRIPPED,  SERVO_TEST_AB_SNODE_LOST,
    };
    for (size_t i = 0; i < sizeof(k_why) / sizeof(k_why[0]); ++i) {
        CHECK(in_ramp(200u));
        const uint16_t cmd = g.cmd;
        servo_limrun_abort(&g.run, k_why[i], g.now);
        servo_limrun_do_t d;
        servo_limrun_in_t in;
        memset(&in, 0, sizeof(in));
        in.live = true;
        servo_limrun_step(&g.run, g.now + 50u, &in, &d);
        CHECK(d.off && d.release && d.disarm);
        CHECK(!d.command);
        take(&d);
        idle_for(3000u);
        CHECK_EQ(g.cmd, cmd);
        CHECK(!g.live);
        CHECK_EQ(g.arms, 0u);
    }
    /* The bench out of ARMED, as after a lost link: the same step ends it. */
    CHECK(in_ramp(200u));
    const uint16_t cmd = g.cmd;
    g.live = false;
    idle_for(3000u);
    CHECK_EQ(g.run.test_why, SERVO_TEST_AB_DISARMED);
    CHECK_EQ(g.cmd, cmd);
    CHECK_EQ(g.offs, 1u);
    /* On the way to a session as well. */
    rig_init(0u, false);
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_SEARCH, RUN_MS));
    CHECK(run_to(SERVO_LIMRUN_PH_SAFE, RUN_MS));
    idle_for(100u);
    CHECK(servo_ramp_moving(&g.run.ramp));
    const uint16_t there = g.cmd;
    const unsigned connects = g.connects;
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
    idle_for(3000u);
    CHECK_EQ(g.cmd, there);
    CHECK(!g.live);
    CHECK_EQ(g.connects, connects);
}

TEST_CASE(a_failed_run_ends_the_pulse_where_it_stands)
{
    /* A square-law servo: an end still binds at the check. */
    rig_init(0u, false);
    g.square = true;
    CHECK(start());
    run_for(RUN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FAIL);
    CHECK_EQ(g.releases, 1u);
    CHECK_EQ(g.disarms, g.run.sessions + 1u);
    CHECK(g.cmd != CENTER);
    idle_for(500u);
    CHECK(!g.live);
}

TEST_CASE(the_center_is_held_from_the_ramps_end)
{
    CHECK(in_ramp(100u));
    CHECK_EQ(g.run.lf.baseline_steps, 0u);
    to_arrived();
    CHECK_EQ(g.cmd, CENTER);
    const uint32_t at = g.now;
    CHECK_EQ(g.run.search_ms, at);
    while (!g.run.lf.started) {
        tick();
    }
    /* The finder's first window RETURN_MS after, on the 50ms grid. */
    CHECK(g.now - at >= SERVO_LIMRUN_RETURN_MS);
    CHECK(g.now - at <= SERVO_LIMRUN_RETURN_MS + SERVO_TEST_WIN_MS);
}

TEST_CASE(a_late_step_makes_no_jump_and_takes_no_time_from_the_hold)
{
    CHECK(in_ramp(100u));
    const uint16_t cmd = g.cmd;
    servo_limrun_in_t in;
    servo_limrun_do_t d;
    memset(&in, 0, sizeof(in));
    in.live = true;
    /* 150ms without a step: the meter's 200ms not reached. */
    servo_limrun_step(&g.run, g.now + 150u, &in, &d);
    CHECK(d.command);
    CHECK_EQ(abs((int)d.cmd_us - (int)cmd), STEP_MAX);
    CHECK(servo_ramp_moving(&g.run.ramp));
    CHECK(servo_limrun_running(&g.run));
}

TEST_CASE(the_start_ramps_from_the_pulse_held_and_not_from_one_unknown)
{
    /* The output held at 1800us as the run starts. */
    rig_init(0u, false);
    rig_pin();
    g.cmd = 1800u;
    g.cfg.from_us = 1800u;
    CHECK(start());
    run_checked();
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
    /* Not known: PULSE CENTER at once, everything after it by the ramp. */
    rig_init(0u, false);
    rig_pin();
    g.cmd = 1800u;
    CHECK(start());
    idle_for(10u);
    CHECK_EQ(g.cmd, CENTER);
    CHECK(!servo_ramp_moving(&g.run.ramp));
    run_checked();
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
}

TEST_CASE(a_neutral_off_pulse_center_is_ramped_to_and_from)
{
    /* NEUTRAL 1600.0us: the search's center.  An ARM rests at PULSE
     * CENTER, so the run leaves for a session from there. */
    rig_init(0u, false);
    uint16_t raw = 0u;
    CHECK(kst_field_raw_from_display(KST_F_NEUTRAL, 16000, &raw));
    reg_set(KST_F_NEUTRAL, raw);
    g.cfg.from_us = CENTER;
    CHECK(start());
    run_checked();
    CHECK(g.run.verdict != SERVO_LIMRUN_ABORTED);
    CHECK_EQ(g.run.ctr_us, 1600u);
    CHECK(g.run.sessions >= 2u);
}

int main(void)
{
    RUN(no_move_of_a_run_is_a_jump);
    RUN(a_run_that_found_returns_before_it_lets_go);
    RUN(a_stop_and_an_error_in_a_ramp_end_the_pulse_at_once);
    RUN(a_failed_run_ends_the_pulse_where_it_stands);
    RUN(the_center_is_held_from_the_ramps_end);
    RUN(a_late_step_makes_no_jump_and_takes_no_time_from_the_hold);
    RUN(the_start_ramps_from_the_pulse_held_and_not_from_one_unknown);
    RUN(a_neutral_off_pulse_center_is_ramped_to_and_from);
    return test_summary("servo_limrun_ramp");
}
