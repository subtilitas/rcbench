/**
 * @file test_rpbb_loop.c
 * @brief The rpbb control loops (firmware/rpbb/core/rpbb_loop.c).
 *
 * Under test: the PI step's clamps and anti-windup (integrator inside the
 * clamp widened to hold 0, output leaves the clamp on the first reversed
 * step); the default gains; the outer loop every second tick; the output
 * current clamps (0A with FPWM 0, -1.0A with FPWM 1, the setpoint
 * generator's upper clamp) and their flags; the division by 1 - DB and
 * its floor; the 8.0A inductor clamp; the VOUT trim and its holds; the vL
 * range of each mode against the modulator.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>

#include "greatest.h"

#include "rpbb_loop.h"
#include "rpbb_mod.h"

/** @brief Inputs at a steady 5V, 1A buck point. */
static rpbb_loop_in_t point(void)
{
    rpbb_loop_in_t in = { 0 };
    in.vtarget = 5.0f;
    in.vout = 5.0f;
    in.vout_post = 5.0f;
    in.post_valid = false;
    in.il = 0.0f;
    in.iout_max = 6.35f;
    in.k_out = 1.0f;
    in.vl_lo = -5.0f;
    in.vl_hi = 5.0f;
    return in;
}

TEST_CASE(pi_clamps_and_anti_windup)
{
    rpbb_pi_t pi = { 0.5f, 0.1f, 0.0f };
    /* a long positive error: integrator stops at hi */
    for (int i = 0; i < 1000; ++i) {
        CHECK_FEQ(rpbb_pi_step(&pi, 10.0f, -1.0f, 2.0f), 2.0f);
        CHECK(pi.integ <= 2.0f);
    }
    CHECK_FEQ(pi.integ, 2.0f);
    /* the first reversed step leaves the clamp */
    const float u = rpbb_pi_step(&pi, -0.1f, -1.0f, 2.0f);
    CHECK(u < 2.0f);
    CHECK_NEAR(u, 2.0f - 0.01f - 0.05f, 1e-6);
    /* and the same at the lower clamp */
    for (int i = 0; i < 1000; ++i) {
        CHECK_FEQ(rpbb_pi_step(&pi, -10.0f, -1.0f, 2.0f), -1.0f);
    }
    CHECK_FEQ(pi.integ, -1.0f);
    CHECK(rpbb_pi_step(&pi, 0.1f, -1.0f, 2.0f) > -1.0f);
    /* a clamp above 0: the output sits at lo, the integrator stays at 0 */
    pi.integ = 0.0f;
    for (int i = 0; i < 100; ++i) {
        CHECK_FEQ(rpbb_pi_step(&pi, -1.0f, 0.2f, 3.0f), 0.2f);
    }
    CHECK_FEQ(pi.integ, 0.0f);
    /* a clamp below 0: the integrator may go to hi only down to 0 */
    pi.integ = 0.0f;
    for (int i = 0; i < 100; ++i) {
        CHECK_FEQ(rpbb_pi_step(&pi, 1.0f, -3.0f, -0.2f), -0.2f);
    }
    CHECK_FEQ(pi.integ, 0.0f);
}

TEST_CASE(default_gains)
{
    rpbb_loop_cfg_t c;
    rpbb_loop_default_cfg(&c);
    const double tick = 1496.0 / 150.0e6;
    const double pi2 = 6.2831853;
    CHECK_NEAR(c.kp_i, pi2 * 5000.0 * 4.7e-6, 1e-6);
    CHECK_NEAR(c.ki_i, c.kp_i * pi2 * 1000.0 * tick, 1e-8);
    CHECK_NEAR(c.kp_v, pi2 * 1500.0 * 376.0e-6, 1e-5);
    CHECK_NEAR(c.ki_v, c.kp_v * pi2 * 300.0 * tick * 2.0, 1e-7);
    CHECK_FEQ(c.i_rev, -1.0f);
    CHECK_FEQ(c.il_max, 8.0f);
    CHECK_FEQ(c.trim_max, 0.5f);
    CHECK_EQ(c.v_div, 2);
    /* v_div 0 is taken as 1 */
    c.v_div = 0;
    rpbb_loop_t l;
    rpbb_loop_init(&l, &c);
    CHECK_EQ(l.cfg.v_div, 1);
}

