/**
 * @file
 * @brief The bench model: the fixed-point wire form of bench_state, and a
 *         simulator that declares its output as simulated.
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "greatest.h"

#include "bench_state.h"
#include "link_pages_bench.h"
#include "telemetry_sim.h"

/* ----------------------------------------------------------- the wire form */

/* Every field through the fixed-point form and back.  A scale that disagrees
 * with the wire is a wrong reading rather than a crash. */
TEST_CASE(every_field_survives_the_round_trip)
{
    bench_state_t in;
    memset(&in, 0, sizeof(in));
    in.voltage     = 24.31f;
    in.current     = 68.14f;
    in.power       = 1656.0f;
    in.rpm         = 13581.0f;
    in.temp_esc    = 46.3f;
    in.temp_motor  = 58.9f;
    in.charge_mah  = 1843.0f;
    in.energy_wh   = 44.7f;
    in.voltage_min = 20.71f;
    in.current_max = 71.0f;
    in.power_max   = 1701.0f;
    in.rpm_max     = 13900.0f;
    in.flags       = LINK_BN_VOLTAGE_OK | LINK_BN_SIMULATED;

    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&in, regs);

    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);

    CHECK_NEAR(out.voltage,     in.voltage,     0.01f);
    CHECK_NEAR(out.current,     in.current,     0.01f);
    CHECK_NEAR(out.power,       in.power,       1.0f);
    CHECK_NEAR(out.rpm,         in.rpm,         1.0f);
    CHECK_NEAR(out.temp_esc,    in.temp_esc,    0.1f);
    CHECK_NEAR(out.temp_motor,  in.temp_motor,  0.1f);
    CHECK_NEAR(out.charge_mah,  in.charge_mah,  1.0f);
    CHECK_NEAR(out.energy_wh,   in.energy_wh,   0.1f);
    CHECK_NEAR(out.voltage_min, in.voltage_min, 0.01f);
    CHECK_NEAR(out.current_max, in.current_max, 0.01f);
    CHECK_EQ(out.flags, in.flags);
    CHECK(out.valid);
}

/* Temperature is the only signed field, and a cold bench is a real reading. */
TEST_CASE(temperature_survives_going_below_zero)
{
    bench_state_t in;
    memset(&in, 0, sizeof(in));
    in.temp_esc   = -12.4f;
    in.temp_motor = -0.1f;

    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&in, regs);
    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);

    CHECK_NEAR(out.temp_esc, -12.4f, 0.1f);
    CHECK_NEAR(out.temp_motor, -0.1f, 0.1f);
}

/* A value past what 16 bits hold clamps rather than wraps: 700A wrapped
 * would read as about 44A. */
TEST_CASE(an_out_of_range_value_clamps_rather_than_wraps)
{
    bench_state_t in;
    memset(&in, 0, sizeof(in));
    in.voltage = 900.0f;      /* past 655.35V */
    in.current = 700.0f;      /* past 655.35A */
    in.temp_esc = 5000.0f;    /* past 3276.7C */
    in.rpm = -50.0f;

    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&in, regs);
    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);

    CHECK(out.voltage > 600.0f);
    CHECK(out.current > 600.0f);
    CHECK(out.temp_esc > 3000.0f);
    CHECK_FEQ(out.rpm, 0.0f);
}

/*
 * A short read fills what arrived and leaves the rest alone, so a host that
 * polls four registers at 20Hz and the whole page once a second gets a
 * coherent state either way.
 */
TEST_CASE(a_partial_page_leaves_the_rest_alone)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.rpm_max = 9999.0f;
    b.energy_wh = 12.5f;

    const uint16_t live[4] = { 2431, 6814, 1656, 13581 };
    bench_state_from_regs(&b, live, LINK_BN_VOLTAGE_CV, 4);

    CHECK_NEAR(b.voltage, 24.31f, 0.01f);
    CHECK_NEAR(b.rpm, 13581.0f, 1.0f);
    CHECK_FEQ(b.rpm_max, 9999.0f);      /* untouched */
    CHECK_NEAR(b.energy_wh, 12.5f, 0.01f);
}

/* The sag floor resets to the reading, not to zero -- a floor of zero volts
 * would read as a pack that had collapsed. */
TEST_CASE(resetting_peaks_does_not_invent_a_collapsed_pack)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.voltage = 24.0f; b.voltage_min = 19.0f;
    b.current = 3.0f;  b.current_max = 70.0f;

    bench_state_reset_peaks(&b);
    CHECK_FEQ(b.voltage_min, 24.0f);
    CHECK_FEQ(b.current_max, 3.0f);
    CHECK_FEQ(b.voltage, 24.0f);   /* the live reading is not disturbed */
}

/*
 * The case that made this a function rather than four comparisons: a run that
 * starts before any voltage has arrived.
 *
 * The extended-telemetry frames an ESC sends carry voltage a few times a
 * second while the bench samples at fifty, so the reset that opens a run
 * usually happens with the field still empty.  A floor seeded from that empty
 * field is zero, and no real reading is ever below it, so the whole run
 * reports a pack that collapsed to nothing.
 */
TEST_CASE(a_run_that_starts_before_the_first_voltage_still_finds_its_floor)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));

    /* Armed, and nothing has answered yet. */
    bench_state_reset_peaks(&b);
    CHECK(!b.sag_seeded);
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.voltage_min, 0.0f);   /* still nothing to say */

    /* The first voltage arrives.  It is the floor, not a reading above it. */
    b.voltage = 24.0f;
    b.flags  |= (uint16_t)LINK_BN_VOLTAGE_OK;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.voltage_min, 24.0f);
    CHECK(b.sag_seeded);

    /* And it sags from there. */
    b.voltage = 21.5f;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.voltage_min, 21.5f);

    b.voltage = 23.0f;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.voltage_min, 21.5f);   /* a recovery is not a new floor */
}

/*
 * A field with no valid bit is not a measurement of zero.  Tracking one would
 * put a current peak of zero beside a sag floor of zero and call both of them
 * results.
 */
