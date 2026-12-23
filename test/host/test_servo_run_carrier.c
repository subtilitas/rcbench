/**
 * @file test_servo_run_carrier.c
 * @brief servo_run.h on the rbmod carrier's PROG PORT 1 from SAFE with
 *        PORT PWM and the ports' 5V off, called without a SERVO screen
 *        (prog5v_page_rig.h, servo_run_rig.h).
 *
 * The failures this is about: a stop inside the programmer's session after
 * which the port switches the 5V on again and holds the port, so that the
 * configuration never comes back and every later ARM is refused; what the
 * start's steps switch on kept as the person's own.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog5v_page_rig.h"
#include "servo_run_rig.h"

#include "servo_node_target.h"

/** @brief The person's values before the configuration. */
static run_probe_t person;

/** @brief The carrier SAFE with everything off, the caller in front. */
static void caller_up(void)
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
static servo_run_cfg_t cfg_of(servo_run_kind_t kind)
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
static void in_force(servo_run_kind_t kind)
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
static bool started(servo_run_kind_t kind)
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
static void off_for_good(servo_run_kind_t kind, unsigned at)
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

/* STOP RUN on a 100ms grid over the read session, whose CONNECT cycles the
 * 5V: off for good each time. */
TEST_CASE(a_stop_anywhere_in_the_session_switches_the_5v_off_for_good)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (unsigned at = 0u; at <= 3500u; at += 100u) {
            CHECK(started((servo_run_kind_t)kind));
            p5_ms(at + 1u);
            if (!servo_run_stop()) {
                T_FAIL("kind %d: over at %ums", kind, at);
            }
            CHECK(hl_state() != SERVO_RUN_ST_DONE || !prog_reg_servo_holds());
            off_for_good((servo_run_kind_t)kind, at);
            p5_done();
        }
    }
}

/* The same over whole runs that write the servo, each phase of the
 * programmer's later sessions too: a write under way finishes. */
TEST_CASE(a_stop_anywhere_in_a_run_that_writes_switches_the_5v_off_for_good)
{
    for (unsigned at = 3600u; at < 90000u; at += at < 40000u ? 700u : 1900u) {
        CHECK(started(SERVO_RUN_RAUTO));
        p5_ms(at + 1u);
        if (!servo_run_stop()) {
            break;                          /* past the run's end */
        }
        off_for_good(SERVO_RUN_RAUTO, at);
        p5_done();
    }
}

/* The panel's STOP, latched for 3s and lifted, on the same grid and in a
 * run that writes, where it refuses the run's LEAVE: the port is given back
 * once it is lifted, and nothing comes on. */
TEST_CASE(the_panels_stop_anywhere_in_a_run_gives_the_port_back)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (unsigned at = 0u; at < 60000u; at += at < 3600u ? 100u : 700u) {
            CHECK(started((servo_run_kind_t)kind));
            p5_ms(at + 1u);
            if (hl_state() != SERVO_RUN_ST_RUNNING) {
                break;                      /* past the run's end */
            }
            p5_stop(true);
            p5_ms(3000u);
            CHECK(!g_p5_page.drive);
            CHECK(!ra.armed);
            p5_stop(false);
            off_for_good((servo_run_kind_t)kind, at);
            p5_done();
        }
    }
}

/* STOP RUN on RUDDER AUTO's own screen and on LIMIT RUN's, and another
 * SERVO screen 100ms later: no screen of SERVO takes the OFF back. */
TEST_CASE(a_servo_screen_entered_after_stop_run_keeps_the_5v_off)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (unsigned at = 0u; at <= 2600u; at += 200u) {
            p5_bench(kind == 0 ? SCREEN_SERVO_RAUTO : SCREEN_SERVO_LIMRUN);
            const int x = kind == 0 ? SV_RA_START_X : SV_HOLD_X;
            const int y = kind == 0 ? SV_RA_START_Y : SV_HOLD_Y;
            ev(x, y, TOUCH_EVENT_DOWN, 1);
            p5_ms(2060u);
            ev(x, y, TOUCH_EVENT_UP, 1);
            for (int i = 0; i < 200 && !servo_screen_rauto_running()
                            && !servo_screen_limit_running(); ++i) {
                p5_ms(20u);
            }
            CHECK(servo_screen_rauto_running()
                  || servo_screen_limit_running());
            p5_ms(at + 1u);
            ev(x, y, TOUCH_EVENT_DOWN, 1);
            CHECK(!servo_screen_rauto_running()
                  && !servo_screen_limit_running());
            ev(x, y, TOUCH_EVENT_UP, 1);
            p5_ms(100u);
            p5_goto(SCREEN_SERVO_LIVE);
            p5_ms(10000u);
            if (g_p5_page.drive
                || kst_port_state(&g_rig.port) != LINK_KST_PWM) {
                T_FAIL("kind %d stopped at %ums: 5V %d, port %d", kind, at,
                       g_p5_page.drive, (int)kst_port_state(&g_rig.port));
            }
            CHECK(!ra.armed);
            p5_done();
        }
    }
}

