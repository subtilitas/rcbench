/**
 * @file test_rpbb_hwseq.c
 * @brief DMA ring arithmetic of the rpbb hardware layer
 *        (firmware/rpbb/core/rpbb_hwseq.c).
 *
 * Under test: the ADC slot table (rates per channel, every channel of the
 * board present, IL at both halves of each tick); a simulated DMA that
 * writes one ring entry per wrap and a tick every 4 wraps, starting one
 * wrap after the group: every tick takes 4 complete entries and each
 * channel's code arrives, across 1,000 ticks and the ring wrap; a late
 * tick (5 to 8 entries waiting) counted and its entries taken in order;
 * a stopped ADC, an overrun and an error bit each mark the sequence lost
 * until it is started again; the compare ring half for each read index.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "rpbb_hwseq.h"

TEST_CASE(slot_table_rates)
{
    unsigned n[RPBB_AIN_COUNT] = {0};
    for (unsigned i = 0; i < RPBB_ADC_RING; ++i) {
        CHECK(rpbb_adc_slots[i] < RPBB_AIN_COUNT);
        ++n[rpbb_adc_slots[i]];
    }
    CHECK_EQ(n[RPBB_AIN_ISNS1], 4); /* every 4 wraps */
    CHECK_EQ(n[RPBB_AIN_ISNS2], 4);
    CHECK_EQ(n[RPBB_AIN_VOUT1], 2); /* every 8 wraps */
    CHECK_EQ(n[RPBB_AIN_VOUT2], 2);
    CHECK_EQ(n[RPBB_AIN_VIN], 2);
    CHECK_EQ(n[RPBB_AIN_NTC1], 1);  /* every 16 wraps */
    CHECK_EQ(n[RPBB_AIN_NTC2], 1);
    /* the AINSEL values of the board (rpbb_pins.h); ADC2 is GPIO42, the
     * digital input TRIP_V2, and never converted */
    CHECK_EQ(RPBB_AIN_VIN, 0);
    CHECK_EQ(RPBB_AIN_VOUT1, 1);
    CHECK_EQ(RPBB_AIN_ISNS1, 3);
    CHECK_EQ(RPBB_AIN_ISNS2, 4);
    CHECK_EQ(RPBB_AIN_VOUT2, 5);
    CHECK_EQ(RPBB_AIN_NTC1, 6);
    CHECK_EQ(RPBB_AIN_NTC2, 7);
    CHECK_EQ(n[2], 0);
    /* each tick's 4 entries hold IL1 and IL2 */
    for (unsigned t = 0; t < RPBB_ADC_RING / 4u; ++t) {
        unsigned il1 = 0, il2 = 0;
        for (unsigned i = 0; i < 4; ++i) {
            il1 += rpbb_adc_slots[4 * t + i] == RPBB_AIN_ISNS1;
            il2 += rpbb_adc_slots[4 * t + i] == RPBB_AIN_ISNS2;
        }
        CHECK_EQ(il1, 1);
        CHECK_EQ(il2, 1);
    }
    /* the outer loop (every 2nd tick) sees VOUT1 and VOUT2 each 2 ticks */
    CHECK(rpbb_adc_slots[2] == RPBB_AIN_VOUT1 &&
          rpbb_adc_slots[6] == RPBB_AIN_VOUT2);
}

/** @brief A simulated ADC with its two DMA channels. */
typedef struct {
    uint16_t ring[RPBB_ADC_RING]; /**< result ring */
    unsigned written;             /**< conversions completed */
} sim_t;

/** @brief Code a conversion of entry @p n gives: channel and count. */
static uint16_t code_of(unsigned n)
{
    return (uint16_t)((rpbb_adc_slots[n % RPBB_ADC_RING] << 8) | (n & 0xFFu));
}

/** @brief Complete @p k conversions. */
static void convert(sim_t *s, unsigned k)
{
    for (unsigned i = 0; i < k; ++i) {
        s->ring[s->written % RPBB_ADC_RING] = code_of(s->written);
        ++s->written;
    }
}

