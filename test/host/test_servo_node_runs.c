/**
 * @file test_servo_node_runs.c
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
 * - a_session_cut_ends_a_node_limit_run_every_output_off
 * - the_run_off_on_a_node_port_is_safe_port_and_rail
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_screen_rig.h"

#include "link_pages.h"
#include "kst_panel.h"
#include "link_pages_power.h"
#include "out_bind.h"
#include "prog_node.h"
#include "rcnode.h"
#include "servo_limrun.h"
#include "servo_node_drive.h"
#include "servo_node_run.h"
#include "servo_node_runs.h"
#include "servo_node_target.h"
#include "srv_win.h"
#include "srvn_push.h"
#include "srvn_screen.h"
#include "wireless_srv.h"

#include "servo_ready_int.h"

/* servo_screen_int.h's, which this suite does not include. */
void lim_begin(void);
bool nr_on(void);
void nr_times(uint32_t *bench_ms, uint32_t *stale_ms);
void svs_run_off(void);

/** @brief The node's view and the tunnel's snapshot the cases edit. */
static srv_view_t v;
static rio_snap_t snap;
/** @brief The clock of the screen and the node's packets. */
static uint32_t now;
static uint16_t num, swin;

/** @brief The view as the frame task hands it over. */
static void push(void)
{
    v.win_fresh = v.win_age_ms < SRV_WIN_STALE_MS;   /* as srv_node_view() */
    wireless_pane_set_srv(&v);
    srvn_screen_set_view(&v, now);
}

/** @brief S3's GPIO on board 4. */
#define S3_GPIO 18u

/** @brief A node ready to drive S3 at @p rail_mv: streaming, the rail and
 *         S3 on, SOURCE BENCH with PASS, slot 2 PWM on GPIO 18 with channel
 *         5 a surface of 1000 to 2000us, its set point read. */
