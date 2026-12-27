/**
 * @file
 * @brief The pass-through on the receiver line (shared/outputs/rx_port.c with
 *         rx_pass.c as its listener): real S.BUS and SUMD frames arriving byte
 *         by byte at their character times through the page's hooks, decoded
 *         and put on the bank in the main loop's order (the line's step, the
 *         pass-through's, the bank's).
 *
 * Under test: the pulse follows a frame in the pass that takes its last byte
 * and not before; the panel's RX_DATA keeps its bytes while the pass-through
 * runs; STOP at every 100us of a frame, ABORT, CLOSE, a stop edge, a lost
 * heartbeat or link silence clear ENABLE and put every mapped output at rest
 * at once, and a frame that completes while a stop drains the line is not
 * applied; the line coming back switches nothing on; a stamp that wraps the
 * 32-bit timer inside a frame; a ring lap holds the value.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_pass.h"
#include "sbus.h"
#include "sumd.h"

#include "rx_port_rig.h"

static outputs_t bk;
static rx_pass_t ps;
/* The line's timer without its wrap, us. */
static uint64_t t64;

/* Bytes still on the wire: absolute us, so the 32-bit stamp wraps by cast. */
static struct {
    uint64_t at;
    uint8_t  b;
} pend[512];
static unsigned n_pend, rd_pend;

static void line_fresh(unsigned bus)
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
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, bus), 0u);
}

static bool line_run(void)
{
    return rx_port_state(&g_p) == LINK_RX_RUN;
}

static uint8_t enable(uint16_t map0)
{
    uint16_t w[17] = { 1u };
    const rx_pass_ctx_t c = { .armed = outputs_armed_roles(&bk) != 0u,
                              .line_run = line_run(), .bus = g_p.bus };

    for (unsigned k = 0u; k < 4u; ++k) {
        w[1u + k] = (uint16_t)(map0 + k);
    }
    return rx_pass_write(&ps, (uint8_t)LINK_RP_ENABLE, 17u, w, &c, now_ms);
}

/* The wire's bytes up to the line's timer reach the ring. */
static void wire_to_ring(void)
{
    while (rd_pend < n_pend && pend[rd_pend].at <= t64) {
        ev_add((uint32_t)pend[rd_pend].at, pend[rd_pend].b, 0u);
        ++rd_pend;
    }
}

/* A frame's bytes @p char_us apart from @p at. */
static void put(const uint8_t *b, size_t n, uint64_t at, unsigned char_us)
{
    for (size_t i = 0u; i < n; ++i) {
        CHECK(n_pend < sizeof(pend) / sizeof(pend[0]));
        pend[n_pend].at = at + (uint64_t)i * char_us;
        pend[n_pend].b = b[i];
        ++n_pend;
    }
}

/* One pass of the main loop, 1ms on: the line's step, the pass-through's,
 * the bank's. */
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

/* Time passes on the wire without a pass: the ring takes the bytes. */
static void wire_us(unsigned us)
{
    t64 += us;
    h.now_us = (uint32_t)t64;
    wire_to_ring();
}

static size_t sbus_frame_bytes(uint16_t us, uint8_t *out)
{
    sbus_frame_t f;

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = sbus_from_us(SBUS_SCALE_FUTABA, us);
    }
    CHECK(sbus_encode(&f, out));
    return SBUS_FRAME_BYTES;
}

static size_t sumd_frame_bytes(uint16_t us, uint8_t *out)
{
    sumd_frame_t f;

    memset(&f, 0, sizeof(f));
    f.n = 8u;
    for (unsigned i = 0u; i < 8u; ++i) {
        f.value[i] = sumd_from_us(us);
    }
    return sumd_encode(&f, out, SUMD_FRAME_MAX);
}

static size_t frame_bytes(unsigned bus, uint16_t us, uint8_t *out)
{
    return bus == (unsigned)RXU_BUS_SBUS ? sbus_frame_bytes(us, out)
                                         : sumd_frame_bytes(us, out);
}

/* The bus's frame period and character time. */
static unsigned period_us(unsigned bus)
{
    return bus == (unsigned)RXU_BUS_SBUS ? 7000u : 10000u;
}

static unsigned char_us(unsigned bus)
{
    return bus == (unsigned)RXU_BUS_SBUS ? 120u : 87u;
}

