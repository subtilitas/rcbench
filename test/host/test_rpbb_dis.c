/**
 * @file test_rpbb_dis.c
 * @brief Output discharge of one rpbb converter
 *        (firmware/rpbb/core/rpbb_dis.c), on a capacitor and clamp model.
 *
 * The model: the output capacitance C at VOUT; after each DAC step the
 * clamp drains the charge above the VLIM level + 0.75V (the middle of
 * 0.59 to 0.90V) in a pulse at up to 8.8A, and CLAMPk is high for the
 * pulse (its 10us filter delays both edges and swallows shorter pulses);
 * DISCHk drains at 8.8A.  One call is 1ms.
 *
 * Under test: the start state and the direct discharge at or below 1.0V;
 * the ramp from VOUT_PRE in whole 0.1V steps where the clamp cannot
 * conduct, then from 10mV (doubling below 1/8 of the single-pulse limit
 * or when the output follows, halving above 1/2), at least 1ms apart, none
 * while CLAMPk is high, each waiting the clamp time x VOUT x 8.8A / 1.8W,
 * to 1.0V, then DISCHk; the aborts to OPEN: 45J of clamp energy (an
 * external source at 15V: 341ms), 10s of CLAMPk high, core 1's
 * single-pulse abort; any end of the request returns to IDLE; with 254uF,
 * 1mF, 3.3mF, 10mF and 47mF from 15V each clamp pulse stays under 52.8mJ,
 * the loss over each step interval at or below 1.86W, no abort, and the
 * output reaches 1.0V; the pull down of a braking stop, which stops at
 * the set value without DISCHk; the time wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_dis.h"

/** @brief Capacitor and clamp. */
typedef struct {
    double c_f;      /**< capacitance, F */
    double v;        /**< VOUT, V */
    double i;        /**< average clamp current of the last step, A */
    uint32_t high;   /**< CLAMPk high time of the last step, us */
} cap_t;

/**
 * @brief One step of the model: the clamp drains the charge above the
 *        hold level in a pulse at up to 8.8A; CLAMPk is high for the
 *        pulse less its 10us filter.  DISCHk drains at 8.8A.
 * @param m    model
 * @param o    discharge output
 * @param dt_s step, s
 */
static void cap_step(cap_t *m, rpbb_dis_out_t o, double dt_s)
{
    double q = 0.0;
    if (o.direct) {
        q = 8.8 * dt_s;
    } else if (o.vlim_mv >= 0) {
        const double hold = (double)o.vlim_mv / 1000.0 * 1.0049 + 0.75;
        if (m->v > hold) {
            q = m->c_f * (m->v - hold);
        }
    }
    if (q > 8.8 * dt_s) {
        q = 8.8 * dt_s;
    }
    const double t_on = q / 8.8;
    /* the 10us filter delays both edges and swallows shorter pulses */
    m->high = t_on > 10e-6 ? (uint32_t)(t_on * 1e6) : 0u;
    const double dv = q / m->c_f;
    m->v = m->v > dv ? m->v - dv : 0.0;
    m->i = q / dt_s;
}

/**
 * @brief Discharge @p c_f from 15V in 1ms calls; check the loss and the
 *        end.  The loss of a step is its clamp energy over the time to the
 *        next step's pulse: the average the interval rule holds.
 * @param c_f     capacitance, F
 * @param max_ms  longest time allowed, ms
 * @param limit_w highest average loss of a step interval allowed, W
 * @return ms to DISCHk
 */
static int run_cap(double c_f, int max_ms, double limit_w)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    cap_t m = {c_f, 15.0, 0.0, 0u};
    double worst = 0.0;
    double e_prev = 0.0;
    double e_max = 0.0;
    int t_prev = -1;
    uint32_t now = 1000u;
    int t = 0;
    for (; t < max_ms; ++t) {
        const rpbb_dis_out_t o = rpbb_dis_step(
            &d, true, (int32_t)(m.v * 1000.0 + 0.5), m.high, false, 0, now);
        if (o.direct) {
            break;
        }
        const double v0 = m.v;
        cap_step(&m, o, 1e-3);
        const double e = m.i * 1e-3 * (v0 + m.v) / 2.0;
        if (e > e_max) {
            e_max = e;
        }
        if (e > 0.0) {
            if (t_prev >= 0) {
                const double p = e_prev / ((double)(t - t_prev) * 1e-3);
                if (p > worst) {
                    worst = p;
                }
            }
            e_prev = e;
            t_prev = t;
        }
        now += 1000u;
    }
    printf("      %.0fuF: DISCHk after %dms, worst step interval average "
           "%.2fW, largest pulse %.1fmJ\n",
           c_f * 1e6, t, worst, e_max * 1e3);
    CHECK(e_max * 1e6 <= (double)RPBB_DIS_PULSE_UJ);
    CHECK(d.st != RPBB_DIS_OPEN);
    CHECK(t < max_ms);
    CHECK(m.v <= 1.0);
    CHECK(worst <= limit_w);
    return t;
}

