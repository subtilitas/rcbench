/**
 * @file
 * @brief Synchronising two servos on one surface, run against a modelled pair.
 *
 * Under test: the two installation errors (a center that is off and a throw
 * that is long) are told apart by measuring current at three positions, and
 * the routine says so rather than inventing a correction when there is
 * nothing to find.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "servo_sim.h"
#include "servo_sync.h"
#include "tick_wrap.h"

#define SAMPLE_MS 5u

static uint32_t run_from(servo_sync_t *sy, servo_pair_t *pair,
                         uint32_t budget_ms, uint32_t t0)
{
    uint32_t t = 0;
    uint16_t a = 1500, b = 1500;
    while (sy->state == SERVO_SYNC_RUNNING && t < budget_ms) {
        const float amps = servo_pair_step(pair, a, b, t0 + t);
        servo_sync_step(sy, amps, t0 + t, &a, &b);
        t += SAMPLE_MS;
    }
    return t;
}

static uint32_t run(servo_sync_t *sy, servo_pair_t *pair, uint32_t budget_ms)
{
    return run_from(sy, pair, budget_ms, 0u);
}

/* What the surface has to absorb, in microseconds, once the corrections the
 * search produced are applied. */
static float residual(const servo_pair_t *pair, const servo_sync_t *sy,
                      int which)
{
    const int32_t c = (int32_t)sy->cfg.center_us;
    const int32_t d = (int32_t)sy->cfg.deflection_us;
    switch (which) {
    case 1:
        return servo_pair_disagreement(
            pair, (uint16_t)(c + d),
            (uint16_t)(c + sy->trim_us + sy->travel_hi_us));
    case -1:
        return servo_pair_disagreement(
            pair, (uint16_t)(c - d),
            (uint16_t)(c + sy->trim_us - sy->travel_lo_us));
    default:
        return servo_pair_disagreement(pair, (uint16_t)c,
                                       (uint16_t)(c + sy->trim_us));
    }
}

static void setup(servo_sync_t *sy, servo_pair_t *pair)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    servo_pair_init(pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_init(sy, &sc);
}

/*
 * After the search, the two servos do not work against each other.
 */
TEST_CASE(after_the_search_the_pair_barely_disagree_anywhere)
{
    servo_sync_t sy;
    servo_pair_t pair;
    setup(&sy, &pair);
    run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);

    /* Two microseconds is well under the scan's own final resolution, and
     * about a twentieth of a degree. */
    for (int w = -1; w <= 1; ++w) {
        const float left = residual(&pair, &sy, w);
        if (left > 2.5f) {
            T_FAIL("%d end still disagrees by %.1f us", w, (double)left);
        }
    }

    /*
     * And the surface is brought back when the search ends.  It finishes at
     * the low end, so a routine that simply stopped would leave a control
     * surface fully deflected on a bench nobody is watching any more.
     */
    uint16_t a = 0, b = 0;
    servo_sync_step(&sy, 0.0f, 0, &a, &b);
    CHECK_EQ(a, 1500);
    CHECK_EQ(b, (uint16_t)(1500 + sy.trim_us));
}

/*
 * Why the search settles before it measures.
 *
 * The scan sweeps servo B across its window in one direction, so a servo that
 * has not arrived is always a step behind where it was told, and a bias in
 * one direction does not average out: it moves the minimum.  On a slow pair
 * that is most of a step, which is most of the correction the search exists
 * to find.
 */
TEST_CASE(a_slow_pair_is_measured_after_it_arrives_not_while_it_travels)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.slew_us_per_ms = 0.16f;   /* a 13us scan step takes most of a window */
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    sc.slew_us_per_ms = 0.14f;   /* told about it, pessimistically */
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);

    /* The same answer as the fast pair: settling is what stops the servos'
     * speed from getting into the result. */
    for (int w = -1; w <= 1; ++w) {
        const float left = residual(&pair, &sy, w);
        if (left > 3.5f) {
            T_FAIL("%d end still disagrees by %.1f us on a slow pair",
                   w, (double)left);
        }
    }
}

