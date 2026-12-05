/**
 * @file test_rpbb_ctl.c
 * @brief The core 1 control tick of both rpbb converters
 *        (firmware/rpbb/core/rpbb_ctl.c), without a plant.
 *
 * Under test: a start waits for EN, the start request, the read-back
 * trip levels and the 18ms disconnect wait; EN low ends the run and the
 * connection in one tick and is counted; host OE = 0 keeps the output
 * connected and a restart needs no new wait; a start with an open NTC is
 * refused, one with the output above the new target is taken; a latch stops
 * both converters and counts; a DAC fault request latches only while the
 * converter runs; a clamp event stops only its own output; the discharge
 * line follows MODE.DISCHG only while stopped and holds the legs off for
 * a tick; the STATUS hand-over to core 0 loses no bit; a stop request
 * followed by a start runs a new soft start; while a discharge runs,
 * CLAMPk is no over-voltage event and its open request disconnects;
 * ADS131M08 readings older than 200 ticks end the voltage trim; a trip
 * edge latches although the same command stops and restarts; the console
 * connect yields to EN low and the discharge's open request; a trip edge
 * on an output held by a clamp event is no trip; a discharge's CLAMPk run
 * past 52.8mJ opens DCON in the tick; a disarmed TRIP_V does not latch
 * while TRIP_I does, and a stopped converter does not switch with it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_ctl.h"

/** @brief One tick in microseconds, rounded down. */
#define TICK_US 10u

/** @brief Rig: control state, commands, sample, clock. */
typedef struct {
    rpbb_ctl_t c;
    rpbb_cmds_t cmd;
    rpbb_sample_t s;
    rpbb_ctl_out_t out;
    rpbb_report_t r;
    uint32_t now;
    uint32_t trips;
} rig_t;

/** @brief Both EN high, 12V in, outputs at 0V, 25C, levels armed at 5V. */
static void rig_init(rig_t *g)
{
    memset(g, 0, sizeof *g);
    rpbb_ctl_init(&g->c, RPBB_RESET_POWER_ON);
    g->s.fast.vin_mv = 12000;
    g->s.adc_ok = true;
    for (unsigned k = 0; k < 2u; ++k) {
        g->s.en[k] = true;
        g->s.fast.temp_dc[k] = 250;
        rpbb_cmd_t *m = &g->cmd.c[k];
        rpbb_sp_default_cfg(&m->sp);
        m->vset_mv = 5000;
        m->levels_armed = true;
        m->vtrip_armed = true;
        m->vtrip_mv = 6250;
    }
    /* one tick of measurements: rpbb_fault_release() needs it */
    rpbb_ctl_step(&g->c, &g->cmd, &g->s, 0, true, g->now, &g->out);
    g->now += TICK_US;
}

/** @brief Run @p n ticks; the first tick's inputs allow a start. */
static void ticks(rig_t *g, unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        rpbb_ctl_step(&g->c, &g->cmd, &g->s, g->trips, true, g->now, &g->out);
        g->trips = 0;
        g->now += TICK_US;
    }
    rpbb_ctl_report(&g->c, g->cmd.status_ack, &g->r);
}

/** @brief Host OE = 1 on converter @p k: run and a new start request. */
static void start(rig_t *g, unsigned k)
{
    g->cmd.c[k].run = true;
    ++g->cmd.c[k].start_seq;
}

/** @brief Ticks of the 18ms disconnect wait and one more. */
static unsigned dcon_ticks(void)
{
    return RPBB_DCON_CLOSE_US / TICK_US + 2u;
}