TEST_CASE(direct_at_or_below_1v_and_idle_when_not_asked)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    CHECK_EQ(d.st, RPBB_DIS_IDLE);
    rpbb_dis_out_t o = rpbb_dis_step(&d, false, 12000, 0, false, 0, 0);
    CHECK_EQ(o.vlim_mv, -1);
    CHECK(!o.direct && !o.owns_clamp && !o.open);
    o = rpbb_dis_step(&d, true, 1000, 0, false, 0, 0);
    CHECK_EQ(d.st, RPBB_DIS_DIRECT);
    CHECK(o.direct && o.owns_clamp);
    CHECK_EQ(o.vlim_mv, 0);
    o = rpbb_dis_step(&d, false, 1000, 0, false, 0, 1000);
    CHECK_EQ(d.st, RPBB_DIS_IDLE);
    CHECK(!o.direct && !o.owns_clamp);
    o = rpbb_dis_step(&d, true, 1001, 0, false, 0, 2000);
    CHECK_EQ(d.st, RPBB_DIS_RAMP);
    CHECK(!o.direct && o.owns_clamp);
}

TEST_CASE(step_sizes_and_waits_from_the_clamp_time_across_the_wrap)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    const uint32_t t0 = UINT32_MAX - 500u;
    rpbb_dis_out_t o = rpbb_dis_step(&d, true, 15000, 0, false, 0, t0);
    CHECK_EQ(o.vlim_mv, 15000);
    o = rpbb_dis_step(&d, true, 15000, 0, false, 0, t0 + 999u);
    CHECK_EQ(o.vlim_mv, 15000); /* at least 1ms between steps */
    /* above (15V - 0.59V) / 1.0049 = 14.339V the clamp cannot conduct:
     * whole 0.1V steps */
    for (uint32_t i = 1; i <= 6u; ++i) {
        o = rpbb_dis_step(&d, true, 15000, 0, false, 0, t0 + 1000u * i);
    }
    CHECK_EQ(o.vlim_mv, 14400);
    /* the first step that may reach the clamp: 10mV */
    o = rpbb_dis_step(&d, true, 15000, 0, false, 0, t0 + 7000u);
    CHECK_EQ(o.vlim_mv, 14390);
    /* no CLAMPk time and the output did not follow: still 10mV */
    o = rpbb_dis_step(&d, true, 15000, 0, false, 0, t0 + 8000u);
    CHECK_EQ(o.vlim_mv, 14380);
    /* the output followed by half a step or more: the step doubles */
    o = rpbb_dis_step(&d, true, 14990, 0, false, 0, t0 + 9000u);
    CHECK_EQ(o.vlim_mv, 14360);
    /* CLAMPk high 100us: no step while high, then 100us x 14.99V x 8.8A
     * / 1.8W = 7.328ms from the step, twice for the first pulse */
    o = rpbb_dis_step(&d, true, 14990, 100, false, 0, t0 + 10000u);
    CHECK_EQ(o.vlim_mv, 14360);
    o = rpbb_dis_step(&d, true, 14990, 0, false, 0, t0 + 23655u);
    CHECK_EQ(o.vlim_mv, 14360);
    /* 13.2mJ, between 1/8 and 1/2 of 52.8mJ: the step stays 20mV */
    o = rpbb_dis_step(&d, true, 14990, 0, false, 0, t0 + 23656u);
    CHECK_EQ(o.vlim_mv, 14340);
    /* 300us: 39.6mJ, above half the limit; the wait follows the longest
     * clamp time, 21.985ms, and the next step halves */
    o = rpbb_dis_step(&d, true, 14990, 300, false, 0, t0 + 24656u);
    CHECK_EQ(o.vlim_mv, 14340);
    o = rpbb_dis_step(&d, true, 14990, 0, false, 0, t0 + 45640u);
    CHECK_EQ(o.vlim_mv, 14340);
    o = rpbb_dis_step(&d, true, 14990, 0, false, 0, t0 + 45641u);
    CHECK_EQ(o.vlim_mv, 14330);
    CHECK_EQ(d.step_mv, 10);
    /* the level stops at 0V; DISCHk waits for VOUT_PRE */
    for (uint32_t i = 1; i <= 3000u; ++i) {
        o = rpbb_dis_step(&d, true, 14990, 0, false, 0, t0 + 50000u + 30000u * i);
    }
    CHECK_EQ(o.vlim_mv, 0);
    CHECK(!o.direct);
    o = rpbb_dis_step(&d, true, 999, 0, false, 0, t0 + 100000000u);
    CHECK(o.direct);
}