TEST_CASE(peaks_ignore_the_fields_nothing_answered_for)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.voltage = 24.0f;
    b.flags   = (uint16_t)LINK_BN_VOLTAGE_OK;
    bench_state_reset_peaks(&b);

    /* Current never answered, so its peak stays where the reset left it even
     * though the live field reads high. */
    b.current = 55.0f;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.current_max, 0.0f);

    b.flags |= (uint16_t)LINK_BN_CURRENT_OK;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.current_max, 55.0f);

    /* And the voltage floor was a measurement from the start, because the
     * reset happened with a valid reading in hand. */
    CHECK_FEQ(b.voltage_min, 24.0f);

    /*
     * Power and speed carry no valid bit of their own.  Power is a product
     * that stays at zero unless both halves arrived, and speed is empty when
     * no reply carried one, so a zero cannot raise either peak.
     */
    b.power = 1320.0f;
    b.rpm   = 24500.0f;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.power_max, 1320.0f);
    CHECK_FEQ(b.rpm_max, 24500.0f);

    b.power = 900.0f;
    b.rpm   = 10000.0f;
    bench_state_track_peaks(&b);
    CHECK_FEQ(b.power_max, 1320.0f);   /* a peak is not the live reading */
    CHECK_FEQ(b.rpm_max, 24500.0f);

    bench_state_track_peaks(NULL);    /* refused rather than dereferenced */
}

/* ------------------------------------------------------------ the simulator */

/* Every value the simulator produces carries LINK_BN_SIMULATED. */
TEST_CASE(the_simulator_flags_everything_it_produces)
{
    telemetry_sim_t s;
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    telemetry_sim_init(&s, NULL);
    telemetry_sim_step(&s, 50.0f, 0.05f, &b);

    CHECK(b.flags & LINK_BN_SIMULATED);
    CHECK(bench_state_simulated(&b));

    /* And it survives the wire, so a remote fake declares itself too. */
    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&b, regs);
    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);
    CHECK(bench_state_simulated(&out));
}

/*
 * Three behaviours of the model: the bus sags under load, current grows
 * faster than throttle, and rpm (revolutions per minute) lags a throttle
 * step.
 */
TEST_CASE(the_model_sags_under_load)
{
    telemetry_sim_t s;
    bench_state_t idle, loaded;
    memset(&idle, 0, sizeof(idle));
    memset(&loaded, 0, sizeof(loaded));

    telemetry_sim_init(&s, NULL);
    telemetry_sim_step(&s, 0.0f, 0.05f, &idle);
    const float open_v = idle.voltage;

    telemetry_sim_init(&s, NULL);
    for (int i = 0; i < 40; ++i) {
        telemetry_sim_step(&s, 100.0f, 0.05f, &loaded);
    }
    CHECK(loaded.voltage < open_v - 1.0f);
    CHECK(loaded.current > 40.0f);
}

TEST_CASE(current_grows_faster_than_throttle)
{
    telemetry_sim_t a, b;
    bench_state_t half, full;
    memset(&half, 0, sizeof(half));
    memset(&full, 0, sizeof(full));

    telemetry_sim_init(&a, NULL);
    telemetry_sim_step(&a, 50.0f, 0.05f, &half);
    telemetry_sim_init(&b, NULL);
    telemetry_sim_step(&b, 100.0f, 0.05f, &full);

    /* Doubling the throttle must more than double the current. */
    CHECK(full.current > half.current * 2.5f);
}

TEST_CASE(rpm_lags_a_step_rather_than_following_it)
{
    telemetry_sim_t s;
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    telemetry_sim_init(&s, NULL);

    telemetry_sim_step(&s, 100.0f, 0.02f, &b);
    const float first = b.rpm;
    for (int i = 0; i < 100; ++i) {
        telemetry_sim_step(&s, 100.0f, 0.02f, &b);
    }
    CHECK(first < b.rpm * 0.3f);   /* nowhere near, one tick in */
    CHECK(b.rpm > 8000.0f);        /* and it does get there */
}

/* The peaks are accumulated by whoever produces the numbers, so the seam
 * behaves the same from either side. */
TEST_CASE(the_simulator_accumulates_peaks_like_the_coprocessor_would)
{
    telemetry_sim_t s;
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    telemetry_sim_init(&s, NULL);

    for (int i = 0; i < 40; ++i) { telemetry_sim_step(&s, 100.0f, 0.05f, &b); }
    const float peak_a = b.current_max;
    const float sag_v  = b.voltage_min;
    CHECK(peak_a > 40.0f);

    /*
     * The sag is compared after the load comes off.  Under load the floor
     * equals the present reading, so sag_v < voltage holds only afterwards.
     */
    for (int i = 0; i < 40; ++i) { telemetry_sim_step(&s, 0.0f, 0.05f, &b); }
    CHECK(b.current < 5.0f);
    CHECK(sag_v < b.voltage);          /* lower than the present reading */
    CHECK_FEQ(b.current_max, peak_a);   /* and both are held */
    CHECK_FEQ(b.voltage_min, sag_v);
}

TEST_CASE(charge_and_energy_only_accumulate)
{
    telemetry_sim_t s;
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    telemetry_sim_init(&s, NULL);

    float last_mah = 0.0f, last_wh = 0.0f;
    for (int i = 0; i < 200; ++i) {
        telemetry_sim_step(&s, (i % 2) ? 80.0f : 10.0f, 0.05f, &b);
        CHECK(b.charge_mah >= last_mah);
        CHECK(b.energy_wh >= last_wh);
        last_mah = b.charge_mah;
        last_wh  = b.energy_wh;
    }
    CHECK(last_mah > 0.0f);
}

/* ------------------------------------------- the run's charge and energy */

static bench_state_t measured(float v, float a, uint16_t flags)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.voltage = v;
    b.current = a;
    b.power   = v * a;
    b.flags   = flags;
    return b;
}