/* Three frames of @p us from the current time on, enable first: LIVE. */
static void live(unsigned bus, uint16_t us)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    uint64_t at;

    line_fresh(bus);
    at = t64 + 1000u;
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    outputs_arm_roles(&bk, 0u, now_ms);
    CHECK_EQ(enable(1u), 0u);
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    for (unsigned i = 0u; i < 3u; ++i) {
        const size_t n = frame_bytes(bus, us, b);

        put(b, n, at, char_us(bus));
        at += period_us(bus);
    }
    loops(3u * period_us(bus) / 1000u + 2u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
}

/* ------------------------------------------------------------------ cases */

TEST_CASE(the_pulse_follows_a_frame_in_the_pass_that_takes_its_last_byte)
{
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };
    uint64_t at;

    live(RXU_BUS_SBUS, 1500u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    /* The frame starts 400us into a pass and its last byte lands 3000us
     * later: 24 characters of 120us after the first. */
    at = t64 + 400u;
    put(b, sbus_frame_bytes(1900u, b), at, 120u);
    const uint64_t last = at + 24u * 120u;

    while (t64 + 1000u < last) {
        loop(true, false);
        CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    }
    loop(true, false);
    /* The pass that ends at or after the last byte has it. */
    CHECK(t64 >= last);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1900u);
    CHECK_EQ(outputs_pulse_us(&bk, 3u), 1900u);
}

TEST_CASE(the_panels_bytes_stay_readable_while_the_pass_through_runs)
{
    uint16_t regs[LINK_RD_COUNT];

    live(RXU_BUS_SBUS, 1500u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 75u);
    CHECK(reg(LINK_RC_BLOCKS) > 0u);
    CHECK(data(regs) != 0u);
    CHECK_EQ(reg(LINK_RC_PARITY), 0u);
    CHECK_EQ(reg(LINK_RC_DROPPED), 0u);
}

TEST_CASE(sumd_frames_reach_the_pulse_too)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    uint64_t at;

    live(RXU_BUS_SUMD, 1200u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1200u);
    at = t64 + 300u;
    put(b, sumd_frame_bytes(1750u, b), at, 87u);
    loops(5u);
    CHECK_EQ(outputs_pulse_us(&bk, 2u), 1750u);
    CHECK_EQ(reg(LINK_RC_BUS), (uint16_t)RXU_BUS_SUMD);
}

/* A frame of 1800us is on the wire from @p start_us after the pass; the line
 * is stopped by @p how after @p cut_us.  Returns the frames the pass-through
 * counted. */
typedef enum { BY_STOP, BY_ABORT, BY_CLOSE, BY_EDGE, BY_BEAT } how_t;