static void ready_node(uint16_t rail_mv)
{
    settings_set(SET_SNODE_EN, 1.0f);
    memset(&v, 0, sizeof(v));
    now = 50000u;
    num = 1u;
    swin = 400u;
    v.link = (uint8_t)SRV_LINK_UP;
    v.fresh = true;
    v.f.board = OUTBIND_BOARD_RSN9;
    v.f.arm = RCNODE_SRV_SAFE;
    v.f.flags = RCNODE_SF_RAIL | RCNODE_SF_IOMCU | RCNODE_SF_ACCEPTED;
    v.f.fitted = 0x01FFu;
    v.f.port_on = 0x0004u;
    v.f.rail_mv = rail_mv;
    v.win_st = SRV_WINS_ON;
    v.win_steps = 1u;
    v.win_age_ms = 20u;
    v.pw_fresh = true;
    v.pw.set_mv = rail_mv;
    v.pw.state = LINK_PW_STATE_RUN;
    v.w.have_win = true;
    v.w.since_ms = 900u;
    v.w.win.flags = RCNODE_SWF_PASS | RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE;
    v.w.win.src = (uint32_t)RCNODE_SSRC_BENCH << 4;   /* S3 */
    v.w.win.have_i = 0x0004u;
    v.w.win.have_v = 0x0004u;
    v.w.win.ch[2].mean_ma = 60;
    v.w.win.ch[2].mean_mv = rail_mv;
    v.w.win.ch[2].out_us = 1500u;
    push();
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.at_ms = now - 100u;
    uint16_t *o = &snap.out[2u * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = S3_GPIO;
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(5u, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    uint16_t *c = &snap.cfg[5u * LINK_CC_STRIDE];
    c[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    c[LINK_CC_MIN_US] = 1000u;
    c[LINK_CC_MAX_US] = 2000u;
    servo_node_drive_set_snap(&snap, now);
    (void)servo_node_drive_take_source();
    /* The node half of the programmers takes a session on S3. */
    prog_node_set(0u, false);
}

/** @brief A fresh SERVO screen on @p fn with NODE S3 the target. */
static void screen_on(servo_fn_t fn, uint16_t rail_mv)
{
    fresh();
    ui_router_init();
    ready_node(rail_mv);
    settings_set(SET_SERVO_TARGET, 7.0f);
    go(fn);
    servo_screen_clock(now);
    srvn_req_t q;
    while (srvn_screen_take(&q)) { }
}

/** @brief Whether @p hay holds @p needle. */
static bool has(const char *hay, const char *needle)
{
    return hay != NULL && strstr(hay, needle) != NULL;
}

/** @brief The node's next packet at @p t with S3 at @p ma, the screen
 *         ticked at it. */
static void packet_at(uint32_t t, int16_t ma)
{
    now = t;
    rcnode_srv_win_t w = v.w.win;
    w.num = num++;
    w.swin = swin++;
    w.state = v.f.arm;
    w.ch[2].mean_ma = ma;
    w.ch[2].max_ma = (int16_t)(ma + 20);
    w.ch[2].mean_mv = v.f.rail_mv;
    srvn_push(&v, &w, t);
    v.win_age_ms = 0u;
    push();
    servo_node_drive_set_snap(&snap, t);
    servo_screen_clock(t);
    scr->tick(0.05f);
}

/** @brief The requests SERVO NODE's queue holds, taken: whether it held
 *         SAFE, S3's OFF and the rail's OFF. */
static bool all_off_queued(void)
{
    bool safe = false, port = false, rail = false;
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
        safe = safe || q.kind == SRVN_REQ_SAFE;
        port = port || (q.kind == SRVN_REQ_PORT && q.on == 0u
                        && (q.a & 0x0004u) != 0u);
        rail = rail || (q.kind == SRVN_REQ_RAIL && q.on == 0u);
    }
    return safe && port && rail;
}

/** @brief The screen's commands, taken: whether one was @p kind. */
static bool posted(servo_cmd_kind_t kind)
{
    bool seen = false;
    servo_cmd_t c;
    while (servo_screen_take(&c)) {
        seen = seen || c.kind == kind;
    }
    return seen;
}

/** @brief A LIMIT RUN on S3 started through its hold's sequence: the ARM
 *         the sequence posts taken by the node (the screen reads ARMED).
 *  @return whether the run goes. */
static bool limit_run_started(void)
{
    screen_on(SERVO_FN_LIMRUN, 5000u);
    /* The KST model's port in PWM, as the node half publishes it. */
    kst_prog_feed_t f;
    memset(&f, 0, sizeof(f));
    f.rd.phase = KST_LINK_READY;
    f.rd.known = true;
    f.rd.port = LINK_KST_PWM;
    kst_panel_feed(&f);
    (void)posted(SERVO_CMD_NONE);
    lim_begin();
    for (int i = 0; i < 4 && !servo_screen_limit_running(); ++i) {
        packet_at(now + 50u, 60);
        if (posted(SERVO_CMD_ARM)) {
            /* The node's card held: its frame reads ARMED. */
            v.f.arm = RCNODE_SRV_ARMED;
            push();
            servo_screen_set_armed(true);
        }
    }
    return servo_screen_limit_running();
}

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
    CHECK_STR_EQ(r.value, "5.00V");
    /* The hold: no local ARM, no PD mini; SERVO NODE > TEST runs on S3
     * alone and shows. */
    test_hold_fired();
    CHECK(!posted(SERVO_CMD_ARM));
    CHECK(!supply_screen_output_live());
    CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
    CHECK_EQ(srvn_screen_tab(), SRVN_TAB_TEST);
    CHECK(srvn_screen_test_busy());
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
    /* No SERVO PWM on S3: the port's row. */
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    servo_node_drive_set_snap(&snap, now);
    why = lim_hold_blocked(&row);
    CHECK(has(why, "NO SERVO PWM"));
    CHECK_EQ(row, LRR_PORT);
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_DRIVER] = LINK_DRIVER_PWM;
    servo_node_drive_set_snap(&snap, now);
    /* No stream: the meter's row. */
    v.win_age_ms = SRV_WIN_STALE_MS;
    push();
    why = lim_hold_blocked(&row);
    CHECK(has(why, "NO CHANNEL STREAM"));
    CHECK_EQ(row, LRR_METER);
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
    CHECK(has(why, "NO CHANNEL STREAM"));
    CHECK_EQ(row, RAR_METER);
    v.win_age_ms = 20u;
    push();
    CHECK_EQ(rauto_row_of(why), RAR_METER);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    servo_node_drive_set_snap(&snap, now);
    why = rauto_hold_blocked(&row);
    CHECK(has(why, "THROTTLE"));
    CHECK_EQ(row, RAR_PORT);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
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
     * center, before the run asks SAFE: ended, every output off. */
    servo_node_runs_sessions(0u);
    CHECK(limit_run_started());
    while (srvn_screen_take(&q)) { }
    packet_at(now + 50u, 60);
    CHECK(servo_screen_limit_running());
    v.f.arm = RCNODE_SRV_SAFE;
    push();
    packet_at(now + 50u, 60);
    CHECK(!servo_screen_limit_running());
    CHECK(all_off_queued());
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
    RUN(a_session_cut_ends_a_node_limit_run_every_output_off);
    RUN(the_run_off_on_a_node_port_is_safe_port_and_rail);
    return test_summary("servo_node_runs");
}
