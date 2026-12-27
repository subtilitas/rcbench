/**
 * @file
 * @brief The 1x found in the vibration (shared/vibe/vibe_peak.c): a tone
 *         between bins, the 1x beside a stronger blade-pass and a stronger 2x,
 *         a band that holds no peak, noise alone, the band around an rpm on a
 *         clock 5% off, a blade-pass above half the rate, a line counted twice,
 *         ties and drift.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "adxl_synth.h"
#include "vibe_peak.h"

static vibe_peak_t pk;
static int16_t x[VIBE_PEAK_N];

/** @brief @p f in Hz as sampled at 3,200Hz: folded into 0 to 1,600Hz. */
static double fold(double f)
{
    const double m = fmod(f, 3200.0);
    return m > 1600.0 ? 3200.0 - m : m;
}

static void fill(const as_rotor_t *r, uint64_t seed)
{
    as_gen_t g;
    as_init(&g, r, seed);
    for (uint32_t i = 0; i < VIBE_PEAK_N; ++i) {
        x[i] = as_next(&g);
    }
}

TEST_CASE(a_tone_between_bins_is_placed_within_0_05_bins)
{
    vibe_peak_init(&pk);
    /* 1,000 to 30,000rpm, 0.2g, 16mg of noise, no drift. */
    static const double k_rpm[] = { 1000.0, 2345.6, 5000.0, 8123.0, 10000.0,
                                    17777.0, 30000.0 };
    for (unsigned i = 0; i < sizeof(k_rpm) / sizeof(k_rpm[0]); ++i) {
        const as_rotor_t r = { .rpm = k_rpm[i], .a1 = 0.2, .noise_g = 0.016 };
        fill(&r, 99u + i);
        vibe_peak_res_t p;
        CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
        const double f = k_rpm[i] / 60.0;
        const double err_bins = (p.f_mhz / 1000.0 - f) / 1.5625;
        printf("      %.1frpm: %.4fHz found, %.4f bins off, snr %u\n", k_rpm[i],
               p.f_mhz / 1000.0, err_bins, p.snr);
        CHECK(fabs(err_bins) < 0.05);
        CHECK(p.snr >= VIBE_PEAK_SNR);
    }
}

TEST_CASE(a_stronger_blade_pass_or_2x_does_not_pass_for_the_1x)
{
    vibe_peak_init(&pk);
    /* 3 blades: the blade-pass 4 times the 1x. */
    const as_rotor_t r3 = { .rpm = 6000.0, .a1 = 0.05, .ab = 0.2, .blades = 3,
                            .noise_g = 0.016 };
    fill(&r3, 7u);
    vibe_peak_res_t p;
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 3u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 100.0) < 0.1);
    /* 2 blades: the 2x and blade-pass 3 times the 1x. */
    const as_rotor_t r2 = { .rpm = 9000.0, .a1 = 0.05, .a2 = 0.15, .noise_g = 0.016 };
    fill(&r2, 8u);
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 150.0) < 0.1);
    /* A 1x alone, strong: its half is not taken. */
    const as_rotor_t r1 = { .rpm = 9000.0, .a1 = 0.5, .noise_g = 0.016 };
    fill(&r1, 9u);
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 4u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 150.0) < 0.1);
}

TEST_CASE(a_blade_pass_from_a_1x_between_bins_is_scored_where_it_lies)
{
    /* 4 blades at 1,074rpm: the 1x at 17.9Hz lies 0.46 bins off bin 11;
     * 4 times that is 1.8 bins off bin 44, outside the three bins around
     * it.  The blade-pass is 4 times the 1x. */
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 1074.0, .a1 = 0.05, .ab = 0.2, .blades = 4,
                           .noise_g = 0.016 };
    fill(&r, 7u);
    vibe_peak_res_t p;
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 4u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 17.9) < 0.05);
    /* Over a grid of rpm and blade counts: the 1x found, within 0.1Hz
     * (0.064 bins) beside a blade-pass 16 times its power. */
    for (int b = 2; b <= 6; ++b) {
        for (double rpm = 900.0; rpm < 12000.0; rpm *= 1.37) {
            const as_rotor_t q = { .rpm = rpm, .a1 = 0.05, .ab = 0.2, .blades = b,
                                   .noise_g = 0.016 };
            fill(&q, 11u + (uint64_t)b);
            if (!vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, (uint8_t)b, &p)
                    || fabs(p.f_mhz / 1000.0 - rpm / 60.0) > 0.1) {
                T_FAIL("%d blades at %.0frpm: %.3fHz, want %.3fHz", b, rpm,
                       p.f_mhz / 1000.0, rpm / 60.0);
            }
        }
    }
}

