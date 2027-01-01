/**
 * @file
 * @brief The balance node's session (nb_core.h) built alone: this suite
 *         compiles nb_core.c with no include path but protocols/rcnode,
 *         shared/vibe and nb_core.h itself, and links no panel library, so a
 *         UI, settings or text dependency in the file fails the build.
 *
 * Under test: the stale rule at 999ms and 1000ms; both methods from
 * synthetic reports of known imbalances (the mass within 0.01g, the angle
 * within 1°), the reports fed as they come, every 250ms with a new seq;
 * the CSV row of a fixed input byte for byte under its header; the blades
 * a correction falls between at the edges; three runs from no-index
 * reports (the blade, the strip ratio, the standard error from the
 * reports' spread, the 2% rpm rule between runs, the target, the CSV row).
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
                 "status,add_g,where_deg,blades,blade_lo,blade_hi,"
                 "run0_throttle,run1_throttle,run2_throttle,run3_throttle\n");
    nb_session_t s;
    nb_init(&s);
    nb_output(&s, 5234u);
    take(&s, 0u, steady(420u, 2650u, 8000u), NB_CAP_REPORTS);
    nb_output(&s, 5150u);
    take(&s, 1u, steady(300u, 1960u, 8000u), NB_CAP_REPORTS);
    vibe_solution_t sol;
    CHECK(nb_solve(&s, 0.5f, &sol));
    char row[NB_CSV_MAX];
    CHECK(nb_csv_row(&s, 0.5f, &sol, 2, row, sizeof row) > 0u);
    CHECK_STR_EQ(row, "two,0.50,g,0.420,265.0,8000,0.300,196.0,8000,,,,,"
                      "OK,0.50,318.1,2,2,1,52.3,51.5,,\n");
    nb_set_method(&s, NB_FOUR_RUNS);
    static const uint16_t mg[4] = { 400u, 610u, 380u, 520u };
    for (uint8_t k = 0; k < 4u; ++k) {
        rcnode_bal_report_t p = steady(mg[k], 0u, 8000u);
        p.flags |= RCNODE_BF_NO_INDEX;
        nb_output(&s, k == 0u ? 10000u : (uint16_t)(1000u * k));
        take(&s, k, p, NB_CAP_REPORTS);
    }
    CHECK(nb_solve(&s, 0.5f, &sol));
    CHECK(nb_csv_row(&s, 0.5f, &sol, 3, row, sizeof row) > 0u);
    CHECK_STR_EQ(row, "four,0.50,g,0.400,,8000,0.610,,8000,0.380,8000,"
                      "0.520,8000,OK,1.66,148.4,3,2,3,"
                      "100.0,10.0,20.0,30.0\n");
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

/** @brief A no-index report of @p mg at @p rpm, as the ADXL345 node sends. */
static rcnode_bal_report_t noidx(uint16_t mg, uint16_t rpm)
{
    rcnode_bal_report_t p = steady(mg, 0u, rpm);
    p.flags = (uint16_t)((p.flags & ~(RCNODE_BF_INDEX_SEEN | RCNODE_BF_INDEX_STEADY))
                         | RCNODE_BF_NO_INDEX);
    return p;
}