TEST_CASE(charge_and_energy_count_what_was_measured_while_driving)
{
    bench_totals_t t;
    bench_totals_reset(&t);
    const bench_state_t b = measured(16.0f, 36.0f,
                                     LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    for (int i = 0; i < 100; ++i) {          /* 100s at 36A and 576W */
        bench_totals_count(&t, &b, 1.0f, true);
    }
    CHECK_NEAR(t.mah, 1000.0f, 0.5f);
    CHECK_NEAR(t.wh, 16.0f, 0.01f);
    CHECK_EQ(t.counted, BENCH_COUNTED_CHARGE | BENCH_COUNTED_ENERGY);
}

TEST_CASE(nothing_is_counted_while_disarmed_or_unmeasured)
{
    bench_totals_t t;
    bench_totals_reset(&t);
    bench_state_t b = measured(16.0f, 36.0f,
                               LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    bench_totals_count(&t, &b, 1.0f, false);
    CHECK_FEQ(t.mah, 0.0f);
    CHECK_EQ(t.counted, 0u);

    /* A voltage with no current counts neither; a current with no voltage
     * counts charge and not energy. */
    b = measured(16.0f, 36.0f, LINK_BN_VOLTAGE_OK);
    bench_totals_count(&t, &b, 1.0f, true);
    CHECK_FEQ(t.mah, 0.0f);
    CHECK_EQ(t.counted, 0u);
    b = measured(16.0f, 36.0f, LINK_BN_CURRENT_OK);
    bench_totals_count(&t, &b, 1.0f, true);
    CHECK_NEAR(t.mah, 10.0f, 0.01f);
    CHECK_FEQ(t.wh, 0.0f);
    CHECK_EQ(t.counted, BENCH_COUNTED_CHARGE);
}

TEST_CASE(one_count_runs_through_a_change_of_source)
{
    /*
     * The IOmcu's readings for 10s, the panel's model for 2s while
     * the link is down, then the IOmcu again for 3s.  Each source
     * writes its own charge over the field -- the IOmcu its empty
     * register -- and the count is shown over it every time.  It never goes
     * back, and the model's seconds are in it.
     */
    bench_totals_t t;
    bench_totals_reset(&t);
    float last = 0.0f;
    for (int i = 0; i < 15; ++i) {
        bench_state_t b = measured(16.0f, 36.0f,
                                   LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
        b.charge_mah = (i >= 10 && i < 12) ? 3.0f : 0.0f;  /* each source's own */
        bench_totals_count(&t, &b, 1.0f, true);
        bench_totals_show(&t, &b);
        CHECK(b.charge_mah >= last);
        last = b.charge_mah;
        CHECK_EQ(b.counted, BENCH_COUNTED_CHARGE | BENCH_COUNTED_ENERGY);
    }
    CHECK_NEAR(last, 150.0f, 0.1f);
}

TEST_CASE(the_totals_outlast_the_run_and_reset_at_the_next)
{
    bench_totals_t t;
    bench_totals_reset(&t);
    const bench_state_t b = measured(16.0f, 36.0f,
                                     LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    bench_totals_count(&t, &b, 1.0f, true);
    /* Disarmed, a source that reports nothing at all: the totals stand. */
    bench_state_t empty;
    memset(&empty, 0, sizeof(empty));
    bench_totals_count(&t, &empty, 1.0f, false);
    bench_totals_show(&t, &empty);
    CHECK_NEAR(empty.charge_mah, 10.0f, 0.01f);
    CHECK_EQ(empty.counted, BENCH_COUNTED_CHARGE | BENCH_COUNTED_ENERGY);

    bench_totals_reset(&t);
    bench_totals_show(&t, &empty);
    CHECK_FEQ(empty.charge_mah, 0.0f);
    CHECK_EQ(empty.counted, 0u);
}

TEST_CASE(a_speed_above_65535rpm_loses_its_valid_bit)
{
    /* 90,000rpm does not fit LINK_BN_RPM: the register holds 65535 and
     * LINK_BN_RPM_OK is clear, so the panel has a bound and no reading. */
    bench_state_t in;
    memset(&in, 0, sizeof(in));
    in.rpm     = 90000.0f;
    in.rpm_max = 90000.0f;
    in.flags   = LINK_BN_RPM_OK | LINK_BN_VOLTAGE_OK;
    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&in, regs);
    CHECK_EQ(regs[LINK_BN_RPM], 65535u);
    CHECK_EQ(regs[LINK_BN_RPM_MAX], 65535u);
    CHECK_EQ(regs[LINK_BN_FLAGS],
             (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_RPM_MAX_OVER));
    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);
    CHECK(bench_state_rpm_over(&out));
    CHECK(bench_state_rpm_max_over(&out));

    /* 65,536rpm is the first speed above it; 65,535rpm is a reading. */
    in.rpm = 65536.0f;
    bench_state_to_regs(&in, regs);
    CHECK_EQ(regs[LINK_BN_FLAGS] & LINK_BN_RPM_OK, 0u);
    in.rpm = 65535.0f;
    in.rpm_max = 65534.0f;
    bench_state_to_regs(&in, regs);
    CHECK_EQ(regs[LINK_BN_RPM], 65535u);
    CHECK((regs[LINK_BN_FLAGS] & LINK_BN_RPM_OK) != 0u);
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);
    CHECK(!bench_state_rpm_over(&out));
    CHECK(!bench_state_rpm_max_over(&out));

    /* A speed nothing measured is no bound, whatever the field holds. */
    in.rpm = 90000.0f;
    in.flags = LINK_BN_VOLTAGE_OK;
    bench_state_to_regs(&in, regs);
    CHECK_EQ(regs[LINK_BN_FLAGS] & LINK_BN_RPM_OK, 0u);
    memset(&out, 0, sizeof(out));
    CHECK(!bench_state_rpm_over(&out));
    CHECK(!bench_state_rpm_over(NULL));
    CHECK(!bench_state_rpm_max_over(NULL));
}

/*
 * The peak's register has no valid bit, so a bit of its own (4.40) says
 * 65535 is a bound: a peak of exactly 65,535rpm is a reading, one of
 * 65,536rpm is the bound, both ways round the wire.
 */
TEST_CASE(a_peak_of_exactly_65535rpm_is_a_reading_and_one_above_a_bound)
{
    bench_state_t in;
    memset(&in, 0, sizeof(in));
    in.rpm     = 1000.0f;
    in.flags   = LINK_BN_RPM_OK;
    in.rpm_max = 65535.0f;
    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&in, regs);
    CHECK_EQ(regs[LINK_BN_RPM_MAX], 65535u);
    CHECK_EQ(regs[LINK_BN_FLAGS] & LINK_BN_RPM_MAX_OVER, 0u);
    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);
    CHECK_FEQ(out.rpm_max, 65535.0f);
    CHECK(!bench_state_rpm_max_over(&out));

    in.rpm_max = 65536.0f;
    bench_state_to_regs(&in, regs);
    CHECK_EQ(regs[LINK_BN_RPM_MAX], 65535u);
    CHECK((regs[LINK_BN_FLAGS] & LINK_BN_RPM_MAX_OVER) != 0u);
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);
    CHECK(bench_state_rpm_max_over(&out));

    /* The bit decoded comes back out: the panel's state is the IOmcu's. */
    uint16_t again[LINK_BN_COUNT];
    bench_state_to_regs(&out, again);
    CHECK_EQ(again[LINK_BN_FLAGS], regs[LINK_BN_FLAGS]);
}

/*
 * An IOmcu of 4.39 or older has no bit for the peak: its RPM_MAX of 65535
 * reads as 65,535rpm, and the live speed's bound keeps its own rule.
 */
