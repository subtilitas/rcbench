/*
 * Touch zones as the Dial's encoder and screen button
 * (shared/dial/dial_rtouch.c): left and right thirds turn, the middle
 * presses and holds, a side touch held repeats, a touch that travels is
 * no tap.
 *
 * The failures this is about: a detent on the wrong side of the zone
 * edges (x 119/120 and 240/241 at 360px); a press that is also a hold; a
 * hold from a side zone; a repeat that starts early, runs at the wrong
 * period or goes on after the release; a swipe read as a tap; and a clock
 * wrap inside a press.  The touch is read every 20ms; so are these cases.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "dial_rtouch.h"

/** @brief The read period, ms. */
#define STEP 20u
/** @brief The display's width, pixels. */
#define SIZE 360

/** @brief What a run of reads gave. */
typedef struct {
    int32_t turns; /**< detents, clockwise positive */
    int     press; /**< PRESS reads */
    int     hold;  /**< HOLD reads */
} seen_t;

/** @brief The clock of the case. */
static uint32_t s_now;

/** @brief Read every STEP ms for @p ms with the touch @p down at (x, y).
 *  @param t the state @param down a touch @param x column @param y row
 *  @param ms how long @param out the results, added to */
static void run(dial_rtouch_t *t, bool down, int x, int y, uint32_t ms,
                seen_t *out)
{
    for (uint32_t k = 0; k < ms; k += STEP) {
        int32_t d = 0;
        const unsigned a = dial_rtouch_step(t, down, x, y, s_now, &d);
        out->turns += d;
        out->press += (a & DIAL_RT_PRESS) != 0u;
        out->hold += (a & DIAL_RT_HOLD) != 0u;
        s_now += STEP;
    }
}

/** @brief A touch at (x, y) for @p ms, then one read without it.
 *  @param t the state @param x column @param y row @param ms how long
 *  @return the results */
static seen_t tap(dial_rtouch_t *t, int x, int y, uint32_t ms)
{
    seen_t s = { 0 };
    run(t, true, x, y, ms, &s);
    run(t, false, 0, 0, STEP, &s);
    return s;
}

TEST_CASE(zones_split_at_a_third_of_the_width)
{
    CHECK_EQ(dial_rtouch_zone(SIZE, 0), DIAL_RT_LEFT);
    CHECK_EQ(dial_rtouch_zone(SIZE, 119), DIAL_RT_LEFT);
    CHECK_EQ(dial_rtouch_zone(SIZE, 120), DIAL_RT_MIDDLE);
    CHECK_EQ(dial_rtouch_zone(SIZE, 240), DIAL_RT_MIDDLE);
    CHECK_EQ(dial_rtouch_zone(SIZE, 241), DIAL_RT_RIGHT);
    CHECK_EQ(dial_rtouch_zone(SIZE, 359), DIAL_RT_RIGHT);
    CHECK_EQ(dial_rtouch_zone(240, 79), DIAL_RT_LEFT);
    CHECK_EQ(dial_rtouch_zone(240, 80), DIAL_RT_MIDDLE);
    CHECK_EQ(dial_rtouch_zone(240, 161), DIAL_RT_RIGHT);
}

TEST_CASE(init_refuses_null_and_tiny_sizes)
{
    dial_rtouch_t t;
    CHECK(!dial_rtouch_init(NULL, SIZE));
    CHECK(!dial_rtouch_init(&t, 2));
    CHECK(dial_rtouch_init(&t, SIZE));
    CHECK_EQ(dial_rtouch_step(NULL, true, 0, 0, 0, NULL), 0u);
}

TEST_CASE(a_side_tap_is_one_detent_on_the_release)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 1000u;
    seen_t s = { 0 };
    run(&t, true, 300, 180, 200u, &s);
    CHECK_EQ(s.turns, 0);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.turns, 1);
    s = tap(&t, 30, 180, 200u);
    CHECK_EQ(s.turns, -1);
    CHECK_EQ(s.press, 0);
    CHECK_EQ(s.hold, 0);
}

TEST_CASE(a_side_hold_repeats_from_500ms_every_150ms)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 5000u;
    seen_t s = { 0 };
    /* Reads at 0 to 480ms: nothing yet. */
    run(&t, true, 350, 180, 500u, &s);
    CHECK_EQ(s.turns, 0);
    /* The read at 500ms gives the first detent. */
    run(&t, true, 350, 180, STEP, &s);
    CHECK_EQ(s.turns, 1);
    /* Reads at 520 to 1,980ms: detents due at 650, 800, ..., 1,850ms,
     * 9 more. */
    run(&t, true, 350, 180, 1480u, &s);
    CHECK_EQ(s.turns, 10);
    /* The release gives none, and no hold came. */
    run(&t, false, 0, 0, 200u, &s);
    CHECK_EQ(s.turns, 10);
    CHECK_EQ(s.hold, 0);
    CHECK_EQ(s.press, 0);
}