/* A SERVO screen entered in the caller's place, on a 100ms grid over the
 * read session and in the run after it: 10s later the ports' 5V off, the port in
 * PWM and the person's values back. */
TEST_CASE(a_servo_screen_entered_in_a_run_leaves_the_5v_off)
{
    for (int kind = 0; kind < 2; ++kind) {
        for (uint32_t at = 0u; at <= 9000u; at += at < 4000u ? 100u : 500u) {
            CHECK(started((servo_run_kind_t)kind));
            p5_ms(at + 1u);
            p5_goto(SCREEN_SERVO_LIVE);
            p5_ms(10000u);
            if (g_p5_page.drive || kst_prog_state(M) != KST_PROG_PWM
                || servo_run_own()) {
                T_FAIL("kind %d entered at %ums: supply %d, port %d, own %d",
                       kind, (unsigned)at, g_p5_page.drive,
                       (int)kst_prog_state(M), servo_run_own());
            }
            run_probe_t is;
            run_probe(&is);
            is.fn = person.fn;
            CHECK(run_probe_same(&person, &is));
            p5_done();
        }
    }
}

/* After a run that ended by itself, whose supply stays on for the next one:
 * the release switches the 5V off, by a SERVO screen entered too. */
TEST_CASE(a_release_after_a_finished_run_switches_the_5v_off)
{
    for (int i = 0; i < 2; ++i) {
        CHECK(started(SERVO_RUN_LIMIT));
        for (int k = 0; k < 6000 && hl_state() != SERVO_RUN_ST_DONE; ++k) {
            p5_ms(100u);
        }
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK(r.verdict == SERVO_RUN_V_FOUND || r.verdict == SERVO_RUN_V_FREE);
        CHECK(g_p5_page.drive);
        if (i == 0) {
            servo_run_release();
        } else {
            p5_goto(SCREEN_SERVO_LIVE);
        }
        p5_ms(1000u);
        CHECK(!servo_run_own());
        CHECK(!g_p5_page.drive);
        p5_done();
    }
}

/* STOP while the start's steps wait for the 5V's read-back: the steps are
 * over on the press, no ARM and no run follow, the 5V is off, and PORT PWM,
 * which the steps switched on, is as the person has it. */
TEST_CASE(a_stop_in_the_steps_ends_them_on_the_press)
{
    for (int kind = 0; kind < 2; ++kind) {
        in_force((servo_run_kind_t)kind);
        hl_press(false);
        for (int i = 0; i < 300 && hl_state() != SERVO_RUN_ST_STEPS; ++i) {
            p5_ms(10u);
        }
        hl_lift();
        CHECK_EQ(hl_state(), SERVO_RUN_ST_STEPS);
        CHECK(settings_get_bool(SET_SERVO_PORT_PWM));
        CHECK(servo_run_stop());
        CHECK(hl_state() != SERVO_RUN_ST_STEPS);
        servo_run_result_t r;
        CHECK(servo_run_result(&r));
        CHECK_EQ(r.verdict, SERVO_RUN_V_STOPPED);
        CHECK_EQ(r.code, SERVO_RUN_C_STOP);
        p5_ms(3000u);
        CHECK_EQ(ra.arms, 0u);
        CHECK(!g_p5_page.drive);
        servo_run_release();
        p5_ms(500u);
        CHECK(!settings_get_bool(SET_SERVO_PORT_PWM));
        run_probe_t is;
        run_probe(&is);
        CHECK(run_probe_same(&person, &is));
        p5_done();
    }
}

int main(void)
{
    RUN(a_stop_anywhere_in_the_session_switches_the_5v_off_for_good);
    RUN(a_stop_anywhere_in_a_run_that_writes_switches_the_5v_off_for_good);
    RUN(the_panels_stop_anywhere_in_a_run_gives_the_port_back);
    RUN(a_servo_screen_entered_after_stop_run_keeps_the_5v_off);
    RUN(a_servo_screen_entered_in_a_run_leaves_the_5v_off);
    RUN(a_release_after_a_finished_run_switches_the_5v_off);
    RUN(a_stop_in_the_steps_ends_them_on_the_press);
    return test_summary("servo_run_carrier");
}
