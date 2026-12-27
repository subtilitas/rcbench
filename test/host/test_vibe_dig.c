/**
 * @file
 * @brief The digital accelerometer's path (shared/vibe/vibe_dig.c), end to end
 *         on a synthetic ADXL345 (adxl_synth.h): the part's clock 5% fast and
 *         slow, marks stamped late by up to 30µs, 16mg of noise, the LSB at 0.
 *
 * Under test: the rate measured; the rpm and the 1x magnitude from 1,000
 * to 30,000rpm with no rpm from the panel; the panel's rpm 5% off the
 * real one; the panel's rpm over noise alone; neither a peak nor an rpm; a
 * gap of lost samples; and the three runs of a two-blade propeller solved
 * from the path's reports.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "adxl_synth.h"
#include "vibe_dig.h"
#include "vibe_three.h"

static vibe_dig_t g;
static as_gen_t gen;

/** The reports of a run after the first @p skip. */
typedef struct {
    uint32_t n;
    uint32_t skip;
    double mag_sum, mag2_sum, rpm_sum;
    uint16_t flags_and, flags_or;
    uint64_t last_end_us;
    bool times_rise;
} rep_t;

static rep_t reps;

static void on_rep(const vibe_report_t *r, uint64_t end_us, void *ctx)
{
    (void)ctx;
    if (reps.skip > 0u) {
        --reps.skip;
        return;
    }
    if (reps.n == 0u) {
        reps.flags_and = 0xFFFFu;
        reps.times_rise = true;
    } else if (end_us <= reps.last_end_us) {
        reps.times_rise = false;
    }
    reps.last_end_us = end_us;
    ++reps.n;
    const double m = r->mag_ug[VIBE_H_1X] / 1e6;
    reps.mag_sum += m;
    reps.mag2_sum += m * m;
    reps.rpm_sum += r->rpm_x10 / 10.0;
    reps.flags_and &= r->flags;
    reps.flags_or |= r->flags;
}

/** Starts the path and the part; @p rpm_hint for the panel's rpm. */
static void start(const as_rotor_t *r, uint32_t rpm_hint, uint64_t seed, uint32_t skip)
{
    vibe_dig_cfg_t cfg;
    vibe_dig_cfg_default(&cfg);
    vibe_dig_init(&g, &cfg, on_rep, NULL);
    vibe_dig_set_blades(&g, (uint8_t)(r->blades ? r->blades : 2));
    vibe_dig_set_rpm(&g, rpm_hint);
    as_init(&gen, r, seed);
    memset(&reps, 0, sizeof(reps));
    reps.skip = skip;
}

/** Runs @p batches watermarks: a mark, then its 16 samples. */
static void run(uint32_t batches)
{
    int16_t b[16];
    for (uint32_t i = 0; i < batches; ++i) {
        for (unsigned k = 0; k < 16u; ++k) {
            b[k] = as_next(&gen);
        }
        (void)vibe_dig_mark(&g, gen.k, as_stamp(&gen, gen.k));
        vibe_dig_push(&g, b, 16u);
    }
}

TEST_CASE(the_rate_rpm_and_1x_on_a_clock_5pct_off)
{
    static const double k_rpm[] = { 1000.0, 3000.0, 10000.0, 30000.0 };
    static const double k_drift[] = { -0.05, 0.0, 0.05 };
    for (unsigned i = 0; i < 4u; ++i) {
        for (unsigned j = 0; j < 3u; ++j) {
            const as_rotor_t r = { .rpm = k_rpm[i], .a1 = 0.25, .p1 = 40.0,
                                   .a2 = 0.05, .ab = 0.08, .blades = 2,
                                   .offset_g = 0.3, .noise_g = 0.016,
                                   .drift = k_drift[j], .max_late_us = 30u };
            start(&r, 0u, 1000u + i * 10u + j, 8u);
            run(200u * 4u);     /* 4s: 8 reports skipped, 8 kept */
            const double odr = vibe_dig_odr_mhz(&g) / 1000.0;
            const double odr_true = 3200.0 * (1.0 + k_drift[j]);
            const double mag = reps.mag_sum / reps.n;
            const double rpm = reps.rpm_sum / reps.n;
            printf("      %5.0frpm drift %+.0f%%: odr %.3fHz (%+.1f ppm), "
                   "rpm %.1f (%+.3f%%), 1x %.4fg (%+.2f%%), flags 0x%04x\n",
                   k_rpm[i], k_drift[j] * 100.0, odr, 1e6 * (odr - odr_true) / odr_true,
                   rpm, 100.0 * (rpm - k_rpm[i]) / k_rpm[i], mag,
                   100.0 * (mag - 0.25) / 0.25, reps.flags_and);
            CHECK(reps.n == 8u);
            CHECK(fabs(odr - odr_true) / odr_true < 1e-4);
            CHECK(fabs(rpm - k_rpm[i]) / k_rpm[i] < 0.002);
            CHECK(fabs(mag - 0.25) / 0.25 < 0.02);
            CHECK((reps.flags_and & VIBE_F_VALID) != 0u);
            CHECK((reps.flags_and & VIBE_F_NO_INDEX) != 0u);
            CHECK((reps.flags_and & VIBE_F_DC_OK) != 0u);
            CHECK((reps.flags_or & (VIBE_F_CLIPPED | VIBE_F_RPM_RANGE)) == 0u);
            CHECK(reps.times_rise);
        }
    }
}

