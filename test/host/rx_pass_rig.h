/**
 * @file
 * @brief The fixture of the pass-through suites (test_rx_pass.c and the
 *         test_rx_pass_*.c suites): a bank with 4 PWM slots on the rbmod
 *         carrier's outputs, the pass-through on it, the clock, and frames of
 *         S.BUS and SUMD fed to the listener byte by byte at the character
 *         times of their lines.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <string.h>

#include "greatest.h"

#include "link_msg.h"
#include "link_pages_rx.h"
#include "outputs.h"
#include "rx_pass.h"
#include "rx_pass_tap.h"
#include "sbus.h"
#include "sumd.h"

#define RIG_MAY_GO_UNUSED __attribute__((unused))

static outputs_t g_o;
static rx_pass_t g_p;
static uint32_t  g_ms;      /* the clock, ms, wrapping */
static uint32_t  g_us;      /* the line's 1us timer, wrapping */
static bool      g_line;    /* RX_CTL is RUN */
static uint8_t   g_bus;     /* the bus RX_CTL opened */

/* The PWM outputs J2-1 to J2-4: GPIO 2, 4, 5 and 1, bank channels 0 to 3. */
static const uint8_t k_pins[4] = { 2u, 4u, 5u, 1u };

static RIG_MAY_GO_UNUSED void fresh_at(uint32_t ms)
{
    g_ms = ms;
    g_us = ms * 1000u;
    g_line = true;
    g_bus = (uint8_t)RXBUS_SBUS;
    outputs_init(&g_o, g_ms);
    for (unsigned k = 0u; k < 4u; ++k) {
        const out_slot_t s = { .driver = OUT_DRIVER_PWM,
                               .first_channel = (uint8_t)k, .channels = 1u,
                               .pin = k_pins[k], .rate_hz = 50u };

        CHECK(outputs_configure(&g_o, (uint8_t)k, &s));
    }
    rx_pass_init(&g_p, &g_o);
}

static RIG_MAY_GO_UNUSED void fresh(void)
{
    fresh_at(100000u);
}

static RIG_MAY_GO_UNUSED rx_pass_ctx_t ctx(void)
{
    const rx_pass_ctx_t c = { .armed = outputs_armed_roles(&g_o) != 0u,
                              .line_run = g_line, .bus = g_bus };

    return c;
}

/* A write of registers @p off to @p off + n - 1. */
static RIG_MAY_GO_UNUSED uint8_t wr(uint8_t off, uint8_t n, const uint16_t *in)
{
    const rx_pass_ctx_t c = ctx();

    return rx_pass_write(&g_p, off, n, in, &c, g_ms);
}

static RIG_MAY_GO_UNUSED uint8_t set_enable(uint16_t v)
{
    return wr((uint8_t)LINK_RP_ENABLE, 1u, &v);
}

static RIG_MAY_GO_UNUSED uint8_t set_map(unsigned k, uint16_t v)
{
    return wr((uint8_t)(LINK_RP_MAP + k), 1u, &v);
}

/* MAP registers of channels 0 to 3: receiver channels 1 to 4. */
static RIG_MAY_GO_UNUSED void map_1_to_4(void)
{
    for (unsigned k = 0u; k < 4u; ++k) {
        CHECK_EQ(set_map(k, (uint16_t)(k + 1u)), 0u);
    }
}

static RIG_MAY_GO_UNUSED uint16_t reg(unsigned r)
{
    uint16_t v = 0xDEADu;

    rx_pass_read(&g_p, (uint8_t)r, 1u, &v, g_ms);
    return v;
}

/* Milliseconds of the main loop: the pass-through, then the bank. */
static RIG_MAY_GO_UNUSED void tick(unsigned ms)
{
    for (unsigned i = 0u; i < ms; ++i) {
        ++g_ms;
        g_us += 1000u;
        rx_pass_step(&g_p, g_line, g_ms);
        outputs_step(&g_o, g_ms);
    }
}

static RIG_MAY_GO_UNUSED void arm(void)
{
    outputs_arm_roles(&g_o, OUT_ROLE_BIT(OUT_ROLE_SURFACE), g_ms);
}

static RIG_MAY_GO_UNUSED void tap_byte(uint8_t b, uint8_t flags)
{
    const rxu_ev_t ev = { .stamp_us = g_us, .byte = b, .flags = flags };

    rx_pass_tap(&g_p, &ev, g_ms);
}

/* The bytes of a frame, @p char_us apart on the line. */
static RIG_MAY_GO_UNUSED void tap_bytes(const uint8_t *b, size_t n,
                                         uint32_t char_us)
{
    for (size_t i = 0u; i < n; ++i) {
        tap_byte(b[i], 0u);
        g_us += char_us;
    }
}

/* S.BUS: the 16 channels in us, the flags as the frame carries them. */
static RIG_MAY_GO_UNUSED size_t sbus_bytes(const uint16_t *us, bool failsafe,
                                            bool lost, uint8_t *out)
{
    sbus_frame_t f;

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0u; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = sbus_from_us(SBUS_SCALE_FUTABA, us[i]);
    }
    f.failsafe = failsafe;
    f.frame_lost = lost;
    CHECK(sbus_encode(&f, out));
    return SBUS_FRAME_BYTES;
}

/* SUMD: @p n channels in us. */
static RIG_MAY_GO_UNUSED size_t sumd_bytes(const uint16_t *us, unsigned n,
                                            bool failsafe, uint8_t *out)
{
    sumd_frame_t f;

    memset(&f, 0, sizeof(f));
    f.n = (uint8_t)n;
    for (unsigned i = 0u; i < n; ++i) {
        f.value[i] = sumd_from_us(us[i]);
    }
    f.failsafe = failsafe;
    return sumd_encode(&f, out, SUMD_FRAME_MAX);
}

/* One S.BUS frame in the pass the clock is at, then 7ms of the main loop. */
static RIG_MAY_GO_UNUSED void sbus_frame(const uint16_t *us, bool failsafe,
                                          bool lost)
{
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    tap_bytes(b, sbus_bytes(us, failsafe, lost, b), 120u);
    tick(7u);
}

static RIG_MAY_GO_UNUSED void sumd_frame(const uint16_t *us, unsigned n,
                                          bool failsafe)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };

    tap_bytes(b, sumd_bytes(us, n, failsafe, b), 87u);
    tick(10u);
}

static RIG_MAY_GO_UNUSED void all_us(uint16_t *us, uint16_t v)
{
    for (unsigned i = 0u; i < 16u; ++i) {
        us[i] = v;
    }
}

/* Enables the pass-through on S.BUS with channels 1 to 4 mapped 1:1 and the
 * bank ARMED for the surfaces, as the pages leave it before frames come. */
static RIG_MAY_GO_UNUSED void running_sbus(void)
{
    fresh();
    map_1_to_4();
    CHECK_EQ(set_enable(1u), 0u);
    arm();
}

/* Three good frames of @p v on every channel: LIVE. */
static RIG_MAY_GO_UNUSED void go_live(uint16_t v)
{
    uint16_t us[16];

    all_us(us, v);
    for (unsigned i = 0u; i < RX_PASS_RESUME_FRAMES; ++i) {
        sbus_frame(us, false, false);
    }
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_LIVE);
}
