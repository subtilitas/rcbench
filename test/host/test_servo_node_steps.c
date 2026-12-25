/**
 * @file test_servo_node_steps.c
 * @brief A single-servo run of the SERVO screen on a servo node port
 *        (servo_node_run.h): the windows as the run's meter, the gap rule
 *        of decision 4d, the node's stall rule and the panel's own stall
 *        judgment, and every end with what it switches off, each at its
 *        boundary.
 *
 * The failures this is about: a stalled servo the run drives on; a radio
 * gap that ends a run it should ride, or one it should end that rides; a
 * programmer session the tunnel cut that the run outlives; an end that
 * leaves the node's port or rail on; a report that names no reason.
 *
 * Cases:
 * - the_gap_rule_turns_at_150ms_300ms_and_10s
 * - a_start_asks_the_stall_rule_for_the_port_alone
 * - a_start_is_refused_out_of_range_or_without_a_stream
 * - the_ports_channel_of_each_new_sense_window_is_the_meter
 * - one_late_gap_rides_and_a_second_within_10s_ends_the_run
 * - a_late_gap_10s_after_the_first_rides_again
 * - a_300ms_gap_ends_the_run_299ms_does_not
 * - the_panel_stops_a_stall_two_windows_past_the_nodes_rule
 * - the_stall_rule_counts_50ms_windows_at_either_stream_rate
 * - alternating_windows_at_100ms_packets_are_no_stall
 * - a_packet_newer_than_the_frames_clock_is_no_silence
 * - no_stall_row_while_the_run_switches_the_bench_or_across_a_lost_window
 * - the_nodes_stall_stop_ends_the_run_every_output_off
 * - a_session_cut_ends_the_run_as_an_error
 * - stop_link_trip_and_left_armed_each_end_the_run_all_off
 * - done_ends_the_stall_rule_alone_and_user_switches_all_off
 * - each_end_names_its_reason_and_the_node_reasons_are_errors
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_power.h"
#include "out_bind.h"
#include "servo_node_run.h"
#include "srvn_push.h"

/** @brief The node's view, the clock and the run's requests. */
typedef struct {
    srv_view_t v;         /**< the view the run reads */
    uint32_t   now;       /**< the clock */
    uint16_t   num;       /**< the next packet's number */
    uint16_t   swin;      /**< the next sense window's number */
    srvn_req_t req[64];   /**< requests, in order */
    int        nreq;      /**< their count */
} rig_t;

static rig_t g;
static snr_t run;

/** @brief The run's request, kept. */
static void io_ask(void *ctx, srvn_req_kind_t kind, uint8_t on, uint16_t a,
                   uint16_t b)
{
    rig_t *r = ctx;
    if (r->nreq < (int)(sizeof(r->req) / sizeof(r->req[0]))) {
        r->req[r->nreq++] = (srvn_req_t){ (uint8_t)kind, on, a, b };
    }
}

/** @brief A linked node, ARMED, streaming at 20 a second, its rail on at
 *         5.00V and every port on; no run. */
static void up(void)
{
    memset(&g, 0, sizeof(g));
    g.now = 50000u;
    g.num = 1u;
    g.swin = 100u;
    srv_view_t *v = &g.v;
    v->link = (uint8_t)SRV_LINK_UP;
    v->fresh = true;
    v->win_fresh = true;
    v->win_st = (uint8_t)SRV_WINS_ON;
    v->win_steps = 1u;
    v->w.have_win = true;
    v->w.since_ms = 900u;
    v->f.arm = RCNODE_SRV_ARMED;
    v->f.board = OUTBIND_BOARD_RSN9;
    v->f.flags = RCNODE_SF_ACCEPTED | RCNODE_SF_IOMCU | RCNODE_SF_RAIL;
    v->f.fitted = 0x01FFu;
    v->f.port_on = 0x01FFu;
    v->f.rail_mv = 5000u;
    v->w.win.flags = RCNODE_SWF_IOMCU | RCNODE_SWF_SENSE;
    v->w.win.have_i = 0x01FFu;
    v->w.win.have_v = 0x01FFu;
    v->w.win.op_seq = 7u;
    const snr_io_t io = { io_ask, &g };
    snr_init(&run, &io);
}

/** @brief What the run watches now. */
static snr_in_t in_now(bool expect)
{
    const snr_in_t in = { &g.v, 0u, expect, false };
    return in;
}

/** @brief A packet arriving at @p t with S3 at @p ma, every other port 5mA. */
static void pkt_at(uint32_t t, int16_t ma)
{
    g.now = t;
    rcnode_srv_win_t w = g.v.w.win;
    w.num = g.num++;
    w.swin = g.swin++;
    w.state = g.v.f.arm;
    for (unsigned k = 0; k < RCNODE_SRV_CH; ++k) {
        w.ch[k].mean_ma = (k == 2u) ? ma : 5;
        w.ch[k].max_ma = (int16_t)(w.ch[k].mean_ma + 30);
        w.ch[k].mean_mv = 4980u;
    }
    srvn_push(&g.v, &w, t);
}