TEST_CASE(three_runs_find_the_blade_and_the_strip_ratio)
{
    /* Unbalance 0.30g at 25deg from blade A, strip effect 0.20g. */
    const double ux = 0.30 * cos(25.0 * M_PI / 180.0);
    const double uy = 0.30 * sin(25.0 * M_PI / 180.0);
    const uint16_t m0 = 300u;
    const uint16_t m1 = (uint16_t)lround(1000.0 * hypot(ux + 0.2, uy));
    const uint16_t m2 = (uint16_t)lround(1000.0 * hypot(ux - 0.2, uy));
    nb_session_t s;
    nb_init(&s);
    nb_set_method(&s, NB_THREE_RUNS);
    CHECK_EQ(nb_slots(NB_THREE_RUNS), 3u);
    take(&s, 0u, noidx(m0, 7000u), NB_CAP_REPORTS);
    CHECK(!nb_ready(&s));
    take(&s, 1u, noidx(m1, 7050u), NB_CAP_REPORTS);
    take(&s, 2u, noidx(m2, 6960u), NB_CAP_REPORTS);
    CHECK(nb_ready(&s));
    CHECK_NEAR(s.cap[0].mag_se, 0.0, 1e-6);
    vibe_solution_t sol;
    CHECK(!nb_solve(&s, 2.0f, &sol));
    vibe_three_t t;
    CHECK(nb_solve3(&s, 2.0f, &t));
    CHECK_EQ(t.status, VIBE_THREE_OK);
    CHECK_EQ(t.blade, VIBE_THREE_BLADE_B);
    CHECK_NEAR(t.ratio, ux / 0.2, 0.01);
    CHECK_NEAR(t.mass, 2.0 * ux / 0.2, 0.02);
    CHECK_NEAR(t.a_perp, uy, 0.005);
    char row[NB_CSV_MAX];
    const size_t n = nb_csv_row3(&s, 2.0f, &t, row, sizeof row);
    CHECK(n > 0u);
    CHECK_STR_EQ(row, "three,2.00,g,0.300,,7000,0.489,,7050,0.146,6960,,,"
                      "OK,2.71,180.0,2,2,2,0.0,0.0,0.0,\n");
    /* Not the four-run or two-run row, and no three-run solve there. */
    CHECK_EQ(nb_csv_row(&s, 2.0f, &sol, 2, row, sizeof row) > 0u, true);
    nb_set_method(&s, NB_FOUR_RUNS);
    CHECK(!nb_solve3(&s, 2.0f, &t));
    CHECK_EQ(nb_csv_row3(&s, 2.0f, &t, row, sizeof row), 0u);
}

TEST_CASE(three_runs_hold_the_rpm_to_2pct_and_carry_the_spread)
{
    nb_session_t s;
    nb_init(&s);
    nb_set_method(&s, NB_THREE_RUNS);
    take(&s, 0u, noidx(300u, 7000u), NB_CAP_REPORTS);
    /* 2.1% faster: NOT BASELINE RPM; 1.9% holds. */
    take(&s, 1u, noidx(480u, 7147u), NB_CAP_REPORTS);
    CHECK_EQ(s.cap[1].state, NB_CAP_FAILED);
    CHECK_EQ(s.cap[1].fail, NB_FAIL_RPM_BASE);
    take(&s, 1u, noidx(480u, 7133u), NB_CAP_REPORTS);
    CHECK_EQ(s.cap[1].state, NB_CAP_DONE);
    /* A spread of reports: 140, 150, 140, 150 ... the mean 145mg, the
     * standard error 5mg / sqrt(8). */
    CHECK_EQ(nb_take(&s, 2u, true), NB_TAKE_STARTED);
    for (unsigned k = 0; k < NB_CAP_REPORTS; ++k) {
        rcnode_bal_report_t p = noidx((k & 1u) ? 150u : 140u, 7000u);
        p.hdr.seq = ++s_seq;
        s_t += 250000u;
        p.hdr.t_node = s_t;
        nb_feed(&s, true, &p, 20u);
    }
    CHECK_EQ(s.cap[2].state, NB_CAP_DONE);
    CHECK_NEAR(s.cap[2].mag, 0.145, 1e-5);
    CHECK_NEAR(s.cap[2].mag_se, 0.005 / sqrt(8.0), 1e-5);
    /* Four runs keep their 5%. */
    nb_session_t f;
    nb_init(&f);
    nb_set_method(&f, NB_FOUR_RUNS);
    take(&f, 0u, noidx(300u, 7000u), NB_CAP_REPORTS);
    take(&f, 1u, noidx(480u, 7300u), NB_CAP_REPORTS);
    CHECK_EQ(f.cap[1].state, NB_CAP_DONE);
}