TEST_CASE(every_tick_takes_four_complete_entries)
{
    sim_t sim;
    memset(&sim, 0, sizeof sim);
    rpbb_adcseq_t rd;
    rpbb_adcseq_init(&rd);
    rpbb_adc_codes_t codes;
    memset(&codes, 0, sizeof codes);
    /* tick 0 at wrap 1: the conversion of wrap 1 runs, none complete */
    CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring, &codes));
    CHECK_EQ(codes.fresh, 0);
    for (unsigned t = 1; t <= 1000; ++t) {
        convert(&sim, 4);
        CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                               &codes));
        const unsigned first = sim.written - 4;
        for (unsigned i = 0; i < 4; ++i) {
            const unsigned n = first + i;
            const uint8_t ch = rpbb_adc_slots[n % RPBB_ADC_RING];
            CHECK(codes.fresh & (1u << ch));
            CHECK_EQ(codes.code[ch], code_of(n) & 0x0FFFu);
        }
    }
    CHECK_EQ(rd.late, 0);
    CHECK(!rd.lost);
}

TEST_CASE(a_late_tick_is_counted_and_keeps_the_order)
{
    sim_t sim;
    memset(&sim, 0, sizeof sim);
    rpbb_adcseq_t rd;
    rpbb_adcseq_init(&rd);
    rpbb_adc_codes_t codes;
    CHECK(rpbb_adcseq_take(&rd, 0, sim.ring, &codes));
    for (unsigned extra = 1; extra <= 4; ++extra) {
        /* the tick comes late: extra conversions of the next group done */
        convert(&sim, 4 + extra);
        CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                               &codes));
        const unsigned n = sim.written - extra - 1u; /* last entry taken */
        const uint8_t ch = rpbb_adc_slots[n % RPBB_ADC_RING];
        CHECK_EQ(codes.code[ch], code_of(n) & 0x0FFFu);
        CHECK_EQ(rd.late, extra);
        /* the next tick on time takes the rest of that group and catches up */
        convert(&sim, 4u - extra);
        CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                               &codes));
        CHECK_EQ(rd.late, extra);
    }
    CHECK(!rd.lost);
}

TEST_CASE(stop_overrun_and_error_lose_the_sequence)
{
    for (unsigned c = 0; c < 4; ++c) {
        sim_t sim;
        memset(&sim, 0, sizeof sim);
        rpbb_adcseq_t rd;
        rpbb_adcseq_init(&rd);
        rpbb_adc_codes_t codes;
        CHECK(rpbb_adcseq_take(&rd, 0, sim.ring, &codes));
        convert(&sim, 4);
        CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                               &codes));
        if (c == 0) {
            convert(&sim, 3); /* ADC stopped before the 4th */
        } else if (c == 1) {
            convert(&sim, 9); /* 9 waiting: overrun */
        } else if (c == 2) {
            convert(&sim, 4);
            sim.ring[(sim.written - 2) % RPBB_ADC_RING] |= RPBB_ADC_ERR_BIT;
        } else {
            /* the good boundaries: exactly 4, then exactly 8 */
            convert(&sim, 4);
            CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                                   &codes));
            convert(&sim, 8);
            CHECK(rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                                   &codes));
            CHECK(!rd.lost);
            continue;
        }
        CHECK(!rpbb_adcseq_take(&rd, sim.written % RPBB_ADC_RING, sim.ring,
                                &codes));
        CHECK(rd.lost);
        CHECK_EQ(codes.fresh, 0);
        /* lost stays lost, also when the entries line up again */
        convert(&sim, 16);
        CHECK(!rpbb_adcseq_take(&rd, (rd.next + 4u) % RPBB_ADC_RING, sim.ring,
                                &codes));
        /* a new start clears it */
        rpbb_adcseq_init(&rd);
        CHECK(!rd.lost);
        CHECK_EQ(rd.next, 0);
    }
}

TEST_CASE(compare_ring_half_to_fill)
{
    bool late = true;
    CHECK_EQ(rpbb_cc_fill_start(0, &late), 4);
    CHECK(!late);
    CHECK_EQ(rpbb_cc_fill_start(4, &late), 0);
    CHECK(!late);
    for (unsigned r = 1; r < 4; ++r) {
        CHECK_EQ(rpbb_cc_fill_start(r, &late), 4);
        CHECK(late);
        CHECK_EQ(rpbb_cc_fill_start(r + 4, &late), 0);
        CHECK(late);
    }
    /* the index is taken modulo the ring */
    CHECK_EQ(rpbb_cc_fill_start(8, &late), 4);
    CHECK(!late);
}

int main(void)
{
    RUN(slot_table_rates);
    RUN(every_tick_takes_four_complete_entries);
    RUN(a_late_tick_is_counted_and_keeps_the_order);
    RUN(stop_overrun_and_error_lose_the_sequence);
    RUN(compare_ring_half_to_fill);
    return test_summary("rpbb_hwseq");
}
