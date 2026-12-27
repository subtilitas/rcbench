/**
 * @file
 * @brief A channel a receiver feeds takes its command from the receiver's
 *         frames alone: the SERVO page's HOLD, its sweeps, the bench's own
 *         commands and the role writer leave it as it is.
 *
 * The last case drives random SERVO page writes, bench commands, receiver
 * frames and map changes and checks, after every step, that no fed channel's
 * command moved except by a frame or by joining the map.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "link_pages_servo.h"
#include "rx_pass_rig.h"
#include "servo_page.h"

static servo_page_t g_sv;

static uint8_t sv(uint8_t off, uint8_t n, const uint16_t *r)
{
    return servo_page_write(&g_sv, off, n, r, &g_o, g_ms);
}

static void sv_fresh(void)
{
    fresh();
    servo_page_init(&g_sv);
    CHECK(servo_page_target(&g_sv, &g_o, 0u, 4u));
}

/* Milliseconds of the loop: the pass-through, the SERVO page, the bank. */
static void loop(unsigned ms)
{
    for (unsigned i = 0u; i < ms; ++i) {
        ++g_ms;
        g_us += 1000u;
        rx_pass_step(&g_p, g_line, g_ms);
        (void)servo_page_step(&g_sv, &g_o, g_ms);
        outputs_step(&g_o, g_ms);
    }
}