TEST_CASE(outer_loop_every_second_tick)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.vout = 4.9f;
    rpbb_loop_step(&l, &in);
    const float first = l.iout_ref;
    CHECK(first > 0.0f);
    in.vout = 4.0f; /* a tick the outer loop skips */
    rpbb_loop_step(&l, &in);
    CHECK_FEQ(l.iout_ref, first);
    rpbb_loop_step(&l, &in);
    CHECK(l.iout_ref > first);
}

TEST_CASE(current_clamps_pfm_fpwm_and_limit)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.vout = 7.0f; /* far above target */
    for (int i = 0; i < 200; ++i) {
        rpbb_loop_step(&l, &in);
        CHECK(l.iout_ref >= 0.0f);
        CHECK(l.il_ref >= 0.0f);
    }
    CHECK_FEQ(l.iout_ref, 0.0f);
    CHECK(l.at_min);
    CHECK(!l.at_max);
    in.fpwm = true;
    for (int i = 0; i < 200; ++i) {
        rpbb_loop_step(&l, &in);
        CHECK(l.iout_ref >= -1.0f);
    }
    CHECK_FEQ(l.iout_ref, -1.0f);
    CHECK(l.at_min);
    in.vout = 3.0f;
    in.iout_max = 2.5f;
    for (int i = 0; i < 400; ++i) {
        rpbb_loop_step(&l, &in);
        CHECK(l.iout_ref <= 2.5f);
    }
    CHECK_FEQ(l.iout_ref, 2.5f);
    CHECK(l.at_max);
    CHECK(!l.at_min);
    /* an upper clamp under the lower one gives the lower one */
    in.iout_max = -3.0f;
    in.fpwm = false;
    rpbb_loop_step(&l, &in);
    rpbb_loop_step(&l, &in);
    CHECK_FEQ(l.iout_ref, 0.0f);
}

TEST_CASE(inductor_demand_is_output_demand_over_1_minus_db)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.vout = 3.0f;
    in.iout_max = 2.0f;
    in.k_out = 0.4f; /* boost, M = 2.5 */
    for (int i = 0; i < 400; ++i) {
        rpbb_loop_step(&l, &in);
    }
    CHECK_FEQ(l.iout_ref, 2.0f);
    CHECK_NEAR(l.il_ref, 5.0, 1e-5);
    /* 1 - DB under the 0.05 floor divides by 0.05; 8.0A inductor clamp */
    in.k_out = 0.0f;
    rpbb_loop_step(&l, &in);
    rpbb_loop_step(&l, &in);
    CHECK_FEQ(l.il_ref, 8.0f);
    CHECK(l.at_max);
    in.k_out = 0.3f;
    in.iout_max = 2.4f; /* exactly 8.0A */
    rpbb_loop_step(&l, &in);
    rpbb_loop_step(&l, &in);
    CHECK_NEAR(l.il_ref, 8.0, 1e-5);
    in.iout_max = 2.3f;
    in.vout = 4.99f; /* demand just under the clamp */
    rpbb_loop_reset(&l);
    rpbb_loop_step(&l, &in);
    CHECK(l.il_ref < 8.0f);
    CHECK(!l.at_max);
}

TEST_CASE(inner_loop_follows_the_current_demand_inside_the_vl_range)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.vout = 4.0f;
    in.vl_lo = -0.3f;
    in.vl_hi = 0.4f;
    for (int i = 0; i < 100; ++i) {
        const float vl = rpbb_loop_step(&l, &in);
        CHECK(vl >= -0.3f && vl <= 0.4f);
    }
    /* IL above the demand: vL goes negative (FPWM 1: no pulse skip) */
    rpbb_loop_reset(&l);
    in.fpwm = true;
    in.vout = 5.0f;
    in.il = 6.0f;
    float vl = 0.0f;
    for (int i = 0; i < 50; ++i) {
        vl = rpbb_loop_step(&l, &in);
    }
    CHECK_FEQ(vl, -0.3f);
}

TEST_CASE(pfm_skips_at_the_0a_clamp_and_resumes_on_demand)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.vout = 5.2f; /* above target: demand 0A */
    in.il = 0.3f;
    float vl = 1.0f;
    for (int i = 0; i < 10; ++i) {
        vl = rpbb_loop_step(&l, &in);
    }
    CHECK(l.skip);
    CHECK_FEQ(vl, 0.0f);
    CHECK_FEQ(l.pi_i.integ, 0.0f);
    /* FPWM 1 at the same point: no skip, the demand may go below 0A */
    in.fpwm = true;
    rpbb_loop_step(&l, &in);
    rpbb_loop_step(&l, &in);
    CHECK(!l.skip);
    /* PFM again, VOUT under the target: demand above 0A, switching */
    in.fpwm = false;
    in.vout = 4.95f;
    rpbb_loop_step(&l, &in);
    rpbb_loop_step(&l, &in);
    CHECK(!l.skip);
    CHECK(l.iout_ref > 0.0f);
    rpbb_loop_reset(&l);
    CHECK(!l.skip);
}

