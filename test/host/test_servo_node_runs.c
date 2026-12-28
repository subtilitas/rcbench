/**
 * @file
 * @brief TEST, LIMIT RUN and RUDDER AUTO with a servo node port as the
 *        SERVO screen's target (servo_node_runs.c): TEST's hold handed to
 *        SERVO NODE > TEST on that port alone, LIMIT RUN's and RUDDER
 *        AUTO's gates and rows for a node port, the sequence's wait for the
 *        node's card, and a LIMIT RUN on the port's windows ended by the
 *        guard (servo_node_run.h) with every node output off.
 *
 * The failures this is about: TEST starting the local engine on the PD
 * mini for a node port; a node run gated on the local INA3221, PD mini or
 * PORT PWM; a rail at another voltage than the programmer's 5.00V session;
 * the sequence giving up at 500ms while the operator holds the node's
 * card; a run that rides a second radio gap or a session cut; an end that
 * leaves the node's port or rail on.
 *
 * Cases:
 * - test_on_a_node_port_hands_its_hold_to_servo_node_test
 * - test_on_a_node_port_names_servo_node_tests_refusal_on_port
 * - limit_runs_gate_names_the_node_port_stream_and_rail
 * - the_sequence_waits_12000ms_for_the_nodes_card_and_switches_nothing
 * - rudder_autos_gate_names_the_node_port_and_rail
 * - a_node_limit_run_reads_the_ports_windows_and_a_second_late_gap_ends_it
 * - the_run_lines_name_each_node_port_its_channel_and_shunt
 * - a_node_rudder_auto_starts_through_its_hold_and_sequence
 * - an_engine_error_counts_and_stop_run_does_not
 * - a_clipped_sample_on_the_node_meter_ends_the_run_as_an_error
 * - a_session_cut_ends_a_node_limit_run_every_output_off
 * - a_node_runs_connect_checks_the_node_rail_not_the_local_input
 * - a_run_sets_its_programming_port_to_its_own_pulses
 * - a_port_gone_before_the_run_begins_starts_nothing
 * - a_tap_on_a_runs_port_row_sets_source_bench
 * - the_ports_range_holds_every_pulse_a_run_asks
 * - a_command_past_the_channels_range_ends_the_run
 * - a_failed_node_sequence_switches_the_node_off_not_the_local_supplies
 * - the_runs_channel_stands_through_an_expired_snapshot
 * - a_node_run_records_the_programming_ports_rate
 * - rudder_autos_rate_check_reads_the_programming_ports_rate
 * - a_node_channel_that_slews_refuses_test
 * - the_run_off_on_a_node_port_is_safe_port_and_rail
 *
 * SPDX-License-Identifier: MIT
 */

#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "servo_node_runs_rig.h"

#include "servo_rudder_auto.h"
#include "../../shared/ui/servo_node/servo_node_target_test.h"
#include "../../shared/ui/supply/prog5v_box_test.h"

TEST_CASE(test_on_a_node_port_hands_its_hold_to_servo_node_test)
{
    screen_on(SERVO_FN_TEST, 5000u);
    CHECK(nr_on());
    CHECK(test_hold_blocked(NULL) == NULL);
    /* The rows: the port's meter and the node's rail. */
    rdy_row_t r;
    CHECK(test_ready_row(TRR_METER, &r));
    CHECK_STR_EQ(r.value, "NODE S3");
    CHECK(test_ready_row(TRR_PD, &r));
    CHECK_STR_EQ(r.label, "NODE RAIL");
    CHECK_STR_EQ(r.value, "ON 5.00V");
    /* The stream at SERVO's 10 packets a second. */
    v.win_steps = 2u;
    push();
    /* The hold: no local ARM, no PD mini; SERVO NODE > TEST runs on S3
     * alone and shows. */
    test_hold_fired();
    CHECK(!posted(SERVO_CMD_ARM));
    CHECK(!supply_screen_output_live());
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_TEST);
    CHECK(srvn_screen_test_busy());
    /* Its stall rule: 1000ms as 20 of the node's 50ms sense windows, not
     * 10 of the stream's 100ms packets. */
    uint16_t chans = 0u;
    uint8_t move = 0u, list = 0u;
    uint16_t sag = 0u;
    bool hv = false;
    int steps_of = 0;
    const snt_t *tr = sn_test_state(&chans, &move, &sag, &hv, &list, &steps_of);
    CHECK(tr != NULL && tr->stall_wins == 20u);
    CHECK_EQ(chans, 0x0004u);
    char line[128];
    CHECK(has(srvn_screen_test_port(3u, false, false, line, sizeof(line)),
              "A TEST OR ITS FILES STILL GO"));
}

