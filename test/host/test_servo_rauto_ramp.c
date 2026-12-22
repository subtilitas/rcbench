/*
 * AUTO end points: its moves by the ramp (servo_ramp.h).
 *
 * Under test, on the rig of servo_rauto_rig.h: no pulse of a whole run lies
 * more than 10us from the one before at a step every 1ms; a STOP, a stall,
 * the 3.0A ceiling, the angle source lost and the bench out of ARMED in the
 * middle of a ramp of every phase end the pulse where it stands and send
 * nothing after; the wait, the still time and the settle window count from
 * the ramp's last pulse, so a surface at rest before it moves gives no
 * angle; a PASS returns to PULSE CENTER; the measured angles are those of
 * the pulse, whatever the moves.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_rig.h"

/* 200ms into a ramp of phase @p ph. */
static bool in_ramp(servo_rauto_phase_t ph)
{
    rig_init(0u);
    g.cfg.from_us = RCENTER;
    if (!start()) {
        return false;
    }
    if (ph == SERVO_RAUTO_PH_SEARCH) {
        /* The return from the 1000us side. */
        while (servo_rauto_running(&g.run) && !g.run.ends[0].done) {
            tick();
        }
    } else if (ph == SERVO_RAUTO_PH_SAFE) {
        /* Before the first write, after the search. */
        while (servo_rauto_running(&g.run) && !g.run.searched) {
            tick();
        }
    }
    while (servo_rauto_running(&g.run)
           && (g.run.phase != ph || !servo_ramp_moving(&g.run.ramp))) {
        tick();
    }
    idle_for(200u);
    return servo_rauto_running(&g.run) && g.run.phase == ph
           && servo_ramp_moving(&g.run.ramp);
}

TEST_CASE(no_move_of_a_run_is_a_jump)
{
    for (int k = 0; k < 2; ++k) {
        rig_init(k ? 0u - 40000u : 0u);
        g.cfg.margin_pct = k ? 10u : 0u;
        g.cfg.from_us = RCENTER;
        CHECK(start());
        uint16_t last = g.cmd;
        unsigned arms = 0u;
        while (servo_rauto_running(&g.run)) {
            tick();
            if (g.arms != arms) {
                arms = g.arms;
                CHECK_EQ(last, RCENTER);    /* where an ARM puts it */
            }
            CHECK(abs((int)g.cmd - (int)last) <= 10);
            last = g.cmd;
        }
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
        CHECK_EQ(g.cmd, RCENTER);
        CHECK_EQ(g.cmd_lo, k ? 950u : 1000u);
        CHECK_EQ(g.cmd_hi, k ? 2050u : 2000u);
    }
}

TEST_CASE(every_end_in_a_ramp_stops_the_pulse_and_sends_nothing_after)
{
    static const servo_rauto_phase_t k_ph[] = {
        SERVO_RAUTO_PH_SEARCH, SERVO_RAUTO_PH_SAFE, SERVO_RAUTO_PH_MOVE,
        SERVO_RAUTO_PH_APPROACH, SERVO_RAUTO_PH_VERIFY,
    };
    for (size_t p = 0; p < sizeof(k_ph) / sizeof(k_ph[0]); ++p) {
        for (int k = 0; k < 5; ++k) {
            CHECK(in_ramp(k_ph[p]));
            const uint16_t at = g.cmd;
            const unsigned arms = g.arms, connects = g.connects;
            const uint32_t t = g.now;
            if (k == 0) {
                servo_rauto_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
                CHECK(!servo_rauto_running(&g.run));
            } else if (k == 1) {
                g.live = false;
            } else if (k == 2) {
                g.extra_ma = 3000;
            } else if (k == 3) {
                g.lost_from = g.now;
                g.lost_to = g.now + 100000u;
            } else {
                servo_rauto_supply_changed(&g.run, g.now);
            }
            uint16_t end = at;
            while (servo_rauto_running(&g.run) && g.now - t < 2000u) {
                tick();
                end = g.cmd;
            }
            CHECK(!servo_rauto_running(&g.run));
            if (k < 2 || k == 4) {
                CHECK_EQ(end, at);      /* in the same step */
            }
            idle_for(3000u);
            CHECK_EQ(g.cmd, end);
            CHECK(g.off && g.released);
            CHECK(!g.live);
            CHECK_EQ(g.arms, arms);
            CHECK_EQ(g.connects, connects);
            CHECK_EQ(g.run.verdict, SERVO_RAUTO_ABORTED);
        }
    }
}

TEST_CASE(a_stall_in_a_ramp_ends_the_run)
{
    CHECK(in_ramp(SERVO_RAUTO_PH_APPROACH));
    const uint32_t t = g.now;
    g.extra_ma = 1000;
    while (servo_rauto_running(&g.run) && g.now - t < 1000u) {
        tick();
    }
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_STALL);
    CHECK(g.now - t <= SERVO_LIMRUN_STALL_MS + 2u * SERVO_TEST_WIN_MS);
    CHECK(g.off);
}

