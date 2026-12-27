/**
 * @file
 * @brief The invariant of the receiver page's stop path across all three
 *         layers: every byte the line received before a stop is either readable
 *         through RX_DATA until CLOSE or counted (LOST for a byte lost on the
 *         line or to a lap of its ring, DROPPED for a record the queue could
 *         not hold), never silently gone.
 *
 * The real rxu_ring.c, rxu_line.c (on the SDK fake, whose DMA writes the
 * rings), rxu_burst.c, rxu_block.c and rx_port.c run random sequences of
 * bursts of 1 to 3000 bytes written between passes (laps of the ring included,
 * also with no byte after the lap), acknowledgements, a stalled reader and a
 * full queue, then one of the four stops at a random point, checked byte by
 * byte for 600 seeds.  A second invariant: no record spans a loss.  Each byte
 * the page gives is found in the received stream by its stamp; the bytes of
 * one record are consecutive there, and a record that follows missing bytes
 * carries the LOST or DROP mark.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pages_rx.h"
#include "rx_port_rig.h"

#include "rxu_block.h"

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

static bool rl_reformat(void *ctx, uint8_t bus)
{
    (void)ctx;
    return rxu_line_open(&g_line, &g_rings, g_line.pin, bus) == RXU_LINE_OK;
}

static bool rl_quiesce(void *ctx)
{
    (void)ctx;
    return rxu_line_quiesce(&g_line);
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
    const size_t n = rxu_line_take(&g_line, out, max, lost);

    g_pio.fdebug = 0u;      /* a write of 1 clears the stall bit on a chip */
    return n;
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
        .reformat = rl_reformat, .listen = rl_listen, .quiesce = rl_quiesce, .pull = rl_pull, .now_us = rl_now,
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
static uint32_t sent_stamp[STREAM_MAX]; /* the stamp each received byte has */
static unsigned n_sent, n_readable;

/* The records RX_DATA gave: where each begins in the received stream. */
#define RECS_MAX 40000u
static struct {
    unsigned first;    /* index in the received stream of its first byte */
    unsigned len;
    unsigned flags;
} recs[RECS_MAX];
static unsigned n_recs;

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

/* The index in the received stream of the byte stamped @p stamp. */
static unsigned sent_index(uint32_t stamp)
{
    unsigned lo = 0u;
    unsigned hi = n_sent;

    while (lo < hi) {
        const unsigned mid = (lo + hi) / 2u;

        if (sent_stamp[mid] < stamp) {
            lo = mid + 1u;
        } else {
            hi = mid;
        }
    }
    CHECK(lo < n_sent && sent_stamp[lo] == stamp);
    return lo;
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
        const uint32_t rec_stamp = blk(regs, at + 2u) | (blk(regs, at + 3u) << 8)
                               | (blk(regs, at + 4u) << 16)
                               | ((uint32_t)blk(regs, at + 5u) << 24);

        if (n_recs < RECS_MAX) {
            recs[n_recs].first = sent_index(rec_stamp);
            recs[n_recs].len = len;
            recs[n_recs].flags = blk(regs, at + 1u);
            ++n_recs;
        }
        for (unsigned i = 0u; i < len && n_readable < STREAM_MAX; ++i) {
            readable[n_readable++] = (uint8_t)blk(regs, at + RXU_REC_HEAD + i);
        }
        at += RXU_REC_HEAD + len;
    }
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &sq, now_ms), 0u);
    return true;
}

static uint32_t stamp;       /* the stamp of the newest character */

/* Characters the state machine pushed that the DMA has not finished at the
 * stop: 1 to 3 of them in the receive FIFO, the first of them written to
 * the words ring and waiting for its stamp one time in three, or (one
 * sequence in 12) the channels stuck, so the quiesce time runs out.  Returns
 * true when they are lost. */
static bool inflight_tail(void)
{
    const unsigned n = 1u + rnd(3u);
    const bool stuck = rnd(12u) == 0u;

    if (!rxu_line_is_listening(&g_line)) {
        return false;
    }
    if (stamp == 0u) {
        stamp = fk.now_us;
    }
    for (unsigned i = 0u; i < n; ++i) {
        const uint8_t b = (uint8_t)rnd(256u);

        rxu_fake_char(word9(b), stamp);
        if (n_sent < STREAM_MAX) {
            sent_stamp[n_sent] = stamp;
            sent[n_sent++] = b;
        }
        stamp += 120u;
    }
    if (rnd(3u) == 0u) {
        rxu_fake_step();            /* the first word landed, no stamp yet */
    }
    fk.stuck = stuck;
    return stuck;
}

/* A burst of @p n bytes, 120us apart, is written by the DMA between two
 * passes: past 2047 unread entries the ring laps. */