TEST_CASE(start_waits_for_request_levels_and_the_disconnect)
{
    rig_t g;
    rig_init(&g);
    ticks(&g, 5);
    CHECK(!g.out.dcon[0] && !g.out.legs[0]);
    /* OE alone is no start: the request counts */
    g.cmd.c[0].run = true;
    ticks(&g, 5);
    CHECK(!g.r.c[0].want);
    ++g.cmd.c[0].start_seq;
    g.cmd.c[0].levels_armed = false;
    ticks(&g, 1);
    CHECK_EQ(g.r.c[0].start_ack, 1u);
    CHECK(g.r.c[0].start_ok);
    CHECK(g.out.dcon[0]);
    CHECK(!g.out.legs[0]);
    ticks(&g, dcon_ticks());
    /* the trip levels are not read back: the legs wait */
    CHECK(g.out.dcon[0]);
    CHECK(!g.out.legs[0]);
    CHECK(!g.r.c[0].running);
    g.cmd.c[0].levels_armed = true;
    ticks(&g, 1);
    CHECK(g.r.c[0].running);
    CHECK(g.out.legs[0]);
    /* converter 2 stays off */
    CHECK(!g.out.dcon[1] && !g.out.legs[1]);
    /* a running converter rides through one failed read-back */
    g.cmd.c[0].levels_armed = false;
    ticks(&g, 3);
    CHECK(g.r.c[0].running);
}

TEST_CASE(en_low_ends_run_and_connection_in_one_tick)
{
    rig_t g;
    rig_init(&g);
    start(&g, 1);
    ticks(&g, dcon_ticks());
    CHECK(g.r.c[1].running);
    g.s.en[1] = false;
    ticks(&g, 1);
    CHECK(!g.out.legs[1]);
    CHECK(!g.out.dcon[1]);
    CHECK(!g.r.c[1].want);
    CHECK(!g.r.c[1].en);
    CHECK_EQ(g.r.c[1].en_falls, 1u);
    /* EN high with OE still 1: no start without a new request */
    g.s.en[1] = true;
    ticks(&g, dcon_ticks());
    CHECK(!g.out.dcon[1] && !g.r.c[1].want);
    /* a start request while EN is low is refused */
    g.s.en[1] = false;
    ticks(&g, 1);
    start(&g, 1);
    ticks(&g, 1);
    CHECK(!g.r.c[1].start_ok);
    CHECK_EQ(g.r.c[1].en_falls, 2u);
}

TEST_CASE(host_stop_keeps_the_output_connected)
{
    rig_t g;
    rig_init(&g);
    start(&g, 0);
    ticks(&g, dcon_ticks());
    CHECK(g.out.legs[0]);
    g.cmd.c[0].run = false;
    ticks(&g, 1);
    CHECK(!g.out.legs[0]);
    CHECK(!g.r.c[0].running);
    CHECK(g.out.dcon[0]);
    ticks(&g, 1000);
    CHECK(g.out.dcon[0]);
    /* restart: legs within two ticks, no new 18ms wait */
    start(&g, 0);
    ticks(&g, 2);
    CHECK(g.out.legs[0]);
}

TEST_CASE(open_ntc_refuses_a_start_an_output_above_the_target_does_not)
{
    rig_t g;
    rig_init(&g);
    ticks(&g, 1);
    g.s.fast.temp_dc[0] = -400; /* open NTC */
    ticks(&g, 1);
    start(&g, 0);
    ticks(&g, 1);
    CHECK_EQ(g.r.c[0].start_ack, 1u);
    CHECK(!g.r.c[0].start_ok);
    CHECK(!g.r.c[0].want);
    CHECK(!g.r.latched);

    /* output 2 at 12.0V, start target 5.0V: the start is taken, no
     * braking stop before the converter switches, and the soft start
     * ramps from 12V */
    g.s.fast.vpre_mv[1] = 12000;
    ticks(&g, 1);
    start(&g, 1);
    ticks(&g, 1);
    CHECK(g.r.c[1].start_ok);
    CHECK(g.r.c[1].want);
    ticks(&g, dcon_ticks());
    CHECK(g.r.c[1].running);
    CHECK(!g.r.c[1].ovp_stop);
    CHECK(!g.r.latched);
    CHECK(g.r.c[1].vtarget_mv > 11500);
}