TEST_CASE(a_blade_pass_above_half_the_rate_folds_into_the_score)
{
    /* 6 blades at 30,000rpm: the 1x at 500Hz, the blade-pass at 3,000Hz,
     * above the 1,600Hz Nyquist frequency.  Sampled, it folds to 200Hz,
     * inside the band, 4 times the 1x.  Without a panel rpm the 1x
     * stands: its score counts the blade-pass where it folds. */
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 30000.0, .a1 = 0.05, .ab = 0.2, .blades = 6,
                           .noise_g = 0.016 };
    fill(&r, 31u);
    vibe_peak_res_t p;
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 6u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 500.0) < 0.1);
    CHECK(!p.ambig);
    /* A grid: blade counts 3 to 12, rpm whose blade-pass folds into the
     * band below the 1x or above it.  Where the folded pass's own 2x or
     * blade-pass folds back onto the 1x, the two explain each other and
     * the band alone cannot tell them apart: ambig.  Elsewhere the 1x. */
    unsigned n_one = 0u;
    unsigned n_ambig = 0u;
    for (int b = 3; b <= 12; ++b) {
        for (double rpm = 9000.0; rpm <= 38400.0; rpm += 2900.0) {
            const double f = rpm / 60.0;
            const double fb = fold(b * f);
            if (b * f <= 1600.0 || fb < 12.0 || fb > 638.0 || fabs(fb - f) < 8.0
                || fabs(fb - 2.0 * f) < 8.0) {
                continue;   /* no fold into the band, or on the 1x or 2x */
            }
            const double back = fmin(fabs(fold(b * fb) - f), fabs(fold(2.0 * fb) - f));
            if (back > 1.5 * 1.5625 && back < 3.0 * 1.5625) {
                continue;   /* at the edge of the three bins around the 1x */
            }
            const bool want_ambig = back <= 1.5 * 1.5625;
            const as_rotor_t q = { .rpm = rpm, .a1 = 0.05, .ab = 0.2, .blades = b,
                                   .noise_g = 0.016 };
            fill(&q, 40u + (uint64_t)b);
            const bool ok = vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, (uint8_t)b, &p);
            if (want_ambig ? !p.ambig
                           : (!ok || p.ambig || fabs(p.f_mhz / 1000.0 - f) > 0.1)) {
                T_FAIL("%d blades at %.0frpm (pass folds to %.1fHz): %.3fHz, ambig %d, "
                       "want %s", b, rpm, fb, p.f_mhz / 1000.0, (int)p.ambig,
                       want_ambig ? "ambig" : "the 1x");
            }
            n_one += want_ambig ? 0u : 1u;
            n_ambig += want_ambig ? 1u : 0u;
        }
    }
    printf("      grid: %u points find the 1x, %u are ambiguous\n", n_one, n_ambig);
    CHECK(n_one >= 25u);
}

TEST_CASE(a_fundamental_and_its_alias_that_explain_each_other_are_ambiguous)
{
    /* 6 blades at 25,945rpm: the 1x at 432.4Hz (0.05g), the blade-pass at
     * 2,594.5Hz (0.2g) folds to 605.5Hz.  605.5Hz's own 6th harmonic,
     * 3,633Hz, folds back to 432Hz: each line is the other's blade-pass,
     * and noise decides which scores higher.  Without the panel's rpm no
     * frequency stands; with it, the 1x. */
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 25945.0, .a1 = 0.05, .ab = 0.2, .blades = 6,
                           .noise_g = 0.016 };
    vibe_peak_res_t p;
    uint32_t lo = 0;
    uint32_t hi = 0;
    vibe_peak_band(25945u, 8u, 3200000u, 3200000u, &lo, &hi);
    for (uint64_t seed = 1u; seed <= 12u; ++seed) {
        fill(&r, seed);
        (void)vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 6u, &p);
        if (!p.ambig) {
            T_FAIL("seed %u: no rpm, %.3fHz not ambiguous", (unsigned)seed,
                   p.f_mhz / 1000.0);
        }
        if (!vibe_peak_find(&pk, x, 3200000u, lo, hi, 6u, &p) || p.ambig
                || fabs(p.f_mhz / 1000.0 - 25945.0 / 60.0) > 0.1) {
            T_FAIL("seed %u: rpm given, %.3fHz, ambig %d", (unsigned)seed,
                   p.f_mhz / 1000.0, (int)p.ambig);
        }
    }
}

