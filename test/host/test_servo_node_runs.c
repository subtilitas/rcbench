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
#include "servo_spots.h"

#include "link_pages.h"
#include "kst_panel.h"
#include "link_pages_power.h"
#include "out_bind.h"
#include "prog5v_box.h"
#include "prog_node.h"
#include "rio_prog.h"
#include "rcnode.h"
#include "servo_limrun.h"
#include "servo_node_drive.h"
#include "servo_node_run.h"
#include "servo_node_runs.h"
#include "servo_node_target.h"
#include "srv_win.h"
#include "wireless_ang.h"
#include "servo_angle.h"
#include "srvn_push.h"
#include "srvn_screen.h"
#include "srvn_test.h"
#include "wireless_srv.h"

#include "servo_ready_int.h"

/* servo_screen_int.h's, which this suite does not include. */
void lim_begin(void);
bool nr_on(void);
void nr_times(uint32_t *bench_ms, uint32_t *stale_ms);
void svs_run_off(void);
void nr_run_lines(char *out, size_t on, char *mbuf, size_t mn,
                  uint16_t *shunt);
bool lim_seam_connect(uint8_t fam, uint16_t mv, uint16_t ma);
const char *nr_range_why(void);
bool nr_cmd_ok(uint16_t us);
void lim_end_now(servo_test_abort_t why);
void apply_profile(int t, uint16_t hz);
uint16_t nr_rate_hz(uint16_t local_hz);
void rauto_end_now(servo_test_abort_t why);
const snt_t *sn_test_state(uint16_t *chans, uint8_t *move, uint16_t *sag_mv,
                           bool *hv, uint8_t *list, int *steps_of);
const char *lim_seam_supply_why(void);

/** @brief The local profile a LIMIT RUN starts on, when prof_hz is not 0. */
static int prof_type;
static uint16_t prof_hz;

/** @brief A window's highest current, mA, when not 0: else mean + 20mA. */
static int16_t pkt_max;

/** @brief S3's window holds a clipped current sample (clip bit 2). */
static bool pkt_clip;

/** @brief S3's window holds no current sample that is not clipped. */
static bool pkt_no_i;

/** @brief No snapshot read: a programmer session holds the tunnel. */
static bool snap_frozen;

/** @brief Readings of the angle source come with each packet. */
static bool angle_feed;

/** @brief The run's report as the card takes it. */
static char report[16384];
static size_t report_len;

/** @brief The run's items for the card, taken: its report lines kept. */
static void drain(void)
{
    const char *text = NULL;
    servo_test_out_t o;
    while ((o = servo_screen_test_peek(&text)) != SERVO_TEST_OUT_NONE) {
        if (o == SERVO_TEST_OUT_TXT) {
            const size_t n = strlen(text);
            if (report_len + n + 2u < sizeof(report)) {
                memcpy(report + report_len, text, n);
                report_len += n;
                report[report_len++] = '\n';
                report[report_len] = '\0';
            }
        }
        servo_screen_test_pop();
    }
}

/** @brief The node's view and the tunnel's snapshot the cases edit. */
static srv_view_t v;
static rio_snap_t snap;
/** @brief The clock of the screen and the node's packets. */
static uint32_t now;
static uint16_t pkt_num, pkt_swin;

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
    pkt_num = 1u;
    pkt_swin = 400u;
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
    c[LINK_CC_MIN_US] = 950u;      /* RUDDER AUTO's 10% margin */
    c[LINK_CC_MAX_US] = 2050u;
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
    w.num = pkt_num++;
    w.swin = pkt_swin++;
    w.state = v.f.arm;
    w.ch[2].mean_ma = ma;
    w.ch[2].max_ma = pkt_max != 0 ? pkt_max : (int16_t)(ma + 20);
    w.ch[2].mean_mv = v.f.rail_mv;
    if (pkt_clip) {
        w.clip = 0x0004u;
    }
    if (pkt_no_i) {
        w.have_i = (uint16_t)(w.have_i & ~0x0004u);
        w.ch[2].mean_ma = 0;
        w.ch[2].max_ma = 0;
    }
    srvn_push(&v, &w, t);
    v.win_age_ms = 0u;
    push();
    if (!snap_frozen) {
        snap.at_ms = t - 100u;  /* the tunnel reads it again */
    }
    servo_node_drive_set_snap(&snap, t);
    servo_screen_clock(t);
    if (angle_feed) {
        /* The surface still at 0.0 degrees, from the angle source. */
        const servo_angle_in_t in = { .valid = true, .deg = 0.0f,
                                      .still_ms = 5000u, .taken_ms = t };
        servo_test_enc_t e;
        (void)servo_angle_enc(&in, &e);
        servo_screen_encoder(&e);
    }
    scr->tick(0.05f);
    drain();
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
/** @brief The KST model's port in PWM, as the node half publishes it. */
static void kst_in_pwm(void)
{
    kst_prog_feed_t f;
    memset(&f, 0, sizeof(f));
    f.rd.phase = KST_LINK_READY;
    f.rd.known = true;
    f.rd.port = LINK_KST_PWM;
    kst_panel_feed(&f);
}