TEST_CASE(a_late_read_catches_up_on_the_repeat)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    int32_t d = 0;
    CHECK_EQ(dial_rtouch_step(&t, true, 10, 180, 0u, &d), 0u);
    CHECK_EQ(d, 0);
    /* At 950ms the detents of 500, 650, 800 and 950ms are due. */
    dial_rtouch_step(&t, true, 10, 180, 950u, &d);
    CHECK_EQ(d, -4);
    dial_rtouch_step(&t, true, 10, 180, 960u, &d);
    CHECK_EQ(d, 0);
    dial_rtouch_step(&t, true, 10, 180, 1100u, &d);
    CHECK_EQ(d, -1);
}

TEST_CASE(a_middle_tap_is_press_on_the_release)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    run(&t, true, 180, 180, 980u, &s);
    CHECK_EQ(s.press, 0);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.press, 1);
    CHECK_EQ(s.hold, 0);
    CHECK_EQ(s.turns, 0);
}

TEST_CASE(a_middle_hold_of_1000ms_is_hold_once_and_no_press)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    run(&t, true, 180, 180, 1000u, &s);
    CHECK_EQ(s.hold, 0);
    run(&t, true, 180, 180, STEP, &s);
    CHECK_EQ(s.hold, 1);
    run(&t, true, 180, 180, 3000u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.hold, 1);
    CHECK_EQ(s.press, 0);
    CHECK_EQ(s.turns, 0);
}

TEST_CASE(a_touch_that_travels_more_than_30px_gives_nothing)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    /* 30px is still a tap. */
    run(&t, true, 180, 180, 100u, &s);
    run(&t, true, 180, 210, 100u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.press, 1);
    /* 22 x 22 is 31.1px: a swipe in the middle, then held past the hold. */
    s = (seen_t){ 0 };
    run(&t, true, 180, 180, 100u, &s);
    run(&t, true, 202, 202, 100u, &s);
    run(&t, true, 180, 180, 2000u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.press, 0);
    CHECK_EQ(s.hold, 0);
    /* A side touch that repeats, then travels: the repeat stops. */
    s = (seen_t){ 0 };
    run(&t, true, 300, 180, 820u, &s);
    CHECK_EQ(s.turns, 3);
    run(&t, true, 300, 100, 1000u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.turns, 3);
    /* A side swipe before the repeat: no detent on its release. */
    s = (seen_t){ 0 };
    run(&t, true, 250, 180, 100u, &s);
    run(&t, true, 290, 180, 100u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.turns, 0);
}

TEST_CASE(the_zone_is_where_the_touch_went_down)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    /* Down at x 235 (middle), drifts 20px into the right third. */
    run(&t, true, 235, 180, 100u, &s);
    run(&t, true, 255, 180, 100u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.press, 1);
    CHECK_EQ(s.turns, 0);
}

TEST_CASE(a_clock_wrap_inside_a_press_is_handled)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = UINT32_MAX - 400u;
    seen_t s = { 0 };
    run(&t, true, 180, 180, 1100u, &s);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(s.hold, 1);
    CHECK_EQ(s.press, 0);
    s_now = UINT32_MAX - 100u;
    s = tap(&t, 359, 0, 300u);
    CHECK_EQ(s.turns, 1);
}

TEST_CASE(reads_without_a_touch_give_nothing)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    run(&t, false, 180, 180, 5000u, &s);
    CHECK_EQ(s.turns, 0);
    CHECK_EQ(s.press, 0);
    CHECK_EQ(s.hold, 0);
}

int main(void)
{
    RUN(zones_split_at_a_third_of_the_width);
    RUN(init_refuses_null_and_tiny_sizes);
    RUN(a_side_tap_is_one_detent_on_the_release);
    RUN(a_side_hold_repeats_from_500ms_every_150ms);
    RUN(a_late_read_catches_up_on_the_repeat);
    RUN(a_middle_tap_is_press_on_the_release);
    RUN(a_middle_hold_of_1000ms_is_hold_once_and_no_press);
    RUN(a_touch_that_travels_more_than_30px_gives_nothing);
    RUN(the_zone_is_where_the_touch_went_down);
    RUN(a_clock_wrap_inside_a_press_is_handled);
    RUN(reads_without_a_touch_give_nothing);
    return test_summary("dial_rtouch");
}
