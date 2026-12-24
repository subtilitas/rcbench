/*
 * The limit search, run against a modelled servo on a modelled surface.
 *
 * Under test: the search finds an endpoint on the free side of the stop, it
 * says so rather than guessing when there is nothing to find, and each of the
 * three protections stops it.  This is the one routine in the project that
 * drives a servo toward something solid.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "servo_limit.h"
#include "servo_sim.h"
#include "tick_wrap.h"

#define SAMPLE_MS 5u   /* a 200Hz current sensor */

/* Run the search to a conclusion, or until it has plainly hung.  Returns the
 * number of milliseconds it took. */
static uint32_t search_from(servo_limit_t *lf, servo_sim_t *sim,
                            uint32_t budget_ms, uint32_t t0)
{
    uint32_t t = 0;
    uint16_t cmd = lf->cmd_us;
    while (lf->state == SERVO_LIMIT_RUNNING && t < budget_ms) {
        const float a = servo_sim_step(sim, cmd, t0 + t);
        cmd = servo_limit_step(lf, a, t0 + t);
        t += SAMPLE_MS;
    }
    return t;
}

static uint32_t search(servo_limit_t *lf, servo_sim_t *sim, uint32_t budget_ms)
{
    return search_from(lf, sim, budget_ms, 0u);
}

static void setup(servo_limit_t *lf, servo_sim_t *sim, bool positive)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    servo_sim_init(sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, positive);
    servo_limit_init(lf, &lc);
}

TEST_CASE(it_finds_the_upper_stop_and_stops_short_of_it)
{
    servo_limit_t lf;
    servo_sim_t sim;
    setup(&lf, &sim, true);

    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);

    /*
     * The exact number, not a window: the model is deterministic, and a
     * window wide enough to be comfortable also accepts the position that
     * bound instead of the last free one, or a missing backoff.
     *
     *   baseline          0.12A free
     *   knee needs        > 0.12 x 1.8 = 0.216 and > 0.12 + 0.15 = 0.27
     *   the model gives   0.12 + 2.28 x over/45A
     *   so it binds at    over > 3us, i.e. the first step past 1880
     *   steps of 10 from 1500 put that step at 1890, last free at 1880
     *   backoff 25        1880 - 25 = 1855
     */
    CHECK_EQ(lf.limit_us, 1855);
    CHECK(lf.limit_us < 1880);          /* and on the free side, said plainly */
}

TEST_CASE(it_finds_the_lower_stop_the_same_way)
{
    servo_limit_t lf;
    servo_sim_t sim;
    setup(&lf, &sim, false);

    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    /* The mirror of the above: last free at 1150, bound at 1140, backed off
     * by 25 in the other direction. */
    CHECK_EQ(lf.limit_us, 1175);
    CHECK(lf.limit_us > 1150);
}

/*
 * The two stops are not mirror images about the servo's center once a horn
 * and a pushrod are involved, so each end is reported as its own number.
 */
TEST_CASE(the_two_ends_are_found_independently_and_are_not_symmetric)
{
    servo_limit_t up, down;
    servo_sim_t s1, s2;
    setup(&up, &s1, true);
    setup(&down, &s2, false);
    search(&up, &s1, 60000);
    search(&down, &s2, 60000);

    CHECK_EQ(up.state, SERVO_LIMIT_FOUND);
    CHECK_EQ(down.state, SERVO_LIMIT_FOUND);

    const int32_t out = (int32_t)up.limit_us - 1500;
    const int32_t in  = 1500 - (int32_t)down.limit_us;
    /* 1880 and 1150 about 1500: 380 out against 350 back. */
    CHECK(out != in);
}

/* A surface that is free over the whole permitted travel is reported
 * as that, not as a limit that happens to equal the travel ceiling. */
TEST_CASE(a_surface_that_never_binds_is_reported_rather_than_guessed_at)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.stop_lo_us = 500;      /* nothing to hit inside the search range */
    sc.stop_hi_us = 2500;
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 120000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_NO_LIMIT);
}

/*
 * Protection one: a servo whose stall current is above the ceiling trips it,
 * wherever that happens rather than at the end of a measurement window.
 */