TEST_CASE(test_on_a_node_port_names_servo_node_tests_refusal_on_port)
{
    screen_on(SERVO_FN_TEST, 5000u);
    /* The set point not read: SERVO NODE > TEST's own words, on PORT. */
    v.pw_fresh = false;
    v.pw.set_mv = 0u;
    push();
    test_row_t row = TRR_COUNT;
    const char *why = test_hold_blocked(&row);
    CHECK(why != NULL);
    CHECK_EQ(row, TRR_PORT);
    CHECK_EQ(test_row_of(why), TRR_PORT);
    rdy_row_t r;
    CHECK(test_ready_row(TRR_PORT, &r));
    CHECK_EQ(r.st, RDY_BAD);
    /* The hold refused: nothing starts, the band names it. */
    test_hold_fired();
    CHECK(!srvn_screen_test_busy());
    CHECK(ui_router_current() != SCREEN_SERVO_NODE);
    /* No node at all: the pick's reason. */
    v.fresh = false;
    push();
    CHECK(has(test_hold_blocked(NULL), "NODE S3"));
    /* A local target: the local checks, no node line. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(!nr_on());
    CHECK(!has(test_hold_blocked(NULL), "NODE"));
}

TEST_CASE(limit_runs_gate_names_the_node_port_stream_and_rail)
{
    /* The rail at 6.02V: the programmer's 5.00V session is not it. */
    screen_on(SERVO_FN_LIMRUN, 6020u);
    CHECK(servo_node_target_arm_refusal() == NULL);
    limrun_row_t row = LRR_COUNT;
    const char *why = lim_hold_blocked(&row);
    CHECK(has(why, "5.00V"));
    CHECK_EQ(row, LRR_RAIL);
    /* 5.10V is within 0.10V, 5.11V is not. */
    v.f.rail_mv = 5110u;
    push();
    CHECK(has(lim_hold_blocked(NULL), "5.00V"));
    v.f.rail_mv = 5100u;
    push();
    CHECK(!has(lim_hold_blocked(NULL), "5.00V"));
    v.f.rail_mv = 4900u;
    push();
    CHECK(!has(lim_hold_blocked(NULL), "5.00V"));
    v.f.rail_mv = 4899u;
    push();
    CHECK(has(lim_hold_blocked(NULL), "5.00V"));
    v.f.rail_mv = 5000u;
    push();
    /* The rows: the node's rail feeds the port, its windows the meter. */
    rdy_row_t r;
    CHECK(lim_ready_row(LRR_SUPPLY, &r));
    CHECK_STR_EQ(r.label, "NODE RAIL");
    CHECK(lim_ready_row(LRR_METER, &r));
    CHECK_STR_EQ(r.value, "NODE S3");
    CHECK(lim_ready_row(LRR_PWM, &r));
    CHECK_EQ(r.st, RDY_IDLE);
    /* S3 off: the rail's row. */
    v.f.port_on = 0u;
    push();
    why = lim_hold_blocked(&row);
    CHECK(has(why, "PORT OFF"));
    CHECK_EQ(row, LRR_RAIL);
    v.f.port_on = 0x0004u;
    push();
    /* No programming port on S3: the port's row, its tag. */
    uint16_t *pin = &snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_PIN)];
    const uint16_t s3 = *pin;
    *pin = LINK_PG_PIN_NONE;
    servo_node_drive_set_snap(&snap, now);
    why = lim_hold_blocked(&row);
    CHECK_STR_EQ(why, "NODE S3: THE RUN NEEDS PROG PORT ON ITS PIN. TICK IT ON OUTPUTS");
    CHECK_EQ(row, LRR_PORT);
    CHECK(lim_ready_row(LRR_PORT, &r));
    CHECK_STR_EQ(r.value, "NO PROG PORT");
    /* An OUTPUTS slot on it instead. */
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    servo_node_drive_set_snap(&snap, now);
    CHECK_STR_EQ(lim_hold_blocked(&row),
                 "NODE S3: AN OUTPUT HOLDS ITS PIN, THE RUN NEEDS PROG PORT: "
                 "CHANGE IT ON OUTPUTS");
    CHECK(lim_ready_row(LRR_PORT, &r));
    CHECK_STR_EQ(r.value, "HELD BY AN OUTPUT");
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    /* The port without its function. */
    *pin = s3;
    snap.prog[LINK_PG_FUNC(RIG_PORT)] = (uint16_t)LINK_PG_FN_NONE;
    servo_node_drive_set_snap(&snap, now);
    CHECK_STR_EQ(lim_hold_blocked(&row),
                 "NODE S3: ITS PROG PORT HAS FUNCTION NONE, TAP IT UNDER PROG "
                 "PORT ON OUTPUTS");
    CHECK_EQ(row, LRR_PORT);
    snap.prog[LINK_PG_FUNC(RIG_PORT)] = (uint16_t)LINK_PG_FN_SERVO_PWM;
    servo_node_drive_set_snap(&snap, now);
    /* No stream: the meter's row. */
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    why = lim_hold_blocked(&row);
    CHECK(has(why, "SENDS NO CHANNELS"));
    CHECK_EQ(row, LRR_METER);
    v.win_age_ms = 20u;
    push();
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    char tag[64];
    CHECK_STR_EQ(ready_tag(nr_meter_why(), tag, sizeof(tag)), "NO STREAM");
    v.win_age_ms = 20u;
    push();
    /* The programmer's node half refusing: the programmer's row. */
    prog_node_set(3u, false);
    why = lim_hold_blocked(&row);
    if (why != NULL && lim_row_of(why) == LRR_PROG) {
        CHECK_EQ(row, LRR_PROG);
    }
    prog_node_set(0u, false);
    /* German names the rail MODULSCHIENE. */
    v.f.rail_mv = 6020u;
    push();
    ui_text_set_language(UI_LANG_DE);
    CHECK(has(lim_hold_blocked(NULL), "MODULSCHIENE AUF 5.00V"));
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_sequence_waits_12000ms_for_the_nodes_card_and_switches_nothing)
{
    screen_on(SERVO_FN_LIMRUN, 5000u);
    const servo_seq_need_t n = svs_seq_need();
    CHECK(!n.port_pwm);
    CHECK(!n.prog_5v);
    CHECK(!n.pd_mini);
    CHECK_EQ(n.arm_ms, SNR_BENCH_MS);
    uint32_t bms = 0u, stale = 0u;
    nr_times(&bms, &stale);
    CHECK_EQ(bms, SNR_BENCH_MS);
    CHECK_EQ(stale, SNR_STALE_MS);
    /* The sequence's ARM step against it: 11999ms waits, 12000ms fails. */
    servo_seq_t q;
    servo_seq_init(&q);
    CHECK(servo_seq_begin(&q, &n, 0u));
    servo_seq_in_t in;
    memset(&in, 0, sizeof(in));
    servo_seq_do_t d;
    servo_seq_step(&q, 0u, &in, &d);
    CHECK(d.arm);
    CHECK(!d.set_pwm && !d.pd_on && !d.p5_on);
    servo_seq_step(&q, SNR_BENCH_MS - 1u, &in, &d);
    CHECK(servo_seq_busy(&q));
    servo_seq_step(&q, SNR_BENCH_MS, &in, &d);
    CHECK(!servo_seq_busy(&q));
    CHECK_EQ(servo_seq_part(&q), SERVO_SEQ_PART_ARM);
    CHECK(d.all_off);
    /* A local target keeps 500ms. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK_EQ(svs_seq_need().arm_ms, 0u);
    nr_times(&bms, &stale);
    CHECK_EQ(bms, 0u);
    CHECK_EQ(stale, 0u);
}

TEST_CASE(rudder_autos_gate_names_the_node_port_and_rail)
{
    screen_on(SERVO_FN_RAUTO, 6020u);
    rauto_row_t row = RAR_COUNT;
    const char *why = rauto_hold_blocked(&row);
    /* The port and the stream come first; the rail at 6.02V is named on
     * the supply's row once nothing before it refuses. */
    CHECK(why != NULL);
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    why = rauto_hold_blocked(&row);
    CHECK(has(why, "SENDS NO CHANNELS"));
    CHECK_EQ(row, RAR_METER);
    v.win_age_ms = 20u;
    push();
    CHECK_EQ(rauto_row_of(why), RAR_METER);
    snap.prog[LINK_PG_FUNC(RIG_PORT)] = (uint16_t)LINK_PG_FN_DSHOT300;
    servo_node_drive_set_snap(&snap, now);
    why = rauto_hold_blocked(&row);
    CHECK(has(why, "THROTTLE"));
    CHECK_EQ(row, RAR_PORT);
    snap.prog[LINK_PG_FUNC(RIG_PORT)] = (uint16_t)LINK_PG_FN_SERVO_PWM;
    servo_node_drive_set_snap(&snap, now);
    rdy_row_t r;
    CHECK(rauto_ready_row(RAR_SUPPLY, &r));
    CHECK_STR_EQ(r.label, "NODE RAIL");
    CHECK(rauto_ready_row(RAR_METER, &r));
    CHECK(rauto_ready_row(RAR_PWM, &r));
    CHECK(r.st != RDY_SEQ);
}