/* Without the correction the same pair fights hard. */
TEST_CASE(the_uncorrected_pair_really_was_fighting)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    /* Both commanded identically, which is what an installation without this
     * measurement does. */
    CHECK(servo_pair_disagreement(&pair, 1500, 1500) > 15.0f);
    CHECK(servo_pair_disagreement(&pair, 1800, 1800) > 25.0f);
}

/*
 * An offset error shows at center and a travel error does not, which is what
 * keeps this from being a two-variable search.
 */
TEST_CASE(a_pure_offset_error_is_found_at_center_and_leaves_travel_alone)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.offset_us = 25;
    pc.travel    = 1.0f;      /* the throw is right; only the center is not */
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);

    /* The trim carries the whole correction ... */
    CHECK(sy.trim_us < -20 && sy.trim_us > -30);
    /* ... and the travel is left where it started. */
    CHECK_EQ(sy.travel_hi_us, 300);
    CHECK_EQ(sy.travel_lo_us, 300);
}

/*
 * And the other way round.  A servo whose center is right but whose throw is
 * long agrees at center, so the center stage must find nothing to correct,
 * and say so, rather than moving the trim to chase a travel error.
 */
TEST_CASE(a_pure_travel_error_leaves_the_center_alone)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.offset_us = 0;
    pc.travel    = 1.08f;
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);

    /*
     * The center scan is not flat even though the center is right: moving B
     * away from agreement is what the scan does, so a correct center shows as
     * a clean minimum at zero correction rather than as no minimum at all.
     * That is the difference between "measured, and nothing to change" and
     * "could not measure", and only the second is a fault.
     */
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);
    CHECK(sy.trim_us > -3 && sy.trim_us < 3);

    /* And the travel error, which center could not see, is corrected: a
     * throw 8% long must be commanded 300 / 1.08 = 278us. */
    CHECK(sy.travel_hi_us > 268 && sy.travel_hi_us < 288);
    CHECK(sy.travel_lo_us > 268 && sy.travel_lo_us < 288);
}

/*
 * A pair that is already synchronised must come back with nothing to change,
 * rather than with a small correction assembled out of noise.
 */
TEST_CASE(an_already_synchronised_pair_is_left_alone)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.offset_us = 0;
    pc.travel    = 1.0f;
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);

    CHECK_EQ(sy.state, SERVO_SYNC_DONE);
    CHECK(sy.trim_us > -3 && sy.trim_us < 3);
    CHECK(sy.travel_hi_us > 295 && sy.travel_hi_us < 305);
    CHECK(sy.travel_lo_us > 295 && sy.travel_lo_us < 305);
    /* Nothing to gain, and it says so: the best and worst of the center scan
     * differ only by what moving B away from agreement costs. */
    CHECK(residual(&pair, &sy, 0) < 3.0f);
}

/* A sensor too coarse to see the disagreement gives the same answer, and that
 * is the right answer: it cannot tell, and it says it cannot tell. */
TEST_CASE(a_sensor_that_cannot_see_the_fight_says_so)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.fight_a_per_us = 0.0004f;    /* 40us of fight is 16mA */
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);

    CHECK_EQ(sy.state, SERVO_SYNC_FAULT);
    CHECK_EQ(sy.fault, SERVO_SYNC_FAULT_NO_MINIMUM);
}

/* The two ends are searched separately, so an installation whose throw is
 * long one way and short the other is corrected both ways. */
TEST_CASE(the_two_ends_get_their_own_corrections)
{
    servo_sync_t sy;
    servo_pair_t pair;
    setup(&sy, &pair);
    run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);

    /* B's throw is 6% long, so it must be commanded about 6% less: 300us
     * becomes roughly 283. Both ends, because both were measured. */
    CHECK(sy.travel_hi_us < 295 && sy.travel_hi_us > 270);
    CHECK(sy.travel_lo_us < 295 && sy.travel_lo_us > 270);
}

