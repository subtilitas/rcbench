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
    /* The release's read at 2,000ms gives the detent due then, and no
     * hold came. */
    run(&t, false, 0, 0, 200u, &s);
    CHECK_EQ(s.turns, 11);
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

TEST_CASE(a_release_read_at_the_hold_time_is_hold_not_press)
{
    dial_rtouch_t t;
    int32_t d = 0;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    /* Reads at 0 to 980ms see the touch; the read at 1,000ms sees none. */
    run(&t, true, 180, 180, 1000u, &s);
    CHECK_EQ(dial_rtouch_step(&t, false, 0, 0, 1000u, &d), DIAL_RT_HOLD);
    CHECK_EQ(s.press, 0);
    CHECK_EQ(s.hold, 0);
    /* A delayed read across the hold time: HOLD, not PRESS. */
    CHECK_EQ(dial_rtouch_step(&t, true, 180, 180, 5000u, &d), 0u);
    CHECK_EQ(dial_rtouch_step(&t, false, 0, 0, 6500u, &d), DIAL_RT_HOLD);
    CHECK_EQ(d, 0);
    /* A release read at 999ms is still PRESS. */
    CHECK_EQ(dial_rtouch_step(&t, true, 180, 180, 8000u, &d), 0u);
    CHECK_EQ(dial_rtouch_step(&t, false, 0, 0, 8999u, &d), DIAL_RT_PRESS);
}

TEST_CASE(a_side_release_read_after_500ms_gives_the_due_detents)
{
    dial_rtouch_t t;
    int32_t d = 0;
    dial_rtouch_init(&t, SIZE);
    CHECK_EQ(dial_rtouch_step(&t, true, 300, 180, 0u, &d), 0u);
    /* Released, read at 950ms: the detents of 500, 650, 800, 950ms. */
    CHECK_EQ(dial_rtouch_step(&t, false, 0, 0, 950u, &d), 0u);
    CHECK_EQ(d, 4);
    CHECK_EQ(dial_rtouch_step(&t, true, 10, 180, 2000u, &d), 0u);
    CHECK_EQ(dial_rtouch_step(&t, false, 0, 0, 2499u, &d), 0u);
    CHECK_EQ(d, -1);
}

/**
 * @brief A touch down at 0ms at (x, 180), read again at @p at.
 * @param x    column
 * @param at   the second read's time, ms
 * @param down the second read sees the touch
 * @param d    receives its detents
 * @return what the second read gave
 */
static unsigned second_read(int x, uint32_t at, bool down, int32_t *d)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    (void)dial_rtouch_step(&t, true, x, 180, 0u, d);
    return dial_rtouch_step(&t, down, x, 180, at, d);
}

TEST_CASE(every_time_edge_answers_the_same_held_or_released)
{
    int32_t d = 0;
    /* The middle's hold: 999ms, 1,000ms and 1,001ms. */
    CHECK_EQ(second_read(180, DIAL_RT_HOLD_MS - 1u, false, &d), DIAL_RT_PRESS);
    CHECK_EQ(second_read(180, DIAL_RT_HOLD_MS, false, &d), DIAL_RT_HOLD);
    CHECK_EQ(second_read(180, DIAL_RT_HOLD_MS + 1u, false, &d), DIAL_RT_HOLD);
    CHECK_EQ(second_read(180, DIAL_RT_HOLD_MS - 1u, true, &d), 0u);
    CHECK_EQ(second_read(180, DIAL_RT_HOLD_MS, true, &d), DIAL_RT_HOLD);
    CHECK_EQ(second_read(180, DIAL_RT_HOLD_MS + 1u, true, &d), DIAL_RT_HOLD);
    CHECK_EQ(d, 0);
    /* A side's repeat start, 499ms to 501ms, and its second detent,
     * 649ms to 651ms: released and held give the same count. */
    static const struct { uint32_t at; int32_t held; int32_t rel; } k[] = {
        { 499u, 0, 1 }, { 500u, 1, 1 }, { 501u, 1, 1 },
        { 649u, 1, 1 }, { 650u, 2, 2 }, { 651u, 2, 2 },
    };
    for (unsigned i = 0; i < sizeof k / sizeof k[0]; ++i) {
        CHECK_EQ(second_read(300, k[i].at, true, &d), 0u);
        CHECK_EQ(d, k[i].held);
        CHECK_EQ(second_read(300, k[i].at, false, &d), 0u);
        CHECK_EQ(d, k[i].rel);
        CHECK_EQ(second_read(30, k[i].at, false, &d), 0u);
        CHECK_EQ(d, -k[i].rel);
    }
}

