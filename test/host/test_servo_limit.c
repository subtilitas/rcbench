/**
 * @file
 * @brief The limit search, run against a modelled servo on a modelled surface.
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

/* A servo by its holding current: at rest with rest_a, holding with hold_a
 * from the from-th pulse commanded on (0: from the first); above both by
 * load_a on the long side of the center, by stop_a past stop_us on it, and
 * by both_a away from the center on either side; by back_a from back_us on
 * the short side.  chance: each pulse holds
 * or rests at random. */
typedef struct {
    float    rest_a, hold_a, load_a, stop_a, both_a, noise_a, back_a;
    int      from;
    uint16_t stop_us, back_us;
    bool     chance;
    uint32_t seed;
    int      visits;
    uint16_t at;
    bool     holds;
    uint16_t lo, hi;             /* the pulses commanded */
} holder_t;

/* A number from 0 to 1. */
static float holder_rnd(holder_t *h)
{
    h->seed = h->seed * 1664525u + 1013904223u;
    return (float)((h->seed >> 8) & 0xFFFFu) / 65535.0f;
}

static float holder_amps(holder_t *h, uint16_t cmd)
{
    if (cmd != h->at) {
        h->at = cmd;
        h->holds = h->chance ? holder_rnd(h) < 0.5f : h->visits >= h->from;
        ++h->visits;
        h->lo = cmd < h->lo ? cmd : h->lo;
        h->hi = cmd > h->hi ? cmd : h->hi;
    }
    float a = h->holds ? h->hold_a : h->rest_a;
    a += cmd > 1500u ? h->load_a : 0.0f;
    a += cmd != 1500u ? h->both_a : 0.0f;
    if (h->stop_us != 0u && cmd > h->stop_us) {
        a += h->stop_a;
    }
    a += cmd <= h->back_us ? h->back_a : 0.0f;
    return a + (holder_rnd(h) * 2.0f - 1.0f) * h->noise_a;
}

/* The search of the long side on that servo, 100us of travel, as LIMIT RUN
 * feeds it: a mean every 50ms.  The time it took, ms. */
static uint32_t hold_search(servo_limit_t *lf, holder_t *h, uint16_t mirror)
{
    servo_limit_cfg_t lc;
    servo_limit_defaults(&lc, 1500, true);
    lc.max_travel_us = 100;
    lc.mirror_us = mirror;
    servo_limit_init(lf, &lc);
    h->at = 0u;
    h->visits = 0;
    h->lo = 0xFFFFu;
    h->hi = 0u;
    uint32_t t = 0;
    while (lf->state == SERVO_LIMIT_RUNNING && t < 60000u) {
        (void)servo_limit_step(lf, holder_amps(h, lf->cmd_us), t);
        t += 50u;
    }
    return t;
}

/* A servo that rests at the center with 0.03A and holds with more once it
 * moved, from the second or the third position on, or everywhere but at the
 * center, has no stop there: the other side reads the same. */
TEST_CASE(a_servos_own_holding_current_is_no_stop)
{
    static const float k_hold[] = { 0.15f, 0.20f, 0.25f, 0.30f, 0.35f,
                                    0.45f, 0.80f };
    for (unsigned i = 0; i < sizeof k_hold / sizeof k_hold[0]; ++i) {
        for (int kind = 0; kind < 3; ++kind) {
            holder_t h = { .rest_a = 0.03f, .hold_a = k_hold[i],
                           .from = kind == 0 ? 1 : 2, .noise_a = 0.02f,
                           .seed = 7u + i };
            if (kind == 2) {
                h.hold_a = h.rest_a;
                h.both_a = k_hold[i] - 0.03f;
            }
            servo_limit_t lf;
            (void)hold_search(&lf, &h, 20u);
            if (lf.fault != SERVO_LIMIT_FAULT_NO_LIMIT) {
                T_FAIL("holds %.2fA, kind %d: found at %u", (double)k_hold[i],
                       kind, (unsigned)lf.limit_us);
            }
            CHECK(h.lo >= 1480u);
        }
    }
}

/* The same servos with a stop, 0.4A or more over what they hold with: found
 * at the first position past it.  The check goes 20us to the other side at
 * most, and nowhere past what the caller allows. */
