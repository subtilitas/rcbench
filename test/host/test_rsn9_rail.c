/**
 * @file
 * @brief The servo node(9x) servo rail state machine (shared/rsn9/rsn9_rail.c) against a
 *         model of the board (rsn9_fake.h): the rules F1, F6 to F9, F11 and F13
 *         of the servo node(9x) integration notes 10.1.
 *
 * Each rule has a case that fails when the rule is taken out of the
 * machine: a start from a VIN under 8.0V, FPWM with a USB source, a
 * gate path or discharge fault that a start does not find, the heartbeat
 * or CRIT_N path not tested, the start order changed, a set point above
 * 8.40V or a register that changed under the controller left running.
 * Board faults are the single-part faults of the safety chain (12.7).
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "rsn9_fake.h"

static fake_t F;
static rsn9_rail_t R;

static void setup(void)
{
    fake_init(&F);
    /* Port 1 reads 10mA with its switch off (offset or leakage): enough
     * for F9b's 2mA limit.  test f9b_without_a_load_is_skipped sets 0. */
    F.ina[0].ma[0] = 10;
    rsn9_rail_init(&R, &F.hw);
}

static rsn9_status_t status(void)
{
    rsn9_status_t s;
    rsn9_rail_status(&R, &s);
    return s;
}

/** Request the rail at @p mv and run 1.5s of board time, 1ms steps. */
static void start(uint16_t mv)
{
    rsn9_rail_request(&R, true, mv);
    fake_run(&F, &R, 1500u, 1u);
}

/** The rail stopped for @p why: RAIL_EN low, every port off. */
static void check_stopped(rsn9_reason_t why)
{
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_FAULT);
    CHECK_EQ(s.reason, why);
    CHECK(!F.rail_en);
    for (unsigned k = 0; k < RSN9_PORTS; ++k)
        CHECK(!F.port[k]);
    CHECK_EQ(s.ports, 0u);
}

/** RAIL_EN never went high. */
static void check_never_enabled(void)
{
    CHECK_EQ(fake_find(&F, 0u, EV_RAIL_EN, 0u, 0u, -1, 1), -1);
}

/* ------------------------------------------------------- whole start */

TEST_CASE(a_pack_start_runs_every_test_and_reaches_the_set_point)
{
    setup();
    rsn9_rail_port_enable(&R, 0u, true);
    rsn9_rail_port_enable(&R, 8u, true);
    start(6000u);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_RUN);
    CHECK_EQ(s.reason, RSN9_R_NONE);
    CHECK(s.tested);
    CHECK(F.rail_en);
    CHECK_NEAR(F.rail, 6000.0, 30.0);
    CHECK(F.port[0] && F.port[8] && !F.port[4]);
    CHECK_EQ(s.ports, 0x101u);
    CHECK_EQ(F.pauses, 1u);
    CHECK_EQ(F.pause_ms, 300u);
    CHECK(s.sw_fitted);
    /* The F9b limit is back at 4.0A and no flag is left. */
    CHECK_EQ(F.ina[0].crit[0], 0x3E80u);
    CHECK(fake_crit_n(&F));
}

TEST_CASE(a_start_stepped_every_10ms_reaches_run_as_well)
{
    setup();
    rsn9_rail_request(&R, true, 8400u);
    fake_run(&F, &R, 1500u, 10u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_NEAR(F.rail, 8401.0, 30.0);
}

/* --------------------------------------------------------------- F11 */

TEST_CASE(f11_the_start_follows_the_order_of_the_rule)
{
    setup();
    rsn9_rail_port_enable(&R, 2u, true);
    start(6000u);
    const int pd = fake_find(&F, 0u, EV_RD, 0u, 0x08u, 0x00, -1);
    const int ina_cfg = fake_find(&F, 0u, EV_WR, 0u, 0x42u, 0x00, 0x7007);
    const int ina_me = fake_find(&F, 0u, EV_RD, 0u, 0x42u, 0x0F, -1);
    const int step0 = fake_find(&F, 0u, EV_RD, 1u, 0x75u, -1, -1);
    const int en = fake_find(&F, 0u, EV_RAIL_EN, 0u, 0u, -1, 1);
    CHECK(pd >= 0 && pd < ina_cfg && ina_cfg < ina_me && ina_me < step0);
    CHECK(!F.ev[step0].ack);
    CHECK(step0 < en);
    /* After the acknowledge: IOUT_LIMIT, VOUT_FS, REF, VOUT_SR, CDC, MODE OE 0,
     * STATUS read, MODE OE 1. */
    const int ack = fake_find(&F, (unsigned)en, EV_RD, 1u, 0x75u, 0x06, -1);
    CHECK(F.ev[ack].ack);
    /* REF is one write from 00h carrying 01h as well. */
    static const uint8_t k_order[7] = {0x02u, 0x04u, 0x00u, 0x03u,
                                       0x05u, 0x06u, 0x06u};
    int at[7];
    int from = ack;
    for (unsigned i = 0; i < 7u; ++i) {
        at[i] = fake_find(&F, (unsigned)from + 1u, EV_WR, 1u, 0x75u, -1, -1);
        CHECK(at[i] > 0);
        if (at[i] < 0)
            return;
        CHECK_EQ(F.ev[at[i]].reg, k_order[i]);
        from = at[i];
    }
    CHECK_EQ(F.ev[at[1]].val, 0x01u);
    CHECK_EQ(F.ev[at[3]].val, 0x01u);
    CHECK_EQ(F.ev[at[4]].val, 0xF0u);
    CHECK_EQ(F.ev[at[5]].val, 0x30u);
    const int st = fake_find(&F, (unsigned)at[5], EV_RD, 1u, 0x75u, 0x07, -1);
    const int oe1 = at[6];
    CHECK(st > at[5] && st < oe1);
    CHECK_EQ(F.ev[oe1].val & 0x80u, 0x80u);
    /* No port before the last gate test is done. */
    const int port = fake_find(&F, 0u, EV_PORT, 0u, 2u, -1, 1);
    const int pause = fake_find(&F, 0u, EV_PAUSE, 0u, 0u, -1, -1);
    const int f9b = fake_find(&F, 0u, EV_WR, 0u, 0x40u, 0x07, 0x0008);
    CHECK(pause > oe1 && f9b > pause && port > f9b);
}

TEST_CASE(f11_every_gate_block_repeats_the_converter_set_up)
{
    setup();
    start(6000u);
    /* The first enable, and once after each of F7, F8 and F9b. */
    CHECK_EQ(fake_count(&F, EV_WR, 1u, 0x75u, 0x02, -1), 4u);
    CHECK_EQ(fake_count(&F, EV_WR, 1u, 0x75u, 0x04, 0x01), 4u);
}

TEST_CASE(f11_no_rail_enable_without_the_heartbeat)
{
    setup();
    F.display_on = false;
    F.now += 1000u;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_NO_HEARTBEAT);
}

