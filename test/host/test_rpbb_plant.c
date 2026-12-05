/**
 * @file test_rpbb_plant.c
 * @brief The rpbb control core closed around the plant simulator
 *        (test/host/rpbb_plant.c): one converter with its output LC filter.
 *
 * Under test, with the pass figures in each case: start-up to 0.8V, 5V
 * and 15V in buck and boost, loaded and open; a VIN sweep 5 to 22V and
 * back at 12V through every mode; load steps 0.3 to 3A and back at 5V,
 * 1 to 3A and back at 15V from 8V; a short circuit with the OCP delay;
 * slew ramps at all four SR values; a falling target with FPWM 0 (no
 * reverse current) and FPWM 1; CDC; the boost derating; no sustained
 * oscillation at the filter resonance (21.7kHz).  Each case prints its figures.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>

#include "greatest.h"

#include "rpbb_plant.h"

/** @brief Figures of a run. */
typedef struct {
    double vmax, vmin;   /**< VOUT extremes, V */
    double ilmax, ilmin; /**< IL extremes, A */
    double settle;       /**< last time VOUT was outside the band, s */
} figs_t;

/**
 * @brief Run @p r for @p s seconds and record VOUT, IL and settling.
 * @param r    rig
 * @param s    time, s
 * @param want settled VOUT, V
 * @param band settling band, V
 * @return the figures; settle counts from the run's start
 */
static figs_t run(rpbb_rig_t *r, double s, double want, double band)
{
    figs_t f = { -1e9, 1e9, -1e9, 1e9, 0.0 };
    const double t0 = r->p.t;
    while (r->p.t < t0 + s) {
        rpbb_rig_tick(r);
        f.vmax = fmax(f.vmax, r->p.vout);
        f.vmin = fmin(f.vmin, r->p.vout);
        f.ilmax = fmax(f.ilmax, r->p.il);
        f.ilmin = fmin(f.ilmin, r->p.il);
        if (fabs(r->p.vout - want) > band) {
            f.settle = r->p.t - t0;
        }
    }
    return f;
}

/**
 * @brief Start-up from 0V and the figures of the first 12ms.
 * @param name  label
 * @param vin   input, V
 * @param rload load, ohm (0 = open)
 * @param vset  set value, V
 * @param r     rig, left running
 * @return figures; settling to 1%
 */
static figs_t startup(const char *name, float vin, float rload, float vset,
                      rpbb_rig_t *r)
{
    rpbb_rig_init(r, vin, rload);
    rpbb_rig_start(r, vset);
    const figs_t f = run(r, 12e-3, vset, 0.01 * vset);
    printf("      %s: peak %.3fV (%+.2f%%), within 1%% from %.2fms, end %.4fV\n",
           name, f.vmax, (f.vmax - vset) / vset * 100.0, f.settle * 1e3,
           r->p.vout);
    return f;
}

TEST_CASE(start_up_in_every_mode)
{
    rpbb_rig_t r;
    figs_t f = startup("12V to 5V, 1A", 12.0f, 5.0f, 5.0f, &r);
    CHECK(f.vmax < 5.0 * 1.03);
    CHECK(f.settle < 5.0e-3);
    CHECK_NEAR(r.p.vout, 5.0, 0.010);
    /* open, FPWM 0: the legs skip once the demand reaches 0A, and with no
     * load nothing discharges the soft start's overshoot */
    f = startup("12V to 5V, open", 12.0f, 0.0f, 5.0f, &r);
    CHECK(f.vmax < 5.0 * 1.03);
    CHECK(r.p.vout >= 5.0 && r.p.vout <= f.vmax);
    f = startup("12V to 15V, 1A", 12.0f, 15.0f, 15.0f, &r);
    CHECK(f.vmax < 15.0 * 1.03);
    CHECK(f.settle < 5.0e-3);
    CHECK_EQ(r.c.mod.mode, RPBB_MODE_BOOST);
    f = startup("5V to 15V, 1A", 5.0f, 15.0f, 15.0f, &r);
    CHECK(f.vmax < 15.0 * 1.03);
    CHECK(f.settle < 5.5e-3);
    f = startup("8V to 15V, 3A", 8.0f, 5.0f, 15.0f, &r);
    CHECK(f.vmax < 15.0 * 1.02);
    CHECK(f.settle < 8.0e-3);
    CHECK_NEAR(r.p.vout, 15.0, 0.05);
    f = startup("22V to 0.8V, 1A", 22.0f, 0.8f, 0.8f, &r);
    CHECK(f.vmax < 0.8 * 1.03);
    CHECK_NEAR(r.p.vout, 0.8, 0.010);
    /* the inductor current stays far under the 16A trip cap in all of them */
    CHECK(f.ilmax < 16.0);
}