/** @brief Start on S3: 1000mA for 400ms (8 windows at 50ms). */
static void start_s3(void)
{
    const snr_in_t in = in_now(true);
    CHECK(snr_start(&run, 3u, 1000u, 400u, &in, g.now));
    g.nreq = 0;
}

/** @brief The windows and the watch at the packet just pushed.
 *  @return The windows handed to the run. */
static size_t step(bool expect)
{
    const snr_in_t in = in_now(expect);
    servo_test_win_t w[SRV_WIN_RING];
    const size_t n = snr_windows(&run, &in, g.now, w, SRV_WIN_RING);
    (void)snr_watch(&run, &in, g.now);
    return n;
}

/** @brief Whether the requests from @p from are the all-off asks in their
 *         order: the stall rule ended, SAFE, S3 OFF, the rail OFF. */
static bool all_off_from(int from)
{
    if (g.nreq - from != 4) {
        return false;
    }
    const srvn_req_t *q = &g.req[from];
    return q[0].kind == SRVN_REQ_STALL && q[0].a == 0u
           && q[1].kind == SRVN_REQ_SAFE
           && q[2].kind == SRVN_REQ_PORT && q[2].on == 0u && q[2].a == 0x0004u
           && q[3].kind == SRVN_REQ_RAIL && q[3].on == 0u;
}

TEST_CASE(the_gap_rule_turns_at_150ms_300ms_and_10s)
{
    CHECK_EQ(snr_gap_judge(149u, 50u, false, 0u), SNR_GAP_OK);
    CHECK_EQ(snr_gap_judge(150u, 50u, false, 0u), SNR_GAP_LATE);
    CHECK_EQ(snr_gap_judge(299u, 50u, false, 0u), SNR_GAP_LATE);
    CHECK_EQ(snr_gap_judge(300u, 50u, false, 0u), SNR_GAP_STALE);
    CHECK_EQ(snr_gap_judge(300u, 50u, true, 50000u), SNR_GAP_STALE);
    /* At 10 packets a second: late from 250ms. */
    CHECK_EQ(snr_gap_judge(249u, 100u, false, 0u), SNR_GAP_OK);
    CHECK_EQ(snr_gap_judge(250u, 100u, false, 0u), SNR_GAP_LATE);
    /* A second late gap: within 10s it ends, from 10s it rides. */
    CHECK_EQ(snr_gap_judge(150u, 50u, true, 9999u), SNR_GAP_TWICE);
    CHECK_EQ(snr_gap_judge(150u, 50u, true, 10000u), SNR_GAP_LATE);
    CHECK_EQ(snr_gap_judge(149u, 50u, true, 10u), SNR_GAP_OK);
    /* The stall rule's windows: rounded up, 1 to 20. */
    CHECK_EQ(snr_stall_wins(400u, 50u), 8u);
    CHECK_EQ(snr_stall_wins(401u, 50u), 9u);
    CHECK_EQ(snr_stall_wins(1000u, 50u), 20u);
    CHECK_EQ(snr_stall_wins(1001u, 50u), 20u);
    CHECK_EQ(snr_stall_wins(1000u, 100u), 10u);
    CHECK_EQ(snr_stall_wins(0u, 50u), 1u);
    CHECK_EQ(snr_stall_wins(50u, 0u), 1u);
}

TEST_CASE(a_start_asks_the_stall_rule_for_the_port_alone)
{
    up();
    const snr_in_t in = in_now(true);
    CHECK(snr_start(&run, 3u, 1000u, 400u, &in, g.now));
    CHECK(snr_running(&run));
    CHECK_EQ(g.nreq, 1);
    CHECK_EQ(g.req[0].kind, SRVN_REQ_STALL);
    CHECK_EQ(g.req[0].on, 8u);         /* windows in a row */
    CHECK_EQ(g.req[0].a, 0x0004u);     /* S3 alone */
    CHECK_EQ(g.req[0].b, 1000u);
    /* A second start while one goes asks nothing. */
    CHECK(!snr_start(&run, 4u, 1000u, 400u, &in, g.now));
    CHECK_EQ(g.nreq, 1);
}