TEST_CASE(current_skip_when_the_least_vl_is_above_0v)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.fpwm = true; /* no PFM skip */
    in.vout = 0.05f;
    in.iout_max = 3.0f;
    in.vl_lo = 0.35f; /* 3 counts of 22V */
    in.vl_hi = 20.0f;
    /* look-ahead: 0.35V / 4.7uH x 2 ticks = 1.485A */
    const double rise = 0.35 / 4.7e-6 * 2.0 * 1496.0 / 150.0e6;
    rpbb_loop_step(&l, &in);
    CHECK_FEQ(l.il_ref, 3.0f);
    in.il = (float)(3.0 - rise) - 0.01f;
    CHECK(rpbb_loop_step(&l, &in) >= 0.35f);
    CHECK(!l.skip && !l.skip_ilim);
    in.il = (float)(3.0 - rise) + 0.01f;
    CHECK_FEQ(rpbb_loop_step(&l, &in), 0.0f);
    CHECK(l.skip && l.skip_ilim);
    CHECK_FEQ(l.pi_i.integ, 0.0f);
    /* a least vL at or below 0V can pull IL down: no skip */
    in.vl_lo = 0.0f;
    in.il = 5.0f;
    rpbb_loop_step(&l, &in);
    CHECK(!l.skip);
}

TEST_CASE(reverse_clamp_in_inductor_terms_and_ramp_feedforward)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.fpwm = true;
    in.k_out = 0.5f; /* boost, M = 2 */
    in.vout = 7.0f;
    for (int i = 0; i < 400; ++i) {
        rpbb_loop_step(&l, &in);
    }
    /* -1.0A in the inductor is -0.5A at the output */
    CHECK_NEAR(l.iout_ref, -0.5, 1e-6);
    CHECK_NEAR(l.il_ref, -1.0, 1e-6);
    CHECK(l.at_min);
    /* a target ramping at 10mV/us adds 376uF x 10kV/s = 3.76A at zero
     * voltage error */
    rpbb_loop_reset(&l);
    in.k_out = 1.0f;
    in.vout = 5.0f;
    in.dvdt = 10000.0f;
    rpbb_loop_step(&l, &in);
    CHECK_NEAR(l.iout_ref, 3.76, 1e-4);
    CHECK_FEQ(l.pi_v.integ, 0.0f);
    /* inside the clamps: at 2.0A the feedforward is cut there */
    in.iout_max = 2.0f;
    rpbb_loop_step(&l, &in);
    rpbb_loop_step(&l, &in);
    CHECK_FEQ(l.iout_ref, 2.0f);
    CHECK(l.at_max);
}

