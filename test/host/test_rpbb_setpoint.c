/**
 * @file test_rpbb_setpoint.c
 * @brief The rpbb setpoint generator (firmware/rpbb/core/rpbb_setpoint.c).
 *
 * Under test: tick rounding of the OCP_DELAY and soft-start times; the
 * soft start reaching its target at 3.9ms within 10us, from 0V and from a
 * pre-biased output, with a set value changed mid-ramp; the slew at all
 * four SR values up and down; CDC; the 15.0V and 6.35A ratings; the
 * boost derating; the OCP delay at 128us and 12.288ms, its reset, its
 * saturating counter, leaving the limit; an inactive generator.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdint.h>
#include <stdio.h>

#include "greatest.h"

#include "rpbb_setpoint.h"

/** @brief One tick in us. */
#define TICK_US (1496.0 / 150.0)

/** @brief A started generator at 0V with the reset values and set @p v. */
static void started(rpbb_sp_t *sp, float v)
{
    rpbb_sp_init(sp);
    sp->cfg.vset = v;
    rpbb_sp_start(sp, 0.0f);
}

TEST_CASE(tick_rounding)
{
    /* OCP_DELAY codes, rounded up: never shorter than the register value */
    CHECK_EQ(rpbb_ticks_ceil(128u), 13u);    /* 129.7us */
    CHECK_EQ(rpbb_ticks_ceil(3072u), 309u);  /* 3081.7us */
    CHECK_EQ(rpbb_ticks_ceil(6144u), 617u);  /* 6153.4us */
    CHECK_EQ(rpbb_ticks_ceil(12288u), 1233u); /* 12297.3us */
    CHECK_EQ(rpbb_ticks_ceil(0u), 0u);
    /* soft start, nearest tick: 391 ticks = 3899.6us */
    CHECK_EQ(rpbb_ticks_round(3900u), 391u);
    CHECK_NEAR(391 * TICK_US, 3900.0, 10.0);
    /* a full uint32 range of us does not overflow */
    CHECK_EQ(rpbb_ticks_ceil(UINT32_MAX), 430645117u);
}

TEST_CASE(soft_start_reaches_the_target_at_3_9ms)
{
    rpbb_sp_t sp;
    started(&sp, 5.0f);
    int n = 0;
    rpbb_sp_out_t o;
    float prev = 0.0f;
    do {
        o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
        n++;
        CHECK(o.vtarget >= prev); /* monotonic */
        prev = o.vtarget;
    } while (o.soft_start && n < 100000);
    CHECK_FEQ(o.vtarget, 5.0f);
    CHECK_NEAR(n * TICK_US, 3900.0, 10.0);
    /* one tick before the end the target is still below */
    rpbb_sp_t sp2;
    started(&sp2, 5.0f);
    for (int i = 0; i < n - 1; ++i) {
        o = rpbb_sp_step(&sp2, 0.0f, 12.0f, false);
    }
    CHECK(o.vtarget < 5.0f);
    CHECK(o.soft_start);
    /* linear: half way at half time */
    rpbb_sp_t sp3;
    started(&sp3, 10.0f);
    for (int i = 0; i < 195; ++i) {
        o = rpbb_sp_step(&sp3, 0.0f, 12.0f, false);
    }
    CHECK_NEAR(o.vtarget, 10.0 * 195.0 / 391.0, 1e-4);
}

TEST_CASE(soft_start_from_a_pre_biased_output_and_a_mid_ramp_change)
{
    rpbb_sp_t sp;
    rpbb_sp_init(&sp);
    sp.cfg.vset = 12.0f;
    rpbb_sp_start(&sp, 4.0f);
    rpbb_sp_out_t o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
    /* the ramp begins at the output, not at 0V */
    CHECK_NEAR(o.vtarget, 4.0 + 8.0 / 391.0, 1e-4);
    for (int i = 0; i < 100; ++i) {
        o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
    }
    sp.cfg.vset = 6.0f;
    int n = 101;
    while (o.soft_start && n < 100000) {
        o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
        n++;
    }
    /* the end time stays: 391 ticks after the start */
    CHECK_EQ(n, 391);
    CHECK_FEQ(o.vtarget, 6.0f);
    /* negative and above-rating measurements clamp */
    rpbb_sp_start(&sp, -1.0f);
    CHECK_FEQ(sp.ramp, 0.0f);
    rpbb_sp_start(&sp, 20.0f);
    CHECK_FEQ(sp.ramp, 15.0f);
}

