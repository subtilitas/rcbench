/**
 * @file
 * @brief The restart of the IOmcu's CAN controller (can_watch.h) on a modelled
 *         MCP2515: CANSTAT, CNF1 to CNF3 and the rules the datasheet gives
 *         them.
 *
 * A reset enters configuration mode and clears the bit timing; the bit timing
 * takes a write in configuration mode only; without a part on the bus every
 * read is the level MISO rests at, 0x00 or 0xFF.
 *
 *
 * CANSTAT carries the interrupt code beside the mode, as the part reports
 * it.
 *
 * Cases: one wrong read, no part at start, a part that appears later, a part that resets
 * or vanishes while running, a part stuck in configuration mode, bus-off,
 * a lost bit timing, a driven output, the limits a millisecond either side
 * and the wrap of the clock.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "can_watch.h"
#include "link_dev.h"
#include "mcp2515.h"

static const uint8_t k_cnf[3] = { 0x00u, 0x9Au, 0x01u };

/** The modelled controller. */
typedef struct {
    bool     fitted;
    uint8_t  idle;          /* what MISO reads with no part: 0x00 or 0xFF */
    uint8_t  mode;
    uint8_t  cnf[3];
    uint8_t  icod;          /* CANSTAT's other bits                       */
    unsigned bad_looks;     /* reads that come back as MISO rests         */
    uint8_t  eflg;          /* TXBO in bus-off: not a mode                */
    bool     mode_stuck;    /* never leaves configuration mode            */
    unsigned looks, resets, configures;
} part_t;

static part_t P;
static can_watch_t W;

static void p_reset_itself(void)
{
    P.mode = MCP2515_MODE_CONFIG;
    memset(P.cnf, 0, sizeof(P.cnf));
    P.eflg = 0u;
}

static void p_look(void *ctx, uint8_t *canstat, uint8_t cnf[3])
{
    (void)ctx;
    ++P.looks;
    const bool bad = P.bad_looks != 0u;
    P.bad_looks -= bad ? 1u : 0u;
    if (!P.fitted || bad) {
        *canstat = P.idle;
        memset(cnf, P.idle, 3u);
        return;
    }
    *canstat = (uint8_t)(P.mode | P.icod);
    memcpy(cnf, P.cnf, 3u);
}

static void p_reset(void *ctx)
{
    (void)ctx;
    ++P.resets;
    if (P.fitted) {
        p_reset_itself();
    }
}

static void p_configure(void *ctx, const uint8_t cnf[3])
{
    (void)ctx;
    ++P.configures;
    if (P.fitted && P.mode == MCP2515_MODE_CONFIG) {
        memcpy(P.cnf, cnf, 3u);
        if (!P.mode_stuck) {
            P.mode = MCP2515_MODE_NORMAL;
        }
    }
}

static const can_watch_ops_t k_ops = { p_look, p_reset, p_configure, NULL };

/** A part set up by the boot, or none. */
static void start(bool fitted, uint32_t now)
{
    memset(&P, 0, sizeof(P));
    P.fitted = fitted;
    if (fitted) {
        P.mode = MCP2515_MODE_NORMAL;
        memcpy(P.cnf, k_cnf, sizeof(P.cnf));
    }
    can_watch_init(&W, &k_ops, k_cnf, fitted, now);
}

/** Steps every ms on a silent bus from @p from for @p ms; the ms at which
 *  the watch first says up, or -1. */
static int32_t run(uint32_t from, uint32_t ms)
{
    for (uint32_t i = 0; i < ms; ++i) {
        if (can_watch_step(&W, 100000u, false, from + i)) {
            return (int32_t)i;
        }
    }
    return -1;
}

TEST_CASE(no_part_at_start_is_tried_once_a_second)
{
    const uint8_t idle[2] = { 0x00u, 0xFFu };
    for (unsigned k = 0; k < 2u; ++k) {
        start(false, 0u);
        P.idle = idle[k];
        CHECK_EQ(run(0u, 1000u), -1);
        CHECK_EQ(P.resets, 0u);         /* the boot's own try was at 0 */
        CHECK_EQ(run(1000u, 60000u), -1);
        /* 1000ms and the 11ms to the check: 60000 / 1011. */
        CHECK_EQ(P.resets, 60u);
        CHECK_EQ(P.configures, 0u);     /* nothing written to nobody */
        CHECK_EQ(W.restarts, 0u);
    }
}