TEST_CASE(f11_no_rail_enable_with_crit_n_low)
{
    setup();
    F.crit_line_low = true;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_CRIT);
}

TEST_CASE(f11_no_rail_enable_until_every_ina3221_holds_its_limits)
{
    setup();
    F.ina[2].drop_crit = true;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_INA_SETUP);
    setup();
    F.ina[1].present = false;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_INA_SETUP);
}

TEST_CASE(f11_a_silent_converter_stops_after_10ms)
{
    setup();
    F.tps_dead = true;
    rsn9_rail_request(&R, true, 6000u);
    fake_run(&F, &R, 9u, 1u);
    CHECK_EQ(status().state, RSN9_ST_ACK);
    CHECK(F.rail_en);
    fake_run(&F, &R, 3u, 1u);
    check_stopped(RSN9_R_NO_ACK);
}

TEST_CASE(f11_iout_limit_follows_the_source)
{
    setup();
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x02u), 0xFFu); /* pack: 6.35A */
    CHECK_EQ(status().ilim_ma, 6350u);
    setup();
    fake_usb(&F, 4u, 10u); /* 15V 3.0A: 4.403A -> code 88 */
    F.vin = 15000u;
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x02u), 0x80u | 88u);
    setup();
    F.husb_present = false; /* 3A x 12V: 3.439A -> code 68 */
    F.vin = 12000u;
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x02u), 0x80u | 68u);
    CHECK(!status().contract.read_ok);
}

/* ---------------------------------------------------------------- F1 */

TEST_CASE(f1_no_start_under_8v0)
{
    setup();
    F.vin = 7999u;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_VIN_LOW);
    CHECK_EQ(fake_find(&F, 0u, EV_RD, 1u, 0x75u, -1, -1), -1);
}

TEST_CASE(f1_vin_read_again_as_rail_en_goes_high)
{
    setup();
    /* The step's own reading passes; the one before RAIL_EN does not. */
    F.vin_late = 7999u;
    F.vin_reads_left = 1u;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_VIN_LOW);
}

TEST_CASE(f1_vin_under_8v0_stops_a_running_rail_at_the_next_step)
{
    setup();
    rsn9_rail_port_enable(&R, 1u, true);
    start(6000u);
    CHECK(F.rail_en && F.port[1]);
    F.vin = 7999u;
    fake_run(&F, &R, 1u, 1u);
    check_stopped(RSN9_R_VIN_LOW);
}

TEST_CASE(f1_vin_under_8v0_during_a_gate_test_stops_the_start)
{
    setup();
    rsn9_rail_request(&R, true, 6000u);
    fake_run(&F, &R, 100u, 1u); /* inside F8 */
    CHECK_EQ(status().state, RSN9_ST_F8);
    F.vin = 7500u;
    fake_run(&F, &R, 1u, 1u);
    check_stopped(RSN9_R_VIN_LOW);
}

/* ---------------------------------------------------------------- F6 */

TEST_CASE(f6_fpwm_with_a_pack)
{
    setup();
    start(6000u);
    CHECK(status().fpwm);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB2u);
}

TEST_CASE(f6_pfm_with_a_usb_source)
{
    setup();
    fake_usb(&F, 6u, 10u);
    F.vin = 20000u;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK(!status().fpwm);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB0u);
}

TEST_CASE(f6_pfm_without_a_readable_husb238)
{
    setup();
    F.husb_present = false;
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB0u);
}

TEST_CASE(f6_pfm_above_the_pack_range)
{
    setup();
    F.vin = 22000u;
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB0u);
}

TEST_CASE(f6_a_usb_source_attached_while_running_returns_to_pfm)
{
    setup();
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB2u);
    fake_usb(&F, 6u, 10u);
    fake_run(&F, &R, RSN9_PD_POLL_MS + 1u, 1u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB0u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    /* Detached again: FPWM returns at the next poll. */
    F.husb[1] = 0u;
    fake_run(&F, &R, RSN9_PD_POLL_MS + 1u, 1u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB2u);
}

TEST_CASE(f6_vin_leaving_the_pack_range_returns_to_pfm_at_once)
{
    setup();
    start(6000u);
    F.vin = 21500u;
    fake_run(&F, &R, 1u, 1u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB0u);
}

/* ---------------------------------------------------------------- F7 */