TEST_CASE(slew_at_all_four_sr_values)
{
    static const float sr[] = { 1250.0f, 2500.0f, 5000.0f, 10000.0f };
    for (int k = 0; k < 4; ++k) {
        rpbb_sp_t sp;
        started(&sp, 5.0f);
        sp.cfg.sr_v_per_s = sr[k];
        rpbb_sp_out_t o;
        for (int i = 0; i < 391; ++i) {
            o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
        }
        CHECK(!o.soft_start);
        sp.cfg.vset = 10.0f;
        const float step = sr[k] * (float)(TICK_US * 1e-6);
        o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
        CHECK_NEAR(o.vtarget - 5.0f, step, 1e-5);
        CHECK_NEAR(o.dvdt, sr[k], sr[k] * 1e-3);
        /* 5V at sr: ceil(5 / step) ticks */
        int n = 1;
        while (o.vtarget < 10.0f && n < 100000) {
            o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
            n++;
        }
        CHECK_EQ(n, (int)ceil(5.0 / step - 1e-6));
        CHECK_FEQ(o.vtarget, 10.0f);
        /* and down */
        sp.cfg.vset = 5.0f;
        o = rpbb_sp_step(&sp, 0.0f, 12.0f, false);
        CHECK_NEAR(10.0f - o.vtarget, step, 1e-5);
        printf("      SR %.2fmV/us: %.2fmV a tick, 5V in %d ticks\n",
               sr[k] / 1000.0, step * 1000.0, n);
    }
}

TEST_CASE(cdc_and_the_ratings)
{
    rpbb_sp_t sp;
    started(&sp, 5.0f);
    sp.cfg.cdc_v_per_a = 7 * 0.02f; /* CDC 111b */
    for (int i = 0; i < 391; ++i) {
        (void)rpbb_sp_step(&sp, 0.0f, 12.0f, false);
    }
    rpbb_sp_out_t o = rpbb_sp_step(&sp, 5.0f, 12.0f, false);
    CHECK_NEAR(o.vtarget, 5.7, 1e-5);  /* 700mV at 5A */
    o = rpbb_sp_step(&sp, 1.0f, 12.0f, false);
    CHECK_NEAR(o.vtarget, 5.14, 1e-5); /* 140mV at 1A */
    o = rpbb_sp_step(&sp, -2.0f, 12.0f, false);
    CHECK_FEQ(o.vtarget, 5.0f);        /* reverse current adds nothing */
    /* 15.0V rating with CDC and with a set value above it */
    sp.cfg.vset = 20.0f;
    sp.cfg.sr_v_per_s = 1.0e9f;
    o = rpbb_sp_step(&sp, 5.0f, 22.0f, false);
    CHECK_FEQ(o.vtarget, 15.0f);
    CHECK_FEQ(sp.ramp, 15.0f);
    sp.cfg.vset = -3.0f;
    o = rpbb_sp_step(&sp, 0.0f, 22.0f, false);
    CHECK_FEQ(o.vtarget, 0.0f);
    /* limit disabled or above the rating: 6.35A */
    sp.cfg.vset = 5.0f;
    sp.cfg.ilim_en = false;
    o = rpbb_sp_step(&sp, 0.0f, 22.0f, false);
    CHECK_FEQ(o.iout_max, 6.35f);
}

