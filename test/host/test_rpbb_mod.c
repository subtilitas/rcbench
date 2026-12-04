/**
 * @file test_rpbb_mod.c
 * @brief The rpbb modulator (firmware/rpbb/core/rpbb_mod.c).
 *
 * Under test: the PWM timing constants; mode selection at each threshold
 * and 1mV either side, jumps over buck-boost, VIN 0; the duty mapping's
 * applied inductor voltage in every mode and its continuity across each
 * mode change; the steady-state ratio; the refresh pulse every 8th period
 * on the passive leg and its average, across fill calls; the sigma-delta
 * mean error over 10,000 periods; the minimum-pulse clamp; precharge,
 * stop and the CC word layout; the STATUS[1:0] bits.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_mod.h"

/** @brief Channel A counts of a CC word. */
static unsigned word_a(uint32_t w)
{
    return (unsigned)(w & 0xFFFFu);
}

/** @brief Channel B counts of a CC word. */
static unsigned word_b(uint32_t w)
{
    return (unsigned)(w >> 16);
}

/** @brief A modulator with the initial parameters, running, past precharge. */
static void running(rpbb_mod_t *m, rpbb_mode_t mode)
{
    rpbb_mod_init(m, NULL);
    m->mode = mode;
    rpbb_mod_start(m);
    uint32_t w[16];
    rpbb_mod_fill(m, w, m->cfg.precharge_periods);
}

TEST_CASE(pwm_timing_constants)
{
    CHECK_EQ(RPBB_PERIOD_CLKS, 2u * (RPBB_PWM_TOP + 1u));
    CHECK_EQ(RPBB_PWM_COUNTS, 187u);
    CHECK_EQ(RPBB_TICK_CLKS, 1496u);
    /* 150MHz / 374 = 401.07kHz, 0.27% above 400kHz. */
    CHECK_NEAR((double)RPBB_CLK_SYS_HZ / RPBB_PERIOD_CLKS, 401069.5, 0.1);
    /* One tick = 9.973us. */
    CHECK_NEAR((double)RPBB_TICK_CLKS / RPBB_CLK_SYS_HZ * 1e6, 9.9733, 1e-4);
}

TEST_CASE(defaults)
{
    rpbb_mod_cfg_t c;
    rpbb_mod_default_cfg(&c);
    CHECK_EQ(c.buck_to_bb_pm, 900);
    CHECK_EQ(c.bb_to_buck_pm, 860);
    CHECK_EQ(c.bb_to_boost_pm, 1140);
    CHECK_EQ(c.boost_to_bb_pm, 1100);
    CHECK_FEQ(c.bb_boost_duty, 0.20f);
    CHECK_EQ(c.refresh_counts, 15);
    CHECK_EQ(c.refresh_interval, 8);
    CHECK_EQ(c.min_pulse_counts, 3);
    CHECK_EQ(c.precharge_periods, 10);
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    CHECK_EQ(m.mode, RPBB_MODE_BUCK);
    CHECK(!m.on);
}

TEST_CASE(select_at_each_threshold_and_one_mv_either_side)
{
    rpbb_mod_cfg_t c;
    rpbb_mod_default_cfg(&c);
    const uint32_t vin = 10000;
    /* buck -> buck-boost above 0.90 */
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 8999, vin), RPBB_MODE_BUCK);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 9000, vin), RPBB_MODE_BUCK);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 9001, vin),
             RPBB_MODE_BUCKBOOST);
    /* buck-boost -> buck below 0.86 */
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 8601, vin),
             RPBB_MODE_BUCKBOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 8600, vin),
             RPBB_MODE_BUCKBOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 8599, vin),
             RPBB_MODE_BUCK);
    /* buck-boost -> boost above 1.14 */
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 11399, vin),
             RPBB_MODE_BUCKBOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 11400, vin),
             RPBB_MODE_BUCKBOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 11401, vin),
             RPBB_MODE_BOOST);
    /* boost -> buck-boost below 1.10 */
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BOOST, &c, 11001, vin), RPBB_MODE_BOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BOOST, &c, 11000, vin), RPBB_MODE_BOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BOOST, &c, 10999, vin),
             RPBB_MODE_BUCKBOOST);
    /* inside the hysteresis band every mode stays */
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 8800, vin), RPBB_MODE_BUCK);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 8800, vin),
             RPBB_MODE_BUCKBOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCKBOOST, &c, 11200, vin),
             RPBB_MODE_BUCKBOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BOOST, &c, 11200, vin), RPBB_MODE_BOOST);
}

