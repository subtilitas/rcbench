/**
 * @file
 * @brief The ramp of a run's moves (servo_ramp.h).
 *
 * Under test: 500us in 1.0s at any rate of calls; a late call and a missed
 * one; the first target from a pulse not known; a move of one step; a new
 * target and a reversal in the middle; the ends of the pulse range; a drop;
 * the clock's wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "servo_ramp.h"

/* The largest pulse step: 50ms at 0.5us a ms. */
#define LATE_US (SERVO_RAMP_US * SERVO_RAMP_LATE_MS / SERVO_RAMP_MS)

/* Steps every @p dt ms until the move is out; returns when, ms after @p t0,
 * and checks every pulse on the way from @p from to @p to. */
static uint32_t run_out(servo_ramp_t *r, uint16_t from, uint16_t to,
                        uint32_t t0, uint32_t dt)
{
    uint16_t last = from;
    for (uint32_t k = 0; k < 200000u; k += dt) {
        uint16_t us = 0u;
        bool arrived = false;
        if (!servo_ramp_step(r, t0 + k, &us, &arrived)) {
            CHECK(!arrived);
            continue;
        }
        CHECK(abs((int)us - (int)last) <= (int)LATE_US);
        CHECK(to >= from ? (us >= last && us <= to)
                         : (us <= last && us >= to));
        last = us;
        if (us == to && !servo_ramp_moving(r)) {
            CHECK(arrived);
            return k;
        }
        CHECK(!arrived);
    }
    CHECK(false);
    return 0u;
}

TEST_CASE(a_move_of_500us_takes_a_second_at_any_rate_of_calls)
{
    static const uint32_t k_dt[] = { 1u, 5u, 16u, 20u, 33u, 50u };
    for (size_t i = 0; i < sizeof(k_dt) / sizeof(k_dt[0]); ++i) {
        for (int down = 0; down < 2; ++down) {
            servo_ramp_t r;
            memset(&r, 0, sizeof(r));
            servo_ramp_at(&r, 1500u, 0u);
            const uint16_t to = down ? 1000u : 2000u;
            servo_ramp_to(&r, to, 5000u);
            CHECK(servo_ramp_moving(&r));
            /* The first step goes out at the command: 980ms, and up to one
             * call more. */
            const uint32_t took = run_out(&r, 1500u, to, 5000u, k_dt[i]);
            CHECK(took >= 980u);
            CHECK(took <= 980u + k_dt[i]);
        }
    }
}

TEST_CASE(a_late_call_goes_on_with_the_ramp_and_never_jumps)
{
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    servo_ramp_at(&r, 1500u, 0u);
    servo_ramp_to(&r, 2000u, 100u);
    uint16_t us = 0u;
    CHECK(servo_ramp_step(&r, 100u, &us, NULL));
    CHECK_EQ(us, 1510u);
    /* Not on time yet: nothing, and the time is not lost. */
    CHECK(!servo_ramp_step(&r, 119u, &us, NULL));
    CHECK(servo_ramp_step(&r, 120u, &us, NULL));
    CHECK_EQ(us, 1520u);
    CHECK(servo_ramp_step(&r, 150u, &us, NULL));    /* 30ms: 15us */
    CHECK_EQ(us, 1535u);
    CHECK(servo_ramp_step(&r, 200u, &us, NULL));    /* 50ms: 25us */
    CHECK_EQ(us, 1560u);
    CHECK(servo_ramp_step(&r, 251u, &us, NULL));    /* 51ms: as 50 */
    CHECK_EQ(us, 1585u);
    CHECK(servo_ramp_step(&r, 60251u, &us, NULL));  /* a minute: as 50ms */
    CHECK_EQ(us, 1610u);
    CHECK(servo_ramp_moving(&r));
    CHECK(servo_ramp_step(&r, 60271u, &us, NULL));  /* and on at the rate */
    CHECK_EQ(us, 1620u);
}