TEST_CASE(a_part_that_appears_later_comes_up)
{
    start(false, 0u);
    CHECK_EQ(run(0u, 5500u), -1);
    P.fitted = true;
    p_reset_itself();
    const int32_t at = run(5500u, 3000u);
    CHECK(at >= 0 && at <= 1013 + 13);
    CHECK_EQ(P.mode, MCP2515_MODE_NORMAL);
    CHECK_EQ(memcmp(P.cnf, k_cnf, 3u), 0);
    CHECK_EQ(W.restarts, 1u);
    /* And stays up: no further reset. */
    const unsigned resets = P.resets;
    for (uint32_t t = 9000u; t < 20000u; ++t) {
        CHECK(can_watch_step(&W, 100000u, false, t));
    }
    CHECK_EQ(P.resets, resets);
}

TEST_CASE(a_part_that_resets_while_running_comes_back)
{
    start(true, 0u);
    /* Ten seconds of frames: not looked at once. */
    uint32_t t = 0u;
    for (; t < 10000u; ++t) {
        CHECK(can_watch_step(&W, t % 50u, false, t));
    }
    CHECK_EQ(P.looks, 0u);
    p_reset_itself();
    int32_t down = -1, up = -1;
    for (uint32_t q = 0u; q < 3000u && up < 0; ++q) {
        const bool is_up = can_watch_step(&W, q, false, t + q);
        if (!is_up && down < 0) {
            down = (int32_t)q;
        }
        if (is_up && down >= 0) {
            up = (int32_t)q;
        }
    }
    /* Found at the silence that switched the outputs off, up 13ms later. */
    CHECK_EQ(down, (int32_t)LINK_DEV_SILENCE_MS);
    CHECK_EQ(up, down + 11 + 2);
    CHECK_EQ(P.resets, 1u);
    CHECK_EQ(P.configures, 1u);
    CHECK_EQ(W.restarts, 1u);
}

TEST_CASE(a_part_that_vanishes_is_found_missing)
{
    /* 0x00 throughout reads as normal mode: the bit timing tells. */
    const uint8_t idle[2] = { 0x00u, 0xFFu };
    for (unsigned k = 0; k < 2u; ++k) {
        start(true, 0u);
        P.fitted = false;
        P.idle = idle[k];
        CHECK(can_watch_step(&W, 199u, false, 5000u));
        CHECK(!can_watch_step(&W, 200u, false, 5001u));
        CHECK_EQ(run(5002u, 10000u), -1);
        CHECK(P.resets <= 11u);
    }
}

TEST_CASE(a_lost_bit_timing_alone_is_a_restart)
{
    for (unsigned i = 0; i < 3u; ++i) {
        start(true, 0u);
        P.cnf[i] ^= 0x01u;
        CHECK(!can_watch_step(&W, 5000u, false, 5000u));
        CHECK(run(5001u, 20u) >= 0);
        CHECK_EQ(memcmp(P.cnf, k_cnf, 3u), 0);
    }
}

TEST_CASE(one_wrong_read_restarts_nothing)
{
    const uint8_t idle[2] = { 0x00u, 0xFFu };
    for (unsigned k = 0; k < 2u; ++k) {
        start(true, 0u);
        P.idle = idle[k];
        P.bad_looks = 1u;
        CHECK(can_watch_step(&W, 5000u, false, 5000u));
        CHECK_EQ(P.looks, 2u);
        CHECK_EQ(P.resets, 0u);
        /* Two in a row are a controller gone. */
        P.bad_looks = 2u;
        CHECK(!can_watch_step(&W, 5000u, false, 6000u));
        CHECK_EQ(P.looks, 4u);
        CHECK_EQ(P.resets, 1u);
    }
}

