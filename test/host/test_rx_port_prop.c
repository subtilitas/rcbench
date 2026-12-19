/*
 * The invariant of the receiver page's stop path across all three layers:
 * every byte the line received before a stop is either readable through
 * RX_DATA until CLOSE or counted (LOST for a byte lost on the line or to a
 * lap of its ring, DROPPED for a record the queue could not hold), never
 * silently gone.  The real rxu_ring.c, rxu_line.c (on the SDK fake, whose DMA
 * writes the rings), rxu_burst.c, rxu_block.c and rx_port.c run random
 * sequences of bursts of 1 to 3000 bytes written between passes (laps of the
 * ring included, also with no byte after the lap), acknowledgements, a
 * stalled reader and a full queue, then one of the four stops at a random
 * point, checked byte by byte for 600 seeds.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_port_rig.h"

#include "fake_pico_rxu/rxu_fake_impl.h"

static rxu_rings_t g_rings;
static rxu_line_t g_line;

/* The page's hooks, on the real line. */
static uint8_t rl_pin(void *ctx, uint8_t port)
{
    (void)ctx;
    return (uint8_t)(13u + port);
}

static bool rl_take(void *ctx, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)ctx;
    (void)port;
    return rxu_line_open(&g_line, &g_rings, pin, bus) == RXU_LINE_OK;
}

static bool rl_give(void *ctx)
{
    (void)ctx;
    rxu_line_close(&g_line);
    return true;
}

static void rl_listen(void *ctx, bool on)
{
    (void)ctx;
    if (on) {
        rxu_line_listen(&g_line);
    } else {
        rxu_line_park(&g_line);
    }
}

static size_t rl_pull(void *ctx, rxu_ev_t *out, size_t max, bool *lost)
{
    (void)ctx;
    g_pio.fdebug = 0u;      /* a write of 1 clears the stall bit on a chip */
    return rxu_line_take(&g_line, out, max, lost);
}

static uint32_t rl_now(void *ctx)
{
    (void)ctx;
    return rxu_line_now_us();
}

static uint32_t rl_ppm(void *ctx)
{
    (void)ctx;
    return 0u;
}

static void real_fresh(void)
{
    const rx_port_hw_t x = {
        .ports = 4u, .pin = rl_pin, .take = rl_take, .give = rl_give,
        .listen = rl_listen, .pull = rl_pull, .now_us = rl_now,
        .err_ppm = rl_ppm,
    };

    memset(&fk, 0, sizeof(fk));
    memset(&g_pio, 0, sizeof(g_pio));
    memset(&g_rings, 0, sizeof(g_rings));
    rxu_line_init(&g_line);
    fk.now_us = 10000u;
    now_ms = 1000u;
    seq = 0u;
    CHECK(rx_port_init(&g_p, &x));
    rx_port_step(&g_p, true, false, now_ms);
}

/* One pass of the main loop, 1ms on. */
static void real_run(unsigned ms)
{
    for (unsigned i = 0u; i < ms; ++i) {
        ++now_ms;
        fk.now_us += 1000u;
        rx_port_step(&g_p, true, false, now_ms);
    }
}

static uint32_t rng_state;

static uint32_t rnd(uint32_t n)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return n == 0u ? 0u : rng_state % n;
}

#define STREAM_MAX 400000u
static uint8_t sent[STREAM_MAX];       /* what the line received */
static uint8_t readable[STREAM_MAX];   /* what RX_DATA gave, in order */
static unsigned n_sent, n_readable;

/* The 8E2 word of a character: even parity, the stop bit. */
static uint32_t word9(uint8_t b)
{
    unsigned ones = 0u;

    for (unsigned i = 0u; i < 8u; ++i) {
        ones += (b >> i) & 1u;
    }
    return ((uint32_t)b << RXU_W_DATA_SHIFT_9)
           | ((ones & 1u) << RXU_W_PARITY_BIT) | (1u << RXU_W_STOP_BIT);
}

/* Reads the oldest block and acknowledges it; false with none waiting. */
static bool take_block(void)
{
    uint16_t regs[LINK_RD_COUNT];
    const uint16_t sq = data(regs);
    unsigned at = 0u;

    if (sq == 0u) {
        return false;
    }
    while (at + RXU_REC_HEAD < RXU_BLOCK_BYTES && blk(regs, at) != 0u) {
        const unsigned len = blk(regs, at);

        for (unsigned i = 0u; i < len && n_readable < STREAM_MAX; ++i) {
            readable[n_readable++] = (uint8_t)blk(regs, at + RXU_REC_HEAD + i);
        }
        at += RXU_REC_HEAD + len;
    }
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &sq, now_ms), 0u);
    return true;
}

/* A burst of @p n bytes, 120us apart, is written by the DMA between two
 * passes: past 2047 unread entries the ring laps. */