TEST_CASE(the_hard_ceiling_aborts_wherever_it_is_crossed)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.bind_us = 8;           /* a stiff linkage: straight to stall */
    sc.stall_a = 6.0f;
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.hard_limit_a = 1.5f;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_OVERCURRENT);
    /* And it does not leave the surface deflected against the stop. */
    CHECK_EQ(lf.cmd_us, 1500);
}

/*
 * Protection two: elevated current under the hard ceiling is not enough to
 * abort and not a knee the search acts on if the knee test is set too high,
 * so without its own timer it is held indefinitely.  The stall timer covers
 * that combination.
 */
TEST_CASE(elevated_current_under_the_ceiling_still_times_out)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.stall_a = 1.0f;
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.hard_limit_a  = 5.0f;   /* never reached */
    lc.knee_ratio    = 50.0f;  /* the knee test is disabled by being absurd */
    lc.knee_margin_a = 50.0f;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    /*
     * With the knee blind, nothing else stops the search walking into the
     * stop and staying there.  The stall timer must fire rather than let the
     * search run its travel out with the servo pushing the whole way.
     */
    lc.stall_above_a = 0.5f;   /* the sim stalls at 1.0A */
    servo_limit_init(&lf, &lc);
    search(&lf, &sim, 120000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_STALL);
    CHECK_EQ(lf.cmd_us, 1500);
}

/* Ordinary work does not trip the stall timer: the whole of a normal search
 * sits below the threshold, including the step that finds the knee. */
TEST_CASE(a_normal_search_never_trips_the_stall_timer)
{
    servo_limit_t lf;
    servo_sim_t sim;
    setup(&lf, &sim, true);
    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    CHECK(lf.fault != SERVO_LIMIT_FAULT_STALL);
}

/* Protection three, and the one the method rests on: a step small enough that
 * the search cannot jump from free to hard against the stop. */
TEST_CASE(a_step_too_coarse_to_meet_the_knee_is_caught_by_the_ceiling)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.bind_us = 5;
    sc.slew_us_per_ms = 2.0f;   /* 200us arrive within the settle time */
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.step_us      = 200;      /* four times the width of the knee */
    lc.hard_limit_a = 1.5f;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 60000);
    /* Either outcome is acceptable; silently reporting a limit is not. */
    CHECK(lf.state != SERVO_LIMIT_RUNNING);
    if (lf.state == SERVO_LIMIT_FOUND) {
        T_FAIL("a 200 us step reported a limit it cannot have resolved");
    }
}

/*
 * The baseline is taken from more than one position.  A surface with preload
 * draws more at center than a few degrees out, and a baseline taken from that
 * single reading sits high enough to hide a real knee.
 */
TEST_CASE(a_preloaded_center_does_not_blind_the_search)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    /*
     * The low stop is above the center the search starts from, so the servo
     * is already pushing at its first position and unloads as soon as it
     * steps away.  A stop just below center (1495) loads nothing and tests
     * the ordinary case.
     */
    sc.stop_lo_us = 1505;
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    /*
     * The same 1855 as the unloaded case: averaging the loaded center with
     * the two free positions after it puts the baseline at 0.20A, and the
     * knee still lands on the step past 1880.  Taking the baseline from the
     * center alone puts it at 0.37A, which needs 0.67A to beat; the first
     * bound step only reaches 0.63, so the search walks one step further
     * into the stop and answers 1865.
     */
    CHECK_EQ(lf.limit_us, 1855);
}

/* Noise must not be mistaken for a knee: the ratio and the margin have to
 * agree, and neither alone survives a quiet sensor on a large servo. */
TEST_CASE(sensor_noise_alone_does_not_read_as_a_limit)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.stop_lo_us = 500;
    sc.stop_hi_us = 2500;      /* nothing to find ... */
    sc.noise_a    = 0.30f;     /* ... and a very noisy sensor */
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 120000);
    if (lf.state == SERVO_LIMIT_FOUND) {
        T_FAIL("noise at %.2f A read as a knee at %u us",
               (double)sc.noise_a, (unsigned)lf.limit_us);
    }
}