TEST_CASE(a_start_is_refused_out_of_range_or_without_a_stream)
{
    up();
    snr_in_t in = in_now(true);
    CHECK(!snr_start(&run, 0u, 1000u, 400u, &in, g.now));
    CHECK(!snr_start(&run, 10u, 1000u, 400u, &in, g.now));
    CHECK(!snr_start(&run, 3u, 0u, 400u, &in, g.now));
    CHECK(!snr_start(&run, 3u, 32768u, 400u, &in, g.now));
    CHECK(!snr_start(&run, 3u, 1000u, 400u, NULL, g.now));
    g.v.win_fresh = false;
    CHECK(!snr_start(&run, 3u, 1000u, 400u, &in, g.now));
    g.v.win_fresh = true;
    in.v = NULL;
    CHECK(!snr_start(&run, 3u, 1000u, 400u, &in, g.now));
    CHECK_EQ(g.nreq, 0);
    CHECK(!snr_running(&run));
    /* The ends of the ranges are taken. */
    in = in_now(true);
    CHECK(snr_start(&run, 9u, 32767u, 400u, &in, g.now));
    snr_stop(&run, SNR_END_DONE);
    CHECK(snr_start(&run, 1u, 1u, 400u, &in, g.now));
}

TEST_CASE(the_ports_channel_of_each_new_sense_window_is_the_meter)
{
    up();
    pkt_at(g.now, 900);                 /* before the start: not the run's */
    start_s3();
    const snr_in_t in = in_now(true);
    servo_test_win_t w[SRV_WIN_RING];
    CHECK_EQ(snr_windows(&run, &in, g.now, w, SRV_WIN_RING), 0u);
    pkt_at(g.now + 50u, 420);
    CHECK_EQ(snr_windows(&run, &in, g.now, w, SRV_WIN_RING), 1u);
    CHECK_EQ(w[0].mean_ma, 420);
    CHECK_EQ(w[0].max_ma, 450);
    CHECK_EQ(w[0].min_ma, 420);         /* no lowest in the packet */
    CHECK_EQ(w[0].mean_mv, 4980u);
    CHECK_EQ(w[0].min_mv, 4980u);
    CHECK(w[0].current && w[0].voltage);
    CHECK_EQ(w[0].taken_ms, g.now);     /* its arrival */
    CHECK_EQ(w[0].number, (uint16_t)(g.swin - 1u));
    /* A packet that repeats its sense window is no new window. */
    g.v.w.win.flags |= RCNODE_SWF_REPEAT;
    pkt_at(g.now + 50u, 430);
    CHECK_EQ(snr_windows(&run, &in, g.now, w, SRV_WIN_RING), 0u);
    g.v.w.win.flags &= (uint8_t)~RCNODE_SWF_REPEAT;
    /* Nor is one without a sense window. */
    g.v.w.win.flags &= (uint8_t)~RCNODE_SWF_SENSE;
    pkt_at(g.now + 50u, 430);
    CHECK_EQ(snr_windows(&run, &in, g.now, w, SRV_WIN_RING), 0u);
    g.v.w.win.flags |= RCNODE_SWF_SENSE;
    /* A window without current samples is handed on as such. */
    g.v.w.win.have_i = (uint16_t)(0x01FFu & ~0x0004u);
    pkt_at(g.now + 50u, 430);
    CHECK_EQ(snr_windows(&run, &in, g.now, w, SRV_WIN_RING), 1u);
    CHECK(!w[0].current);
    CHECK_EQ(w[0].mean_ma, 0);
    /* Several packets in one frame come in order; the room is kept. */
    g.v.w.win.have_i = 0x01FFu;
    pkt_at(g.now + 50u, 100);
    pkt_at(g.now + 50u, 200);
    pkt_at(g.now + 50u, 300);
    CHECK_EQ(snr_windows(&run, &in, g.now, w, 2u), 2u);
    CHECK_EQ(w[0].mean_ma, 100);
    CHECK_EQ(w[1].mean_ma, 200);
    CHECK(snr_running(&run));
    CHECK_EQ(g.nreq, 0);
}

TEST_CASE(one_late_gap_rides_and_a_second_within_10s_ends_the_run)
{
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    CHECK_EQ(step(true), 1u);
    /* 149ms: on time. */
    pkt_at(g.now + 149u, 100);
    CHECK_EQ(step(true), 1u);
    CHECK_EQ(run.lates, 0u);
    /* 150ms: late, it rides. */
    const uint32_t first = g.now + 150u;
    pkt_at(first, 100);
    CHECK_EQ(step(true), 1u);
    CHECK_EQ(run.lates, 1u);
    CHECK(snr_running(&run));
    /* On time until 9999ms after the first late one, then late again. */
    while (g.now + 50u < first + 9999u - 150u) {
        pkt_at(g.now + 50u, 100);
        (void)step(true);
    }
    CHECK(snr_running(&run));
    const int from = g.nreq;
    pkt_at(first + 9999u, 100);
    CHECK(g.now - run.last_ms >= 150u);
    CHECK_EQ(step(true), 0u);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_LATE);
    CHECK_EQ(run.errors, 1u);
    CHECK_EQ(run.err_end, SNR_END_LATE);
    CHECK(all_off_from(from));
}

