/**
 * @file
 * @brief SERVO NODE > TEST's engine at the edges the review found
 *        (srvn_test.c, srvn_test_report.c), against srvn_test_sim.h's model
 *        of the node: the 9-channel CSV header whole; windows stamped
 *        before a phase, POWER or a step's set point; a command lost on the
 *        way; the sag of a step cut short; brown-out voltages not reached
 *        and BACK's level at its voltage; the stall row against a negative
 *        current, a window without samples and a lost packet; the render
 *        watchdog's states; a 0mV reading; the ports outside a run
 *        switched off before the shared rail changes.
 *
 * SPDX-License-Identifier: MIT
 */
#include "srvn_test_sim.h"
#include "../../shared/ui/servo_node/srvn_test_run_test.h"

TEST_CASE(the_csv_header_of_nine_channels_goes_whole)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x01FFu;
    c.files = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const char *text = NULL;
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_OPEN);
    snt_pop(&run);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    const size_t n = strlen(text);
    CHECK(n + 1u <= SNT_LINE_MAX);
    CHECK(n >= 13u && strcmp(text + n - 13u, "s9 voltage (V") != 0);
    CHECK(n >= 14u && strcmp(text + n - 14u, "s9 voltage (V)") == 0);
    unsigned fields = 1u;
    for (size_t i = 0; i < n; ++i) {
        fields += text[i] == ';' ? 1u : 0u;
    }
    CHECK_EQ(fields, 8u + 4u * 9u);
    char buf[SNT_LINE_MAX];
    CHECK_EQ(snt_csv_header(&c, buf, sizeof(buf)), n);
}

TEST_CASE(a_window_stamped_before_the_phase_is_not_its_sample)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    /* SETTLE ends on a view without a window: IDLE begins at t0. */
    for (int i = 0; i < 40 && run.st == (uint8_t)SNT_SETTLE; ++i) {
        sim_quiet(10u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE_PH);
    const uint32_t t0 = run.t0;
    /* A window the radio stamped 1ms before IDLE, handed in after it. */
    g.now = t0 - 1u;
    sim_window();
    g.now = t0 + 20u;
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.n[0], 0u);
    CHECK_EQ(run.n[1], 0u);
    /* One stamped at t0 + 150ms is. */
    g.now = t0 + SNT_LAG_MS;
    sim_window();
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.n[0], 1u);
}

TEST_CASE(a_command_lost_on_the_way_goes_again_within_100ms)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_IDLE_PH; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE_PH);
    /* S1's first OUT is lost; the run hands it again. */
    g.drop_cmds = 1;
    for (int i = 0; i < 100 && run.st == (uint8_t)SNT_IDLE_PH; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_OUT);
    CHECK_EQ(g.drop_cmds, 0);
    CHECK(g.cmd[0] != RCNODE_CMD_MAX / 2u);     /* the OUT came again */
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.steps[0].c[0].moves, 4u);
    CHECK_EQ(run.steps[0].c[0].seen, 4u);
    CHECK_EQ(run.verdict[0], (uint8_t)SNT_V_PASS);
    /* While the run drives the commands go at least every 100ms. */
    sim_init();
    start_to_settle(&c);
    const int before = g.ncmd;
    sim_run(500u);
    CHECK(g.ncmd - before >= 5);
}

TEST_CASE(a_step_cut_short_is_judged_on_its_sag)
{
    sim_init();
    g.drop_mv = 600u;   /* each port 0.60V under the rail */
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    sim_run(200u);
    CHECK(snt_running(&run));
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.steps[0].sag_mv, 600u);
    CHECK(run.sag_fail);
    CHECK(run.run_fail);
    /* At 0.40V under it, the 0.50V limit holds. */
    sim_init();
    g.drop_mv = 400u;
    start_to_settle(&c);
    sim_run(200u);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.steps[0].sag_mv, 400u);
    CHECK(!run.sag_fail);
}

