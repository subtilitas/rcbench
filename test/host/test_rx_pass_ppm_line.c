/**
 * @file
 * @brief The pass-through on the receiver line with the PPM sum signal as the
 *         bus (shared/outputs/rx_port.c on bus 7 with rx_pass.c as its
 *         listener): the pin's edges, 2 bytes each, arrive at their times
 *         through the page's hooks and are decoded and put on the bank in the
 *         main loop's order (the line's step, the pass-through's, the bank's).
 *
 * Under test: a frame of 8 channels reaches the bank through the line; the
 * panel's RX_DATA keeps the bytes while the pass-through runs; a STOP, an
 * ABORT, a CLOSE, a stop edge and a lost heartbeat at every 500us of a frame
 * leave the outputs at rest, and an edge that completes a frame while the
 * stop drains the line is not applied; a REFORMAT to another bus ends the
 * pass-through; a loss the line reports drops the frame in progress.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_pass.h"

#include "rx_port_rig.h"

static outputs_t bk;
static rx_pass_t ps;
static uint64_t t64;   /* the line's timer, us */

static struct {
    uint64_t at;
    uint8_t  b;
} pend[1024];
static unsigned n_pend, rd_pend;

#define FRAME_US 22500u
#define MARK_US 300u

static void line_fresh(void)
{
    fresh();
    t64 = 0u;
    n_pend = 0u;
    rd_pend = 0u;
    outputs_init(&bk, now_ms);
    for (unsigned k = 0u; k < 4u; ++k) {
        const out_slot_t s = { .driver = OUT_DRIVER_PWM,
                               .first_channel = (uint8_t)k, .channels = 1u,
                               .pin = (uint8_t)(2u + k), .rate_hz = 50u };

        CHECK(outputs_configure(&bk, (uint8_t)k, &s));
    }
    rx_pass_init(&ps, &bk);
    rx_port_tap(&g_p, rx_frames_tap, rx_frames_tap_lost, &ps.mem);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_PPM), 0u);
}

static bool line_run(void)
{
    return rx_port_state(&g_p) == LINK_RX_RUN;
}

static uint8_t enable(void)
{
    uint16_t w[17] = { 1u };
    const rx_pass_ctx_t c = { .armed = outputs_armed_roles(&bk) != 0u,
                              .line_run = line_run(), .bus = g_p.bus };

    for (unsigned k = 0u; k < 4u; ++k) {
        w[1u + k] = (uint16_t)(1u + k);
    }
    return rx_pass_write(&ps, (uint8_t)LINK_RP_ENABLE, 17u, w, &c, now_ms);
}

static void wire_to_ring(void)
{
    while (rd_pend < n_pend && pend[rd_pend].at <= t64) {
        ev_add((uint32_t)pend[rd_pend].at, pend[rd_pend].b, 0u);
        ++rd_pend;
    }
}

/* An edge @p delta us after the one before it, at absolute time @p at. */
static void put_edge(uint64_t at, bool level, unsigned delta)
{
    CHECK(n_pend + 2u <= sizeof(pend) / sizeof(pend[0]));
    pend[n_pend].at = at;
    pend[n_pend++].b = (uint8_t)(delta & 0xFFu);
    pend[n_pend].at = at;
    pend[n_pend++].b = (uint8_t)(((delta >> 8) & 0x7Fu) | (level ? 0x80u : 0u));
}

/* A frame of 8 slots of @p us, positive polarity, from absolute time @p at:
 * the edges of its slots and of its sync.  Returns the time of the edge that
 * starts the next frame. */
static uint64_t put_frame(uint16_t us, uint64_t at)
{
    const unsigned sync = FRAME_US - 8u * us;

    for (unsigned i = 0u; i <= 8u; ++i) {
        const unsigned w = i < 8u ? us : sync;

        put_edge(at + MARK_US, false, MARK_US);
        put_edge(at + w, true, w - MARK_US);
        at += w;
    }
    return at;
}

static void loop(bool safe, bool stop)
{
    ++now_ms;
    t64 += 1000u;
    h.now_us = (uint32_t)t64;
    wire_to_ring();
    rx_port_step(&g_p, safe, stop, now_ms);
    rx_pass_step(&ps, line_run(), now_ms);
    outputs_step(&bk, now_ms);
}

