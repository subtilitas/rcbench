/**
 * @file test_rpbb_limits.c
 * @brief Limit DAC levels of the rpbb board
 *        (firmware/rpbb/core/rpbb_limits.c).
 *
 * Under test: ILIM codes from the CC6905 scale (44mV/A around a zero of
 * 1.650V and a calibrated one), the 16.0A cap and the 0A floor; VLIM codes
 * through 18 / 118; the VLIM level against the 115% firmware threshold at
 * every target from 0 to 15V in 10mV steps, with the threshold's 1.0V
 * floor (always above it by at least 0.50V and 5%), and its 18.00V
 * ceiling; the order: on a rising target
 * VLIM is up before the ramp moves, on a falling target it stays until
 * VOUT_PRE is at or below 115% of the lower target and never sits below
 * 115% of VOUT_PRE's own target on the way; the four codes in channel
 * order A ILIM1, B VLIM1, C ILIM2, D VLIM2.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_limits.h"

TEST_CASE(ilim_codes_from_the_hall_scale)
{
    /* 1.650V + 44mV/A x 16A = 2.354V: 3213.96 codes */
    CHECK_EQ(rpbb_ilim_code(16000, 1650000), 3214);
    /* capped at 16A */
    CHECK_EQ(rpbb_ilim_code(20000, 1650000), 3214);
    CHECK_EQ(rpbb_ilim_code(16001, 1650000), 3214);
    /* 0.5A (bring-up): 1.672V, 2282.9 codes */
    CHECK_EQ(rpbb_ilim_code(500, 1650000), 2283);
    /* 0A: the zero itself, 2252.8 codes; below 0 counts as 0 */
    CHECK_EQ(rpbb_ilim_code(0, 1650000), 2253);
    CHECK_EQ(rpbb_ilim_code(-3000, 1650000), 2253);
    /* a calibrated zero of 1.640V moves every level by 13.65 codes */
    CHECK_EQ(rpbb_ilim_code(16000, 1640000), 3200);
}

TEST_CASE(vlim_codes_through_the_divider)
{
    /* 16.5V x 18 / 118 = 2.5169V: 3436.4 codes */
    CHECK_EQ(rpbb_vlim_code(16500), 3436);
    /* 6.25V: 0.9534V, 1301.6 codes */
    CHECK_EQ(rpbb_vlim_code(6250), 1302);
    CHECK_EQ(rpbb_vlim_code(0), 0);
    CHECK_EQ(rpbb_vlim_code(-100), 0);
    /* above 19.67V the code is full scale */
    CHECK_EQ(rpbb_vlim_code(25000), 4095);
}

TEST_CASE(vlim_sits_above_the_115_pct_threshold)
{
    /* below 869mV the firmware threshold is its 1.0V floor */
    CHECK_EQ(rpbb_vlim_mv(0), 1500);
    CHECK_EQ(rpbb_vlim_mv(-5), 1500);
    CHECK_EQ(rpbb_vlim_mv(200), 1500);
    CHECK_EQ(rpbb_vlim_mv(800), 1500);
    CHECK_EQ(rpbb_vlim_mv(1000), 1650);
    CHECK_EQ(rpbb_vlim_mv(5000), 6250);   /* 5.75V + 0.50V */
    CHECK_EQ(rpbb_vlim_mv(10000), 12000); /* 11.50V + 0.50V */
    CHECK_EQ(rpbb_vlim_mv(12000), 14400); /* 13.80V + 0.60V (5%) */
    CHECK_EQ(rpbb_vlim_mv(15000), 18000); /* 17.25V + 0.75V */
    CHECK_EQ(rpbb_vlim_mv(20000), 18000); /* ceiling */
    for (int32_t t = 0; t <= 15000; t += 10) {
        const int32_t v = rpbb_vlim_mv(t);
        const int32_t ovp = t * 115 / 100 > 1000 ? t * 115 / 100 : 1000;
        CHECK(v - ovp >= 500);
        CHECK((int64_t)(v - ovp) * 100 >= (int64_t)t * 5 - 100);
        /* the code keeps the order of the levels */
        CHECK(rpbb_vlim_code(v) > rpbb_vlim_code(ovp));
    }
}