/**
 * @brief Whether the report of the run holds @p want as a whole line.
 * @param want The line.  @return true when it does.
 */
static bool report_has(const char *want)
{
    char line[SNT_LINE_MAX];
    for (unsigned i = 0u; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        if (strcmp(line, want) == 0) {
            return true;
        }
    }
    return false;
}

TEST_CASE(an_unwalked_brown_out_is_named_not_reached)
{
    snt_cfg_t c = cfg_short();
    c.chans = 0x0003u;
    c.move = SNT_MOVE_ALL;
    c.brownout = true;
    c.bo_floor_mv = 3000u;
    c.bo_step_mv = 500u;
    /* Stopped in PREP: no brown-out voltage reached. */
    sim_init();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.bo_done, 0u);
    CHECK(report_has("Brown-out S1: not reached, the run ended before it"));
    CHECK(!report_has("Brown-out S1: moved at every voltage"));
    /* Stopped after 2 of 5 voltages: moved down to 4.50V, no lower. */
    sim_init();
    start_to_settle(&c);
    for (int i = 0; i < 2400 && snt_running(&run) && run.bo_done < 2u; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.bo_done, 2u);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.bo_low_mv, 4500u);
    CHECK(report_has("Brown-out S1: moved down to 4.50V, lower voltages not reached"));
    /* The whole walk: moved at every voltage. */
    sim_init();
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.bo_done, 5u);
    CHECK(report_has("Brown-out S1: moved at every voltage"));
}

TEST_CASE(a_negative_current_is_no_stall_as_on_the_node)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.stall_ma = 500u;
    start_to_settle(&c);
    g.stall_ma[0] = -600;          /* past the threshold, negative */
    sim_run(30u * 50u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.stall_row[0], 0u);
    CHECK((run.fails[0] & SNT_F_STALL) == 0u);
    /* +500mA is at it, as the node's signed mean is. */
    g.stall_ma[0] = 500;
    sim_run(50u);
    CHECK_EQ(run.stall_row[0], 1u);
    CHECK(run.fails[0] & SNT_F_STALL);
}

TEST_CASE(the_watchdog_watches_a_run_from_arm_until_idle)
{
    sim_init();
    CHECK(!snt_watched(NULL));
    CHECK(!snt_watched(&run));                 /* IDLE */
    snt_cfg_t c = cfg_short();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(run.st, (uint8_t)SNT_PREP);
    CHECK(!snt_watched(&run));                 /* PREP switches nothing on */
    for (int i = 0; i < 100 && run.st == (uint8_t)SNT_PREP; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    CHECK(snt_watched(&run));
    for (int i = 0; i < 200 && run.st != (uint8_t)SNT_SETTLE; ++i) {
        sim_run(50u);
        CHECK(snt_watched(&run));
    }
    /* The end: watched until the node reads SAFE and the run is IDLE. */
    g.safe_owed = false;
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.st, (uint8_t)SNT_END);
    CHECK(snt_watched(&run));
    sim_run(100u);
    CHECK_EQ(run.st, (uint8_t)SNT_IDLE);
    CHECK(!snt_watched(&run));
}

/* The stall rule at either stream rate: the node counts its 50ms sense
 * windows, so 1000ms asks 20 at 20 and at 10 packets a second.  The
 * panel's own stop comes 2 windows past it at 20 a second (1050ms rides,
 * the next packet stops); at 10 a second the panel receives every second
 * window and counts no row of them, so the node's rule alone stops. */