TEST_CASE(f7_step0_a_converter_answering_with_rail_en_low_is_held)
{
    setup();
    F.q402_gd = true;
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_F7_STEP0);
    /* Held until init: off and on again does not start. */
    rsn9_rail_request(&R, false, 6000u);
    start(6000u);
    check_stopped(RSN9_R_F7_STEP0);
    check_never_enabled();
}

TEST_CASE(f7_step1_a_gate_stuck_high_is_found)
{
    setup();
    F.gate_stuck_from = F.now + 3u; /* after step 0 */
    start(6000u);
    check_stopped(RSN9_R_F7_GATE);
    CHECK(F.rail > 4000.0);
    CHECK(!status().tested);
}

TEST_CASE(f7_step1_an_open_discharge_is_found)
{
    setup();
    F.dis_open = true;
    start(6000u);
    check_stopped(RSN9_R_F7_DISCHARGE);
    CHECK_EQ(F.pauses, 0u);
}

TEST_CASE(f7_step1_runs_again_at_every_later_start)
{
    setup();
    start(6000u);
    CHECK(status().tested);
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 200u, 1u);
    F.dis_open = true;
    start(6000u);
    check_stopped(RSN9_R_F7_DISCHARGE);
    /* A later start does not repeat F8. */
    CHECK_EQ(F.pauses, 1u);
}

TEST_CASE(f7_a_later_start_without_fault_runs_f7_only)
{
    setup();
    start(6000u);
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 200u, 1u);
    const unsigned from = F.nev;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(F.pauses, 1u);
    /* Enable, F7 block, enable again. */
    const int on1 = fake_find(&F, from, EV_RAIL_EN, 0u, 0u, -1, 1);
    const int off = fake_find(&F, (unsigned)on1, EV_RAIL_EN, 0u, 0u, -1, 0);
    const int on2 = fake_find(&F, (unsigned)off, EV_RAIL_EN, 0u, 0u, -1, 1);
    CHECK(on1 >= 0 && off > on1 && on2 > off);
    CHECK_EQ(fake_find(&F, from, EV_WR, 0u, 0x40u, 0x07, 0x0008), -1);
}

/* ---------------------------------------------------------------- F8 */

TEST_CASE(f8_a_monostable_stuck_high_is_found)
{
    setup();
    F.mono_stuck = true;
    start(6000u);
    check_stopped(RSN9_R_F8_HEARTBEAT);
    CHECK_EQ(F.pauses, 1u);
}

TEST_CASE(f8_passes_at_the_longest_monostable_pulse)
{
    setup();
    F.tw = 211u;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
}

TEST_CASE(f8_a_heartbeat_that_does_not_return_stops_the_start)
{
    setup();
    rsn9_rail_request(&R, true, 6000u);
    fake_run(&F, &R, 100u, 1u);
    CHECK_EQ(status().state, RSN9_ST_F8);
    F.display_on = false;
    fake_run(&F, &R, 1000u, 1u);
    check_stopped(RSN9_R_NO_HEARTBEAT);
}

/* ---------------------------------------------------------------- F9 */

TEST_CASE(f9a_a_shorted_discharge_is_found)
{
    setup();
    F.dis_short = true;
    start(6000u);
    check_stopped(RSN9_R_F9A_LOAD);
}

TEST_CASE(f9a_writes_oe_0_and_dischg_0_then_oe_1)
{
    setup();
    start(6000u);
    const int off = fake_find(&F, 0u, EV_WR, 1u, 0x75u, 0x06, 0x20);
    CHECK(off >= 0);
    const int back = fake_find(&F, (unsigned)off, EV_WR, 1u, 0x75u, 0x06, 0xB0);
    CHECK(back > off);
    CHECK(F.ev[back].t - F.ev[off].t >= RSN9_F9A_MS);
}

TEST_CASE(f9b_a_crit_n_input_that_does_not_block_is_found)
{
    setup();
    F.crit_ignored = true;
    start(6000u);
    check_stopped(RSN9_R_F9B_GATE);
}

/** Run until the machine is in @p st, at most 1.5s. */
static void run_until(rsn9_state_t st)
{
    for (unsigned i = 0; i < 1500u && status().state != st; ++i)
        fake_run(&F, &R, 1u, 1u);
    CHECK_EQ(status().state, st);
}

TEST_CASE(f9b_an_alert_that_does_not_clear_is_found)
{
    setup();
    rsn9_rail_request(&R, true, 6000u);
    run_until(RSN9_ST_F9B);
    F.ina[0].ma[0] = 4500; /* port 1 over its limit once it returns */
    fake_run(&F, &R, 100u, 1u);
    check_stopped(RSN9_R_INA_CLEAR);
    rsn9_rail_request(&R, false, 6000u);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
}

TEST_CASE(f9b_a_limit_that_does_not_return_stops_the_start)
{
    setup();
    rsn9_rail_request(&R, true, 6000u);
    run_until(RSN9_ST_F9B);
    F.ina[0].drop_crit = true;
    fake_run(&F, &R, 100u, 1u);
    check_stopped(RSN9_R_INA_SETUP);
}

/* --------------------------------------------------------------- F13 */

TEST_CASE(f13_a_set_point_above_8v40_writes_063fh)
{
    setup();
    start(12000u);
    CHECK_EQ(status().set_mv, 8400u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x00u), 0x3Fu);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x01u), 0x06u);
    rsn9_rail_request(&R, true, 9500u);
    fake_run(&F, &R, 10u, 1u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x01u), 0x06u);
    CHECK(F.rail < 8500.0);
}

TEST_CASE(f13_a_changed_ref_stops_the_rail_within_100ms)
{
    setup();
    rsn9_rail_port_enable(&R, 3u, true);
    start(6000u);
    F.tps.reg[1] = 0x07u;
    fake_run(&F, &R, RSN9_CHECK_MS, 1u);
    check_stopped(RSN9_R_REF_MISMATCH);
}