TEST_CASE(the_panels_rpm_5pct_off_is_held_to_the_real_peak)
{
    const as_rotor_t r = { .rpm = 8000.0, .a1 = 0.2, .noise_g = 0.016,
                           .drift = 0.03, .max_late_us = 30u };
    start(&r, 8400u, 77u, 8u);
    run(800u);
    const double rpm = reps.rpm_sum / reps.n;
    CHECK(fabs(rpm - 8000.0) / 8000.0 < 0.002);
    CHECK(fabs(reps.mag_sum / reps.n - 0.2) / 0.2 < 0.02);
}

TEST_CASE(the_band_ends_and_a_low_rpm_hint_are_held_to_the_peak)
{
    /* 1,000rpm with the panel at 1,050rpm; 600rpm and 38,400rpm, the ends
     * of the free band, without a panel rpm. */
    static const struct { double rpm; uint32_t hint; } k_case[] = {
        { 1000.0, 1050u }, { 600.0, 0u }, { 38400.0, 0u }, { 38400.0, 37000u },
    };
    for (unsigned i = 0; i < 4u; ++i) {
        const as_rotor_t r = { .rpm = k_case[i].rpm, .a1 = 0.2, .noise_g = 0.016,
                               .drift = 0.02, .max_late_us = 30u };
        start(&r, k_case[i].hint, 90u + i, 8u);
        run(800u);
        const double rpm = reps.rpm_sum / reps.n;
        if (fabs(rpm - k_case[i].rpm) / k_case[i].rpm > 0.002
                || fabs(reps.mag_sum / reps.n - 0.2) / 0.2 > 0.02
                || (reps.flags_or & VIBE_F_RPM_RANGE) != 0u) {
            T_FAIL("%.0frpm, panel %u: read %.1frpm, %.4fg, flags 0x%04x",
                   k_case[i].rpm, k_case[i].hint, rpm, reps.mag_sum / reps.n,
                   reps.flags_or);
        }
    }
}

TEST_CASE(the_panels_rpm_over_noise_alone_is_taken_as_it_is)
{
    const as_rotor_t r = { .rpm = 8000.0, .a1 = 0.0, .noise_g = 0.016,
                           .drift = -0.04, .max_late_us = 30u };
    start(&r, 7200u, 78u, 8u);
    run(800u);
    const double rpm = reps.rpm_sum / reps.n;
    CHECK(fabs(rpm - 7200.0) / 7200.0 < 0.001);
    CHECK((reps.flags_and & VIBE_F_VALID) != 0u);
    /* Noise alone reads a few mg at the 1x. */
    CHECK(reps.mag_sum / reps.n < 0.004);
}

TEST_CASE(neither_a_peak_nor_an_rpm_reports_no_frequency)
{
    const as_rotor_t r = { .rpm = 8000.0, .a1 = 0.0, .noise_g = 0.016 };
    start(&r, 0u, 79u, 2u);
    run(800u);
    CHECK(reps.n > 0u);
    CHECK((reps.flags_or & VIBE_F_VALID) == 0u);
    CHECK((reps.flags_and & VIBE_F_NO_INDEX) != 0u);
    CHECK((reps.flags_or & VIBE_F_AMBIG) == 0u);
    CHECK(reps.mag_sum == 0.0);
    CHECK(reps.rpm_sum == 0.0);
}

