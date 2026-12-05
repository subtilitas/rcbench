/**
 * @file test_rpbb_map.c
 * @brief The TPS55285 register image as rpbb targets
 *        (firmware/rpbb/core/rpbb_map.c).
 *
 * Under test: the reset image (5.002V, 2.5mV/us, 5.0A limit on, 128us,
 * OE 0); VOUT at 780h for the four INTFB codes with the 15.0V cap; the
 * external feedback ratio of decision D5; CDC only with CDC_OPTION 1;
 * the current limit, OCP delay and slew codes; the MODE bits; the highest
 * target with CDC at 6.35A.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_map.h"
#include "tps55285.h"

TEST_CASE(reset_image_is_5v_at_2_5mv_per_us_and_off)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    rpbb_map_t m;
    rpbb_map_cfg(&c, &m);
    /* 282.09mV / 0.0564 */
    CHECK_EQ(m.vset_mv, 5002);
    CHECK_FEQ(m.sp.vset, 5.002f);
    CHECK_FEQ(m.sp.sr_v_per_s, 2500.0f);
    CHECK_FEQ(m.sp.cdc_v_per_a, 0.0f);
    CHECK_FEQ(m.sp.ilim_a, 5.0f);
    CHECK(m.sp.ilim_en);
    CHECK_EQ(m.sp.ocp_delay_ticks, rpbb_ticks_ceil(128u));
    CHECK_EQ(m.sp.ocp_delay_ticks, 13u);
    CHECK(!m.oe);
    CHECK(!m.fpwm);
    CHECK(!m.dischg);
}

TEST_CASE(vout_at_780h_for_every_intfb_capped_at_15v)
{
    /* 1128.84mV / 0.2256, 0.1128, 0.0752, 0.0564 */
    static const int32_t want[4] = { 5004, 10007, 15000, 15000 };
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    c.vref = 0x780;
    for (uint8_t i = 0; i < 4u; ++i) {
        c.intfb = i;
        CHECK_EQ(rpbb_map_vset_mv(&c), want[i]);
    }
    /* the lowest code: 45mV / 0.0564 = 0.80V */
    c.intfb = 3;
    c.vref = 0;
    CHECK_EQ(rpbb_map_vset_mv(&c), 798);
}

TEST_CASE(external_feedback_uses_the_evm_divider)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    c.fb = true;
    c.vref = 0x1A4; /* 282.09mV x (1 + 102k / 11.3k) = 2.828V */
    CHECK_EQ(rpbb_map_vset_mv(&c), 2828);
    c.vref = 0x7FF; /* 12.04V */
    CHECK_EQ(rpbb_map_vset_mv(&c), 12037);
}

TEST_CASE(cdc_slew_limit_delay_and_mode_bits)
{
    tps55285_cfg_t c;
    tps55285_cfg_reset(&c, false);
    c.cdc = 5;
    rpbb_map_t m;
    rpbb_map_cfg(&c, &m);
    CHECK_FEQ(m.sp.cdc_v_per_a, 0.0f);
    c.cdc_option = true;
    rpbb_map_cfg(&c, &m);
    CHECK_NEAR(m.sp.cdc_v_per_a, 0.100f, 1e-6f);

    static const float sr[4] = { 1250.0f, 2500.0f, 5000.0f, 10000.0f };
    static const uint32_t ocp_us[4] = { 128u, 3072u, 6144u, 12288u };
    for (uint8_t i = 0; i < 4u; ++i) {
        c.sr = i;
        c.ocp_delay = i;
        rpbb_map_cfg(&c, &m);
        CHECK_FEQ(m.sp.sr_v_per_s, sr[i]);
        CHECK_EQ(m.sp.ocp_delay_ticks, rpbb_ticks_ceil(ocp_us[i]));
    }
    c.current_limit = 127;
    c.current_limit_en = false;
    c.oe = true;
    c.fpwm = true;
    c.dischg = true;
    rpbb_map_cfg(&c, &m);
    CHECK_NEAR(m.sp.ilim_a, 6.35f, 1e-6f);
    CHECK(!m.sp.ilim_en);
    CHECK(m.oe);
    CHECK(m.fpwm);
    CHECK(m.dischg);
    c.current_limit = 0;
    rpbb_map_cfg(&c, &m);
    CHECK_NEAR(m.sp.ilim_a, 0.5f, 1e-6f);
}

TEST_CASE(cover_adds_cdc_at_6_35a_capped_at_15v)
{
    CHECK_EQ(rpbb_map_cover_mv(5000, 0.0f), 5000);
    /* CDC 111b: 0.14V/A x 6.35A = 889mV */
    CHECK_EQ(rpbb_map_cover_mv(1000, 0.140f), 1889);
    CHECK_EQ(rpbb_map_cover_mv(14500, 0.140f), 15000);
}

int main(void)
{
    RUN(reset_image_is_5v_at_2_5mv_per_us_and_off);
    RUN(vout_at_780h_for_every_intfb_capped_at_15v);
    RUN(external_feedback_uses_the_evm_divider);
    RUN(cdc_slew_limit_delay_and_mode_bits);
    RUN(cover_adds_cdc_at_6_35a_capped_at_15v);
    return test_summary("rpbb_map");
}