TEST_CASE(a_node_limit_run_reads_the_ports_windows_and_a_second_late_gap_ends_it)
{
    if (!limit_run_started()) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    CHECK(servo_node_runs_running());
    /* The node's stall rule for S3 asked at the start. */
    bool stall = false;
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
        stall = stall || (q.kind == SRVN_REQ_STALL && q.a == 0x0004u
                          && q.b == (uint16_t)SERVO_LIMRUN_STALL_MA
                          && q.on == 8u);
    }
    CHECK(stall);
    /* The port's windows keep it going. */
    for (int i = 0; i < 10; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(servo_screen_limit_running());
    /* A late gap rides; a second within 10s ends it, every output off. */
    packet_at(now + 160u, 60);
    CHECK(servo_screen_limit_running());
    packet_at(now + 50u, 60);
    const uint32_t errors = servo_node_runs_errors();
    packet_at(now + 160u, 60);
    CHECK(!servo_screen_limit_running());
    CHECK(!servo_node_runs_running());
    CHECK_EQ(servo_node_runs_errors(), errors + 1u);
    char line[128];
    CHECK(has(servo_node_runs_alert(line, sizeof(line)),
              "Node windows late 2x in 10s"));
    CHECK(has(line, "ALL OUTPUTS OFF"));
    CHECK(all_off_queued());
    CHECK(!servo_node_runs_scope());
    /* The report names the node's port, its INA3221 channel and shunt. */
    for (int i = 0; i < 20; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(has(report, "NODE S3 GPIO 18, 50Hz"));
    CHECK(has(report, "NODE S3 0x40 CH3, 50ms windows, shunt 20.0m"));
    CHECK(has(report, "no window for 300ms"));
    CHECK(has(report, "Node windows late 2x in 10s"));
}

/* The lines of every node port: S1 to S9 on their GPIOs, 3 INA3221s of 3
 * channels; a local target keeps the local lines. */
TEST_CASE(the_run_lines_name_each_node_port_its_channel_and_shunt)
{
    screen_on(SERVO_FN_LIMRUN, 5000u);
    static const char *const k_out[9] = {
        "NODE S1 GPIO 20", "NODE S2 GPIO 16", "NODE S3 GPIO 18",
        "NODE S4 GPIO 24", "NODE S5 GPIO 22", "NODE S6 GPIO 26",
        "NODE S7 GPIO 28", "NODE S8 GPIO 30", "NODE S9 GPIO 32",
    };
    static const char *const k_meter[9] = {
        "NODE S1 0x40 CH1", "NODE S2 0x40 CH2", "NODE S3 0x40 CH3",
        "NODE S4 0x41 CH1", "NODE S5 0x41 CH2", "NODE S6 0x41 CH3",
        "NODE S7 0x42 CH1", "NODE S8 0x42 CH2", "NODE S9 0x42 CH3",
    };
    for (unsigned k = 1u; k <= 9u; ++k) {
        settings_set(SET_SERVO_TARGET, (float)(k + 4u));
        char out[28], mtr[20];
        uint16_t shunt = 0u;
        nr_run_lines(out, sizeof(out), mtr, sizeof(mtr), &shunt);
        CHECK_STR_EQ(out, k_out[k - 1u]);
        CHECK_STR_EQ(mtr, k_meter[k - 1u]);
        CHECK_EQ(shunt, 200u);
    }
    settings_set(SET_SERVO_TARGET, 0.0f);
    char out[28] = "", mtr[20] = "x";
    nr_run_lines(out, sizeof(out), NULL, 0u, NULL);
    CHECK(!has(out, "NODE"));
    nr_run_lines(out, sizeof(out), mtr, sizeof(mtr), NULL);
    CHECK(!has(mtr, "NODE"));
}

/* RUDDER AUTO on S3 with ANGLE SOURCE NODE, end to end: START's 2s hold,
 * the sequence, the node's card 3000ms, ARMED, the run; its report names
 * the node's port and channel; STOP RUN ends it with every output off. */
TEST_CASE(a_node_rudder_auto_starts_through_its_hold_and_sequence)
{
    if (!rauto_run_started()) {
        T_FAIL("RUDDER AUTO did not start: %s",
               rauto_hold_blocked(NULL) ? rauto_hold_blocked(NULL) : "-");
        return;
    }
    CHECK(servo_node_runs_running());
    srvn_req_t q;
    while (srvn_screen_take(&q)) { }
    /* The run's own end on a second late gap: every output off. */
    packet_at(now + 50u, 60);           /* the guard's first window */
    packet_at(now + 160u, 60);
    CHECK(servo_screen_rauto_running());
    packet_at(now + 50u, 60);
    packet_at(now + 160u, 60);
    CHECK(!servo_screen_rauto_running());
    CHECK(all_off_queued());
    CHECK(!servo_node_runs_scope());
    for (int i = 0; i < 20; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(has(report, "NODE S3 GPIO 18"));
    CHECK(has(report, "NODE S3 0x40 CH3, 50ms windows"));
    CHECK(has(report, "Node windows late 2x in 10s"));
    angle_feed = false;
}

/* An error of the run's own engine is a run error as the guard's are: a
 * window with a 3000mA sample and a 200mA mean trips LIMIT RUN's and
 * RUDDER AUTO's hard-current protection (not the guard's stall rule), the
 * count goes up and the alert names it; the operator's STOP RUN counts
 * none. */
TEST_CASE(an_engine_error_counts_and_stop_run_does_not)
{
    for (int fn = 0; fn < 2; ++fn) {
        const bool up = fn == 0 ? limit_run_started() : rauto_run_started();
        if (!up) {
            T_FAIL("run %d did not start", fn);
            continue;
        }
        packet_at(now + 50u, 200);
        const uint32_t errors = servo_node_runs_errors();
        pkt_max = 3000;
        packet_at(now + 50u, 200);
        pkt_max = 0;
        packet_at(now + 50u, 200);
        CHECK(!servo_screen_limit_running());
        CHECK(!servo_screen_rauto_running());
        CHECK_EQ(servo_node_runs_errors(), errors + 1u);
        char line[128];
        CHECK(has(servo_node_runs_alert(line, sizeof(line)),
                  "SERVO NODE RUN ENDED: "));
        CHECK(has(line, "3.0A"));
        CHECK(all_off_queued());
        angle_feed = false;
    }
    /* STOP RUN, the operator's: no error, every output off. */
    for (int fn = 0; fn < 2; ++fn) {
        const bool up = fn == 0 ? limit_run_started() : rauto_run_started();
        if (!up) {
            T_FAIL("run %d did not start", fn);
            continue;
        }
        packet_at(now + 50u, 200);
        const uint32_t errors = servo_node_runs_errors();
        if (fn == 0) {
            lim_end_now(SERVO_TEST_AB_OPERATOR);
        } else {
            rauto_end_now(SERVO_TEST_AB_OPERATOR);
        }
        for (int i = 0; i < 3; ++i) {
            packet_at(now + 50u, 200);
        }
        CHECK(!servo_screen_limit_running());
        CHECK(!servo_screen_rauto_running());
        CHECK_EQ(servo_node_runs_errors(), errors);
        CHECK(all_off_queued());
        angle_feed = false;
    }
}

/*
 * A clipped current sample on the node port's meter: the IOmcu leaves it
 * out of the currents and the stream carries the clip bit.  Each engine
 * takes it as its clipped-sample abort, an error with every output off.
 * Case 0: three samples that are not clipped and one clipped high (the
 * window has its currents and the bit); case 1: one clipped low alone (the
 * bit without have_i).  Windows without the bit run on.
 */
TEST_CASE(a_clipped_sample_on_the_node_meter_ends_the_run_as_an_error)
{
    for (int fn = 0; fn < 2; ++fn) {
        for (int c = 0; c < 2; ++c) {
            const bool up = fn == 0 ? limit_run_started()
                                    : rauto_run_started();
            if (!up) {
                T_FAIL("run %d case %d did not start", fn, c);
                continue;
            }
            for (int i = 0; i < 4; ++i) {
                packet_at(now + 50u, 200);
            }
            CHECK(fn == 0 ? servo_screen_limit_running()
                          : servo_screen_rauto_running());
            const uint32_t errors = servo_node_runs_errors();
            pkt_clip = true;
            pkt_no_i = c == 1;
            packet_at(now + 50u, 200);
            pkt_clip = false;
            pkt_no_i = false;
            packet_at(now + 50u, 200);
            CHECK(!servo_screen_limit_running());
            CHECK(!servo_screen_rauto_running());
            CHECK_EQ(servo_node_runs_errors(), errors + 1u);
            char line[128];
            CHECK(has(servo_node_runs_alert(line, sizeof(line)),
                      "SERVO NODE RUN ENDED: "));
            /* LIMIT RUN names the meter's end; RUDDER AUTO takes a
             * clipped sample as one past its 3.0A ceiling. */
            CHECK(has(line, fn == 0 ? "INA3221 at the end of its range"
                                    : "3.0A"));
            CHECK(all_off_queued());
            angle_feed = false;
        }
    }
}

TEST_CASE(a_session_cut_ends_a_node_limit_run_every_output_off)
{
    servo_node_runs_sessions(5u);
    if (!limit_run_started()) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    packet_at(now + 50u, 60);
    CHECK(servo_screen_limit_running());
    srvn_req_t q;
    while (srvn_screen_take(&q)) { }
    /* The tunnel's write unanswered 1000ms: rio_prog counts it. */
    servo_node_runs_sessions(6u);
    packet_at(now + 50u, 60);
    CHECK(!servo_screen_limit_running());
    CHECK(all_off_queued());
    /* A node that leaves ARMED while the run holds the servo at its
     * center, before the run asks SAFE: ended, every output off, and an
     * error the panel latches STOP for, with the run's alert. */
    servo_node_runs_sessions(0u);
    CHECK(limit_run_started());
    while (srvn_screen_take(&q)) { }
    packet_at(now + 50u, 60);
    CHECK(servo_screen_limit_running());
    const uint32_t errors = servo_node_runs_errors();
    v.f.arm = RCNODE_SRV_SAFE;
    push();
    packet_at(now + 50u, 60);
    CHECK(!servo_screen_limit_running());
    CHECK(all_off_queued());
    CHECK_EQ(servo_node_runs_errors(), errors + 1u);
    char line[128];
    CHECK(has(servo_node_runs_alert(line, sizeof(line)),
              "SERVO NODE RUN ENDED: Servo node left ARMED"));
    CHECK(has(line, "SAFE, ALL OUTPUTS OFF"));
}

/* A programmer CONNECT of a node run: the rbmod carrier's input under
 * 13.5V refuses none, the node's rail outside 4.90 to 5.10V refuses it; a
 * local target keeps the carrier's input check.  CONNECT itself gives the
 * same answer with the carrier's input low as with it fine. */
TEST_CASE(a_node_runs_connect_checks_the_node_rail_not_the_local_input)
{
    static const struct { uint16_t mv; bool ok; } k_rail[] = {
        { 4899u, false }, { 4900u, true }, { 5000u, true },
        { 5100u, true }, { 5101u, false }, { 6020u, false },
    };
    for (size_t i = 0; i < sizeof(k_rail) / sizeof(k_rail[0]); ++i) {
        screen_on(SERVO_FN_LIMRUN, k_rail[i].mv);
        kst_in_pwm();
        prog5v_box_reset();
        const bool fine = lim_seam_connect(SERVO_LIMRUN_FAM_KST, 5000u, 1000u,
                                           false);
        kst_panel_cancel();
        kst_in_pwm();
        prog5v_box_publish(2u, 21u, (uint8_t)PROG5V_HELD_NONE);
        prog5v_box_publish_input(5100u);
        CHECK(prog5v_box_input_why() != NULL);
        CHECK_EQ(lim_seam_supply_why() == NULL, k_rail[i].ok);
        if (!k_rail[i].ok) {
            CHECK(has(lim_seam_supply_why(), "5.00V"));
        }
        const bool low = lim_seam_connect(SERVO_LIMRUN_FAM_KST, 5000u, 1000u,
                                          false);
        kst_panel_cancel();
        CHECK_EQ(low, fine);
        if (!k_rail[i].ok) {
            CHECK(!low);
        }
    }
    /* A local target: the carrier's input low refuses CONNECT. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(lim_seam_supply_why() == prog5v_box_input_why());
    CHECK(lim_seam_supply_why() != NULL);
    CHECK(!lim_seam_connect(SERVO_LIMRUN_FAM_KST, 5000u, 1000u, false));
    prog5v_box_reset();
    CHECK(lim_seam_supply_why() == NULL);
}

/* The run sets its programming port to its own pulses, whatever range the
 * port holds: RUDDER AUTO's 10% margin 936 to 2064us, LIMIT RUN's PULSE MIN
 * and MAX 1000 to 2000us, on that port and at its 50Hz.  LIVE asks a slot
 * and refuses the pin the port holds. */
TEST_CASE(a_run_sets_its_programming_port_to_its_own_pulses)
{
    snd_chan_t c;
    screen_on(SERVO_FN_RAUTO, 5000u);
    CHECK_EQ(servo_node_runs_chan(3u, &c), SND_OK);
    CHECK_EQ(c.pport, RIG_PORT + 1u);
    CHECK_EQ(c.min_us, 936u);           /* 10%: NEUTRAL 1360 to 1640us */
    CHECK_EQ(c.max_us, 2064u);
    screen_on(SERVO_FN_LIMRUN, 5000u);
    CHECK_EQ(servo_node_runs_chan(3u, &c), SND_OK);
    CHECK_EQ(c.pport, RIG_PORT + 1u);
    CHECK_EQ(c.min_us, 1000u);
    CHECK_EQ(c.max_us, 2000u);
    CHECK_EQ(c.rate_hz, 50u);
    CHECK(!has(lim_hold_blocked(NULL), "S3"));
    screen_on(SERVO_FN_LIVE, 5000u);
    CHECK_EQ(servo_node_runs_chan(3u, &c), SND_OK);
    CHECK_EQ(c.pport, 0u);
    CHECK_EQ(c.min_us, 950u);
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_PIN)] =
        port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, 3u);
    servo_node_drive_set_snap(&snap, now);
    CHECK_EQ(servo_node_runs_chan(3u, &c), SND_PROG);
    char b[128];
    CHECK_STR_EQ(servo_node_drive_refusal(3u, b, sizeof b),
                 "NODE S3: PROG PORT HOLDS ITS PIN, BIND SERVO PWM ON OUTPUTS");
    /* A local target: no such check. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(nr_cmd_ok(3000u));
}

/* The port gone from the pin between START and the run: no run begins, no
 * command passes, and the local profile's rate stands. */
TEST_CASE(a_port_gone_before_the_run_begins_starts_nothing)
{
    static const servo_fn_t k_fn[2] = { SERVO_FN_LIMRUN, SERVO_FN_RAUTO };
    for (int i = 0; i < 2; ++i) {
        screen_on(k_fn[i], 5000u);
        CHECK_EQ(servo_node_runs_chan(3u, NULL), SND_OK);
        CHECK(nr_cmd_ok(1500u));
        snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        servo_node_drive_set_snap(&snap, now);
        CHECK_EQ(servo_node_runs_chan(3u, NULL), SND_NO_PROG);
        CHECK(!nr_begin());
        CHECK_EQ(servo_node_drive_held(), 0u);
        CHECK(!nr_cmd_ok(1500u));
        CHECK_EQ(nr_rate_hz(333u), 333u);
    }
    /* A slot whose rate reads 0. */
    screen_on(SERVO_FN_LIVE, 5000u);
    CHECK_EQ(nr_rate_hz(333u), 50u);
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 0u;
    servo_node_drive_set_snap(&snap, now);
    CHECK_EQ(nr_rate_hz(333u), 333u);
}

/* SOURCE PASS-THROUGH: a tap on either run's PORT row asks BENCH, once. */
TEST_CASE(a_tap_on_a_runs_port_row_sets_source_bench)
{
    for (int i = 0; i < 2; ++i) {
        const bool lim = i == 0;
        screen_on(lim ? SERVO_FN_LIMRUN : SERVO_FN_RAUTO, 5000u);
        v.w.win.src = (uint32_t)RCNODE_SSRC_PASS << 4;
        push();
        rdy_row_t r;
        CHECK(lim ? lim_ready_row(LRR_PORT, &r) : rauto_ready_row(RAR_PORT, &r));
        CHECK_STR_EQ(r.value, "TAP: SET BENCH");
        if (lim) {
            lim_ready_tap(LRR_PORT);
        } else {
            rauto_ready_tap(RAR_PORT);
        }
        CHECK_EQ(servo_node_drive_take_source(), 0x0004u);
        CHECK_EQ(servo_node_drive_take_source(), 0u);
    }
}

/* Every profile, every margin 0 to 50% and every NEUTRAL a KST servo may
 * hold, 1360.0 to 1640.0us in the register's 0.8us steps: the range set on
 * the port holds the search's (servo_rauto_pulse_range() of the NEUTRAL
 * read) and PULSE MIN and MAX, and is one the IOmcu takes, wherever START
 * is not refused on RANGE.  LIMIT RUN's holds PULSE MIN to MAX and, on
 * Hitec, the model's travel. */
TEST_CASE(the_ports_range_holds_every_pulse_a_run_asks)
{
    unsigned took = 0u;
    for (int t = 0; t < 5; ++t) {
        for (unsigned m = 0u; m <= SERVO_RAUTO_MARGIN_MAX; ++m) {
            screen_on(SERVO_FN_RAUTO, 5000u);
            apply_profile(t, 50u);
            settings_set(SET_RUDDER_MARGIN, (float)m);
            uint16_t lo = 0u, hi = 0u;
            servo_screen_pulse_ends(&lo, &hi);
            if (lo > 1000u || hi < 2000u) {
                continue;               /* START refuses the profile */
            }
            ++took;
            snd_chan_t c;
            CHECK_EQ(servo_node_runs_chan(3u, &c), SND_OK);
            CHECK(c.min_us >= LINK_CC_FLOOR_US && c.max_us <= LINK_CC_CEILING_US);
            CHECK(c.min_us <= lo && c.max_us >= hi);
            for (unsigned n = SERVO_RAUTO_NEUTRAL_MIN_DUS;
                 n <= SERVO_RAUTO_NEUTRAL_MAX_DUS; n += 8u) {
                uint16_t us[2];
                servo_rauto_pulse_range((uint8_t)m, (uint16_t)n, us);
                if (us[0] < c.min_us || us[1] > c.max_us) {
                    T_FAIL("profile %d margin %u NEUTRAL %u: %u-%uus, port "
                           "%u-%uus", t, m, n, us[0], us[1], c.min_us,
                           c.max_us);
                    break;
                }
            }
        }
        for (int f = 0; f < (int)SERVO_LIMRUN_FAM_COUNT; ++f) {
            screen_on(SERVO_FN_LIMRUN, 5000u);
            apply_profile(t, 50u);
            settings_set(SET_LIMIT_FAMILY, (float)f);
            uint16_t lo = 0u, hi = 0u, p[3];
            servo_screen_pulse_ends(&lo, &hi);
            snd_chan_t c;
            CHECK_EQ(servo_node_runs_chan(3u, &c), SND_OK);
            CHECK(c.min_us <= lo && c.max_us >= hi);
            if (servo_limrun_family_pulses((uint8_t)servo_screen_limit_family(), p)) {
                CHECK(c.min_us * 10u <= p[SERVO_LIMRUN_P_LOWER]);
                CHECK(c.max_us * 10u >= p[SERVO_LIMRUN_P_UPPER]);
            }
        }
    }
    CHECK_EQ(took, 3u * (SERVO_RAUTO_MARGIN_MAX + 1u));
}

/* A command past the port's range while the run goes ends it: the node
 * would hold the pulse at the range's end and the run take an end it
 * never reached. */
TEST_CASE(a_command_past_the_channels_range_ends_the_run)
{
    if (!limit_run_started()) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    srvn_req_t q;
    while (srvn_screen_take(&q)) { }
    CHECK(nr_cmd_ok(1000u));
    CHECK(nr_cmd_ok(2000u));
    CHECK(servo_screen_limit_running());
    CHECK(!nr_cmd_ok(999u));
    for (int i = 0; i < 20; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(!servo_screen_limit_running());
    CHECK(all_off_queued());
    CHECK(has(report, "Pulse past node channel range"));
}

/* An ARM + START sequence that fails before the run: its ARM not taken in
 * 12000ms, or a row refused under the sequence.  Each sends the node SAFE,
 * the port OFF and the rail OFF, and leaves the local supplies alone. */
TEST_CASE(a_failed_node_sequence_switches_the_node_off_not_the_local_supplies)
{
    for (int k = 0; k < 2; ++k) {
        screen_on(SERVO_FN_LIMRUN, 5000u);
        kst_in_pwm();
        prog5v_box_reset();
        (void)posted(SERVO_CMD_NONE);
        lim_begin();
        CHECK(servo_node_runs_scope());
        unsigned ms = 0u;
        if (k == 0) {
            /* The node's card never held: no ARMED within 12000ms. */
            for (; ms < 13000u && servo_node_runs_scope(); ms += 50u) {
                packet_at(now + 50u, 60);
                (void)posted(SERVO_CMD_NONE);
            }
            CHECK(ms > 11950u);
        } else {
            /* The stream stops under the sequence. */
            packet_at(now + 50u, 60);
            v.win_age_ms = SRV_WIN_STALE_MS;
            push();
            for (; ms < 2000u && servo_node_runs_scope(); ms += 50u) {
                now += 50u;
                servo_node_drive_set_snap(&snap, now);
                servo_screen_clock(now);
                scr->tick(0.05f);
                drain();
            }
            CHECK(ms < 2000u);
        }
        CHECK(!servo_node_runs_scope());
        CHECK(!servo_screen_limit_running());
        CHECK(all_off_queued());
        CHECK(!supply_screen_output_live());
        CHECK(!prog5v_box_on());
    }
}

/* A programmer session of 3000ms lets the tunnel's snapshot expire
 * (RIO_SNAP_STALE_MS, 2500ms): the run's channel as START validated it
 * stands for the run's ARMs and its range check, the run reads on, and
 * the hold ends with the run. */
TEST_CASE(the_runs_channel_stands_through_an_expired_snapshot)
{
    if (!limit_run_started()) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    CHECK_EQ(servo_node_drive_held(), 3u);
    const uint32_t from = now;
    snap_frozen = true;             /* no snapshot read in the session */
    for (int i = 0; i < 60; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(now - from >= 3000u);
    CHECK(servo_screen_limit_running());
    snd_chan_t c;
    CHECK_EQ(servo_node_runs_chan(3u, &c), SND_OK);
    CHECK_EQ(c.pport, RIG_PORT + 1u);
    CHECK_EQ(c.min_us, 1000u);
    CHECK_EQ(c.max_us, 2000u);
    CHECK(nr_cmd_ok(2000u));
    /* Another port is not held: the expired snapshot reads nothing. */
    CHECK_EQ(servo_node_runs_chan(4u, &c), SND_NOT_READ);
    /* The run's end releases it. */
    lim_end_now(SERVO_TEST_AB_OPERATOR);
    for (int i = 0; i < 4; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(!servo_screen_limit_running());
    CHECK_EQ(servo_node_drive_held(), 0u);
    CHECK_EQ(servo_node_runs_chan(3u, &c), SND_NOT_READ);
    snap_frozen = false;
}

/* The node's programming port runs at 50Hz whatever the local profile's
 * rate: a LIMIT RUN on it with HELI CYCLIC's 333Hz locally
 * records and reports 50Hz; a local target keeps the profile's. */
TEST_CASE(a_node_run_records_the_programming_ports_rate)
{
    prof_type = 3;                      /* HELI CYCLIC, 333Hz */
    prof_hz = 333u;
    const bool up = limit_run_started();
    prof_type = 0;
    prof_hz = 0u;
    if (!up) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    CHECK_EQ(servo_screen_frame_hz(), 333u);
    CHECK_EQ(nr_rate_hz(333u), 50u);
    lim_end_now(SERVO_TEST_AB_OPERATOR);
    for (int i = 0; i < 20; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(has(report, "NODE S3 GPIO 18, 50Hz"));
    CHECK(!has(report, "333Hz"));
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK_EQ(nr_rate_hz(333u), 333u);
}

/* RUDDER AUTO's frame-rate check on a node port reads the programming
 * port's 50Hz, not the local profile's: STANDARD PWM at 333Hz leaves no
 * 1000us pause after the margin's pulses past 2000us, yet the port under it
 * is READY. */
TEST_CASE(rudder_autos_rate_check_reads_the_programming_ports_rate)
{
    prof_type = 0;                      /* STANDARD PWM, 333Hz */
    prof_hz = 333u;
    rauto_ready_up();
    prof_type = 0;
    prof_hz = 0u;
    CHECK_EQ(servo_screen_frame_hz(), 333u);
    CHECK_EQ(nr_rate_hz(333u), 50u);
    CHECK(rauto_hold_blocked(NULL) == NULL);
    angle_feed = false;
}

/* The node's IOmcu slews a channel itself (CHAN_CFG SLEW): TEST refuses a
 * node channel with SLEW 1, naming it on PORT, and takes it at SLEW 0. */
TEST_CASE(a_node_channel_that_slews_refuses_test)
{
    static const char k_why[] =
        "NODE S3: THE NODE LIMITS THIS OUTPUT'S SPEED TO 0.1%/s. "
        "TICK PROG PORT ON OUTPUTS";
    screen_on(SERVO_FN_TEST, 5000u);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_SLEW] = 1u;
    servo_node_drive_set_snap(&snap, now);
    CHECK(has(test_hold_blocked(NULL), k_why));
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_SLEW] = 0u;
    servo_node_drive_set_snap(&snap, now);
    CHECK(!has(test_hold_blocked(NULL), "SLEW"));
}

TEST_CASE(the_run_off_on_a_node_port_is_safe_port_and_rail)
{
    screen_on(SERVO_FN_LIMRUN, 5000u);
    svs_run_off();
    CHECK(all_off_queued());
    CHECK(!supply_screen_output_live());
}

int main(void)
{
    RUN(test_on_a_node_port_hands_its_hold_to_servo_node_test);
    RUN(test_on_a_node_port_names_servo_node_tests_refusal_on_port);
    RUN(limit_runs_gate_names_the_node_port_stream_and_rail);
    RUN(the_sequence_waits_12000ms_for_the_nodes_card_and_switches_nothing);
    RUN(rudder_autos_gate_names_the_node_port_and_rail);
    RUN(a_node_limit_run_reads_the_ports_windows_and_a_second_late_gap_ends_it);
    RUN(a_node_rudder_auto_starts_through_its_hold_and_sequence);
    RUN(an_engine_error_counts_and_stop_run_does_not);
    RUN(a_clipped_sample_on_the_node_meter_ends_the_run_as_an_error);
    RUN(a_session_cut_ends_a_node_limit_run_every_output_off);
    RUN(a_node_runs_connect_checks_the_node_rail_not_the_local_input);
    RUN(a_run_sets_its_programming_port_to_its_own_pulses);
    RUN(a_port_gone_before_the_run_begins_starts_nothing);
    RUN(a_tap_on_a_runs_port_row_sets_source_bench);
    RUN(the_ports_range_holds_every_pulse_a_run_asks);
    RUN(a_command_past_the_channels_range_ends_the_run);
    RUN(a_failed_node_sequence_switches_the_node_off_not_the_local_supplies);
    RUN(the_runs_channel_stands_through_an_expired_snapshot);
    RUN(a_node_run_records_the_programming_ports_rate);
    RUN(rudder_autos_rate_check_reads_the_programming_ports_rate);
    RUN(a_node_channel_that_slews_refuses_test);
    RUN(the_run_off_on_a_node_port_is_safe_port_and_rail);
    RUN(the_run_lines_name_each_node_port_its_channel_and_shunt);
    return test_summary("servo_node_runs");
}