TEST_CASE(vin_sweep_through_every_mode_at_12v)
{
    rpbb_rig_t r;
    rpbb_rig_init(&r, 5.0f, 6.0f);
    rpbb_rig_start(&r, 12.0f);
    rpbb_rig_run(&r, 10e-3);
    unsigned seen[3] = { 0, 0, 0 };
    double emax = 0.0;
    const double t0 = r.p.t;
    while (r.p.t < t0 + 100e-3) {
        const double u = (r.p.t - t0) / 50e-3;
        r.p.vin = (float)(u < 1.0 ? 5.0 + 17.0 * u : 22.0 - 17.0 * (u - 1.0));
        rpbb_rig_tick(&r);
        seen[r.c.mod.mode]++;
        emax = fmax(emax, fabs(r.p.vout - 12.0));
    }
    printf("      5V-22V-5V in 100ms at 12V, 2A: largest error %.1fmV; "
           "ticks buck %u, buck-boost %u, boost %u\n",
           emax * 1e3, seen[0], seen[1], seen[2]);
    CHECK(emax < 0.12);
    CHECK(seen[0] > 1000u && seen[1] > 500u && seen[2] > 1000u);
}

/**
 * @brief A load step on a settled converter.
 * @param vin  input, V
 * @param vset output, V
 * @param r1   load before, ohm
 * @param r2   load after, ohm
 * @return figures; settling to 1%
 */
static figs_t load_step(float vin, float vset, float r1, float r2)
{
    rpbb_rig_t r;
    rpbb_rig_init(&r, vin, r1);
    rpbb_rig_start(&r, vset);
    rpbb_rig_run(&r, 15e-3);
    r.p.r_load = r2;
    const figs_t f = run(&r, 5e-3, vset, 0.01 * vset);
    printf("      %gV from %gV, %.2fA to %.2fA: %.3fV to %.3fV, within 1%% "
           "after %.2fms\n",
           vset, vin, vset / r1, vset / r2, f.vmin, f.vmax, f.settle * 1e3);
    return f;
}

TEST_CASE(load_steps)
{
    figs_t f = load_step(12.0f, 5.0f, 16.67f, 1.667f);
    CHECK(f.vmin > 4.40);
    CHECK(f.settle < 1.6e-3);
    f = load_step(12.0f, 5.0f, 1.667f, 16.67f);
    CHECK(f.vmax < 5.70);
    CHECK(f.settle < 1.6e-3);
    f = load_step(8.0f, 15.0f, 15.0f, 5.0f);
    CHECK(f.vmin > 14.30);
    CHECK(f.settle < 2.5e-3);
    f = load_step(8.0f, 15.0f, 5.0f, 15.0f);
    CHECK(f.vmax < 15.50);
    CHECK(f.settle < 2.0e-3);
}

TEST_CASE(short_circuit_holds_the_limit_after_the_ocp_delay)
{
    rpbb_rig_t r;
    rpbb_rig_init(&r, 12.0f, 5.0f);
    r.c.sp.cfg.ilim_a = 3.0f;
    rpbb_rig_start(&r, 5.0f);
    rpbb_rig_run(&r, 10e-3);
    r.p.r_load = 0.010f;
    /* 12 ticks: the OCP delay (13 ticks) has not run out */
    for (int i = 0; i < 12; ++i) {
        rpbb_rig_tick(&r);
    }
    CHECK(!r.c.spo.limiting);
    const figs_t f = run(&r, 3e-3, 0.0, 1e9);
    printf("      10mohm at 5V: IL peak %.1fA, end IL %.2fA, VOUT %.0fmV, "
           "limit %d\n",
           f.ilmax, r.p.il, r.p.vout * 1e3, r.c.spo.limiting);
    /* below the 16A trip cap and the inductor's 25A saturation */
    CHECK(f.ilmax < 25.0);
    CHECK(r.c.spo.limiting);
    CHECK_FEQ(r.c.spo.iout_max, 3.0f);
    CHECK(r.p.il < 3.5);
    /* the condition the fault core takes as a short circuit */
    CHECK(r.c.loop.at_max);
    CHECK(r.p.vpre < 0.8);
    CHECK(r.p.vout < 0.8);
}

