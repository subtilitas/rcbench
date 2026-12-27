/**
 * @file
 * @brief The three-run method (shared/vibe/vibe_three.c): exact magnitudes of
 *         known rotors, the guard cases, and a Monte Carlo comparison of the
 *         three-run method (magnitudes, a strip on each blade of a two-blade
 *         propeller) with the two-run method (vectors against an index) and the
 *         four-run method (magnitudes, trials at 0, 120 and 240 degrees) at the
 *         same measurement noise.
 *
 * The simulation.  A rotor's unbalance U (1 unit of mass at a uniform
 * random angle), an influence coefficient C of length 1 at a uniform
 * random angle, the trial or strip of mass m.  Each run's magnitude |C U|
 * gets Gaussian noise of standard deviation n (in units of the bare
 * rotor's magnitude); the two-run method's phases get Gaussian noise of
 * p degrees.  A method's figure is the unbalance left after its
 * correction, over the unbalance before: 0 is perfect, 1 is no gain.  The
 * three-run method corrects the part along the blades only; its axial
 * figure leaves the part across the blades out, its total figure keeps it.
 *
 * The seeds are fixed: the percentiles printed and pinned are the same on
 * every run.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "vibe_solve.h"
#include "vibe_three.h"

#define PI_D 3.14159265358979323846
#define RUNS 4000

/** A small fixed-seed generator: xorshift64. */
static uint64_t g_rng;

static double rnd_u(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 7;
    g_rng ^= g_rng << 17;
    return (double)(g_rng >> 11) / 9007199254740992.0;
}

/** Standard normal by Box-Muller. */
static double rnd_n(void)
{
    double u1 = rnd_u();
    if (u1 < 1e-300) {
        u1 = 1e-300;
    }
    return sqrt(-2.0 * log(u1)) * cos(2.0 * PI_D * rnd_u());
}

typedef struct {
    double re, im;
} cx_t;

static cx_t cx_polar(double mag, double deg)
{
    return (cx_t){ mag * cos(deg * PI_D / 180.0), mag * sin(deg * PI_D / 180.0) };
}

static cx_t cx_add(cx_t a, cx_t b)
{
    return (cx_t){ a.re + b.re, a.im + b.im };
}

static cx_t cx_mul(cx_t a, cx_t b)
{
    return (cx_t){ a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re };
}

static double cx_abs(cx_t a)
{
    return hypot(a.re, a.im);
}

static vibe_mag_t mag_of(double m, double se)
{
    return (vibe_mag_t){ (float)m, (float)se };
}

/** The magnitudes of a rotor with the strip on blade A (0deg) and blade B. */
static void three_mags(double u, double deg, double m, double out[3])
{
    const cx_t a = cx_polar(u, deg);
    out[0] = cx_abs(a);
    out[1] = cx_abs(cx_add(a, cx_polar(m, 0.0)));
    out[2] = cx_abs(cx_add(a, cx_polar(m, 180.0)));
}

