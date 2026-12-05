/**
 * @file test_rpbb_fault.c
 * @brief The rpbb fault policy (firmware/rpbb/core/rpbb_fault.c).
 *
 * Under test: the start state after every reset cause; every fault at
 * its threshold (no fault) and 1mV, 1mA or 0.1C past it (fault), each
 * ending with both converters off and the first cause kept; trip lines
 * ignored until armed (MCP4728 code 0 at power-up); the braking OVP stop
 * of one converter, its resume at 112.7% and the other converter
 * running on; no way from a latch to switching without a release; the
 * release conditions; STATUS bits clear on read and set again while the
 * cause persists; the heartbeat timeout at 1ms across the 2^32us wrap;
 * an open NTC (below -30.0C) refusing the start of its converter and
 * latching a running one; the DAC read-back cause raised from outside.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_fault.h"

/** @brief Both converters running at 5V, 1A, all good. */
static rpbb_fault_in_t good(void)
{
    rpbb_fault_in_t in;
    memset(&in, 0, sizeof in);
    for (unsigned k = 0; k < RPBB_CONVERTERS; ++k) {
        in.c[k].enabled = true;
        in.c[k].trips_armed = true;
        in.c[k].vpre_mv = 5000;
        in.c[k].target_mv = 5000;
        in.c[k].il_ma = 1000;
        in.c[k].temp_dc = 400;
    }
    in.vin_mv = 12000;
    in.adc_ok = true;
    in.model_ok = true;
    return in;
}

/** @brief Both converters stopped by the latch. */
static int both_off(const rpbb_fault_t *f)
{
    return !rpbb_fault_may_switch(f, 0) && !rpbb_fault_may_switch(f, 1);
}

/** @brief A fresh state, one good tick. */
static void fresh(rpbb_fault_t *f)
{
    rpbb_fault_init(f, RPBB_RESET_POWER_ON);
    const rpbb_fault_in_t in = good();
    rpbb_fault_step(f, &in);
}

/**
 * @brief Run @p ok, expect no fault; run @p bad, expect @p cause on
 *        converter @p conv with both converters off.
 * @param name  label for a failure
 * @param ok    inputs at the threshold
 * @param bad   inputs past it
 * @param cause expected cause
 * @param conv  expected converter, 0xFF for the board
 */
static void threshold(const char *name, const rpbb_fault_in_t *ok,
                      const rpbb_fault_in_t *bad, rpbb_fault_cause_t cause,
                      uint8_t conv)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_step(&f, ok);
    if (f.latched) {
        printf("      %s: latched at the threshold\n", name);
    }
    CHECK(!f.latched);
    CHECK(rpbb_fault_may_switch(&f, 0) && rpbb_fault_may_switch(&f, 1));
    rpbb_fault_step(&f, bad);
    if (!f.latched || f.cause != cause) {
        printf("      %s: latched %d cause %d\n", name, f.latched, f.cause);
    }
    CHECK(f.latched);
    CHECK_EQ(f.cause, cause);
    CHECK_EQ(f.cause_conv, conv);
    CHECK(both_off(&f));
    CHECK(rpbb_fault_take_latch(&f));
    CHECK(!rpbb_fault_take_latch(&f));
}

TEST_CASE(start_state_after_every_reset_is_off)
{
    static const rpbb_reset_t causes[] = { RPBB_RESET_POWER_ON,
                                           RPBB_RESET_WATCHDOG,
                                           RPBB_RESET_BROWN_OUT,
                                           RPBB_RESET_OTHER };
    for (size_t i = 0; i < sizeof causes / sizeof causes[0]; ++i) {
        CHECK(!rpbb_fault_start_oe(causes[i]));
        rpbb_fault_t f;
        rpbb_fault_init(&f, causes[i]);
        CHECK_EQ(f.reset_cause, causes[i]);
        CHECK(!f.latched);
        CHECK_EQ(f.cause, RPBB_FAULT_NONE);
        CHECK_EQ(f.status[0], 0);
        CHECK_EQ(f.status[1], 0);
        /* no start before the first tick of measurements */
        CHECK(!rpbb_fault_release(&f, 0));
    }
}