TEST_CASE(a_4_39_iomcu_peak_of_65535_reads_as_65535rpm)
{
    uint16_t regs[LINK_BN_COUNT];
    memset(regs, 0, sizeof(regs));
    regs[LINK_BN_RPM]     = 65535u;
    regs[LINK_BN_RPM_MAX] = 65535u;
    regs[LINK_BN_FLAGS]   = (uint16_t)LINK_BN_RPM_OK;
    bench_state_t out;
    memset(&out, 0, sizeof(out));
    bench_state_from_regs(&out, regs, 0, LINK_BN_COUNT);
    CHECK(!bench_state_rpm_over(&out));
    CHECK(!bench_state_rpm_max_over(&out));
    CHECK_FEQ(out.rpm_max, 65535.0f);
}

/* A peak reset starts the peak at the live speed: a bound when the live
 * speed is one, a reading when it is one, whatever the peak was before. */
TEST_CASE(a_peak_reset_takes_the_live_speeds_bound)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.rpm     = 65535.0f;               /* the bound: RPM_OK clear */
    b.rpm_max = 40000.0f;
    bench_state_reset_peaks(&b);
    CHECK(bench_state_rpm_max_over(&b));

    b.rpm   = 1000.0f;
    b.flags = (uint16_t)(LINK_BN_RPM_OK | LINK_BN_RPM_MAX_OVER);
    bench_state_reset_peaks(&b);
    CHECK(!bench_state_rpm_max_over(&b));
    CHECK_FEQ(b.rpm_max, 1000.0f);
    CHECK((b.flags & LINK_BN_RPM_OK) != 0u);
}

/* The run's clock sums whole ms: one hour of 50ms steps is 3,600,000ms
 * exactly (a float sum reads 3,602.3s), and the sum stops at its top. */
TEST_CASE(the_run_clock_sums_whole_ms_without_drift)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    bench_totals_t t;
    bench_totals_reset(&t);
    for (int i = 0; i < 72000; ++i) {
        bench_totals_count(&t, &b, 0.05f, true);
    }
    CHECK_EQ(t.run_ms, 3600000u);
    bench_totals_count(&t, &b, 0.05f, false);       /* not driving */
    bench_totals_count(&t, &b, -1.0f, true);
    CHECK_EQ(t.run_ms, 3600000u);
    bench_totals_count(&t, &b, 5.0f, true);         /* clamped to 1s */
    CHECK_EQ(t.run_ms, 3601000u);
    t.run_ms = UINT32_MAX - 10u;
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_EQ(t.run_ms, UINT32_MAX);
    bench_totals_reset(&t);
    CHECK_EQ(t.run_ms, 0u);
}

TEST_CASE(the_panel_counts_50mA_up_to_100000mAh)
{
    /* Without the INA228's totals: one hour of 50mA at 6.00V in 50ms steps
     * adds 50mAh and 0.3Wh, from every total up to 100,000mAh.  A float
     * sum adds 35mAh from 4,096mAh and nothing from 16,384mAh. */
    static const double k_from[] = { 0.0, 4096.0, 16384.0, 40000.0, 99950.0 };
    const bench_state_t b = measured(6.0f, 0.05f,
                                     LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    for (size_t k = 0u; k < sizeof(k_from) / sizeof(k_from[0]); ++k) {
        bench_totals_t t;
        bench_totals_reset(&t);
        t.mah = k_from[k];
        t.wh  = k_from[k] * 0.006;
        for (int i = 0; i < 72000; ++i) {
            bench_totals_count(&t, &b, 0.05f, true);
        }
        CHECK_NEAR(t.mah - k_from[k], 50.0, 0.01);
        CHECK_NEAR(t.wh - k_from[k] * 0.006, 0.3, 0.0001);
    }
}

TEST_CASE(a_stalled_loop_counts_at_most_one_step)
{
    bench_totals_t t;
    bench_totals_reset(&t);
    const bench_state_t b = measured(16.0f, 36.0f,
                                     LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    bench_totals_count(&t, &b, 60.0f, true);     /* a minute's stall */
    CHECK_NEAR(t.mah, 10.0f, 0.01f);             /* one second's worth */
    bench_totals_count(&t, &b, -1.0f, true);
    CHECK_NEAR(t.mah, 10.0f, 0.01f);
    bench_totals_count(NULL, &b, 1.0f, true);
    bench_totals_count(&t, NULL, 1.0f, true);
    bench_totals_show(NULL, NULL);
    bench_totals_reset(NULL);
}

/*
 * The INA228 counts while BENCH says its totals are the run's: its charge
 * and energy are the count and nothing the panel saw is added.  When the
 * bit goes the count carries on from the part's last total, and never goes
 * back.
 */
TEST_CASE(the_ina228_counts_while_its_totals_are_the_runs)
{
    bench_totals_t t;
    bench_totals_reset(&t);
    const uint16_t sensed = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                       | LINK_BN_SENSED | LINK_BN_TOTALS_OK);
    /* The run's first sample can be the last run's page: its totals are
     * not taken, and the panel counts that sample itself. */
    bench_state_t b = measured(16.0f, 36.0f, sensed);
    b.charge_mah = 900.0f;
    b.energy_wh  = 14.0f;
    bench_totals_count(&t, &b, 0.05f, true);
    bench_totals_show(&t, &b);
    CHECK_NEAR(b.charge_mah, 0.5f, 0.001f);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, 1.0f, 0.001f);

    b = measured(16.0f, 36.0f, sensed);
    b.charge_mah = 120.0f;
    b.energy_wh  = 1.9f;
    bench_totals_count(&t, &b, 1.0f, true);
    bench_totals_show(&t, &b);
    CHECK_NEAR(b.charge_mah, 120.0f, 0.001f);
    CHECK_NEAR(b.energy_wh, 1.9f, 0.001f);
    CHECK_EQ(b.counted, BENCH_COUNTED_CHARGE | BENCH_COUNTED_ENERGY);

    /* Not while disarmed: the totals stand where the run left them. */
    b = measured(16.0f, 36.0f, sensed);
    b.charge_mah = 130.0f;
    bench_totals_count(&t, &b, 1.0f, false);
    CHECK_NEAR(t.mah, 120.0f, 0.001f);

    /* The part stopped answering: BENCH's fields empty, the bit gone, and
     * the count goes on from 120mAh with nothing to add. */
    b = measured(0.0f, 0.0f, LINK_BN_SENSED);
    bench_totals_count(&t, &b, 1.0f, true);
    bench_totals_show(&t, &b);
    CHECK_NEAR(b.charge_mah, 120.0f, 0.001f);
    CHECK_EQ(b.counted, BENCH_COUNTED_CHARGE | BENCH_COUNTED_ENERGY);
}