TEST_CASE(a_stop_is_told_from_the_holding_current)
{
    static const uint16_t k_mirror[] = { 20u, 10u, 5u, 0u };
    for (int kind = 0; kind < 3; ++kind) {
        for (uint16_t d = 0u; d <= 20u; d = (uint16_t)(d + 5u)) {
            for (unsigned m = 0; m < 4u; ++m) {
                if (kind == 2 && m == 3u) {
                    continue;    /* the center alone does not tell these */
                }
                holder_t h = { .rest_a = kind == 0 ? 0.03f : 0.10f,
                               .hold_a = kind == 0 ? 0.03f : 0.30f,
                               .from = 1, .noise_a = 0.02f, .seed = 3u + d,
                               .stop_us = (uint16_t)(1500u + d),
                               .stop_a = 0.45f };
                if (kind == 2) {
                    h.hold_a = 0.10f;
                    h.both_a = 0.20f;
                }
                servo_limit_t lf;
                (void)hold_search(&lf, &h, k_mirror[m]);
                const uint16_t at = (uint16_t)(1500u + d / 10u * 10u + 10u);
                if (lf.state != SERVO_LIMIT_FOUND
                    || lf.last_free_us != at - 10u) {
                    T_FAIL("kind %d, stop %uus, mirror %u: state %d free %u",
                           kind, d, k_mirror[m], (int)lf.state,
                           (unsigned)lf.last_free_us);
                }
                CHECK_EQ(h.hi, at);
                CHECK(h.lo >= 1500u - k_mirror[m]);
                if (d < 20u) {
                    CHECK(h.lo == (at - 1500u < k_mirror[m]
                                       ? 3000u - at : 1500u - k_mirror[m]));
                    CHECK_NEAR(lf.baseline_a, kind == 0 ? 0.03f : 0.30f,
                               0.02f);
                }
            }
        }
    }
}

/* The check visit by visit: the pulses it commands, how long it stays at
 * each (120ms a step moved and 80ms), and what it makes of the readings. */
TEST_CASE(a_check_goes_visit_by_visit)
{
    enum { V = 12 };
    static const struct {
        bool     up;
        uint16_t mirror;
        struct {
            uint16_t us;
            float    a;
            uint16_t ms;
        } v[V];
        bool     found;
        float    base_a;     /* baseline_a after the last visit */
    } k[] = {
        /* A stop at 10us: twice to the other side, high each time. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .55f, 200u },
                       { 1500u, .05f, 200u }, { 1490u, .05f, 200u },
                       { 1500u, .05f, 200u }, { 1510u, .55f, 200u },
                       { 1500u, .05f, 200u }, { 1490u, .06f, 200u },
                       { 1500u, .05f, 200u }, { 1510u, .55f, 200u } },
          true, .06f },
        /* Low the second time: over at once, though 0.43A over the other
         * side in the mean.  What it held with counts from 10us on. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .90f, 200u },
                       { 1500u, .05f, 200u }, { 1490u, .05f, 200u },
                       { 1500u, .05f, 200u }, { 1510u, .05f, 200u },
                       { 1520u, .90f, 200u } },
          false, (.05f + .90f + .90f) / 3.0f },
        /* Low the third time. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .90f, 200u },
                       { 1500u, .05f, 200u }, { 1490u, .05f, 200u },
                       { 1500u, .05f, 200u }, { 1510u, .90f, 200u },
                       { 1500u, .05f, 200u }, { 1490u, .05f, 200u },
                       { 1500u, .05f, 200u }, { 1510u, .05f, 200u } },
          false, (.05f + .90f) / 2.0f },
        /* High on the other side too, from the third position on: 10us
         * counts as held as well. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .05f, 200u },
                       { 1520u, .40f, 200u }, { 1500u, .40f, 320u },
                       { 1480u, .40f, 320u }, { 1510u, .40f, 440u },
                       { 1520u, .40f, 200u } },
          false, (.05f + .40f + .40f) / 3.0f },
        /* A stop on the other side: this side's own current counts. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .05f, 200u },
                       { 1520u, .40f, 200u }, { 1500u, .40f, 320u },
                       { 1480u, .90f, 320u }, { 1510u, .40f, 440u },
                       { 1520u, .40f, 200u } },
          false, (.05f + .40f + .40f) / 3.0f },
        /* Less on the other side, and no rest: its current counts, and at
         * 20us what was read there. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .05f, 200u },
                       { 1520u, .50f, 200u }, { 1500u, .40f, 320u },
                       { 1480u, .40f, 320u }, { 1510u, .40f, 440u },
                       { 1520u, .50f, 200u } },
          false, (.05f + .40f + .50f) / 3.0f },
        /* A small load on this side alone: into the mean as it is, and
         * 10us keeps what was read there. */
        { true, 20u, { { 1500u, .05f, 200u }, { 1510u, .05f, 200u },
                       { 1520u, .30f, 200u }, { 1500u, .05f, 320u },
                       { 1480u, .05f, 320u }, { 1510u, .05f, 440u },
                       { 1520u, .30f, 200u }, { 1500u, .05f, 320u },
                       { 1480u, .05f, 320u }, { 1510u, .05f, 440u },
                       { 1520u, .30f, 200u } },
          false, (.05f + .05f + .30f) / 3.0f },
        /* The short side, 10us allowed on the other one. */
        { false, 10u, { { 1500u, .05f, 200u }, { 1490u, .05f, 200u },
                        { 1480u, .60f, 200u }, { 1500u, .05f, 320u },
                        { 1510u, .05f, 200u }, { 1490u, .05f, 320u },
                        { 1480u, .60f, 200u }, { 1500u, .05f, 320u },
                        { 1510u, .05f, 200u }, { 1490u, .05f, 320u },
                        { 1480u, .60f, 200u } },
          true, .05f },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        servo_limit_cfg_t lc;
        servo_limit_defaults(&lc, 1500, k[i].up);
        lc.mirror_us = k[i].mirror;
        servo_limit_t lf;
        servo_limit_init(&lf, &lc);
        uint32_t t = 0u;
        for (unsigned n = 0; n < V && k[i].v[n].us != 0u; ++n) {
            CHECK_EQ(lf.state, SERVO_LIMIT_RUNNING);
            CHECK_EQ(lf.cmd_us, k[i].v[n].us);
            const uint32_t from = t;
            while (lf.state == SERVO_LIMIT_RUNNING
                   && lf.cmd_us == k[i].v[n].us && t - from < 2000u) {
                ++t;
                (void)servo_limit_step(&lf, k[i].v[n].a, t);
            }
            const uint32_t ms = t - from;
            if (ms < k[i].v[n].ms || ms > k[i].v[n].ms + 2u) {
                T_FAIL("case %u visit %u: %ums, not %u", (unsigned)i, n,
                       (unsigned)ms, k[i].v[n].ms);
            }
        }
        CHECK_EQ(lf.state == SERVO_LIMIT_FOUND, k[i].found);
        CHECK_EQ(lf.check, SERVO_LIMIT_CHECK_NONE);
        CHECK_NEAR(lf.baseline_a, k[i].base_a, 0.001f);
    }
}