TEST_CASE(select_jumps_over_buck_boost_and_keeps_the_mode_at_vin_0)
{
    rpbb_mod_cfg_t c;
    rpbb_mod_default_cfg(&c);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 15000, 5000), RPBB_MODE_BOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 11401, 10000),
             RPBB_MODE_BOOST);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BOOST, &c, 5000, 22000), RPBB_MODE_BUCK);
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BOOST, &c, 8599, 10000), RPBB_MODE_BUCK);
    for (int k = 0; k < 3; ++k) {
        CHECK_EQ(rpbb_mod_select((rpbb_mode_t)k, &c, 5000, 0), k);
    }
    /* full range, no overflow: 22V and 15V in mV times 1140 */
    CHECK_EQ(rpbb_mod_select(RPBB_MODE_BUCK, &c, 15000, 22000), RPBB_MODE_BUCK);
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    CHECK_EQ(rpbb_mod_update_mode(&m, 12000, 12000), RPBB_MODE_BUCKBOOST);
    CHECK_EQ(m.mode, RPBB_MODE_BUCKBOOST);
    /* the measured output decides, with the same hysteresis */
    m.mode = RPBB_MODE_BOOST;
    CHECK_EQ(rpbb_mod_update_mode(&m, 15000, 8000), RPBB_MODE_BOOST);
    CHECK_EQ(rpbb_mod_update_mode(&m, 500, 8000), RPBB_MODE_BUCK);
    m.mode = RPBB_MODE_BOOST;
    CHECK_EQ(rpbb_mod_update_mode(&m, 11000, 10000), RPBB_MODE_BOOST);
    CHECK_EQ(rpbb_mod_update_mode(&m, 10999, 10000), RPBB_MODE_BUCKBOOST);
    m.mode = RPBB_MODE_BOOST;
    CHECK_EQ(rpbb_mod_update_mode(&m, 8599, 10000), RPBB_MODE_BUCK);
}

TEST_CASE(applied_vl_equals_the_demand_in_every_mode)
{
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    static const float vins[] = { 5.0f, 9.0f, 12.0f, 22.0f };
    static const float vouts[] = { 0.8f, 5.0f, 10.0f, 15.0f };
    static const float vls[] = { -1.0f, -0.2f, 0.0f, 0.3f, 1.0f };
    int checked = 0;
    for (int k = 0; k < 3; ++k) {
        m.mode = (rpbb_mode_t)k;
        for (size_t i = 0; i < sizeof vins / sizeof vins[0]; ++i) {
            for (size_t j = 0; j < sizeof vouts / sizeof vouts[0]; ++j) {
                for (size_t n = 0; n < sizeof vls / sizeof vls[0]; ++n) {
                    const rpbb_duty_t d =
                        rpbb_mod_map(&m, vls[n], vins[i], vouts[j]);
                    CHECK(d.db >= 0.0f && d.db <= 1.0f);
                    CHECK(d.dB >= 0.0f && d.dB <= 1.0f);
                    if (d.db <= 0.0f || d.db >= 1.0f || d.dB <= 0.0f ||
                        d.dB >= 1.0f) {
                        continue; /* clamped: the demand is out of reach */
                    }
                    CHECK_NEAR(rpbb_mod_applied_vl(d, vins[i], vouts[j]),
                               vls[n], 1e-5);
                    checked++;
                }
            }
        }
    }
    /* most of the grid is inside the clamp */
    CHECK(checked > 120);
}

TEST_CASE(no_vl_step_across_a_mode_change)
{
    /* At each boundary the same demand and measurements give the same
     * applied inductor voltage in the old and the new mode. */
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    static const struct {
        float vin, vout;
        rpbb_mode_t a, b;
    } edges[] = {
        { 10.0f, 9.0f, RPBB_MODE_BUCK, RPBB_MODE_BUCKBOOST },
        { 10.0f, 8.6f, RPBB_MODE_BUCKBOOST, RPBB_MODE_BUCK },
        { 10.0f, 11.4f, RPBB_MODE_BUCKBOOST, RPBB_MODE_BOOST },
        { 10.0f, 11.0f, RPBB_MODE_BOOST, RPBB_MODE_BUCKBOOST },
        { 12.0f, 13.68f, RPBB_MODE_BUCKBOOST, RPBB_MODE_BOOST },
        { 20.0f, 18.0f, RPBB_MODE_BUCK, RPBB_MODE_BUCKBOOST },
    };
    for (size_t i = 0; i < sizeof edges / sizeof edges[0]; ++i) {
        for (float vl = -0.5f; vl <= 0.5f; vl += 0.25f) {
            m.mode = edges[i].a;
            const rpbb_duty_t da = rpbb_mod_map(&m, vl, edges[i].vin,
                                                edges[i].vout);
            m.mode = edges[i].b;
            const rpbb_duty_t db = rpbb_mod_map(&m, vl, edges[i].vin,
                                                edges[i].vout);
            const float va = rpbb_mod_applied_vl(da, edges[i].vin,
                                                 edges[i].vout);
            const float vb = rpbb_mod_applied_vl(db, edges[i].vin,
                                                 edges[i].vout);
            CHECK_NEAR(va - vb, 0.0, 1e-5);
            CHECK_NEAR(va, vl, 1e-5);
        }
    }
}

