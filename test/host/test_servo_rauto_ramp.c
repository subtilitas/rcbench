/**
 * @file
 * @brief AUTO end points: its moves by the ramp (servo_ramp.h).
 *
 * Under test, on the rig of servo_rauto_rig.h: no pulse of a whole run lies
 * more than 10us from the one before at a step every 1ms; a STOP, a stall,
 * the 3.0A ceiling, the angle source lost and the bench out of ARMED in the
 * middle of a ramp of every phase end the pulse where it stands and send
 * nothing after; the wait, the still time and the settle window count from
 * the ramp's last pulse, so a surface at rest before it moves gives no
 * angle; a PASS returns to PULSE CENTER, and a STOP or a lost angle source
 * on that way keeps it; the measured angles are those of the pulse,
 * whatever the moves; at MARGIN 50% a ramp of 750us lasts 1.5s, and the
 * search waits for its end.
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
    w.voltage = true;
    w.mean_mv = 5000u;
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

/* The return under way: with @p wrote after the writes and the verify pass,
 * whose last measure is the center's, so 200ms of hold there; without,
 * nothing written and a ramp from the 2000us end. */
static void to_return(bool wrote)
{
    rig_init(0u);
    if (!wrote) {
        g.v[0] = g.v[1] = 138u;
        g.pulses[1] = 10000u;
        g.pulses[2] = 20000u;
    }
    CHECK(start());
    CHECK(run_to(SERVO_RAUTO_PH_RETURN, RAUTO_MS));
}

/* All measures are within as the return begins: a STOP, the bench out of
 * ARMED and a supply set anew switch every output off at once and keep the
 * PASS, with the reason beside it and no RESTORE. */
TEST_CASE(a_stop_in_the_return_keeps_the_pass)
{
    for (int i = 0; i < 6; ++i) {
        const int k = i % 3;
        const bool wrote = i >= 3;
        to_return(wrote);
        idle_for(100u);
        const uint16_t at = g.cmd;
        const unsigned offs = g.offs;
        CHECK(wrote ? at == RCENTER : at > RCENTER + 300u);
        if (k == 0) {
            servo_rauto_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
        } else if (k == 1) {
            g.live = false;
        } else {
            servo_rauto_supply_changed(&g.run, g.now);
        }
        idle_for(3000u);
        CHECK(!servo_rauto_running(&g.run));
        CHECK_EQ(g.cmd, at);
        CHECK_EQ(g.offs, offs + 1u);
        CHECK(g.released && !g.live);
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
        CHECK(g.run.return_cut);
        CHECK_EQ(g.run.programmed, wrote);
        CHECK(!servo_rauto_restore(&g.run));
        CHECK(strstr(g.report, "RESTORE") == NULL);
        char want[160];
        snprintf(want, sizeof(want), "Result:         PASS\n"
                 "Note:           ended on the way back to PULSE CENTER - "
                 "%s; the result stands\n",
                 servo_str(servo_rauto_why_str(&g.run)));
        CHECK(strstr(g.report, want) != NULL);
    }
}

/* An error in the return is an error: ABORTED, every output off. */
TEST_CASE(an_error_in_the_return_is_no_pass)
{
    for (int k = 0; k < 4; ++k) {
        to_return(false);
        idle_for(100u);
        if (k == 0) {
            g.extra_ma = 3000;
        } else if (k == 1) {
            g.windows = false;
        } else if (k == 2) {
            servo_rauto_abort(&g.run, SERVO_TEST_AB_TRIPPED, g.now);
        } else {
            servo_rauto_abort(&g.run, SERVO_TEST_AB_SNODE_LOST, g.now);
        }
        run_for(400u);
        CHECK_EQ(g.run.verdict, SERVO_RAUTO_ABORTED);
        CHECK(!g.run.return_cut);
        CHECK(g.off && g.released);
        idle_for(1000u);
        CHECK(!g.live);
    }
}

/* Nothing is measured on the way back: the angle source lost there ends
 * nothing. */
TEST_CASE(an_angle_source_lost_in_the_return_ends_nothing)
{
    to_return(false);
    servo_angle_in_t a;
    memset(&a, 0, sizeof(a));
    /* A gap that ends late, then one too soon after it, never over. */
    a.taken_ms = g.now;
    servo_rauto_angle(&g.run, &a);
    a.valid = true;
    a.taken_ms = g.now + SERVO_GAP_MAX_MS + 1u;
    servo_rauto_angle(&g.run, &a);
    CHECK(servo_rauto_running(&g.run));
    g.lost_from = g.now;
    g.lost_to = g.now + 100000u;
    run_for(3000u);
    CHECK_EQ(g.run.verdict, SERVO_RAUTO_PASS);
    CHECK_EQ(g.run.why, SERVO_RAUTO_WHY_NONE);
    CHECK(!g.run.return_cut);
    CHECK_EQ(g.cmd, RCENTER);
}

/* MARGIN 50%: 750 to 2250us searched.  The rate stays 500us in 1.0s
 * whatever the range, and the finder sees no window of a ramp.  At PULSE
 * CENTER 1504us the end pulse lies between two positions: the hold there
 * leaves for the next one by a ramp of two pulses, and the finder's settle
 * starts anew with the last. */
TEST_CASE(the_search_waits_for_a_ramp_longer_than_its_hold)
{
    for (int k = 0; k < 2; ++k) {
        const uint16_t center = k ? 1504u : 1500u;
        rig_init(0u);
        g.cfg.margin_pct = 50u;
        g.cfg.center_us = center;
        g.cfg.from_us = center;
        g.cmd = center;
        CHECK(start());
        uint32_t from = 0u, longest = 0u;
        bool was = false;
        unsigned resumed = 0u;
        while (servo_rauto_running(&g.run)
               && !(g.run.searched && g.run.phase != SERVO_RAUTO_PH_SEARCH)) {
            tick();
            const bool now = servo_ramp_moving(&g.run.ramp);
            const bool finder = g.run.phase == SERVO_RAUTO_PH_SEARCH
                                && !g.run.s_hold && !g.run.searched;
            from = now && !was ? g.now : from;
            if (now) {
                longest = g.now - from > longest ? g.now - from : longest;
                CHECK_EQ(g.run.ramp.rate_us, SERVO_RAMP_US);
            }
            if (now && finder && g.run.lf.cmd_us == center) {
                CHECK(!g.run.lf.started);
            }
            if (was && !now && finder && g.run.lf.started) {
                CHECK_EQ(g.run.lf.phase_start_ms, g.now);
                CHECK(!g.run.lf.measuring);
                ++resumed;
            }
            was = now;
        }
        CHECK(longest >= 1400u && longest <= 1520u);
        CHECK_EQ(resumed, k ? 2u : 0u);     /* once a side */
        CHECK_EQ(g.cmd_lo, 750u);
        CHECK_EQ(g.cmd_hi, 2250u);
    }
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
    RUN(a_stop_in_the_return_keeps_the_pass);
    RUN(an_error_in_the_return_is_no_pass);
    RUN(an_angle_source_lost_in_the_return_ends_nothing);
    RUN(the_search_waits_for_a_ramp_longer_than_its_hold);
    RUN(the_angles_measured_are_those_of_the_pulse);
    return test_summary("servo_rauto_ramp");
}
