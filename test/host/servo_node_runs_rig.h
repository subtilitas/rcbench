/**
 * @file servo_node_runs_rig.h
 * @brief The SERVO screen with a servo node port as its target, for the
 *        suites that start LIMIT RUN and RUDDER AUTO on one: the node's view
 *        and packets, the tunnel's snapshot, the KST model's port, the
 *        run's report, and each run started through its hold and sequence.
 *
 * node_k is the port, 1 to 9.  node_feed, when set, is the suite's own node:
 * it gives the snapshot and the programmers' half instead of the rig's.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "order_stamp.h"
#include "servo_screen_rig.h"
#include "servo_spots.h"

#include "link_pages_kst.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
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

/* servo_screen_int.h's, which no suite of this rig includes. */
void lim_begin(void);
bool nr_on(void);
void nr_times(uint32_t *bench_ms, uint32_t *stale_ms);
void svs_run_off(void);
void nr_run_lines(char *out, size_t on, char *mbuf, size_t mn,
                  uint16_t *shunt);
bool lim_seam_connect(uint8_t fam, uint16_t mv, uint16_t ma, bool probe);
bool nr_cmd_ok(uint16_t us);
bool nr_begin(void);
const char *nr_meter_why(void);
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

/** @brief The port's window holds a clipped current sample (clip bit 2). */
static bool pkt_clip;

/** @brief The port's window holds no current sample that is not clipped. */
static bool pkt_no_i;

/** @brief No snapshot read: a programmer session holds the tunnel. */
static bool snap_frozen;

/** @brief Readings of the angle source come with each packet. */
static bool angle_feed;

/** @brief The run's report as the card takes it. */
static char report[16384];
static size_t report_len;

/** @brief The run's items for the card, taken: its report lines kept. */
static inline void drain(void)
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
static inline void push(void)
{
    v.win_fresh = v.win_age_ms < SRV_WIN_STALE_MS;   /* as srv_node_view() */
    wireless_pane_set_srv(&v);
    srvn_screen_set_view(&v, now);
}

/** @brief The port the runs go on, 1 to 9. */
static unsigned node_k = 3u;
/** @brief The programming port a run drives, from 0. */
#define RIG_PORT 1u
/** @brief Its bit in the node's masks. */
#define K_BIT ((uint16_t)(1u << (node_k - 1u)))
/** @brief The suite's own node, fed to the screen at a clock; NULL is the
 *         rig's. */
static void (*node_feed)(uint32_t t);

/** @brief A node ready to drive the port at @p rail_mv: streaming, the rail
 *         and the port on, SOURCE BENCH with PASS, its set point read.  The
 *         port's pin is the IOmcu's programming port 2's for a run, FUNC
 *         SERVO PWM, 1000 to 2000us; for another function slot 2's, PWM with
 *         channel 5 a surface of 950 to 2050us. */
static inline void ready_node(uint16_t rail_mv, bool run)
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
    v.f.port_on = K_BIT;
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
    v.w.win.src = (uint32_t)RCNODE_SSRC_BENCH << (2u * (node_k - 1u));
    v.w.win.have_i = K_BIT;
    v.w.win.have_v = K_BIT;
    v.w.win.ch[node_k - 1u].mean_ma = 60;
    v.w.win.ch[node_k - 1u].mean_mv = rail_mv;
    v.w.win.ch[node_k - 1u].out_us = 1500u;
    push();
    memset(&snap, 0, sizeof(snap));
    snap.complete = true;
    snap.have_out = true;
    snap.have_cfg = true;
    snap.have_prog = true;
    snap.at_ms = now - 100u;
    snap.prog[LINK_PG_COUNT] = LINK_PG_PORTS_MAX;
    for (uint8_t p = 0u; p < LINK_PG_PORTS_MAX; ++p) {
        snap.prog[LINK_PG_REG(p, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
    }
    snap.prog[LINK_PG_FUNC(RIG_PORT)] = (uint16_t)LINK_PG_FN_SERVO_PWM;
    snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_MIN_US)] = 1000u;
    snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_MAX_US)] = 2000u;
    if (run) {
        snap.prog[LINK_PG_FLAGS] = LINK_PG_F_BOUND(RIG_PORT);
        snap.prog[LINK_PG_REG(RIG_PORT, LINK_PG_PIN)] =
            port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, node_k);
    }
    uint16_t *o = &snap.out[2u * LINK_OS_STRIDE];
    o[LINK_OS_DRIVER] = run ? LINK_DRIVER_NONE : LINK_DRIVER_PWM;
    o[LINK_OS_PIN] = port_ref_node_gpio((uint8_t)OUTBIND_BOARD_RSN9, node_k);
    o[LINK_OS_RANGE] = LINK_OS_RANGE_OF(5u, 1u);
    o[LINK_OS_RATE_HZ] = 50u;
    uint16_t *c = &snap.cfg[5u * LINK_CC_STRIDE];
    c[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    c[LINK_CC_MIN_US] = 950u;      /* RUDDER AUTO's 10% margin */
    c[LINK_CC_MAX_US] = 2050u;
    (void)servo_node_drive_take_source();
    if (node_feed != NULL) {
        node_feed(now);
        return;
    }
    servo_node_drive_set_snap(&snap, now);
    /* The node half of the programmers takes a session on the port. */
    prog_node_set(0u, false);
}