/*
 * The knee test needs the ratio as well as the margin: a large servo's free
 * current is already several times the margin, so a margin alone is met by
 * ordinary sensor scatter.  The ratio scales the test to the servo instead of
 * to a number chosen for a small one.
 */
TEST_CASE(a_large_servos_own_noise_does_not_clear_the_margin_test)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.stop_lo_us = 500;
    sc.stop_hi_us = 2500;      /* again, nothing to find */
    sc.free_a     = 1.00f;     /* a big servo on a big surface */
    sc.stall_a    = 8.0f;
    sc.noise_a    = 2.00f;     /* scatter that clears 0.15A after averaging */
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.hard_limit_a = 12.0f;   /* so the ceiling is not what saves it */
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 120000);
    if (lf.state == SERVO_LIMIT_FOUND) {
        T_FAIL("scatter on a %.1f A servo read as a knee at %u us",
               (double)sc.free_a, (unsigned)lf.limit_us);
    }
}

/*
 * The mirror of the case above: why the knee test carries an absolute margin
 * as well as a ratio.
 *
 * A tight spot in a linkage is not the end of its travel.  On a lightly
 * loaded surface (20mA to hold it) an extra 50mA from a bellcrank that
 * binds slightly is nearly four times the baseline, so a ratio alone stops
 * there and reports it as the mechanical limit.  The 0.15A margin is what
 * rules 50mA out.
 */
TEST_CASE(a_tight_spot_in_the_linkage_is_not_the_end_of_the_travel)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.free_a      = 0.02f;    /* a small surface, barely loaded */
    sc.travel_a    = 0.05f;
    sc.stall_a     = 0.40f;
    sc.stop_hi_us  = 1880;
    sc.stiff_lo_us = 1600;     /* tight over a band well short of the stop */
    sc.stiff_hi_us = 1660;
    sc.stiff_a     = 0.05f;
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.hard_limit_a = 1.0f;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 120000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    /* Past the tight spot entirely, and stopped at the real stop instead. */
    if (lf.limit_us < 1700) {
        T_FAIL("a %.0f mA tight spot at 1600-1660 us was read as the limit "
               "(%u us)", (double)sc.stiff_a * 1000.0, (unsigned)lf.limit_us);
    }
}

/*
 * Why the search settles before it measures.
 *
 * A slow servo under load has not arrived when the step is issued, and a
 * servo that is travelling draws travel current, which is far above its free
 * current and has nothing to do with binding.  Read as a baseline it puts
 * every derived threshold too high, so the first bound step slips under the
 * knee test and the search walks further into the stop before it notices,
 * and the answer comes back on the wrong side of where the linkage binds.
 */
TEST_CASE(a_slow_servo_is_measured_after_it_arrives_not_while_it_travels)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.slew_us_per_ms = 0.12f;   /* a 10us step takes 83ms */
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);

    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);

    search(&lf, &sim, 120000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    /* The same answer as the fast servo: settling is what makes the servo's
     * speed stop mattering to the result. */
    CHECK_EQ(lf.limit_us, 1855);
    CHECK(lf.limit_us < 1880);
}

TEST_CASE(the_search_takes_a_workable_amount_of_time)
{
    servo_limit_t lf;
    servo_sim_t sim;
    setup(&lf, &sim, true);
    const uint32_t took = search(&lf, &sim, 120000);

    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    /*
     * 380us of travel in 10us steps at 200ms a step is about 8s.  The
     * bound holds the procedure to a length an operator sits through.
     */
    CHECK(took < 12000);
}

TEST_CASE(progress_runs_from_nothing_to_all_of_it)
{
    servo_limit_t lf;
    servo_sim_t sim;
    setup(&lf, &sim, true);
    CHECK_NEAR(servo_limit_progress(&lf), 0.0f, 0.001f);
    search(&lf, &sim, 60000);
    CHECK_NEAR(servo_limit_progress(&lf), 1.0f, 0.001f);
}

/* A stop 20us from center binds 30us out: the last free position is 20us
 * out and backing off by 25us would put
 * the endpoint on the other side of center. */