TEST_CASE(a_harmonic_that_folds_onto_a_counted_bin_counts_once)
{
    /* 5 blades at 6,400rpm: the 1x at 106.7Hz, the blade-pass at 533.3Hz,
     * 4 times the 1x.  The blade-pass's own 5th harmonic, 2,666.7Hz, folds
     * back onto 533.3Hz: counted twice, it would outscore the 1x. */
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 6400.0, .a1 = 0.05, .ab = 0.2, .blades = 5,
                           .noise_g = 0.016 };
    fill(&r, 61u);
    vibe_peak_res_t p;
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 5u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 6400.0 / 60.0) < 0.1);
}

TEST_CASE(the_edge_cases_of_the_choice)
{
    vibe_peak_init(&pk);
    vibe_peak_res_t p;
    uint32_t lo = 0;
    uint32_t hi = 0;
    /* A tone exactly between two bins (64.5 bins, 100.78Hz): the two bins
     * hold near equal power; either places it at 64.5.  The part's own
     * noise, 16mg, rides on every sample. */
    const as_rotor_t mid = { .rpm = 64.5 * 1.5625 * 60.0, .a1 = 0.2, .noise_g = 0.016 };
    fill(&mid, 51u);
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 64.5 * 1.5625) < 0.05);
    /* With a panel rpm, a blade-pass that folds to within the hint's
     * band: 6 blades at 27,234rpm, the 1x at 453.9Hz, the blade-pass
     * folded to 476.6Hz, 4 times stronger. */
    const as_rotor_t folded = { .rpm = 27234.0, .a1 = 0.05, .ab = 0.2, .blades = 6,
                                .noise_g = 0.016 };
    fill(&folded, 52u);
    vibe_peak_band(27234u, 8u, 3200000u, 3200000u, &lo, &hi);
    CHECK(476600u > lo && 476600u < hi);
    CHECK(vibe_peak_find(&pk, x, 3200000u, lo, hi, 6u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 453.9) < 0.1);
    /* The real 1x 7.5% above the panel's rpm: inside the band's edge. */
    const as_rotor_t edge = { .rpm = 8600.0, .a1 = 0.2, .noise_g = 0.016 };
    fill(&edge, 53u);
    vibe_peak_band(8000u, 8u, 3200000u, 3200000u, &lo, &hi);
    CHECK(vibe_peak_find(&pk, x, 3200000u, lo, hi, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 8600.0 / 60.0) < 0.05);
    /* No rotor, a 0.3g offset and a drift of 0.1g over the 0.64s window:
     * no peak in the band from 10Hz. */
    const as_rotor_t still = { .offset_g = 0.3, .noise_g = 0.016 };
    fill(&still, 54u);
    for (uint32_t i = 0; i < VIBE_PEAK_N; ++i) {
        x[i] = (int16_t)(x[i] + 2 * (int32_t)lround(0.1 / 0.0039 / 2.0 * i / VIBE_PEAK_N));
    }
    CHECK(!vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
}

TEST_CASE(a_band_around_a_low_rpm_still_resolves_its_peak)
{
    /* 1,000rpm with the panel at 1,050rpm: +-8% is 16.1Hz to 18.9Hz, two
     * bins; the band widens to hold the peak and its neighbours. */
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 1000.0, .a1 = 0.2, .noise_g = 0.016 };
    fill(&r, 21u);
    uint32_t lo = 0;
    uint32_t hi = 0;
    vibe_peak_band(1050u, 8u, 3200000u, 3200000u, &lo, &hi);
    vibe_peak_res_t p;
    CHECK(vibe_peak_find(&pk, x, 3200000u, lo, hi, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 1000.0 / 60.0) < 0.05);
    /* 600rpm, the lowest the free band holds: 10Hz, bin 6.4. */
    const as_rotor_t r6 = { .rpm = 600.0, .a1 = 0.2, .noise_g = 0.016 };
    fill(&r6, 22u);
    vibe_peak_band(620u, 8u, 3200000u, 3200000u, &lo, &hi);
    CHECK(vibe_peak_find(&pk, x, 3200000u, lo, hi, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 10.0) < 0.05);
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 10.0) < 0.05);
    /* 38,400rpm, the highest: 640Hz. */
    const as_rotor_t rh = { .rpm = 38400.0, .a1 = 0.2, .noise_g = 0.016 };
    fill(&rh, 23u);
    CHECK(vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 640.0) < 0.05);
}