TEST_CASE(exact_magnitudes_give_the_blade_ratio_and_the_cross_part)
{
    /* Unbalance 1 at 30deg, strip 0.5: along the blades cos 30 = 0.866
     * towards blade A, across sin 30 = 0.5. */
    double v[3];
    three_mags(1.0, 30.0, 0.5, v);
    vibe_three_t s;
    CHECK_EQ(vibe_three_solve(mag_of(v[0], 0), mag_of(v[1], 0), mag_of(v[2], 0),
                              2.0f, 0.0f, &s), VIBE_THREE_OK);
    CHECK_EQ(s.blade, VIBE_THREE_BLADE_B);
    CHECK_NEAR(s.t, 0.5, 1e-5);
    CHECK_NEAR(s.a_par, 0.8660254, 1e-5);
    CHECK_NEAR(s.a_perp, 0.5, 1e-4);
    CHECK_NEAR(s.ratio, 1.7320508, 1e-5);
    CHECK_NEAR(s.mass, 3.4641016, 1e-5);
    CHECK_NEAR(s.effect, 0.5, 1e-5);
    CHECK_NEAR(s.ratio_se, 0.0, 1e-9);

    /* The heavy side on blade B: the strip on A helps, the correction goes
     * on A; a strip too heavy reads a ratio under 1. */
    three_mags(1.0, 180.0, 2.0, v);
    CHECK_EQ(vibe_three_solve(mag_of(v[0], 0), mag_of(v[1], 0), mag_of(v[2], 0),
                              0.0f, 0.0f, &s), VIBE_THREE_OK);
    CHECK_EQ(s.blade, VIBE_THREE_BLADE_A);
    CHECK_NEAR(s.ratio, 0.5, 1e-5);
    CHECK_NEAR(s.a_par, -1.0, 1e-5);
    CHECK_NEAR(s.a_perp, 0.0, 1e-3);
    CHECK_NEAR(s.mass, 0.0, 0.0);

    /* Unbalance straight across the blades: nothing along them. */
    three_mags(1.0, 90.0, 1.0, v);
    CHECK_EQ(vibe_three_solve(mag_of(v[0], 0), mag_of(v[1], 0), mag_of(v[2], 0),
                              1.0f, 0.0f, &s), VIBE_THREE_OK);
    CHECK_NEAR(s.ratio, 0.0, 1e-5);
    CHECK_NEAR(s.a_perp, 1.0, 1e-5);
}

TEST_CASE(a_grid_of_rotors_solves_exactly)
{
    for (int deg = 0; deg < 360; deg += 15) {
        for (int k = 1; k <= 4; ++k) {
            const double m = 0.25 * k;
            double v[3];
            three_mags(1.0, deg, m, v);
            vibe_three_t s;
            const vibe_three_status_t st = vibe_three_solve(
                mag_of(v[0], 0), mag_of(v[1], 0), mag_of(v[2], 0), 1.0f, 0.0f, &s);
            CHECK_EQ(st, VIBE_THREE_OK);
            const double par = cos(deg * PI_D / 180.0);
            CHECK_NEAR(s.a_par, par, 2e-5);
            CHECK_NEAR(s.ratio, fabs(par) / m, 1e-4);
            if (fabs(par) > 1e-3) {
                CHECK_EQ(s.blade, par > 0 ? VIBE_THREE_BLADE_B : VIBE_THREE_BLADE_A);
            }
        }
    }
}

TEST_CASE(pure_axial_unbalance_with_no_noise_solves)
{
    /* |a_par| equals V0 exactly; float rounding must not read it as more
     * than V0 when the standard errors are 0. */
    static const double k_mag[] = { 0.013, 0.1, 0.37, 1.0, 2.9, 41.0 };
    static const double k_strip[] = { 0.05, 0.3, 0.77, 1.0, 2.5, 9.0 };
    for (size_t i = 0; i < sizeof(k_mag) / sizeof(k_mag[0]); ++i) {
        for (size_t j = 0; j < sizeof(k_strip) / sizeof(k_strip[0]); ++j) {
            for (int side = 0; side < 2; ++side) {
                double v[3];
                const double m = k_strip[j] * k_mag[i];
                three_mags(k_mag[i], side ? 180.0 : 0.0, m, v);
                vibe_three_t s;
                CHECK_EQ(vibe_three_solve(mag_of(v[0], 0), mag_of(v[1], 0),
                                          mag_of(v[2], 0), 1.0f, 0.0f, &s),
                         VIBE_THREE_OK);
                CHECK_NEAR(s.ratio, 1.0 / k_strip[j], 1e-3 / k_strip[j]);
                CHECK_NEAR(s.a_perp, 0.0, 2e-3 * k_mag[i] + 1e-6);
                CHECK_EQ(s.blade, side ? VIBE_THREE_BLADE_A : VIBE_THREE_BLADE_B);
            }
        }
    }
}