TEST_CASE(input_thresholds)
{
    rpbb_fault_in_t ok = good();
    rpbb_fault_in_t bad = good();
    ok.vin_mv = 22500;
    bad.vin_mv = 22501;
    threshold("VIN OV", &ok, &bad, RPBB_FAULT_VIN_OV, 0xFF);
    ok.vin_mv = 4400;
    bad.vin_mv = 4399;
    threshold("VIN UV", &ok, &bad, RPBB_FAULT_VIN_UV, 0xFF);
    ok = good();
    bad = good();
    bad.adc_ok = false;
    threshold("ADC", &ok, &bad, RPBB_FAULT_ADC, 0xFF);
    bad = good();
    bad.model_ok = false;
    threshold("model", &ok, &bad, RPBB_FAULT_MODEL, 0xFF);
}

TEST_CASE(undervoltage_counts_only_while_enabled_overvoltage_always)
{
    rpbb_fault_t f;
    rpbb_fault_init(&f, RPBB_RESET_POWER_ON);
    rpbb_fault_in_t in = good();
    in.c[0].enabled = false;
    in.c[1].enabled = false;
    in.vin_mv = 3000;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    in.vin_mv = 22501;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_VIN_OV);
}

TEST_CASE(converter_thresholds_on_each_converter)
{
    for (uint8_t k = 0; k < RPBB_CONVERTERS; ++k) {
        rpbb_fault_in_t ok = good();
        rpbb_fault_in_t bad = good();
        /* OVP, demand not at its lower clamp: 115% of 10V = 11.5V */
        ok.c[k].target_mv = bad.c[k].target_mv = 10000;
        ok.c[k].vpre_mv = 11500;
        bad.c[k].vpre_mv = 11501;
        threshold("OVP", &ok, &bad, RPBB_FAULT_OVP, k);
        /* the 1.0V floor under a small target */
        ok = good();
        bad = good();
        ok.c[k].target_mv = bad.c[k].target_mv = 100;
        ok.c[k].vpre_mv = 1000;
        bad.c[k].vpre_mv = 1001;
        threshold("OVP floor", &ok, &bad, RPBB_FAULT_OVP, k);
        /* SCP: 0.8V with the demand at its upper clamp after soft start */
        ok = good();
        bad = good();
        ok.c[k].at_max = bad.c[k].at_max = true;
        ok.c[k].vpre_mv = 800;
        bad.c[k].vpre_mv = 799;
        threshold("SCP", &ok, &bad, RPBB_FAULT_SCP, k);
        /* reverse current */
        ok = good();
        bad = good();
        ok.c[k].il_ma = -1500;
        bad.c[k].il_ma = -1501;
        threshold("reverse", &ok, &bad, RPBB_FAULT_REVERSE, k);
        /* stage temperature 110.0C */
        ok = good();
        bad = good();
        ok.c[k].temp_dc = 1100;
        bad.c[k].temp_dc = 1101;
        threshold("OTP", &ok, &bad, RPBB_FAULT_OTP, k);
        /* trip lines */
        ok = good();
        bad = good();
        bad.c[k].trip_i = true;
        threshold("TRIP_I", &ok, &bad, RPBB_FAULT_TRIP_I, k);
        bad = good();
        bad.c[k].trip_v = true;
        threshold("TRIP_V", &ok, &bad, RPBB_FAULT_TRIP_V, k);
    }
}

TEST_CASE(scp_waits_for_the_end_of_soft_start_and_the_upper_clamp)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].vpre_mv = 0;
    in.c[0].at_max = true;
    in.c[0].soft_start = true;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    in.c[0].soft_start = false;
    in.c[0].at_max = false;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    in.c[0].at_max = true;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_SCP);
}