TEST_CASE(a_surface_at_rest_as_the_ramp_starts_gives_no_angle)
{
    /* The angle source calls the surface still through the whole ramp, as
     * one that lags does: no angle before 500ms past the last pulse. */
    CHECK(in_ramp(SERVO_RAUTO_PH_MOVE));
    servo_rauto_in_t in = rig_in();
    servo_rauto_do_t d;
    memset(&d, 0, sizeof(d));
    in.still_ms = 5000u;
    in.angle_deg = -1.0f;
    const uint8_t steps = g.run.step_n;
    uint32_t t = g.now;
    servo_test_win_t w;
    memset(&w, 0, sizeof(w));
    w.current = true;
    while (servo_ramp_moving(&g.run.ramp)) {
        t += 10u;
        w.taken_ms = t;
        servo_rauto_window(&g.run, &w);
        servo_rauto_step(&g.run, t, &in, &d);
        CHECK_EQ(g.run.step_n, steps);
        CHECK_EQ(g.run.phase, SERVO_RAUTO_PH_MOVE);
    }
    CHECK_EQ(g.run.move_ms, t);
    CHECK_EQ(d.cmd_us, 1000u);
    while (g.run.step_n == steps && servo_rauto_running(&g.run)) {
        t += 10u;
        w.taken_ms = t;
        servo_rauto_window(&g.run, &w);
        servo_rauto_step(&g.run, t, &in, &d);
        CHECK(t - g.run.move_ms <= SERVO_RAUTO_STILL_MS
              || g.run.step_n != steps || !servo_rauto_running(&g.run));
    }
    CHECK(g.run.step_n == steps + 1u);
}

TEST_CASE(the_settle_window_starts_at_the_ramps_end)
{
    /* On the IMU: 3.0s within 0.10°, none of it from the ramp. */
    rig_init(0u);
    g.cfg.settle_win_ms = 3000u;
    g.cfg.settle_band_deg = 0.1f;
    CHECK(start());
    CHECK(run_to(SERVO_RAUTO_PH_MOVE, RAUTO_MS));
    to_arrived();
    const uint32_t at = g.now;
    const uint8_t steps = g.run.step_n;
    CHECK_EQ(g.run.move_ms, at);
    CHECK(!g.run.hold.have || g.run.hold.from_ms - at < 20u);
    while (servo_rauto_running(&g.run) && g.run.step_n == steps) {
        tick();
    }
    CHECK(g.now - at >= 3000u);
    CHECK(g.now - at <= 3300u);
    CHECK_NEAR(g.run.steps[steps].measured_deg, 27.6f, 0.11f);
}

TEST_CASE(a_pass_with_nothing_written_returns_to_the_center)
{
    rig_init(0u);
    g.v[0] = g.v[1] = 138u;
    g.pulses[1] = 10000u;
    g.pulses[2] = 20000u;
    CHECK(start());
    CHECK(run_to(SERVO_RAUTO_PH_RETURN, RAUTO_MS));
    CHECK_EQ(g.releases, 0u);
    CHECK(servo_ramp_moving(&g.run.ramp));
    CHECK_EQ(g.run.cmd_us, RCENTER);
    to_arrived();
    const uint32_t at = g.now;
    CHECK_EQ(g.cmd, RCENTER);
    CHECK(servo_rauto_running(&g.run));
    run_for(1000u);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
    CHECK_EQ(g.run.end_ms - at, SERVO_RAMP_HOLD_MS);
    CHECK_EQ(g.run.write_ops, 0u);
    CHECK(g.off && g.released && !g.live);
}

TEST_CASE(a_bench_out_of_armed_in_the_return_is_no_pass)
{
    rig_init(0u);
    CHECK(start());
    CHECK(run_to(SERVO_RAUTO_PH_RETURN, RAUTO_MS));
    g.live = false;
    run_for(1000u);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_ABORTED);
    CHECK_EQ(g.run.test_why, SERVO_TEST_AB_DISARMED);
}

TEST_CASE(the_angles_measured_are_those_of_the_pulse)
{
    /* A start from 1900us, a start from a pulse not known and one from the
     * center measure the same. */
    float deg[3][2];
    for (int k = 0; k < 3; ++k) {
        rig_init(0u);
        g.cmd = k == 0 ? RCENTER : 1900u;
        g.cfg.from_us = k == 0 ? RCENTER : k == 1 ? 1900u : 0u;
        CHECK(start());
        run_for(RAUTO_MS);
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
        deg[k][0] = g.run.first_deg[0];
        deg[k][1] = g.run.first_deg[1];
        CHECK_NEAR(deg[k][0], 30.0f, 0.01f);
        CHECK_NEAR(deg[k][1], 30.0f, 0.01f);
        CHECK_NEAR(g.run.vdeg[0], 27.6f, 0.11f);
        CHECK_NEAR(g.run.vdeg[2], 0.0f, 0.01f);
    }
}

int main(void)
{
    RUN(no_move_of_a_run_is_a_jump);
    RUN(every_end_in_a_ramp_stops_the_pulse_and_sends_nothing_after);
    RUN(a_stall_in_a_ramp_ends_the_run);
    RUN(a_surface_at_rest_as_the_ramp_starts_gives_no_angle);
    RUN(the_settle_window_starts_at_the_ramps_end);
    RUN(a_pass_with_nothing_written_returns_to_the_center);
    RUN(a_bench_out_of_armed_in_the_return_is_no_pass);
    RUN(the_angles_measured_are_those_of_the_pulse);
    return test_summary("servo_rauto_ramp");
}
