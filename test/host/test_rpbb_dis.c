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
 * the ramp from VOUT_PRE in 0.1V steps at least 1ms apart, no step while
 * CLAMPk is high and a wait of the clamp time x VOUT x 8.8A / 1.8W after
 * each step, to 1.0V, then DISCHk; CLAMPk high for 10s without a break
 * (in the ramp or in DIRECT) opens the output until the request ends;
 * any end of the request returns to IDLE; with 254uF, 1mF, 3.3mF, 10mF
 * and 47mF from 15V the clamp MOSFET's average loss over each step
 * interval (a step's energy over the time to the next step) stays at or
 * below 1.86W and the output reaches 1.0V; the time wrap.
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
    int t_prev = -1;
    uint32_t now = 1000u;
    int t = 0;
    for (; t < max_ms; ++t) {
        const rpbb_dis_out_t o = rpbb_dis_step(
            &d, true, (int32_t)(m.v * 1000.0 + 0.5), m.high, now);
        if (o.direct) {
            break;
        }
        const double v0 = m.v;
        cap_step(&m, o, 1e-3);
        const double e = m.i * 1e-3 * (v0 + m.v) / 2.0;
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
           "%.2fW\n",
           c_f * 1e6, t, worst);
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
    rpbb_dis_out_t o = rpbb_dis_step(&d, false, 12000, 0, 0);
    CHECK_EQ(o.vlim_mv, -1);
    CHECK(!o.direct && !o.owns_clamp && !o.open);
    o = rpbb_dis_step(&d, true, 1000, 0, 0);
    CHECK_EQ(d.st, RPBB_DIS_DIRECT);
    CHECK(o.direct && o.owns_clamp);
    CHECK_EQ(o.vlim_mv, 0);
    o = rpbb_dis_step(&d, false, 1000, 0, 1000);
    CHECK_EQ(d.st, RPBB_DIS_IDLE);
    CHECK(!o.direct && !o.owns_clamp);
    o = rpbb_dis_step(&d, true, 1001, 0, 2000);
    CHECK_EQ(d.st, RPBB_DIS_RAMP);
    CHECK(!o.direct && o.owns_clamp);
}

TEST_CASE(steps_of_0_1v_wait_73_times_the_clamp_time_at_15v)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    const uint32_t t0 = UINT32_MAX - 500u;
    rpbb_dis_out_t o = rpbb_dis_step(&d, true, 15000, 0, t0);
    CHECK_EQ(o.vlim_mv, 15000);
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 999u);
    CHECK_EQ(o.vlim_mv, 15000); /* at least 1ms between steps */
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 1000u);
    CHECK_EQ(o.vlim_mv, 14900);
    /* one step per call, also after a long gap */
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 11000u);
    CHECK_EQ(o.vlim_mv, 14800);
    /* CLAMPk high 100us after the step: no step while high, then a wait
     * of 100us x 15V x 8.8A / 1.8W = 7.333ms from the step, twice for the
     * first pulse of the discharge: 14.667ms */
    o = rpbb_dis_step(&d, true, 15000, 100, t0 + 12000u);
    CHECK_EQ(o.vlim_mv, 14800);
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 25665u);
    CHECK_EQ(o.vlim_mv, 14800);
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 25666u);
    CHECK_EQ(o.vlim_mv, 14700);
    /* later steps wait 7.333ms for the longest clamp time seen, 100us,
     * also when the last step's clamp time was shorter */
    o = rpbb_dis_step(&d, true, 15000, 50, t0 + 26666u);
    CHECK_EQ(o.vlim_mv, 14700);
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 32998u);
    CHECK_EQ(o.vlim_mv, 14700);
    o = rpbb_dis_step(&d, true, 15000, 0, t0 + 32999u);
    CHECK_EQ(o.vlim_mv, 14600);
    /* the level stops at 0V; DISCHk waits for VOUT_PRE */
    for (uint32_t i = 1; i <= 2000u; ++i) {
        o = rpbb_dis_step(&d, true, 15000, 0, t0 + 33000u + 10000u * i);
    }
    CHECK_EQ(o.vlim_mv, 0);
    CHECK(!o.direct);
    o = rpbb_dis_step(&d, true, 999, 0, t0 + 30000000u);
    CHECK(o.direct);
}

TEST_CASE(clamp_high_for_10s_without_a_break_opens_the_output)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    uint32_t t = 0;
    rpbb_dis_step(&d, true, 15000, 0, t);
    /* 9.999s high, a break, 10.000s high: no open */
    for (int i = 0; i < 9999; ++i) {
        t += 1000u;
        CHECK(!rpbb_dis_step(&d, true, 15000, 1000, t).open);
    }
    t += 1000u;
    rpbb_dis_step(&d, true, 15000, 0, t);
    for (int i = 0; i < 10000; ++i) {
        t += 1000u;
        CHECK(!rpbb_dis_step(&d, true, 15000, 950, t).open);
    }
    t += 1000u;
    rpbb_dis_out_t o = rpbb_dis_step(&d, true, 15000, 1000, t);
    CHECK(o.open);
    CHECK(o.owns_clamp);
    CHECK(!o.direct);
    CHECK_EQ(d.st, RPBB_DIS_OPEN);
    /* it holds until the request ends */
    o = rpbb_dis_step(&d, true, 15000, 0, t + 1000u);
    CHECK(o.open);
    o = rpbb_dis_step(&d, false, 15000, 0, t + 2000u);
    CHECK(!o.open && !o.owns_clamp);
    /* DIRECT counts too: an external source on a discharged output */
    rpbb_dis_init(&d);
    t = 0;
    rpbb_dis_step(&d, true, 800, 0, t);
    for (int i = 0; i <= 10000; ++i) {
        t += 1000u;
        o = rpbb_dis_step(&d, true, 800, 1000, t);
    }
    CHECK(o.open);
}

TEST_CASE(discharge_on_the_clamp_model)
{
    /* on board: the ramp alone, 15V to 1V in about 150ms */
    const int t_small = run_cap(254e-6, 1000, 1.86);
    CHECK(t_small <= 155);
    run_cap(1e-3, 5000, 1.86);
    run_cap(3.3e-3, 20000, 1.86);
    run_cap(10e-3, 60000, 1.86);
    run_cap(47e-3, 300000, 1.86);
}

int main(void)
{
    RUN(direct_at_or_below_1v_and_idle_when_not_asked);
    RUN(steps_of_0_1v_wait_73_times_the_clamp_time_at_15v);
    RUN(clamp_high_for_10s_without_a_break_opens_the_output);
    RUN(discharge_on_the_clamp_model);
    return test_summary("rpbb_dis");
}