TEST_CASE(hold_leaves_a_fed_channel_mid_slew_at_the_receivers_command)
{
    uint16_t us[16];
    const uint16_t hold = LINK_SV_HOLD;

    sv_fresh();
    CHECK(outputs_set_slew(&g_o, 0u, 500u));
    CHECK(outputs_set_slew(&g_o, 1u, 500u));
    CHECK_EQ(set_map(0u, 1u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    all_us(us, 1900u);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(outputs_command(&g_o, 0u), 900u);
    CHECK(outputs_actual(&g_o, 0u) < 900u);        /* mid slew */
    CHECK(outputs_actual(&g_o, 0u) > OUT_SPAN / 2u);
    CHECK_EQ(sv(LINK_SV_SWEEP, 1u, &hold), 0u);
    CHECK_EQ(outputs_command(&g_o, 0u), 900u);
    /* The unfed surface is held where it got to, as before. */
    CHECK_EQ(outputs_command(&g_o, 1u), outputs_actual(&g_o, 1u));
    loop(20u);
    CHECK_EQ(outputs_command(&g_o, 0u), 900u);
}

TEST_CASE(a_sweep_and_the_bench_do_not_move_a_fed_channel)
{
    const uint16_t curve[4] = { 2u, 1000u, 400u, 0u };
    uint16_t us[16];

    sv_fresh();
    CHECK_EQ(set_map(1u, 2u), 0u);
    CHECK_EQ(set_enable(1u), 0u);
    arm();
    all_us(us, 1200u);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(sv(LINK_SV_SWEEP, 4u, curve), 0u);
    for (unsigned i = 0u; i < 200u; ++i) {
        loop(5u);
        CHECK_EQ(outputs_command(&g_o, 1u), 200u);
        CHECK(!outputs_set(&g_o, 1u, 700u, g_ms));
    }
}

TEST_CASE(freeze_refuses_a_fed_channel_and_a_channel_out_of_range)
{
    sv_fresh();
    CHECK(outputs_freeze(&g_o, 0u));
    outputs_set_fed(&g_o, 0x0001u, g_ms);
    CHECK(!outputs_freeze(&g_o, 0u));
    CHECK(outputs_freeze(&g_o, 1u));
    CHECK(!outputs_freeze(&g_o, (uint8_t)OUT_MAX_CHANNELS));
    CHECK(!outputs_freeze(NULL, 0u));
}

/* A small deterministic generator. */
static uint32_t g_seed;

static uint32_t rnd(void)
{
    g_seed = g_seed * 1664525u + 1013904223u;
    return g_seed >> 8;
}

static void property_run(uint32_t seed)
{
    uint16_t snap[4];
    uint16_t us[16];

    g_seed = seed;
    sv_fresh();
    CHECK_EQ(set_enable(1u), 0u);
    for (unsigned k = 0u; k < 4u; ++k) {
        snap[k] = outputs_command(&g_o, (uint8_t)k);
    }
    for (unsigned step = 0u; step < 600u; ++step) {
        const unsigned op = rnd() % 9u;
        const uint16_t fed = rx_pass_fed(&g_p);
        bool moved_by_rx = false;

        switch (op) {
        case 0: {
            const uint16_t curve[4] = { (uint16_t)(1u + rnd() % 3u),
                                        (uint16_t)(50u + rnd() % 4950u),
                                        (uint16_t)(rnd() % 501u),
                                        (uint16_t)(rnd() % 5001u) };
            (void)sv(LINK_SV_SWEEP, 4u, curve);
            break;
        }
        case 1: {
            const uint16_t v = LINK_SV_HOLD;
            (void)sv(LINK_SV_SWEEP, 1u, &v);
            break;
        }
        case 2: {
            const uint16_t v = LINK_SV_RESUME;
            (void)sv(LINK_SV_SWEEP, 1u, &v);
            break;
        }
        case 3: {
            const uint16_t v = 0u;
            (void)sv(LINK_SV_SWEEP, 1u, &v);
            break;
        }
        case 4:
            (void)outputs_set(&g_o, (uint8_t)(rnd() % 4u),
                              (uint16_t)(rnd() % (OUT_SPAN + 1u)), g_ms);
            break;
        case 5:
            if (rnd() % 2u != 0u) {
                arm();
            } else {
                outputs_arm_roles(&g_o, 0u, g_ms);
            }
            break;
        case 6: {
            /* A map entry changes: a bank channel joins, leaves or moves. */
            const unsigned k = rnd() % 4u;
            const uint16_t v = (uint16_t)(rnd() % 3u == 0u
                                          ? 0u
                                          : 1u + rnd() % 8u
                                            + ((rnd() & 1u) != 0u
                                                   ? LINK_RP_MAP_REVERSE : 0u));
            (void)set_map(k, (uint16_t)(v & ~0xFE00u));
            moved_by_rx = true;       /* a joining channel goes to rest */
            break;
        }
        case 7:
            for (unsigned i = 0u; i < 16u; ++i) {
                us[i] = (uint16_t)(900u + rnd() % 1300u);
            }
            sbus_frame(us, (rnd() % 8u) == 0u, (rnd() % 8u) == 0u);
            moved_by_rx = true;
            break;
        default:
            loop(1u + rnd() % 12u);
            break;
        }
        if (moved_by_rx) {
            for (unsigned k = 0u; k < 4u; ++k) {
                snap[k] = outputs_command(&g_o, (uint8_t)k);
            }
            continue;
        }
        for (unsigned k = 0u; k < 4u; ++k) {
            if ((fed & (1u << k)) != 0u) {
                CHECK_EQ(outputs_command(&g_o, (uint8_t)k), snap[k]);
            } else {
                snap[k] = outputs_command(&g_o, (uint8_t)k);
            }
        }
    }
}

TEST_CASE(random_servo_bench_receiver_and_map_steps_never_move_a_fed_command)
{
    for (uint32_t seed = 1u; seed <= 40u; ++seed) {
        property_run(seed);
    }
}

int main(void)
{
    RUN(hold_leaves_a_fed_channel_mid_slew_at_the_receivers_command);
    RUN(a_sweep_and_the_bench_do_not_move_a_fed_channel);
    RUN(freeze_refuses_a_fed_channel_and_a_channel_out_of_range);
    RUN(random_servo_bench_receiver_and_map_steps_never_move_a_fed_command);
    return test_summary("rx_pass_servo");
}
