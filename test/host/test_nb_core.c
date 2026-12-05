/*
 * The balance node's session (nb_core.h) built alone: this suite compiles
 * nb_core.c with no include path but protocols/rcnode, shared/vibe and
 * nb_core.h itself, and links no panel library, so a UI, settings or text
 * dependency in the file fails the build.
 *
 * Under test: the stale rule at 999ms and 1000ms; both methods from
 * synthetic reports of known imbalances (the mass within 0.01g, the angle
 * within 1°), the reports fed as they come, every 250ms with a new seq;
 * the CSV row of a fixed input byte for byte under its header; the blades
 * a correction falls between at the edges.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "nb_core.h"


/** @brief A steady report of a node with its index in view. */
static rcnode_bal_report_t steady(uint16_t mg, uint16_t tenths, uint16_t rpm)
{
    rcnode_bal_report_t p;
    memset(&p, 0, sizeof p);
    p.flags = RCNODE_BF_VALID | RCNODE_BF_INDEX_SEEN | RCNODE_BF_INDEX_STEADY
              | RCNODE_BF_DC_OK | RCNODE_BF_BLADE_OK | RCNODE_BF_QUALITY;
    p.quality = 95u;
    p.revs = 30u;
    p.rpm = rpm;
    p.mag_1x = mg;
    p.phase_1x = tenths;
    return p;
}

/** @brief The node's seq and clock across the cases' reports. */
static uint8_t  s_seq;
static uint32_t s_t;

/** @brief TAKE run @p slot and feed it @p n new reports @p p, 250ms on. */
static void take(nb_session_t *s, uint8_t slot, rcnode_bal_report_t p,
                 unsigned n)
{
    CHECK_EQ(nb_take(s, slot, true), NB_TAKE_STARTED);
    for (unsigned k = 0; k < n; ++k) {
        p.hdr.seq = ++s_seq;
        s_t += 250000u;
        p.hdr.t_node = s_t;
        nb_feed(s, true, &p, 20u);
    }
}

/** A complex number. */
typedef struct {
    double re, im;
} cx_t;

/** @brief A complex number of a magnitude and an angle in degrees. */
static cx_t cx_polar(double mag, double deg)
{
    const double r = deg * M_PI / 180.0;
    return (cx_t){ mag * cos(r), mag * sin(r) };
}

/** @brief a times b. */
static cx_t cx_mul(cx_t a, cx_t b)
{
    return (cx_t){ a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re };
}

/** @brief a plus b. */
static cx_t cx_add(cx_t a, cx_t b)
{
    return (cx_t){ a.re + b.re, a.im + b.im };
}

/** @brief The report of a 1x vector @p v in g, at 8000rpm. */
static rcnode_bal_report_t report_of(cx_t v)
{
    double deg = atan2(v.im, v.re) * 180.0 / M_PI;
    if (deg < 0.0) {
        deg += 360.0;
    }
    return steady((uint16_t)lround(hypot(v.re, v.im) * 1000.0),
                  (uint16_t)(lround(deg * 10.0) % 3600), 8000u);
}

/** @brief The distance of two angles on the circle, degrees. */
static double deg_apart(double a, double b)
{
    double d = fabs(fmod(a - b, 360.0));
    return d > 180.0 ? 360.0 - d : d;
}

TEST_CASE(the_stale_rule_at_its_edge)
{
    nb_reading_t r;
    const rcnode_bal_report_t p = steady(420u, 2650u, 8000u);
    nb_read(true, &p, NB_STALE_MS - 1u, &r);
    CHECK_EQ(r.live, NB_LIVE_FRESH);
    CHECK_NEAR(r.mag, 0.42, 1e-6);
    nb_read(true, &p, NB_STALE_MS, &r);
    CHECK_EQ(r.live, NB_LIVE_STALE);
    CHECK_EQ(r.word, NB_Q_NONE);
    nb_read(false, &p, 0u, &r);
    CHECK_EQ(r.live, NB_LIVE_SIMULATED);
    /* A capture fails on a gap of 1000ms, not of 999ms. */
    nb_session_t s;
    nb_init(&s);
    take(&s, 0u, p, 1u);
    nb_feed(&s, true, &p, NB_STALE_MS - 1u);
    CHECK_EQ(s.cap[0].state, NB_CAP_TAKING);
    nb_feed(&s, true, &p, NB_STALE_MS);
    CHECK_EQ(s.cap[0].state, NB_CAP_FAILED);
    CHECK_EQ(s.cap[0].fail, NB_FAIL_STALE);
}

/* Two runs: a rotor's influence c at a lag, its imbalance u at u_deg (the
 * correction u at u_deg + 180°), the trial 0.5g at blade 1. */
TEST_CASE(two_runs_find_the_known_imbalance)
{
    static const struct {
        double u, u_deg, c, lag;
    } k[] = {
        { 0.35, 85.0, 1.2, 40.0 },
        { 1.00, 10.0, 0.4, 0.0 },
        { 0.20, 200.0, 2.0, 120.0 },
        { 0.60, 300.0, 0.8, 300.0 },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        nb_session_t s;
        nb_init(&s);
        const cx_t c = cx_polar(k[i].c, k[i].lag);
        const cx_t v0 = cx_mul(c, cx_polar(k[i].u, k[i].u_deg));
        const cx_t v1 = cx_add(v0, cx_mul(c, cx_polar(0.5, 0.0)));
        take(&s, 0u, report_of(v0), NB_CAP_REPORTS);
        take(&s, 1u, report_of(v1), NB_CAP_REPORTS);
        CHECK(nb_ready(&s));
        vibe_solution_t sol;
        CHECK(nb_solve(&s, 0.5f, &sol));
        CHECK_EQ(sol.status, VIBE_SOLVE_OK);
        CHECK_NEAR(sol.mass, k[i].u, 0.01);
        CHECK(deg_apart(sol.deg, k[i].u_deg + 180.0) <= 1.0);
    }
}

