/**
 * @file
 * @brief The Guition JC3636K518C's encoder edges from the interrupt to the
 *        decode (dk518_ring.h), with a ring that overflows while the task
 *        takes.
 *
 * The interrupt runs on the other core: here it puts its edges in while
 * dk518_ring_run() takes one, reads the clock or reads the lines.  The
 * failures this is about: a detent after a loss that is missed because the
 * decode starts anew at the pass's end and not at the loss, one that is
 * counted from a line whose rise was lost, and one that is counted twice.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"
#include "dk518_ring.h"

/** @brief The pairs: both high, clockwise low, anticlockwise low. @{ */
#define HIGH 3u
#define CW   1u
#define CCW  2u /**< anticlockwise low */
/** @} */

static dk518_ring_t s_ring;
static dk518_enc_t s_enc;
/** @brief The clock, us. */
static uint64_t s_us;
/** @brief The lines. */
static uint8_t s_pair;
/** @brief Edges taken, and levels read. @{ */
static unsigned s_taken;
static unsigned s_read; /**< levels read */
/** @} */
/** @brief The other core, called at each edge taken and at each reading of
 *         the levels, or NULL. @{ */
static void (*s_at_taken)(unsigned n);
static void (*s_at_levels)(void); /**< after the levels were read */
/** @} */

/** @brief The interrupt: an edge @p after us later.
 *  @param pair the levels after it @param after us since the last one */
static void edge(uint8_t pair, uint32_t after)
{
    s_us += after;
    s_pair = pair;
    dk518_ring_put(&s_ring, pair, s_us);
}

static uint64_t now(void)
{
    return s_us;
}

static uint8_t levels(void)
{
    const uint8_t p = s_pair;
    ++s_read;
    if (s_at_levels != NULL) {
        s_at_levels();
    }
    return p;
}

static void taken(const dk518_enc_t *e, const dk518_edge_t *g)
{
    CHECK(e == &s_enc);
    CHECK(g->pair <= HIGH);
    ++s_taken;
    if (s_at_taken != NULL) {
        s_at_taken(s_taken);
    }
}

/** @brief One pass of the task.  @return the detents, clockwise positive */
static int run(void)
{
    static const dk518_ring_io_t k_io = { now, levels, taken };
    return dk518_ring_run(&s_ring, &s_enc, &k_io);
}

/** @brief An empty ring, both lines high for 1s. */
static void start(void)
{
    memset(&s_ring, 0, sizeof s_ring);
    s_us = 0xFFFFF000u;
    s_pair = HIGH;
    s_taken = 0u;
    s_read = 0u;
    s_at_taken = NULL;
    s_at_levels = NULL;
    dk518_enc_init(&s_enc, HIGH, s_us);
    s_us += 1000000u;
}

/** @brief Whole detents, 30ms low and 30ms high.
 *  @param low CW or CCW @param n how many */
static void detents(uint8_t low, unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        edge(low, 30000u);
        edge(HIGH, 30000u);
    }
}

TEST_CASE(every_edge_reaches_the_decode_over_many_laps)
{
    int d = 0;
    start();
    for (unsigned k = 0u; k < 40u; ++k) {
        detents(CW, 5u);
        detents(CCW, 1u);
        d += run();
    }
    CHECK_EQ(160, d);
    CHECK_EQ(480u, s_taken);
    CHECK_EQ(0u, atomic_load(&s_ring.lost));
    CHECK_EQ(0u, s_read);   /* the edges alone say what the lines do */
    /* A line that stays low counts with the clock. */
    edge(CW, 30000u);
    s_us += DK518_LOW_US;
    CHECK_EQ(1, run());
    CHECK_EQ(0, run());
}

/** @brief The other core: a rise and three detents into the slots that come
 *         free.  @param n the edges taken so far */
static void three_detents(unsigned n)
{
    if (n == 1u) {
        edge(HIGH, 30000u);     /* takes the free slot: the marked edge */
    } else if (n >= 2u && n <= 7u) {
        edge(n % 2u == 0u ? CW : HIGH, 30000u);
    }
}

/* 64 edges, 3 dropped, and the ring filled again while the task takes: the
 * detents before the loss and those after the first edge that follows it
 * all count, although the pass ends after they came. */