static void burst_arrives(unsigned n)
{
    if (!rxu_line_is_listening(&g_line)) {
        return;             /* the DMA is stopped */
    }
    if (stamp < fk.now_us) {
        stamp = fk.now_us;
    }
    const unsigned hole = (n > 8u && rnd(8u) == 0u) ? 1u + rnd(3u) : 0u;
    const unsigned hole_at = 2u + rnd(n - 5u);

    stamp += 1000u + rnd(3000u);
    for (unsigned i = 0u; i < n; ++i) {
        const uint8_t b = (uint8_t)rnd(256u);

        /* The state machine's FIFO overruns in a few bursts: up to 3
         * characters in the middle never reach the ring, the stall flag is
         * set, and the gaps between the bytes around the hole are as short
         * as any. */
        if (hole != 0u && i >= hole_at && i < hole_at + hole) {
            g_pio.fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + g_line.sm);
        } else {
            rxu_fake_write(&g_rings, word9(b), stamp);
        }
        if (n_sent < STREAM_MAX) {
            sent_stamp[n_sent] = stamp;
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
    bool tail_lost = false;

    real_fresh();
    rng_state = (seed * 2654435761u) | 1u;     /* never 0 */
    n_sent = n_readable = n_recs = 0u;
    stamp = 0u;
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, rnd(4u), RXU_BUS_SBUS), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    g_pio.fdebug = 0u;      /* the open's own write of the flag */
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
    /* Characters the state machine pushed that the DMA has not finished: in
     * the FIFO, written without a stamp, or never finished (the channels
     * stuck). */
    if (rnd(2u) != 0u) {
        tail_lost = inflight_tail();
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
        CHECK(g_line.ring.lost_entries == 0u || reg(LINK_RC_LOST) != 0u);
        /* Without a lap or a stalled FIFO, nothing is missing. */
        CHECK(g_line.ring.lost_entries != 0u || tail_lost || missing == 0u);
        /* Characters that were pushed and could be finished are readable. */
        CHECK(!tail_lost || reg(LINK_RC_LOST) != 0u);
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
    /* No record spans a loss, and the record after one carries the mark. */
    {
        unsigned next = 0u;     /* the index the next record would start at
                                   if nothing were missing */

        for (unsigned i = 0u; i < n_recs; ++i) {
            const unsigned first = recs[i].first;

            /* The bytes of one record are consecutive in the stream. */
            for (unsigned k = 1u; k < recs[i].len; ++k) {
                CHECK_EQ(sent_stamp[first + k], sent_stamp[first] + 120u * k);
            }
            /* Bytes missing before this record: the mark says so. */
            if (first != next) {
                CHECK((recs[i].flags & (RXU_F_LOST | RXU_F_DROP)) != 0u);
            }
            next = first + recs[i].len;
        }
    }
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(fk.fifo_n, 0u);        /* the park cleared the FIFO */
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

TEST_CASE(the_characters_in_flight_at_a_stop_are_read_after_it)
{
    uint16_t regs[LINK_RD_COUNT];

    real_fresh();
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
    g_pio.fdebug = 0u;
    /* Codex's first repro: 3 characters in the receive FIFO, none yet
     * written, when STOP arrives. */
    for (unsigned i = 0u; i < 3u; ++i) {
        rxu_fake_char(word9((uint8_t)(0x40u + i)), 30000u + 120u * i);
    }
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 3u);
    CHECK_EQ(reg(LINK_RC_LOST), 0u);
    CHECK_EQ(data(regs), 1u);
    CHECK_EQ(blk(regs, 0), 3u);
    CHECK_EQ(blk(regs, 6), 0x40u);
    CHECK_EQ(blk(regs, 8), 0x42u);
}

TEST_CASE(a_word_landed_without_its_stamp_at_a_stop_is_read_after_it)
{
    uint16_t regs[LINK_RD_COUNT];

    real_fresh();
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, RXU_BUS_SBUS), 0u);
    g_pio.fdebug = 0u;
    rxu_fake_write(&g_rings, word9(0x50u), 40000u);
    /* Codex's second repro: the word channel has written a word and the
     * stamp channel has not followed when the last pump samples the head. */
    rxu_fake_char(word9(0x51u), 40120u);
    rxu_fake_step();
    CHECK(fk.stamp_pending);
    CHECK_EQ(cmd(LINK_RX_OP_ABORT, 0u, 0u), 0u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 2u);
    CHECK_EQ(reg(LINK_RC_LOST), 0u);
    CHECK_EQ(data(regs), 1u);
    CHECK_EQ(blk(regs, 0), 2u);
    CHECK_EQ(blk(regs, 7), 0x51u);
}

TEST_CASE(channels_that_never_finish_are_counted_lost_at_a_stop)
{
    uint16_t regs[LINK_RD_COUNT];

    real_fresh();
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 2u, RXU_BUS_SBUS), 0u);
    g_pio.fdebug = 0u;
    rxu_fake_write(&g_rings, word9(0x60u), 50000u);
    rxu_fake_char(word9(0x61u), 50120u);
    fk.stuck = true;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 1u);
    CHECK_EQ(reg(LINK_RC_LOST), 1u);
    CHECK_EQ(data(regs), 1u);
    CHECK_EQ(blk(regs, 0), 1u);
}

int main(void)
{
    RUN(every_byte_received_before_a_stop_is_readable_or_counted);
    RUN(a_lap_with_no_byte_after_it_and_a_stop_right_after_is_counted_lost);
    RUN(the_characters_in_flight_at_a_stop_are_read_after_it);
    RUN(a_word_landed_without_its_stamp_at_a_stop_is_read_after_it);
    RUN(channels_that_never_finish_are_counted_lost_at_a_stop);
    return test_summary("rx_port_prop");
}