TEST_CASE(the_interrupt_code_is_not_the_mode)
{
    /* CANSTAT bits 3 to 1 and the two unnamed ones, all set: normal mode
     * still, and configuration mode after a reset. */
    start(false, 0u);
    P.fitted = true;
    p_reset_itself();
    P.icod = (uint8_t)~MCP2515_MODE_MASK;
    CHECK_EQ(run(0u, 2000u), 1013);
    CHECK_EQ(P.resets, 1u);
    for (uint32_t t = 3000u; t < 10000u; ++t) {
        CHECK(can_watch_step(&W, 5000u, false, t));
    }
    CHECK_EQ(P.resets, 1u);
}

TEST_CASE(bus_off_is_left_to_the_controller)
{
    start(true, 0u);
    P.eflg = MCP2515_EFLG_TXBO;
    for (uint32_t t = 0u; t < 60000u; ++t) {
        CHECK(can_watch_step(&W, t, false, t));
    }
    CHECK_EQ(P.resets, 0u);
    CHECK_EQ(P.eflg, MCP2515_EFLG_TXBO);
    /* One look a second, no more. */
    CHECK_EQ(P.looks, 59u);
}

TEST_CASE(a_part_stuck_in_configuration_mode_is_retried_at_the_same_rate)
{
    start(true, 0u);
    p_reset_itself();
    P.mode_stuck = true;
    CHECK_EQ(run(1000u, 10000u), -1);
    CHECK(P.resets >= 9u && P.resets <= 10u);
    CHECK_EQ(W.restarts, 0u);
    P.mode_stuck = false;
    CHECK(run(11000u, 1100u) >= 0);
}

TEST_CASE(nothing_is_called_while_an_output_is_driven)
{
    start(true, 0u);
    p_reset_itself();
    for (uint32_t t = 0u; t < 5000u; ++t) {
        CHECK(can_watch_step(&W, 5000u, true, t));
    }
    CHECK_EQ(P.looks + P.resets + P.configures, 0u);
    /* In every state of a restart as well. */
    CHECK(!can_watch_step(&W, 5000u, false, 5000u));
    CHECK_EQ(W.state, CAN_WATCH_RESET);
    CHECK(!can_watch_step(&W, 5000u, true, 6000u));
    CHECK_EQ(P.configures, 0u);
    CHECK(!can_watch_step(&W, 5000u, false, 6001u));
    CHECK_EQ(W.state, CAN_WATCH_MODE);
    CHECK(!can_watch_step(&W, 5000u, true, 7000u));
    CHECK(can_watch_step(&W, 5000u, false, 7001u));
}

TEST_CASE(the_settling_times_are_full_ones)
{
    start(true, 0u);
    p_reset_itself();
    CHECK(!can_watch_step(&W, 5000u, false, 5000u));
    CHECK(!can_watch_step(&W, 5000u, false, 5010u));
    CHECK_EQ(P.configures, 0u);
    CHECK(!can_watch_step(&W, 5000u, false, 5011u));
    CHECK_EQ(P.configures, 1u);
    CHECK(!can_watch_step(&W, 5000u, false, 5012u));
    CHECK(can_watch_step(&W, 5000u, false, 5013u));
}

TEST_CASE(the_clock_may_wrap)
{
    const uint32_t t0 = 0xFFFFFFFFu - 500u;
    start(false, t0);
    P.fitted = true;
    p_reset_itself();
    CHECK_EQ(run(t0, 2000u), 1013);
    CHECK_EQ(P.resets, 1u);
}

int main(void)
{
    RUN(no_part_at_start_is_tried_once_a_second);
    RUN(a_part_that_appears_later_comes_up);
    RUN(a_part_that_resets_while_running_comes_back);
    RUN(a_part_that_vanishes_is_found_missing);
    RUN(a_lost_bit_timing_alone_is_a_restart);
    RUN(one_wrong_read_restarts_nothing);
    RUN(the_interrupt_code_is_not_the_mode);
    RUN(bus_off_is_left_to_the_controller);
    RUN(a_part_stuck_in_configuration_mode_is_retried_at_the_same_rate);
    RUN(nothing_is_called_while_an_output_is_driven);
    RUN(the_settling_times_are_full_ones);
    RUN(the_clock_may_wrap);
    return test_summary("can_watch");
}
