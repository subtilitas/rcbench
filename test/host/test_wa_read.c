/**
 * @file
 * @brief A body read held to its time limit on a connection that trickles
 *         (wa_read.h).
 *
 * The client here reads as esp_http_client_read() of ESP-IDF v6.1 does: it
 * goes on towards the bytes asked for as long as a piece arrives within its
 * wait, takes that wait anew before each piece, tells of each piece, and
 * answers the bytes it has when a wait passes.  The failures under test: a
 * call that lasts as long as bytes keep coming, and a stop that is not seen
 * under it.  The clock is the test's.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "wa_read.h"

#define GAP_NONE 0xFFFFFFFFu

/** The connection, the client and the clock. */
static struct {
    uint32_t now;
    uint32_t stop_at;     /* the job is stopped from here; GAP_NONE never */
    uint32_t gap;         /* ms between two pieces; GAP_NONE for silence  */
    uint32_t next;        /* when the next piece arrives                  */
    uint32_t piece;       /* its bytes                                    */
    uint32_t left;        /* body bytes to come                           */
    uint32_t wait;        /* the client's wait                            */
    uint32_t longest;     /* the longest wait asked for                   */
    unsigned calls;
    bool     broken;      /* the next read fails                          */
    const wa_read_t *rd;
} g;

static bool f_stopped(void *ctx)
{
    (void)ctx;
    return g.stop_at != GAP_NONE && g.now >= g.stop_at;
}

static uint32_t f_now(void *ctx)
{
    (void)ctx;
    return g.now;
}

static void f_set_wait(void *ctx, uint32_t ms)
{
    (void)ctx;
    g.wait = ms;
    g.longest = (ms > g.longest) ? ms : g.longest;
}

/** esp_http_client_read()'s loop. */
static int32_t f_read(void *ctx, uint8_t *dst, uint32_t n)
{
    (void)ctx;
    ++g.calls;
    if (g.broken) {
        return WA_READ_FAILED;
    }
    uint32_t have = 0u;
    while (have < n && g.left > 0u) {
        const uint32_t until = (g.gap == GAP_NONE) ? GAP_NONE
                               : (g.next > g.now) ? g.next - g.now : 0u;
        if (until > g.wait) {
            g.now += g.wait;
            return (have > 0u) ? (int32_t)have : WA_READ_AGAIN;
        }
        g.now += until;
        g.next = g.now + g.gap;
        uint32_t k = (g.piece < n - have) ? g.piece : n - have;
        k = (k < g.left) ? k : g.left;
        memset(dst + have, 0x5A, k);
        have += k;
        g.left -= k;
        wa_read_piece(g.rd);
    }
    return (int32_t)have;
}

static const wa_read_io_t k_io = { f_stopped, f_now, f_set_wait, f_read,
                                   NULL };

static uint8_t   g_dst[4096];
static wa_read_t g_rd;

/** A connection of @p piece bytes every @p gap ms, from @p now on. */
static void line(uint32_t now, uint32_t gap, uint32_t piece, uint32_t left)
{
    memset(&g, 0, sizeof(g));
    g.now = now;
    g.stop_at = GAP_NONE;
    g.gap = gap;
    g.next = (gap == GAP_NONE) ? GAP_NONE : now + gap;
    g.piece = piece;
    g.left = left;
    g.rd = &g_rd;
}

static int32_t run(uint32_t limit)
{
    return wa_read_run(&g_rd, &k_io, g_dst, sizeof(g_dst), limit);
}

TEST_CASE(a_trickling_connection_ends_the_call_at_its_limit)
{
    /* A byte every 900ms: each inside the client's wait of 1000ms.  4096 of
     * them are 61 minutes. */
    line(5000u, 900u, 1u, 100000u);
    CHECK_EQ(run(10000u), 11);
    CHECK_EQ(g.now - 5000u, 10000u);
    CHECK_EQ(g.calls, 1u);
    CHECK_EQ(g.longest, WA_READ_SLICE_MS);
}

TEST_CASE(a_stop_under_a_trickle_ends_the_call_within_the_slice)
{
    line(0u, 900u, 1u, 100000u);
    g.stop_at = 2000u;
    CHECK_EQ(run(10000u), 3);              /* 900, 1800, 2700ms */
    CHECK(g.now >= 2000u);
    CHECK(g.now - 2000u <= WA_READ_SLICE_MS);
    /* The next call reads nothing. */
    g.calls = 0u;
    CHECK_EQ(run(10000u), WA_READ_FAILED);
    CHECK_EQ(g.calls, 0u);
}

TEST_CASE(a_silent_connection_ends_at_the_limit_and_at_a_stop)
{
    line(0u, GAP_NONE, 0u, 100u);
    CHECK_EQ(run(2500u), WA_READ_FAILED);
    CHECK_EQ(g.now, 2500u);
    CHECK_EQ(g.calls, 3u);                 /* 1000, 1000, 500ms */
    line(0u, GAP_NONE, 0u, 100u);
    g.stop_at = 1500u;
    CHECK_EQ(run(10000u), WA_READ_FAILED);
    CHECK_EQ(g.now, 2000u);
}

TEST_CASE(a_fast_connection_fills_the_buffer_and_the_end_is_0)
{
    line(0u, 0u, 1400u, 5000u);
    CHECK_EQ(run(10000u), 4096);
    CHECK_EQ(g_dst[4095], 0x5A);
    CHECK_EQ(run(10000u), 904);
    CHECK_EQ(run(10000u), 0);
    g.broken = true;
    CHECK_EQ(run(10000u), WA_READ_FAILED);
}

TEST_CASE(a_slow_first_byte_is_waited_for_and_the_clock_may_wrap)
{
    line(0xFFFFF000u, 0u, 4u, 4u);
    g.next = 0xFFFFF000u + 3500u;          /* after 3500ms */
    CHECK_EQ(run(10000u), 4);
    CHECK_EQ(g.now - 0xFFFFF000u, 3500u);
    line(0xFFFFFF00u, GAP_NONE, 0u, 1u);
    CHECK_EQ(run(1000u), WA_READ_FAILED);
    CHECK_EQ(g.now, 744u);                 /* 256ms to the wrap */
    line(0u, 0u, 1u, 1u);
    CHECK_EQ(run(0u), WA_READ_FAILED);     /* no time at all */
    CHECK_EQ(g.calls, 0u);
}

int main(void)
{
    RUN(a_trickling_connection_ends_the_call_at_its_limit);
    RUN(a_stop_under_a_trickle_ends_the_call_within_the_slice);
    RUN(a_silent_connection_ends_at_the_limit_and_at_a_stop);
    RUN(a_fast_connection_fills_the_buffer_and_the_end_is_0);
    RUN(a_slow_first_byte_is_waited_for_and_the_clock_may_wrap);
    return test_summary("wa_read");
}