static void burst_arrives(unsigned n)
{
    static uint32_t stamp;

    if (!rxu_line_is_listening(&g_line)) {
        return;             /* the DMA is stopped */
    }
    if (stamp < fk.now_us) {
        stamp = fk.now_us;
    }
    stamp += 1000u + rnd(3000u);
    for (unsigned i = 0u; i < n; ++i) {
        const uint8_t b = (uint8_t)rnd(256u);

        rxu_fake_write(&g_rings, word9(b), stamp);
        if (n_sent < STREAM_MAX) {
            sent[n_sent++] = b;
        }
        stamp += 120u;
    }
    fk.now_us = stamp + (rnd(2u) != 0u ? 100u : 5000u);
}

/* One random sequence, then a random stop and the drain, then the checks. */
static void one_sequence(uint32_t seed)
{
    const unsigned steps = 6u + rnd(30u);

    real_fresh();
    rng_state = (seed * 2654435761u) | 1u;     /* never 0 */
    n_sent = n_readable = 0u;
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, rnd(4u), RXU_BUS_SBUS), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    for (unsigned k = 0u; k < steps; ++k) {
        switch (rnd(7u)) {
        case 0u:
        case 1u: {
            const unsigned sizes[5] = { 1u + rnd(8u), 1u + rnd(120u),
                                        1u + rnd(600u), 1u + rnd(2048u),
                                        1900u + rnd(1100u) };

            burst_arrives(sizes[rnd(5u)]);
            break;
        }
        case 2u:
        case 3u:
            real_run(1u + rnd(3u));
            break;
        case 4u:
            (void)take_block();
            break;
        case 5u:
            /* Small bursts, one a pass, the reader stalled: the queue fills
             * and the next record waits in the block being filled. */
            for (unsigned i = 0u; i < 6u; ++i) {
                burst_arrives(1u + rnd(8u));
                real_run(1u);
            }
            break;
        default:
            /* The reader stalls: nothing. */
            break;
        }
    }
    /* A stop at a random point, of the four kinds.  A burst may have been
     * written just before it and no pass has run since. */
    switch (rnd(4u)) {
    case 0u:
        CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
        break;
    case 1u:
        CHECK_EQ(cmd(LINK_RX_OP_ABORT, 0u, 0u), 0u);
        break;
    case 2u:
        rx_port_step(&g_p, false, false, ++now_ms);
        break;
    default:
        rx_port_step(&g_p, true, true, ++now_ms);
        break;
    }
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    /* The ring is drained completely: the reader is at the DMA's head. */
    CHECK_EQ((fk.head - g_line.ring.tail) & (RXU_RING_ENTRIES - 1u), 0u);
    while (take_block()) {
        CHECK(n_readable < STREAM_MAX);
    }
    {
        const uint32_t bytes = (uint32_t)reg(LINK_RC_BYTES_LO)
                               | ((uint32_t)reg(LINK_RC_BYTES_HI) << 16);
        const unsigned dropped = g_p.blocks.dropped_bytes;
        const unsigned missing = n_sent - n_readable - dropped;

        /* Every byte the page received is readable or in a dropped record. */
        CHECK_EQ(bytes, n_readable + dropped);
        CHECK_EQ(dropped != 0u, reg(LINK_RC_DROPPED) != 0u);
        /* Every byte that is neither is a loss on the line, and counted. */
        CHECK(n_sent >= n_readable + dropped);
        CHECK(missing == 0u || reg(LINK_RC_LOST) != 0u);
        CHECK(g_line.ring.laps == 0u || reg(LINK_RC_LOST) != 0u);
        /* Without a lap, nothing is missing. */
        CHECK(g_line.ring.laps != 0u || missing == 0u);
    }
    /* What is readable is the received stream in order. */
    {
        unsigned at = 0u;

        for (unsigned i = 0u; i < n_readable; ++i) {
            while (at < n_sent && sent[at] != readable[i]) {
                ++at;
            }
            CHECK(at < n_sent);
            ++at;
        }
    }
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
}

TEST_CASE(every_byte_received_before_a_stop_is_readable_or_counted)
{
    for (uint32_t seed = 1u; seed <= 600u; ++seed) {
        one_sequence(seed);
    }
}

TEST_CASE(a_lap_with_no_byte_after_it_and_a_stop_right_after_is_counted_lost)
{
    uint16_t regs[LINK_RD_COUNT];

    real_fresh();
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
    /* The ring fills while no pass runs, then STOP at once. */
    for (unsigned i = 0u; i < RXU_RING_ENTRIES; ++i) {
        rxu_fake_write(&g_rings, word9((uint8_t)i), 20000u + i * 120u);
    }
    fk.now_us = 20000u + RXU_RING_ENTRIES * 120u + 5000u;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK(reg(LINK_RC_LOST) != 0u);
    CHECK_EQ(data(regs), 0u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 0u);
}

int main(void)
{
    RUN(every_byte_received_before_a_stop_is_readable_or_counted);
    RUN(a_lap_with_no_byte_after_it_and_a_stop_right_after_is_counted_lost);
    return test_summary("rx_port_prop");
}