/*
 * The IOmcu's edge into driving: the last run's totals leave the
 * BENCH page at once, so a poll before its next 50Hz sample reads no
 * totals rather than the last run's marked as this one's.  The live
 * readings, the peaks and every other flag stay.
 */
TEST_CASE(a_run_start_takes_the_last_runs_totals_off_the_page)
{
    bench_state_t b = measured(24.0f, 40.0f,
                               LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                               | LINK_BN_SENSED | LINK_BN_TOTALS_OK);
    b.charge_mah  = 1840.0f;
    b.energy_wh   = 44.7f;
    b.voltage_min = 21.5f;
    b.current_max = 96.0f;
    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&b, regs);
    uint16_t before[LINK_BN_COUNT];
    memcpy(before, regs, sizeof(before));

    bench_state_run_starts(&b, regs);
    CHECK_EQ(regs[LINK_BN_CHARGE_MAH], 0u);
    CHECK_EQ(regs[LINK_BN_ENERGY_DWH], 0u);
    CHECK_EQ(regs[LINK_BN_FLAGS] & LINK_BN_TOTALS_OK, 0u);
    CHECK_EQ(regs[LINK_BN_FLAGS],
             before[LINK_BN_FLAGS] & (uint16_t)~LINK_BN_TOTALS_OK);
    for (unsigned i = 0u; i < LINK_BN_COUNT; ++i) {
        if (i != LINK_BN_CHARGE_MAH && i != LINK_BN_ENERGY_DWH
            && i != LINK_BN_FLAGS) {
            CHECK_EQ(regs[i], before[i]);
        }
    }
    CHECK_FEQ(b.charge_mah, 0.0f);
    CHECK_FEQ(b.energy_wh, 0.0f);
    CHECK_EQ(b.flags & LINK_BN_TOTALS_OK, 0u);
    CHECK_NEAR(b.voltage, 24.0f, 0.001f);

    /* A panel reading the page now counts its own, from 0. */
    bench_state_t panel;
    memset(&panel, 0, sizeof(panel));
    bench_state_from_regs(&panel, regs, 0u, LINK_BN_COUNT);
    bench_totals_t t;
    bench_totals_reset(&t);
    t.run_ms = BENCH_TOTALS_SETTLE_MS;      /* past the panel's own guard */
    bench_totals_count(&t, &panel, 0.05f, true);
    CHECK(t.mah < 1.0f);

    bench_state_run_starts(NULL, regs);
    bench_state_run_starts(&b, NULL);
}

TEST_CASE(the_finer_totals_replace_benchs_where_they_agree)
{
    const uint16_t sensed = (uint16_t)(LINK_BN_SENSED | LINK_BN_TOTALS_OK);
    bench_state_t b = measured(0.0f, 0.0f, sensed);
    b.charge_mah = 123.0f;          /* BENCH's 1mAh and 0.1Wh steps */
    b.energy_wh  = 2.9f;
    bench_state_fine_totals(&b, 12274, 287u);
    CHECK_NEAR(b.charge_mah, 122.74f, 0.001f);
    CHECK_NEAR(b.energy_wh, 2.87f, 0.001f);

    /* A read from another moment -- before the arm, after a stall --
     * disagrees by more than a step and is not taken. */
    b.charge_mah = 123.0f;
    b.energy_wh  = 2.9f;
    bench_state_fine_totals(&b, 51200, 1904u);
    CHECK_FEQ(b.charge_mah, 123.0f);
    CHECK_NEAR(b.energy_wh, 2.9f, 0.001f);

    /* A run that gave back more than it took: BENCH holds 0, SENSE the
     * signed total. */
    b.charge_mah = 0.0f;
    bench_state_fine_totals(&b, -350, 0u);
    CHECK_NEAR(b.charge_mah, -3.5f, 0.001f);

    /* Without TOTALS_OK nothing changes. */
    b = measured(0.0f, 0.0f, LINK_BN_SENSED);
    b.charge_mah = 7.0f;
    bench_state_fine_totals(&b, 700, 0u);
    CHECK_FEQ(b.charge_mah, 7.0f);
    bench_state_fine_totals(NULL, 0, 0u);
}

/*
 * A run past BENCH's 65535mAh or 6553.5Wh, or below 0mAh: the
 * registers read their bound, SENSE's 32-bit totals go on, and the count
 * goes on with them -- through a poll with no SENSE read too, which offers
 * only the bound.
 */
