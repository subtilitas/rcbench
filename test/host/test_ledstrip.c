/**
 * @file
 * @brief The LED strip's colour ramp, brightness and modes
 *         (shared/ledstrip/ledstrip.c, ledstrip_ramp.c).
 *
 * Under test: the ramp's ends exact and every entry against
 * teal + (orange - teal) x share^0.8 within 1 count; the brightness from
 * 38 to 255; the POWER share at 0, 1, above 1, for negative power and
 * under a 100W peak; the TEMPERATURE share below 24C, above 70C, between
 * and without a sensor; the chip colour before brightness; and the frame
 * a mode builds, byte by byte in G, R, B order, with nothing written past
 * it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "ledstrip.h"

static const uint8_t TEAL[3] = { 26, 217, 242 };
static const uint8_t ORANGE[3] = { 255, 89, 20 };

TEST_CASE(the_ramps_ends_are_exact)
{
    for (int j = 0; j < 3; ++j) {
        CHECK_EQ(ls_ramp_rgb[0][j], TEAL[j]);
        CHECK_EQ(ls_ramp_rgb[255][j], ORANGE[j]);
    }
}

TEST_CASE(the_ramp_follows_share_to_the_power_0_8_within_1_count)
{
    int bad = 0;
    for (int i = 0; i < 256; ++i) {
        const double u = pow(i / 255.0, 0.8);
        for (int j = 0; j < 3; ++j) {
            const double want = TEAL[j] + (ORANGE[j] - TEAL[j]) * u;
            const double d = fabs(ls_ramp_rgb[i][j] - want);
            if (d > 1.0 && bad++ < 5) {
                printf("      entry %d channel %d: %u, want %.2f\n", i, j,
                       ls_ramp_rgb[i][j], want);
            }
        }
    }
    CHECK_EQ(bad, 0);
    /* Red rises and green and blue fall, entry by entry. */
    for (int i = 1; i < 256; ++i) {
        CHECK(ls_ramp_rgb[i][0] >= ls_ramp_rgb[i - 1][0]);
        CHECK(ls_ramp_rgb[i][1] <= ls_ramp_rgb[i - 1][1]);
        CHECK(ls_ramp_rgb[i][2] <= ls_ramp_rgb[i - 1][2]);
    }
    uint8_t rgb[3];
    ls_ramp(128, rgb);
    CHECK(memcmp(rgb, ls_ramp_rgb[128], 3) == 0);
}

TEST_CASE(brightness_runs_linear_from_15pct_to_full)
{
    CHECK_EQ(ls_bright(0), 38);
    CHECK_EQ(ls_bright(255), 255);
    CHECK_EQ(ls_bright(128), 38 + (217 * 128 + 127) / 255);
    for (int s = 1; s < 256; ++s) {
        CHECK(ls_bright((uint8_t)s) >= ls_bright((uint8_t)(s - 1)));
    }
}

TEST_CASE(the_power_share)
{
    CHECK_EQ(ls_share_power(0, 2000000), 0);
    CHECK_EQ(ls_share_power(2000000, 2000000), 255);
    CHECK_EQ(ls_share_power(3000000, 2000000), 255); /* above 1 */
    CHECK_EQ(ls_share_power(1000000, 2000000), 128); /* 127.5 rounds up */
    CHECK_EQ(ls_share_power(-500000, 2000000), 0);   /* regenerating */
    CHECK_EQ(ls_share_power(99999, 99999), 0);       /* peak under 100W */
    CHECK_EQ(ls_share_power(100000, 100000), 255);   /* peak at 100W */
    CHECK_EQ(ls_share_power(INT32_MAX - 1, INT32_MAX), 255);
    CHECK_EQ(ls_share_power(1, INT32_MAX), 0);
}