TEST_CASE(a_bind_near_the_center_stays_on_the_searched_side)
{
    servo_sim_cfg_t sc;
    servo_sim_defaults(&sc);
    sc.stop_hi_us = 1520;
    sc.stop_lo_us = 1100;
    servo_sim_t sim;
    servo_sim_init(&sim, &sc);
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);
    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    CHECK_EQ(lf.limit_us, 1500);

    /* The same towards the other end. */
    sc.stop_hi_us = 1900;
    sc.stop_lo_us = 1480;
    servo_sim_init(&sim, &sc);
    servo_limit_defaults(&lc, 1500, false);
    servo_limit_init(&lf, &lc);
    search(&lf, &sim, 60000);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    CHECK_EQ(lf.limit_us, 1500);
}

/* A stop at any distance from the center is found at the first position
 * past it, on both sides and for a small and a large servo: 0.2A free and
 * 0.9A against the stop stay under the stall threshold of 1.0A, so nothing
 * but the knee ends such a search. */
TEST_CASE(a_stop_near_the_center_is_found_at_the_first_position_past_it)
{
    static const float k_free[] = { 0.03f, 0.05f, 0.1f, 0.2f, 0.4f, 0.8f };
    for (unsigned f = 0; f < sizeof k_free / sizeof k_free[0]; ++f) {
        for (int d = 0; d <= 60; d += 10) {
            for (int up = 0; up < 2; ++up) {
                servo_sim_cfg_t sc;
                servo_sim_defaults(&sc);
                sc.free_a     = k_free[f];
                sc.stall_a    = 1.8f * k_free[f] + 0.54f;
                sc.bind_us    = 5;
                sc.stop_hi_us = up ? (uint16_t)(1500 + d) : 2500u;
                sc.stop_lo_us = up ? 500u : (uint16_t)(1500 - d);
                servo_sim_t sim;
                servo_sim_init(&sim, &sc);
                sim.position_us = 1500.0f;
                servo_limit_cfg_t lc;
                servo_limit_defaults(&lc, 1500, up != 0);
                /* The travel ends at the first position past the stop: a
                 * search that does not judge it reads the side as free. */
                lc.max_travel_us = (uint16_t)(d + 10);
                servo_limit_t lf;
                servo_limit_init(&lf, &lc);
                search(&lf, &sim, 60000);
                if (lf.state != SERVO_LIMIT_FOUND) {
                    T_FAIL("%.2fA free, stop %dus %s: state %d", (double)k_free[f],
                           d, up ? "up" : "down", (int)lf.state);
                }
                const int in = d > 25 ? d - 25 : 0;
                CHECK_EQ(lf.last_free_us, up ? 1500 + d : 1500 - d);
                CHECK_EQ(lf.limit_us, up ? 1500 + in : 1500 - in);
                CHECK(lf.knee_a > 1.8f * k_free[f]);
                CHECK_NEAR(lf.baseline_a, k_free[f], 0.01f);
            }
        }
    }
}

/* A search fed one constant reading a position, @p n of them, until it
 * ends: the index of the position that ended it as FOUND, -1 for none. */
static int bound_at(servo_limit_t *lf, const float *a, int n)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_init(lf, &lc);
    uint32_t t = 0;
    for (int k = 0; k < n; ++k) {
        const uint16_t at = lf->cmd_us;
        while (lf->state == SERVO_LIMIT_RUNNING && lf->cmd_us == at) {
            (void)servo_limit_step(lf, a[k], t);
            t += SAMPLE_MS;
        }
        if (lf->state != SERVO_LIMIT_RUNNING) {
            return lf->state == SERVO_LIMIT_FOUND ? k : -2;
        }
    }
    return -1;
}

/* The second and the third position are held to the lowest reading before
 * them by the ratio and the margin; every later one to the mean of the
 * three. */