TEST_CASE(open_ntc_on_a_running_converter_latches_both)
{
    rig_t g;
    rig_init(&g);
    start(&g, 0);
    start(&g, 1);
    ticks(&g, dcon_ticks());
    CHECK(g.out.legs[0] && g.out.legs[1]);
    g.s.fast.temp_dc[1] = -301;
    rpbb_ctl_step(&g.c, &g.cmd, &g.s, 0, true, g.now, &g.out);
    CHECK(g.out.latch_now);
    CHECK(!g.out.legs[0] && !g.out.legs[1]);
    CHECK(!g.out.dcon[0] && !g.out.dcon[1]);
    ticks(&g, 1);
    CHECK(!g.out.latch_now);
    CHECK(g.r.latched);
    CHECK_EQ(g.r.cause, RPBB_FAULT_NTC);
    CHECK_EQ(g.r.cause_conv, 1);
    CHECK_EQ(g.r.latch_count, 1u);
    CHECK(!g.r.c[0].want && !g.r.c[1].want);
}

TEST_CASE(dac_fault_request_latches_only_while_running)
{
    rig_t g;
    rig_init(&g);
    ++g.cmd.c[0].dac_fault_seq; /* off: taken, no latch */
    ticks(&g, 2);
    CHECK(!g.r.latched);
    start(&g, 0);
    ticks(&g, dcon_ticks());
    CHECK(g.r.c[0].running);
    ++g.cmd.c[0].dac_fault_seq;
    ticks(&g, 1);
    CHECK(g.r.latched);
    CHECK_EQ(g.r.cause, RPBB_FAULT_DAC);
    CHECK_EQ(g.r.cause_conv, 0);
    /* release by a new start request */
    start(&g, 0);
    ticks(&g, 1);
    CHECK(g.r.c[0].start_ok);
    CHECK(!g.r.latched);
}

TEST_CASE(trip_edges_latch_only_when_armed_and_running)
{
    rig_t g;
    rig_init(&g);
    g.trips = 0xFu;
    ticks(&g, 1);
    CHECK(!g.r.latched);
    start(&g, 1);
    ticks(&g, dcon_ticks());
    g.trips = 1u; /* TRIP_I1: converter 1 is off */
    ticks(&g, 1);
    CHECK(!g.r.latched);
    g.trips = 8u; /* TRIP_V2 */
    ticks(&g, 1);
    CHECK(g.r.latched);
    CHECK_EQ(g.r.cause, RPBB_FAULT_TRIP_V);
    CHECK_EQ(g.r.cause_conv, 1);
}

TEST_CASE(clamp_event_stops_only_its_own_output)
{
    rig_t g;
    rig_init(&g);
    /* both outputs at their 5V target: no short circuit without a plant */
    g.s.fast.vpre_mv[0] = 5000;
    g.s.fast.vpre_mv[1] = 5000;
    start(&g, 0);
    start(&g, 1);
    ticks(&g, dcon_ticks());
    g.s.clamp[0] = true;
    g.s.fast.vpre_mv[0] = 7000; /* driven from outside */
    ticks(&g, 1);
    CHECK(!g.out.legs[0] && !g.out.dcon[0]);
    CHECK(g.r.c[0].clamped);
    CHECK(g.r.c[1].running && g.out.dcon[1]);
    CHECK(!g.r.latched);
    ticks(&g, 100);
    CHECK(!g.r.latched);
    /* clamp current gone, VOUT_PRE still above the 6.25V trip level */
    g.s.clamp[0] = false;
    ticks(&g, 10);
    CHECK(g.r.c[0].clamped);
    CHECK(!g.r.latched);
    /* below the trip level, above 115%: a braking stop, no latch */
    g.s.fast.vpre_mv[0] = 6000;
    ticks(&g, dcon_ticks());
    CHECK(!g.r.c[0].clamped);
    CHECK(g.r.c[0].ovp_stop);
    CHECK(!g.out.legs[0]);
    CHECK(!g.r.latched);
    /* below 112.7%: it starts again */
    g.s.fast.vpre_mv[0] = 5000;
    ticks(&g, 2);
    CHECK(g.r.c[0].running);
    CHECK(!g.r.c[0].ovp_stop);
    CHECK(g.r.c[1].running);
}