TEST_CASE(the_first_target_from_a_pulse_not_known_goes_out_at_once)
{
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    uint16_t us = 0u;
    bool arrived = true;
    CHECK(!servo_ramp_step(&r, 0u, &us, &arrived));
    CHECK(!arrived);
    servo_ramp_to(&r, 1500u, 0u);
    CHECK(!servo_ramp_moving(&r));
    CHECK(servo_ramp_step(&r, 0u, &us, &arrived));
    CHECK_EQ(us, 1500u);
    CHECK(!arrived);
    CHECK(!servo_ramp_step(&r, 1000u, &us, NULL));
    /* From there on it is known. */
    servo_ramp_to(&r, 1000u, 1000u);
    CHECK(servo_ramp_moving(&r));
    CHECK(servo_ramp_step(&r, 1000u, &us, NULL));
    CHECK_EQ(us, 1490u);
}

TEST_CASE(a_move_of_one_step_is_no_ramp)
{
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    uint16_t us = 0u;
    bool arrived = true;
    servo_ramp_at(&r, 1500u, 0u);
    servo_ramp_to(&r, 1510u, 0u);
    CHECK(!servo_ramp_moving(&r));
    CHECK(servo_ramp_step(&r, 0u, &us, &arrived));
    CHECK_EQ(us, 1510u);
    CHECK(!arrived);
    servo_ramp_to(&r, 1521u, 200u);
    CHECK(servo_ramp_moving(&r));
    CHECK(servo_ramp_step(&r, 200u, &us, &arrived));
    CHECK_EQ(us, 1520u);
    CHECK(!arrived);
    CHECK(servo_ramp_step(&r, 220u, &us, &arrived));
    CHECK_EQ(us, 1521u);
    CHECK(arrived);
    /* The pulse it stands at goes out once more. */
    servo_ramp_to(&r, 1521u, 400u);
    CHECK(!servo_ramp_moving(&r));
    CHECK(servo_ramp_step(&r, 400u, &us, NULL));
    CHECK_EQ(us, 1521u);
    CHECK(!servo_ramp_step(&r, 600u, &us, NULL));
}

TEST_CASE(a_reversal_starts_where_the_ramp_stands)
{
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    uint16_t us = 0u;
    servo_ramp_at(&r, 1500u, 0u);
    servo_ramp_to(&r, 2000u, 0u);
    for (uint32_t t = 0; t < 400u; t += 20u) {
        CHECK(servo_ramp_step(&r, t, &us, NULL));
    }
    CHECK_EQ(us, 1700u);
    servo_ramp_to(&r, 1000u, 385u);
    /* A new target brings no step forward: 5ms after the last pulse there
     * is none, however often it changes. */
    for (int k = 0; k < 100; ++k) {
        servo_ramp_to(&r, k % 2 ? 1000u : 2000u, 385u);
        CHECK(!servo_ramp_step(&r, 385u, &us, NULL));
    }
    CHECK_EQ(run_out(&r, 1700u, 1000u, 400u, 20u), 1380u);
}

TEST_CASE(the_ends_of_the_pulse_range_are_reached_and_not_passed)
{
    static const uint16_t k_end[] = { 0u, 400u, 500u, 2500u, 65535u };
    for (size_t i = 0; i < sizeof(k_end) / sizeof(k_end[0]); ++i) {
        servo_ramp_t r;
        memset(&r, 0, sizeof(r));
        servo_ramp_at(&r, 1503u, 0u);
        servo_ramp_to(&r, k_end[i], 0u);
        (void)run_out(&r, 1503u, k_end[i], 0u, 33u);
        uint16_t us = 0u;
        CHECK(!servo_ramp_step(&r, 400000u, &us, NULL));
    }
}

TEST_CASE(a_dropped_ramp_sends_nothing_more)
{
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    uint16_t us = 0u;
    servo_ramp_at(&r, 1500u, 0u);
    servo_ramp_to(&r, 2000u, 0u);
    CHECK(servo_ramp_step(&r, 0u, &us, NULL));
    servo_ramp_drop(&r);
    CHECK(!servo_ramp_moving(&r));
    us = 7u;
    for (uint32_t t = 0; t < 3000u; t += 10u) {
        CHECK(!servo_ramp_step(&r, t, &us, NULL));
    }
    CHECK_EQ(us, 7u);
}

TEST_CASE(a_ramp_across_the_clocks_wrap_is_as_at_tick_0)
{
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    const uint32_t t0 = 0u - 500u;
    servo_ramp_at(&r, 1500u, t0 - 3000u);
    servo_ramp_to(&r, 1000u, t0);
    CHECK_EQ(run_out(&r, 1500u, 1000u, t0, 20u), 980u);
}

