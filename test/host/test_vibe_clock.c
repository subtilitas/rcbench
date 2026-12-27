/**
 * @file
 * @brief A sensor's sample clock timed against the host's
 *         (shared/vibe/vibe_clock.c): the nominal rate before a span, the
 *         measured rate of a clock 5% fast and 5% slow with jittered stamps, a
 *         sample's time, a gap, refused marks and the wrap of the sample count.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>

#include "greatest.h"

#include "vibe_clock.h"

static vibe_clock_t c;

/** Marks every 16 samples of a clock at @p mhz, stamps late by 0 to 29µs. */
static void run_clock(uint32_t mhz, uint32_t n0, uint32_t marks)
{
    uint32_t seed = 12345u;
    for (uint32_t i = 1; i <= marks; ++i) {
        const uint32_t n = n0 + 16u * i;
        const uint64_t t = (uint64_t)16u * i * 1000000000ull / mhz;
        seed = seed * 1103515245u + 12345u;
        const uint64_t late = (seed >> 16) % 30u;
        CHECK_EQ(vibe_clock_mark(&c, n, 1000000u + t + late), VIBE_CLOCK_TAKEN);
    }
}

TEST_CASE(the_nominal_rate_stands_until_the_marks_span_200ms)
{
    vibe_clock_init(&c, 3200000u);
    CHECK_EQ(vibe_clock_rate_mhz(&c), 3200000u);
    CHECK_EQ(vibe_clock_time(&c, 0u), 0u);
    CHECK_EQ(vibe_clock_mark(&c, 16u, 1000u), VIBE_CLOCK_TAKEN);
    CHECK_EQ(vibe_clock_rate_mhz(&c), 3200000u);
    /* Ten more marks of 16 samples at 3,360Hz: 47.6ms, under the span. */
    for (uint32_t i = 1; i <= 10u; ++i) {
        CHECK_EQ(vibe_clock_mark(&c, 16u + 16u * i, 1000u + 4762u * i),
                 VIBE_CLOCK_TAKEN);
    }
    CHECK_EQ(vibe_clock_rate_mhz(&c), 3200000u);
    vibe_clock_init(&c, 0u);
    CHECK_EQ(c.nominal_mhz, 1u);
}

TEST_CASE(a_clock_5pct_fast_and_5pct_slow_is_measured)
{
    static const uint32_t k_mhz[] = { 3040000u, 3200000u, 3360000u };
    for (unsigned i = 0; i < 3u; ++i) {
        vibe_clock_init(&c, 3200000u);
        run_clock(k_mhz[i], 0u, 400u);
        const int64_t got = vibe_clock_rate_mhz(&c);
        const int64_t err = got - (int64_t)k_mhz[i];
        printf("      %uHz: %lld mHz off, %.1f ppm\n", k_mhz[i] / 1000u,
               (long long)err, 1e6 * (double)err / k_mhz[i]);
        /* 30µs of jitter over 640ms: 47ppm at the worst. */
        CHECK(err < 160 && err > -160);
        /* The time of the newest mark's sample and of one 3,200 back. */
        const uint32_t n = 16u * 400u;
        const uint64_t t = 1000000u + (uint64_t)n * 1000000000ull / k_mhz[i];
        const uint64_t at = vibe_clock_time(&c, n);
        CHECK(at >= t && at <= t + 30u);
        const uint64_t back = vibe_clock_time(&c, n - 3200u);
        const uint64_t want = t - 3200ull * 1000000000ull / k_mhz[i];
        CHECK(back + 100u >= want && back <= want + 130u);
        const uint64_t fwd = vibe_clock_time(&c, n + 320u);
        CHECK(fwd > at);
    }
}

TEST_CASE(a_mark_off_its_line_is_a_gap)
{
    vibe_clock_init(&c, 3200000u);
    run_clock(3200000u, 0u, 100u);
    /* 40 samples lost: the mark says 16 more, the stamp 56 later. */
    const uint64_t last = vibe_clock_time(&c, 1600u);
    CHECK_EQ(vibe_clock_mark(&c, 1616u, last + 17500u), VIBE_CLOCK_GAP);
    CHECK_EQ(c.count, 1u);
    CHECK_EQ(c.gaps, 1u);
    CHECK_EQ(vibe_clock_rate_mhz(&c), 3200000u);
    /* Within 3 samples is no gap. */
    CHECK_EQ(vibe_clock_mark(&c, 1632u, last + 17500u + 5000u + 900u),
             VIBE_CLOCK_TAKEN);
}

TEST_CASE(marks_not_after_the_newest_are_refused)
{
    vibe_clock_init(&c, 3200000u);
    CHECK_EQ(vibe_clock_mark(&c, 100u, 5000u), VIBE_CLOCK_TAKEN);
    CHECK_EQ(vibe_clock_mark(&c, 100u, 9000u), VIBE_CLOCK_REFUSED);
    CHECK_EQ(vibe_clock_mark(&c, 90u, 9000u), VIBE_CLOCK_REFUSED);
    CHECK_EQ(vibe_clock_mark(&c, 116u, 5000u), VIBE_CLOCK_REFUSED);
    CHECK_EQ(c.count, 1u);
}

TEST_CASE(the_sample_count_wraps)
{
    vibe_clock_init(&c, 3200000u);
    run_clock(3360000u, 0xFFFFF000u, 400u);
    const int64_t err = (int64_t)vibe_clock_rate_mhz(&c) - 3360000;
    CHECK(err < 160 && err > -160);
}

int main(void)
{
    RUN(the_nominal_rate_stands_until_the_marks_span_200ms);
    RUN(a_clock_5pct_fast_and_5pct_slow_is_measured);
    RUN(a_mark_off_its_line_is_a_gap);
    RUN(marks_not_after_the_newest_are_refused);
    RUN(the_sample_count_wraps);
    return test_summary("vibe_clock");
}