TEST_CASE(the_baselines_positions_are_held_to_the_lowest_before_them)
{
    static const struct {
        float a[4];
        int   n;
        int   at;        /* the position bound, -1 none */
        float free_a;    /* baseline_a after it */
    } k[] = {
        /* The margin decides under 0.1875A free, the ratio above it. */
        { { 0.10f, 0.24f },               2, -1, 0.170f },
        { { 0.10f, 0.26f },               2,  1, 0.100f },
        { { 0.40f, 0.71f },               2, -1, 0.555f },
        { { 0.40f, 0.73f },               2,  1, 0.400f },
        /* The lowest, not the center's and not the last. */
        { { 0.50f, 0.10f, 0.26f },        3,  2, 0.100f },
        { { 0.10f, 0.20f, 0.26f },        3,  2, 0.100f },
        { { 0.10f, 0.20f, 0.24f },        3, -1, 0.180f },
        /* A preload that falls away from the center binds nothing. */
        { { 0.90f, 0.50f, 0.20f },        3, -1, 0.533f },
        /* The center has nothing to be held to. */
        { { 0.90f },                      1, -1, 0.900f },
        /* The fourth position: the mean of the three, 0.20A. */
        { { 0.30f, 0.10f, 0.20f, 0.34f }, 4, -1, 0.200f },
        { { 0.30f, 0.10f, 0.20f, 0.37f }, 4,  3, 0.200f },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        servo_limit_t lf;
        const int at = bound_at(&lf, k[i].a, k[i].n);
        if (at != k[i].at) {
            T_FAIL("case %u: bound at %d, not %d", (unsigned)i, at, k[i].at);
        }
        CHECK_NEAR(lf.baseline_a, k[i].free_a, 0.001f);
    }
}

/* Noise of 0.30A peak to peak, a drift and a surface that loads up by
 * 0.05A per 100us on the way out read as no stop near the center. */
TEST_CASE(noise_and_a_rising_preload_near_the_center_are_no_stop)
{
    static const float k_free[] = { 0.03f, 0.2f, 0.8f };
    static const float k_drift[] = { -0.1f, 0.0f, 0.1f };   /* A a minute */
    for (unsigned i = 0; i < 9u * 40u; ++i) {
        servo_sim_cfg_t sc;
        servo_sim_defaults(&sc);
        sc.stop_lo_us = 500;
        sc.stop_hi_us = 2500;
        sc.free_a     = k_free[i % 3u];
        sc.noise_a    = 0.30f;
        servo_sim_t sim;
        servo_sim_init(&sim, &sc);
        sim.seed += i * 2654435761u;
        servo_limit_cfg_t lc;
        servo_limit_defaults(&lc, 1500, true);
        lc.max_travel_us = 60;
        servo_limit_t lf;
        servo_limit_init(&lf, &lc);
        uint16_t cmd = lf.cmd_us;
        for (uint32_t t = 0; lf.state == SERVO_LIMIT_RUNNING && t < 60000u;
             t += SAMPLE_MS) {
            const float a = servo_sim_step(&sim, cmd, t)
                            + 0.0005f * (float)(cmd - 1500)
                            + k_drift[(i / 3u) % 3u] * (float)t / 60000.0f;
            cmd = servo_limit_step(&lf, a, t);
        }
        CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
        CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_NO_LIMIT);
    }
}

/* A step of 0 never reaches anything: refused at the start. */
TEST_CASE(a_step_of_zero_is_refused)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.step_us = 0;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);
    CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_BAD_CONFIG);
    CHECK_EQ(servo_limit_step(&lf, 0.1f, 0u), 1500);
    CHECK_EQ(servo_limit_step(&lf, 0.1f, 10000000u), 1500);
    CHECK_NEAR(servo_limit_progress(&lf), 1.0f, 0.001f);
}

/* No command leaves 500 to 2500us, whatever the center and the travel. */
TEST_CASE(no_command_leaves_the_pulse_range)
{
    for (int up = 0; up < 2; ++up) {
        servo_limit_cfg_t lc;
        servo_limit_defaults(&lc, up ? 2400 : 600, up != 0);
        lc.max_travel_us = 600;
        servo_limit_t lf;
        servo_limit_init(&lf, &lc);
        uint32_t t = 0;
        uint16_t lo = 65535, hi = 0;
        while (lf.state == SERVO_LIMIT_RUNNING && t < 600000u) {
            const uint16_t c = servo_limit_step(&lf, 0.1f, t);
            lo = (c < lo) ? c : lo;
            hi = (c > hi) ? c : hi;
            t += SAMPLE_MS;
        }
        CHECK(lf.state != SERVO_LIMIT_RUNNING);
        CHECK(lo >= 500u && hi <= 2500u);
    }
    /* A center outside the range is held inside it. */
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 3000, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);
    CHECK_EQ(servo_limit_step(&lf, 0.1f, 0u), 2500);
}