TEST_CASE(the_stall_rule_is_20_sense_windows_at_either_stream_rate)
{
    for (uint8_t steps = 1u; steps <= 2u; ++steps) {
        sim_init();
        g.v.win_steps = steps;
        snt_cfg_t c = cfg_short();
        start_to_settle(&c);
        CHECK_EQ(run.stall_wins, 20u);
        const srvn_req_t *r = last(SRVN_REQ_STALL);
        CHECK(r != NULL && r->on == 20u);
        g.stall_ma[0] = 2000;              /* at the threshold */
        const uint32_t per = 50u * steps;
        const unsigned packets = 22u / steps;
        for (unsigned i = 0; i + 1u < packets; ++i) {
            win_at(g.now + per);
        }
        CHECK(snt_running(&run));
        /* At 10 a second the stream carries every second window: the row
         * counts the windows received, never one it did not see, and the
         * node's rule is the stop. */
        CHECK_EQ(run.stall_row[0], steps == 1u ? 21u : 1u);
        win_at(g.now + per);
        if (steps == 1u) {
            CHECK_EQ(run.end, (uint8_t)SNT_END_STALL_P);
        } else {
            CHECK(snt_running(&run));
        }
    }
}

/* 100ms packets over sense windows that alternate stall and idle, each
 * carried one at the threshold: never 2 stall windows in a row on the
 * node, and no panel stop after 40 packets. */
TEST_CASE(alternating_windows_at_100ms_packets_stop_no_test)
{
    sim_init();
    g.v.win_steps = 2u;
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;
    for (unsigned i = 0; i < 40u && snt_running(&run); ++i) {
        win_at(g.now + 100u);
        CHECK(run.stall_row[0] <= 1u);
    }
    CHECK(run.end != (uint8_t)SNT_END_STALL_P);
}

TEST_CASE(a_window_without_current_samples_starts_the_stall_row_again)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;              /* at the threshold */
    const unsigned need = run.stall_wins + SNT_STALL_EXTRA;
    /* need - 1 windows, one without S1's samples, need - 1 again: no
     * stop, as the node's count starts again on that window. */
    sim_run((need - 1u) * 50u);
    CHECK_EQ(run.stall_row[0], need - 1u);
    g.v.w.win.have_i &= (uint16_t)~0x0001u;
    sim_run(50u);
    CHECK_EQ(run.stall_row[0], 0u);
    g.v.w.win.have_i |= 0x0001u;
    sim_run((need - 1u) * 50u);
    CHECK(snt_running(&run));
    CHECK_EQ(run.stall_row[0], need - 1u);
    sim_run(50u);
    CHECK_EQ(run.end, (uint8_t)SNT_END_STALL_P);
}

TEST_CASE(a_lost_packet_breaks_every_stall_row)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    start_to_settle(&c);
    g.stall_ma[0] = 2000;              /* at the threshold */
    const unsigned need = run.stall_wins + SNT_STALL_EXTRA;
    /* Every other packet lost, 100ms apart (under the 150ms late gap):
     * the node saw the windows between, so no row builds up. */
    for (unsigned i = 0; i < 2u * need; ++i) {
        ++g.num;                       /* the radio lost one */
        g.now += 100u;
        sim_state();
        sim_window();
        snt_view(&run, &g.v, g.now);
        CHECK(run.stall_row[0] <= 1u);
    }
    CHECK(snt_running(&run));
    CHECK(run.lost > 0u);
}

TEST_CASE(a_window_stamped_before_power_writes_no_row)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.files = true;
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    const char *text = NULL;
    while (snt_peek(&run, &text) != SNT_OUT_NONE) {
        snt_pop(&run);
    }
    for (int i = 0; i < 100 && run.st != (uint8_t)SNT_ARM; ++i) {
        sim_run(50u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    /* The node ARMED: POWER begins on a view without a window. */
    g.card_ms = 1u;
    for (int i = 0; i < 40 && run.st == (uint8_t)SNT_ARM; ++i) {
        sim_quiet(10u);
    }
    CHECK_EQ(run.st, (uint8_t)SNT_POWER);
    const uint32_t origin = run.run_ms;
    /* A window the radio stamped 1ms before, handed in after. */
    g.now = origin - 1u;
    sim_window();
    g.now = origin + 10u;
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.rows_n, 0u);
    /* The next one is the first row, at 0.050s. */
    g.now = origin + 50u;
    sim_state();
    sim_window();
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(snt_peek(&run, &text), SNT_OUT_CSV);
    CHECK(strncmp(text, "0.050;", 6) == 0);
}