static void loops(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        loop(true, false);
    }
}

static void wire_us(unsigned us)
{
    t64 += us;
    h.now_us = (uint32_t)t64;
    wire_to_ring();
}

/* 6 frames of @p us on the wire from 1000us on, run until LIVE.  Returns the
 * time of the first edge of the frame after them. */
static uint64_t live(uint16_t us)
{
    uint64_t at;

    line_fresh();
    at = t64 + 1000u;
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    outputs_arm_roles(&bk, 0u, now_ms);
    CHECK_EQ(enable(), 0u);
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    for (unsigned i = 0u; i < 6u; ++i) {
        at = put_frame(us, at);
    }
    loops(6u * FRAME_US / 1000u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    return at;
}

TEST_CASE(a_frame_of_8_channels_reaches_the_bank_through_the_line_in_the_pass_that_takes_its_edge)
{
    uint64_t at;

    at = live(1500u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    CHECK_EQ(reg(LINK_RC_BUS), (uint16_t)RXU_BUS_PPM);
    /* A frame of 1900us is complete at the first edge of the one after it,
     * MARK_US after its start: no pass before it has the value. */
    at = put_frame(1900u, at);
    at = put_frame(1900u, at);
    const uint64_t apply_at = at - FRAME_US + MARK_US;

    while (t64 + 1000u < apply_at) {
        loop(true, false);
        CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    }
    loop(true, false);
    CHECK(t64 >= apply_at);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1900u);
    CHECK_EQ(outputs_pulse_us(&bk, 3u), 1900u);
}

TEST_CASE(the_panels_bytes_stay_readable_while_the_pass_through_runs)
{
    uint16_t regs[LINK_RD_COUNT];

    (void)live(1500u);
    /* 6 frames of 9 slots with 2 edges each, 2 bytes an edge. */
    CHECK(reg(LINK_RC_BYTES_LO) >= 6u * 9u * 4u - 4u);
    CHECK((reg(LINK_RC_BYTES_LO) & 1u) == 0u);
    CHECK(reg(LINK_RC_BLOCKS) > 0u);
    CHECK(data(regs) != 0u);
    CHECK_EQ(reg(LINK_RC_PARITY), 0u);
    CHECK_EQ(reg(LINK_RC_FRAMING), 0u);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 0u);
}

typedef enum { BY_STOP, BY_ABORT, BY_CLOSE, BY_EDGE, BY_BEAT } how_t;

/* Two frames of 1800us follow the live ones; the first edge of the first
 * completes the last live frame (1300us on) and the first edge of the second
 * completes the first (23800us on, between the passes at 23000us and
 * 24000us).  The line is ended by @p how @p cut_us after the live ones, 2000us
 * or more.  Returns the frames the pass-through counted from 2000us on. */
static unsigned stop_at(unsigned cut_us, how_t how)
{
    uint64_t at = live(1500u);

    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    at = put_frame(1800u, at);
    at = put_frame(1800u, at);
    (void)at;
    loops(2u);
    const unsigned before = ps.frames;
    uint32_t t = 2000u;


    while (t + 1000u <= cut_us) {
        loop(true, false);
        t += 1000u;
    }
    wire_us(cut_us - t);
    switch (how) {
    case BY_STOP:
        CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
        break;
    case BY_ABORT:
        CHECK_EQ(cmd(LINK_RX_OP_ABORT, 0u, 0u), 0u);
        break;
    case BY_CLOSE:
        CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
        break;
    case BY_EDGE:
        rx_port_step(&g_p, true, true, now_ms);
        break;
    case BY_BEAT:
        rx_port_step(&g_p, false, false, now_ms);
        break;
    }
    rx_pass_step(&ps, line_run(), now_ms);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_OFF);
    CHECK_EQ(ps.enabled ? 1u : 0u, 0u);
    CHECK_EQ(bk.fed, 0u);
    CHECK_EQ(bk.muted, 0u);
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK_EQ(outputs_command(&bk, (uint8_t)k), OUT_SPAN / 2u);
    }
    /* Whatever else arrives, with the bank armed, does not move them. */
    loops(8u);
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK_EQ(outputs_pulse_us(&bk, (uint8_t)k), 1500u);
    }
    CHECK(ps.frames >= before);
    return ps.frames - before;
}