TEST_CASE(every_mode_reaches_its_whole_hysteresis_band)
{
    /* Each mode holds M from where it is entered to where it is left,
     * with at least 5% duty left on the active legs inside the minimum
     * pulse (3 counts) for the current loop's demand.  Buck spans 0 to
     * 0.90, buck-boost 0.86 to 1.14, boost 1.10 up to 15V from 5V (3.0). */
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    const float hi = 184.0f / 187.0f - 0.05f;
    const float lo = 3.0f / 187.0f + 0.05f;
    static const struct {
        rpbb_mode_t mode;
        float m_lo, m_hi;
    } bands[] = {
        { RPBB_MODE_BUCK, 0.8f / 22.0f, 0.90f },
        { RPBB_MODE_BUCKBOOST, 0.86f, 1.14f },
        { RPBB_MODE_BOOST, 1.10f, 3.0f },
    };
    for (size_t i = 0; i < sizeof bands / sizeof bands[0]; ++i) {
        m.mode = bands[i].mode;
        for (int e = 0; e < 2; ++e) {
            const float ratio = e ? bands[i].m_hi : bands[i].m_lo;
            const rpbb_duty_t d = rpbb_mod_map(&m, 0.0f, 5.0f, 5.0f * ratio);
            CHECK_NEAR(rpbb_mod_applied_vl(d, 5.0f, 5.0f * ratio), 0.0, 1e-5);
            if (bands[i].mode != RPBB_MODE_BOOST) {
                CHECK(d.db <= hi);
                if (bands[i].mode == RPBB_MODE_BUCKBOOST) {
                    CHECK(d.db >= lo);
                }
            }
            if (bands[i].mode != RPBB_MODE_BUCK) {
                CHECK(1.0f - d.dB <= hi);
                CHECK(1.0f - d.dB >= lo);
            }
        }
    }
}

TEST_CASE(every_mode_holds_both_signs_of_vl_over_its_band)
{
    /* With the 3-count minimum pulse each mode applies at least 2% of
     * VIN of either sign of vL, over the whole
     * band from where it is entered to where it is left. */
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    static const struct {
        rpbb_mode_t mode;
        float m_lo, m_hi;
    } bands[] = {
        { RPBB_MODE_BUCK, 0.05f, 0.90f },
        { RPBB_MODE_BUCKBOOST, 0.86f, 1.14f },
        { RPBB_MODE_BOOST, 1.10f, 3.0f },
    };
    const float dmin = 3.0f / 187.0f;
    const float r = rpbb_mod_refresh_duty(&m.cfg);
    for (size_t i = 0; i < sizeof bands / sizeof bands[0]; ++i) {
        for (float mm = bands[i].m_lo; mm <= bands[i].m_hi + 1e-6f;
             mm += 0.01f) {
            const float vin = 10.0f;
            const float vo = mm * vin;
            float lo, hi;
            if (bands[i].mode == RPBB_MODE_BOOST) {
                lo = (1.0f - r) * vin - (1.0f - dmin) * vo;
                hi = (1.0f - r) * vin - dmin * vo;
            } else {
                const float k = bands[i].mode == RPBB_MODE_BUCK
                                    ? 1.0f - r
                                    : 1.0f - m.cfg.bb_boost_duty;
                lo = dmin * vin - k * vo;
                hi = (1.0f - dmin) * vin - k * vo;
            }
            CHECK(lo < -0.02f * vin || mm < 0.06f);
            CHECK(hi > 0.02f * vin);
        }
    }
}