TEST_CASE(trip_lines_count_only_when_armed_and_enabled)
{
    /* MCP4728 code 0 at power-up holds both trip lines high */
    rpbb_fault_t f;
    rpbb_fault_init(&f, RPBB_RESET_POWER_ON);
    rpbb_fault_in_t in = good();
    for (unsigned k = 0; k < RPBB_CONVERTERS; ++k) {
        in.c[k].trip_i = true;
        in.c[k].trip_v = true;
        in.c[k].trips_armed = false;
    }
    for (int i = 0; i < 100; ++i) {
        rpbb_fault_step(&f, &in);
    }
    CHECK(!f.latched);
    in.c[1].trips_armed = true;
    in.c[1].enabled = false;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    in.c[1].enabled = true;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_TRIP_I);
    CHECK_EQ(f.cause_conv, 1);
}

TEST_CASE(first_cause_is_kept_and_raise_from_outside)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[1].temp_dc = 1200;
    in.vin_mv = 23000;
    rpbb_fault_step(&f, &in);
    CHECK_EQ(f.cause, RPBB_FAULT_VIN_OV);
    in.vin_mv = 12000;
    rpbb_fault_step(&f, &in);
    CHECK_EQ(f.cause, RPBB_FAULT_VIN_OV);
    rpbb_fault_raise(&f, RPBB_FAULT_HEARTBEAT, 0xFF);
    CHECK_EQ(f.cause, RPBB_FAULT_VIN_OV);
    fresh(&f);
    rpbb_fault_raise(&f, RPBB_FAULT_HEARTBEAT, 0xFF);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_HEARTBEAT);
    CHECK(both_off(&f));
    CHECK(!rpbb_fault_may_switch(&f, 2));
}

TEST_CASE(braking_ovp_stops_one_converter_and_resumes_at_112_7_pct)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].target_mv = 10000;
    in.c[0].at_min = true; /* demand at 0A: energy from the load */
    in.c[0].vpre_mv = 11500;
    rpbb_fault_step(&f, &in);
    CHECK(rpbb_fault_may_switch(&f, 0));
    in.c[0].vpre_mv = 11501;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    CHECK(!rpbb_fault_may_switch(&f, 0));
    CHECK(rpbb_fault_may_switch(&f, 1));
    CHECK(f.status[0] & RPBB_STATUS_OVP);
    CHECK_EQ(f.status[1] & RPBB_STATUS_OVP, 0);
    /* still stopped up to 112.7%, also far above 115% */
    in.c[0].vpre_mv = 14000;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    in.c[0].vpre_mv = 11270;
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_may_switch(&f, 0));
    in.c[0].vpre_mv = 11269;
    rpbb_fault_step(&f, &in);
    CHECK(rpbb_fault_may_switch(&f, 0));
    CHECK(!f.latched);
    /* the same overvoltage with the demand off its lower clamp latches */
    in.c[0].at_min = false;
    in.c[0].vpre_mv = 11501;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_OVP);
    CHECK(both_off(&f));
}

TEST_CASE(a_latch_cause_wins_over_the_braking_exception)
{
    /* braking OVP and reverse current in one tick: the latch wins */
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].at_min = true;
    in.c[0].vpre_mv = 6000;
    in.c[0].il_ma = -1501;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_REVERSE);
    CHECK(both_off(&f));
    /* and during a braking stop already in force */
    fresh(&f);
    in = good();
    in.c[0].at_min = true;
    in.c[0].vpre_mv = 6000;
    rpbb_fault_step(&f, &in);
    CHECK(f.ovp_stop[0]);
    CHECK(!f.latched);
    in.c[0].il_ma = -1501;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_REVERSE);
}

TEST_CASE(a_trip_during_a_braking_stop_latches)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].at_min = true;
    in.c[0].vpre_mv = 6000;
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_may_switch(&f, 0));
    in.c[0].trip_v = true;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_TRIP_V);
    /* the latch clears the braking stop: release starts clean */
    CHECK(!f.ovp_stop[0]);
}