TEST_CASE(the_decode_starts_anew_at_the_first_edge_after_the_loss)
{
    start();
    detents(CW, 32u);
    CHECK_EQ(DK518_RING_EDGES, atomic_load(&s_ring.head));
    edge(CW, 30000u);
    edge(HIGH, 30000u);
    edge(CW, 30000u);
    CHECK_EQ(3u, atomic_load(&s_ring.lost));
    s_at_taken = three_detents;
    CHECK_EQ(32, run());
    s_at_taken = NULL;
    CHECK_EQ(3, run());
    CHECK_EQ(35u, s_enc.line[DK518_LINE_CW].count);
    /* The loss is dealt with once. */
    detents(CCW, 2u);
    CHECK_EQ(-2, run());
    CHECK_EQ(3u, atomic_load(&s_ring.lost));
}

/** @brief The other core: a fall into the first free slot.
 *  @param n the edges taken so far */
static void fall_at_the_first(unsigned n)
{
    if (n == 1u) {
        edge(CCW, 40000u);
    }
}

/* The last edge before the loss opens a detent, its rise 100us later is
 * lost: a spike.  The clock must not count it while the marked edge waits
 * for the next pass. */
TEST_CASE(a_line_whose_rise_was_lost_counts_nothing)
{
    start();
    detents(CW, 31u);
    edge(HIGH, 10u);            /* no change of level */
    edge(CW, 50000u);
    CHECK_EQ(DK518_RING_EDGES, atomic_load(&s_ring.head));
    edge(HIGH, 100u);
    CHECK_EQ(1u, atomic_load(&s_ring.lost));
    s_us += 5000u;
    s_at_taken = fall_at_the_first;
    CHECK_EQ(31, run());
    s_at_taken = NULL;
    s_us += 5000u;
    /* The fall that follows the loss opens none: how long its line was
     * high is not known. */
    CHECK_EQ(0, run());
    edge(HIGH, 30000u);
    detents(CCW, 1u);
    CHECK_EQ(-1, run());
}

/* No edge after the loss: the lines' levels are read, once. */
TEST_CASE(a_loss_with_no_edge_after_it_takes_the_levels)
{
    start();
    detents(CW, 31u);
    edge(HIGH, 10u);
    edge(CW, 50000u);
    edge(HIGH, 100u);
    s_us += 5000u;
    CHECK_EQ(31, run());
    CHECK_EQ(1u, s_read);
    CHECK_EQ(HIGH, dk518_enc_pair(&s_enc));
    CHECK_EQ(0, run());
    CHECK_EQ(1u, s_read);
    detents(CW, 1u);
    CHECK_EQ(1, run());
}

/** @brief The other core: an edge right after the levels were read. */
static void rise_after_the_levels(void)
{
    s_at_levels = NULL;
    edge(HIGH, 20u);
}

/* An edge that comes while the levels are read is in the ring: it starts
 * the decode anew, not the levels from before it. */
TEST_CASE(an_edge_while_the_levels_are_read_goes_first)
{
    start();
    detents(CW, 32u);
    edge(CW, 30000u);           /* dropped */
    s_at_levels = rise_after_the_levels;
    CHECK_EQ(32, run());
    CHECK_EQ(1u, s_read);
    CHECK_EQ(HIGH, dk518_enc_pair(&s_enc));
    detents(CW, 1u);
    CHECK_EQ(1, run());
    CHECK_EQ(1u, s_read);
}

/* The counters wrap after 2^32 edges. */
TEST_CASE(the_counters_wrap)
{
    start();
    atomic_store(&s_ring.head, 0u - 20u);
    atomic_store(&s_ring.tail, 0u - 20u);
    atomic_store(&s_ring.lost, 0u - 1u);
    s_ring.seen = 0u - 1u;
    detents(CW, 32u);
    edge(CW, 30000u);
    CHECK_EQ(0u, atomic_load(&s_ring.lost));
    CHECK_EQ(32, run());
    CHECK_EQ(0u, s_ring.seen);
    edge(HIGH, 30000u);
    detents(CCW, 1u);
    CHECK_EQ(-1, run());
}

int main(void)
{
    RUN(every_edge_reaches_the_decode_over_many_laps);
    RUN(the_decode_starts_anew_at_the_first_edge_after_the_loss);
    RUN(a_line_whose_rise_was_lost_counts_nothing);
    RUN(a_loss_with_no_edge_after_it_takes_the_levels);
    RUN(an_edge_while_the_levels_are_read_goes_first);
    RUN(the_counters_wrap);
    return test_summary("dk518_ring");
}