TEST_CASE(f13_a_ref_write_that_does_not_read_back_stops_the_start)
{
    setup();
    F.ref_drift = true;
    start(6000u);
    check_stopped(RSN9_R_REF_MISMATCH);
}

TEST_CASE(f13_rail_above_9v0_stops_the_rail)
{
    setup();
    start(8400u);
    F.rail_force = 9100.0;
    fake_run(&F, &R, 2u, 1u);
    check_stopped(RSN9_R_RAIL_HIGH);
}

TEST_CASE(f13_a_set_point_change_while_running_is_read_back)
{
    setup();
    start(6000u);
    rsn9_rail_request(&R, true, 7400u);
    fake_run(&F, &R, 20u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_NEAR(F.rail, 7400.0, 30.0);
    F.ref_drift = true;
    rsn9_rail_request(&R, true, 5000u);
    fake_run(&F, &R, 2u, 1u);
    check_stopped(RSN9_R_REF_MISMATCH);
}

/* ------------------------------------------------------ while running */

TEST_CASE(a_lost_heartbeat_stops_the_rail)
{
    setup();
    rsn9_rail_port_enable(&R, 0u, true);
    start(6000u);
    F.display_on = false;
    fake_run(&F, &R, 400u, 1u);
    check_stopped(RSN9_R_NO_HEARTBEAT);
}

TEST_CASE(a_critical_alert_names_its_port)
{
    setup();
    rsn9_rail_port_enable(&R, 4u, true);
    start(6000u);
    F.ina[1].ma[1] = 4500;
    fake_run(&F, &R, 2u, 1u);
    check_stopped(RSN9_R_CRIT);
    CHECK_EQ(status().crit_port, 4u);
}

TEST_CASE(a_converter_fault_stops_and_a_current_limit_does_not)
{
    setup();
    start(6000u);
    tps55285_target_set_faults(&F.tps, TPS55285_STATUS_OCP);
    fake_run(&F, &R, 2u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(status().conv_status & 0x40u, 0x40u);
    tps55285_target_set_faults(&F.tps, TPS55285_STATUS_SCP);
    fake_run(&F, &R, 2u, 1u);
    check_stopped(RSN9_R_CONV_FAULT);
}

TEST_CASE(a_converter_reset_while_running_holds_and_restarts)
{
    setup();
    rsn9_rail_port_enable(&R, 2u, true);
    start(6000u);
    tps55285_target_set_en(&F.tps, false);
    tps55285_target_set_en(&F.tps, true);
    fake_run(&F, &R, RSN9_CHECK_MS, 1u);
    CHECK_EQ(status().state, RSN9_ST_HOLD);
    CHECK_EQ(status().reason, RSN9_R_GATE_BLOCK);
    CHECK(!F.rail_en && !F.port[2]);
    fake_run(&F, &R, 300u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(status().restarts, 1u);
    CHECK(F.port[2]);
}

TEST_CASE(rail_en_dropped_by_the_firmware_holds_until_the_cut_clears)
{
    setup();
    rsn9_rail_port_enable(&R, 2u, true);
    start(6000u);
    const unsigned from = F.nev;
    F.cut = true; /* a flash write: RAIL_EN low outside the machine */
    fake_run(&F, &R, 150u, 1u);
    CHECK_EQ(status().state, RSN9_ST_HOLD);
    CHECK(!F.port[2]);
    CHECK(F.rail < 1000.0);
    /* Refused enables while the cut stands: still HOLD, no failure. */
    fake_run(&F, &R, 1000u, 1u);
    CHECK_EQ(status().state, RSN9_ST_HOLD);
    CHECK(status().restarts >= 5u);
    CHECK_EQ(fake_find(&F, from, EV_PORT, 0u, 2u, -1, 1), -1);
    F.cut = false;
    const unsigned clear = F.nev;
    fake_run(&F, &R, 400u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK(F.port[2]);
    /* F7 step 1 ran before the port: the converter set up twice, first at
     * 5.0V (REF 0397h), with RAIL_EN low between the two. */
    unsigned setups = 0u;
    for (unsigned i = clear; i < F.nev; ++i)
        if (F.ev[i].kind == EV_WR && F.ev[i].bus == 1u && F.ev[i].reg == 0x02u)
            ++setups;
    CHECK_EQ(setups, 2u);
    const int test_ref = fake_find(&F, clear, EV_WR, 1u, 0x75u, 0x00, 0x97);
    const int port = fake_find(&F, clear, EV_PORT, 0u, 2u, -1, 1);
    CHECK(test_ref >= 0 && port > test_ref);
    CHECK(fake_find(&F, (unsigned)test_ref, EV_RAIL_EN, 0u, 0u, -1, 0) < port);
}

TEST_CASE(rail_en_dropped_with_the_rail_requested_off_stays_off)
{
    setup();
    start(6000u);
    F.cut = true;
    fake_run(&F, &R, 150u, 1u);
    CHECK_EQ(status().state, RSN9_ST_HOLD);
    rsn9_rail_request(&R, false, 6000u);
    CHECK_EQ(status().state, RSN9_ST_OFF);
    F.cut = false;
    const unsigned from = F.nev;
    fake_run(&F, &R, 500u, 1u);
    CHECK_EQ(fake_find(&F, from, EV_RAIL_EN, 0u, 0u, -1, 1), -1);
}

TEST_CASE(a_refused_enable_at_the_first_start_is_en_refused)
{
    setup();
    F.cut = true;
    start(6000u);
    check_stopped(RSN9_R_EN_REFUSED);
    CHECK_EQ(status().restarts, 0u);
    CHECK_EQ(F.refused, 1u);
    check_never_enabled();
}

TEST_CASE(vin_low_during_hold_stops_the_rail)
{
    setup();
    start(6000u);
    F.cut = true;
    fake_run(&F, &R, 150u, 1u);
    F.vin = 7000u;
    fake_run(&F, &R, 2u, 1u);
    check_stopped(RSN9_R_VIN_LOW);
}

TEST_CASE(ports_switch_only_in_run_and_from_2v7)
{
    setup();
    rsn9_rail_port_enable(&R, 5u, true);
    start(2500u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK(!F.port[5]);
    rsn9_rail_request(&R, true, 3000u);
    fake_run(&F, &R, 5u, 1u);
    CHECK(F.port[5]);
    rsn9_rail_port_enable(&R, 5u, false);
    CHECK(!F.port[5]);
    rsn9_rail_port_enable(&R, 9u, true);
    CHECK_EQ(R.port_req, 0u);
}

TEST_CASE(off_clears_a_failure_that_is_not_a_gate_test)
{
    setup();
    F.vin = 7000u;
    start(6000u);
    check_stopped(RSN9_R_VIN_LOW);
    rsn9_rail_request(&R, true, 6000u);
    fake_run(&F, &R, 10u, 1u);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
    rsn9_rail_request(&R, false, 6000u);
    CHECK_EQ(status().state, RSN9_ST_OFF);
    CHECK_EQ(status().reason, RSN9_R_NONE);
    F.vin = 16800u;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
}

TEST_CASE(a_port_limit_is_written_at_the_next_start)
{
    setup();
    rsn9_rail_set_crit(&R, 7u, 2000u);
    rsn9_rail_set_crit(&R, 6u, 0u);
    rsn9_rail_set_crit(&R, 12u, 1u);
    start(6000u);
    CHECK_EQ(F.ina[2].crit[1], 0x1F40u);
    CHECK_EQ(F.ina[2].crit[0], 0x3E80u);
}

TEST_CASE(a_board_without_port_switches_never_enables_the_rail)
{
    setup();
    F.sw_fitted = false;
    rsn9_rail_port_enable(&R, 0u, true);
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_NO_SWITCHES);
    /* No write, no converter access, no gate test, no pause: the only
     * bus traffic is the BEC check's bus-voltage reads. */
    for (unsigned i = 0; i < F.nev; ++i) {
        const ev_t *e = &F.ev[i];
        CHECK_EQ(e->kind, EV_RD);
        CHECK_EQ(e->bus, RSN9_BUS_I2C0);
        CHECK(e->addr >= RSN9_ADDR_INA && e->addr <= RSN9_ADDR_INA + 2u);
        CHECK(e->reg == 0x02u || e->reg == 0x04u || e->reg == 0x06u);
    }
    CHECK_EQ(F.pauses, 0u);
    CHECK(!status().sw_fitted);
    /* Off and on again: still refused. */
    rsn9_rail_request(&R, false, 6000u);
    CHECK_EQ(status().state, RSN9_ST_OFF);
    start(6000u);
    check_never_enabled();
    check_stopped(RSN9_R_NO_SWITCHES);
}

TEST_CASE(f9b_without_a_load_is_skipped_and_the_rail_starts)
{
    setup();
    F.ina[0].ma[0] = 0;
    start(6000u);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_RUN);
    CHECK(s.tested && s.f9b_skipped);
    CHECK_EQ(F.ina[0].crit[0], 0x3E80u);
    /* No CRIT_N block: the converter set up after F7 and F8 only. */
    CHECK_EQ(fake_count(&F, EV_WR, 1u, 0x75u, 0x02, -1), 3u);
    CHECK_NEAR(F.rail, 6000.0, 30.0);
}

TEST_CASE(f9b_with_a_load_runs_and_clears_the_skip)
{
    setup();
    start(6000u);
    CHECK(!status().f9b_skipped);
    CHECK_EQ(fake_count(&F, EV_WR, 1u, 0x75u, 0x02, -1), 4u);
}

TEST_CASE(the_enable_to_ack_time_is_reported)
{
    setup();
    F.vcc_ms = 4u;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(status().ack_ms, 4u);
    setup();
    F.vcc_ms = 12u;
    start(6000u);
    check_stopped(RSN9_R_NO_ACK);
}

TEST_CASE(a_new_contract_rewrites_iout_limit)
{
    setup();
    start(6000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x02u), 0xFFu);
    /* 12V 2.0A: (24W - 3.9W) x 0.90 / 8.40V = 2.153A, code 43. */
    fake_usb(&F, 3u, 6u);
    F.vin = 12000u;
    fake_run(&F, &R, RSN9_PD_POLL_MS + 1u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x02u), 0x80u | 43u);
    CHECK_EQ(status().ilim_ma, 2153u);
    /* A higher contract raises it again: 20V 3.0A, 6.010A, code 120. */
    fake_usb(&F, 6u, 10u);
    F.vin = 20000u;
    fake_run(&F, &R, RSN9_PD_POLL_MS + 1u, 1u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x02u), 0x80u | 120u);
    CHECK_EQ(status().ilim_ma, 6010u);
    fake_run(&F, &R, 2u * RSN9_CHECK_MS, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
}

TEST_CASE(a_reset_converter_is_not_enabled_by_a_mode_change)
{
    setup();
    rsn9_rail_port_enable(&R, 0u, true);
    start(3000u);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u), 0xB2u);
    fake_run(&F, &R, 1u, 1u); /* just after a read-back: none due for 99ms */
    tps55285_target_set_en(&F.tps, false);
    tps55285_target_set_en(&F.tps, true);
    const unsigned from = F.nev;
    F.vin = 21500u; /* F6 now wants PFM */
    fake_run(&F, &R, 1u, 1u);
    CHECK_EQ(fake_find(&F, from, EV_WR, 1u, 0x75u, 0x06, -1), -1);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x06u) & 0x80u, 0u);
    CHECK_EQ(status().state, RSN9_ST_HOLD);
    CHECK(!F.port[0]);
}