TEST_CASE(short_circuit_holds_the_inductor_current_at_the_limit)
{
    /* 5V into 5ohm, IOUT_LIMIT 1A, then 10mohm: at VOUT near 0V the
     * minimum pulse (3 counts) applies more than 0V across the inductor,
     * so the legs skip whenever IL plus its rise over 2 ticks is above
     * the demand; from 0A one burst always runs. */
    static const float vins[] = { 12.0f, 22.0f };
    for (int k = 0; k < 2; ++k) {
        rpbb_rig_t r;
        rpbb_rig_init(&r, vins[k], 5.0f);
        r.c.sp.cfg.ilim_a = 1.0f;
        rpbb_rig_start(&r, 5.0f);
        rpbb_rig_run(&r, 10e-3);
        r.p.r_load = 0.010f;
        rpbb_rig_run(&r, 10e-3);
        const figs_t f = run(&r, 10e-3, 0.0, 1e9);
        printf("      10mohm from %gV, limit 1A: IL %.2fA to %.2fA over the "
               "last 10ms\n",
               vins[k], f.ilmin, f.ilmax);
        /* at most the demand plus one burst: the minimum pulse's rise
         * over 2 ticks, 3 counts of VIN across 4.7uH for 19.95us */
        const double burst = vins[k] * 3.0 / 187.0 / 4.7e-6 * 2.0 * 1496.0 /
                             150.0e6;
        CHECK(r.c.spo.limiting);
        CHECK(f.ilmax < 1.0 + burst);
        CHECK(f.ilmin > -0.05);
    }
}

TEST_CASE(short_circuit_in_boost_leaves_boost_and_holds_the_current)
{
    /* 8V to 15V into 15ohm, then 10mohm: with the buck leg held on in
     * boost, no duty of the boost leg can stop IL once VOUT_PRE falls
     * below VIN.  Mode selection follows the collapsing VOUT_PRE. */
    rpbb_rig_t r;
    rpbb_rig_init(&r, 8.0f, 15.0f);
    rpbb_rig_start(&r, 15.0f);
    rpbb_rig_run(&r, 15e-3);
    CHECK_EQ(r.c.mod.mode, RPBB_MODE_BOOST);
    r.p.r_load = 0.010f;
    const figs_t f = run(&r, 3e-3, 0.0, 1e9);
    printf("      10mohm at 15V from 8V: IL peak %.1fA, end IL %.2fA, mode %d, "
           "trip %d\n",
           f.ilmax, r.p.il, (int)r.c.mod.mode, r.p.tripped);
    /* the hardware trip (16A) catches the first microseconds, before
     * the firmware sees VOUT_PRE collapse; IL stays under the inductor's
     * 25A saturation, and the firmware then holds it in buck */
    CHECK(f.ilmax < 25.0);
    CHECK_EQ(r.c.mod.mode, RPBB_MODE_BUCK);
    CHECK(r.p.il < 6.35 * 1.1);
    CHECK(r.c.loop.at_max);
    CHECK(r.p.vpre < 0.8);
}

TEST_CASE(a_lowered_limit_holds_at_every_tick_alignment)
{
    /* 12V to 5V into 1.25ohm (4A), then IOUT_LIMIT 3A: the limit holds
     * whichever tick of the outer loop the OCP delay ends on. */
    for (int skew = 0; skew < 2; ++skew) {
        rpbb_rig_t r;
        rpbb_rig_init(&r, 12.0f, 1.25f);
        rpbb_rig_start(&r, 5.0f);
        rpbb_rig_run(&r, 15e-3);
        for (int i = 0; i < skew; ++i) {
            rpbb_rig_tick(&r);
        }
        r.c.sp.cfg.ilim_a = 3.0f;
        rpbb_rig_run(&r, 5e-3);
        double sum = 0.0;
        int n = 0;
        const double t0 = r.p.t;
        while (r.p.t < t0 + 10e-3) {
            rpbb_rig_tick(&r);
            sum += r.p.vout / 1.25;
            n++;
        }
        printf("      skew %d: mean IOUT %.3fA (limit 3.0A)\n", skew,
               sum / n);
        CHECK_NEAR(sum / n, 3.0, 0.1);
    }
}