TEST_CASE(brown_out_back_starts_from_the_level_at_its_voltage)
{
    sim_init();
    g.hold_ma = 200;                   /* the characterization's holding level */
    g.dead_mv[0] = 5500u;              /* S1 browned out at 5.00V */
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    c.move = SNT_MOVE_ALL;
    c.steps_mv[0] = 6000u;
    c.brownout = true;
    c.bo_floor_mv = 4000u;
    c.bo_step_mv = 500u;
    start_to_settle(&c);
    sim_to_end();
    CHECK_EQ(run.end, (uint8_t)SNT_END_DONE);
    CHECK_EQ(run.steps[0].c[0].hold_ma, 200);
    /* A constant idle current at 5.00V is no movement out or back. */
    CHECK_EQ(run.bo_mv[0], 5000u);
}

TEST_CASE(a_zero_volt_window_stays_the_lowest_reading)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    start_to_settle(&c);
    sim_run(100u);
    CHECK(run.steps[0].c[0].low_ok);
    CHECK_EQ(run.steps[0].c[0].low_mv, 4800u);
    /* A window of 0mV on S1 (its port collapsed), then 4.80V again. */
    g.drop_mv = 4800u;
    sim_run(50u);
    CHECK(run.steps[0].c[0].low_ok);
    CHECK_EQ(run.steps[0].c[0].low_mv, 0u);
    g.drop_mv = 0u;
    sim_run(100u);
    CHECK_EQ(run.steps[0].c[0].low_mv, 0u);   /* not replaced by 4.80V */
    /* The step's sag is the whole step: 4.80V, past the 0.50V limit. */
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK_EQ(run.steps[0].sag_mv, 4800u);
    CHECK(run.sag_fail);
    char line[SNT_LINE_MAX];
    bool zero = false;
    for (unsigned i = 0u; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        zero = zero || (strncmp(line, "  S1:", 5) == 0 && strstr(line, "lowest 0.00V") != NULL);
    }
    CHECK(zero);
    /* A cell without a voltage reading reads "--". */
    sim_init();
    g.v.w.win.have_v = 0u;
    start_to_settle(&c);
    sim_run(100u);
    CHECK(!run.steps[0].c[0].low_ok);
    snt_abort(&run, SNT_END_USER, g.now);
    bool none = false;
    for (unsigned i = 0u; snt_report_line(&run, i, line, sizeof(line)); ++i) {
        none = none || (strncmp(line, "  S1:", 5) == 0 && strstr(line, "lowest --") != NULL);
    }
    CHECK(none);
    CHECK_EQ(run.steps[0].sag_mv, 0u);
}

TEST_CASE(ports_outside_the_run_go_off_before_the_shared_rail_changes)
{
    sim_init();
    g.v.f.port_on = 0x0018u;           /* S4 and S5 on, SAFE */
    snt_cfg_t c = cfg_short();         /* S1 to S3 */
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(run.ports_off, 0x0018u);
    int off_at = -1, mv_at = -1;
    for (int i = 0; i < g.nreq; ++i) {
        const srvn_req_t *r = &g.req[i];
        if (off_at < 0 && r->kind == SRVN_REQ_PORT && r->on == 0u && r->a == 0x0018u) {
            off_at = i;
        }
        if (mv_at < 0 && r->kind == SRVN_REQ_SETMV) {
            mv_at = i;
        }
    }
    CHECK(off_at >= 0);
    CHECK(mv_at > off_at);
    CHECK_EQ(g.v.f.port_on & 0x0018u, 0u);
    /* PREP waits for the ports to read off: one switched on again holds it. */
    g.v.f.port_on |= 0x0008u;
    sim_run(200u);
    CHECK_EQ(run.st, (uint8_t)SNT_PREP);
    g.v.f.port_on &= (uint16_t)~0x0008u;
    sim_run(100u);
    CHECK_EQ(run.st, (uint8_t)SNT_ARM);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK(report_has("Other ports switched off at START (shared rail): S4-S5"));
    /* None on: the line reads --, no port request. */
    sim_init();
    CHECK_EQ(snt_start(&run, &c, &g.v, 0x01FFu, g.now), SNT_WHY_OK);
    CHECK_EQ(run.ports_off, 0u);
    CHECK_EQ(count(SRVN_REQ_PORT, 0), 0);
    snt_abort(&run, SNT_END_USER, g.now);
    CHECK(report_has("Other ports switched off at START (shared rail): --"));
}