TEST_CASE(vlim_rises_before_a_rising_ramp)
{
    rpbb_vlim_track_t t;
    rpbb_vlim_track_init(&t);
    CHECK(!t.valid);
    CHECK_EQ(rpbb_vlim_track(&t, 5000, 5000, 5000), 6250);
    CHECK(t.valid);
    /* new final target 15V, the ramp has not moved: VLIM is up at once */
    CHECK_EQ(rpbb_vlim_track(&t, 15000, 5000, 5000), 18000);
    CHECK_EQ(rpbb_vlim_track(&t, 15000, 10000, 10000), 18000);
}

TEST_CASE(vlim_falls_after_the_output_on_a_falling_ramp)
{
    rpbb_vlim_track_t t;
    rpbb_vlim_track_init(&t);
    (void)rpbb_vlim_track(&t, 15000, 15000, 15000);
    /* final 5V: the ramp still at 15V, so the level holds */
    CHECK_EQ(rpbb_vlim_track(&t, 5000, 15000, 15000), 18000);
    /* ramp at 12V, output still 14V: 14V > 115% of 12V (13.8V), holds */
    CHECK_EQ(rpbb_vlim_track(&t, 5000, 12000, 14000), 18000);
    /* output 13.8V = 115% of 12V: falls to the 12V level */
    CHECK_EQ(rpbb_vlim_track(&t, 5000, 12000, 13800), 14400);
    /* walk the ramp down 15V to 5V with the output 0.5V behind it; the
     * level never drops below the output plus 0.50V */
    rpbb_vlim_track_init(&t);
    (void)rpbb_vlim_track(&t, 15000, 15000, 15000);
    for (int32_t now = 15000; now >= 5000; now -= 50) {
        const int32_t vout = now + 500 > 15000 ? 15000 : now + 500;
        const int32_t v = rpbb_vlim_track(&t, 5000, now, vout);
        CHECK(v >= vout + 500);
    }
    /* at the end, with the output there, the 5V level */
    CHECK_EQ(rpbb_vlim_track(&t, 5000, 5000, 5000), 6250);
    /* down to 0V: the level falls to the floor's 1.5V once the output is
     * at or below the 1.0V floor of the threshold, not before */
    CHECK_EQ(rpbb_vlim_track(&t, 0, 0, 1001), 6250);
    CHECK_EQ(rpbb_vlim_track(&t, 0, 0, 1000), 1500);
}

TEST_CASE(codes_in_channel_order)
{
    const int32_t ilim[2] = {16000, 500};
    const int32_t zero[2] = {1650000, 1650000};
    const int32_t vlim[2] = {16500, 6250};
    uint16_t c[4];
    rpbb_limit_codes(c, ilim, zero, vlim);
    CHECK_EQ(c[RPBB_DAC_ILIM1], 3214);
    CHECK_EQ(c[RPBB_DAC_VLIM1], 3436);
    CHECK_EQ(c[RPBB_DAC_ILIM2], 2283);
    CHECK_EQ(c[RPBB_DAC_VLIM2], 1302);
    CHECK_EQ(RPBB_DAC_ILIM1, 0);
    CHECK_EQ(RPBB_DAC_VLIM1, 1);
    CHECK_EQ(RPBB_DAC_ILIM2, 2);
    CHECK_EQ(RPBB_DAC_VLIM2, 3);
}

int main(void)
{
    RUN(ilim_codes_from_the_hall_scale);
    RUN(vlim_codes_through_the_divider);
    RUN(vlim_sits_above_the_115_pct_threshold);
    RUN(vlim_rises_before_a_rising_ramp);
    RUN(vlim_falls_after_the_output_on_a_falling_ramp);
    RUN(codes_in_channel_order);
    return test_summary("rpbb_limits");
}