TEST_CASE(slew_ramps_at_all_four_rates)
{
    static const float sr[] = { 1250.0f, 2500.0f, 5000.0f, 10000.0f };
    for (int k = 0; k < 4; ++k) {
        rpbb_rig_t r;
        rpbb_rig_init(&r, 12.0f, 10.0f);
        r.c.sp.cfg.sr_v_per_s = sr[k];
        rpbb_rig_start(&r, 5.0f);
        rpbb_rig_run(&r, 15e-3);
        r.c.sp.cfg.vset = 10.0f;
        const double t0 = r.p.t;
        double t_mid = -1.0;
        double lag = 0.0;
        while (r.p.t < t0 + 5.0 / sr[k] + 5e-3) {
            rpbb_rig_tick(&r);
            if (t_mid < 0.0 && r.p.vout >= 7.5) {
                t_mid = r.p.t - t0;
            }
            lag = fmax(lag, r.c.spo.vtarget - r.p.vout);
        }
        const double t_want = 2.5 / sr[k];
        printf("      SR %.2fmV/us: 7.5V after %.3fms (target %.3fms), "
               "largest lag %.0fmV, end %.4fV\n",
               sr[k] / 1000.0, t_mid * 1e3, t_want * 1e3, lag * 1e3, r.p.vout);
        CHECK(t_mid > 0.0);
        CHECK(fabs(t_mid - t_want) < 0.15e-3);
        CHECK_NEAR(r.p.vout, 10.0, 0.02);
    }
}

TEST_CASE(falling_target_pfm_no_reverse_current_fpwm_pulls_down)
{
    for (int fp = 0; fp < 2; ++fp) {
        rpbb_rig_t r;
        rpbb_rig_init(&r, 12.0f, 100.0f); /* 0.1A at 10V */
        r.c.fpwm = fp != 0;
        r.c.sp.cfg.sr_v_per_s = 10000.0f;
        rpbb_rig_start(&r, 10.0f);
        rpbb_rig_run(&r, 10e-3);
        r.c.sp.cfg.vset = 5.0f;
        double min_ref = 1e9;
        double min_il = 1e9;
        const double t0 = r.p.t;
        double t5 = -1.0;
        while (r.p.t < t0 + 20e-3) {
            rpbb_rig_tick(&r);
            min_ref = fmin(min_ref, r.c.loop.iout_ref);
            min_il = fmin(min_il, r.p.il);
            if (t5 < 0.0 && r.p.vout < 5.05) {
                t5 = r.p.t - t0;
            }
        }
        printf("      FPWM %d, 10V to 5V at 0.1A: least demand %.2fA, least "
               "IL %.2fA, 5.05V after %.2fms\n",
               fp, min_ref, min_il, t5 * 1e3);
        if (fp == 0) {
            CHECK(min_ref >= 0.0);
            /* only the load (100ohm) discharges about 376uF */
            CHECK(t5 > 15e-3 || t5 < 0.0);
        } else {
            CHECK(min_ref >= -1.0);
            CHECK(min_ref < -0.5);
            /* -1.0A x (1 - DB) into 376uF: 5V in about 1.7ms */
            CHECK(t5 > 0.0 && t5 < 2.0e-3);
        }
    }
}