static unsigned stop_at(unsigned bus, unsigned cut_us, how_t how)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    const size_t n = frame_bytes(bus, 1800u, b);

    live(bus, 1500u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    const unsigned before = ps.frames;
    const uint64_t first = t64 + 600u;

    put(b, n, first, char_us(bus));
    /* Passes while the cut is further than 1ms away; then the wire alone. */
    uint32_t t = 0u;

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
    /* What iomcu_rx.c does after a write, and the next pass does anyway. */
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

TEST_CASE(a_stop_at_every_100us_of_an_sbus_frame_leaves_every_output_at_rest)
{
    unsigned applied_before_the_stop = 0u;
    unsigned whole_in_the_ring = 0u;

    /* The frame's first byte reaches the ring 600us after a pass and its last
     * 2880us later, at 3480us.  The passes before a cut are 1000us apart. */
    for (unsigned cut = 0u; cut <= 4000u; cut += 100u) {
        const unsigned counted = stop_at(RXU_BUS_SBUS, cut, BY_STOP);

        CHECK(counted <= 1u);
        applied_before_the_stop += counted;
        /* From 3500us the whole frame is in the ring and no pass has taken
         * it; the stop's drain does, and the decoder does not see it. */
        whole_in_the_ring += (cut >= 3500u && cut < 4000u) ? 1u : 0u;
        CHECK_EQ(counted, cut >= 4000u ? 1u : 0u);
    }
    CHECK_EQ(applied_before_the_stop, 1u);
    CHECK_EQ(whole_in_the_ring, 5u);
}

TEST_CASE(a_frame_that_completes_in_the_stops_drain_is_not_applied)
{
    /* The last byte reaches the ring after the last pass and before the
     * stop: the drain takes it, the decoder does not. */
    CHECK_EQ(stop_at(RXU_BUS_SBUS, 3000u, BY_STOP), 0u);
    CHECK_EQ(stop_at(RXU_BUS_SBUS, 3000u, BY_ABORT), 0u);
    CHECK_EQ(stop_at(RXU_BUS_SUMD, 2500u, BY_STOP), 0u);
    /* The same frame taken by a pass before the stop is applied and then
     * the stop puts the output at rest. */
    CHECK_EQ(stop_at(RXU_BUS_SBUS, 4000u, BY_STOP), 1u);
}

TEST_CASE(a_stop_at_every_100us_of_a_sumd_frame_leaves_every_output_at_rest)
{
    for (unsigned cut = 0u; cut <= 3400u; cut += 100u) {
        CHECK(stop_at(RXU_BUS_SUMD, cut, BY_STOP) <= 1u);
    }
}

TEST_CASE(abort_close_a_stop_edge_and_a_lost_heartbeat_do_the_same)
{
    static const how_t k_how[] = { BY_ABORT, BY_CLOSE, BY_EDGE, BY_BEAT };

    for (unsigned i = 0u; i < sizeof(k_how) / sizeof(k_how[0]); ++i) {
        for (unsigned cut = 0u; cut <= 3000u; cut += 500u) {
            CHECK(stop_at(RXU_BUS_SBUS, cut, k_how[i]) <= 1u);
        }
    }
}

TEST_CASE(a_page_that_is_stopped_is_not_started_again_by_the_line_coming_back)
{
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    live(RXU_BUS_SBUS, 1500u);
    loop(false, false);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_OFF);
    CHECK_EQ(reg(LINK_RC_STATE), (uint16_t)LINK_RX_STOPPED);
    /* The heartbeat is back and frames keep coming on a parked line. */
    for (unsigned i = 0u; i < 6u; ++i) {
        put(b, sbus_frame_bytes(1900u, b), t64 + 500u, 120u);
        loops(8u);
    }
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_OFF);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    CHECK_EQ(outputs_command(&bk, 0u), OUT_SPAN / 2u);
    /* ENABLE 1 is refused until the line is open again. */
    outputs_arm_roles(&bk, 0u, now_ms);
    CHECK_EQ(enable(1u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(enable(1u), 0u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_WAIT);
}

TEST_CASE(a_disarm_alone_keeps_the_pass_through_and_its_state)
{
    live(RXU_BUS_SBUS, 1700u);
    outputs_arm_roles(&bk, 0u, now_ms);
    loops(3u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    CHECK(!outputs_slot_driving(&bk, 0u));
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    loop(true, false);
    CHECK_EQ(outputs_pulse_us(&bk, 1u), 1700u);
}

/* An RX_CTL command through the pass-through's hook, as the IOmcu takes it. */
static uint8_t ctl(link_rx_op_t op, unsigned port, unsigned bus, bool again)
{
    const uint16_t f[4] = { (uint16_t)op,
                            (uint16_t)(again ? seq : seq + 1u),
                            (uint16_t)port, (uint16_t)bus };
    const uint8_t nack = rx_pass_rx_ctl_write(&ps, &g_p, 0u, 4u, f, now_ms);

    if (nack == 0u && !again) {
        seq = (uint16_t)(seq + 1u);
    }
    return nack;
}

/* A line that changes its source ends the pass-through; a refused operation,
 * a frame sent again and an operation that is no change do not. */
TEST_CASE(only_an_operation_that_changed_the_line_clears_enable)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    uint64_t at;

    live(RXU_BUS_SBUS, 1500u);
    CHECK(ps.enabled);
    /* A REFORMAT the page refuses (a bus past the table, another port): the
     * page ACKs it with its reason, and nothing changed. */
    CHECK_EQ(ctl(LINK_RX_OP_REFORMAT, 0u, 200u, false), 0u);
    CHECK(refusal() != LINK_RX_REF_NONE);
    CHECK(ps.enabled);
    CHECK_EQ(ctl(LINK_RX_OP_REFORMAT, 2u, RXU_BUS_SUMD, false), 0u);
    CHECK(ps.enabled);
    /* An ABORT is no change of source: the pass's step ends it, with CUT. */
    CHECK_EQ(ctl(LINK_RX_OP_ABORT, 0u, 0u, false), 0u);
    CHECK(ps.enabled);
    loops(2u);
    CHECK(!ps.enabled);
    CHECK_EQ(ps.flags & LINK_RP_F_BUS, 0u);
    /* A fresh run: an accepted REFORMAT clears ENABLE and sets the flag. */
    live(RXU_BUS_SBUS, 1500u);
    CHECK(ps.enabled);
    CHECK_EQ(ctl(LINK_RX_OP_REFORMAT, 0u, RXU_BUS_SUMD, false), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK(!ps.enabled);
    CHECK((ps.flags & LINK_RP_F_BUS) != 0u);
    CHECK_EQ(outputs_actual(&bk, 0u), OUT_SPAN / 2u);
    /* ON again takes the SUMD decoder. */
    at = t64 + 1000u;
    outputs_arm_roles(&bk, 0u, now_ms);
    CHECK_EQ(enable(1u), 0u);
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    for (unsigned i = 0u; i < 3u; ++i) {
        const size_t n = frame_bytes(RXU_BUS_SUMD, 1650u, b);

        put(b, n, at, char_us(RXU_BUS_SUMD));
        at += period_us(RXU_BUS_SUMD);
    }
    loops(3u * period_us(RXU_BUS_SUMD) / 1000u + 2u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    /* The same frame sent again changes nothing; CLOSE ends it too. */
    CHECK_EQ(ctl(LINK_RX_OP_REFORMAT, 0u, RXU_BUS_SUMD, true), 0u);
    CHECK(ps.enabled);
    CHECK_EQ(ctl(LINK_RX_OP_CLOSE, 0u, 0u, false), 0u);
    CHECK(!ps.enabled);
    CHECK((ps.flags & LINK_RP_F_BUS) != 0u);
}

TEST_CASE(a_stamp_that_wraps_the_32_bit_timer_inside_a_frame_decodes)
{
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    line_fresh(RXU_BUS_SBUS);
    t64 = 0xFFFFF000u;
    h.now_us = (uint32_t)t64;
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    outputs_arm_roles(&bk, 0u, now_ms);
    CHECK_EQ(enable(1u), 0u);
    outputs_arm_roles(&bk, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms);
    /* 3 frames 7ms apart, the first byte 1.2ms before the wrap: the third
     * frame lies wholly after it. */
    for (unsigned i = 0u; i < 4u; ++i) {
        put(b, sbus_frame_bytes((uint16_t)(1300u + 100u * i), b),
            t64 + 1000u + 7000u * i, 120u);
    }
    loops(32u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    CHECK_EQ(ps.frames, 4u);
    CHECK_EQ(ps.bad, 0u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1600u);
}

TEST_CASE(a_ring_lap_holds_the_value_and_a_good_frame_ends_it)
{
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    live(RXU_BUS_SBUS, 1500u);
    h.lost_next = true;
    loop(true, false);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_HOLD);
    CHECK_EQ(reg(LINK_RC_LOST), 1u);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1500u);
    put(b, sbus_frame_bytes(1600u, b), t64 + 1000u, 120u);
    loops(6u);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_LIVE);
    CHECK_EQ(outputs_pulse_us(&bk, 0u), 1600u);
}

TEST_CASE(a_pass_through_that_is_off_decodes_nothing_and_a_stop_changes_nothing)
{
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    line_fresh(RXU_BUS_SBUS);
    for (unsigned i = 0u; i < 5u; ++i) {
        put(b, sbus_frame_bytes(1900u, b), t64 + 500u, 120u);
        loops(8u);
    }
    CHECK_EQ(ps.frames, 0u);
    CHECK_EQ(ps.bad, 0u);
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    rx_pass_step(&ps, line_run(), now_ms);
    CHECK_EQ(reg(LINK_RC_STATE), (uint16_t)LINK_RX_STOPPED);
    CHECK_EQ(rx_pass_state(&ps), LINK_RXP_OFF);
    CHECK_EQ(ps.flags, 0u);
}

int main(void)
{
    RUN(the_pulse_follows_a_frame_in_the_pass_that_takes_its_last_byte);
    RUN(the_panels_bytes_stay_readable_while_the_pass_through_runs);
    RUN(sumd_frames_reach_the_pulse_too);
    RUN(a_stop_at_every_100us_of_an_sbus_frame_leaves_every_output_at_rest);
    RUN(a_frame_that_completes_in_the_stops_drain_is_not_applied);
    RUN(a_stop_at_every_100us_of_a_sumd_frame_leaves_every_output_at_rest);
    RUN(abort_close_a_stop_edge_and_a_lost_heartbeat_do_the_same);
    RUN(a_page_that_is_stopped_is_not_started_again_by_the_line_coming_back);
    RUN(a_disarm_alone_keeps_the_pass_through_and_its_state);
    RUN(only_an_operation_that_changed_the_line_clears_enable);
    RUN(a_stamp_that_wraps_the_32_bit_timer_inside_a_frame_decodes);
    RUN(a_ring_lap_holds_the_value_and_a_good_frame_ends_it);
    RUN(a_pass_through_that_is_off_decodes_nothing_and_a_stop_changes_nothing);
    return test_summary("rx_pass_line");
}