/* A reading that is not a number is not under the ceiling. */
TEST_CASE(a_current_that_is_not_a_number_stops_the_search)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);
    (void)servo_limit_step(&lf, 0.1f, 0u);
    (void)servo_limit_step(&lf, NAN, 5u);
    CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_OVERCURRENT);
}

/* Done is all of it, also with no travel to cover. */
TEST_CASE(progress_of_a_finished_search_is_one_without_travel)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.max_travel_us = 0;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);
    CHECK_NEAR(servo_limit_progress(&lf), 0.0f, 0.001f);
    uint32_t t = 0;
    while (lf.state == SERVO_LIMIT_RUNNING && t < 10000u) {
        (void)servo_limit_step(&lf, 0.1f, t);
        t += SAMPLE_MS;
    }
    CHECK(lf.state != SERVO_LIMIT_RUNNING);
    CHECK_NEAR(servo_limit_progress(&lf), 1.0f, 0.001f);
}

/* A travel that is no whole number of steps, or one cut short by the end
 * of the pulse range: the last step is shorter and the end itself is
 * measured free before the search reports NO_LIMIT. */
TEST_CASE(the_end_of_the_travel_is_measured_before_no_limit)
{
    static const struct {
        uint16_t center;
        uint16_t travel;
        bool     up;
        uint16_t end;
    } k[] = {
        { 2403u, 600u, true,  2500u },      /* clamped to the pulse range */
        { 597u,  600u, false, 500u  },
        { 1500u, 605u, true,  2105u },      /* 60.5 steps of 10us */
        { 1500u, 605u, false, 895u  },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        servo_limit_cfg_t lc;
        servo_limit_defaults(&lc, k[i].center, k[i].up);
        lc.max_travel_us = k[i].travel;
        servo_limit_t lf;
        servo_limit_init(&lf, &lc);
        uint32_t t = 0;
        uint16_t lo = 65535, hi = 0;
        while (lf.state == SERVO_LIMIT_RUNNING && t < 600000u) {
            const uint16_t c = servo_limit_step(&lf, 0.1f, t);
            lo = (c < lo) ? c : lo;
            hi = (c > hi) ? c : hi;
            t += SAMPLE_MS;
        }
        CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
        CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_NO_LIMIT);
        CHECK_EQ(k[i].up ? hi : lo, k[i].end);
        CHECK_EQ(lf.limit_us, k[i].end);     /* judged free there */
    }
}

TEST_CASE(null_arguments_are_refused_rather_than_dereferenced)
{
    servo_limit_defaults(NULL, 1500, true);
    servo_limit_init(NULL, NULL);
    servo_sim_defaults(NULL);
    servo_sim_init(NULL, NULL);
    CHECK_EQ(servo_limit_step(NULL, 0.0f, 0), 0);
    CHECK_NEAR(servo_sim_step(NULL, 1500, 0), 0.0f, 0.001f);
    CHECK_NEAR(servo_limit_progress(NULL), 0.0f, 0.001f);
}

/* The search's settle, measure and stall times are differences of two
 * times: a search with the 2^32ms wrap inside it finds the endpoint a
 * search at tick 0 finds, after the same time. */
static uint32_t g_search_ms;

static void a_search_finds_the_upper_stop(uint32_t t0)
{
    servo_limit_t lf;
    servo_sim_t sim;
    setup(&lf, &sim, true);
    const uint32_t took = search_from(&lf, &sim, 60000, t0);
    CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
    CHECK_EQ(lf.limit_us, 1855);
    if (t0 == 0u) {
        g_search_ms = took;
    } else {
        CHECK_EQ(took, g_search_ms);
        CHECK((uint32_t)(t0 + took) < t0);      /* it did wrap */
    }
}

