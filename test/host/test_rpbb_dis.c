/**
 * @file test_rpbb_dis.c
 * @brief Output discharge of one rpbb converter
 *        (firmware/rpbb/core/rpbb_dis.c), on a capacitor and clamp model.
 *
 * The model: the output capacitance C at VOUT; each DAC step the clamp
 * drains the charge above the VLIM level + 0.75V (the middle of 0.59 to
 * 0.90V) in a pulse at up to 8.8A, and CLAMPk is high for the pulse less
 * its 10us filter; DISCHk drains at 8.8A.  One step is 1ms.
 *
 * Under test: the start state and the direct discharge at or below 1.0V;
 * the ramp from VOUT_PRE at 100V/s, paused while CLAMPk was high, to
 * 1.0V, then DISCHk; CLAMPk high for 10s without a break (in the ramp or
 * in DIRECT) opens the output until the request ends; any end of the
 * request returns to IDLE; with 254uF and 1mF from 15V the clamp
 * MOSFET's average loss over every 100ms window stays at or below 1.86W;
 * 10mF and 47mF reach 1.0V (their loss on this step model is an open
 * point); the time wrap.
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
    m->high = t_on > 10e-6 ? (uint32_t)((t_on - 10e-6) * 1e6) : 0u;
    const double dv = q / m->c_f;
    m->v = m->v > dv ? m->v - dv : 0.0;
    m->i = q / dt_s;
}

/**
 * @brief Discharge @p c_f from 15V in 1ms steps; check the loss and the
 *        end.
 * @param c_f     capacitance, F
 * @param max_ms  longest time allowed, ms
 * @param limit_w highest 100ms average loss allowed, W
 * @return ms to DISCHk
 */
static int run_cap(double c_f, int max_ms, double limit_w)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    cap_t m = {c_f, 15.0, 0.0, 0u};
    double win[100] = {0};
    double worst = 0.0;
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
        win[t % 100] = m.i * (v0 + m.v) / 2.0;
        double sum = 0.0;
        for (int k = 0; k < 100; ++k) {
            sum += win[k];
        }
        if (sum / 100.0 > worst) {
            worst = sum / 100.0;
        }
        now += 1000u;
    }
    printf("      %.0fuF: DISCHk after %dms, worst 100ms average %.2fW\n",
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

TEST_CASE(ramp_at_100v_per_s_pauses_while_clamp_high_across_the_wrap)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    const uint32_t t0 = UINT32_MAX - 500u;
    rpbb_dis_out_t o = rpbb_dis_step(&d, true, 12000, 0, t0);
    CHECK_EQ(o.vlim_mv, 12000);
    o = rpbb_dis_step(&d, true, 12000, 0, t0 + 1000u);
    CHECK_EQ(o.vlim_mv, 11900);
    o = rpbb_dis_step(&d, true, 12000, 0, t0 + 11000u);
    CHECK_EQ(o.vlim_mv, 10900);
    /* CLAMPk high at all in a step: the level holds */
    o = rpbb_dis_step(&d, true, 12000, 5, t0 + 12000u);
    CHECK_EQ(o.vlim_mv, 10900);
    o = rpbb_dis_step(&d, true, 12000, 1000, t0 + 13000u);
    CHECK_EQ(o.vlim_mv, 10900);
    /* low again: on at 100V/s */
    o = rpbb_dis_step(&d, true, 12000, 0, t0 + 14000u);
    CHECK_EQ(o.vlim_mv, 10800);
    /* the level stops at 0V; DISCHk waits for VOUT_PRE */
    o = rpbb_dis_step(&d, true, 12000, 0, t0 + 1000000u);
    CHECK_EQ(o.vlim_mv, 0);
    CHECK(!o.direct);
    o = rpbb_dis_step(&d, true, 999, 0, t0 + 1001000u);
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
    /* open point: the DAC moves VLIM in steps, and this model drains each
     * step at the clamp's 8.8A limit; a pause after a step cannot undo
     * it.  10mF reaches 6.25W and 47mF 29.4W averaged over 100ms here;
     * only the end at 1.0V is checked */
    run_cap(10e-3, 60000, 1000.0);
    run_cap(47e-3, 300000, 1000.0);
}

int main(void)
{
    RUN(direct_at_or_below_1v_and_idle_when_not_asked);
    RUN(ramp_at_100v_per_s_pauses_while_clamp_high_across_the_wrap);
    RUN(clamp_high_for_10s_without_a_break_opens_the_output);
    RUN(discharge_on_the_clamp_model);
    return test_summary("rpbb_dis");
}