TEST_CASE(ref_never_passes_063fh_across_the_high_byte)
{
    setup();
    start(8400u);
    static const uint16_t k_mv[] = {8000u, 8400u, 4000u, 8400u, 2000u, 8350u,
                                    7950u, 8400u};
    for (unsigned i = 0; i < sizeof k_mv / sizeof k_mv[0]; ++i) {
        rsn9_rail_request(&R, true, k_mv[i]);
        fake_run(&F, &R, 50u, 1u);
        CHECK_EQ(status().state, RSN9_ST_RUN);
    }
    CHECK(F.vref_max <= 0x063Fu);
    CHECK_EQ(tps55285_target_reg(&F.tps, 0x00u), 0x3Fu);
}

TEST_CASE(a_converter_register_that_does_not_take_its_value_stops_the_start)
{
    setup();
    F.drop_reg = 0x02; /* IOUT_LIMIT stays at its reset value */
    start(6000u);
    check_stopped(RSN9_R_CONV_WRITE);
}

/* ------------------------------------------------- port-switch check */

/** Index of the first PORT_EN high of port @p k after @p from; -1 for none. */
static int port_on_at(unsigned from, uint8_t k)
{
    return fake_find(&F, from, EV_PORT, 0u, k, -1, 1);
}

TEST_CASE(ports_the_check_finds_every_switch_after_f9_at_5v0)
{
    setup();
    start(6000u);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_RUN);
    CHECK(s.ports_checked);
    CHECK_EQ(s.ports_found, 0x1FFu);
    CHECK(!s.sw_mismatch);
    CHECK_EQ(s.tests_run, RSN9_TEST_ALL);
    for (unsigned k = 0; k < RSN9_PORTS; ++k) {
        CHECK(s.port_on_mv[k] > 4000u);
        CHECK(s.port_off_mv[k] < 500u);
    }
    /* After F9b's limit returned, before the set point: every port once,
     * in order, at 5.0V. */
    const int f9b_back = fake_find(&F, 0u, EV_WR, 0u, 0x40u, 0x07, 0x3E80);
    const int p0 = port_on_at((unsigned)f9b_back, 0u);
    CHECK(f9b_back >= 0 && p0 > f9b_back);
    int prev = p0;
    for (uint8_t k = 1u; k < RSN9_PORTS; ++k) {
        const int at = port_on_at((unsigned)prev, k);
        CHECK(at > prev);
        prev = at;
    }
}