TEST_CASE(trim_moves_the_pre_filter_target)
{
    rpbb_loop_t l;
    rpbb_loop_init(&l, NULL);
    rpbb_loop_in_t in = point();
    in.il = 1.0f;
    in.fpwm = true; /* demand 0A is then off both clamps */
    in.post_valid = true;
    in.vout_post = 4.95f; /* 50mV drop over the filter */
    /* VOUT_PRE follows its trimmed target, so the demand stays at 0A */
    for (int i = 0; i < 2000; ++i) {
        in.vout = 5.0f + l.trim;
        rpbb_loop_step(&l, &in);
    }
    /* 1000 outer steps x ki x 0.05V */
    CHECK_NEAR(l.trim, 1000 * l.cfg.ki_trim * 0.05f, 1e-4);
    CHECK(l.trim > 0.0f);
    /* clamp at 0.5V */
    in.vout_post = 2.0f;
    for (int i = 0; i < 2000; ++i) {
        in.vout = 5.0f + l.trim;
        rpbb_loop_step(&l, &in);
    }
    CHECK_FEQ(l.trim, 0.5f);
    in.vout_post = 9.0f;
    for (int i = 0; i < 2000; ++i) {
        in.vout = 5.0f + l.trim;
        rpbb_loop_step(&l, &in);
    }
    CHECK_FEQ(l.trim, -0.5f);
    /* held without a valid reading and while the demand is clamped */
    rpbb_loop_reset(&l);
    in.post_valid = false;
    in.vout = 5.0f;
    rpbb_loop_step(&l, &in);
    CHECK_FEQ(l.trim, 0.0f);
    in.post_valid = true;
    in.vout = 2.0f;
    in.iout_max = 0.5f;
    for (int i = 0; i < 100; ++i) {
        rpbb_loop_step(&l, &in);
    }
    CHECK(l.at_max);
    const float held = l.trim;
    for (int i = 0; i < 100; ++i) {
        rpbb_loop_step(&l, &in);
    }
    CHECK_FEQ(l.trim, held);
    /* held while the inductor clamp (8.0A) holds the demand: 3A out at
     * 1 - DB = 0.3 asks 10A */
    rpbb_loop_reset(&l);
    in.iout_max = 6.35f;
    in.k_out = 0.3f;
    in.vout_post = 4.95f;
    l.pi_v.integ = 3.0f; /* a steady 3A output demand */
    for (int i = 0; i < 4000; ++i) {
        in.vout = 5.0f + l.trim; /* no voltage error */
        rpbb_loop_step(&l, &in);
        CHECK_FEQ(l.iout_ref, 3.0f);
        CHECK_FEQ(l.il_ref, 8.0f);
        CHECK(l.at_max);
    }
    CHECK_FEQ(l.trim, 0.0f);
    /* reset clears it */
    rpbb_loop_reset(&l);
    CHECK_FEQ(l.trim, 0.0f);
    CHECK_FEQ(l.il_ref, 0.0f);
    CHECK(!l.at_max && !l.at_min);
}

TEST_CASE(vl_range_matches_the_modulator)
{
    /* The range ends are what the modulator applies at its clamps. */
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    static const float pts[][2] = { { 12.0f, 5.0f }, { 5.0f, 15.0f },
                                    { 12.0f, 12.0f }, { 22.0f, 0.8f } };
    for (int k = 0; k < 3; ++k) {
        m.mode = (rpbb_mode_t)k;
        for (size_t i = 0; i < sizeof pts / sizeof pts[0]; ++i) {
            float lo, hi;
            rpbb_loop_vl_range(&m, pts[i][0], pts[i][1], &lo, &hi);
            CHECK(lo < hi);
            const float dmin = 3.0f / 187.0f;
            const float r = rpbb_mod_refresh_duty(&m.cfg);
            rpbb_duty_t a, b;
            if (k == RPBB_MODE_BOOST) {
                a = (rpbb_duty_t){ 1.0f - r, 1.0f - (1.0f - dmin) };
                b = (rpbb_duty_t){ 1.0f - r, 1.0f - dmin };
            } else {
                const float dB = k == RPBB_MODE_BUCK ? r : m.cfg.bb_boost_duty;
                a = (rpbb_duty_t){ dmin, dB };
                b = (rpbb_duty_t){ 1.0f - dmin, dB };
            }
            CHECK_NEAR(lo, rpbb_mod_applied_vl(a, pts[i][0], pts[i][1]), 1e-5);
            CHECK_NEAR(hi, rpbb_mod_applied_vl(b, pts[i][0], pts[i][1]), 1e-5);
        }
    }
    /* buck at 22V in, 0V out: the least vL is above 0V (3 counts of 22V) */
    m.mode = RPBB_MODE_BUCK;
    float lo, hi;
    rpbb_loop_vl_range(&m, 22.0f, 0.0f, &lo, &hi);
    CHECK_NEAR(lo, 22.0 * 3.0 / 187.0, 1e-5);
}

int main(void)
{
    RUN(pi_clamps_and_anti_windup);
    RUN(default_gains);
    RUN(outer_loop_every_second_tick);
    RUN(current_clamps_pfm_fpwm_and_limit);
    RUN(inductor_demand_is_output_demand_over_1_minus_db);
    RUN(inner_loop_follows_the_current_demand_inside_the_vl_range);
    RUN(pfm_skips_at_the_0a_clamp_and_resumes_on_demand);
    RUN(current_skip_when_the_least_vl_is_above_0v);
    RUN(reverse_clamp_in_inductor_terms_and_ramp_feedforward);
    RUN(trim_moves_the_pre_filter_target);
    RUN(vl_range_matches_the_modulator);
    return test_summary("rpbb_loop");
}
