/*
 * The invariant of the RX_CTL page's stop path: every byte the line received
 * before a stop is either readable through RX_DATA until CLOSE or counted
 * (LOST for a byte lost on the line, DROPPED for a record the queue could not
 * hold), never silently gone.  Random sequences of bursts of 1 to 2048
 * bytes, laps of the line's ring, acknowledgements, a stalled reader and a
 * full queue, then one of the four stops at a random point, checked byte by
 * byte for 600 seeds.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_port_rig.h"

/* ------------------------------------------------------------ the property */

static uint32_t rng_state;

static uint32_t rnd(uint32_t n)
{
    rng_state ^= rng_state << 13;
    rng_state ^= rng_state >> 17;
    rng_state ^= rng_state << 5;
    return n == 0u ? 0u : rng_state % n;
}

#define STREAM_MAX 200000u
static uint8_t delivered[STREAM_MAX];   /* what the hook handed the page */
static uint8_t readable[STREAM_MAX];    /* what RX_DATA gave, in order */
static unsigned n_delivered, n_readable;
static unsigned n_discarded;            /* bytes the hook lost on the line */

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

/* Bytes waiting in the hook, not yet pulled. */
static unsigned waiting(void)
{
    return h.n_ev - h.rd;
}

/* A burst of @p n bytes arrives; some of the line's entries may be lost to
 * a lap: the hook never hands them over and flags the loss. */
static void burst_arrives(unsigned n, bool lap)
{
    static uint32_t stamp = 1000u;
    const unsigned lose = lap ? 1u + rnd(n < 40u ? n : 40u) : 0u;

    if (h.rd != 0u) {
        memmove(h.ev, h.ev + h.rd, (h.n_ev - h.rd) * sizeof(h.ev[0]));
        h.n_ev -= h.rd;
        h.rd = 0u;
    }
    if (waiting() + n > RXU_RING_ENTRIES) {
        return;             /* the line's ring holds 2048 entries */
    }
    if (stamp < h.now_us) {
        stamp = h.now_us;
    }
    stamp += 1000u + rnd(3000u);
    for (unsigned i = 0u; i < n; ++i) {
        const uint8_t b = (uint8_t)rnd(256u);

        if (i < lose) {
            ++n_discarded;
        } else {
            ev_add(stamp, b, 0u);
            if (n_delivered < STREAM_MAX) {
                delivered[n_delivered++] = b;
            }
        }
        stamp += 120u;
    }
    if (lap) {
        h.lost_next = true;
    }
    h.now_us = stamp + (rnd(2u) != 0u ? 100u : 5000u);
}

/* One random sequence, then a random stop and the drain.  Returns when the
 * invariant has been checked. */
static void one_sequence(uint32_t seed)
{
    const unsigned steps = 6u + rnd(30u);
    bool lap_seen = false;

    fresh();
    rng_state = (seed * 2654435761u) | 1u;     /* never 0 */
    n_delivered = n_readable = n_discarded = 0u;
    open_sbus(rnd(4u));
    for (unsigned k = 0u; k < steps; ++k) {
        switch (rnd(7u)) {
        case 0u:
        case 1u: {
            const bool lap = rnd(6u) == 0u;
            const unsigned sizes[4] = { 1u + rnd(8u), 1u + rnd(120u),
                                        1u + rnd(600u), 1u + rnd(2048u) };

            burst_arrives(sizes[rnd(4u)], lap);
            lap_seen = lap_seen || h.lost_next;
            break;
        }
        case 2u:
        case 3u:
            run(1u + rnd(3u));
            break;
        case 4u:
            (void)take_block();
            break;
        case 5u:
            /* Small bursts, one a pass, the reader stalled: the queue fills
             * and the next record waits in the block being filled. */
            for (unsigned i = 0u; i < 6u; ++i) {
                burst_arrives(1u + rnd(8u), false);
                run(1u);
            }
            break;
        default:
            /* The reader stalls: nothing. */
            break;
        }
    }
    /* A stop at a random point, of the four kinds. */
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
    /* The ring is drained completely: nothing waits in the hook. */
    CHECK_EQ(waiting(), 0u);
    /* Read and acknowledge until nothing is left. */
    while (take_block()) {
        CHECK(n_readable < STREAM_MAX);
    }
    {
        uint32_t bytes = (uint32_t)reg(LINK_RC_BYTES_LO)
                         | ((uint32_t)reg(LINK_RC_BYTES_HI) << 16);

        /* Every byte the page received is readable or in a dropped record. */
        CHECK_EQ(bytes, n_delivered);
        CHECK_EQ(n_readable + g_p.blocks.dropped_bytes, n_delivered);
        CHECK_EQ(g_p.blocks.dropped_bytes != 0u, reg(LINK_RC_DROPPED) != 0u);
        /* A byte lost on the line is counted. */
        CHECK(n_discarded == 0u || reg(LINK_RC_LOST) != 0u);
    }
    /* What is readable is the delivered stream in order, whole records
     * missing only where DROPPED says so. */
    {
        unsigned at = 0u;

        for (unsigned i = 0u; i < n_readable; ++i) {
            while (at < n_delivered && delivered[at] != readable[i]) {
                ++at;
            }
            CHECK(at < n_delivered);
            ++at;
        }
    }
    (void)lap_seen;
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
}

TEST_CASE(every_byte_received_before_a_stop_is_readable_or_counted)
{
    for (uint32_t seed = 1u; seed <= 600u; ++seed) {
        one_sequence(seed);
    }
}


int main(void)
{
    RUN(every_byte_received_before_a_stop_is_readable_or_counted);
    return test_summary("rx_port_prop");
}