TEST_CASE(steady_state_ratio_and_duty_formulas)
{
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    const float r = rpbb_mod_refresh_duty(&m.cfg);
    CHECK_NEAR(r, 15.0 / 187.0 / 8.0, 1e-7);
    CHECK_NEAR(r, 0.01003, 1e-5);

    m.mode = RPBB_MODE_BUCK;
    rpbb_duty_t d = rpbb_mod_map(&m, 0.0f, 12.0f, 5.0f);
    CHECK_FEQ(d.dB, r);
    CHECK_NEAR(d.db, 5.0 * (1.0 - r) / 12.0, 1e-6);
    CHECK_NEAR(d.db / (1.0f - d.dB), 5.0 / 12.0, 1e-6);

    m.mode = RPBB_MODE_BUCKBOOST;
    d = rpbb_mod_map(&m, 0.0f, 12.0f, 12.0f);
    CHECK_FEQ(d.dB, 0.20f);
    CHECK_NEAR(d.db, 0.8, 1e-6);

    m.mode = RPBB_MODE_BOOST;
    d = rpbb_mod_map(&m, 0.0f, 5.0f, 15.0f);
    CHECK_NEAR(d.db, 1.0 - r, 1e-7);
    CHECK_NEAR(d.db / (1.0f - d.dB), 3.0, 1e-5);
}

TEST_CASE(map_clamps_and_floors_small_voltages)
{
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    m.mode = RPBB_MODE_BUCK;
    rpbb_duty_t d = rpbb_mod_map(&m, 50.0f, 12.0f, 5.0f);
    CHECK_FEQ(d.db, 1.0f);
    d = rpbb_mod_map(&m, -50.0f, 12.0f, 5.0f);
    CHECK_FEQ(d.db, 0.0f);
    /* VIN 0: counted as 0.1V, no division by 0 */
    d = rpbb_mod_map(&m, 0.0f, 0.0f, 5.0f);
    CHECK_FEQ(d.db, 1.0f);
    m.mode = RPBB_MODE_BOOST;
    d = rpbb_mod_map(&m, 0.0f, 5.0f, 0.0f);
    CHECK(isfinite(d.dB));
    CHECK(d.dB >= 0.0f && d.dB <= 1.0f);
    d = rpbb_mod_map(&m, 50.0f, 5.0f, 15.0f);
    CHECK_FEQ(d.dB, 1.0f);
    d = rpbb_mod_map(&m, -50.0f, 5.0f, 15.0f);
    CHECK_FEQ(d.dB, 0.0f);
}

TEST_CASE(word_layout_and_status_bits)
{
    CHECK_EQ(rpbb_mod_word(0x12, 0xAB), 0x00AB0012u);
    CHECK_EQ(rpbb_mod_word(187, 0), 187u);
    CHECK_EQ(rpbb_mod_status_bits(RPBB_MODE_BOOST), 0);
    CHECK_EQ(rpbb_mod_status_bits(RPBB_MODE_BUCK), 1);
    CHECK_EQ(rpbb_mod_status_bits(RPBB_MODE_BUCKBOOST), 2);
}

TEST_CASE(off_gives_zero_words_and_precharge_holds_both_legs_low)
{
    rpbb_mod_t m;
    rpbb_mod_init(&m, NULL);
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.5f, 0.0f });
    uint32_t w[24];
    memset(w, 0xFF, sizeof w);
    rpbb_mod_fill(&m, w, 4);
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(w[i], 0u);
    }
    rpbb_mod_start(&m);
    CHECK(m.on);
    /* 10 precharge periods across three fills of 4, 4 and 16 */
    rpbb_mod_fill(&m, w, 4);
    rpbb_mod_fill(&m, w + 4, 4);
    rpbb_mod_fill(&m, w + 8, 16);
    for (int i = 0; i < 10; ++i) {
        CHECK_EQ(w[i], 0u);
    }
    for (int i = 10; i < 24; ++i) {
        CHECK(word_a(w[i]) >= 93 && word_a(w[i]) <= 94);
    }
    rpbb_mod_stop(&m);
    CHECK(!m.on);
    rpbb_mod_fill(&m, w, 4);
    for (int i = 0; i < 4; ++i) {
        CHECK_EQ(w[i], 0u);
    }
}