/* A load on one side alone: up to 0.35A over the other side it is no stop,
 * and it goes into the baseline; more is not told from one. */
TEST_CASE(a_load_on_one_side_up_to_the_near_margin_is_no_stop)
{
    static const struct {
        float load_a;
        bool  found;
    } k[] = { { 0.10f, false }, { 0.20f, false }, { 0.34f, false },
              { 0.36f, true } };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        holder_t h = { .rest_a = 0.05f, .hold_a = 0.05f,
                       .load_a = k[i].load_a, .seed = 1u };
        servo_limit_t lf;
        (void)hold_search(&lf, &h, 20u);
        CHECK_EQ(lf.state == SERVO_LIMIT_FOUND, k[i].found);
        if (!k[i].found) {
            CHECK_NEAR(lf.baseline_a, 0.05f + k[i].load_a * 2.0f / 3.0f,
                       0.001f);
        }
    }
}

/* Every reading of a check has its say: a servo that rests or holds at
 * random reads as a stop in at most 1 of 4 searches within 30us, the rate of
 * the plain mean of three. */
TEST_CASE(a_servo_that_holds_by_chance_is_no_more_often_a_stop)
{
    unsigned near = 0u;
    for (uint32_t i = 0; i < 2000u; ++i) {
        holder_t h = { .rest_a = 0.03f, .hold_a = 0.30f, .chance = true,
                       .seed = 1u + i * 2654435761u };
        servo_limit_t lf;
        (void)hold_search(&lf, &h, 20u);
        near += lf.state == SERVO_LIMIT_FOUND && lf.last_free_us <= 1520u;
    }
    CHECK(near <= 500u);
    CHECK(near > 0u);
}

/* What a check costs: under 3s a suspicion, the servo against the stop for
 * less than the stall rule's 400ms in one piece. */
