/**
 * @file
 * @brief The rates the receiver line carries whole: frames of S.BUS, SUMD and
 *         PPM at their shortest periods go through the page's blocks
 *         (rx_port.c, rxu_block.c) and the panel's drain (rx_link.c) for 10s of
 *         the rig's clock, with the panel's pass at 18ms and 25ms, and every
 *         frame sent comes out of the decoder with no record dropped.
 *
 * Then the drain itself: one service call takes every waiting block up to
 * RX_LINK_DRAIN_MAX, and a stop that comes in during the drain ends it after
 * the block in hand.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "ppmin.h"
#include "sbus.h"
#include "sumd.h"

/** @brief The rig's clock each case runs the stream for, us. */
#define RUN_US 10000000u

/** @brief The streams of the cases. */
typedef enum {
    K_SBUS,     /**< 25 bytes, 120us a character */
    K_SUMD16,   /**< 16 channels, 37 bytes */
    K_PPM16,    /**< 16 channels of 900us and a sync slot, 34 edges */
} kind_t;

/* Room for one more frame in the rig's event list: the events already
 * pulled are moved out of the way. */
static void make_room(unsigned need)
{
    const unsigned cap = (unsigned)(sizeof(h.ev) / sizeof(h.ev[0]));

    if (h.n_ev + need <= cap) {
        return;
    }
    memmove(h.ev, &h.ev[h.rd], (size_t)(h.n_ev - h.rd) * sizeof(h.ev[0]));
    h.n_ev -= h.rd;
    h.rd = 0u;
    CHECK(h.n_ev + need <= cap);
}

/* @p n bytes from @p at_us, @p char_us apart. */
static void put_bytes(uint32_t at_us, const uint8_t *b, size_t n,
                      uint32_t char_us)
{
    make_room((unsigned)n);
    for (size_t i = 0; i < n; ++i) {
        rxu_ev_t *e = &h.ev[h.n_ev++];

        e->stamp_us = at_us + (uint32_t)i * char_us;
        e->byte = b[i];
        e->flags = 0u;
    }
}

/* An edge of the PPM line: the interval low byte first, the level in bit 7
 * of the second byte. */
static void put_edge(uint32_t stamp, unsigned delta, bool level)
{
    const uint8_t two[2] = {
        (uint8_t)(delta & 0xFFu),
        (uint8_t)(((delta >> 8) & 0x7Fu) | (level ? RXU_EDGE_LEVEL_BIT : 0u)),
    };

    make_room(2u);
    for (unsigned i = 0u; i < 2u; ++i) {
        rxu_ev_t *e = &h.ev[h.n_ev++];

        e->stamp_us = stamp;
        e->byte = two[i];
        e->flags = 0u;
    }
}

/* One frame of @p k from @p at_us, @p period_us long for PPM. */
static void put_frame(kind_t k, uint32_t at_us, uint32_t period_us)
{
    if (k == K_SBUS) {
        sbus_frame_t f;
        uint8_t raw[SBUS_FRAME_BYTES];

        memset(&f, 0, sizeof(f));
        for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
            f.channel[i] = sbus_from_us(SBUS_SCALE_FUTABA, 1500u);
        }
        CHECK(sbus_encode(&f, raw));
        put_bytes(at_us, raw, sizeof(raw), rxbus_char_us(RXBUS_SBUS));
    } else if (k == K_SUMD16) {
        sumd_frame_t f;
        uint8_t w[SUMD_FRAME_MAX];
        size_t len;

        memset(&f, 0, sizeof(f));
        f.n = 16u;
        for (unsigned i = 0; i < 16u; ++i) {
            f.value[i] = sumd_from_us(1500u);
        }
        len = sumd_encode(&f, w, sizeof(w));
        CHECK_EQ(len, 37u);
        put_bytes(at_us, w, len, rxbus_char_us(RXBUS_SUMD));
    } else {
        /* 16 slots of 900us and the sync slot: the frame is period_us. */
        uint32_t t = at_us;

        for (unsigned i = 0u; i <= 16u; ++i) {
            const unsigned slot = i < 16u ? 900u : period_us - 16u * 900u;

            put_edge(t + 300u, 300u, false);
            put_edge(t + slot, slot - 300u, true);
            t += slot;
        }
    }
}