TEST_CASE(the_hard_ceiling_aborts_the_search)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.free_a = 5.0f;          /* over the ceiling before it starts */
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 60000);

    CHECK_EQ(sy.state, SERVO_SYNC_FAULT);
    CHECK_EQ(sy.fault, SERVO_SYNC_FAULT_OVERCURRENT);
    /* And it does not leave the surface deflected. */
    uint16_t a = 0, b = 0;
    servo_sync_step(&sy, 0.0f, 0, &a, &b);
    CHECK_EQ(a, 1500);
}

TEST_CASE(the_search_takes_a_workable_amount_of_time)
{
    servo_sync_t sy;
    servo_pair_t pair;
    setup(&sy, &pair);
    const uint32_t took = run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);
    /* Three stages of three rounds of seven points at 250ms is about 16s.
     * The bound holds the procedure to that. */
    CHECK(took < 20000);
}

TEST_CASE(progress_runs_from_nothing_to_all_of_it)
{
    servo_sync_t sy;
    servo_pair_t pair;
    setup(&sy, &pair);
    CHECK_NEAR(servo_sync_progress(&sy), 0.0f, 0.001f);
    run(&sy, &pair, 300000);
    CHECK_NEAR(servo_sync_progress(&sy), 1.0f, 0.001f);
}

/*
 * A correction beyond the first window's reach (40 + 13 + 4 = 57us with the
 * defaults) puts the lowest point of the first scan at the window's end.
 * That point is the reach of the window, not the answer: a fault, not DONE
 * with a trim of 57.
 */
TEST_CASE(a_minimum_at_the_edge_of_the_window_is_no_answer)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    pc.offset_us = -100;       /* the trim wanted is +100us: out of reach */
    pc.travel    = 1.0f;
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);

    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_FAULT);
    CHECK_EQ(sy.fault, SERVO_SYNC_FAULT_NO_MINIMUM);

    /* The same at the other end of the window. */
    pc.offset_us = 100;
    servo_pair_init(&pair, &pc);
    servo_sync_init(&sy, &sc);
    run(&sy, &pair, 300000);
    CHECK_EQ(sy.state, SERVO_SYNC_FAULT);
    CHECK_EQ(sy.fault, SERVO_SYNC_FAULT_NO_MINIMUM);
}

/* No command leaves 500 to 2500us. */
TEST_CASE(no_command_leaves_the_pulse_range)
{
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 2400);
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);
    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 2400);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    uint16_t a = 0, b = 0;
    uint16_t hi = 0;
    uint32_t t = 0;
    while (sy.state == SERVO_SYNC_RUNNING && t < 300000u) {
        servo_sync_step(&sy, servo_pair_step(&pair, a, b, t), t, &a, &b);
        hi = (a > hi) ? a : hi;
        hi = (b > hi) ? b : hi;
        t += SAMPLE_MS;
    }
    CHECK(hi <= 2500u);
    CHECK(a >= 500u && b >= 500u);
}

/* A reading that is not a number is not under the ceiling. */
TEST_CASE(a_current_that_is_not_a_number_stops_the_search)
{
    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    servo_sync_step(&sy, 0.1f, 0u, NULL, NULL);
    servo_sync_step(&sy, NAN, 5u, NULL, NULL);
    CHECK_EQ(sy.state, SERVO_SYNC_FAULT);
    CHECK_EQ(sy.fault, SERVO_SYNC_FAULT_OVERCURRENT);
}

/* A scan of no round is one round: progress then runs from 0 to 1. */
TEST_CASE(a_scan_of_no_round_is_one_round)
{
    servo_sync_cfg_t sc;
    servo_sync_defaults(&sc, 1500);
    sc.rounds = 0;
    servo_sync_t sy;
    servo_sync_init(&sy, &sc);
    CHECK_EQ(sy.cfg.rounds, 1);
    servo_pair_cfg_t pc;
    servo_pair_defaults(&pc, 1500);
    servo_pair_t pair;
    servo_pair_init(&pair, &pc);
    uint16_t a = 1500, b = 1500;
    uint32_t t = 0;
    float most = 0.0f;
    while (sy.state == SERVO_SYNC_RUNNING && t < 300000u) {
        servo_sync_step(&sy, servo_pair_step(&pair, a, b, t), t, &a, &b);
        const float p = servo_sync_progress(&sy);
        most = (p > most) ? p : most;
        t += SAMPLE_MS;
    }
    CHECK(most > 0.3f);
    CHECK_NEAR(servo_sync_progress(&sy), 1.0f, 0.001f);
}