TEST_CASE(noise_alone_and_an_empty_band_find_nothing)
{
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 6000.0, .a1 = 0.0, .noise_g = 0.016 };
    fill(&r, 3u);
    vibe_peak_res_t p;
    if (vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p)) { printf("      drift %.4fHz snr %u\n", p.f_mhz / 1000.0, p.snr); }
    CHECK(!vibe_peak_find(&pk, x, 3200000u, 10000u, 640000u, 2u, &p));
    CHECK(!p.found);
    /* A tone at 100Hz, a band from 200Hz to 300Hz. */
    const as_rotor_t t = { .rpm = 6000.0, .a1 = 0.2, .noise_g = 0.016 };
    fill(&t, 4u);
    CHECK(!vibe_peak_find(&pk, x, 3200000u, 200000u, 300000u, 0u, &p));
    /* A band narrower than a bin widens around its middle: the 100Hz
     * tone is found from 100Hz to 101Hz.  No rate finds nothing. */
    CHECK(vibe_peak_find(&pk, x, 3200000u, 100000u, 101000u, 0u, &p));
    CHECK(fabs(p.f_mhz / 1000.0 - 100.0) < 0.05);
    CHECK(!vibe_peak_find(&pk, x, 0u, 10000u, 640000u, 0u, &p));
    /* A band past half the rate holds nothing. */
    CHECK(!vibe_peak_find(&pk, x, 3200000u, 1700000u, 1800000u, 0u, &p));
    /* All samples at one end: no peak, no overflow. */
    for (uint32_t i = 0; i < VIBE_PEAK_N; ++i) {
        x[i] = (int16_t)((i & 1u) ? 32767 : -32768);
    }
    (void)vibe_peak_find(&pk, x, 3200000u, 10000u, 1600000u, 0u, &p);
}

TEST_CASE(the_band_around_an_rpm_follows_the_sensors_clock)
{
    uint32_t lo = 0;
    uint32_t hi = 0;
    /* 6,000rpm = 100Hz; the part 5% fast sees it at 100 / 1.05 on its
     * nominal scale. */
    vibe_peak_band(6000u, 8u, 3200000u, 3360000u, &lo, &hi);
    CHECK_NEAR(lo, 95238.1 * 0.92, 2.0);
    CHECK_NEAR(hi, 95238.1 * 1.08, 2.0);
    vibe_peak_band(6000u, 8u, 3200000u, 3200000u, &lo, &hi);
    CHECK_EQ(lo, 92000u);
    CHECK_EQ(hi, 108000u);
    vibe_peak_band(6000u, 200u, 3200000u, 0u, &lo, &hi);
    CHECK_EQ(lo, 0u);
}

TEST_CASE(a_tone_on_a_clock_5pct_slow_reads_on_the_samples_scale)
{
    vibe_peak_init(&pk);
    const as_rotor_t r = { .rpm = 6000.0, .a1 = 0.2, .noise_g = 0.016, .drift = -0.05 };
    fill(&r, 5u);
    vibe_peak_res_t p;
    uint32_t lo = 0;
    uint32_t hi = 0;
    vibe_peak_band(6000u, 8u, 3200000u, 3040000u, &lo, &hi);
    CHECK(vibe_peak_find(&pk, x, 3200000u, lo, hi, 2u, &p));
    /* 100Hz at 3,040 samples a second reads 105.26Hz at 3,200. */
    CHECK(fabs(p.f_mhz / 1000.0 - 100.0 / 0.95) < 0.08);
}

int main(void)
{
    RUN(a_tone_between_bins_is_placed_within_0_05_bins);
    RUN(a_stronger_blade_pass_or_2x_does_not_pass_for_the_1x);
    RUN(a_blade_pass_from_a_1x_between_bins_is_scored_where_it_lies);
    RUN(a_blade_pass_above_half_the_rate_folds_into_the_score);
    RUN(a_fundamental_and_its_alias_that_explain_each_other_are_ambiguous);
    RUN(a_harmonic_that_folds_onto_a_counted_bin_counts_once);
    RUN(the_edge_cases_of_the_choice);
    RUN(a_band_around_a_low_rpm_still_resolves_its_peak);
    RUN(noise_alone_and_an_empty_band_find_nothing);
    RUN(the_band_around_an_rpm_follows_the_sensors_clock);
    RUN(a_tone_on_a_clock_5pct_slow_reads_on_the_samples_scale);
    return test_summary("vibe_peak");
}