TEST_CASE(an_ambiguous_peak_ends_a_run_with_rpm_needed)
{
    /* The ADXL345 node without the panel's rpm and two peaks that are
     * each other's harmonic: no frequency, RCNODE_BF_AMBIG.  The run
     * ends at once and says the rpm is needed; the live word says so. */
    nb_session_t s;
    nb_init(&s);
    nb_set_method(&s, NB_THREE_RUNS);
    rcnode_bal_report_t p = noidx(0u, 0u);
    p.flags = (uint16_t)((p.flags & ~(RCNODE_BF_VALID | RCNODE_BF_QUALITY))
                         | RCNODE_BF_AMBIG);
    take(&s, 0u, p, 1u);
    CHECK_EQ(s.cap[0].state, NB_CAP_FAILED);
    CHECK_EQ(s.cap[0].fail, NB_FAIL_RPM_NEEDED);
    nb_reading_t r;
    nb_read(true, &p, 0u, &r);
    CHECK_EQ(r.word, NB_Q_RPM_NEEDED);
}

TEST_CASE(three_runs_below_the_target_and_in_counts)
{
    nb_session_t s;
    nb_init(&s);
    nb_set_method(&s, NB_THREE_RUNS);
    take(&s, 0u, noidx(25u, 7000u), NB_CAP_REPORTS);
    take(&s, 1u, noidx(60u, 7000u), NB_CAP_REPORTS);
    take(&s, 2u, noidx(40u, 7000u), NB_CAP_REPORTS);
    vibe_three_t t;
    CHECK(nb_solve3(&s, 1.0f, &t));
    CHECK_EQ(t.status, VIBE_THREE_BELOW_TARGET);
    char row[NB_CSV_MAX];
    CHECK(nb_csv_row3(&s, 1.0f, &t, row, sizeof row) > 0u);
    CHECK_STR_EQ(row, "three,1.00,g,0.025,,7000,0.060,,7000,0.040,7000,,,"
                      "BELOW_TARGET,0.00,0.0,2,0,0,0.0,0.0,0.0,\n");
    /* In ADC counts there is no target: 25 counts are solved. */
    nb_session_t c;
    nb_init(&c);
    nb_set_method(&c, NB_THREE_RUNS);
    rcnode_bal_report_t p0 = noidx(25u, 7000u);
    rcnode_bal_report_t p1 = noidx(31u, 7000u);
    rcnode_bal_report_t p2 = noidx(21u, 7000u);
    p0.flags |= RCNODE_BF_COUNTS;
    p1.flags |= RCNODE_BF_COUNTS;
    p2.flags |= RCNODE_BF_COUNTS;
    take(&c, 0u, p0, NB_CAP_REPORTS);
    take(&c, 1u, p1, NB_CAP_REPORTS);
    take(&c, 2u, p2, NB_CAP_REPORTS);
    CHECK(nb_solve3(&c, 1.0f, &t));
    CHECK_EQ(t.status, VIBE_THREE_OK);
    CHECK(!nb_solve3(&c, 1.0f, NULL));
    CHECK_EQ(nb_csv_row3(&c, 1.0f, NULL, row, sizeof row), 0u);
    CHECK_EQ(nb_csv_row3(&c, 1.0f, &t, row, 10u), 0u);
}

/** @brief The reference of a session, all three values. */
typedef struct {
    uint32_t seq;
    uint16_t throttle, rpm;
} ref_t;
static ref_t ref_of(const nb_session_t *s)
{
    ref_t r = { 9u, 9u, 9u };
    r.seq = nb_reference(s, &r.throttle, &r.rpm);
    return r;
}