TEST_CASE(no_way_from_a_latch_to_switching_without_a_release)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].il_ma = -2000;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    in = good();
    for (int i = 0; i < 100000; ++i) {
        rpbb_fault_step(&f, &in);
    }
    CHECK(f.latched);
    CHECK(both_off(&f));
    /* the host writes OE = 1 on converter 1 */
    CHECK(rpbb_fault_release(&f, 1));
    CHECK(!f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_NONE);
    CHECK(rpbb_fault_may_switch(&f, 1));
    CHECK(!rpbb_fault_take_latch(&f));
    CHECK(!rpbb_fault_release(&f, 2));
}

TEST_CASE(a_heartbeat_or_model_fault_releases_only_by_reset)
{
    static const rpbb_fault_cause_t causes[] = { RPBB_FAULT_HEARTBEAT,
                                                 RPBB_FAULT_MODEL };
    for (size_t i = 0; i < 2; ++i) {
        rpbb_fault_t f;
        fresh(&f);
        rpbb_fault_raise(&f, causes[i], 0xFF);
        const rpbb_fault_in_t in = good();
        for (int n = 0; n < 1000; ++n) {
            rpbb_fault_step(&f, &in);
        }
        CHECK(!rpbb_fault_release(&f, 0));
        CHECK(!rpbb_fault_release(&f, 1));
        CHECK(f.latched);
        CHECK(both_off(&f));
        /* a reset clears it */
        rpbb_fault_init(&f, RPBB_RESET_WATCHDOG);
        rpbb_fault_step(&f, &in);
        CHECK(rpbb_fault_release(&f, 0));
    }
    /* also when it comes after another latch: the first cause is kept,
     * the release still needs a reset */
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_raise(&f, RPBB_FAULT_OTP, 0);
    rpbb_fault_raise(&f, RPBB_FAULT_HEARTBEAT, 0xFF);
    CHECK_EQ(f.cause, RPBB_FAULT_OTP);
    const rpbb_fault_in_t in = good();
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_release(&f, 0));
    /* a model check failing inside a step is the same */
    fresh(&f);
    rpbb_fault_in_t bad = good();
    bad.model_ok = false;
    rpbb_fault_step(&f, &bad);
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_release(&f, 0));
}

TEST_CASE(release_needs_every_cause_gone)
{
    static const struct {
        const char *name;
        int32_t vin, temp;
        bool adc, model;
        bool allowed;
    } rows[] = {
        { "good", 12000, 400, true, true, true },
        { "VIN 4.599V", 4599, 400, true, true, false },
        { "VIN 4.600V", 4600, 400, true, true, true },
        { "VIN 21.601V", 21601, 400, true, true, false },
        { "VIN 21.600V", 21600, 400, true, true, true },
        { "NTC 90.1C", 12000, 901, true, true, false },
        { "NTC 90.0C", 12000, 900, true, true, true },
        { "ADC", 12000, 400, false, true, false },
        { "model", 12000, 400, true, false, false },
    };
    for (size_t i = 0; i < sizeof rows / sizeof rows[0]; ++i) {
        rpbb_fault_t f;
        fresh(&f);
        rpbb_fault_raise(&f, RPBB_FAULT_OTP, 0);
        rpbb_fault_in_t in = good();
        in.c[0].enabled = false;
        in.c[1].enabled = false;
        in.vin_mv = rows[i].vin;
        in.c[1].temp_dc = rows[i].temp;
        in.adc_ok = rows[i].adc;
        in.model_ok = rows[i].model;
        f.last = in; /* the tick's inputs, without its own new latch */
        const bool got = rpbb_fault_release(&f, 0);
        if (got != rows[i].allowed) {
            printf("      %s: release %d\n", rows[i].name, got);
        }
        CHECK_EQ(got, rows[i].allowed);
        CHECK_EQ(f.latched, !rows[i].allowed);
    }
}