TEST_CASE(an_ambiguous_peak_without_an_rpm_reports_no_frequency)
{
    /* 6 blades at 25,945rpm: the 1x at 432.4Hz and the blade-pass, 4 times
     * stronger, folded to 605.5Hz, each the other's blade-pass.  Without
     * the panel's rpm: no frequency and VIBE_F_AMBIG on every report after
     * the first search; with it, the 1x. */
    const as_rotor_t r = { .rpm = 25945.0, .a1 = 0.05, .ab = 0.2, .blades = 6,
                           .noise_g = 0.016, .max_late_us = 30u };
    for (uint64_t seed = 7u; seed <= 10u; ++seed) {
        start(&r, 0u, seed, 4u);
        run(800u);
        CHECK(reps.n > 0u);
        CHECK((reps.flags_or & VIBE_F_VALID) == 0u);
        CHECK((reps.flags_and & VIBE_F_AMBIG) != 0u);
        CHECK(reps.rpm_sum == 0.0);
        CHECK(reps.mag_sum == 0.0);
        start(&r, 25945u, seed, 4u);
        run(800u);
        CHECK((reps.flags_and & VIBE_F_VALID) != 0u);
        CHECK((reps.flags_or & VIBE_F_AMBIG) == 0u);
        CHECK(fabs(reps.rpm_sum / reps.n - 25945.0) / 25945.0 < 0.002);
        CHECK(fabs(reps.mag_sum / reps.n - 0.05) / 0.05 < 0.05);
    }
}

TEST_CASE(lost_samples_are_a_gap_and_the_path_starts_again)
{
    const as_rotor_t r = { .rpm = 6000.0, .a1 = 0.2, .noise_g = 0.016,
                           .max_late_us = 30u };
    start(&r, 0u, 80u, 0u);
    run(400u);
    /* 40 samples overwritten in a full FIFO: made, never pushed. */
    for (unsigned k = 0; k < 40u; ++k) {
        (void)as_next(&gen);
    }
    int16_t b[16];
    for (unsigned k = 0; k < 16u; ++k) {
        b[k] = as_next(&gen);
    }
    /* The path's count is 40 behind the part's: its mark is the count it
     * pushed plus the watermark, the stamp the part's time. */
    CHECK_EQ(vibe_dig_mark(&g, g.samples + 16u, as_stamp(&gen, gen.k)), VIBE_CLOCK_GAP);
    CHECK_EQ(g.clk.gaps, 1u);
    CHECK_EQ(g.ring_n, 0u);
    vibe_dig_push(&g, b, 16u);
    memset(&reps, 0, sizeof(reps));
    reps.skip = 6u;
    /* From here the path's count runs 40 behind the part's. */
    int16_t c[16];
    for (uint32_t i = 0; i < 600u; ++i) {
        for (unsigned k = 0; k < 16u; ++k) {
            c[k] = as_next(&gen);
        }
        (void)vibe_dig_mark(&g, g.samples + 16u, as_stamp(&gen, gen.k));
        vibe_dig_push(&g, c, 16u);
    }
    CHECK(reps.n >= 4u);
    CHECK(fabs(reps.mag_sum / reps.n - 0.2) / 0.2 < 0.02);
    vibe_dig_restart(&g);
    CHECK_EQ(g.clk.count, 0u);
    CHECK_EQ(g.clk.gaps, 1u);
}

/** One run of the three: the mean 1x and its standard error. */
static vibe_mag_t three_run(double a1, double p1, uint64_t seed)
{
    const as_rotor_t r = { .rpm = 7000.0, .a1 = a1, .p1 = p1, .ab = 0.03,
                           .blades = 2, .noise_g = 0.016, .drift = 0.02,
                           .max_late_us = 30u };
    start(&r, 7000u, seed, 4u);
    run(200u * 3u);     /* 3s: 4 reports to settle, 8 averaged */
    const double n = reps.n;
    const double mean = reps.mag_sum / n;
    const double var = reps.mag2_sum / n - mean * mean;
    return (vibe_mag_t){ (float)mean, (float)sqrt((var > 0 ? var : 0) / n) };
}