/* The rig on the bus of @p k, the line open on port 0. */
static void rate_fresh(kind_t k)
{
    rig_fresh(k == K_SUMD16 ? RXBUS_SUMD : RXBUS_SBUS);
    if (k == K_PPM16) {
        g_bus = rxbus_set_get(&g_set, RXBUS_PPM);
        rx_link_init(&g_l, g_bus);
        rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    }
    open_line(0u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

/* Frames of @p k every @p period_us for RUN_US, the panel's pass every
 * @p panel_ms: nothing is dropped and every frame sent is decoded. */
static void stream(kind_t k, uint32_t period_us, unsigned panel_ms)
{
    rx_link_feed_t f;
    uint32_t next;
    uint32_t end;
    uint32_t gen0;
    unsigned sent = 0u;
    unsigned expect;

    rate_fresh(k);
    g_panel_ms = panel_ms;
    gen0 = feed().gen;
    next = h.now_us + 2000u;
    if (k == K_PPM16) {
        put_edge(next, 32767u, true);  /* the first rise: no edge before it */
    }
    end = h.now_us + RUN_US;
    while (h.now_us < end) {
        if ((int32_t)(next - (h.now_us + 1000u)) <= 0) {
            put_frame(k, next, period_us);
            next += period_us;
            ++sent;
        }
        ms(1u);
    }
    if (k == K_PPM16) {
        /* A PPM frame is shown at the edge after the rise that ends its sync
         * slot: the next frame's first mark. */
        put_edge(next + 300u, 300u, false);
    }
    ms(200u);
    f = feed();
    CHECK_EQ(g_p.blocks.dropped, 0u);
    CHECK_EQ(f.dropped, 0u);
    CHECK_EQ(f.lost, 0u);
    CHECK_EQ(f.bursts_cut, 0u);
    CHECK_EQ(f.stats.cut, 0u);
    /* PPM shows a frame once its lock holds: the first PPMIN_LOCK_FIRST
     * frames are the lock's.  The UART buses show every frame. */
    expect = k == K_PPM16 ? sent - PPMIN_LOCK_FIRST : sent;
    CHECK_EQ(f.gen - gen0, expect);
    CHECK(sent >= RUN_US / period_us - 1u);
}

TEST_CASE(sbus_at_7ms_is_carried_whole_with_the_panel_pass_at_18ms)
{
    stream(K_SBUS, 7000u, 18u);
}

TEST_CASE(sbus_at_7ms_is_carried_whole_with_the_panel_pass_at_25ms)
{
    stream(K_SBUS, 7000u, 25u);
}

TEST_CASE(sbus_at_8ms_is_carried_whole_with_the_panel_pass_at_18ms)
{
    stream(K_SBUS, 8000u, 18u);
}

TEST_CASE(sbus_at_8ms_is_carried_whole_with_the_panel_pass_at_25ms)
{
    stream(K_SBUS, 8000u, 25u);
}

TEST_CASE(sbus_at_10ms_is_carried_whole_with_the_panel_pass_at_18ms)
{
    stream(K_SBUS, 10000u, 18u);
}

TEST_CASE(sbus_at_10ms_is_carried_whole_with_the_panel_pass_at_25ms)
{
    stream(K_SBUS, 10000u, 25u);
}

TEST_CASE(sumd_16ch_at_10ms_is_carried_whole_with_the_panel_pass_at_18ms)
{
    stream(K_SUMD16, 10000u, 18u);
}

TEST_CASE(sumd_16ch_at_10ms_is_carried_whole_with_the_panel_pass_at_25ms)
{
    stream(K_SUMD16, 10000u, 25u);
}

TEST_CASE(ppm_16ch_at_18ms_is_carried_whole_with_the_panel_pass_at_18ms)
{
    stream(K_PPM16, 18000u, 18u);
}

TEST_CASE(ppm_16ch_at_18ms_is_carried_whole_with_the_panel_pass_at_25ms)
{
    stream(K_PPM16, 18000u, 25u);
}

/* Blocks waiting on the page, the panel's service not run: @p n S.BUS frames
 * 6ms apart.  The first is sealed alone into the empty queue; the rest
 * share blocks two by two, each pair sealed when the next frame does not
 * fit, and the last pair stays open. */
static unsigned queue_blocks(unsigned n)
{
    const uint32_t at = h.now_us + 1000u;

    for (unsigned i = 0u; i < n; ++i) {
        put_frame(K_SBUS, at + i * 6000u, 0u);
    }
    for (unsigned i = 0u; i < n * 6u + 10u; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, true, false, now_ms);
    }
    return g_p.blocks.count;
}

TEST_CASE(one_service_call_takes_every_waiting_block_up_to_the_cap)
{
    uint32_t acked;
    unsigned n;

    rate_fresh(K_SBUS);
    /* 11 frames: 1 block alone, 4 of two, and the open block of two that
     * stays open while the 5 wait. */
    CHECK_EQ(queue_blocks(11u), 5u);
    CHECK_EQ(g_p.blocks.cur_used, RXU_BLOCK_BYTES);
    acked = g_p.blocks.acked;
    g_data = 0u;
    now_ms += RX_LINK_POLL_MS;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    /* RX_LINK_DRAIN_MAX reads, each with its acknowledgement. */
    CHECK_EQ(g_p.blocks.acked - acked, RX_LINK_DRAIN_MAX);
    CHECK_EQ(g_data, 2u * RX_LINK_DRAIN_MAX);
    CHECK(n >= g_data && n <= RX_LINK_PASS_MAX);
    /* The next poll takes the other two and reads the empty queue once. */
    g_data = 0u;
    now_ms += RX_LINK_POLL_MS;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(g_p.blocks.acked - acked, 6u);
    CHECK_EQ(g_data, 2u * 2u + 1u);
    CHECK(n >= g_data);
    CHECK_EQ(g_p.blocks.count, 0u);
    CHECK_EQ(feed().gen, 11u);
    /* A service call before the poll is due reads nothing. */
    g_data = 0u;
    (void)rx_link_service(&g_l, now_ms + RX_LINK_POLL_MS - 1u, xchg, NULL);
    CHECK_EQ(g_data, 0u);
}

TEST_CASE(the_drain_ends_at_an_unanswered_acknowledgement)
{
    uint32_t acked;

    rate_fresh(K_SBUS);
    CHECK_EQ(queue_blocks(11u), 5u);
    acked = g_p.blocks.acked;
    g_no_ack = 1;
    g_data = 0u;
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(g_data, 2u);
    CHECK_EQ(g_p.blocks.acked, acked);
    /* The next poll sends it again with the same block and goes on. */
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(g_p.blocks.acked - acked, 1u);
    CHECK_EQ(g_p.blocks.stale_acks, 0u);
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(g_p.blocks.count, 0u);
    CHECK_EQ(feed().gen, 11u);
}

/* The halt hook of the stop case: a stop applied once @p g_halt_after
 * exchanges of the drain were made, as control_pump() applies one inside the drain. */
static unsigned g_halt_after;
static unsigned g_halt_asks;

static bool halt_hook(void *ctx)
{
    (void)ctx;
    ++g_halt_asks;
    return g_data >= g_halt_after;
}

TEST_CASE(a_stop_during_a_drain_ends_it_after_the_block_in_hand)
{
    uint32_t acked;

    rate_fresh(K_SBUS);
    CHECK_EQ(queue_blocks(11u), 5u);
    rx_link_set_halt(&g_l, halt_hook, NULL);
    /* The stop comes in during the first block's read. */
    g_halt_after = 1u;
    g_halt_asks = 0u;
    acked = g_p.blocks.acked;
    g_data = 0u;
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    /* The block in hand is read and acknowledged; no other read follows. */
    CHECK_EQ(g_data, 2u);
    CHECK_EQ(g_p.blocks.acked - acked, 1u);
    CHECK_EQ(g_halt_asks, 1u);
    /* The panel's stop goes to the page as STOP at the next call, ahead of
     * any read of RX_DATA: the page stops, and no block is read. */
    rx_link_stop(&g_l);
    g_halt_after = 1000u;
    acked = g_p.blocks.acked;
    g_data = 0u;
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(g_data, 0u);
    CHECK_EQ(g_p.blocks.acked, acked);
    /* Without the hook the drain goes on to its cap. */
    rx_link_set_halt(&g_l, NULL, NULL);
    rx_link_set_halt(NULL, halt_hook, NULL);
    CHECK(g_l.halt == NULL);
}

TEST_CASE(a_hook_that_reports_no_stop_leaves_the_drain_at_its_cap)
{
    uint32_t acked;

    rate_fresh(K_SBUS);
    CHECK_EQ(queue_blocks(11u), 5u);
    rx_link_set_halt(&g_l, halt_hook, NULL);
    g_halt_after = 1000u;                /* no stop comes in */
    g_halt_asks = 0u;
    acked = g_p.blocks.acked;
    g_data = 0u;
    now_ms += RX_LINK_POLL_MS;
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(g_p.blocks.acked - acked, RX_LINK_DRAIN_MAX);
    CHECK_EQ(g_data, 2u * RX_LINK_DRAIN_MAX);
    /* Asked before each block but the first. */
    CHECK_EQ(g_halt_asks, RX_LINK_DRAIN_MAX - 1u);
}

int main(void)
{
    RUN(sbus_at_7ms_is_carried_whole_with_the_panel_pass_at_18ms);
    RUN(sbus_at_7ms_is_carried_whole_with_the_panel_pass_at_25ms);
    RUN(sbus_at_8ms_is_carried_whole_with_the_panel_pass_at_18ms);
    RUN(sbus_at_8ms_is_carried_whole_with_the_panel_pass_at_25ms);
    RUN(sbus_at_10ms_is_carried_whole_with_the_panel_pass_at_18ms);
    RUN(sbus_at_10ms_is_carried_whole_with_the_panel_pass_at_25ms);
    RUN(sumd_16ch_at_10ms_is_carried_whole_with_the_panel_pass_at_18ms);
    RUN(sumd_16ch_at_10ms_is_carried_whole_with_the_panel_pass_at_25ms);
    RUN(ppm_16ch_at_18ms_is_carried_whole_with_the_panel_pass_at_18ms);
    RUN(ppm_16ch_at_18ms_is_carried_whole_with_the_panel_pass_at_25ms);
    RUN(one_service_call_takes_every_waiting_block_up_to_the_cap);
    RUN(the_drain_ends_at_an_unanswered_acknowledgement);
    RUN(a_stop_during_a_drain_ends_it_after_the_block_in_hand);
    RUN(a_hook_that_reports_no_stop_leaves_the_drain_at_its_cap);
    return test_summary("rx_link_rate");
}