TEST_CASE(discharge_only_while_stopped_and_one_tick_before_legs)
{
    rig_t g;
    rig_init(&g);
    g.cmd.c[0].dischg = true;
    ticks(&g, 1);
    CHECK(g.out.disch[0]);
    CHECK(!g.out.disch[1]);
    start(&g, 0);
    ticks(&g, 1);
    CHECK(!g.out.disch[0]);
    ticks(&g, dcon_ticks());
    CHECK(g.out.legs[0]);
    g.cmd.c[0].run = false;
    ticks(&g, 1);
    CHECK(!g.out.legs[0]);
    CHECK(g.out.disch[0]);
    /* restart on a closed disconnect: DISCH low one whole tick first */
    start(&g, 0);
    rpbb_ctl_step(&g.c, &g.cmd, &g.s, 0, true, g.now, &g.out);
    CHECK(!g.out.disch[0]);
    CHECK(!g.out.legs[0]);
    rpbb_ctl_step(&g.c, &g.cmd, &g.s, 0, true, g.now, &g.out);
    CHECK(g.out.legs[0]);
    /* a clamp event holds the discharge off */
    g.cmd.c[0].run = false;
    g.s.clamp[0] = true;
    ticks(&g, 1);
    CHECK(!g.out.disch[0]);
}

TEST_CASE(status_hand_over_loses_no_bit)
{
    rig_t g;
    rig_init(&g);
    ticks(&g, 1);
    CHECK_EQ(g.r.status_seq, 1u);
    /* converter 2 overtemperature for one tick */
    g.s.fast.temp_dc[1] = 1101;
    ticks(&g, 1);
    g.s.fast.temp_dc[1] = 250;
    ticks(&g, 1);
    /* core 0 has not acknowledged: the bits keep collecting */
    CHECK_EQ(g.r.status_seq, 1u);
    CHECK_EQ(g.r.c[1].live, 0);
    g.cmd.status_ack = g.r.status_seq;
    ticks(&g, 1);
    CHECK_EQ(g.r.status_seq, 2u);
    CHECK_EQ(g.r.status_bits[1], RPBB_STATUS_TSD);
    CHECK_EQ(g.r.status_bits[0], 0);
    g.cmd.status_ack = g.r.status_seq;
    ticks(&g, 1);
    CHECK_EQ(g.r.status_bits[1], 0);
}

TEST_CASE(latch_stops_both_and_console_connect_only_when_stopped)
{
    rig_t g;
    rig_init(&g);
    g.cmd.c[1].connect_test = true;
    ticks(&g, 1);
    CHECK(g.out.dcon[1]);
    CHECK(!g.out.legs[1]);
    start(&g, 0);
    start(&g, 1);
    ticks(&g, dcon_ticks());
    CHECK(g.out.legs[0] && g.out.legs[1]);
    g.s.fast.vin_mv = 22501;
    ticks(&g, 1);
    CHECK(g.r.latched);
    CHECK_EQ(g.r.cause, RPBB_FAULT_VIN_OV);
    CHECK(!g.out.legs[0] && !g.out.legs[1]);
    CHECK(!g.out.dcon[0] && !g.out.dcon[1]);
    /* refused while the cause is present, accepted after */
    start(&g, 0);
    ticks(&g, 1);
    CHECK(!g.r.c[0].start_ok);
    g.s.fast.vin_mv = 12000;
    ticks(&g, 1);
    start(&g, 0);
    ticks(&g, 1);
    CHECK(g.r.c[0].start_ok);
    CHECK(!g.r.latched);
}

TEST_CASE(stop_request_restarts_the_soft_start)
{
    rig_t g;
    rig_init(&g);
    g.s.fast.vpre_mv[0] = 5000; /* at its target: no short circuit */
    start(&g, 0);
    ticks(&g, dcon_ticks() + 500u);
    CHECK(g.r.c[0].running);
    CHECK(!g.c.conv[0].spo.soft_start);
    /* OE 0 and 1 hidden from core 0: one stop and one start request */
    ++g.cmd.c[0].stop_seq;
    ++g.cmd.c[0].start_seq;
    ticks(&g, 1);
    CHECK(g.r.c[0].start_ok);
    CHECK(g.r.c[0].running);
    CHECK(g.c.conv[0].spo.soft_start);
    CHECK(g.out.dcon[0]);
}

