/**
 * @file
 * @brief The counts of the link's losses and of new faults
 *         (shared/safety/bench_loss.c).
 *
 * The failures this is about: a loss over before the next frame that no count
 * shows; a loss or a fault that lasts and is counted at every step; the
 * panel's start, or a fault that goes, counted as one.
 *
 * A reader once every few steps runs beside it over generated histories: the
 * count it finds moved exactly when a loss lay between its two looks.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "bench_loss.h"

static uint32_t g_rand = 1u;

/** @brief A number from 0 to @p n - 1. */
static unsigned pick(unsigned n)
{
    g_rand = g_rand * 1664525u + 1013904223u;
    return (g_rand >> 16) % n;
}

TEST_CASE(a_loss_and_a_new_fault_count_once)
{
    static const struct {
        bool     up;
        uint16_t bits;
        uint32_t links, faults; /**< the counts after the step */
    } t[] = {
        { false, 0u, 0u, 0u },      /* no link since the start: no loss */
        { true, 0u, 0u, 0u },
        { false, 0u, 1u, 0u },
        { false, 0u, 1u, 0u },      /* it lasts */
        { true, 0u, 1u, 0u },
        { true, 1u, 1u, 1u },
        { true, 1u, 1u, 1u },       /* it stands */
        { true, 3u, 1u, 2u },       /* another beside it */
        { true, 2u, 1u, 2u },       /* one goes */
        { true, 12u, 1u, 3u },      /* two at once: one moment */
        { true, 0u, 1u, 3u },
        { true, 0x8000u, 1u, 4u },
        { false, 0u, 2u, 4u },
    };
    bench_loss_t l;
    memset(&l, 0, sizeof(l));
    for (unsigned i = 0u; i < sizeof(t) / sizeof(t[0]); ++i) {
        bench_loss_step(&l, t[i].up, t[i].bits);
        CHECK_EQ(l.links, t[i].links);
        CHECK_EQ(l.faults, t[i].faults);
    }
}

TEST_CASE(a_slow_reader_misses_no_loss)
{
    bench_loss_t l;
    memset(&l, 0, sizeof(l));
    l.links = l.faults = UINT32_MAX - 20u;      /* over the wrap */
    bool up = false;
    uint16_t bits = 0u;
    for (int look = 0; look < 20000; ++look) {
        const bench_loss_t was = l;
        bool lost = false, fault = false;
        for (unsigned k = 1u + pick(8u); k > 0u; --k) {
            const bool now = pick(6u) != 0u;
            const uint16_t f = (now && pick(4u) == 0u)
                                   ? (uint16_t)(1u << pick(16u)) : 0u;
            lost = lost || (up && !now);
            fault = fault || (f != 0u && f != bits);
            up = now;
            bits = f;
            bench_loss_step(&l, up, bits);
        }
        CHECK_EQ(l.links != was.links, lost);
        CHECK_EQ(l.faults != was.faults, fault);
    }
}

int main(void)
{
    RUN(a_loss_and_a_new_fault_count_once);
    RUN(a_slow_reader_misses_no_loss);
    return test_summary("bench_loss");
}