TEST_CASE(unloaded_boost_in_pfm_stays_at_its_target)
{
    /* 8V to 15V, no load, FPWM 0: at the 0A clamp the legs stop
     * (pulse skipping) instead of feeding a small positive current */
    rpbb_rig_t r;
    rpbb_rig_init(&r, 8.0f, 0.0f);
    rpbb_rig_start(&r, 15.0f);
    const figs_t f = run(&r, 100e-3, 15.0, 1e9);
    printf("      8V to 15V open, PFM, 100ms: VOUT %.3fV to %.3fV, end %.3fV\n",
           f.vmin, f.vmax, r.p.vout);
    CHECK(f.vmax < 15.0 * 1.03);
    CHECK(r.p.vout >= 15.0 && r.p.vout <= f.vmax);
    CHECK(r.c.mod.skipping);
    /* the same in buck: 12V to 5V open */
    rpbb_rig_init(&r, 12.0f, 0.0f);
    rpbb_rig_start(&r, 5.0f);
    const figs_t g = run(&r, 100e-3, 5.0, 1e9);
    printf("      12V to 5V open, PFM, 100ms: VOUT max %.3fV, end %.3fV\n",
           g.vmax, r.p.vout);
    CHECK(g.vmax < 5.0 * 1.03);
    CHECK(r.p.vout >= 5.0 && r.p.vout <= g.vmax);
    /* a load then pulls VOUT under the target: switching resumes */
    r.p.r_load = 5.0f;
    rpbb_rig_run(&r, 20e-3);
    CHECK(!r.c.mod.skipping);
    CHECK_NEAR(r.p.vout, 5.0, 0.02);
}

/**
 * @brief Settle a rig at 8V to 15V, then ramp the set value to @p vset.
 * @param fpwm  FPWM bit
 * @param rload load, ohm (0 = open)
 * @param vset  new set value, V
 * @param r     rig, left running
 * @return figures of the 20ms after the change; settling to 1%
 */
static figs_t ramp_from_boost(bool fpwm, float rload, float vset,
                              rpbb_rig_t *r)
{
    rpbb_rig_init(r, 8.0f, rload);
    r->c.fpwm = fpwm;
    r->c.sp.cfg.sr_v_per_s = 10000.0f;
    rpbb_rig_start(r, 15.0f);
    rpbb_rig_run(r, 15e-3);
    r->c.sp.cfg.vset = vset;
    return run(r, 20e-3, vset, 0.01 * vset);
}

TEST_CASE(state_machine_down_ramps_from_boost)
{
    /* FPWM 1, 15V to 5V from 8V at 10mV/us, 1A: every mode on the way
     * keeps authority over IL; the demand floor is -1.0A */
    rpbb_rig_t r;
    figs_t f = ramp_from_boost(true, 15.0f, 5.0f, &r);
    printf("      FPWM 1, 15V to 5V from 8V, 15ohm: IL %.2fA to %.2fA, "
           "within 1%% after %.2fms, end %.3fV, mode %d\n",
           f.ilmin, f.ilmax, f.settle * 1e3, r.p.vout, (int)r.c.mod.mode);
    CHECK(f.ilmin > -1.5); /* the fault core's reverse limit */
    CHECK(f.ilmax < 8.0);
    CHECK_NEAR(r.p.vout, 5.0, 0.05);
    CHECK_EQ(r.c.mod.mode, RPBB_MODE_BUCK);
    /* the same open: no load at all, FPWM pulls the output down */
    f = ramp_from_boost(true, 0.0f, 5.0f, &r);
    printf("      FPWM 1, 15V to 5V from 8V, open: IL %.2fA to %.2fA, end "
           "%.3fV\n",
           f.ilmin, f.ilmax, r.p.vout);
    CHECK(f.ilmin > -1.5); /* the fault core's reverse limit */
    CHECK_NEAR(r.p.vout, 5.0, 0.05);
    /* PFM: no reverse current; the load alone discharges */
    f = ramp_from_boost(false, 15.0f, 5.0f, &r);
    printf("      FPWM 0, 15V to 5V from 8V, 15ohm: IL %.2fA to %.2fA, end "
           "%.3fV\n",
           f.ilmin, f.ilmax, r.p.vout);
    CHECK(f.ilmin > -0.05);
    CHECK_NEAR(r.p.vout, 5.0, 0.05);
}

TEST_CASE(state_machine_up_ramp_across_every_mode)
{
    /* 12V in, 5V to 15V at 10mV/us into 10ohm: buck, buck-boost, boost */
    rpbb_rig_t r;
    rpbb_rig_init(&r, 12.0f, 10.0f);
    r.c.sp.cfg.sr_v_per_s = 10000.0f;
    rpbb_rig_start(&r, 5.0f);
    rpbb_rig_run(&r, 15e-3);
    r.c.sp.cfg.vset = 15.0f;
    const figs_t f = run(&r, 15e-3, 15.0, 0.15);
    printf("      12V in, 5V to 15V: peak %.3fV, IL max %.2fA, within 1%% "
           "after %.2fms, mode %d\n",
           f.vmax, f.ilmax, f.settle * 1e3, (int)r.c.mod.mode);
    CHECK(f.vmax < 15.0 * 1.03);
    CHECK(f.ilmax < 8.0);
    CHECK(f.settle < 4e-3);
    CHECK_EQ(r.c.mod.mode, RPBB_MODE_BOOST);
}