TEST_CASE(the_guards_target_weak_inconsistent_and_bad_input)
{
    vibe_three_t s;
    /* At or below the target: nothing to correct. */
    CHECK_EQ(vibe_three_solve(mag_of(0.05, 0.001), mag_of(0.2, 0), mag_of(0.1, 0),
                              1.0f, 0.05f, &s), VIBE_THREE_BELOW_TARGET);
    CHECK_FEQ(s.ratio, 0.0f);
    /* A strip within the noise: V0 1.00, runs 2 and 3 at 1.01 and 0.995,
     * each with 0.01 of standard error. */
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0.01), mag_of(1.01, 0.01),
                              mag_of(0.995, 0.01), 1.0f, 0.0f, &s), VIBE_THREE_WEAK);
    /* No effect at all, measured exactly. */
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0), mag_of(1.0, 0), mag_of(1.0, 0),
                              1.0f, 0.0f, NULL), VIBE_THREE_WEAK);
    /* Both strip runs well under the bare rotor: no rotor does that. */
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0.01), mag_of(0.5, 0.01), mag_of(0.5, 0.01),
                              1.0f, 0.0f, &s), VIBE_THREE_INCONSISTENT);
    /* t = 0.55, so V1 reaches 1.55 at most: 1.6 asks for an a_par of 1.15
     * against V0 = 1. */
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0.001), mag_of(1.6, 0.001),
                              mag_of(0.2, 0.001), 1.0f, 0.0f, &s),
             VIBE_THREE_INCONSISTENT);
    /* Bad inputs. */
    CHECK_EQ(vibe_three_solve(mag_of(-1.0, 0), mag_of(1, 0), mag_of(1, 0), 1.0f, 0.0f,
                              &s), VIBE_THREE_BAD_INPUT);
    CHECK_EQ(vibe_three_solve(mag_of(1.0, -0.1), mag_of(1, 0), mag_of(1, 0), 1.0f,
                              0.0f, &s), VIBE_THREE_BAD_INPUT);
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0), mag_of(NAN, 0), mag_of(1, 0), 1.0f, 0.0f,
                              &s), VIBE_THREE_BAD_INPUT);
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0), mag_of(1, 0), mag_of(1, INFINITY), 1.0f,
                              0.0f, &s), VIBE_THREE_BAD_INPUT);
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0), mag_of(1.2, 0), mag_of(0.9, 0), -1.0f,
                              0.0f, &s), VIBE_THREE_BAD_INPUT);
    CHECK_EQ(vibe_three_solve(mag_of(1.0, 0), mag_of(1.2, 0), mag_of(0.9, 0), 1.0f,
                              -0.1f, &s), VIBE_THREE_BAD_INPUT);
    CHECK_EQ(s.status, VIBE_THREE_BAD_INPUT);
}

TEST_CASE(the_ratio_s_standard_error_matches_the_scatter)
{
    /* Unbalance 1 at 40deg, strip 0.6, 1% noise on each run: the scatter
     * of the ratio over many draws against the error the solver states. */
    g_rng = 0x5eed1234abcdULL;
    double v[3];
    three_mags(1.0, 40.0, 0.6, v);
    const double n = 0.01;
    double sum = 0.0;
    double sum2 = 0.0;
    double se_sum = 0.0;
    int ok = 0;
    for (int i = 0; i < RUNS; ++i) {
        vibe_three_t s;
        if (vibe_three_solve(mag_of(v[0] + n * rnd_n(), n), mag_of(v[1] + n * rnd_n(), n),
                             mag_of(v[2] + n * rnd_n(), n), 1.0f, 0.0f, &s)
                != VIBE_THREE_OK) {
            continue;
        }
        ++ok;
        sum += s.ratio;
        sum2 += (double)s.ratio * s.ratio;
        se_sum += s.ratio_se;
    }
    CHECK(ok == RUNS);
    const double mean = sum / ok;
    const double sd = sqrt(sum2 / ok - mean * mean);
    const double se = se_sum / ok;
    printf("      ratio %.4f (true %.4f), scatter %.4f, stated %.4f\n", mean,
           cos(40.0 * PI_D / 180.0) / 0.6, sd, se);
    CHECK_NEAR(mean, cos(40.0 * PI_D / 180.0) / 0.6, 0.01);
    CHECK_NEAR(se / sd, 1.0, 0.1);
}