TEST_CASE(ports_a_missing_switch_is_reported_and_never_switched)
{
    setup();
    F.sw_present[3] = false;
    rsn9_rail_port_enable(&R, 3u, true);
    rsn9_rail_port_enable(&R, 4u, true);
    start(6000u);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_RUN);
    CHECK_EQ(s.ports_found, 0x1F7u);
    CHECK(s.sw_mismatch);
    CHECK(s.port_on_mv[3] < 500u);
    /* The measurement wins: port 4 runs, port 3 stays off. */
    CHECK(F.port[4]);
    CHECK(!F.port[3]);
    CHECK_EQ(s.ports, 0x010u);
}

TEST_CASE(ports_a_switch_conducting_with_en_low_stops_the_start)
{
    setup();
    F.sw_short[5] = true;
    start(6000u);
    check_stopped(RSN9_R_PORT_SHORT);
    CHECK_EQ(status().port_fault, 5u);
    CHECK(!status().ports_checked);
    /* Held: a new request does not start the rail. */
    rsn9_rail_request(&R, false, 6000u);
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_FAULT);
    CHECK_EQ(status().reason, RSN9_R_PORT_SHORT);
}

TEST_CASE(ports_a_switch_that_stays_on_after_en_low_stops_the_start)
{
    setup();
    F.port_tau_ms = 1.0e9; /* no fall at all after EN low */
    start(6000u);
    check_stopped(RSN9_R_PORT_SHORT);
    CHECK_EQ(status().port_fault, 0u);
}

TEST_CASE(ports_a_slow_fall_after_en_low_counts_as_off)
{
    setup();
    F.port_tau_ms = 30.0; /* a servo's capacitance on the port */
    start(6000u);
    const rsn9_status_t s = status();
    CHECK_EQ(s.state, RSN9_ST_RUN);
    CHECK_EQ(s.ports_found, 0x1FFu);
    CHECK(s.port_off_mv[0] > 500u);
}

TEST_CASE(ports_no_switch_found_refuses_the_rail)
{
    setup();
    for (unsigned k = 0; k < RSN9_PORTS; ++k)
        F.sw_present[k] = false;
    start(6000u);
    check_stopped(RSN9_R_NO_SWITCHES);
    CHECK(status().ports_checked);
    CHECK_EQ(status().ports_found, 0u);
    rsn9_rail_request(&R, false, 6000u);
    const unsigned from = F.nev;
    start(6000u);
    CHECK_EQ(status().reason, RSN9_R_NO_SWITCHES);
    CHECK_EQ(fake_find(&F, from, EV_RAIL_EN, 0u, 0u, -1, 1), -1);
}