TEST_CASE(release_waits_for_the_output_to_leave_overvoltage)
{
    /* OVP latch at a 10V target: no release while VOUT_PRE is above
     * 11.5V, release at 11.5V */
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].target_mv = 10000;
    in.c[0].vpre_mv = 14000;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK_EQ(f.cause, RPBB_FAULT_OVP);
    in.c[0].enabled = false;
    in.c[1].enabled = false;
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_release(&f, 0));
    CHECK(f.latched);
    in.c[0].vpre_mv = 11501;
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_release(&f, 0));
    in.c[0].vpre_mv = 11500;
    rpbb_fault_step(&f, &in);
    CHECK(rpbb_fault_release(&f, 0));
    CHECK(!f.latched);
}

TEST_CASE(release_keeps_a_braking_stop_above_its_resume_level)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].target_mv = 10000;
    in.c[0].at_min = true;
    in.c[0].vpre_mv = 12000;
    rpbb_fault_step(&f, &in);
    CHECK(f.ovp_stop[0]);
    /* a host OE write at 11.27V does not end the stop */
    in.c[0].vpre_mv = 11270;
    rpbb_fault_step(&f, &in);
    CHECK(!rpbb_fault_release(&f, 0));
    CHECK(f.ovp_stop[0]);
    CHECK(!rpbb_fault_may_switch(&f, 0));
    /* below 112.7% the stop ends on its own */
    in.c[0].vpre_mv = 11269;
    rpbb_fault_step(&f, &in);
    CHECK(!f.ovp_stop[0]);
    CHECK(rpbb_fault_release(&f, 0));
    CHECK(rpbb_fault_may_switch(&f, 0));
}

TEST_CASE(status_bits_clear_on_read_and_return_while_present)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_in_t in = good();
    in.c[0].limiting = true;
    rpbb_fault_step(&f, &in);
    CHECK_EQ(rpbb_fault_take_status(&f, 0), RPBB_STATUS_OCP);
    /* still limiting: set again at once */
    CHECK_EQ(rpbb_fault_take_status(&f, 0), RPBB_STATUS_OCP);
    in.c[0].limiting = false;
    rpbb_fault_step(&f, &in);
    /* gone, but the event stays until read once */
    CHECK_EQ(rpbb_fault_take_status(&f, 0), RPBB_STATUS_OCP);
    CHECK_EQ(rpbb_fault_take_status(&f, 0), 0);
    CHECK_EQ(rpbb_fault_take_status(&f, 1), 0);
    /* SCP latches and sets its bit on its converter only */
    in.c[1].at_max = true;
    in.c[1].vpre_mv = 100;
    rpbb_fault_step(&f, &in);
    CHECK(f.latched);
    CHECK(rpbb_fault_take_status(&f, 1) & RPBB_STATUS_SCP);
    CHECK_EQ(rpbb_fault_take_status(&f, 0), 0);
    /* TSD while latched and off: present while the NTC is hot */
    in = good();
    in.c[0].temp_dc = 1150;
    rpbb_fault_step(&f, &in);
    CHECK_EQ(rpbb_fault_take_status(&f, 0), RPBB_STATUS_TSD);
    CHECK_EQ(rpbb_fault_take_status(&f, 0), RPBB_STATUS_TSD);
    CHECK_EQ(rpbb_fault_take_status(&f, 5), 0);
}

TEST_CASE(heartbeat_timeout_at_1ms_across_the_wrap)
{
    rpbb_hb_t hb;
    const uint32_t t0 = UINT32_MAX - 400u;
    rpbb_hb_init(&hb, t0, 7);
    CHECK(rpbb_hb_check(&hb, t0 + 999u, 7));
    CHECK(!rpbb_hb_check(&hb, t0 + 1000u, 7));
    /* lost stays lost: a heartbeat loss is a latched fault */
    CHECK(!rpbb_hb_check(&hb, t0 + 1001u, 8));
    rpbb_hb_init(&hb, t0, 7);
    /* advancing every 10us across the wrap for 10ms */
    uint32_t n = 7;
    for (uint32_t t = 10; t <= 10000u; t += 10u) {
        CHECK(rpbb_hb_check(&hb, t0 + t, ++n));
    }
    /* a stall of 999us is fine, 1000us is not */
    const uint32_t ts = t0 + 10000u;
    CHECK(rpbb_hb_check(&hb, ts + 999u, n));
    CHECK(rpbb_hb_check(&hb, ts + 1000u, ++n));
    CHECK(!rpbb_hb_check(&hb, ts + 2000u, n));
}

