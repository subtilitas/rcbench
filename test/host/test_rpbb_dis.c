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
 * the ramp from VOUT_PRE at 100V/s, holding while CLAMPk was high, to
 * 1.0V, then DISCHk; any end of the request returns to IDLE; the rate
 * cut from the clamp time (1.8W bound, 1ms in total) to the 1V/s floor;
 * with 254uF, 1mF, 3.3mF, 10mF and 47mF from 15V the clamp MOSFET's
 * average loss over every 100ms window stays at or below 1.8W and the
 * output reaches 1.0V; the time wrap.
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
    printf("      %.0fuF: DISCHk after %dms, worst 100ms average %.2fW, "
           "rate %ldmV/s\n",
           c_f * 1e6, t, worst, (long)d.rate_mv_s);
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
    CHECK(!o.direct);
    o = rpbb_dis_step(&d, true, 1000, 0, 0);
    CHECK_EQ(d.st, RPBB_DIS_DIRECT);
    CHECK(o.direct);
    CHECK_EQ(o.vlim_mv, 0);
    o = rpbb_dis_step(&d, false, 1000, 0, 1000);
    CHECK_EQ(d.st, RPBB_DIS_IDLE);
    CHECK(!o.direct);
    o = rpbb_dis_step(&d, true, 1001, 0, 2000);
    CHECK_EQ(d.st, RPBB_DIS_RAMP);
    CHECK(!o.direct);
}

TEST_CASE(ramp_at_100v_per_s_from_vout_across_the_wrap)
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
    /* CLAMPk high in a step: the level holds */
    o = rpbb_dis_step(&d, true, 12000, 5, t0 + 12000u);
    CHECK_EQ(o.vlim_mv, 10900);
    /* the level stops at 0V; DISCHk waits for VOUT_PRE */
    o = rpbb_dis_step(&d, true, 12000, 0, t0 + 1000000u);
    CHECK_EQ(o.vlim_mv, 0);
    CHECK(!o.direct);
    o = rpbb_dis_step(&d, true, 999, 0, t0 + 1001000u);
    CHECK(o.direct);
}

TEST_CASE(clamp_time_slows_the_rate_to_a_1v_per_s_floor)
{
    rpbb_dis_t d;
    rpbb_dis_init(&d);
    uint32_t t = 0;
    rpbb_dis_step(&d, true, 1500, 0, t);
    /* 1.5V: 8.8A x 10us / 1ms x 1.5V = 0.13W, no slowing yet */
    t += 1000u;
    rpbb_dis_step(&d, true, 1500, 10, t);
    CHECK_EQ(d.rate_mv_s, RPBB_DIS_RATE_MV_S);
    /* 1ms of CLAMPk high in total halves the rate */
    for (int i = 0; i < 99; ++i) {
        t += 1000u;
        rpbb_dis_step(&d, true, 1500, 10, t);
    }
    CHECK_EQ(d.rate_mv_s, RPBB_DIS_RATE_MV_S / 2);
    /* at 15V: 8.8A x 100us / 1ms x 15V = 13.2W: rate x 1.8 / 13.2 */
    rpbb_dis_init(&d);
    rpbb_dis_step(&d, true, 15000, 0, 0);
    rpbb_dis_step(&d, true, 15000, 100, 1000);
    CHECK_EQ(d.rate_mv_s, 13636);
    for (int i = 0; i < 20; ++i) {
        rpbb_dis_step(&d, true, 15000, 1000, 2000u + 1000u * (uint32_t)i);
    }
    CHECK_EQ(d.rate_mv_s, RPBB_DIS_RATE_MIN_MV_S);
}

TEST_CASE(large_capacitance_stays_inside_1_8w)
{
    /* on board and below 300uF: the ramp alone, 15V to 1V in about 150ms */
    const int t_small = run_cap(254e-6, 1000, 1.8);
    CHECK(t_small <= 155);
    run_cap(1e-3, 5000, 1.8);
    run_cap(3.3e-3, 20000, 1.8);
    run_cap(10e-3, 60000, 1.8);
    run_cap(47e-3, 300000, 1.8);
}

int main(void)
{
    RUN(direct_at_or_below_1v_and_idle_when_not_asked);
    RUN(ramp_at_100v_per_s_from_vout_across_the_wrap);
    RUN(clamp_time_slows_the_rate_to_a_1v_per_s_floor);
    RUN(large_capacitance_stays_inside_1_8w);
    return test_summary("rpbb_dis");
}