TEST_CASE(a_discharge_owns_clamp_and_its_open_request_disconnects)
{
    rig_t g;
    rig_init(&g);
    g.s.fast.vpre_mv[0] = 5000;
    start(&g, 0);
    ticks(&g, dcon_ticks());
    g.cmd.c[0].run = false; /* host stop: connected, discharge runs */
    g.cmd.c[0].dis_owns_clamp = true;
    g.s.clamp[0] = true;
    ticks(&g, 100);
    CHECK(g.out.dcon[0]);
    CHECK(!g.r.c[0].clamped);
    g.cmd.c[0].dischg = true; /* the ramp ended: DISCHk with CLAMPk high */
    ticks(&g, 10);
    CHECK(g.out.disch[0]);
    CHECK(g.out.dcon[0]);
    /* CLAMPk high for 10s: open, legs stay off */
    g.cmd.c[0].dischg = false;
    g.cmd.c[0].dis_open = true;
    ticks(&g, 1);
    CHECK(!g.out.dcon[0]);
    CHECK(!g.out.legs[0]);
    CHECK(!g.r.latched);
    /* outside a discharge CLAMPk is the over-voltage event again */
    g.cmd.c[0].dis_open = false;
    g.cmd.c[0].dis_owns_clamp = false;
    ticks(&g, 1);
    CHECK(g.r.c[0].clamped);
}

TEST_CASE(stale_precision_readings_end_the_trim)
{
    rig_t g;
    rig_init(&g);
    g.s.fast.vpre_mv[0] = 5000;
    g.s.prec_valid = true;
    g.s.prec.vout_mv[0] = 5000;
    start(&g, 0);
    ticks(&g, dcon_ticks());
    CHECK(g.r.c[0].running);
    /* frames advancing: a trim stays */
    g.c.conv[0].loop.trim = 0.3f;
    for (unsigned i = 0; i < 300u; ++i) {
        ++g.s.prec_frames;
        ticks(&g, 1);
    }
    CHECK(g.c.conv[0].loop.trim > 0.2f);
    /* frames stopped: 200 ticks are still fresh, the 201st is not */
    ticks(&g, 200);
    CHECK(g.c.conv[0].loop.trim > 0.2f);
    ticks(&g, 2);
    CHECK_FEQ(g.c.conv[0].loop.trim, 0.0f);
    CHECK(!g.r.latched);
}

TEST_CASE(a_trip_latches_even_with_a_stop_and_start_in_one_command)
{
    rig_t g;
    rig_init(&g);
    g.s.fast.vpre_mv[0] = 5000;
    start(&g, 0);
    ticks(&g, dcon_ticks());
    CHECK(g.r.c[0].running);
    ++g.cmd.c[0].stop_seq;
    ++g.cmd.c[0].start_seq;
    g.trips = 1u; /* TRIP_I1 in the same tick */
    ticks(&g, 1);
    CHECK(g.r.latched);
    CHECK_EQ(g.r.cause, RPBB_FAULT_TRIP_I);
    CHECK(!g.r.c[0].running);
    CHECK(!g.out.legs[0]);
}

TEST_CASE(console_connect_stays_behind_en_and_discharge_open)
{
    rig_t g;
    rig_init(&g);
    g.cmd.c[0].connect_test = true;
    ticks(&g, 1);
    CHECK(g.out.dcon[0]);
    g.s.en[0] = false;
    ticks(&g, 1);
    CHECK(!g.out.dcon[0]);
    g.s.en[0] = true;
    ticks(&g, 1);
    CHECK(g.out.dcon[0]);
    g.cmd.c[0].dis_open = true;
    ticks(&g, 1);
    CHECK(!g.out.dcon[0]);
}

TEST_CASE(a_trip_edge_on_a_clamped_output_is_no_trip)
{
    rig_t g;
    rig_init(&g);
    g.s.fast.vpre_mv[0] = 5000;
    start(&g, 0);
    ticks(&g, dcon_ticks());
    g.s.clamp[0] = true;
    g.s.fast.vpre_mv[0] = 7000;
    ticks(&g, 2);
    CHECK(g.r.c[0].clamped);
    CHECK(g.r.c[0].want);
    g.trips = 2u; /* TRIP_V1 from the overvoltage outside */
    ticks(&g, 1);
    CHECK(!g.r.latched);
}