TEST_CASE(boost_derating)
{
    CHECK_FEQ(rpbb_sp_derate(12.0f, 5.0f), 6.35f);
    CHECK_FEQ(rpbb_sp_derate(12.0f, 12.0f), 6.35f);
    CHECK_NEAR(rpbb_sp_derate(8.0f, 15.0f), 3.0, 1e-6);
    CHECK_NEAR(rpbb_sp_derate(5.0f, 15.0f), 1.875, 1e-6);
    CHECK_NEAR(rpbb_sp_derate(7.99f, 15.0f), 2.99625, 1e-5);
    CHECK_FEQ(rpbb_sp_derate(0.0f, 5.0f), 0.0f);
    CHECK_FEQ(rpbb_sp_derate(-1.0f, 5.0f), 0.0f);
    CHECK_FEQ(rpbb_sp_derate(12.0f, 0.0f), 6.35f);
    /* the step applies it below the register limit */
    rpbb_sp_t sp;
    started(&sp, 15.0f);
    rpbb_sp_out_t o;
    for (int i = 0; i < 391; ++i) {
        o = rpbb_sp_step(&sp, 0.0f, 5.0f, false);
    }
    CHECK_NEAR(o.iout_max, 1.875, 1e-5);
}

/** @brief Ticks of IOUT above the limit until the clamp drops to it. */
static int ticks_to_limit(uint32_t delay_us)
{
    rpbb_sp_t sp;
    started(&sp, 5.0f);
    sp.cfg.ilim_a = 3.0f;
    sp.cfg.ocp_delay_ticks = rpbb_ticks_ceil(delay_us);
    rpbb_sp_out_t o;
    for (int i = 0; i < 391; ++i) {
        o = rpbb_sp_step(&sp, 2.0f, 12.0f, false);
    }
    CHECK_FEQ(o.iout_max, 6.35f);
    for (int n = 1; n < 100000; ++n) {
        o = rpbb_sp_step(&sp, 3.01f, 12.0f, true);
        if (o.iout_max < 6.0f) {
            CHECK_FEQ(o.iout_max, 3.0f);
            CHECK(o.limiting);
            return n;
        }
    }
    return -1;
}

TEST_CASE(ocp_delay_at_128us_and_12_288ms)
{
    CHECK_EQ(ticks_to_limit(128u), 13);
    CHECK_NEAR(13 * TICK_US, 128.0, 10.0);
    CHECK_EQ(ticks_to_limit(12288u), 1233);
    CHECK_NEAR(1233 * TICK_US, 12288.0, 10.0);
    CHECK_EQ(ticks_to_limit(3072u), 309);
    CHECK_EQ(ticks_to_limit(6144u), 617);
}

TEST_CASE(ocp_delay_restarts_below_the_limit_and_leaves_with_the_loop)
{
    rpbb_sp_t sp;
    started(&sp, 5.0f);
    sp.cfg.ilim_a = 3.0f;
    for (int i = 0; i < 391; ++i) {
        (void)rpbb_sp_step(&sp, 1.0f, 12.0f, false);
    }
    /* 12 ticks over, 1 at the limit (not over), 12 over: no limit */
    for (int i = 0; i < 12; ++i) {
        (void)rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    }
    rpbb_sp_out_t o = rpbb_sp_step(&sp, 3.0f, 12.0f, false);
    CHECK(!o.limiting);
    for (int i = 0; i < 12; ++i) {
        o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    }
    CHECK_FEQ(o.iout_max, 6.35f);
    o = rpbb_sp_step(&sp, 4.0f, 12.0f, true);
    CHECK_FEQ(o.iout_max, 3.0f);
    /* limiting holds while the loop sits at the clamp, also below it */
    for (int i = 0; i < 50; ++i) {
        o = rpbb_sp_step(&sp, 2.9f, 12.0f, true);
        CHECK_FEQ(o.iout_max, 3.0f);
    }
    /* and ends on the first tick the loop is off its clamp */
    o = rpbb_sp_step(&sp, 2.9f, 12.0f, false);
    CHECK_FEQ(o.iout_max, 6.35f);
    CHECK(!o.limiting);
    CHECK_EQ(sp.over_ticks, 0u);
}

