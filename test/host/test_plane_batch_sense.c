/**
 * @file
 * @brief A batch whose angle source has been silent since power-on, over the
 *        sensors' whole way from the I2C bus to the READY card
 *        (plane_sense_rig.h) and with the touches through the router.
 *
 * No step but RUDDER AUTO's needs an angle.  The failure this is about: the
 * source's silence, said anew after the first port's set-up of the INA3221,
 * grays a hold, ends one under the finger, or ends the step it started.
 *
 * Cases:
 * - a_hold_at_any_time_after_the_card_is_green_starts_the_centering
 * - one_servo_alone_is_centered_and_run
 * - every_servo_of_a_plane_runs
 * - a_test_runs
 * - a_silent_imu_or_angle_node_holds_nothing_back
 * - rudder_auto_refuses_the_silent_node
 * - a_sensor_that_is_connected_is_read
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_sense_rig.h"

/** @brief The bench 4s after power-on with the servos on the table, RUNS
 *         shown.
 *  @param enc The AS5600 is connected. */
static void table_up(bool enc)
{
    bp_up();
    bs_table();
    bs_up(enc);
    bp_ms(4000u);
    CHECK_EQ(bs.silent, enc ? 0u : 1u);
    bs_open();
}

/** @brief CENTER's row to its end, then GO and its run for every servo.
 *  @param servos How many.  @param none They run without angles. */
static void run_all(unsigned servos, bool none)
{
    CHECK(bp_run_out());
    for (unsigned i = 0u; i < servos; ++i) {
        if (pb.b.step != (uint8_t)PLANE_STEP_READY) {
            T_FAIL("servo %u: step %u, %s", i, pb.b.step, pb.res.why);
            return;
        }
        CHECK(bp_ready());
        CHECK_EQ(pb.st.no_angles, none);
        bp_hold();
        CHECK_EQ(pb.b.step, PLANE_STEP_RUNNING);
        CHECK(bp_run_out());
        CHECK_EQ(pb.res.code, SERVO_RUN_C_NONE);
        CHECK_EQ(pb.res.values.no_angles, none);
        CHECK_EQ(pb.b.step, PLANE_STEP_RESULT);
        bp_tap(PLANE_C_GO_ON, 0);
        bp_ms(300u);
        if (pb.b.step == (uint8_t)PLANE_STEP_SIDE) {
            bp_tap(PLANE_C_GO_ON, 0);
            bp_ms(300u);
        }
    }
}

/* The alert comes 2.5s after the port's set-up: under the hold of the first
 * cases, before that of the last. */
TEST_CASE(a_hold_at_any_time_after_the_card_is_green_starts_the_centering)
{
    unsigned under = 0u, before = 0u;
    for (uint32_t wait = 0u; wait <= 3200u; wait += 400u) {
        table_up(false);
        bp_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bp_ready());
        CHECK_EQ(bs.setups, 2u);
        bp_ms(wait);
        const unsigned told = bs.silent;
        bp_hold();
        if (pb.b.step != (uint8_t)PLANE_STEP_CENTERING) {
            T_FAIL("hold %ums after green: step %u", (unsigned)wait,
                   pb.b.step);
        }
        under += bs.silent != told ? 1u : 0u;
        before += told >= 2u ? 1u : 0u;
        run_all(2u, true);
        bs_down();
    }
    CHECK(under > 0u && before > 0u);
}

TEST_CASE(one_servo_alone_is_centered_and_run)
{
    table_up(false);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    bp_tap(PLANE_C_ONLY, 0);
    bp_tap(PLANE_C_DOT, PLANE_K_SERVO_2);
    CHECK(bp_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
    CHECK_EQ(pb.b.key, PLANE_K_SERVO_2);
    run_all(1u, true);
    bs_down();
}

TEST_CASE(every_servo_of_a_plane_runs)
{
    bp_up();
    bs_up(false);
    bp_ms(4000u);
    bs_open();
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    bp_hold();
    run_all(3u, true);
    bs_down();
}

/* On a PD mini: the carrier's ports have one voltage and no TEST. */
TEST_CASE(a_test_runs)
{
    bp_up_on(true);
    bs_up(false);
    bp_ms(4000u);
    bs_open();
    CHECK_EQ(plane_set_supply(plane_ctl_edit(), PLANE_K_AILERON_L1, 60u),
             PLANE_OK);
    bp_start(PLANE_RUN_TEST, false);
    bp_tap(PLANE_C_DOT, PLANE_K_AILERON_R1);
    bp_tap(PLANE_C_DOT, PLANE_K_RUDDER_1);
    CHECK(bp_ready());
    bp_hold();
    run_all(1u, true);
    bs_down();
}

TEST_CASE(a_silent_imu_or_angle_node_holds_nothing_back)
{
    static const servo_angle_src_t k_src[] = { SERVO_ANGLE_IMU,
                                               SERVO_ANGLE_NODE };
    for (size_t i = 0u; i < sizeof(k_src) / sizeof(k_src[0]); ++i) {
        bp_up();
        bs_table();
        bp.node_ok = false;
        bs_up(false);
        settings_set(SET_ENC_EN, 0.0f);
        settings_set(SET_ANGLE_SOURCE, (float)k_src[i]);
        bp_ms(4000u);
        bs_open();
        bp_start(PLANE_RUN_LIMIT_RUN, false);
        CHECK(bp_ready());
        bp_hold();
        CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
        run_all(2u, true);
        CHECK_EQ(bs.silent, 0u);
        bs_down();
    }
}

/* It centers, and then waits for the angle its run is about. */
TEST_CASE(rudder_auto_refuses_the_silent_node)
{
    bp_up();
    bp.node_ok = false;
    bs_up(false);
    bp_ms(4000u);
    bs_open();
    bp_start(PLANE_RUN_RUDDER_AUTO, true);
    CHECK(bp_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_CENTERING);
    CHECK(bp_run_out());
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_ms(10000u);
    CHECK(!pb_ready());
    bp_hold();
    CHECK_EQ(pb.b.step, PLANE_STEP_READY);
    bp_all_off("no angle");
    bs_down();
}

TEST_CASE(a_sensor_that_is_connected_is_read)
{
    table_up(true);
    bp_start(PLANE_RUN_LIMIT_RUN, false);
    CHECK(bp_ready());
    bp_hold();
    run_all(2u, false);
    CHECK_EQ(bs.silent, 0u);
    bs_down();
}

int main(void)
{
    RUN(a_hold_at_any_time_after_the_card_is_green_starts_the_centering);
    RUN(one_servo_alone_is_centered_and_run);
    RUN(every_servo_of_a_plane_runs);
    RUN(a_test_runs);
    RUN(a_silent_imu_or_angle_node_holds_nothing_back);
    RUN(rudder_auto_refuses_the_silent_node);
    RUN(a_sensor_that_is_connected_is_read);
    return test_summary("plane_batch_sense");
}