/**
 * @brief Ramp VIN linearly to @p to over @p s seconds and on for 10ms.
 * @param r  rig
 * @param to final VIN, V
 * @param s  ramp time, s
 * @return figures from the ramp's start; settling to 1% of 10V
 */
static figs_t vin_ramp(rpbb_rig_t *r, float to, double s)
{
    const float from = r->p.vin;
    figs_t f = { -1e9, 1e9, -1e9, 1e9, 0.0 };
    const double t0 = r->p.t;
    while (r->p.t < t0 + s + 10e-3) {
        const double u = (r->p.t - t0) / s;
        r->p.vin = u < 1.0 ? from + (to - from) * (float)u : to;
        rpbb_rig_tick(r);
        f.vmax = fmax(f.vmax, r->p.vout);
        f.vmin = fmin(f.vmin, r->p.vout);
        f.ilmax = fmax(f.ilmax, r->p.il);
        f.ilmin = fmin(f.ilmin, r->p.il);
        if (fabs(r->p.vout - 10.0) > 0.1) {
            f.settle = r->p.t - t0;
        }
    }
    return f;
}

TEST_CASE(state_machine_vin_ramps_across_the_thresholds)
{
    /* 10V at 2A; VIN 15V to 7V in 1ms and back, through all modes */
    for (int fp = 0; fp < 2; ++fp) {
        rpbb_rig_t r;
        rpbb_rig_init(&r, 15.0f, 5.0f);
        r.c.fpwm = fp != 0;
        rpbb_rig_start(&r, 10.0f);
        rpbb_rig_run(&r, 15e-3);
        figs_t f = vin_ramp(&r, 7.0f, 1e-3);
        printf("      FPWM %d, 10V, 2A, VIN 15V to 7V in 1ms: VOUT %.3fV to "
               "%.3fV, IL %.2fA to %.2fA, mode %d\n",
               fp, f.vmin, f.vmax, f.ilmin, f.ilmax, (int)r.c.mod.mode);
        CHECK(f.vmin > 9.8 && f.vmax < 10.2);
        CHECK(f.ilmax < 8.5);
        CHECK_EQ(r.c.mod.mode, RPBB_MODE_BOOST);
        f = vin_ramp(&r, 15.0f, 1e-3);
        printf("      FPWM %d, VIN 7V to 15V in 1ms: VOUT %.3fV to %.3fV, IL "
               "%.2fA to %.2fA, mode %d\n",
               fp, f.vmin, f.vmax, f.ilmin, f.ilmax, (int)r.c.mod.mode);
        CHECK(f.vmin > 9.8 && f.vmax < 10.2);
        CHECK(f.ilmin > -1.5);
        CHECK(f.ilmax < 8.5);
        CHECK_EQ(r.c.mod.mode, RPBB_MODE_BUCK);
    }
}

TEST_CASE(state_machine_recovers_after_a_short)
{
    /* 5V at 0.5A, IOUT_LIMIT 1A, 20ms at 10mohm, then 10ohm again: the
     * output comes back to 5V, also from 22V where the 2-tick rise of
     * the minimum pulse (1.5A) is above the 1A demand */
    static const float vins[] = { 12.0f, 22.0f };
    for (int k = 0; k < 2; ++k) {
        rpbb_rig_t r;
        rpbb_rig_init(&r, vins[k], 10.0f);
        r.c.sp.cfg.ilim_a = 1.0f;
        rpbb_rig_start(&r, 5.0f);
        rpbb_rig_run(&r, 10e-3);
        r.p.r_load = 0.010f;
        rpbb_rig_run(&r, 20e-3);
        r.p.r_load = 10.0f;
        const figs_t f = run(&r, 30e-3, 5.0, 0.05);
        printf("      %gV, short removed: end %.3fV, within 1%% after "
               "%.2fms, IL max %.2fA\n",
               vins[k], r.p.vout, f.settle * 1e3, f.ilmax);
        CHECK_NEAR(r.p.vout, 5.0, 0.05);
        CHECK(f.settle < 25e-3);
        CHECK(!r.c.loop.skip);
    }
}

