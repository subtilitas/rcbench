/**
 * @file test_servo_center.c
 * @brief The center run (servo_limrun_cfg_t's center_only) on the rig of
 *        servo_limrun_rig.h: PULSE CENTER by the ramp, the pulse on until the
 *        servo rests, then every output off; and every end before it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_limrun_rig.h"

/** @brief A center run, the output at @p from.  @param from us, 0 not
 *         known */
static void center_rig(uint16_t from)
{
    rig_init(0u - 1500u, false);
    rig_pin();
    g.cfg.center_only = true;
    g.cfg.from_us = from;
    g.cmd = from != 0u ? from : CENTER;
    g.servo.position_us = (float)g.cmd;
}

TEST_CASE(the_servo_goes_to_the_center_by_the_ramp_rests_and_all_goes_off)
{
    static const uint16_t k_from[] = { 1500u, 0u, 1200u, 1800u };
    for (size_t i = 0; i < sizeof(k_from) / sizeof(k_from[0]); ++i) {
        center_rig(k_from[i]);
        CHECK(start());
        uint16_t last = g.cmd;
        while (servo_limrun_running(&g.run) && g.now - g.t0 < 20000u) {
            tick();
            CHECK(abs((int)g.cmd - (int)last) <= 25);
            last = g.cmd;
        }
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_FOUND);
        CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NONE);
        CHECK_EQ(g.cmd, CENTER);
        CHECK_NEAR(g.servo.position_us, (float)CENTER, 5.0f);
        CHECK(g.now - g.t0 >= SERVO_LIMRUN_RETURN_MS + SERVO_CENTER_REST_MS);
        CHECK(g.now - g.t0 <= 3000u);
        idle_for(500u);
        CHECK_EQ(g.offs, 1u);
        CHECK(g.released);
        CHECK(!g.live);
        CHECK_EQ(g.connects, 0u);
        CHECK_EQ(g.arms, 0u);
        /* It has no file. */
        CHECK_EQ(g.opens, 0u);
        CHECK(servo_limrun_drained(&g.run));
    }
}

TEST_CASE(a_servo_that_does_not_rest_ends_as_an_error_after_5s)
{
    center_rig(CENTER);
    CHECK(start());
    while (servo_limrun_running(&g.run)) {
        g.extra_ma = (g.now / 100u) % 2u == 0u ? 400 : 0;
        tick();
    }
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_NOT_AT_REST);
    CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
    CHECK(g.run.end_ms - g.t0 <= SERVO_CENTER_MAX_MS + 20u);
    CHECK_EQ(g.offs, 1u);
    CHECK(g.disarms == 1u);
}

TEST_CASE(a_stop_and_every_error_end_it_at_once_and_it_is_no_center)
{
    for (int e = 0; e < 6; ++e) {
        center_rig(1200u);
        CHECK(start());
        idle_for(200u);
        CHECK(servo_ramp_moving(&g.run.ramp));
        const uint32_t at = g.now;
        switch (e) {
        case 0: servo_limrun_abort(&g.run, SERVO_TEST_AB_STOP, g.now); break;
        case 1: g.extra_ma = 3500; break;
        case 2: g.windows = false; break;
        case 3: g.live = false; break;
        case 4: g.rail_mv = 2000u; break;
        default: g.sup.output = false; break;
        }
        while (servo_limrun_running(&g.run) && g.now - at < 5000u) {
            tick();
        }
        CHECK(g.now - at <= 300u);
        CHECK_EQ(g.run.verdict, SERVO_LIMRUN_ABORTED);
        CHECK(!g.run.return_cut);
        idle_for(1000u);
        CHECK(g.cmd < CENTER);          /* the ramp ended where it stood */
        CHECK_EQ(g.offs, 1u);
        CHECK(!g.live);
    }
    /* Held against a stop: the stall guard. */
    center_rig(CENTER);
    g.extra_ma = 1200;
    CHECK(start());
    run_for(5000u);
    CHECK_EQ(g.run.why, SERVO_LIMRUN_WHY_STALL);
}

TEST_CASE(a_center_run_reads_nothing_and_asks_nothing)
{
    center_rig(CENTER);
    g.cfg.read = true;
    CHECK(!start());
    center_rig(CENTER);
    g.enc = true;
    g.cfg.ask.move = true;
    CHECK(!start());
}

int main(void)
{
    RUN(the_servo_goes_to_the_center_by_the_ramp_rests_and_all_goes_off);
    RUN(a_servo_that_does_not_rest_ends_as_an_error_after_5s);
    RUN(a_stop_and_every_error_end_it_at_once_and_it_is_no_center);
    RUN(a_center_run_reads_nothing_and_asks_nothing);
    return test_summary("servo_center");
}