TEST_CASE(refresh_pulse_every_8th_period_on_the_passive_leg)
{
    rpbb_mod_t m;
    running(&m, RPBB_MODE_BUCK);
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.4f, 0.01f });
    /* 64 periods in 16 fills of 4: the phase carries over. */
    uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        rpbb_mod_fill(&m, w + 4 * i, 4);
    }
    unsigned b_sum = 0;
    int pulses = 0;
    for (int i = 0; i < 64; ++i) {
        const unsigned b = word_b(w[i]);
        if (i % 8 == 0) {
            CHECK_EQ(b, 187u - 15u);
            pulses++;
        } else {
            CHECK_EQ(b, 187u);
        }
        b_sum += b;
    }
    CHECK_EQ(pulses, 8);
    /* average DB = 1 - mean(B) / 187 = 15 / 187 / 8 */
    const double dB = 1.0 - (double)b_sum / 64.0 / 187.0;
    CHECK_NEAR(dB, rpbb_mod_refresh_duty(&m.cfg), 1e-9);

    running(&m, RPBB_MODE_BOOST);
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.99f, 0.6f });
    for (int i = 0; i < 16; ++i) {
        rpbb_mod_fill(&m, w + 4 * i, 4);
    }
    for (int i = 0; i < 64; ++i) {
        CHECK_EQ(word_a(w[i]), i % 8 == 0 ? 187u - 15u : 187u);
        /* B active: (1 - 0.6) * 187 = 74.8 counts */
        CHECK(word_b(w[i]) == 74u || word_b(w[i]) == 75u);
    }

    /* buck-boost: both legs active, no refresh pattern */
    running(&m, RPBB_MODE_BUCKBOOST);
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.8f, 0.20f });
    rpbb_mod_fill(&m, w, 64);
    for (int i = 0; i < 64; ++i) {
        /* 0.8 * 187 = 149.6 counts on both legs */
        CHECK(word_a(w[i]) == 149u || word_a(w[i]) == 150u);
        CHECK(word_b(w[i]) == 149u || word_b(w[i]) == 150u);
    }
}

TEST_CASE(sigma_delta_mean_error_under_1_1024_count)
{
    rpbb_mod_t m;
    static uint32_t w[10000];
    static const float duties[] = { 0.0161f, 0.1234567f, 0.3333333f, 0.5f,
                                    0.61803f, 0.98f, 0.98392f };
    for (size_t k = 0; k < sizeof duties / sizeof duties[0]; ++k) {
        running(&m, RPBB_MODE_BUCKBOOST);
        rpbb_mod_set(&m, (rpbb_duty_t){ duties[k], 1.0f - duties[k] });
        const double want = (double)m.a_q / RPBB_FRAC_ONE;
        rpbb_mod_fill(&m, w, 10000);
        double sum_a = 0.0;
        double sum_b = 0.0;
        for (int i = 0; i < 10000; ++i) {
            const unsigned a = word_a(w[i]);
            /* every period is the floor or the ceiling of the fraction */
            CHECK(a == (unsigned)floor(want) || a == (unsigned)ceil(want));
            sum_a += a;
            sum_b += word_b(w[i]);
            /* the running error stays inside one count */
            CHECK(fabs(sum_a - want * (i + 1)) < 1.0);
        }
        CHECK(fabs(sum_a / 10000.0 - want) < 1.0 / 1024.0);
        CHECK(fabs(sum_b / 10000.0 - (double)m.b_q / RPBB_FRAC_ONE) <
              1.0 / 1024.0);
        /* and the fraction is the requested duty within 1/1024 count */
        CHECK(fabs(want - (double)duties[k] * 187.0) <= 1.0 / 1024.0);
    }
}

TEST_CASE(active_leg_held_inside_the_minimum_pulse)
{
    rpbb_mod_t m;
    running(&m, RPBB_MODE_BUCK);
    uint32_t w[32];
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.0f, 0.0f });
    rpbb_mod_fill(&m, w, 32);
    for (int i = 0; i < 32; ++i) {
        CHECK_EQ(word_a(w[i]), 3u);
    }
    rpbb_mod_set(&m, (rpbb_duty_t){ 1.0f, 0.0f });
    rpbb_mod_fill(&m, w, 32);
    for (int i = 0; i < 32; ++i) {
        CHECK_EQ(word_a(w[i]), 184u);
    }
    /* 2.9 counts asked: held at 3 (40ns; 2 counts are 26.7ns, under the
     * SiC634's 30ns). */
    rpbb_mod_set(&m, (rpbb_duty_t){ 2.9f / 187.0f, 0.0f });
    rpbb_mod_fill(&m, w, 32);
    for (int i = 0; i < 32; ++i) {
        CHECK_EQ(word_a(w[i]), 3u);
    }
    running(&m, RPBB_MODE_BOOST);
    rpbb_mod_set(&m, (rpbb_duty_t){ 1.0f, 1.0f });
    rpbb_mod_fill(&m, w, 32);
    for (int i = 0; i < 32; ++i) {
        CHECK_EQ(word_b(w[i]), 3u);
    }
    rpbb_mod_set(&m, (rpbb_duty_t){ 1.0f, 0.0f });
    rpbb_mod_fill(&m, w, 32);
    for (int i = 0; i < 32; ++i) {
        CHECK_EQ(word_b(w[i]), 184u);
    }
    /* out-of-range duties are clamped as well */
    rpbb_mod_set(&m, (rpbb_duty_t){ 2.0f, -1.0f });
    rpbb_mod_fill(&m, w, 4);
    CHECK_EQ(word_b(w[1]), 184u);
}