TEST_CASE(three_runs_through_the_path_find_the_blade_and_the_mass)
{
    /* The rotor: unbalance 0.30g at 25deg from blade A, a strip of 0.20g
     * of effect at 0deg (blade A) or 180deg (blade B), influence
     * coefficient folded in. */
    const double u = 0.30;
    const double ud = 25.0 * AS_PI / 180.0;
    const double t = 0.20;
    const double ux = u * cos(ud);
    const double uy = u * sin(ud);
    const double m1 = hypot(ux + t, uy);
    const double m2 = hypot(ux - t, uy);
    const double p1 = atan2(uy, ux + t) * 180.0 / AS_PI;
    const double p2 = atan2(uy, ux - t) * 180.0 / AS_PI;
    const vibe_mag_t v0 = three_run(u, 25.0, 501u);
    const vibe_mag_t v1 = three_run(m1, p1, 502u);
    const vibe_mag_t v2 = three_run(m2, p2, 503u);
    vibe_three_t s;
    CHECK_EQ(vibe_three_solve(v0, v1, v2, 1.0f, 0.0f, &s), VIBE_THREE_OK);
    const double want = ux / t;
    printf("      V0 %.4f±%.4f V1 %.4f±%.4f V2 %.4f±%.4f: blade %c, %.3fx "
           "±%.3f (true %.3fx on B), across %.4fg (true %.4fg)\n",
           v0.mag, v0.se, v1.mag, v1.se, v2.mag, v2.se, s.blade ? 'B' : 'A',
           s.ratio, s.ratio_se, want, s.a_perp, uy);
    CHECK_EQ(s.blade, VIBE_THREE_BLADE_B);
    CHECK(fabs(s.ratio - want) / want < 0.03);
    CHECK(fabs(s.a_perp - uy) < 0.02);
}

/** Pushes @p n copies of a pattern of two samples, with marks. */
static void push_pattern(int16_t a, int16_t b, uint32_t n)
{
    int16_t buf[16];
    for (unsigned k = 0; k < 16u; ++k) {
        buf[k] = (k & 1u) ? b : a;
    }
    for (uint32_t i = 0; i < n / 16u; ++i) {
        (void)vibe_dig_mark(&g, g.samples + 16u, 1000000u + (uint64_t)(g.samples + 16u) * 312u);
        vibe_dig_push(&g, buf, 16u);
    }
}

TEST_CASE(a_dc_beyond_2g_clears_dc_ok_on_both_sides)
{
    static const int16_t k_dc[] = { 1000, 4094, -1000, -4096 };
    for (unsigned i = 0; i < 4u; ++i) {
        const as_rotor_t r = { .rpm = 6000.0 };
        start(&r, 6000u, 1u, 1u);
        push_pattern(k_dc[i], k_dc[i], 3200u);
        CHECK(reps.n > 0u);
        if ((reps.flags_or & VIBE_F_DC_OK) != 0u) {
            T_FAIL("a DC of %d counts set DC_OK", k_dc[i]);
        }
    }
    /* Within 2g it holds: 500 counts, 1.95g. */
    const as_rotor_t r = { .rpm = 6000.0 };
    start(&r, 6000u, 1u, 1u);
    push_pattern(500, 500, 3200u);
    CHECK((reps.flags_and & VIBE_F_DC_OK) != 0u);
}

TEST_CASE(the_ends_the_part_reaches_at_3200hz_are_clipped)
{
    /* The lowest bit is 0 at 3,200Hz: +4,094 is the top, -4,096 the
     * bottom. */
    const as_rotor_t r = { .rpm = 6000.0 };
    start(&r, 6000u, 1u, 1u);
    push_pattern(0, 4094, 3200u);
    CHECK((reps.flags_and & VIBE_F_CLIPPED) != 0u);
    start(&r, 6000u, 1u, 1u);
    push_pattern(0, -4096, 3200u);
    CHECK((reps.flags_and & VIBE_F_CLIPPED) != 0u);
    start(&r, 6000u, 1u, 1u);
    push_pattern(-4094, 4092, 3200u);
    CHECK((reps.flags_or & VIBE_F_CLIPPED) == 0u);
}

