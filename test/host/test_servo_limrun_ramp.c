/**
 * @file
 * @brief The limit run's moves by the ramp (servo_ramp.h).
 *
 * Under test, on the rig of servo_limrun_rig.h: no pulse of a whole run lies
 * more than 25us from the one before; a FOUND, FREE and PASS run returns to
 * PULSE CENTER before its release, a FAIL and an abort end the pulse where
 * it stands with SAFE asked in the same step; a STOP, an error and the
 * bench out of ARMED in the middle of a ramp send nothing after; a step
 * that comes late; the start from a pulse held off the center and from one
 * not known; what the search finds does not depend on the ramp; a ramp of
 * 1.4s, longer than the holds behind it, on servo pulses of 800 to 2200us;
 * the rate of NARROW 760 and HELI TAIL 760; a STOP on the way back, which
 * keeps the result, an angle source lost there, which ends nothing, and an
 * error there.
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
    CHECK_EQ(g.offs, 1u);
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

    /* An error on the way back still ends it: ABORTED, SAFE, output off. */
    for (int k = 0; k < 2; ++k) {
        rig_init(0u, false);
        rig_pin();
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_RETURN, RUN_MS));
        idle_for(100u);
        const uint16_t cmd = g.cmd;
        if (k == 0) {
            g.extra_ma = 3000;
        } else {
            g.windows = false;
        }
        run_for(400u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
        CHECK(!g.run.return_cut);
        CHECK(servo_limrun_why_error(g.run.why, g.run.test_why));
        CHECK_EQ(g.disarms, 1u);
        CHECK_EQ(g.offs, 1u);
        CHECK(g.cmd < cmd);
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

/* The servo pulses 800.0 to 2200.0us and no stop in reach of the sides
 * that shorten: a ramp from an end to the center lasts 1.4s, longer than
 * the 1.0s the finder and SAFE wait.  No window of a ramp goes into a
 * search, and the pulse stands at PULSE CENTER at each SAFE. */
TEST_CASE(a_ramp_longer_than_the_holds_behind_it_is_waited_for)
{
    for (int k = 0; k < 2; ++k) {
        rig_init(0u, false);
        rig_pulses(8000, 22000);
        /* The stop of the low side in reach, of the high side not: the high
         * end is free at 2200us, 700us from the center. */
        g.servo.cfg.stop_hi_us = 2500u;
        g.cfg.program = k == 1;
        g.cfg.from_us = CENTER;
        CHECK(start());
        unsigned disarms = 0u, longest = 0u;
        uint32_t from = g.now;
        bool was = false;
        while (servo_limrun_running(&g.run)) {
            tick();
            const bool now = servo_ramp_moving(&g.run.ramp);
            if (now && !was) {
                from = g.now;
            }
            was = now;
            if (now) {
                longest = g.now - from > longest ? g.now - from : longest;
                CHECK(!g.run.lf.started || g.run.lf.state
                                               != SERVO_LIMIT_RUNNING);
            }
            if (g.disarms != disarms) {
                disarms = g.disarms;
                CHECK_EQ(g.cmd, CENTER);
            }
        }
        CHECK(longest > SERVO_LIMRUN_RETURN_MS + 300u);
        CHECK_EQ(g.run.verdict, k == 1 ? SERVO_LIMRUN_PASS
                                       : SERVO_LIMRUN_FOUND);
        CHECK(!g.run.first[1].bound);
        CHECK_EQ(g.cmd_hi, 2200u);
        CHECK_EQ(disarms, g.run.sessions);
    }
}

/* The high end free at 2200us as SAFE is asked: the search after the
 * overset ends there, and the ramp from it lasts 1.4s. */
TEST_CASE(a_session_waits_for_a_ramp_longer_than_its_hold)
{
    rig_init(0u, false);
    rig_pulses(8000, 22000);
    g.cfg.from_us = CENTER;
    CHECK(start());
    unsigned disarms = 0u;
    uint32_t longest = 0u, from = 0u;
    while (servo_limrun_running(&g.run)) {
        tick();
        if (g.run.phase == SERVO_LIMRUN_PH_SAFE && !g.run.safe_asked) {
            from = from == 0u ? g.now : from;
            if (servo_ramp_moving(&g.run.ramp) && g.now - from > longest) {
                longest = g.now - from;
            }
        } else {
            from = 0u;
        }
        if (g.disarms != disarms) {
            disarms = g.disarms;
            CHECK_EQ(g.cmd, CENTER);
        }
    }
    CHECK(longest > SERVO_LIMRUN_RETURN_MS);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_PASS);
}

/* PULSE MIN, CENTER and MAX of the narrow profiles: the way from an end to
 * the center takes as long as 500us at STANDARD PWM, one 10us step sent at
 * once and the rest at the half in 1.0s.  The finder's 10us positions stay
 * one step each. */