TEST_CASE(a_new_limit_holds_until_the_outer_loop_has_run_on_it)
{
    /* The loop's flag on the two ticks after the limit starts may come
     * from an outer step under the 6.35A clamp: it does not release. */
    rpbb_sp_t sp;
    started(&sp, 5.0f);
    sp.cfg.ilim_a = 3.0f;
    for (int i = 0; i < 391; ++i) {
        (void)rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    }
    rpbb_sp_out_t o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    while (!o.limiting) {
        o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    }
    CHECK_FEQ(o.iout_max, 3.0f);
    o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    CHECK(o.limiting);
    o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    CHECK(o.limiting);
    /* from the third tick the flag is the loop's own answer */
    o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    CHECK(!o.limiting);
    CHECK_FEQ(o.iout_max, 6.35f);
}

TEST_CASE(ocp_counter_saturates_and_does_not_wrap)
{
    rpbb_sp_t sp;
    started(&sp, 5.0f);
    sp.cfg.ilim_a = 3.0f;
    sp.cfg.ocp_delay_ticks = UINT32_MAX;
    sp.over_ticks = UINT32_MAX - 2u;
    rpbb_sp_out_t o;
    for (int i = 0; i < 5; ++i) {
        o = rpbb_sp_step(&sp, 4.0f, 12.0f, true);
    }
    CHECK_EQ(sp.over_ticks, UINT32_MAX);
    CHECK_FEQ(o.iout_max, 3.0f);
    /* delay 0: the limit applies on the first tick over it */
    started(&sp, 5.0f);
    sp.cfg.ilim_a = 3.0f;
    sp.cfg.ocp_delay_ticks = 0;
    o = rpbb_sp_step(&sp, 4.0f, 12.0f, false);
    CHECK_FEQ(o.iout_max, 3.0f);
}

TEST_CASE(inactive_and_stopped)
{
    rpbb_sp_t sp;
    rpbb_sp_init(&sp);
    rpbb_sp_out_t o = rpbb_sp_step(&sp, 4.0f, 12.0f, true);
    CHECK_FEQ(o.vtarget, 0.0f);
    CHECK_FEQ(o.iout_max, 0.0f);
    CHECK(!o.soft_start);
    started(&sp, 5.0f);
    sp.limiting = true;
    sp.over_ticks = 7;
    rpbb_sp_stop(&sp);
    CHECK(!sp.active);
    CHECK(!sp.limiting);
    CHECK_EQ(sp.over_ticks, 0u);
    o = rpbb_sp_step(&sp, 4.0f, 12.0f, true);
    CHECK_FEQ(o.vtarget, 0.0f);
    /* reset values: 5.0V, 2.5mV/us, CDC 0, 5.0A enabled, 128us */
    rpbb_sp_cfg_t c;
    rpbb_sp_default_cfg(&c);
    CHECK_FEQ(c.vset, 5.0f);
    CHECK_FEQ(c.sr_v_per_s, 2500.0f);
    CHECK_FEQ(c.cdc_v_per_a, 0.0f);
    CHECK_FEQ(c.ilim_a, 5.0f);
    CHECK(c.ilim_en);
    CHECK_EQ(c.ocp_delay_ticks, 13u);
}

int main(void)
{
    RUN(tick_rounding);
    RUN(soft_start_reaches_the_target_at_3_9ms);
    RUN(soft_start_from_a_pre_biased_output_and_a_mid_ramp_change);
    RUN(slew_at_all_four_sr_values);
    RUN(cdc_and_the_ratings);
    RUN(boost_derating);
    RUN(ocp_delay_at_128us_and_12_288ms);
    RUN(ocp_delay_restarts_below_the_limit_and_leaves_with_the_loop);
    RUN(a_new_limit_holds_until_the_outer_loop_has_run_on_it);
    RUN(ocp_counter_saturates_and_does_not_wrap);
    RUN(inactive_and_stopped);
    return test_summary("rpbb_setpoint");
}