/** @brief The sequence's ARM as the panel and the node take it, for up to
 *         @p ms: the node's card held 3000ms after the ARM (the
 *         programmer's node half reads the node arming meanwhile, as
 *         panel_frame.c publishes it), then the node ARMED and the bench.
 *  @param running Whether the run goes.  @param ms The span.
 *  @return Whether the run goes. */
static bool arm_through(bool (*running)(void), uint32_t ms)
{
    bool asked = false;
    uint32_t at = 0u;
    for (uint32_t t = 0u; t < ms && !running(); t += 50u) {
        packet_at(now + 50u, 60);
        if (posted(SERVO_CMD_ARM) && !asked) {
            asked = true;
            at = t;
        }
        if (!asked) {
            continue;
        }
        CHECK(servo_node_runs_scope());     /* every ARM asks RUN */
        if (t - at < 3000u) {
            v.f.arm = RCNODE_SRV_ARM_ASK;
            push();
            prog_node_set(RIO_PROG_NODE_ARMED, false);
        } else {
            v.f.arm = RCNODE_SRV_ARMED;
            push();
            prog_node_set(RIO_PROG_LOCAL_ARMED, false);
            servo_screen_set_armed(true);
        }
    }
    return running();
}

/** @brief A LIMIT RUN on S3 started through its hold's sequence, end to
 *         end.  @return whether the run goes. */
static bool limit_run_started(void)
{
    screen_on(SERVO_FN_LIMRUN, 5000u);
    if (prof_hz != 0u) {
        apply_profile(prof_type, prof_hz);  /* the local profile's rate */
        /* A node channel wide enough for the profile's range. */
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 800u;
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2250u;
        servo_node_drive_set_snap(&snap, now);
    }
    kst_in_pwm();
    (void)posted(SERVO_CMD_NONE);
    settings_set(SET_LOG_USER, 1.0f);
    report_len = 0u;
    report[0] = '\0';
    CHECK(!servo_node_runs_scope());
    lim_begin();
    CHECK(servo_node_runs_scope());     /* the first ARM asks the RUN card */
    return arm_through(servo_screen_limit_running, 10000u);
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
/** @brief RUDDER AUTO on S3 with ANGLE SOURCE NODE up to its START: the
 *         angle source, ZERO at the surface's neutral, the packets. */
static void rauto_ready_up(void)
{
    screen_on(SERVO_FN_RAUTO, 5000u);
    if (prof_hz != 0u) {
        apply_profile(prof_type, prof_hz);  /* the local profile's rate */
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 800u;
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2250u;
        servo_node_drive_set_snap(&snap, now);
    }
    kst_in_pwm();
    settings_set(SET_ANODE_EN, 1.0f);
    ang_view_t av;
    memset(&av, 0, sizeof av);
    av.link = ANG_LINK_UP;
    av.fresh = true;
    av.qx = 10000u;
    av.qy = 10000u;
    av.flags = RCNODE_ANF_NO_YAW;
    av.bat_known = true;
    av.bat_mv = 4000u;
    wireless_pane_set_ang(&av);
    settings_set(SET_ANGLE_SOURCE, (float)SERVO_ANGLE_NODE);
    servo_screen_set_node_axis(1u, true);
    angle_feed = true;
    settings_set(SET_LOG_USER, 1.0f);
    report_len = 0u;
    report[0] = '\0';
    packet_at(now + 50u, 60);
    packet_at(now + 50u, 60);
    tap(98, SV_RUD_ZERO_Y);             /* ZERO at the surface's neutral */
    packet_at(now + 50u, 60);
}

/** @brief RUDDER AUTO on S3 with ANGLE SOURCE NODE started end to end:
 *         ZERO, START's 2s hold, the sequence, the node's card.
 *  @return whether the run goes. */
static bool rauto_run_started(void)
{
    rauto_ready_up();
    CHECK(rauto_hold_blocked(NULL) == NULL);
    (void)posted(SERVO_CMD_NONE);
    ev(SV_RA_START_X, SV_RA_START_Y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 46; ++i) {
        packet_at(now + 50u, 60);
    }
    ev(SV_RA_START_X, SV_RA_START_Y, TOUCH_EVENT_UP, 1);
    CHECK(servo_node_runs_scope());
    return arm_through(servo_screen_rauto_running, 10000u);
}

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
        const bool fine = lim_seam_connect(SERVO_LIMRUN_FAM_KST, 5000u, 1000u);
        kst_panel_cancel();
        kst_in_pwm();
        prog5v_box_publish(2u, 21u, (uint8_t)PROG5V_HELD_NONE);
        prog5v_box_publish_input(5100u);
        CHECK(prog5v_box_input_why() != NULL);
        CHECK_EQ(lim_seam_supply_why() == NULL, k_rail[i].ok);
        if (!k_rail[i].ok) {
            CHECK(has(lim_seam_supply_why(), "5.00V"));
        }
        const bool low = lim_seam_connect(SERVO_LIMRUN_FAM_KST, 5000u, 1000u);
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
    CHECK(!lim_seam_connect(SERVO_LIMRUN_FAM_KST, 5000u, 1000u));
    prog5v_box_reset();
    CHECK(lim_seam_supply_why() == NULL);
}