TEST_CASE(the_travel_edge_is_30px_on_either_axis_and_both_zones)
{
    static const int moves[][2] = { { 30, 0 }, { -30, 0 }, { 0, 30 },
                                    { 0, -30 }, { 18, 24 } };
    for (unsigned i = 0; i < sizeof moves / sizeof moves[0]; ++i) {
        for (int over = 0; over < 2; ++over) {
            const int dx = moves[i][0] + (over && moves[i][0] != 0
                                          ? (moves[i][0] > 0 ? 1 : -1) : 0);
            const int dy = moves[i][1] + (over && moves[i][0] == 0
                                          ? (moves[i][1] > 0 ? 1 : -1) : 0);
            dial_rtouch_t t;
            int32_t d = 0;
            dial_rtouch_init(&t, SIZE);
            (void)dial_rtouch_step(&t, true, 180, 180, 0u, &d);
            (void)dial_rtouch_step(&t, true, 180 + dx, 180 + dy, 100u, &d);
            CHECK_EQ(dial_rtouch_step(&t, false, 0, 0, 200u, &d),
                     over ? 0u : DIAL_RT_PRESS);
            dial_rtouch_init(&t, SIZE);
            (void)dial_rtouch_step(&t, true, 300, 180, 0u, &d);
            (void)dial_rtouch_step(&t, true, 300 + dx, 180 + dy, 100u, &d);
            (void)dial_rtouch_step(&t, false, 0, 0, 200u, &d);
            CHECK_EQ(d, over ? 0 : 1);
        }
    }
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

TEST_CASE(the_middle_held_counts_up_to_the_hold_and_no_further)
{
    dial_rtouch_t t;
    dial_rtouch_init(&t, SIZE);
    s_now = 0u;
    seen_t s = { 0 };
    CHECK_EQ(dial_rtouch_held_ms(&t, s_now), 0u);
    run(&t, true, 180, 180, 600u, &s);     /* reads at 0 to 580ms */
    CHECK_EQ(dial_rtouch_held_ms(&t, 580u), 580u);
    CHECK_EQ(dial_rtouch_held_ms(&t, 600u), 600u);
    run(&t, true, 180, 180, 420u, &s);     /* the HOLD at 1000ms */
    CHECK_EQ(s.hold, 1);
    CHECK_EQ(dial_rtouch_held_ms(&t, s_now), 0u);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(dial_rtouch_held_ms(&t, s_now), 0u);
    /* A side zone, a touch that travelled, and no state count nothing. */
    run(&t, true, 20, 180, 300u, &s);
    CHECK_EQ(dial_rtouch_held_ms(&t, s_now), 0u);
    run(&t, false, 0, 0, STEP, &s);
    run(&t, true, 180, 180, 100u, &s);
    run(&t, true, 180, 240, 100u, &s);
    CHECK_EQ(dial_rtouch_held_ms(&t, s_now), 0u);
    run(&t, false, 0, 0, STEP, &s);
    CHECK_EQ(dial_rtouch_held_ms(NULL, s_now), 0u);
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
    RUN(a_release_read_at_the_hold_time_is_hold_not_press);
    RUN(a_side_release_read_after_500ms_gives_the_due_detents);
    RUN(every_time_edge_answers_the_same_held_or_released);
    RUN(the_travel_edge_is_30px_on_either_axis_and_both_zones);
    RUN(the_zone_is_where_the_touch_went_down);
    RUN(a_clock_wrap_inside_a_press_is_handled);
    RUN(reads_without_a_touch_give_nothing);
    RUN(the_middle_held_counts_up_to_the_hold_and_no_further);
    return test_summary("dial_rtouch");
}