TEST_CASE(a_late_gap_10s_after_the_first_rides_again)
{
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    const uint32_t first = g.now + 200u;
    pkt_at(first, 100);
    (void)step(true);
    CHECK_EQ(run.lates, 1u);
    while (g.now + 50u < first + 10000u - 200u) {
        pkt_at(g.now + 50u, 100);
        (void)step(true);
    }
    pkt_at(first + 10000u, 100);
    CHECK(g.now - run.last_ms >= 150u);
    (void)step(true);
    CHECK(snr_running(&run));
    CHECK_EQ(run.lates, 2u);
    CHECK_EQ(run.errors, 0u);
}

TEST_CASE(a_300ms_gap_ends_the_run_299ms_does_not)
{
    /* A packet 299ms after the last rides as a late gap. */
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    pkt_at(g.now + 299u, 100);
    (void)step(true);
    CHECK(snr_running(&run));
    /* The watch at 299ms without a packet: still on; at 300ms: ended. */
    const uint32_t last = g.now;
    g.now = last + 299u;
    (void)step(true);
    CHECK(snr_running(&run));
    const int from = g.nreq;
    g.now = last + 300u;
    (void)step(true);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_STREAM);
    CHECK(all_off_from(from));
    CHECK_EQ(run.errors, 1u);   /* an error: the panel latches STOP */
    /* A packet that arrives 300ms after the last ends it in the windows. */
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    pkt_at(g.now + 300u, 100);
    const snr_in_t in = in_now(true);
    servo_test_win_t w[SRV_WIN_RING];
    CHECK_EQ(snr_windows(&run, &in, g.now, w, SRV_WIN_RING), 0u);
    CHECK_EQ(run.end, SNR_END_STREAM);
    /* No packet at all after the start: 300ms ends it. */
    up();
    start_s3();
    const uint32_t t0 = g.now;
    g.now = t0 + 299u;
    (void)step(true);
    CHECK(snr_running(&run));
    g.now = t0 + 300u;
    (void)step(true);
    CHECK_EQ(run.end, SNR_END_STREAM);
}

TEST_CASE(the_panel_stops_a_stall_two_windows_past_the_nodes_rule)
{
    /* The node's rule asks 8 windows; the panel stops at 10. */
    up();
    start_s3();
    /* 999mA: under the threshold, never a stall. */
    for (int i = 0; i < 30; ++i) {
        pkt_at(g.now + 50u, 999);
        (void)step(true);
    }
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 0u);
    /* A negative current at the magnitude is none either. */
    for (int i = 0; i < 30; ++i) {
        pkt_at(g.now + 50u, -1500);
        (void)step(true);
    }
    CHECK(snr_running(&run));
    /* 1000mA: 9 windows in a row ride (the node's 8 and one more). */
    for (int i = 0; i < 9; ++i) {
        pkt_at(g.now + 50u, 1000);
        (void)step(true);
    }
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 9u);
    const int from = g.nreq;
    pkt_at(g.now + 50u, 1000);
    CHECK_EQ(step(true), 0u);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_STALL_P);
    CHECK_EQ(run.errors, 1u);
    CHECK(all_off_from(from));
    CHECK_EQ(snr_abort_of(SNR_END_STALL_P), SERVO_TEST_AB_STALL);
}

/* The node's rule counts its 50ms sense windows, 8 for 400ms, at either
 * stream rate.  The panel's row counts the windows it received, each once:
 * at 20 packets a second (the rate a node run asks) it stops at the 10th
 * window in a row (the node's 8 and 2 more).  At 10 a second the stream
 * carries every second window, so the row never passes 1: a window the
 * panel did not see is never counted high, and the node's rule is the
 * stop there. */
TEST_CASE(the_stall_rule_counts_50ms_windows_at_either_stream_rate)
{
    for (uint8_t steps = 1u; steps <= 2u; ++steps) {
        up();
        g.v.win_steps = steps;
        const snr_in_t in = in_now(true);
        CHECK(snr_start(&run, 3u, 1000u, 400u, &in, g.now));
        CHECK_EQ(g.req[0].on, 8u);
        CHECK_EQ(run.stall_wins, 8u);
        g.nreq = 0;
        const uint32_t per = 50u * steps;
        for (int i = 0; i < 9; ++i) {
            g.swin = (uint16_t)(g.swin + steps - 1u);
            pkt_at(g.now + per, 1000);
            (void)step(true);
        }
        CHECK(snr_running(&run));
        CHECK_EQ(run.stall_row, steps == 1u ? 9u : 1u);
        g.swin = (uint16_t)(g.swin + steps - 1u);
        pkt_at(g.now + per, 1000);
        (void)step(true);
        CHECK_EQ(snr_running(&run), steps == 2u);
        if (steps == 1u) {
            CHECK_EQ(run.end, SNR_END_STALL_P);
        }
    }
}

/* 100ms packets over sense windows that alternate 1000mA and 0mA, the
 * stream carrying each 1000mA one: never a stall on the node (no 2 high
 * windows in a row), and no stop on the panel after 40 packets either. */