TEST_CASE(the_totals_go_on_past_benchs_bounds)
{
    const uint16_t sensed = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                       | LINK_BN_SENSED | LINK_BN_TOTALS_OK);
    bench_state_t src = measured(48.0f, 200.0f, sensed);
    src.charge_mah = 70000.0f;
    src.energy_wh  = 7000.0f;
    uint16_t regs[LINK_BN_COUNT];
    bench_state_to_regs(&src, regs);
    CHECK_EQ(regs[LINK_BN_CHARGE_MAH], 65535u);
    CHECK_EQ(regs[LINK_BN_ENERGY_DWH], 65535u);

    bench_totals_t t;
    bench_totals_reset(&t);
    t.run_ms = BENCH_TOTALS_SETTLE_MS;

    /* SENSE read in the poll: its figures, above the ceiling. */
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    CHECK_NEAR(b.charge_mah, BENCH_CHARGE_MAH_MAX, 0.001f);
    CHECK_NEAR(b.energy_wh, BENCH_ENERGY_WH_MAX, 0.001f);
    bench_state_fine_totals(&b, 7000000, 700000u);
    CHECK_NEAR(b.charge_mah, 70000.0f, 0.01f);
    CHECK_NEAR(b.energy_wh, 7000.0f, 0.001f);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, 70000.0f, 0.01f);
    CHECK_NEAR(t.wh, 7000.0f, 0.001f);

    /* No SENSE read in this poll: BENCH's ceiling does not pull the count
     * back. */
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, 70000.0f, 0.01f);
    CHECK_NEAR(t.wh, 7000.0f, 0.001f);

    /* The next read goes on from there. */
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_state_fine_totals(&b, 7001000, 700100u);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, 70010.0f, 0.01f);
    CHECK_NEAR(t.wh, 7001.0f, 0.001f);
    /* Down as well, while above it: a finer figure is a reading. */
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_state_fine_totals(&b, 7000500, 700200u);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, 70005.0f, 0.01f);

    /* At the ceiling, a finer figure below it is another moment's and is
     * not taken. */
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_state_fine_totals(&b, 6000000, 600000u);
    CHECK_NEAR(b.charge_mah, BENCH_CHARGE_MAH_MAX, 0.001f);
    CHECK_NEAR(b.energy_wh, BENCH_ENERGY_WH_MAX, 0.001f);

    /*
     * And the floor: a run that gave back more than it took.  BENCH holds
     * no negative charge and reads 0; SENSE's signed total goes on below
     * it, and a poll with no SENSE read does not lift the count back to 0.
     * Energy accumulates unsigned power and has no floor to pass.
     */
    src = measured(16.0f, 0.0f, sensed);
    src.charge_mah = -35.0f;
    src.energy_wh  = 0.4f;
    bench_state_to_regs(&src, regs);
    CHECK_EQ(regs[LINK_BN_CHARGE_MAH], 0u);
    bench_totals_reset(&t);
    t.run_ms = BENCH_TOTALS_SETTLE_MS;

    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_state_fine_totals(&b, -3500, 40u);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, -35.0f, 0.001f);
    CHECK_NEAR(t.wh, 0.4f, 0.001f);

    /* No SENSE read: BENCH's 0 is the floor, not the total. */
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_totals_count(&t, &b, 0.05f, true);
    bench_totals_show(&t, &b);
    CHECK_NEAR(b.charge_mah, -35.0f, 0.001f);
    CHECK_NEAR(b.energy_wh, 0.4f, 0.001f);

    /* The next read goes on from there, up or down. */
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_state_fine_totals(&b, -3610, 41u);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, -36.1f, 0.001f);
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_state_fine_totals(&b, -1000, 42u);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_NEAR(t.mah, -10.0f, 0.001f);

    /* A count that is not below the floor follows BENCH as before. */
    bench_totals_reset(&t);
    t.run_ms = BENCH_TOTALS_SETTLE_MS;
    bench_state_from_regs(&b, regs, 0u, LINK_BN_COUNT);
    bench_totals_count(&t, &b, 0.05f, true);
    CHECK_FEQ(t.mah, 0.0f);
}

TEST_CASE(the_escs_figures_come_from_whichever_page_carries_them)
{
    float v = 0.0f;
    float a = 0.0f;
    /* No INA228: BENCH's numbers are the ESC's. */
    bench_state_t b = measured(24.0f, 30.0f,
                               LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK);
    CHECK(bench_state_esc_voltage(&b, &v));
    CHECK(bench_state_esc_current(&b, &a));
    CHECK_NEAR(v, 24.0f, 0.001f);
    CHECK_NEAR(a, 30.0f, 0.001f);
    CHECK(!bench_state_ina_voltage(&b, &v));
    CHECK(!bench_state_ina_current(&b, &a));

    /* The INA228 as the source: BENCH's are its own, SENSE's the ESC's. */
    b.flags |= (uint16_t)LINK_BN_SENSED;
    bench_state_set_esc(&b, true, 24.4f, false, 99.0f, true);
    CHECK(b.clipped);
    CHECK(bench_state_esc_voltage(&b, &v));
    CHECK_NEAR(v, 24.4f, 0.001f);
    CHECK(!bench_state_esc_current(&b, &a));
    CHECK(bench_state_ina_voltage(&b, &v));
    CHECK(bench_state_ina_current(&b, &a));
    CHECK_NEAR(v, 24.0f, 0.001f);
    CHECK_NEAR(a, 30.0f, 0.001f);
    CHECK_FEQ(b.esc_current, 0.0f);

    /* The panel's model, with the link down mid-run, is no ESC: its
     * current stays BENCH's and is not the ESC's. */
    b = measured(24.0f, 30.0f, LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                                   | LINK_BN_SIMULATED);
    CHECK(!bench_state_esc_voltage(&b, &v));
    CHECK(!bench_state_esc_current(&b, &a));
    telemetry_sim_t sim;
    telemetry_sim_init(&sim, NULL);
    bench_state_t m;
    memset(&m, 0, sizeof(m));
    telemetry_sim_step(&sim, 40.0f, 0.05f, &m);
    CHECK((m.flags & LINK_BN_CURRENT_OK) != 0u);
    CHECK(!bench_state_esc_current(&m, &a));

    /* An INA228 field nothing answered for is not one. */
    b.flags = (uint16_t)LINK_BN_SENSED;
    CHECK(!bench_state_ina_voltage(&b, &v));
    CHECK(!bench_state_esc_voltage(NULL, &v));
    CHECK(!bench_state_esc_current(&b, NULL));
    bench_state_set_esc(NULL, false, 0.0f, false, 0.0f, false);
}

/* A bench log row of a window that closed before the newest of its pass:
 * the window and nothing of the sample, so the log writes the sample's
 * cells empty.  The row of the newest is the sample whole. */
