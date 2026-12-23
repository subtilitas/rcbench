/**
 * @file test_servo_run_row.c
 * @brief servo_run_center_next(): what one hold covers over several ports,
 *        on the rbmod carrier with a servo at PROG PORT 1 to 3
 *        (plane_batch_run_rig.h).
 *
 * The failures this is about: a CENTER that starts without a hold because
 * the one before ended too long ago, not at rest, for the same port, before
 * a STOP, a change of screen or another run.
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_batch_run_rig.h"
#include "servo_run_rig.h"

/* A configuration of CENTER for a port. */
static servo_run_cfg_t center_cfg(unsigned port)
{
    servo_run_cfg_t c;
    memset(&c, 0, sizeof(c));
    c.kind = SERVO_RUN_CENTER;
    c.port = (uint8_t)port;
    (void)snprintf(c.servo_id, sizeof(c.servo_id), "KST_X10-0000A");
    CHECK(servo_run_profile(0u, &c.profile));
    return c;
}

/* A port's CENTER in force and ready to start. */
static void in_force(unsigned port)
{
    const servo_run_cfg_t c = center_cfg(port);
    CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
    for (int i = 0; i < 200 && hl_refusals(false) != 0; ++i) {
        bp_ms(10u);
    }
    CHECK_EQ(hl_refusals(true), 0);
}

/* The CENTER under way to its end, and the configuration away. */
static void to_end(void)
{
    for (int i = 0; i < 1000 && hl_state() != SERVO_RUN_ST_DONE; ++i) {
        bp_ms(20u);
    }
    CHECK_EQ(hl_state(), SERVO_RUN_ST_DONE);
    bp_ms(20u);
    servo_run_release();
    for (int i = 0; i < 200 && servo_run_own(); ++i) {
        bp_ms(5u);
    }
    CHECK(!servo_run_own());
}

/* Port 1 centered on a hold. */
static void first(void)
{
    bp_up();
    scr->leave();
    bp_ms(200u);
    hl_fresh();
    scr = &hl_screen;
    in_force(1u);
    hl_press(false);
    bp_ms(2060u);
    hl_lift();
    CHECK_EQ(hl_got, SERVO_RUN_GO);
    to_end();
}

/* The next port, once the supply reads off. */
static servo_run_start_t next(unsigned port)
{
    in_force(port);
    servo_run_start_t r = servo_run_center_next();
    for (int i = 0; i < 500 && r == SERVO_RUN_BUSY; ++i) {
        bp_ms(2u);
        r = servo_run_center_next();
    }
    return r;
}

/* The bench as other suites take it. */
static void down(void)
{
    scr = plane_screen();
    bp_down();
}

/* Refused, and nothing is driven. */
static void refused(unsigned port, const char *why)
{
    const unsigned arms = ra.arms, rises = g_p5_rises;
    const servo_run_start_t r = next(port);
    bp_ms(3000u);
    if (r != SERVO_RUN_NO_HOLD || ra.arms != arms || g_p5_rises != rises) {
        T_FAIL("%s: %d, %u ARMs", why, (int)r, ra.arms - arms);
    }
    servo_run_release();
    bp_ms(500u);
    down();
}

TEST_CASE(one_hold_goes_over_the_ports_once_each)
{
    first();
    CHECK_EQ(next(2u), SERVO_RUN_GO);
    to_end();
    CHECK_EQ(next(3u), SERVO_RUN_GO);
    to_end();
    CHECK_EQ(ra.arms, 3u);
    refused(2u, "a port it had");
    first();
    refused(1u, "the hold's own port");
}

TEST_CASE(the_next_port_starts_within_3s)
{
    first();
    bp_ms(SERVO_RUN_NEXT_MS - 1000u);
    CHECK_EQ(next(2u), SERVO_RUN_GO);
    to_end();
    bp_ms(SERVO_RUN_NEXT_MS + 50u);
    refused(3u, "too late");
}

TEST_CASE(a_servo_not_at_rest_ends_the_row)
{
    first();
    bp.servo[PLANE_K_AILERON_R1].dead = true;
    CHECK_EQ(next(2u), SERVO_RUN_GO);
    to_end();                       /* it is not seen: failed */
    refused(3u, "the one before failed");
}

/* What a person does between two ports ends the row, however short. */
TEST_CASE(a_stop_or_a_change_of_screen_ends_the_row)
{
    static const char *const k_what[] = {
        "STOP for 50ms", "STOP RUN", "a touch lost", "another screen",
        "another run" };
    for (int w = 0; w < 5; ++w) {
        first();
        switch (w) {
        case 0:
            p5_stop(true);
            bp_ms(50u);
            p5_stop(false);
            break;
        case 1:
            (void)servo_run_stop();
            break;
        case 2:
            servo_run_cancel();
            break;
        case 3:
            ui_router_goto(SCREEN_OVERVIEW);
            ui_router_goto(SCREEN_SUPPLY);  /* no SERVO screen entered */
            break;
        default: {
            servo_run_cfg_t c = center_cfg(1u);
            c.kind = SERVO_RUN_LIMIT;
            CHECK_EQ(servo_run_configure(&c), SERVO_RUN_CFG_OK);
            servo_run_release();
            for (int i = 0; i < 200 && servo_run_own(); ++i) {
                bp_ms(5u);
            }
            break;
        }
        }
        refused(2u, k_what[w]);
    }
}

TEST_CASE(the_next_port_waits_while_the_supply_reads_on)
{
    first();
    in_force(2u);
    prog5v_box_publish(3, 21u, (uint8_t)PROG5V_HELD_NONE);  /* ON */
    CHECK(prog5v_box_on());
    const unsigned arms = ra.arms;
    CHECK_EQ(servo_run_center_next(), SERVO_RUN_BUSY);
    CHECK_EQ(ra.arms, arms);
    bp_ms(100u);
    CHECK_EQ(servo_run_center_next(), SERVO_RUN_GO);
    to_end();
    down();
}

TEST_CASE(a_profile_is_servos_own_and_none_that_asks_a_warning)
{
    servo_run_profile_t f;
    CHECK(servo_run_profile(1u, &f));
    CHECK(f.own && f.type == 1u && f.min_us == 660u && f.center_us == 760u
          && f.max_us == 860u && f.frame_hz == 50u);
    CHECK(servo_run_profile(2u, &f));
    CHECK_EQ(f.max_us, 2200u);
    for (uint8_t t = 3u; t < 8u; ++t) {
        CHECK(!servo_run_profile(t, &f));
    }
    CHECK(!servo_run_profile(0u, NULL));
}

int main(void)
{
    RUN(one_hold_goes_over_the_ports_once_each);
    RUN(the_next_port_starts_within_3s);
    RUN(a_servo_not_at_rest_ends_the_row);
    RUN(a_stop_or_a_change_of_screen_ends_the_row);
    RUN(the_next_port_waits_while_the_supply_reads_on);
    RUN(a_profile_is_servos_own_and_none_that_asks_a_warning);
    return test_summary("servo_run_row");
}