TEST_CASE(alternating_windows_at_100ms_packets_are_no_stall)
{
    up();
    g.v.win_steps = 2u;
    start_s3();
    for (int i = 0; i < 40; ++i) {
        ++g.swin;                       /* the 0mA window, not carried */
        pkt_at(g.now + 100u, 1000);
        (void)step(true);
    }
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 1u);
}

/* The frame reads its clock before it copies the view: a packet stamped
 * 1ms or 50ms after the frame's clock is no 300ms silence; one 300ms
 * before it is. */
TEST_CASE(a_packet_newer_than_the_frames_clock_is_no_silence)
{
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    const uint32_t at = g.now;
    const snr_in_t in = in_now(true);
    servo_test_win_t w[SRV_WIN_RING];
    (void)snr_windows(&run, &in, at - 1u, w, SRV_WIN_RING);
    CHECK_EQ(snr_watch(&run, &in, at - 1u), SNR_END_NONE);
    CHECK_EQ(snr_watch(&run, &in, at - 50u), SNR_END_NONE);
    CHECK(snr_running(&run));
    CHECK(snr_watch(&run, &in, at + SNR_STALE_MS) != SNR_END_NONE);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_STREAM);
}

/* A window without S3's current reading starts the panel's row again, as
 * the node's does: 4 at 1000mA, a gap, 4, a gap, 2 never stops though 10
 * readings are at the threshold; 10 unbroken stop at the 10th (the node's
 * 8 and the panel's 2 more).  A gap is no silence: the meter's 300ms
 * stays the guard for long ones. */
TEST_CASE(a_window_without_a_reading_starts_the_stall_row_again)
{
    up();
    start_s3();
    static const int k_seq[] = { 4, -1, 4, -1, 2 };
    for (size_t i = 0; i < sizeof(k_seq) / sizeof(k_seq[0]); ++i) {
        if (k_seq[i] < 0) {
            g.v.w.win.have_i &= (uint16_t)~0x0004u;
            pkt_at(g.now + 50u, 1000);
            (void)step(true);
            CHECK_EQ(run.stall_row, 0u);
            g.v.w.win.have_i |= 0x0004u;
            continue;
        }
        for (int n = 0; n < k_seq[i]; ++n) {
            pkt_at(g.now + 50u, 1000);
            (void)step(true);
        }
    }
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 2u);
    /* The gaps were windows: no silence, the stream goes on. */
    CHECK_EQ(run.lost, 0u);
    /* 10 unbroken: the 9th rides, the 10th stops. */
    for (int n = 0; n < 9 - 2; ++n) {
        pkt_at(g.now + 50u, 1000);
        (void)step(true);
    }
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 9u);
    pkt_at(g.now + 50u, 1000);
    (void)step(true);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_STALL_P);
    /* Windows without readings for 300ms are no silence either, but no
     * window at all for 300ms is. */
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    g.now += SNR_STALE_MS;
    (void)step(true);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_STREAM);
}

TEST_CASE(no_stall_row_while_the_run_switches_the_bench_or_across_a_lost_window)
{
    up();
    start_s3();
    /* The run's programmer session: SAFE, the bench switched. */
    for (int i = 0; i < 30; ++i) {
        pkt_at(g.now + 50u, 2000);
        (void)step(false);
    }
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 0u);
    /* ARMED again: a row of 9, then a packet the radio lost. */
    for (int i = 0; i < 9; ++i) {
        pkt_at(g.now + 50u, 2000);
        (void)step(true);
    }
    CHECK_EQ(run.stall_row, 9u);
    ++g.num;                            /* one packet lost */
    pkt_at(g.now + 100u, 2000);
    (void)step(true);
    CHECK(snr_running(&run));
    CHECK_EQ(run.stall_row, 1u);
    CHECK_EQ(run.lost, 1u);
    /* A window without current samples starts the row again. */
    g.v.w.win.have_i = (uint16_t)(0x01FFu & ~0x0004u);
    pkt_at(g.now + 50u, 2000);
    (void)step(true);
    CHECK_EQ(run.stall_row, 0u);
    g.v.w.win.have_i = 0x01FFu;
    pkt_at(g.now + 50u, 0);
    (void)step(true);
    CHECK_EQ(run.stall_row, 0u);
}