TEST_CASE(open_ntc_refuses_start_and_latches_a_running_converter)
{
    /* -30.0C is not open, -30.1C is */
    rpbb_fault_in_t ok = good();
    rpbb_fault_in_t bad = good();
    ok.c[1].temp_dc = -300;
    bad.c[1].temp_dc = -301;
    threshold("NTC2 open", &ok, &bad, RPBB_FAULT_NTC, 1);
    /* an open sensor reads -40.0C */
    bad = good();
    bad.c[0].temp_dc = -400;
    threshold("NTC1 open", &ok, &bad, RPBB_FAULT_NTC, 0);

    /* off: no latch, but no start of that converter; the other starts */
    rpbb_fault_t f;
    rpbb_fault_init(&f, RPBB_RESET_POWER_ON);
    rpbb_fault_in_t in = good();
    in.c[0].enabled = false;
    in.c[1].enabled = false;
    in.c[0].temp_dc = -400;
    rpbb_fault_step(&f, &in);
    CHECK(!f.latched);
    CHECK(!rpbb_fault_release(&f, 0));
    CHECK(rpbb_fault_release(&f, 1));
    in.c[0].temp_dc = -300;
    rpbb_fault_step(&f, &in);
    CHECK(rpbb_fault_release(&f, 0));
}

TEST_CASE(dac_cause_latches_from_outside_and_releases_by_host)
{
    rpbb_fault_t f;
    fresh(&f);
    rpbb_fault_raise(&f, RPBB_FAULT_DAC, 1);
    CHECK(f.latched);
    CHECK(!f.reset_only);
    CHECK_EQ(f.cause, RPBB_FAULT_DAC);
    CHECK_EQ(f.cause_conv, 1);
    CHECK(both_off(&f));
    CHECK(rpbb_fault_take_latch(&f));
    const rpbb_fault_in_t in = good();
    rpbb_fault_step(&f, &in);
    CHECK(rpbb_fault_release(&f, 1));
    CHECK(!f.latched);
}

int main(void)
{
    RUN(start_state_after_every_reset_is_off);
    RUN(input_thresholds);
    RUN(undervoltage_counts_only_while_enabled_overvoltage_always);
    RUN(converter_thresholds_on_each_converter);
    RUN(scp_waits_for_the_end_of_soft_start_and_the_upper_clamp);
    RUN(trip_lines_count_only_when_armed_and_enabled);
    RUN(first_cause_is_kept_and_raise_from_outside);
    RUN(braking_ovp_stops_one_converter_and_resumes_at_112_7_pct);
    RUN(a_latch_cause_wins_over_the_braking_exception);
    RUN(a_trip_during_a_braking_stop_latches);
    RUN(no_way_from_a_latch_to_switching_without_a_release);
    RUN(a_heartbeat_or_model_fault_releases_only_by_reset);
    RUN(release_needs_every_cause_gone);
    RUN(release_waits_for_the_output_to_leave_overvoltage);
    RUN(release_keeps_a_braking_stop_above_its_resume_level);
    RUN(status_bits_clear_on_read_and_return_while_present);
    RUN(heartbeat_timeout_at_1ms_across_the_wrap);
    RUN(open_ntc_refuses_start_and_latches_a_running_converter);
    RUN(dac_cause_latches_from_outside_and_releases_by_host);
    return test_summary("rpbb_fault");
}