TEST_CASE(a_stop_at_every_500us_of_the_frames_leaves_every_output_at_rest)
{
    unsigned applied = 0u;

    for (unsigned cut = 2000u; cut <= 25000u; cut += 500u) {
        const unsigned counted = stop_at(cut, BY_STOP);

        CHECK(counted <= 1u);
        applied += counted;
        /* The pass at 23000us has not seen the edge at 23800us; the one at
         * 24000us has. */
        CHECK_EQ(counted, cut >= 24000u ? 1u : 0u);
    }
    CHECK_EQ(applied, 3u);
}

TEST_CASE(a_frame_whose_completing_edge_arrives_in_the_stops_drain_is_not_applied)
{
    /* The edge reaches the ring at 23800us, after the pass at 23000us and
     * before the stop at 23900us: the drain takes it, the decoder does not. */
    CHECK_EQ(stop_at(23900u, BY_STOP), 0u);
    CHECK_EQ(stop_at(23900u, BY_ABORT), 0u);
    /* The same frame taken by the pass at 24000us is applied, and then the
     * stop puts the output at rest. */
    CHECK_EQ(stop_at(24000u, BY_STOP), 1u);
}

TEST_CASE(abort_close_a_stop_edge_and_a_lost_heartbeat_do_the_same)
{
    static const how_t k_how[] = { BY_ABORT, BY_CLOSE, BY_EDGE, BY_BEAT };

    for (unsigned i = 0u; i < sizeof(k_how) / sizeof(k_how[0]); ++i) {
        for (unsigned cut = 2000u; cut <= 24500u; cut += 3500u) {
            CHECK(stop_at(cut, k_how[i]) <= 1u);
        }
    }
}

TEST_CASE(a_reformat_to_another_bus_ends_the_pass_through_with_the_bus_flag)
{
    uint16_t f[4];

    (void)live(1500u);
    CHECK(ps.enabled);
    f[0] = (uint16_t)LINK_RX_OP_REFORMAT;
    f[1] = (uint16_t)(seq + 1u);
    f[2] = 0u;
    f[3] = (uint16_t)RXU_BUS_SBUS;
    /* iomcu_rx.c routes every write of RX_CTL through this call. */
    CHECK_EQ(rx_pass_rx_ctl_write(&ps, &g_p, 0u, 4u, f, now_ms), 0u);
    seq = f[1];
    CHECK(!ps.enabled);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_OFF);
    CHECK((ps.flags & LINK_RP_F_BUS) != 0u);
    CHECK_EQ(bk.fed, 0u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    CHECK_EQ(g_p.bus, (uint8_t)RXU_BUS_SBUS);
}

TEST_CASE(a_loss_the_line_reports_drops_the_frame_in_progress_and_counts_it)
{
    uint64_t at;

    at = live(1500u);
    const unsigned bad_before = ps.bad;

    at = put_frame(1900u, at);
    (void)put_frame(1900u, at);
    loops(10u);
    h.lost_next = true;                 /* the next pull reports a loss */
    loops(2u);
    CHECK(ps.bad > bad_before);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_HOLD);
    /* What was cut is not applied. */
    loops(60u);
    CHECK(outputs_command(&bk, 0u) != rx_pass_command(1900u, false));
}

int main(void)
{
    RUN(a_frame_of_8_channels_reaches_the_bank_through_the_line_in_the_pass_that_takes_its_edge);
    RUN(the_panels_bytes_stay_readable_while_the_pass_through_runs);
    RUN(a_stop_at_every_500us_of_the_frames_leaves_every_output_at_rest);
    RUN(a_frame_whose_completing_edge_arrives_in_the_stops_drain_is_not_applied);
    RUN(abort_close_a_stop_edge_and_a_lost_heartbeat_do_the_same);
    RUN(a_reformat_to_another_bus_ends_the_pass_through_with_the_bus_flag);
    RUN(a_loss_the_line_reports_drops_the_frame_in_progress_and_counts_it);
    return test_summary("rx_pass_ppm_line");
}