TEST_CASE(aborts_by_energy_by_10s_and_by_core_1)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    uint32_t t = 0;
    /* an external source holds 15V with CLAMPk always high: 132mJ a ms
     * as the upper bound, 45J after 341ms */
    rpbb_dis_step(&d, true, 15000, 0, false, 0, t);
    rpbb_dis_out_t o = {0};
    int ms = 0;
    for (; ms < 1000 && !o.open; ++ms) {
        t += 1000u;
        o = rpbb_dis_step(&d, true, 15000, 1000, false, 0, t);
    }
    CHECK(o.open);
    CHECK(o.owns_clamp && !o.direct);
    CHECK_EQ(ms, 341);
    CHECK_EQ(d.st, RPBB_DIS_OPEN);
    o = rpbb_dis_step(&d, true, 15000, 0, false, 0, t + 1000u);
    CHECK(o.open); /* until the request ends */
    o = rpbb_dis_step(&d, false, 15000, 0, false, 0, t + 2000u);
    CHECK(!o.open && !o.owns_clamp);

    /* 10s at 0.4V in DIRECT (35.2J, inside the budget): the time cap */
    rpbb_dis_init(&d);
    t = 0;
    rpbb_dis_step(&d, true, 400, 0, false, 0, t);
    for (int i = 0; i < 10000; ++i) {
        t += 1000u;
        CHECK(!rpbb_dis_step(&d, true, 400, 1000, false, 0, t).open);
    }
    t += 1000u;
    CHECK(rpbb_dis_step(&d, true, 400, 1000, false, 0, t).open);
    /* a break resets the time count */
    rpbb_dis_init(&d);
    t = 0;
    rpbb_dis_step(&d, true, 400, 0, false, 0, t);
    /* 11s with a break at 5s: 38.7J, no open */
    for (int i = 0; i < 11000; ++i) {
        t += 1000u;
        CHECK(!rpbb_dis_step(&d, true, 400, (i == 5000) ? 0 : 1000, false, 0, t)
                   .open);
    }
    /* core 1's single-pulse abort */
    rpbb_dis_init(&d);
    rpbb_dis_step(&d, true, 12000, 0, false, 0, 0);
    o = rpbb_dis_step(&d, true, 12000, 0, true, 0, 1000);
    CHECK(o.open);
}

TEST_CASE(discharge_on_the_clamp_model)
{
    /* on board: 15V to 1V in about 170ms */
    const int t_small = run_cap(254e-6, 1000, 1.86);
    CHECK(t_small <= 175);
    run_cap(1e-3, 5000, 1.86);
    run_cap(3.3e-3, 20000, 1.86);
    run_cap(10e-3, 60000, 1.86);
    run_cap(47e-3, 300000, 1.86);
}

TEST_CASE(pull_down_stops_at_the_set_value_without_dischk)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    uint32_t t = 0;
    rpbb_dis_out_t o = rpbb_dis_step(&d, true, 12000, 0, false, 5000, t);
    CHECK_EQ(d.st, RPBB_DIS_RAMP);
    CHECK(o.owns_clamp);
    for (int i = 0; i < 2000; ++i) {
        t += 1000u;
        o = rpbb_dis_step(&d, true, 12000, 0, false, 5000, t);
    }
    CHECK_EQ(o.vlim_mv, 5000);
    /* below 1.0V still no DISCHk: the ramp only ends with the request */
    o = rpbb_dis_step(&d, true, 900, 0, false, 5000, t + 1000u);
    CHECK(!o.direct);
    CHECK_EQ(d.st, RPBB_DIS_RAMP);
    o = rpbb_dis_step(&d, false, 5600, 0, false, 5000, t + 2000u);
    CHECK_EQ(o.vlim_mv, -1);
    CHECK(!o.owns_clamp);
}

int main(void)
{
    RUN(direct_at_or_below_1v_and_idle_when_not_asked);
    RUN(step_sizes_and_waits_from_the_clamp_time_across_the_wrap);
    RUN(aborts_by_energy_by_10s_and_by_core_1);
    RUN(discharge_on_the_clamp_model);
    RUN(pull_down_stops_at_the_set_value_without_dischk);
    return test_summary("rpbb_dis");
}