/* The node channel's CHAN_CFG range must hold the run's pulses: RUDDER
 * AUTO's 10% margin 950 to 2050us takes a channel of 950 to 2050us and is
 * refused on 951 or 2049, with both ranges on PORT; LIMIT RUN's PULSE MIN
 * and MAX 1000 to 2000us take 1000 to 2000us. */
TEST_CASE(the_channels_range_must_hold_the_runs_pulses)
{
    static const struct { uint16_t lo, hi; bool ok; } k_ra[] = {
        { 950u, 2050u, true }, { 951u, 2050u, false },
        { 950u, 2049u, false }, { 900u, 2100u, true },
    };
    for (size_t i = 0; i < sizeof(k_ra) / sizeof(k_ra[0]); ++i) {
        screen_on(SERVO_FN_RAUTO, 5000u);
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MIN_US] = k_ra[i].lo;
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MAX_US] = k_ra[i].hi;
        servo_node_drive_set_snap(&snap, now);
        const char *why = nr_range_why();
        CHECK_EQ(why == NULL, k_ra[i].ok);
        if (!k_ra[i].ok) {
            char want[96];
            snprintf(want, sizeof(want),
                     "NODE S3: CHANNEL %u-%uus, THE RUN NEEDS 950-2050us",
                     (unsigned)k_ra[i].lo, (unsigned)k_ra[i].hi);
            CHECK(has(why, want));
            rauto_row_t row = RAR_COUNT;
            CHECK(has(rauto_hold_blocked(&row), "THE RUN NEEDS"));
            CHECK_EQ(row, RAR_PORT);
        }
    }
    screen_on(SERVO_FN_LIMRUN, 5000u);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 1000u;
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2000u;
    servo_node_drive_set_snap(&snap, now);
    CHECK(nr_range_why() == NULL);
    snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_MIN_US] = 1001u;
    servo_node_drive_set_snap(&snap, now);
    limrun_row_t lrow = LRR_COUNT;
    CHECK(has(lim_hold_blocked(&lrow), "CHANNEL 1001-2000us, THE RUN NEEDS 1000-2000us"));
    CHECK_EQ(lrow, LRR_PORT);
    /* A local target: no such check. */
    settings_set(SET_SERVO_TARGET, 0.0f);
    CHECK(nr_range_why() == NULL);
    CHECK(nr_cmd_ok(3000u));
}

/* A command past the channel's range while the run goes ends it: the node
 * would hold the pulse at the channel's end and the run take an end it
 * never reached. */
TEST_CASE(a_command_past_the_channels_range_ends_the_run)
{
    if (!limit_run_started()) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    srvn_req_t q;
    while (srvn_screen_take(&q)) { }
    CHECK(nr_cmd_ok(950u));
    CHECK(nr_cmd_ok(2050u));
    CHECK(servo_screen_limit_running());
    CHECK(!nr_cmd_ok(949u));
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
    CHECK_EQ(servo_node_drive_chan(3u, &c), SND_OK);
    CHECK_EQ(c.min_us, 950u);
    CHECK_EQ(c.max_us, 2050u);
    CHECK(nr_cmd_ok(2050u));
    /* Another port is not held: the expired snapshot reads nothing. */
    CHECK_EQ(servo_node_drive_chan(4u, &c), SND_NOT_READ);
    /* The run's end releases it. */
    lim_end_now(SERVO_TEST_AB_OPERATOR);
    for (int i = 0; i < 4; ++i) {
        packet_at(now + 50u, 60);
    }
    CHECK(!servo_screen_limit_running());
    CHECK_EQ(servo_node_drive_held(), 0u);
    CHECK_EQ(servo_node_drive_chan(3u, &c), SND_NOT_READ);
    snap_frozen = false;
}