TEST_CASE(a_baseline_done_is_the_reference_until_it_is_cleared)
{
    nb_session_t s;
    nb_init(&s);
    nb_output(NULL, 1u);
    CHECK_EQ(ref_of(NULL).seq, 0u);
    CHECK_EQ(ref_of(&s).seq, 0u);
    CHECK_EQ(ref_of(&s).throttle, 0);
    nb_output(&s, 5200u);
    const rcnode_bal_report_t p = steady(420u, 2650u, 6380u);
    take(&s, 0u, p, NB_CAP_REPORTS - 1u);
    CHECK_EQ(ref_of(&s).seq, 0u);               /* under way: none yet */
    s.cap[0].state = NB_CAP_EMPTY;
    s.taking = -1;
    take(&s, 0u, p, NB_CAP_REPORTS);
    CHECK_EQ(ref_of(&s).seq, 1u);
    CHECK_EQ(ref_of(&s).throttle, 5200);
    CHECK_EQ(ref_of(&s).rpm, 6380);
    /* The trials and the throttle after it leave it as it is. */
    nb_output(&s, 3000u);
    take(&s, 1u, p, NB_CAP_REPORTS);
    CHECK_EQ(s.cap[1].state, NB_CAP_DONE);
    CHECK_EQ(s.cap[1].out, 3000);
    CHECK_EQ(ref_of(&s).throttle, 5200);
    /* Taken again: a new run with a new number. */
    take(&s, 0u, p, NB_CAP_REPORTS);
    CHECK_EQ(ref_of(&s).seq, 2u);
    CHECK_EQ(ref_of(&s).throttle, 3000);
    nb_clear(&s);
    CHECK_EQ(ref_of(&s).seq, 0u);
    CHECK_EQ(s.out, 3000);                      /* what is sent stands */
}

/* 1 point each way passes, 0.01% more does not; a trial is held by its
 * rpm alone. */
TEST_CASE(a_throttle_moved_ends_the_baseline_and_no_trial)
{
    static const struct {
        uint16_t to;
        uint8_t  state;
    } k[] = {
        { 5200u, NB_CAP_DONE }, { 5300u, NB_CAP_DONE },
        { 5301u, NB_CAP_FAILED }, { 5100u, NB_CAP_DONE },
        { 5099u, NB_CAP_FAILED }, { 0u, NB_CAP_FAILED },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        nb_session_t s;
        nb_init(&s);
        nb_output(&s, 5200u);
        rcnode_bal_report_t p = steady(420u, 2650u, 6380u);
        take(&s, 0u, p, 3u);
        nb_output(&s, k[i].to);
        for (unsigned n = 3u; n < NB_CAP_REPORTS; ++n) {
            p.hdr.seq = ++s_seq;
            s_t += 250000u;
            p.hdr.t_node = s_t;
            nb_feed(&s, true, &p, 20u);
        }
        CHECK_EQ(s.cap[0].state, k[i].state);
        if (k[i].state == NB_CAP_FAILED) {
            CHECK_EQ(s.cap[0].fail, NB_FAIL_RPM);
            CHECK_EQ(ref_of(&s).seq, 0u);
        } else {
            CHECK_EQ(ref_of(&s).throttle, k[i].to);  /* as it ended */
        }
    }
    nb_session_t s;
    nb_init(&s);
    nb_output(&s, 5200u);
    const rcnode_bal_report_t p = steady(420u, 2650u, 6380u);
    take(&s, 0u, p, NB_CAP_REPORTS);
    take(&s, 1u, p, 3u);
    nb_output(&s, 1000u);
    CHECK_EQ(s.cap[1].state, NB_CAP_TAKING);
    nb_feed(&s, true, &p, 20u);
    CHECK_EQ(s.cap[1].state, NB_CAP_TAKING);
}

int main(void)
{
    RUN(a_baseline_done_is_the_reference_until_it_is_cleared);
    RUN(a_throttle_moved_ends_the_baseline_and_no_trial);
    RUN(the_stale_rule_at_its_edge);
    RUN(two_runs_find_the_known_imbalance);
    RUN(four_runs_find_the_known_imbalance);
    RUN(the_csv_row_of_a_fixed_input);
    RUN(the_blades_a_correction_falls_between);
    RUN(three_runs_find_the_blade_and_the_strip_ratio);
    RUN(three_runs_hold_the_rpm_to_2pct_and_carry_the_spread);
    RUN(three_runs_below_the_target_and_in_counts);
    RUN(an_ambiguous_peak_ends_a_run_with_rpm_needed);
    return test_summary("nb_core");
}