TEST_CASE(the_nodes_stall_stop_ends_the_run_every_output_off)
{
    up();
    start_s3();
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    /* The node takes the rule. */
    g.v.w.win.op = RCNODE_OP_SRV_STALL;
    g.v.w.win.op_res = RCNODE_SOR_TAKEN;
    g.v.w.win.op_why = 0u;
    g.v.w.win.op_seq = 8u;
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    CHECK_EQ(run.stall_rule, 2u);
    CHECK(snr_running(&run));
    /* Its stall stop on S3: op_why names the channel. */
    g.v.w.win.op_why = 3u;
    g.v.w.win.op_seq = 9u;
    g.v.f.arm = RCNODE_SRV_SAFE;        /* the node's STOP took it SAFE */
    g.v.stopped = true;                 /* and the panel latched its STOP */
    const int from = g.nreq;
    pkt_at(g.now + 50u, 1500);
    (void)step(true);
    CHECK(!snr_running(&run));
    CHECK_EQ(run.end, SNR_END_STALL);   /* the stall, not the STOP, is named */
    CHECK_EQ(run.errors, 1u);           /* an error of the run's too */
    CHECK(all_off_from(from));
    CHECK_EQ(snr_abort_of(SNR_END_STALL), SERVO_TEST_AB_SNODE_STALL);
    /* A rule the node refused is kept as such. */
    up();
    start_s3();
    g.v.w.win.op = RCNODE_OP_SRV_STALL;
    g.v.w.win.op_res = RCNODE_SOR_REFUSED;
    g.v.w.win.op_seq = 8u;
    pkt_at(g.now + 50u, 100);
    (void)step(true);
    CHECK_EQ(run.stall_rule, 3u);
    CHECK(snr_running(&run));
}

TEST_CASE(a_session_cut_ends_the_run_as_an_error)
{
    up();
    snr_in_t in = { &g.v, 41u, true, false };
    CHECK(snr_start(&run, 3u, 1000u, 400u, &in, g.now));
    g.nreq = 0;
    /* A programmer session through the tunnel: SAFE, the count unmoved. */
    in.expect_armed = false;
    g.v.f.arm = RCNODE_SRV_SAFE;
    pkt_at(g.now + 50u, 100);
    CHECK_EQ(snr_watch(&run, &in, g.now), SNR_END_NONE);
    /* The write unanswered 1000ms: rio_prog counts it. */
    in.sessions = 42u;
    pkt_at(g.now + 50u, 100);
    CHECK_EQ(snr_watch(&run, &in, g.now), SNR_END_SESSION);
    CHECK(all_off_from(0));
    CHECK_EQ(snr_abort_of(SNR_END_SESSION), SERVO_TEST_AB_SNODE_SESSION);
    CHECK(servo_test_abort_error(SERVO_TEST_AB_SNODE_SESSION));
    /* Nothing more after the end. */
    CHECK_EQ(snr_watch(&run, &in, g.now), SNR_END_NONE);
    CHECK_EQ(g.nreq, 4);
}

TEST_CASE(stop_link_trip_and_left_armed_each_end_the_run_all_off)
{
    static const struct {
        int        what;
        snr_end_t  end;
    } k_case[] = {
        { 0, SNR_END_STOP }, { 1, SNR_END_LINK }, { 2, SNR_END_TRIP },
        { 3, SNR_END_LEFT }, { 4, SNR_END_LINK }, { 5, SNR_END_STREAM },
        { 6, SNR_END_NSTOP }, { 7, SNR_END_STOP },
    };
    for (size_t i = 0; i < sizeof(k_case) / sizeof(k_case[0]); ++i) {
        up();
        start_s3();
        pkt_at(g.now + 50u, 100);
        (void)step(true);
        switch (k_case[i].what) {
        case 0: g.v.stopped = true; break;           /* STOP, or a Dial loss */
        case 1: g.v.link = (uint8_t)SRV_LINK_OFF; break;
        case 2: ++g.v.trips; break;
        case 3: g.v.f.arm = RCNODE_SRV_SAFE; break;
        case 4: g.v.fresh = false; break;            /* no frame for 500ms */
        case 6:                         /* STOP on the node, answered here */
        case 7:                         /* the panel's, read back */
            g.v.stopped = true;
            g.v.f.arm = RCNODE_SRV_SAFE;
            g.v.f.panel = RCNODE_SRV_STOPPED;
            g.v.f.flags |= k_case[i].what == 7 ? RCNODE_SF_KA_STOP : 0u;
            break;
        default: g.v.win_fresh = false; break;
        }
        const snr_in_t in = in_now(true);
        CHECK_EQ(snr_watch(&run, &in, g.now), k_case[i].end);
        CHECK(!snr_running(&run));
        CHECK(all_off_from(0));
        /* Every end but the panel's STOP is an error the panel latches
         * STOP for, as servo_test_abort_error() classes its abort. */
        const bool err = k_case[i].end != SNR_END_STOP;
        CHECK_EQ(run.errors, err ? 1u : 0u);
        CHECK_EQ(servo_test_abort_error(snr_abort_of(k_case[i].end)), err);
        if (err) {
            CHECK_EQ(run.err_end, (uint8_t)k_case[i].end);
        }
    }
    /* No view at all: the link. */
    up();
    start_s3();
    CHECK_EQ(snr_watch(&run, NULL, g.now), SNR_END_LINK);
    CHECK(all_off_from(0));
    /* Left ARMED while the run switches the bench itself: no end. */
    up();
    start_s3();
    g.v.f.arm = RCNODE_SRV_ARM_ASK;
    pkt_at(g.now + 50u, 100);
    CHECK_EQ(step(false), 1u);
    CHECK(snr_running(&run));
}