TEST_CASE(a_window_from_before_the_steps_set_point_is_not_its_minimum)
{
    sim_init();
    snt_cfg_t c = cfg_short();
    c.chans = 0x0001u;
    c.move = SNT_MOVE_ALL;
    c.n_steps = 2u;
    c.steps_mv[1] = 6000u;
    start_to_settle(&c);
    /* The frame task views 20ms after each window's stamp, as the panel's
     * publish lag does. */
    for (int i = 0; i < 2400 && snt_running(&run) && run.step == 0u; ++i) {
        g.now += 50u;
        sim_state();
        sim_window();
        snt_view(&run, &g.v, g.now + 20u);
    }
    CHECK_EQ(run.step, 1u);
    CHECK_EQ(run.st, (uint8_t)SNT_SET);
    const uint32_t step_ms = run.step_ms;
    CHECK_EQ(step_ms, g.now + 20u);
    /* SET ends on the next view: the rail reads 6.00V. */
    g.now += 30u;
    sim_state();
    snt_view(&run, &g.v, g.now);
    CHECK_EQ(run.st, (uint8_t)SNT_SETTLE);
    /* A window at 4.80V stamped 10ms before step 2's set point, handed
     * in after it. */
    const uint16_t rail = g.v.f.rail_mv;
    g.v.f.rail_mv = 4800u;
    g.now = step_ms - 10u;
    sim_window();
    g.v.f.rail_mv = rail;
    g.now = step_ms + 40u;
    snt_view(&run, &g.v, g.now);
    CHECK(snt_running(&run));
    CHECK(!run.steps[1].c[0].low_ok);
    /* One stamped after it counts. */
    g.now = step_ms + 50u;
    sim_window();
    snt_view(&run, &g.v, g.now);
    CHECK(run.steps[1].c[0].low_ok);
    CHECK_EQ(run.steps[1].c[0].low_mv, 6000u);
}

int main(void)
{
    RUN(the_csv_header_of_nine_channels_goes_whole);
    RUN(a_window_stamped_before_the_phase_is_not_its_sample);
    RUN(a_command_lost_on_the_way_goes_again_within_100ms);
    RUN(a_step_cut_short_is_judged_on_its_sag);
    RUN(an_unwalked_brown_out_is_named_not_reached);
    RUN(a_negative_current_is_no_stall_as_on_the_node);
    RUN(the_watchdog_watches_a_run_from_arm_until_idle);
    RUN(the_stall_rule_is_20_sense_windows_at_either_stream_rate);
    RUN(alternating_windows_at_100ms_packets_stop_no_test);
    RUN(a_window_without_current_samples_starts_the_stall_row_again);
    RUN(a_lost_packet_breaks_every_stall_row);
    RUN(a_window_stamped_before_power_writes_no_row);
    RUN(brown_out_back_starts_from_the_level_at_its_voltage);
    RUN(a_zero_volt_window_stays_the_lowest_reading);
    RUN(ports_outside_the_run_go_off_before_the_shared_rail_changes);
    RUN(a_window_from_before_the_steps_set_point_is_not_its_minimum);
    return test_summary("srvn_test_ends");
}