/* Four runs on magnitudes alone, the node in no-index mode: the trial at
 * 0°, 120°, 240°. */
TEST_CASE(four_runs_find_the_known_imbalance)
{
    static const struct {
        double u, u_deg, c, lag;
    } k[] = {
        { 0.40, 140.0, 1.0, 25.0 },
        { 0.25, 30.0, 1.5, 200.0 },
        { 0.80, 250.0, 0.6, 90.0 },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        nb_session_t s;
        nb_init(&s);
        nb_set_method(&s, NB_FOUR_RUNS);
        const cx_t c = cx_polar(k[i].c, k[i].lag);
        const cx_t u = cx_polar(k[i].u, k[i].u_deg);
        for (uint8_t run = 0; run < 4u; ++run) {
            cx_t v = cx_mul(c, u);
            if (run > 0u) {
                v = cx_add(v, cx_mul(c, cx_polar(0.5, 120.0 * (run - 1u))));
            }
            rcnode_bal_report_t p = report_of(v);
            p.flags |= RCNODE_BF_NO_INDEX;
            p.phase_1x = 0u;
            take(&s, run, p, NB_CAP_REPORTS);
        }
        vibe_solution_t sol;
        CHECK(nb_solve(&s, 0.5f, &sol));
        CHECK_EQ(sol.status, VIBE_SOLVE_OK);
        CHECK_NEAR(sol.mass, k[i].u, 0.01);
        CHECK(deg_apart(sol.deg, k[i].u_deg + 180.0) <= 1.0);
    }
}

/* The row of a fixed input, byte for byte: what a second reader of the
 * session compares its own row with. */
TEST_CASE(the_csv_row_of_a_fixed_input)
{
    CHECK_STR_EQ(nb_csv_header(),
                 "method,trial_g,unit,"
                 "run0_mag,run0_deg,run0_rpm,run1_mag,run1_deg,run1_rpm,"
                 "run2_mag,run2_rpm,run3_mag,run3_rpm,"
                 "status,add_g,where_deg,blades,blade_lo,blade_hi\n");
    nb_session_t s;
    nb_init(&s);
    take(&s, 0u, steady(420u, 2650u, 8000u), NB_CAP_REPORTS);
    take(&s, 1u, steady(300u, 1960u, 8000u), NB_CAP_REPORTS);
    vibe_solution_t sol;
    CHECK(nb_solve(&s, 0.5f, &sol));
    char row[NB_CSV_MAX];
    CHECK(nb_csv_row(&s, 0.5f, &sol, 2, row, sizeof row) > 0u);
    CHECK_STR_EQ(row, "two,0.50,g,0.420,265.0,8000,0.300,196.0,8000,,,,,"
                      "OK,0.50,318.1,2,2,1\n");
    nb_set_method(&s, NB_FOUR_RUNS);
    static const uint16_t mg[4] = { 400u, 610u, 380u, 520u };
    for (uint8_t k = 0; k < 4u; ++k) {
        rcnode_bal_report_t p = steady(mg[k], 0u, 8000u);
        p.flags |= RCNODE_BF_NO_INDEX;
        take(&s, k, p, NB_CAP_REPORTS);
    }
    CHECK(nb_solve(&s, 0.5f, &sol));
    CHECK(nb_csv_row(&s, 0.5f, &sol, 3, row, sizeof row) > 0u);
    CHECK_STR_EQ(row, "four,0.50,g,0.400,,8000,0.610,,8000,0.380,8000,"
                      "0.520,8000,OK,1.66,148.4,3,2,3\n");
}

TEST_CASE(the_blades_a_correction_falls_between)
{
    int lo = 0, hi = 0;
    nb_nearest_blades(265.0f, 6, &lo, &hi);
    CHECK_EQ(lo, 5);
    CHECK_EQ(hi, 6);
    nb_nearest_blades(359.0f, 4, &lo, &hi);
    CHECK_EQ(lo, 4);
    CHECK_EQ(hi, 1);
    nb_nearest_blades(90.0f, 4, &lo, &hi);   /* on blade 2 */
    CHECK_EQ(lo, 2);
    CHECK_EQ(hi, 3);
    nb_nearest_blades(-30.0f, 4, &lo, &hi);
    CHECK_EQ(lo, 1);
    CHECK_EQ(hi, 2);
    nb_nearest_blades(100.0f, 0, &lo, &hi);  /* no blades counts as 1 */
    CHECK_EQ(lo, 1);
    CHECK_EQ(hi, 1);
}

int main(void)
{
    RUN(the_stale_rule_at_its_edge);
    RUN(two_runs_find_the_known_imbalance);
    RUN(four_runs_find_the_known_imbalance);
    RUN(the_csv_row_of_a_fixed_input);
    RUN(the_blades_a_correction_falls_between);
    return test_summary("nb_core");
}