TEST_CASE(a_discharge_clamp_run_past_52_8mj_opens_at_once)
{
    rig_t g;
    rig_init(&g);
    g.cmd.c[0].connect_test = true;
    g.cmd.c[0].dis_owns_clamp = true;
    g.s.fast.vpre_mv[0] = 15000;
    ticks(&g, 1);
    CHECK(g.out.dcon[0]);
    /* 8.8A x 15V = 132W: 52.8mJ after 400us, 41 ticks */
    g.s.clamp[0] = true;
    ticks(&g, 40);
    CHECK(g.out.dcon[0]);
    CHECK(!g.r.c[0].dis_abort);
    ticks(&g, 1);
    CHECK(!g.out.dcon[0]);
    CHECK(g.r.c[0].dis_abort);
    /* a break resets the run, the abort stays until the discharge ends */
    g.s.clamp[0] = false;
    ticks(&g, 5);
    CHECK(!g.out.dcon[0]);
    g.cmd.c[0].dis_owns_clamp = false;
    ticks(&g, 1);
    CHECK(!g.r.c[0].dis_abort);
    CHECK(g.out.dcon[0]);
}

TEST_CASE(a_disarmed_voltage_trip_does_not_latch_the_current_trip_does)
{
    rig_t g;
    rig_init(&g);
    start(&g, 0);
    ticks(&g, dcon_ticks());
    CHECK(g.r.c[0].running);
    g.cmd.c[0].vtrip_armed = false;
    g.trips = 2u; /* TRIP_V1 edge */
    g.s.trip_v[0] = true;
    ticks(&g, 3);
    CHECK(!g.r.latched);
    CHECK(g.r.c[0].running);
    g.trips = 1u; /* TRIP_I1 edge */
    ticks(&g, 1);
    CHECK(g.r.latched);
    CHECK_EQ(g.r.cause, RPBB_FAULT_TRIP_I);
}

TEST_CASE(a_stopped_converter_does_not_switch_with_the_voltage_trip_disarmed)
{
    rig_t g;
    rig_init(&g);
    g.cmd.c[0].vtrip_armed = false;
    start(&g, 0);
    ticks(&g, dcon_ticks() + 2u);
    CHECK(g.r.c[0].want);
    CHECK(!g.r.c[0].running);
    CHECK(!g.out.legs[0]);
    g.cmd.c[0].vtrip_armed = true;
    ticks(&g, 1);
    CHECK(g.r.c[0].running);
}

int main(void)
{
    RUN(start_waits_for_request_levels_and_the_disconnect);
    RUN(en_low_ends_run_and_connection_in_one_tick);
    RUN(host_stop_keeps_the_output_connected);
    RUN(open_ntc_refuses_a_start_an_output_above_the_target_does_not);
    RUN(a_disarmed_voltage_trip_does_not_latch_the_current_trip_does);
    RUN(a_stopped_converter_does_not_switch_with_the_voltage_trip_disarmed);
    RUN(open_ntc_on_a_running_converter_latches_both);
    RUN(dac_fault_request_latches_only_while_running);
    RUN(trip_edges_latch_only_when_armed_and_running);
    RUN(clamp_event_stops_only_its_own_output);
    RUN(discharge_only_while_stopped_and_one_tick_before_legs);
    RUN(status_hand_over_loses_no_bit);
    RUN(latch_stops_both_and_console_connect_only_when_stopped);
    RUN(stop_request_restarts_the_soft_start);
    RUN(a_discharge_owns_clamp_and_its_open_request_disconnects);
    RUN(stale_precision_readings_end_the_trim);
    RUN(a_trip_latches_even_with_a_stop_and_start_in_one_command);
    RUN(console_connect_stays_behind_en_and_discharge_open);
    RUN(a_trip_edge_on_a_clamped_output_is_no_trip);
    RUN(a_discharge_clamp_run_past_52_8mj_opens_at_once);
    return test_summary("rpbb_ctl");
}