static int cmp_d(const void *a, const void *b)
{
    const double x = *(const double *)a;
    const double y = *(const double *)b;
    return (x > y) - (x < y);
}

/** The 50th and 95th percentiles of n figures (sorted in place). */
static void pct(double *f, int n, double *p50, double *p95)
{
    qsort(f, (size_t)n, sizeof(f[0]), cmp_d);
    *p50 = f[n / 2];
    *p95 = f[(n * 95) / 100];
}

/** One noise setting's figures: three-run axial and total, two-run, four-run. */
typedef struct {
    double three_ax50, three_ax95, three_tot50, three_tot95;
    double two50, two95, four50, four95;
    int three_refused, four_refused;
} sim_t;

/**
 * Runs the comparison: noise n on every magnitude (bare rotor's units),
 * p degrees on the two-run method's phases, trial and strip mass m.
 */
static sim_t simulate(double n, double p, double m, uint64_t seed)
{
    static double f3a[RUNS], f3t[RUNS], f2[RUNS], f4[RUNS];
    sim_t r;
    memset(&r, 0, sizeof(r));
    g_rng = seed;
    int n3 = 0;
    int n4 = 0;
    for (int i = 0; i < RUNS; ++i) {
        const double ud = 360.0 * rnd_u();
        const cx_t u = cx_polar(1.0, ud);
        const cx_t c = cx_polar(1.0, 360.0 * rnd_u());

        /* Three runs: strip on blade A (0deg) and blade B (180deg). */
        const double v0 = cx_abs(cx_mul(c, u)) + n * rnd_n();
        const double v1 = cx_abs(cx_mul(c, cx_add(u, cx_polar(m, 0.0)))) + n * rnd_n();
        const double v2 = cx_abs(cx_mul(c, cx_add(u, cx_polar(m, 180.0)))) + n * rnd_n();
        vibe_three_t s3;
        if (vibe_three_solve(mag_of(fabs(v0), n), mag_of(fabs(v1), n),
                             mag_of(fabs(v2), n), (float)m, 0.0f, &s3)
                == VIBE_THREE_OK) {
            const double corr = s3.blade == VIBE_THREE_BLADE_A ? s3.mass : -s3.mass;
            const double left_ax = fabs(u.re + corr);
            f3a[n3] = left_ax;
            f3t[n3] = hypot(left_ax, u.im);
            ++n3;
        } else {
            ++r.three_refused;
        }

        /* Two runs: vectors with magnitude and phase noise, trial at 0deg. */
        const cx_t b = cx_mul(c, u);
        const cx_t t = cx_mul(c, cx_add(u, cx_polar(m, 0.0)));
        const vibe_polar_t pb = { (float)(cx_abs(b) + n * rnd_n()),
                                  (float)(atan2(b.im, b.re) * 180.0 / PI_D + p * rnd_n()) };
        const vibe_polar_t pt = { (float)(cx_abs(t) + n * rnd_n()),
                                  (float)(atan2(t.im, t.re) * 180.0 / PI_D + p * rnd_n()) };
        vibe_solution_t s2;
        (void)vibe_solve_two_run(pb, pt, (float)m, 0.0f, &s2);
        f2[i] = cx_abs(cx_add(u, cx_polar(s2.mass, s2.deg)));

        /* Four runs: magnitudes, trials at 0, 120 and 240 degrees. */
        double mm[4];
        mm[0] = cx_abs(cx_mul(c, u)) + n * rnd_n();
        for (int k = 0; k < 3; ++k) {
            mm[k + 1] = cx_abs(cx_mul(c, cx_add(u, cx_polar(m, 120.0 * k)))) + n * rnd_n();
        }
        vibe_solution_t s4;
        const vibe_solve_status_t st4 = vibe_solve_four_run(
            (float)fabs(mm[0]), (float)fabs(mm[1]), (float)fabs(mm[2]),
            (float)fabs(mm[3]), (float)m, &s4);
        if (st4 == VIBE_SOLVE_OK || st4 == VIBE_SOLVE_WEAK) {
            f4[n4++] = cx_abs(cx_add(u, cx_polar(s4.mass, s4.deg)));
        } else {
            ++r.four_refused;
        }
    }
    pct(f3a, n3, &r.three_ax50, &r.three_ax95);
    pct(f3t, n3, &r.three_tot50, &r.three_tot95);
    pct(f2, RUNS, &r.two50, &r.two95);
    pct(f4, n4, &r.four50, &r.four95);
    printf("      noise %.0f%%, phase %.0fdeg, trial %.2f: three axial %.3f/%.3f "
           "total %.3f/%.3f (refused %d); two %.3f/%.3f; four %.3f/%.3f "
           "(refused %d)\n",
           n * 100.0, p, m, r.three_ax50, r.three_ax95, r.three_tot50, r.three_tot95,
           r.three_refused, r.two50, r.two95, r.four50, r.four95, r.four_refused);
    return r;
}