TEST_CASE(done_ends_the_stall_rule_alone_and_user_switches_all_off)
{
    up();
    start_s3();
    snr_stop(&run, SNR_END_DONE);
    CHECK(!snr_running(&run));
    CHECK_EQ(g.nreq, 1);
    CHECK_EQ(g.req[0].kind, SRVN_REQ_STALL);
    CHECK_EQ(g.req[0].a, 0u);
    /* A second stop does nothing. */
    snr_stop(&run, SNR_END_USER);
    CHECK_EQ(g.nreq, 1);
    CHECK_EQ(run.end, SNR_END_DONE);
    /* STOP on the press, and a run whose own steps ended it as an error:
     * every output off. */
    up();
    start_s3();
    snr_stop(&run, SNR_END_USER);
    CHECK(all_off_from(0));
    CHECK_EQ(run.errors, 0u);
    up();
    start_s3();
    snr_stop(&run, SNR_END_STOP);
    CHECK(all_off_from(0));
    /* NONE is no end; NULL is safe throughout. */
    up();
    start_s3();
    snr_stop(&run, SNR_END_NONE);
    CHECK(snr_running(&run));
    snr_stop(NULL, SNR_END_USER);
    snr_init(NULL, NULL);
    CHECK(!snr_running(NULL));
    CHECK_EQ(snr_watch(NULL, NULL, 0u), SNR_END_NONE);
    CHECK_EQ(snr_windows(NULL, NULL, 0u, NULL, 0u), 0u);
    /* No io: an end asks nothing and still ends. */
    snr_t bare;
    snr_init(&bare, NULL);
    const snr_in_t in = in_now(true);
    CHECK(snr_start(&bare, 2u, 500u, 400u, &in, g.now));
    snr_stop(&bare, SNR_END_USER);
    CHECK(!snr_running(&bare));
}

/* The comparison's ask: the node is SAFE, and what was counted before the
 * ask is not of it. */
TEST_CASE(an_ask_ends_on_safe_an_error_or_the_rail_of_the_node)
{
    static const snr_end_t k_end[] = {
        SNR_END_NONE, SNR_END_SAFE, SNR_END_NODE, SNR_END_NODE, SNR_END_RAIL,
        SNR_END_RAIL,
    };
    for (int asks = 0; asks < 2; ++asks) {
        for (int e = 0; e < (int)(sizeof(k_end) / sizeof(k_end[0])); ++e) {
            up();
            start_s3();
            snr_in_t in = in_now(false);
            g.v.f.arm = RCNODE_SRV_SAFE;
            g.v.safe_asks = 3u;
            pkt_at(g.now + 50u, 100);
            CHECK_EQ(snr_watch(&run, &in, g.now), SNR_END_NONE);
            in.ask = asks == 1;
            g.v.safe_asks = 7u;             /* of the session before it */
            g.v.node_errs = 2u;
            /* The session's own off and on, a frame late. */
            g.v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
            pkt_at(g.now + 50u, 100);
            CHECK_EQ(snr_watch(&run, &in, g.now), SNR_END_NONE);
            g.v.f.flags |= RCNODE_SF_RAIL;
            pkt_at(g.now + 50u, 100);
            CHECK_EQ(snr_watch(&run, &in, g.now), SNR_END_NONE);
            switch (e) {
            case 1: ++g.v.safe_asks; break;
            case 2: ++g.v.node_errs; break;
            case 3: g.v.f.flags |= RCNODE_SF_IOMCU_LOST; break;
            case 4: g.v.f.flags &= (uint16_t)~RCNODE_SF_RAIL; break;
            case 5: g.v.f.port_on &= (uint16_t)~0x0004u; break;
            default: break;
            }
            pkt_at(g.now + 50u, 100);
            CHECK_EQ(snr_watch(&run, &in, g.now),
                     asks == 1 ? k_end[e] : SNR_END_NONE);
            CHECK(asks == 0 || e == 0 || all_off_from(0));
        }
    }
    CHECK_EQ(snr_abort_of(SNR_END_SAFE), SERVO_TEST_AB_SNODE_SAFE);
    CHECK_EQ(snr_abort_of(SNR_END_NODE), SERVO_TEST_AB_SNODE_ERROR);
    CHECK_EQ(snr_abort_of(SNR_END_RAIL), SERVO_TEST_AB_SUPPLY_OFF);
}