TEST_CASE(the_temperature_share)
{
    CHECK_EQ(ls_share_temp(-40 * 16), 0);
    CHECK_EQ(ls_share_temp(24 * 16), 0);
    CHECK_EQ(ls_share_temp(24 * 16 + 1), 0); /* 0.35 rounds down */
    CHECK_EQ(ls_share_temp(24 * 16 + 2), 1);
    CHECK_EQ(ls_share_temp(47 * 16), 128);   /* the middle, 127.5 up */
    CHECK_EQ(ls_share_temp(70 * 16), 255);
    CHECK_EQ(ls_share_temp(150 * 16), 255);
}

TEST_CASE(the_share_a_mode_takes)
{
    ls_input_t in = { .power_mw = 500000, .peak_mw = 1000000,
                      .temp_x16 = 70 * 16, .temp_ok = true };
    CHECK_EQ(ls_share(LS_MODE_POWER, &in), 128);
    CHECK_EQ(ls_share(LS_MODE_TEMP, &in), 255);
    CHECK_EQ(ls_share(LS_MODE_OFF, &in), -1);
    CHECK_EQ(ls_share((ls_mode_t)3, &in), -1);
    CHECK_EQ(ls_share(LS_MODE_POWER, NULL), -1);
    in.temp_ok = false;
    CHECK_EQ(ls_share(LS_MODE_TEMP, &in), -1); /* no sensor: dark */
}

TEST_CASE(the_chip_shows_the_colour_before_brightness)
{
    ls_input_t in = { .power_mw = 0, .peak_mw = 1000000 };
    uint8_t rgb[3] = { 1, 2, 3 };
    CHECK(ls_chip_rgb(LS_MODE_POWER, &in, rgb));
    CHECK(memcmp(rgb, TEAL, 3) == 0);
    in.power_mw = 1000000;
    CHECK(ls_chip_rgb(LS_MODE_POWER, &in, rgb));
    CHECK(memcmp(rgb, ORANGE, 3) == 0);
    in.power_mw = 500000;
    CHECK(ls_chip_rgb(LS_MODE_POWER, &in, rgb));
    CHECK(memcmp(rgb, ls_ramp_rgb[128], 3) == 0);

    /* TEMPERATURE without a sensor: the strip is dark, the chip teal. */
    in.temp_ok = false;
    CHECK(ls_chip_rgb(LS_MODE_TEMP, &in, rgb));
    CHECK(memcmp(rgb, TEAL, 3) == 0);
    in.temp_ok = true;
    in.temp_x16 = 100 * 16;
    CHECK(ls_chip_rgb(LS_MODE_TEMP, &in, rgb));
    CHECK(memcmp(rgb, ORANGE, 3) == 0);

    /* OFF: the view draws its grey; the colour is left alone. */
    uint8_t keep[3] = { 9, 9, 9 };
    CHECK(!ls_chip_rgb(LS_MODE_OFF, &in, keep));
    CHECK(!ls_chip_rgb((ls_mode_t)5, &in, keep));
    CHECK_EQ(keep[0], 9);
    CHECK_EQ(keep[1], 9);
    CHECK_EQ(keep[2], 9);
}

/** Every LED of @p f is (g, r, b). */
static int uniform(const ls_frame_t *f, uint8_t g, uint8_t r, uint8_t b)
{
    for (size_t i = 0; i < LS_N; ++i) {
        if (f->grb[3 * i] != g || f->grb[3 * i + 1] != r
            || f->grb[3 * i + 2] != b) {
            return 0;
        }
    }
    return 1;
}