TEST_CASE(a_narrow_profile_ramps_as_slowly_as_a_wide_one)
{
    static const struct {
        uint16_t min, center, max;
        uint32_t ms;            /* the half less 10us, on the 20ms tick */
    } k_p[] = {
        { 660u, 760u, 860u, 900u },     /* NARROW 760 */
        { 410u, 760u, 1110u, 980u },    /* HELI TAIL 760 */
        { 800u, 1500u, 2200u, 1380u },  /* WIDE: 500us in 1.0s */
        { 740u, 760u, 780u, 500u },
    };
    for (size_t i = 0; i < sizeof(k_p) / sizeof(k_p[0]); ++i) {
        rig_init(0u, false);
        rig_pin();
        g.servo.cfg.stop_lo_us = 400u;
        g.servo.cfg.stop_hi_us = 2500u;
        g.cfg.min_us = k_p[i].min;
        g.cfg.center_us = k_p[i].center;
        g.cfg.max_us = k_p[i].max;
        g.cfg.from_us = k_p[i].center;
        g.cmd = k_p[i].center;
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_RETURN, RUN_MS));
        CHECK(g.cmd >= k_p[i].max - 10u);
        const uint32_t from = g.now;
        to_arrived();
        CHECK_EQ(g.cmd, k_p[i].center);
        CHECK(g.now - from >= k_p[i].ms - 10u);
        CHECK(g.now - from <= k_p[i].ms + 20u);
        run_for(1000u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FREE);
    }
}

/* A STOP, SAFE from elsewhere and a supply switched on the way back: every
 * output off in the same step, the result kept with its reason beside it
 * and no RESTORE for it. */
TEST_CASE(a_stop_on_the_way_back_keeps_the_result)
{
    for (int k = 0; k < 4; ++k) {
        rig_init(0u, false);
        const bool prog = k != 1;
        if (!prog) {
            rig_pin();
        }
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_RETURN, RUN_MS));
        idle_for(100u);
        const uint16_t cmd = g.cmd;
        const unsigned disarms = g.disarms;
        CHECK(cmd != CENTER);
        g.windows = false;              /* no window clocks the end */
        if (k == 2) {
            g.live = false;             /* a lost link leaves SAFE */
        } else if (k == 3) {
            g.sup.output = false;       /* OUTPUT OFF */
        } else {
            servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
        }
        while (servo_limrun_running(&g.run)) {
            tick();
        }
        const uint16_t end = g.cmd;
        CHECK(k == 3 || end == cmd);
        idle_for(3000u);
        CHECK_EQ(g.cmd, end);
        CHECK_EQ(g.offs, 1u);
        CHECK_EQ(g.disarms, disarms + 1u);
        CHECK(!g.live);
        CHECK_EQ(g.releases, 1u);
        CHECK(g.run.return_cut);
        CHECK_EQ(g.run.verdict, prog ? SERVO_LIMRUN_PASS
                                     : SERVO_LIMRUN_FOUND);
        CHECK(!servo_limrun_restore(&g.run));
        CHECK(strstr(g.report, "RESTORE") == NULL);
        char want[160];
        snprintf(want, sizeof(want), "Result:         %s\nNote:           "
                 "ended on the way back to PULSE CENTER - %s; the result "
                 "stands\n", prog ? "PASS" : "FOUND",
                 servo_str(servo_limrun_why_str(&g.run)));
        CHECK(strstr(g.report, want) != NULL);
    }
    /* The same STOP before the last measurement keeps nothing. */
    rig_init(0u, false);
    CHECK(start());
    CHECK(run_to(SERVO_LIMRUN_PH_CHECK, RUN_MS));
    servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now);
    idle_for(1000u);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK(!g.run.return_cut);
    CHECK(servo_limrun_restore(&g.run));
    CHECK(strstr(g.report, "Note:           ended") == NULL);
}

/* The angle source lost on the way back, its gap too long, too soon after
 * one before, or answering again late: the run ends as it was to. */
TEST_CASE(an_angle_source_lost_on_the_way_back_ends_nothing)
{
    for (int k = 0; k < 3; ++k) {
        rig_init(0u, false);
        rig_pin();
        g.enc = true;
        CHECK(start());
        CHECK(run_to(SERVO_LIMRUN_PH_RETURN, RUN_MS));
        servo_test_enc_t e;
        memset(&e, 0, sizeof(e));
        if (k == 1) {
            e.taken_ms = g.now;
            servo_limrun_encoder(&g.run, &e);
            e.valid = true;
            e.taken_ms = g.now + 10u;
            servo_limrun_encoder(&g.run, &e);
            e.valid = false;
            idle_for(20u);
        }
        e.taken_ms = g.now;
        servo_limrun_encoder(&g.run, &e);
        idle_for(SERVO_GAP_MAX_MS + 50u);
        CHECK(servo_limrun_running(&g.run));
        if (k == 2) {
            e.valid = true;
            e.taken_ms = g.now;
            servo_limrun_encoder(&g.run, &e);
            CHECK(servo_limrun_running(&g.run));
        }
        run_for(3000u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
        CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NONE);
        CHECK(!g.run.return_cut);
        CHECK_EQ(g.cmd, CENTER);
        CHECK_EQ(g.offs, 1u);
    }
}

int main(void)
{
    RUN(a_ramp_longer_than_the_holds_behind_it_is_waited_for);
    RUN(a_session_waits_for_a_ramp_longer_than_its_hold);
    RUN(a_narrow_profile_ramps_as_slowly_as_a_wide_one);
    RUN(a_stop_on_the_way_back_keeps_the_result);
    RUN(an_angle_source_lost_on_the_way_back_ends_nothing);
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