TEST_CASE(a_window_only_row_carries_the_window_and_no_sample)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.voltage = 24.31f;
    b.current = 31.2f;
    b.power   = 758.0f;
    b.rpm     = 12000.0f;
    b.charge_mah = 420.0f;
    b.energy_wh  = 9.5f;
    b.flags   = (uint16_t)(LINK_BN_VOLTAGE_OK | LINK_BN_CURRENT_OK
                           | LINK_BN_RPM_OK | LINK_BN_SENSED);
    b.counted = (uint8_t)(BENCH_COUNTED_CHARGE | BENCH_COUNTED_ENERGY);
    b.valid   = true;
    b.esc_voltage = 24.0f;
    b.esc_current = 30.0f;
    b.esc_ok  = 0x03u;
    b.clipped = true;
    b.servo_new    = true;
    b.servo_ok     = 0x05u;
    b.servo_no_current = 0x04u;
    b.servo_no_voltage = 0x01u;
    b.servo_window = 65535u;
    b.servo_mean_ma[0] = -12;
    b.servo_max_ma[0]  = 1638;
    b.servo_min_mv[0]  = 5874u;
    b.servo_mean_ma[2] = 300;
    b.servo_max_ma[2]  = 310;
    b.servo_min_mv[2]  = 5990u;

    bench_state_t out;
    memset(&out, 0xA5, sizeof(out));
    bench_state_log_row(&b, true, &out);
    CHECK_EQ(out.flags, b.flags);
    CHECK_EQ(out.counted, b.counted);
    CHECK_NEAR(out.voltage, 24.31f, 1e-6);
    CHECK_NEAR(out.esc_current, 30.0f, 1e-6);
    CHECK(out.servo_new);
    CHECK_EQ(out.servo_window, 65535u);
    CHECK_EQ(out.servo_mean_ma[0], -12);

    memset(&out, 0xA5, sizeof(out));
    bench_state_log_row(&b, false, &out);
    CHECK(out.servo_new);
    CHECK_EQ(out.servo_ok, 0x05u);
    CHECK_EQ(out.servo_no_current, 0x04u);
    CHECK_EQ(out.servo_no_voltage, 0x01u);
    CHECK_EQ(out.servo_window, 65535u);
    CHECK_EQ(out.servo_mean_ma[0], -12);
    CHECK_EQ(out.servo_max_ma[0], 1638);
    CHECK_EQ(out.servo_min_mv[0], 5874u);
    CHECK_EQ(out.servo_mean_ma[1], 0);
    CHECK_EQ(out.servo_mean_ma[2], 300);
    CHECK_EQ(out.servo_max_ma[2], 310);
    CHECK_EQ(out.servo_min_mv[2], 5990u);
    /* Nothing of the sample: no flag, no count, no figure. */
    CHECK_EQ(out.flags, 0u);
    CHECK_EQ(out.counted, 0u);
    CHECK_EQ(out.esc_ok, 0u);
    CHECK(!out.valid);
    CHECK(!out.clipped);
    CHECK(out.voltage == 0.0f && out.current == 0.0f && out.rpm == 0.0f);
    CHECK(out.charge_mah == 0.0f && out.energy_wh == 0.0f);
    float v = 1.0f;
    CHECK(!bench_state_ina_voltage(&out, &v));
    CHECK(!bench_state_esc_current(&out, &v));

    /* Nothing, no crash. */
    memset(&out, 0xA5, sizeof(out));
    bench_state_log_row(NULL, false, &out);
    CHECK_EQ(out.servo_window, 0xA5A5u);
    bench_state_log_row(&b, false, NULL);
}

/* ---------------------------------------- the IOmcu's ESC telemetry */

/* A speed, a voltage, a current and a temperature, all fresh: 14 magnets,
 * 7 pole pairs; 100 counts of 250mV, 30A, 45C. */
static bench_telem_t telem_fresh(void)
{
    bench_telem_t t;
    memset(&t, 0, sizeof(t));
    t.poles       = 14u;
    t.erpm_ok     = true;
    t.erpm        = 70000u;
    t.erpm_age_ms = 0u;
    t.voltage     = (bench_edt_reading_t){ true, 100u, 0u };
    t.current     = (bench_edt_reading_t){ true, 30u, 0u };
    t.temperature = (bench_edt_reading_t){ true, 45u, 0u };
    return t;
}

/* Every live field and its bit, in the units a person reads. */
TEST_CASE(the_escs_telemetry_fills_the_live_readings_in_their_units)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    const bench_telem_t t = telem_fresh();
    bench_state_from_telem(&b, &t);
    CHECK_EQ(b.flags, LINK_BN_RPM_OK | LINK_BN_VOLTAGE_OK
                      | LINK_BN_CURRENT_OK | LINK_BN_TEMP_OK);
    CHECK_NEAR(b.rpm, 10000.0f, 0.0f);       /* 70,000eRPM over 7 pairs */
    CHECK_NEAR(b.voltage, 25.0f, 0.0f);
    CHECK_NEAR(b.current, 30.0f, 0.0f);
    CHECK_NEAR(b.power, 750.0f, 0.0f);
    CHECK_NEAR(b.temp_esc, 45.0f, 0.0f);
    CHECK_NEAR(b.temp_motor, 0.0f, 0.0f);
    CHECK((b.flags & LINK_BN_TEMP_MOT_OK) == 0u);
}

/* The speed's limit is inclusive: 200ms old is reported, 201ms is not. */
TEST_CASE(a_speed_goes_empty_past_200_ms)
{
    const uint32_t ages[] = { BENCH_RPM_STALE_MS - 1u, BENCH_RPM_STALE_MS,
                              BENCH_RPM_STALE_MS + 1u };
    const bool fresh[] = { true, true, false };
    CHECK_EQ(BENCH_RPM_STALE_MS, 200u);
    for (size_t i = 0; i < 3u; ++i) {
        bench_state_t b;
        memset(&b, 0, sizeof(b));
        bench_telem_t t = telem_fresh();
        t.erpm_age_ms = ages[i];
        bench_state_from_telem(&b, &t);
        CHECK_EQ((b.flags & LINK_BN_RPM_OK) != 0u, fresh[i]);
        CHECK_NEAR(b.rpm, fresh[i] ? 10000.0f : 0.0f, 0.0f);
        /* The other fields keep their own window. */
        CHECK((b.flags & LINK_BN_VOLTAGE_OK) != 0u);
    }
}

/* Each extended-telemetry reading on its own: 2,000ms old is reported,
 * 2,001ms is not, and the speed's 200ms do not apply. */
TEST_CASE(an_extended_reading_goes_empty_past_2000_ms)
{
    const uint32_t ages[] = { BENCH_EDT_STALE_MS - 1u, BENCH_EDT_STALE_MS,
                              BENCH_EDT_STALE_MS + 1u };
    const bool fresh[] = { true, true, false };
    CHECK_EQ(BENCH_EDT_STALE_MS, 2000u);
    for (size_t i = 0; i < 3u; ++i) {
        bench_state_t b;
        memset(&b, 0, sizeof(b));
        bench_telem_t t = telem_fresh();
        t.voltage.age_ms = ages[i];
        bench_state_from_telem(&b, &t);
        CHECK_EQ((b.flags & LINK_BN_VOLTAGE_OK) != 0u, fresh[i]);
        CHECK_NEAR(b.voltage, fresh[i] ? 25.0f : 0.0f, 0.0f);
        CHECK((b.flags & LINK_BN_CURRENT_OK) != 0u);

        t = telem_fresh();
        t.current.age_ms = ages[i];
        bench_state_from_telem(&b, &t);
        CHECK_EQ((b.flags & LINK_BN_CURRENT_OK) != 0u, fresh[i]);
        CHECK_NEAR(b.current, fresh[i] ? 30.0f : 0.0f, 0.0f);
        CHECK((b.flags & LINK_BN_VOLTAGE_OK) != 0u);

        t = telem_fresh();
        t.temperature.age_ms = ages[i];
        bench_state_from_telem(&b, &t);
        CHECK_EQ((b.flags & LINK_BN_TEMP_OK) != 0u, fresh[i]);
        CHECK_NEAR(b.temp_esc, fresh[i] ? 45.0f : 0.0f, 0.0f);
        CHECK((b.flags & LINK_BN_TEMP_MOT_OK) == 0u);
    }
}