TEST_CASE(a_search_takes_the_same_time_across_the_tick_wrap)
{
    /* Each start puts the wrap in another settle or measure of the search:
     * 1ms, 62ms and 2501ms after the start. */
    static const uint32_t k_before[] = { 1u, 62u, 2501u };
    for (unsigned i = 0; i < sizeof(k_before) / sizeof(k_before[0]); ++i) {
        at_tick_0_and_before_the_wrap(a_search_finds_the_upper_stop,
                                      k_before[i]);
    }
}

/* The stall timer the same: a current above stall_above_a ends the search
 * stall_ms after it rose and not 1ms earlier, wherever the clock is. */
static void a_held_servo_times_out(uint32_t t0)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.hard_limit_a  = 5.0f;
    lc.knee_ratio    = 50.0f;   /* the knee test sees nothing */
    lc.knee_margin_a = 50.0f;
    lc.stall_above_a = 0.5f;
    servo_limit_t lf;
    servo_limit_init(&lf, &lc);
    (void)servo_limit_step(&lf, 1.0f, t0);      /* elevated from here */
    (void)servo_limit_step(&lf, 1.0f, t0 + 1u);
    CHECK_EQ(lf.state, SERVO_LIMIT_RUNNING);
    (void)servo_limit_step(&lf, 1.0f, t0 + lc.stall_ms - 1u);
    CHECK_EQ(lf.state, SERVO_LIMIT_RUNNING);
    (void)servo_limit_step(&lf, 1.0f, t0 + lc.stall_ms);
    CHECK_EQ(lf.state, SERVO_LIMIT_FAULT);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_STALL);
    CHECK_EQ(lf.cmd_us, 1500);
}

TEST_CASE(a_held_servo_ends_the_search_at_stall_ms_across_the_tick_wrap)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    at_tick_0_and_before_the_wrap(a_held_servo_times_out, lc.stall_ms / 2u);
}

int main(void)
{
    RUN(it_finds_the_upper_stop_and_stops_short_of_it);
    RUN(it_finds_the_lower_stop_the_same_way);
    RUN(the_two_ends_are_found_independently_and_are_not_symmetric);
    RUN(a_surface_that_never_binds_is_reported_rather_than_guessed_at);
    RUN(the_hard_ceiling_aborts_wherever_it_is_crossed);
    RUN(elevated_current_under_the_ceiling_still_times_out);
    RUN(a_normal_search_never_trips_the_stall_timer);
    RUN(a_step_too_coarse_to_meet_the_knee_is_caught_by_the_ceiling);
    RUN(a_preloaded_center_does_not_blind_the_search);
    RUN(sensor_noise_alone_does_not_read_as_a_limit);
    RUN(a_large_servos_own_noise_does_not_clear_the_margin_test);
    RUN(a_tight_spot_in_the_linkage_is_not_the_end_of_the_travel);
    RUN(a_slow_servo_is_measured_after_it_arrives_not_while_it_travels);
    RUN(the_search_takes_a_workable_amount_of_time);
    RUN(progress_runs_from_nothing_to_all_of_it);
    RUN(a_bind_near_the_center_stays_on_the_searched_side);
    RUN(a_stop_near_the_center_is_found_at_the_first_position_past_it);
    RUN(the_baselines_positions_are_held_to_the_lowest_before_them);
    RUN(noise_and_a_rising_preload_near_the_center_are_no_stop);
    RUN(a_step_of_zero_is_refused);
    RUN(no_command_leaves_the_pulse_range);
    RUN(a_current_that_is_not_a_number_stops_the_search);
    RUN(progress_of_a_finished_search_is_one_without_travel);
    RUN(the_end_of_the_travel_is_measured_before_no_limit);
    RUN(null_arguments_are_refused_rather_than_dereferenced);
    RUN(a_search_takes_the_same_time_across_the_tick_wrap);
    RUN(a_held_servo_ends_the_search_at_stall_ms_across_the_tick_wrap);
    return test_summary("servo_limit");
}