TEST_CASE(each_end_names_its_reason_and_the_node_reasons_are_errors)
{
    CHECK_EQ(snr_abort_of(SNR_END_NONE), SERVO_TEST_AB_NONE);
    CHECK_EQ(snr_abort_of(SNR_END_DONE), SERVO_TEST_AB_NONE);
    CHECK_EQ(snr_abort_of(SNR_END_USER), SERVO_TEST_AB_OPERATOR);
    CHECK_EQ(snr_abort_of(SNR_END_STOP), SERVO_TEST_AB_STOP);
    CHECK_EQ(snr_abort_of(SNR_END_LINK), SERVO_TEST_AB_SNODE_LOST);
    CHECK_EQ(snr_abort_of(SNR_END_STREAM), SERVO_TEST_AB_SNODE_LOST);
    CHECK_EQ(snr_abort_of(SNR_END_LATE), SERVO_TEST_AB_SNODE_LATE);
    CHECK_EQ(snr_abort_of(SNR_END_LEFT), SERVO_TEST_AB_SNODE_LEFT);
    CHECK_EQ(snr_abort_of(SNR_END_TRIP), SERVO_TEST_AB_TRIPPED);
    CHECK_EQ(snr_abort_of(SNR_ENDS), SERVO_TEST_AB_NONE);
    static const servo_test_abort_t k_node[] = {
        SERVO_TEST_AB_SNODE_LOST, SERVO_TEST_AB_SNODE_LATE,
        SERVO_TEST_AB_SNODE_LEFT, SERVO_TEST_AB_SNODE_STOP,
        SERVO_TEST_AB_SNODE_STALL,
        SERVO_TEST_AB_SNODE_SESSION,
    };
    for (size_t i = 0; i < sizeof(k_node) / sizeof(k_node[0]); ++i) {
        /* An error: the run's end asks SAFE and every output off, and the
         * report says ABORTED with the reason. */
        CHECK(servo_test_abort_error(k_node[i]));
        CHECK(servo_test_abort_name(k_node[i])[0] != '\0');
    }
    CHECK_STR_EQ(servo_test_abort_name(SERVO_TEST_AB_SNODE_SESSION),
                 "Node session cut: 1000ms");
    CHECK_STR_EQ(servo_test_abort_name(SERVO_TEST_AB_SNODE_STALL),
                 "Stall stop on the servo node");
    /* The guard's errors are servo_test_abort_error()'s: every end but the
     * operator's, the panel's STOP, DONE and an ask's SAFE and OFF. */
    for (int e = SNR_END_DONE; e < SNR_END_ENGINE; ++e) {
        const bool err = e != SNR_END_DONE && e != SNR_END_USER
                         && e != SNR_END_STOP && e != SNR_END_SAFE
                         && e != SNR_END_RAIL;
        CHECK_EQ(servo_test_abort_error(snr_abort_of((snr_end_t)e)), err);
    }
    /* The engine's own error (a hard-current sample, the meter's end):
     * counted, with no abort of the guard's to name it. */
    up();
    start_s3();
    snr_stop(&run, SNR_END_ENGINE);
    CHECK_EQ(run.errors, 1u);
    CHECK_EQ(run.err_end, (uint8_t)SNR_END_ENGINE);
    CHECK(all_off_from(0));
    CHECK_EQ(snr_abort_of(SNR_END_ENGINE), SERVO_TEST_AB_NONE);
    /* The operator's and DONE through snr_stop(): no error. */
    for (int e = SNR_END_DONE; e <= SNR_END_USER; ++e) {
        up();
        start_s3();
        snr_stop(&run, (snr_end_t)e);
        CHECK(!snr_running(&run));
        CHECK_EQ(run.errors, 0u);
    }
}

int main(void)
{
    RUN(the_gap_rule_turns_at_150ms_300ms_and_10s);
    RUN(a_start_asks_the_stall_rule_for_the_port_alone);
    RUN(a_start_is_refused_out_of_range_or_without_a_stream);
    RUN(the_ports_channel_of_each_new_sense_window_is_the_meter);
    RUN(one_late_gap_rides_and_a_second_within_10s_ends_the_run);
    RUN(a_late_gap_10s_after_the_first_rides_again);
    RUN(a_300ms_gap_ends_the_run_299ms_does_not);
    RUN(the_panel_stops_a_stall_two_windows_past_the_nodes_rule);
    RUN(the_stall_rule_counts_50ms_windows_at_either_stream_rate);
    RUN(alternating_windows_at_100ms_packets_are_no_stall);
    RUN(a_packet_newer_than_the_frames_clock_is_no_silence);
    RUN(a_window_without_a_reading_starts_the_stall_row_again);
    RUN(no_stall_row_while_the_run_switches_the_bench_or_across_a_lost_window);
    RUN(the_nodes_stall_stop_ends_the_run_every_output_off);
    RUN(a_session_cut_ends_the_run_as_an_error);
    RUN(stop_link_trip_and_left_armed_each_end_the_run_all_off);
    RUN(done_ends_the_stall_rule_alone_and_user_switches_all_off);
    RUN(an_ask_ends_on_safe_an_error_or_the_rail_of_the_node);
    RUN(each_end_names_its_reason_and_the_node_reasons_are_errors);
    return test_summary("servo_node_steps");
}