TEST_CASE(the_frame_a_mode_builds)
{
    ls_frame_t f;
    ls_input_t in = { .power_mw = 0, .peak_mw = 1000000 };

    /* Share 0: teal at 38, floored to (3, 32, 36), sent G, R, B. */
    CHECK_EQ(ls_build(&f, LS_MODE_POWER, &in), LS_CAP_PASS);
    CHECK(uniform(&f, 32, 3, 36));

    /* Share 255: orange at 255, over the cap, scaled. */
    in.power_mw = 1000000;
    CHECK_EQ(ls_build(&f, LS_MODE_POWER, &in), LS_CAP_SCALED);
    CHECK(uniform(&f, 82, 236, 18));

    /* Peak under 100W: share 0, teal at 38. */
    in.peak_mw = 90000;
    in.power_mw = 90000;
    CHECK_EQ(ls_build(&f, LS_MODE_POWER, &in), LS_CAP_PASS);
    CHECK(uniform(&f, 32, 3, 36));

    /* TEMPERATURE below 24C: teal at 38; no sensor: all off. */
    in.temp_ok = true;
    in.temp_x16 = 20 * 16;
    CHECK_EQ(ls_build(&f, LS_MODE_TEMP, &in), LS_CAP_PASS);
    CHECK(uniform(&f, 32, 3, 36));
    in.temp_ok = false;
    memset(f.grb, 0xAA, sizeof f.grb);
    CHECK_EQ(ls_build(&f, LS_MODE_TEMP, &in), LS_CAP_PASS);
    CHECK(uniform(&f, 0, 0, 0));

    /* OFF and no input: all off. */
    memset(f.grb, 0xAA, sizeof f.grb);
    CHECK_EQ(ls_build(&f, LS_MODE_OFF, &in), LS_CAP_PASS);
    CHECK(uniform(&f, 0, 0, 0));
    memset(f.grb, 0xAA, sizeof f.grb);
    CHECK_EQ(ls_build(&f, LS_MODE_POWER, NULL), LS_CAP_PASS);
    CHECK(uniform(&f, 0, 0, 0));
}

TEST_CASE(the_build_writes_only_its_frame)
{
    struct {
        ls_frame_t f;
        uint8_t guard[16];
    } g;
    memset(&g, 0xA5, sizeof g);
    const ls_input_t in = { .power_mw = 1000000, .peak_mw = 1000000 };
    CHECK_EQ(ls_build(&g.f, LS_MODE_POWER, &in), LS_CAP_SCALED);
    for (size_t i = 0; i < sizeof g.guard; ++i) {
        CHECK_EQ(g.guard[i], 0xA5);
    }
    CHECK(uniform(&g.f, 82, 236, 18));
}

TEST_CASE(a_share_at_the_middle_is_the_ramp_times_brightness)
{
    ls_frame_t f;
    const ls_input_t in = { .power_mw = 500000, .peak_mw = 1000000 };
    const uint8_t *c = ls_ramp_rgb[128];
    const unsigned b = ls_bright(128);
    const uint8_t g = (uint8_t)(c[1] * b / 255u);
    const uint8_t r = (uint8_t)(c[0] * b / 255u);
    const uint8_t bl = (uint8_t)(c[2] * b / 255u);
    const unsigned s = 28u * ((unsigned)g + r + bl);
    CHECK_EQ(ls_build(&f, LS_MODE_POWER, &in),
             s > 9450u ? LS_CAP_SCALED : LS_CAP_PASS);
    if (s <= 9450u) {
        CHECK(uniform(&f, g, r, bl));
    } else {
        CHECK(uniform(&f, (uint8_t)(g * 9450u / s), (uint8_t)(r * 9450u / s),
                      (uint8_t)(bl * 9450u / s)));
    }
}

int main(void)
{
    RUN(the_ramps_ends_are_exact);
    RUN(the_ramp_follows_share_to_the_power_0_8_within_1_count);
    RUN(brightness_runs_linear_from_15pct_to_full);
    RUN(the_power_share);
    RUN(the_temperature_share);
    RUN(the_share_a_mode_takes);
    RUN(the_chip_shows_the_colour_before_brightness);
    RUN(the_frame_a_mode_builds);
    RUN(the_build_writes_only_its_frame);
    RUN(a_share_at_the_middle_is_the_ramp_times_brightness);
    return test_summary("ledstrip");
}