TEST_CASE(null_is_no_ramp)
{
    uint16_t us = 0u;
    servo_ramp_at(NULL, 1500u, 0u);
    servo_ramp_to(NULL, 1500u, 0u);
    servo_ramp_drop(NULL);
    CHECK(!servo_ramp_step(NULL, 0u, &us, NULL));
    CHECK(!servo_ramp_moving(NULL));
    servo_ramp_t r;
    memset(&r, 0, sizeof(r));
    servo_ramp_to(&r, 1500u, 0u);
    CHECK(servo_ramp_step(&r, 0u, NULL, NULL));
}

/* The larger half in 1.0s, at most 500us: a slow rate loses nothing over
 * its ramp, the first pulse is 10us at every rate, and no range, the empty
 * one included, stops a ramp. */
TEST_CASE(the_rate_follows_the_pulse_range)
{
    static const struct {
        uint16_t min, center, max, rate;
    } k_p[] = {
        { 660u, 760u, 860u, 100u },    { 410u, 760u, 1110u, 350u },
        { 1000u, 1500u, 2000u, 500u }, { 800u, 1500u, 2200u, 500u },
        { 1000u, 1500u, 1700u, 500u }, { 1400u, 1500u, 1833u, 333u },
        { 1167u, 1500u, 1600u, 333u }, { 750u, 1500u, 2250u, 500u },
        { 1499u, 1500u, 1501u, 1u },   { 1500u, 1500u, 1500u, 500u },
        { 2000u, 1500u, 1000u, 500u },
    };
    static const uint32_t k_dt[] = { 1u, 7u, 20u, 33u, 50u };
    for (size_t i = 0; i < sizeof(k_p) / sizeof(k_p[0]); ++i) {
        for (size_t n = 0; n < sizeof(k_dt) / sizeof(k_dt[0]); ++n) {
            servo_ramp_t r;
            memset(&r, 0, sizeof(r));
            servo_ramp_rate(&r, k_p[i].min, k_p[i].center, k_p[i].max);
            servo_ramp_drop(&r);
            servo_ramp_at(&r, 1000u, 0u);
            /* 10us and 0.9s of the rate, as whole us. */
            const uint32_t way = 10u + k_p[i].rate * 9u / 10u;
            servo_ramp_to(&r, (uint16_t)(1000u + way), 100u);
            uint16_t us = 0u;
            CHECK(servo_ramp_step(&r, 100u, &us, NULL));
            CHECK_EQ(us, way < 10u ? 1000u + way : 1010u);
            uint32_t k = 0u;
            while (servo_ramp_moving(&r) && k < 5000u) {
                k += k_dt[n];
                (void)servo_ramp_step(&r, 100u + k, &us, NULL);
                /* Never past what the time gives. */
                CHECK((us - 1010u) * 1000u <= k_p[i].rate * k);
            }
            CHECK_EQ(us, 1000u + way);
            CHECK(k <= 900u + 2u * SERVO_RAMP_TICK_MS + k_dt[n]);
            CHECK(way == 10u || k + 10u >= (way - 10u) * 1000u / k_p[i].rate);
            /* A position of a limit search: one pulse, at every rate. */
            servo_ramp_to(&r, (uint16_t)(1010u + way), 90000u);
            CHECK(!servo_ramp_moving(&r));
            CHECK(servo_ramp_step(&r, 90000u, &us, NULL));
            CHECK_EQ(us, 1010u + way);
            CHECK(!servo_ramp_step(&r, 91000u, &us, NULL));
        }
    }
    servo_ramp_rate(NULL, 1000u, 1500u, 2000u);
}

int main(void)
{
    RUN(the_rate_follows_the_pulse_range);
    RUN(a_move_of_500us_takes_a_second_at_any_rate_of_calls);
    RUN(a_late_call_goes_on_with_the_ramp_and_never_jumps);
    RUN(the_first_target_from_a_pulse_not_known_goes_out_at_once);
    RUN(a_move_of_one_step_is_no_ramp);
    RUN(a_reversal_starts_where_the_ramp_stands);
    RUN(the_ends_of_the_pulse_range_are_reached_and_not_passed);
    RUN(a_dropped_ramp_sends_nothing_more);
    RUN(a_ramp_across_the_clocks_wrap_is_as_at_tick_0);
    RUN(null_is_no_ramp);
    return test_summary("servo_ramp");
}