TEST_CASE(a_restart_forgets_the_frequency_found_before_it)
{
    /* No panel rpm: the 1x found at 6,000rpm.  After a restart or a gap
     * the samples before are gone and so is their peak: the reports carry
     * no frequency until a new search finds one. */
    const as_rotor_t r = { .rpm = 6000.0, .a1 = 0.2, .noise_g = 0.016,
                           .max_late_us = 30u };
    for (int how = 0; how < 2; ++how) {
        start(&r, 0u, 70u + (uint64_t)how, 0u);
        run(400u);
        CHECK(g.rpm_x10_s != 0u);
        if (how == 0) {
            vibe_dig_restart(&g);
        } else {
            for (unsigned k = 0; k < 40u; ++k) {
                (void)as_next(&gen);
            }
            CHECK_EQ(vibe_dig_mark(&g, g.samples + 16u, as_stamp(&gen, gen.k + 16u)),
                     VIBE_CLOCK_GAP);
        }
        CHECK_EQ(g.rpm_x10_s, 0u);
        memset(&reps, 0, sizeof(reps));
        /* 500ms: under the 640ms the ring needs before a search. */
        int16_t b[16];
        for (uint32_t i = 0; i < 100u; ++i) {
            for (unsigned k = 0; k < 16u; ++k) {
                b[k] = as_next(&gen);
            }
            vibe_dig_push(&g, b, 16u);
        }
        CHECK(reps.n >= 1u);
        CHECK((reps.flags_or & VIBE_F_VALID) == 0u);
        /* With a panel rpm the frequency comes back from it at once. */
        vibe_dig_set_rpm(&g, 6000u);
        vibe_dig_restart(&g);
        for (uint32_t i = 0; i < 50u; ++i) {
            for (unsigned k = 0; k < 16u; ++k) {
                b[k] = as_next(&gen);
            }
            vibe_dig_push(&g, b, 16u);
        }
        CHECK(g.rpm_x10_s != 0u);
    }
}

TEST_CASE(the_demodulators_rev_min_is_held_to_4_to_10)
{
    static vibe_demod_t d;
    vibe_cfg_t c;
    vibe_cfg_default(&c);
    CHECK_EQ(c.rev_min, 0u);
    vibe_demod_init(&d, &c, NULL, NULL);
    CHECK_EQ(d.cfg.rev_min, VIBE_REV_MIN);
    c.rev_min = 2u;
    vibe_demod_init(&d, &c, NULL, NULL);
    CHECK_EQ(d.cfg.rev_min, VIBE_REV_MIN_LOW);
    c.rev_min = 200u;
    vibe_demod_init(&d, &c, NULL, NULL);
    CHECK_EQ(d.cfg.rev_min, VIBE_REV_MIN);
    /* 30,000rpm at 3,200Hz is 6.4 samples a turn: out of range at 10,
     * in range at 5. */
    c.fs_hz = 3200u;
    c.window = 800u;
    c.rev_min = 0u;
    vibe_demod_init(&d, &c, NULL, NULL);
    vibe_demod_set_rpm(&d, 300000u);
    static int16_t z[1600];
    for (unsigned k = 0; k < 1600u; ++k) {
        z[k] = 2048;
    }
    vibe_demod_push(&d, z, 1600u);
    CHECK(d.rpm_bad);
    c.rev_min = 5u;
    vibe_demod_init(&d, &c, NULL, NULL);
    vibe_demod_set_rpm(&d, 300000u);
    vibe_demod_push(&d, z, 1600u);
    CHECK(!d.rpm_bad);
}

int main(void)
{
    RUN(the_rate_rpm_and_1x_on_a_clock_5pct_off);
    RUN(the_panels_rpm_5pct_off_is_held_to_the_real_peak);
    RUN(the_band_ends_and_a_low_rpm_hint_are_held_to_the_peak);
    RUN(the_panels_rpm_over_noise_alone_is_taken_as_it_is);
    RUN(neither_a_peak_nor_an_rpm_reports_no_frequency);
    RUN(an_ambiguous_peak_without_an_rpm_reports_no_frequency);
    RUN(lost_samples_are_a_gap_and_the_path_starts_again);
    RUN(three_runs_through_the_path_find_the_blade_and_the_mass);
    RUN(a_dc_beyond_2g_clears_dc_ok_on_both_sides);
    RUN(the_ends_the_part_reaches_at_3200hz_are_clipped);
    RUN(a_restart_forgets_the_frequency_found_before_it);
    RUN(the_demodulators_rev_min_is_held_to_4_to_10);
    return test_summary("vibe_dig");
}