TEST_CASE(state_machine_open_boost_with_fpwm)
{
    rpbb_rig_t r;
    rpbb_rig_init(&r, 8.0f, 0.0f);
    r.c.fpwm = true;
    rpbb_rig_start(&r, 15.0f);
    const figs_t f = run(&r, 50e-3, 15.0, 1e9);
    printf("      8V to 15V open, FPWM 1: peak %.3fV, end %.3fV\n", f.vmax,
           r.p.vout);
    CHECK(f.vmax < 15.0 * 1.03);
    CHECK_NEAR(r.p.vout, 15.0, 0.05);
}

TEST_CASE(cdc_raises_the_output_with_load)
{
    rpbb_rig_t r;
    rpbb_rig_init(&r, 12.0f, 2.5f); /* 2A at 5V */
    r.c.sp.cfg.cdc_v_per_a = 7 * 0.02f;
    rpbb_rig_start(&r, 5.0f);
    rpbb_rig_run(&r, 20e-3);
    /* 5V + 0.14V/A x IOUT, IOUT = VOUT / 2.5ohm: VOUT = 5 / (1 - 0.056) */
    const double want = 5.0 / (1.0 - 0.14 / 2.5);
    printf("      CDC 111b at 2.5ohm: %.4fV (%.4fV)\n", r.p.vout, want);
    CHECK_NEAR(r.p.vout, want, 0.03);
}

TEST_CASE(boost_derating_limits_5v_to_15v)
{
    rpbb_rig_t r;
    rpbb_rig_init(&r, 5.0f, 5.0f); /* would be 3A at 15V */
    rpbb_rig_start(&r, 15.0f);
    rpbb_rig_run(&r, 20e-3);
    const double iout = r.p.vout / 5.0;
    printf("      5V to 15V into 5ohm: %.3fV, %.3fA (clamp 1.875A)\n",
           r.p.vout, iout);
    CHECK_NEAR(iout, 1.875, 0.06);
    CHECK(r.c.loop.at_max);
    CHECK(r.p.il < 8.0);
}

TEST_CASE(no_ringing_at_the_filter_resonance)
{
    /* settled at 5V, 2A: the output stays within 10mV over 2ms, about two
     * steps of the 4.8mV VOUT_PRE reading */
    rpbb_rig_t r;
    rpbb_rig_init(&r, 12.0f, 2.5f);
    rpbb_rig_start(&r, 5.0f);
    rpbb_rig_run(&r, 25e-3);
    const figs_t f = run(&r, 2e-3, 5.0, 1e9);
    printf("      settled 5V, 2A: VOUT %.4fV to %.4fV\n", f.vmin, f.vmax);
    CHECK(f.vmax - f.vmin < 0.010);
    CHECK_NEAR(r.p.vout, 5.0, 0.005);
}

int main(void)
{
    RUN(start_up_in_every_mode);
    RUN(vin_sweep_through_every_mode_at_12v);
    RUN(load_steps);
    RUN(short_circuit_holds_the_limit_after_the_ocp_delay);
    RUN(short_circuit_holds_the_inductor_current_at_the_limit);
    RUN(short_circuit_in_boost_leaves_boost_and_holds_the_current);
    RUN(a_lowered_limit_holds_at_every_tick_alignment);
    RUN(slew_ramps_at_all_four_rates);
    RUN(falling_target_pfm_no_reverse_current_fpwm_pulls_down);
    RUN(unloaded_boost_in_pfm_stays_at_its_target);
    RUN(state_machine_down_ramps_from_boost);
    RUN(state_machine_up_ramp_across_every_mode);
    RUN(state_machine_vin_ramps_across_the_thresholds);
    RUN(state_machine_recovers_after_a_short);
    RUN(state_machine_open_boost_with_fpwm);
    RUN(cdc_raises_the_output_with_load);
    RUN(boost_derating_limits_5v_to_15v);
    RUN(no_ringing_at_the_filter_resonance);
    return test_summary("rpbb_plant");
}