TEST_CASE(ports_the_check_runs_on_the_first_start_only)
{
    setup();
    start(6000u);
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 100u, 1u);
    const unsigned from = F.nev;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK_EQ(fake_find(&F, from, EV_PORT, 0u, 0u, -1, 1), -1);
    CHECK_EQ(status().tests_run, RSN9_TEST_F7);
}

TEST_CASE(reasons_have_names)
{
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_NONE), "NONE");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_GATE_BLOCK), "GATE BLOCK");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_F9B_DISCHARGE), "F9B DISCHARGE");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_NO_SWITCHES), "PORT SWITCHES NOT FITTED");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_EN_REFUSED), "EN REFUSED");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_PORT_SHORT), "PORT SHORT");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_TEST_RUNNING), "TEST RUNNING");
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_COUNT), "?");
}

/* ------------------------------------------------- BEC check freshness */

TEST_CASE(a_source_plugged_in_after_the_port_check_is_read_before_run_closes)
{
    setup();
    F.port_tau_ms = 1.0;
    fake_run(&F, &R, 100u, 1u);         /* OFF: every port read clear */
    CHECK((status().bec_read & 0x010u) != 0u);
    rsn9_rail_port_enable(&R, 4u, true);
    rsn9_rail_request(&R, true, 6000u);
    /* The port check past port 4's off reading, then the source. */
    for (unsigned i = 0u; i < 3000u
         && !(R.state == RSN9_ST_PORTS && R.port_k > 4u); ++i)
        fake_run(&F, &R, 1u, 1u);
    CHECK(R.state == RSN9_ST_PORTS && R.port_k > 4u);
    F.port_force[4] = 5000.0;
    F.port_ever[4] = false;
    fake_run(&F, &R, 1500u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    CHECK(!F.port_ever[4]);
    CHECK_EQ(status().bec & 0x010u, 0x010u);
}

TEST_CASE(a_port_on_for_one_step_is_read_anew_before_it_closes_again)
{
    setup();
    F.port_tau_ms = 1.0;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    fake_run(&F, &R, 100u, 1u);
    (void)rsn9_rail_take_opened(&R);
    rsn9_rail_port_enable(&R, 4u, true);
    fake_run(&F, &R, 1u, 1u);           /* closed in this step */
    CHECK(F.port[4]);
    rsn9_rail_port_enable(&R, 4u, false);   /* open before the next */
    CHECK_EQ(rsn9_rail_take_opened(&R), 0x010u);
    CHECK_EQ(rsn9_rail_take_opened(&R), 0u);
    F.port_force[4] = 5000.0;           /* plugged in at once */
    F.port_ever[4] = false;
    rsn9_rail_port_enable(&R, 4u, true);
    fake_run(&F, &R, 500u, 1u);
    CHECK(!F.port_ever[4]);
    CHECK_EQ(status().bec & 0x010u, 0x010u);
}

TEST_CASE(a_silent_ina3221_keeps_its_ports_off_and_stops_the_rail)
{
    setup();
    F.port_tau_ms = 1.0;
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    fake_run(&F, &R, 100u, 1u);
    CHECK((status().bec_read & 0x010u) != 0u);
    /* Silent for 360ms: no port of it switched on, the rail runs on. */
    F.ina[1].present = false;
    fake_run(&F, &R, RSN9_BEC_MS + 10u, 1u);
    CHECK_EQ(status().bec_read & 0x038u, 0u);
    rsn9_rail_port_enable(&R, 4u, true);
    fake_run(&F, &R, 300u, 1u);
    CHECK(!F.port[4]);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    F.ina[1].present = true;
    fake_run(&F, &R, 100u, 1u);
    CHECK(F.port[4]);
    rsn9_rail_port_enable(&R, 4u, false);
    /* Silent for RSN9_INA_LOST_N rounds: all off, INA LOST. */
    rsn9_rail_port_enable(&R, 0u, true);
    fake_run(&F, &R, 100u, 1u);
    CHECK(F.port[0]);
    F.ina[1].present = false;
    fake_run(&F, &R, RSN9_INA_LOST_N * RSN9_BEC_MS + RSN9_BEC_MS, 1u);
    check_stopped(RSN9_R_INA_LOST);
    CHECK_STR_EQ(rsn9_reason_name(RSN9_R_INA_LOST), "INA LOST");
}

TEST_CASE(ina_misses_count_from_the_entry_into_run)
{
    setup();
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    F.ina[1].present = false;
    fake_run(&F, &R, (RSN9_INA_LOST_N + 1u) * RSN9_BEC_MS, 1u);
    check_stopped(RSN9_R_INA_LOST);
    fake_run(&F, &R, 2000u, 1u);        /* FAULT, the part still silent */
    F.ina[1].present = true;
    rsn9_rail_request(&R, false, 6000u);
    fake_run(&F, &R, 1u, 1u);
    rsn9_rail_request(&R, true, 6000u);
    for (unsigned i = 0u; i < 3000u && R.state != RSN9_ST_RUN; ++i)
        fake_run(&F, &R, 1u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    /* One failed round in the first RUN rounds does not stop it. */
    F.ina[1].present = false;
    for (unsigned i = 0u; i < 200u && R.ina_miss[1] == 0u; ++i)
        fake_run(&F, &R, 1u, 1u);
    CHECK_EQ(R.ina_miss[1], 1u);
    F.ina[1].present = true;
    fake_run(&F, &R, 500u, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    /* RSN9_INA_LOST_N in a row do. */
    F.ina[1].present = false;
    fake_run(&F, &R, (RSN9_INA_LOST_N - 1u) * RSN9_BEC_MS, 1u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    fake_run(&F, &R, 2u * RSN9_BEC_MS, 1u);
    check_stopped(RSN9_R_INA_LOST);
}

TEST_CASE(a_part_with_every_port_on_is_still_read_each_round)
{
    setup();
    start(6000u);
    CHECK_EQ(status().state, RSN9_ST_RUN);
    fake_run(&F, &R, 100u, 1u);
    for (uint8_t k = 3u; k < 6u; ++k)
        rsn9_rail_port_enable(&R, k, true);
    fake_run(&F, &R, 100u, 1u);
    CHECK(F.port[3] && F.port[4] && F.port[5]);
    F.ina[1].present = false;
    fake_run(&F, &R, (RSN9_INA_LOST_N + 1u) * RSN9_BEC_MS, 1u);
    check_stopped(RSN9_R_INA_LOST);
}

int main(void)
{
    RUN(a_pack_start_runs_every_test_and_reaches_the_set_point);
    RUN(a_start_stepped_every_10ms_reaches_run_as_well);
    RUN(f11_the_start_follows_the_order_of_the_rule);
    RUN(f11_every_gate_block_repeats_the_converter_set_up);
    RUN(f11_no_rail_enable_without_the_heartbeat);
    RUN(f11_no_rail_enable_with_crit_n_low);
    RUN(f11_no_rail_enable_until_every_ina3221_holds_its_limits);
    RUN(f11_a_silent_converter_stops_after_10ms);
    RUN(f11_iout_limit_follows_the_source);
    RUN(f1_no_start_under_8v0);
    RUN(f1_vin_read_again_as_rail_en_goes_high);
    RUN(f1_vin_under_8v0_stops_a_running_rail_at_the_next_step);
    RUN(f1_vin_under_8v0_during_a_gate_test_stops_the_start);
    RUN(f6_fpwm_with_a_pack);
    RUN(f6_pfm_with_a_usb_source);
    RUN(f6_pfm_without_a_readable_husb238);
    RUN(f6_pfm_above_the_pack_range);
    RUN(f6_a_usb_source_attached_while_running_returns_to_pfm);
    RUN(f6_vin_leaving_the_pack_range_returns_to_pfm_at_once);
    RUN(f7_step0_a_converter_answering_with_rail_en_low_is_held);
    RUN(f7_step1_a_gate_stuck_high_is_found);
    RUN(f7_step1_an_open_discharge_is_found);
    RUN(f7_step1_runs_again_at_every_later_start);
    RUN(f7_a_later_start_without_fault_runs_f7_only);
    RUN(f8_a_monostable_stuck_high_is_found);
    RUN(f8_passes_at_the_longest_monostable_pulse);
    RUN(f8_a_heartbeat_that_does_not_return_stops_the_start);
    RUN(f9a_a_shorted_discharge_is_found);
    RUN(f9a_writes_oe_0_and_dischg_0_then_oe_1);
    RUN(f9b_a_crit_n_input_that_does_not_block_is_found);
    RUN(f9b_an_alert_that_does_not_clear_is_found);
    RUN(f9b_a_limit_that_does_not_return_stops_the_start);
    RUN(f13_a_set_point_above_8v40_writes_063fh);
    RUN(f13_a_changed_ref_stops_the_rail_within_100ms);
    RUN(f13_a_ref_write_that_does_not_read_back_stops_the_start);
    RUN(f13_rail_above_9v0_stops_the_rail);
    RUN(f13_a_set_point_change_while_running_is_read_back);
    RUN(a_lost_heartbeat_stops_the_rail);
    RUN(a_critical_alert_names_its_port);
    RUN(a_converter_fault_stops_and_a_current_limit_does_not);
    RUN(a_converter_reset_while_running_holds_and_restarts);
    RUN(rail_en_dropped_by_the_firmware_holds_until_the_cut_clears);
    RUN(rail_en_dropped_with_the_rail_requested_off_stays_off);
    RUN(a_refused_enable_at_the_first_start_is_en_refused);
    RUN(vin_low_during_hold_stops_the_rail);
    RUN(ports_switch_only_in_run_and_from_2v7);
    RUN(off_clears_a_failure_that_is_not_a_gate_test);
    RUN(a_port_limit_is_written_at_the_next_start);
    RUN(a_board_without_port_switches_never_enables_the_rail);
    RUN(f9b_without_a_load_is_skipped_and_the_rail_starts);
    RUN(f9b_with_a_load_runs_and_clears_the_skip);
    RUN(the_enable_to_ack_time_is_reported);
    RUN(a_new_contract_rewrites_iout_limit);
    RUN(a_reset_converter_is_not_enabled_by_a_mode_change);
    RUN(ref_never_passes_063fh_across_the_high_byte);
    RUN(a_converter_register_that_does_not_take_its_value_stops_the_start);
    RUN(ports_the_check_finds_every_switch_after_f9_at_5v0);
    RUN(ports_a_missing_switch_is_reported_and_never_switched);
    RUN(a_source_plugged_in_after_the_port_check_is_read_before_run_closes);
    RUN(a_port_on_for_one_step_is_read_anew_before_it_closes_again);
    RUN(a_silent_ina3221_keeps_its_ports_off_and_stops_the_rail);
    RUN(ina_misses_count_from_the_entry_into_run);
    RUN(a_part_with_every_port_on_is_still_read_each_round);
    RUN(ports_a_switch_conducting_with_en_low_stops_the_start);
    RUN(ports_a_switch_that_stays_on_after_en_low_stops_the_start);
    RUN(ports_a_slow_fall_after_en_low_counts_as_off);
    RUN(ports_no_switch_found_refuses_the_rail);
    RUN(ports_the_check_runs_on_the_first_start_only);
    RUN(reasons_have_names);
    return test_summary("rsn9_rail");
}
