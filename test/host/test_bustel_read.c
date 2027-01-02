/**
 * @file
 * @brief The readings of a telemetry sensor (shared/outputs/bustel_read.c):
 *        pairs, ages, and the intervals of the last 5s.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"
#include "link_pages_bustel.h"

#include "bustel_read.h"

static bustel_read_t r;
static uint16_t reg[LINK_BTD_COUNT];

static void both(uint32_t t)
{
    bustel_read_volt(&r, 2400u, t);
    bustel_read_curr(&r, -7, t);
}

TEST_CASE(a_reading_is_both_values_and_one_alone_is_none)
{
    bustel_read_init(&r, 100u);
    bustel_read_volt(&r, 2400u, 110u);
    bustel_read_volt(&r, 2401u, 120u);
    bustel_read_regs(&r, 125u, reg);
    CHECK_EQ(reg[LINK_BTD_SEQ], 0u);
    CHECK_EQ(reg[LINK_BTD_FLAGS], LINK_BTD_F_VOLT);
    CHECK_EQ(reg[LINK_BTD_VOLT], 2401u);
    CHECK_EQ(reg[LINK_BTD_V_AGE], 5u);
    CHECK_EQ(reg[LINK_BTD_A_AGE], 65535u);
    bustel_read_curr(&r, -7, 130u);
    bustel_read_regs(&r, 130u, reg);
    CHECK_EQ(reg[LINK_BTD_SEQ], 1u);
    CHECK_EQ((int16_t)reg[LINK_BTD_CURR], -7);
    CHECK_EQ(reg[LINK_BTD_IV_N], 0u);       /* one reading has no interval */
    CHECK_EQ(reg[LINK_BTD_IV_MIN], 0u);
    CHECK_EQ(reg[LINK_BTD_IV_MAX], 0u);
    bustel_read_curr(&r, -8, 140u);
    bustel_read_regs(&r, 140u, reg);
    CHECK_EQ(reg[LINK_BTD_SEQ], 1u);        /* no new voltage */
}

TEST_CASE(shortest_mean_and_longest_and_the_silence_under_way)
{
    bustel_read_init(&r, 0u);
    both(10u);
    both(30u);
    both(100u);
    both(131u);
    bustel_read_regs(&r, 131u, reg);
    CHECK_EQ(reg[LINK_BTD_IV_N], 3u);
    CHECK_EQ(reg[LINK_BTD_IV_MIN], 20u);
    CHECK_EQ(reg[LINK_BTD_IV_MEAN], 40u);   /* 121 / 3 */
    CHECK_EQ(reg[LINK_BTD_IV_MAX], 70u);
    bustel_read_regs(&r, 201u, reg);
    CHECK_EQ(reg[LINK_BTD_IV_MAX], 70u);
    bustel_read_regs(&r, 202u, reg);
    CHECK_EQ(reg[LINK_BTD_IV_MAX], 71u);
}

TEST_CASE(an_interval_leaves_the_figures_after_5s)
{
    bustel_read_init(&r, 0u);
    both(0u);
    both(250u);                             /* the long one */
    for (uint32_t t = 260u; t < 5000u; t += 10u) {
        both(t);
    }
    bustel_read_step(&r, 4999u);
    bustel_read_regs(&r, 4999u, reg);
    CHECK_EQ(reg[LINK_BTD_IV_MAX], 250u);
    both(5000u);
    bustel_read_regs(&r, 5000u, reg);
    CHECK_EQ(reg[LINK_BTD_IV_MAX], 10u);
    CHECK_EQ(reg[LINK_BTD_IV_MIN], 10u);
    CHECK_EQ(reg[LINK_BTD_IV_N], 401u);
}

TEST_CASE(a_gap_longer_than_the_ring_empties_it)
{
    for (uint32_t gap = 4990u; gap <= 20000u; gap += 5003u) {
        bustel_read_init(&r, 0u);
        both(5u);
        both(15u);
        bustel_read_step(&r, 15u + gap);
        bustel_read_regs(&r, 15u + gap, reg);
        CHECK_EQ(reg[LINK_BTD_FLAGS], 0u);
        if (gap >= 5000u) {
            CHECK_EQ(reg[LINK_BTD_IV_N], 0u);
            CHECK_EQ(reg[LINK_BTD_IV_MAX], 0u);
        }
        both(16u + gap);
        bustel_read_regs(&r, 16u + gap, reg);
        CHECK_EQ(reg[LINK_BTD_SEQ], 3u);
        CHECK_EQ(reg[LINK_BTD_IV_N], gap >= 5000u ? 0u : 1u);
    }
}

TEST_CASE(a_value_is_measured_at_300ms_and_unknown_at_301ms)
{
    for (unsigned step = 0u; step < 2u; ++step) {
        bustel_read_init(&r, 0xFFFFFFF0u);
        both(0xFFFFFFF8u);                  /* the clock wraps behind it */
        for (uint32_t age = 299u; age <= 302u; ++age) {
            if (step != 0u) {
                bustel_read_step(&r, 0xFFFFFFF8u + age);
            }
            bustel_read_regs(&r, 0xFFFFFFF8u + age, reg);
            CHECK_EQ(reg[LINK_BTD_FLAGS],
                     age <= 300u ? LINK_BTD_F_VOLT | LINK_BTD_F_CURR : 0u);
            CHECK_EQ(reg[LINK_BTD_V_AGE], age <= 300u ? age : 65535u);
            CHECK_EQ(reg[LINK_BTD_VOLT], age <= 300u ? 2400u : 0u);
        }
    }
    /* Half the pair from before a silence makes no reading with a new one. */
    bustel_read_init(&r, 0u);
    bustel_read_volt(&r, 1u, 10u);
    bustel_read_curr(&r, 1, 311u);
    bustel_read_regs(&r, 311u, reg);
    CHECK_EQ(reg[LINK_BTD_SEQ], 0u);
}

int main(void)
{
    RUN(a_reading_is_both_values_and_one_alone_is_none);
    RUN(shortest_mean_and_longest_and_the_silence_under_way);
    RUN(an_interval_leaves_the_figures_after_5s);
    RUN(a_gap_longer_than_the_ring_empties_it);
    RUN(a_value_is_measured_at_300ms_and_unknown_at_301ms);
    return test_summary("bustel_read");
}