/** @brief A fresh SERVO screen on @p fn with the port the target. */
static inline void screen_on(servo_fn_t fn, uint16_t rail_mv)
{
    fresh();
    ui_router_init();
    ready_node(rail_mv, fn == SERVO_FN_LIMRUN || fn == SERVO_FN_RAUTO);
    settings_set(SET_SERVO_TARGET, (float)(node_k + 4u));
    go(fn);
    servo_screen_clock(now);
    srvn_req_t q;
    while (srvn_screen_take(&q)) { }
}

/** @brief Whether @p hay holds @p needle. */
static inline bool has(const char *hay, const char *needle)
{
    return hay != NULL && strstr(hay, needle) != NULL;
}

/** @brief The node's next packet at @p t with the port at @p ma, the screen
 *         ticked at it. */
static inline void packet_at(uint32_t t, int16_t ma)
{
    now = t;
    rcnode_srv_win_t w = v.w.win;
    w.num = pkt_num++;
    w.swin = pkt_swin++;
    w.state = v.f.arm;
    w.ch[node_k - 1u].mean_ma = ma;
    w.ch[node_k - 1u].max_ma = pkt_max != 0 ? pkt_max : (int16_t)(ma + 20);
    w.ch[node_k - 1u].mean_mv = v.f.rail_mv;
    if (pkt_clip) {
        w.clip = K_BIT;
    }
    if (pkt_no_i) {
        w.have_i = (uint16_t)(w.have_i & ~K_BIT);
        w.ch[node_k - 1u].mean_ma = 0;
        w.ch[node_k - 1u].max_ma = 0;
    }
    srvn_push(&v, &w, t);
    v.win_age_ms = 0u;
    push();
    if (!snap_frozen) {
        snap.at_ms = t - 100u;  /* the tunnel reads it again */
    }
    if (node_feed != NULL) {
        node_feed(t);
    } else {
        servo_node_drive_set_snap(&snap, t);
    }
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
 *         SAFE, the port's OFF and the rail's OFF. */
static inline bool all_off_queued(void)
{
    bool safe = false, port = false, rail = false;
    srvn_req_t q;
    while (srvn_screen_take(&q)) {
        safe = safe || q.kind == SRVN_REQ_SAFE;
        port = port || (q.kind == SRVN_REQ_PORT && q.on == 0u
                        && (q.a & K_BIT) != 0u);
        rail = rail || (q.kind == SRVN_REQ_RAIL && q.on == 0u);
    }
    return safe && port && rail;
}

/** @brief The screen's commands, taken: whether one was @p kind. */
static inline bool posted(servo_cmd_kind_t kind)
{
    bool seen = false;
    servo_cmd_t c;
    while (servo_screen_take(&c)) {
        order_unmoved(&c);
        seen = seen || c.kind == kind;
    }
    return seen;
}

/** @brief A LIMIT RUN on the port started through its hold's sequence: the ARM
 *         the sequence posts taken by the node (the screen reads ARMED).
 *  @return whether the run goes. */
/** @brief The KST model's port in PWM, as the node half publishes it. */
static inline void kst_in_pwm(void)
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
static inline bool arm_through(bool (*running)(void), uint32_t ms)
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
            if (node_feed == NULL) {
                prog_node_set(RIO_PROG_NODE_ARMED, false);
            }
        } else {
            v.f.arm = RCNODE_SRV_ARMED;
            push();
            if (node_feed == NULL) {
                prog_node_set(RIO_PROG_LOCAL_ARMED, false);
            }
            servo_screen_set_armed(true);
        }
    }
    return running();
}

/** @brief A LIMIT RUN on the port started through its hold's sequence, end to
 *         end.  @return whether the run goes. */
static inline bool limit_run_started(void)
{
    screen_on(SERVO_FN_LIMRUN, 5000u);
    if (prof_hz != 0u) {
        apply_profile(prof_type, prof_hz);  /* the local profile's rate */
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

/** @brief RUDDER AUTO on the port with ANGLE SOURCE NODE up to its START: the
 *         angle source, ZERO at the surface's neutral, the packets. */
static inline void rauto_ready_up(void)
{
    screen_on(SERVO_FN_RAUTO, 5000u);
    if (prof_hz != 0u) {
        apply_profile(prof_type, prof_hz);  /* the local profile's rate */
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

/** @brief RUDDER AUTO on the port with ANGLE SOURCE NODE started end to end:
 *         ZERO, START's 2s hold, the sequence, the node's card.
 *  @return whether the run goes. */
static inline bool rauto_run_started(void)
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