/* No poles set, or no reading from the driver, leaves the field empty
 * however fresh the age reads.  One magnet is no pair: rpm 0, reported. */
TEST_CASE(no_poles_or_no_reading_leaves_the_field_empty)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    bench_telem_t t = telem_fresh();
    t.poles = 0u;
    bench_state_from_telem(&b, &t);
    CHECK((b.flags & LINK_BN_RPM_OK) == 0u);
    CHECK_NEAR(b.rpm, 0.0f, 0.0f);

    t = telem_fresh();
    t.erpm_ok = false;
    bench_state_from_telem(&b, &t);
    CHECK((b.flags & LINK_BN_RPM_OK) == 0u);
    CHECK_NEAR(b.rpm, 0.0f, 0.0f);

    t = telem_fresh();
    t.poles = 1u;
    bench_state_from_telem(&b, &t);
    CHECK((b.flags & LINK_BN_RPM_OK) != 0u);
    CHECK_NEAR(b.rpm, 0.0f, 0.0f);

    t = telem_fresh();
    t.voltage.ok = false;
    t.current.ok = false;
    t.temperature.ok = false;
    bench_state_from_telem(&b, &t);
    CHECK_EQ(b.flags, LINK_BN_RPM_OK);
    CHECK_NEAR(b.voltage, 0.0f, 0.0f);
    CHECK_NEAR(b.current, 0.0f, 0.0f);
    CHECK_NEAR(b.temp_esc, 0.0f, 0.0f);
}

/* Power only with both halves: either one missing leaves it empty. */
TEST_CASE(power_needs_both_the_voltage_and_the_current)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    bench_telem_t t = telem_fresh();
    t.current.ok = false;
    bench_state_from_telem(&b, &t);
    CHECK_NEAR(b.power, 0.0f, 0.0f);
    CHECK_NEAR(b.voltage, 25.0f, 0.0f);

    t = telem_fresh();
    t.voltage.age_ms = BENCH_EDT_STALE_MS + 1u;
    bench_state_from_telem(&b, &t);
    CHECK_NEAR(b.power, 0.0f, 0.0f);
    CHECK_NEAR(b.current, 30.0f, 0.0f);
}

/* The live fields are rebuilt from nothing every sample; the peaks, the
 * totals and the rest are left alone. */
TEST_CASE(a_sample_rebuilds_the_live_fields_and_keeps_the_rest)
{
    bench_state_t b;
    memset(&b, 0, sizeof(b));
    b.voltage     = 12.0f;
    b.current     = 5.0f;
    b.power       = 60.0f;
    b.rpm         = 3000.0f;
    b.temp_esc    = 30.0f;
    b.temp_motor  = 40.0f;
    b.flags       = 0xFFFFu;
    b.charge_mah  = 123.0f;
    b.voltage_min = 11.0f;
    b.rpm_max     = 9000.0f;
    bench_telem_t t;
    memset(&t, 0, sizeof(t));
    bench_state_from_telem(&b, &t);
    CHECK_EQ(b.flags, 0u);
    CHECK_NEAR(b.voltage, 0.0f, 0.0f);
    CHECK_NEAR(b.current, 0.0f, 0.0f);
    CHECK_NEAR(b.power, 0.0f, 0.0f);
    CHECK_NEAR(b.rpm, 0.0f, 0.0f);
    CHECK_NEAR(b.temp_esc, 0.0f, 0.0f);
    CHECK_NEAR(b.temp_motor, 0.0f, 0.0f);
    CHECK_NEAR(b.charge_mah, 123.0f, 0.0f);
    CHECK_NEAR(b.voltage_min, 11.0f, 0.0f);
    CHECK_NEAR(b.rpm_max, 9000.0f, 0.0f);

    /* NULL changes nothing. */
    b.flags = 0x1234u;
    bench_state_from_telem(&b, NULL);
    bench_state_from_telem(NULL, &t);
    CHECK_EQ(b.flags, 0x1234u);
}

int main(void)
{
    RUN(every_field_survives_the_round_trip);
    RUN(temperature_survives_going_below_zero);
    RUN(an_out_of_range_value_clamps_rather_than_wraps);
    RUN(a_partial_page_leaves_the_rest_alone);
    RUN(resetting_peaks_does_not_invent_a_collapsed_pack);
    RUN(a_run_that_starts_before_the_first_voltage_still_finds_its_floor);
    RUN(peaks_ignore_the_fields_nothing_answered_for);
    RUN(the_simulator_flags_everything_it_produces);
    RUN(the_model_sags_under_load);
    RUN(current_grows_faster_than_throttle);
    RUN(rpm_lags_a_step_rather_than_following_it);
    RUN(the_simulator_accumulates_peaks_like_the_coprocessor_would);
    RUN(charge_and_energy_only_accumulate);
    RUN(charge_and_energy_count_what_was_measured_while_driving);
    RUN(nothing_is_counted_while_disarmed_or_unmeasured);
    RUN(one_count_runs_through_a_change_of_source);
    RUN(the_totals_outlast_the_run_and_reset_at_the_next);
    RUN(a_speed_above_65535rpm_loses_its_valid_bit);
    RUN(a_peak_of_exactly_65535rpm_is_a_reading_and_one_above_a_bound);
    RUN(a_4_39_iomcu_peak_of_65535_reads_as_65535rpm);
    RUN(a_peak_reset_takes_the_live_speeds_bound);
    RUN(the_run_clock_sums_whole_ms_without_drift);
    RUN(the_panel_counts_50mA_up_to_100000mAh);
    RUN(a_stalled_loop_counts_at_most_one_step);
    RUN(the_ina228_counts_while_its_totals_are_the_runs);
    RUN(a_run_start_takes_the_last_runs_totals_off_the_page);
    RUN(the_finer_totals_replace_benchs_where_they_agree);
    RUN(the_totals_go_on_past_benchs_bounds);
    RUN(the_escs_figures_come_from_whichever_page_carries_them);
    RUN(a_window_only_row_carries_the_window_and_no_sample);
    RUN(the_escs_telemetry_fills_the_live_readings_in_their_units);
    RUN(a_speed_goes_empty_past_200_ms);
    RUN(an_extended_reading_goes_empty_past_2000_ms);
    RUN(no_poles_or_no_reading_leaves_the_field_empty);
    RUN(power_needs_both_the_voltage_and_the_current);
    RUN(a_sample_rebuilds_the_live_fields_and_keeps_the_rest);
    return test_summary("bench");
}