TEST_CASE(pulse_skip_gives_zero_words_and_a_long_skip_precharges)
{
    rpbb_mod_t m;
    running(&m, RPBB_MODE_BUCK);
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.4f, 0.01f });
    uint32_t w[16];
    rpbb_mod_skip(&m, true);
    CHECK(m.skipping);
    rpbb_mod_fill(&m, w, 16);
    for (int i = 0; i < 16; ++i) {
        CHECK_EQ(w[i], 0u);
    }
    /* a short skip resumes at once */
    rpbb_mod_skip(&m, false);
    rpbb_mod_fill(&m, w, 1);
    CHECK(word_a(w[0]) >= 74u && word_a(w[0]) <= 75u);
    /* 400 periods: no precharge; 401 periods: precharge */
    rpbb_mod_skip(&m, true);
    for (int i = 0; i < 25; ++i) {
        rpbb_mod_fill(&m, w, 16);
    }
    CHECK_EQ(m.skipped, 400u);
    rpbb_mod_skip(&m, false);
    rpbb_mod_fill(&m, w, 1);
    CHECK(w[0] != 0u);
    rpbb_mod_skip(&m, true);
    for (int i = 0; i < 25; ++i) {
        rpbb_mod_fill(&m, w, 16);
    }
    rpbb_mod_fill(&m, w, 1);
    CHECK_EQ(m.skipped, 401u);
    rpbb_mod_skip(&m, false);
    rpbb_mod_fill(&m, w, 11);
    for (int i = 0; i < 10; ++i) {
        CHECK_EQ(w[i], 0u);
    }
    CHECK(w[10] != 0u);
    /* stop clears the skip */
    rpbb_mod_skip(&m, true);
    rpbb_mod_stop(&m);
    CHECK(!m.skipping);
}

TEST_CASE(a_start_restarts_residue_and_refresh_phase)
{
    rpbb_mod_t m;
    running(&m, RPBB_MODE_BUCK);
    rpbb_mod_set(&m, (rpbb_duty_t){ 0.3f, 0.0f });
    uint32_t w[16];
    rpbb_mod_fill(&m, w, 5);
    rpbb_mod_stop(&m);
    rpbb_mod_start(&m);
    CHECK_EQ(m.a_res, 0u);
    CHECK_EQ(m.refresh_phase, 0);
    rpbb_mod_fill(&m, w, 11);
    CHECK_EQ(w[9], 0u);
    CHECK_EQ(word_b(w[10]), 187u - 15u);
}

int main(void)
{
    RUN(pwm_timing_constants);
    RUN(defaults);
    RUN(select_at_each_threshold_and_one_mv_either_side);
    RUN(select_jumps_over_buck_boost_and_keeps_the_mode_at_vin_0);
    RUN(applied_vl_equals_the_demand_in_every_mode);
    RUN(no_vl_step_across_a_mode_change);
    RUN(every_mode_reaches_its_whole_hysteresis_band);
    RUN(every_mode_holds_both_signs_of_vl_over_its_band);
    RUN(steady_state_ratio_and_duty_formulas);
    RUN(map_clamps_and_floors_small_voltages);
    RUN(word_layout_and_status_bits);
    RUN(off_gives_zero_words_and_precharge_holds_both_legs_low);
    RUN(refresh_pulse_every_8th_period_on_the_passive_leg);
    RUN(sigma_delta_mean_error_under_1_1024_count);
    RUN(active_leg_held_inside_the_minimum_pulse);
    RUN(pulse_skip_gives_zero_words_and_a_long_skip_precharges);
    RUN(a_start_restarts_residue_and_refresh_phase);
    return test_summary("rpbb_mod");
}