/* The node's slot runs its own OUTPUTS rate whatever the local profile's:
 * a LIMIT RUN on a 50Hz node slot with HELI CYCLIC's 333Hz locally
 * records and reports 50Hz; a local target keeps the profile's. */
TEST_CASE(a_node_run_records_the_node_slots_rate)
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

/* RUDDER AUTO's frame-rate check on a node port reads the node slot's
 * OUTPUTS rate, not the local profile's: STANDARD PWM at 333Hz leaves no
 * 1000us pause after the margin's pulses past 2000us, yet a 50Hz slot
 * under it is READY; the slot at that 333Hz is refused on the RANGE row. */
TEST_CASE(rudder_autos_rate_check_reads_the_node_slots_rate)
{
    prof_type = 0;                      /* STANDARD PWM, 333Hz */
    prof_hz = 333u;
    rauto_ready_up();
    prof_type = 0;
    prof_hz = 0u;
    CHECK_EQ(servo_screen_frame_hz(), 333u);
    CHECK_EQ(nr_rate_hz(333u), 50u);
    const char *why = rauto_hold_blocked(NULL);
    CHECK(why == NULL);
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 333u;
    servo_node_drive_set_snap(&snap, now);
    rauto_row_t row = RAR_COUNT;
    why = rauto_hold_blocked(&row);
    CHECK(has(why, "MARGIN NEEDS"));
    CHECK_EQ(row, RAR_RANGE);
    snap.out[2u * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 50u;
    servo_node_drive_set_snap(&snap, now);
    angle_feed = false;
}

/* The node's IOmcu slews a channel itself (CHAN_CFG SLEW): LIMIT RUN,
 * RUDDER AUTO and TEST refuse a node channel with SLEW 1, naming it on
 * PORT, and take it at SLEW 0. */
TEST_CASE(a_node_channel_that_slews_refuses_the_runs)
{
    static const char k_why[] =
        "NODE S3: CHANNEL SLEW 0.1%/s, THE RUN NEEDS 0: SET CHAN_CFG ON OUTPUTS";
    for (int fn = 0; fn < 3; ++fn) {
        if (fn == 1) {
            rauto_ready_up();
            angle_feed = false;
        } else {
            screen_on(fn == 0 ? SERVO_FN_LIMRUN : SERVO_FN_TEST, 5000u);
        }
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_SLEW] = 1u;
        servo_node_drive_set_snap(&snap, now);
        const char *why = fn == 0   ? lim_hold_blocked(NULL)
                          : fn == 1 ? rauto_hold_blocked(NULL)
                                    : test_hold_blocked(NULL);
        CHECK(has(why, k_why));
        snap.cfg[5u * LINK_CC_STRIDE + LINK_CC_SLEW] = 0u;
        servo_node_drive_set_snap(&snap, now);
        why = fn == 0   ? lim_hold_blocked(NULL)
              : fn == 1 ? rauto_hold_blocked(NULL)
                        : test_hold_blocked(NULL);
        CHECK(!has(why, "SLEW"));
    }
    /* SLEW 0: the run goes. */
    if (!limit_run_started()) {
        T_FAIL("the limit run did not start: %s", lim_hold_blocked(NULL));
        return;
    }
    lim_end_now(SERVO_TEST_AB_OPERATOR);
    for (int i = 0; i < 20; ++i) {
        packet_at(now + 50u, 60);
    }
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
    RUN(the_channels_range_must_hold_the_runs_pulses);
    RUN(a_command_past_the_channels_range_ends_the_run);
    RUN(a_failed_node_sequence_switches_the_node_off_not_the_local_supplies);
    RUN(the_runs_channel_stands_through_an_expired_snapshot);
    RUN(a_node_run_records_the_node_slots_rate);
    RUN(rudder_autos_rate_check_reads_the_node_slots_rate);
    RUN(a_node_channel_that_slews_refuses_the_runs);
    RUN(the_run_off_on_a_node_port_is_safe_port_and_rail);
    RUN(the_run_lines_name_each_node_port_its_channel_and_shunt);
    return test_summary("servo_node_runs");
}