TEST_CASE(a_check_is_short_and_never_stalls)
{
    holder_t plain = { .rest_a = 0.05f, .hold_a = 0.05f, .seed = 1u };
    servo_limit_t lf;
    const uint32_t free_ms = hold_search(&lf, &plain, 20u);
    for (uint16_t d = 0u; d <= 10u; d = (uint16_t)(d + 10u)) {
        holder_t h = { .rest_a = 0.05f, .hold_a = 0.05f, .seed = 1u,
                       .stop_us = (uint16_t)(1500u + d), .stop_a = 1.35f };
        const uint32_t ms = hold_search(&lf, &h, 20u);
        CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
        CHECK_EQ(lf.limit_us, 1500);
        CHECK(ms <= 4000u);
    }
    holder_t h = { .rest_a = 0.03f, .hold_a = 0.45f, .from = 1, .seed = 1u };
    const uint32_t ms = hold_search(&lf, &h, 20u);
    CHECK_EQ(lf.fault, SERVO_LIMIT_FAULT_NO_LIMIT);
    CHECK(ms > free_ms && ms <= free_ms + 3000u);
}

/* A stop 10us out on the other side, the servo at rest up to 10us and
 * holding with 0.2A from 20us on: the check meets that stop, and its current
 * raises nothing.  This side's stop is found at the first position past it,
 * and 1.35A at the other one are no stall. */
TEST_CASE(a_stop_on_the_other_side_hides_none_on_this_one)
{
    static const float k_back[] = { 0.40f, 0.70f, 1.15f };
    for (unsigned i = 0; i < 3u; ++i) {
        for (uint16_t d = 20u; d <= 70u; d = (uint16_t)(d + 10u)) {
            holder_t h = { .rest_a = 0.03f, .hold_a = 0.20f, .from = 2,
                           .noise_a = 0.01f, .seed = 5u + i,
                           .back_us = 1490u, .back_a = k_back[i],
                           .stop_us = (uint16_t)(1500u + d),
                           .stop_a = 0.55f };
            servo_limit_t lf;
            (void)hold_search(&lf, &h, 20u);
            CHECK_EQ(lf.state, SERVO_LIMIT_FOUND);
            CHECK_EQ(lf.last_free_us, 1500u + d);
        }
    }
}

/* From the fourth position on the search holds a position to the mean of the
 * first three, and nothing is checked. */
TEST_CASE(later_positions_are_held_to_the_mean_of_three)
{
    static const float k_a[][5] = {
        { 0.30f, 0.10f, 0.20f, 0.34f, 0.0f },     /* mean 0.20A: free  */
        { 0.30f, 0.10f, 0.20f, 0.37f, 1.0f },     /* over 1.8 x: bound */
        { 0.03f, 0.03f, 0.06f, 0.18f, 0.0f },     /* mean 0.04A: free  */
        { 0.03f, 0.03f, 0.06f, 0.20f, 1.0f },     /* over +0.15A       */
    };
    for (size_t i = 0; i < 4u; ++i) {
        servo_limit_cfg_t lc;
        servo_limit_defaults(&lc, 1500, true);
        servo_limit_t lf;
        servo_limit_init(&lf, &lc);
        uint32_t t = 0;
        for (int p = 0; p < 4; ++p) {
            const uint16_t at = lf.cmd_us;
            CHECK_EQ(at, 1500 + 10 * p);
            do {
                (void)servo_limit_step(&lf, k_a[i][p], t);
                t += SAMPLE_MS;
                CHECK_EQ(lf.judged, lf.state != SERVO_LIMIT_RUNNING
                                        || lf.cmd_us != at);
            } while (lf.state == SERVO_LIMIT_RUNNING && lf.cmd_us == at);
        }
        CHECK_EQ(lf.state == SERVO_LIMIT_FOUND, k_a[i][4] > 0.5f);
        CHECK_EQ(lf.check, SERVO_LIMIT_CHECK_NONE);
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
    RUN(a_servos_own_holding_current_is_no_stop);
    RUN(a_stop_is_told_from_the_holding_current);
    RUN(a_check_goes_visit_by_visit);
    RUN(a_load_on_one_side_up_to_the_near_margin_is_no_stop);
    RUN(a_servo_that_holds_by_chance_is_no_more_often_a_stop);
    RUN(a_check_is_short_and_never_stalls);
    RUN(a_stop_on_the_other_side_hides_none_on_this_one);
    RUN(later_positions_are_held_to_the_mean_of_three);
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