TEST_CASE(null_arguments_are_refused_rather_than_dereferenced)
{
    servo_sync_defaults(NULL, 1500);
    servo_sync_init(NULL, NULL);
    servo_pair_defaults(NULL, 1500);
    servo_pair_init(NULL, NULL);
    servo_sync_step(NULL, 0.0f, 0, NULL, NULL);
    CHECK_NEAR(servo_sync_progress(NULL), 0.0f, 0.001f);
    CHECK_NEAR(servo_pair_step(NULL, 1500, 1500, 0), 0.0f, 0.001f);
    CHECK_NEAR(servo_pair_disagreement(NULL, 1500, 1500), 0.0f, 0.001f);
}

/* The search's settle and measure times are differences of two times: a
 * search with the 2^32ms wrap inside it gives the corrections a search at
 * tick 0 gives, after the same time. */
static servo_sync_t g_at_0;
static uint32_t     g_at_0_ms;

static void a_search_gives_its_corrections(uint32_t t0)
{
    servo_sync_t sy;
    servo_pair_t pair;
    setup(&sy, &pair);
    const uint32_t took = run_from(&sy, &pair, 300000, t0);
    CHECK_EQ(sy.state, SERVO_SYNC_DONE);
    if (t0 == 0u) {
        g_at_0    = sy;
        g_at_0_ms = took;
    } else {
        CHECK_EQ(took, g_at_0_ms);
        CHECK_EQ(sy.trim_us, g_at_0.trim_us);
        CHECK_EQ(sy.travel_hi_us, g_at_0.travel_hi_us);
        CHECK_EQ(sy.travel_lo_us, g_at_0.travel_lo_us);
        CHECK((uint32_t)(t0 + took) < t0);      /* it did wrap */
    }
}

TEST_CASE(a_search_takes_the_same_time_across_the_tick_wrap)
{
    /* Each start puts the wrap in another settle or measure of the search:
     * 1ms, 130ms and 2501ms after the start. */
    static const uint32_t k_before[] = { 1u, 130u, 2501u };
    for (unsigned i = 0; i < sizeof(k_before) / sizeof(k_before[0]); ++i) {
        at_tick_0_and_before_the_wrap(a_search_gives_its_corrections,
                                      k_before[i]);
    }
}

int main(void)
{
    RUN(the_uncorrected_pair_really_was_fighting);
    RUN(a_slow_pair_is_measured_after_it_arrives_not_while_it_travels);
    RUN(after_the_search_the_pair_barely_disagree_anywhere);
    RUN(a_pure_offset_error_is_found_at_center_and_leaves_travel_alone);
    RUN(a_pure_travel_error_leaves_the_center_alone);
    RUN(an_already_synchronised_pair_is_left_alone);
    RUN(a_sensor_that_cannot_see_the_fight_says_so);
    RUN(the_two_ends_get_their_own_corrections);
    RUN(the_hard_ceiling_aborts_the_search);
    RUN(a_minimum_at_the_edge_of_the_window_is_no_answer);
    RUN(no_command_leaves_the_pulse_range);
    RUN(a_current_that_is_not_a_number_stops_the_search);
    RUN(a_scan_of_no_round_is_one_round);
    RUN(the_search_takes_a_workable_amount_of_time);
    RUN(progress_runs_from_nothing_to_all_of_it);
    RUN(null_arguments_are_refused_rather_than_dereferenced);
    RUN(a_search_takes_the_same_time_across_the_tick_wrap);
    return test_summary("servo_sync");
}