TEST_CASE(the_methods_compared_at_1pct_noise_and_a_full_strip)
{
    /* 1% of the bare rotor's magnitude on each run, 1deg on each phase, a
     * trial or strip of the unbalance's own size. */
    const sim_t r = simulate(0.01, 1.0, 1.0, 0x1111222233334444ULL);
    CHECK(r.three_ax50 < 0.015);
    CHECK(r.three_ax95 < 0.045);
    CHECK(r.two50 < 0.035);
    CHECK(r.two95 < 0.10);
    CHECK(r.four50 < 0.025);
    CHECK(r.four95 < 0.055);
    /* The part across the blades stays: the median rotor keeps 0.71 of
     * its unbalance in total (|sin| at the median angle). */
    CHECK_NEAR(r.three_tot50, 0.707, 0.05);
    CHECK_EQ(r.three_refused, 0);
}

TEST_CASE(the_methods_compared_at_1pct_noise_and_a_third_strip)
{
    /* A strip of a third of the unbalance multiplies the noise in the
     * ratio by about 3. */
    const sim_t r = simulate(0.01, 1.0, 1.0 / 3.0, 0x2222333344445555ULL);
    CHECK(r.three_ax50 < 0.09);
    CHECK(r.three_ax95 < 0.32);
    CHECK(r.three_refused < RUNS / 10);
}

TEST_CASE(the_methods_compared_at_3pct_noise_and_a_full_strip)
{
    const sim_t r = simulate(0.03, 3.0, 1.0, 0x0123456789abcdefULL);
    CHECK(r.three_ax50 < 0.045);
    CHECK(r.three_ax95 < 0.14);
    CHECK(r.two50 < 0.10);
    CHECK(r.two95 < 0.30);
    CHECK(r.four50 < 0.065);
    CHECK(r.four95 < 0.16);
    CHECK_EQ(r.three_refused, 0);
}

TEST_CASE(a_third_strip_at_3pct_noise_is_too_light_for_most_rotors)
{
    /* t^2 = 0.11 against a standard error of about 0.07: the guard asks
     * for a heavier strip instead of a correction made of noise. */
    const sim_t r = simulate(0.03, 3.0, 1.0 / 3.0, 0x9999888877776666ULL);
    CHECK(r.three_refused > RUNS * 8 / 10);
}

int main(void)
{
    RUN(exact_magnitudes_give_the_blade_ratio_and_the_cross_part);
    RUN(a_grid_of_rotors_solves_exactly);
    RUN(pure_axial_unbalance_with_no_noise_solves);
    RUN(the_guards_target_weak_inconsistent_and_bad_input);
    RUN(the_ratio_s_standard_error_matches_the_scatter);
    RUN(the_methods_compared_at_1pct_noise_and_a_full_strip);
    RUN(the_methods_compared_at_1pct_noise_and_a_third_strip);
    RUN(the_methods_compared_at_3pct_noise_and_a_full_strip);
    RUN(a_third_strip_at_3pct_noise_is_too_light_for_most_rotors);
    return test_summary("vibe_three");
}
