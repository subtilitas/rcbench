/**
 * @file
 * @brief The S.BUS output rendered by shared/outputs/out_render.c, over a fake
 *         of the out_render_hw_*() calls that records every frame it is handed.
 *
 * The fake's S.BUS pin keeps a frame in flight for SBUS_FRAME_US (3000us)
 * and refuses another until it ends.  It has no call that cuts a frame, as
 * the pin driver has none for the renderer: the cases that stop the output
 * check that nothing but the frames themselves reaches the pin.
 *
 * Under test:
 *  - the frame's 16 channels are the slot's channels in order, each through
 *    its endpoints and the FUTABA scale (1024 is 1500us, 0.625us a count): 1000us is 224, 2000us is 1824, the
 *    bank's widest endpoints 400us and 2500us clamp to 0 and 2047; a slot of
 *    fewer than 16 channels sends the rest at 1024; CH17 and CH18 follow the
 *    renderer's flags and the frame-lost and failsafe bits are never set;
 *  - 14000us and 7000us: the frames are on a grid of whole periods, a pass
 *    late by less than half a period moves no later frame, 72 frames in 1s
 *    of 1ms passes at the first period and 143 at the second;
 *  - the 2^32us clock's wrap: frames cross it on the same grid;
 *  - a stall of a period or more costs one frame, not a burst, and the grid
 *    starts again half a period later;
 *  - SAFE sends nothing; ARM sends the first frame in the pass that arms,
 *    also after a pause longer than half the clock; an arm for the throttle
 *    only sends nothing; a disarm, an error (outputs_all_off()) and a stop at
 *    each 100us of a frame send nothing further and cut nothing; a channel
 *    that timed out is sent at its rest and the frames go on;
 *  - a frame the pin refuses is counted as not sent and not tried again before
 *    the next due time; the counts are modulo 65536, read 0 while no S.BUS
 *    slot is bound and restart at a bind;
 *  - a bind the silicon refuses leaves the slot unbound and silent;
 *  - an S.BUS slot bound anew lets every DShot port go first, as PPM does;
 *  - the bank's rules: one S.BUS slot, the rates 71 and 143 only, 1 to 16
 *    channels, a pin or a channel another slot has is refused, and the
 *    OUTPUTS page's checks (rate, one line, throttle role) refuse with
 *    BAD_VALUE.
 *
 * Not tested here: that the pin driver puts the frame on the pad (the
 * test_sbus_pio model) and that a servo takes it (nothing ran on a servo).
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "dshot.h"
#include "link_msg.h"
#include "link_pages_outputs.h"
#include "link_pages_prog.h"
#include "out_render.h"
#include "outputs.h"
#include "outputs_pages.h"
#include "sbus.h"

/* ------------------------------------------------------------ the fake */

/** The calls the fake logs besides the frames. */
typedef enum { EV_BIND, EV_RELEASE, EV_OTHER } ev_kind_t;

typedef struct {
    ev_kind_t    kind;
    uint8_t      pin;
    out_driver_t driver;
} ev_t;

#define LOG_MAX 64u
#define FRAMES_MAX 2048u

static ev_t     g_log[LOG_MAX];
static unsigned g_nlog;
static uint32_t g_us, g_ms;
static uint64_t g_refuse;       /* pins whose bind is refused, bit n for GPn */

/* The frames the S.BUS pin took, and when. */
static uint8_t  g_frame[FRAMES_MAX][SBUS_FRAME_BYTES];
static uint32_t g_at[FRAMES_MAX];
static unsigned g_nframes;
static unsigned g_refused;      /* sends the pin refused */
static uint32_t g_started;      /* when the frame in flight started */
static bool     g_in_flight;    /* a frame was taken */
static bool     g_stuck;        /* the pin refuses every send */

static void log_ev(ev_kind_t k, uint8_t pin, out_driver_t d)
{
    if (g_nlog < LOG_MAX) {
        g_log[g_nlog++] = (ev_t){ k, pin, d };
    }
}

bool out_render_hw_bind(const out_slot_t *s)
{
    log_ev(EV_BIND, s->pin, s->driver);
    return ((g_refuse >> s->pin) & 1u) == 0u;
}

void out_render_hw_release(const out_slot_t *s)
{
    log_ev(EV_RELEASE, s->pin, s->driver);
}

bool out_render_hw_park(uint8_t pin)
{
    log_ev(EV_OTHER, pin, OUT_DRIVER_NONE);
    return true;
}

void out_render_hw_unpark(uint8_t pin)
{
    log_ev(EV_OTHER, pin, OUT_DRIVER_NONE);
}

void out_render_hw_pwm(uint8_t pin, uint16_t pulse_us)
{
    (void)pin;
    (void)pulse_us;
}

bool out_render_hw_pwm_stamped(uint8_t pin, uint16_t pulse_us, uint64_t *at_us)
{
    (void)pin;
    (void)pulse_us;
    *at_us = g_us;
    return true;
}

void out_render_hw_ppm(uint8_t pin, const uint16_t *us, uint8_t n)
{
    (void)pin;
    (void)us;
    (void)n;
}

void out_render_hw_ppm_stop(uint8_t pin) { (void)pin; }

bool out_render_hw_dshot_poll(uint8_t pin, bool edt, dshot_telem_t *t)
{
    (void)pin;
    (void)edt;
    (void)t;
    return false;
}

void out_render_hw_dshot_stop(uint8_t pin) { (void)pin; }

bool out_render_hw_dshot_wake(uint8_t pin)
{
    (void)pin;
    return false;
}

void out_render_hw_dshot_send(uint8_t pin, uint16_t value, bool telemetry)
{
    (void)pin;
    (void)value;
    (void)telemetry;
}

bool out_render_hw_sbus_send(uint8_t pin, const uint8_t *frame)
{
    (void)pin;
    /* The pin holds a frame for SBUS_FRAME_US from its start, as the driver
     * counts it: a difference of two stamps of the 2^32us clock. */
    if (g_stuck
        || (g_in_flight && (uint32_t)(g_us - g_started) < SBUS_FRAME_US)) {
        ++g_refused;
        return false;
    }
    if (g_nframes < FRAMES_MAX) {
        memcpy(g_frame[g_nframes], frame, SBUS_FRAME_BYTES);
        g_at[g_nframes] = g_us;
        ++g_nframes;
    }
    g_started = g_us;
    g_in_flight = true;
    return true;
}

uint32_t out_render_hw_us(void) { return g_us; }

uint32_t out_render_hw_ms(void) { return g_ms; }

/* ---------------------------------------------------------- the helpers */

static out_render_t g_r;
static outputs_t    g_o;
static uint16_t     g_rate[OUT_MAX_SLOTS];

static void fresh_at(uint32_t us)
{
    g_nlog = 0u;
    g_us = us;
    g_ms = 1000u;
    g_refuse = 0u;
    g_nframes = 0u;
    g_refused = 0u;
    g_started = 0u;
    g_in_flight = false;
    g_stuck = false;
    out_render_init(&g_r);
    outputs_init(&g_o, g_ms);
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        g_rate[i] = 50u;
    }
}

static void fresh(void) { fresh_at(1000000u); }

/* An S.BUS slot of @p channels from bank channel @p first, on @p pin at
 * @p rate, bound. */
static void sbus_slot(uint8_t slot, uint8_t first, uint8_t channels,
                      uint8_t pin, uint16_t rate)
{
    const out_slot_t s = { OUT_DRIVER_SBUS, first, channels, pin, rate };
    CHECK(outputs_configure(&g_o, slot, &s));
    g_rate[slot] = rate;
    out_render_apply(&g_r, &g_o, g_rate, 0xFFFFu);
}

/* One pass @p step_us on: the clock, the bank stepped, the pins rendered. */
static void pass_by(uint32_t step_us)
{
    g_us += step_us;
    g_ms += step_us / 1000u;
    outputs_step(&g_o, g_ms);
    out_render_service(&g_r, &g_o);
}

static void pass(void) { pass_by(1000u); }

/* The bank armed, and the pass that follows the arm at the same instant: the
 * loop turns over every 20us, and a pass 1ms after the arm would put the
 * first frame 1ms behind its due time and every later one 1ms off the grid
 * the tests count on. */
static void arm(void)
{
    pass_by(0u);                   /* disarmed: the due time follows the clock */
    outputs_arm(&g_o, true, g_ms);
    pass_by(0u);
}

/* The 16 channels of frame @p i, decoded by the module's own decoder. */
static void decode(unsigned i, sbus_frame_t *out)
{
    sbus_decoder_t d;
    sbus_decoder_reset(&d);
    uint32_t t = 0u;
    bool got = false;
    for (unsigned b = 0; b < SBUS_FRAME_BYTES; ++b) {
        got = sbus_decode_byte(&d, g_frame[i][b], t, out) || got;
        t += SBUS_CHAR_US;
    }
    CHECK(got);
}

/* Passes of 1ms until @p n frames were taken or 2s went by. */
static void run_ms(unsigned ms)
{
    for (unsigned i = 0; i < ms; ++i) {
        pass();
    }
}

/* ----------------------------------------------------------- the cases */

TEST_CASE(a_frame_carries_the_slots_channels_in_order_through_their_endpoints)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    /* Sixteen distinct commands, the first two at the limits. */
    static const uint16_t cmd[16] = { 0u, OUT_SPAN, 500u, 1u, 999u, 250u,
                                      750u, 100u, 900u, 333u, 666u, 10u,
                                      990u, 400u, 600u, 123u };
    for (uint8_t k = 0; k < 16u; ++k) {
        CHECK(outputs_set(&g_o, k, cmd[k], g_ms));
    }
    arm();
    pass();
    CHECK_EQ(g_nframes, 1u);
    sbus_frame_t f;
    decode(0u, &f);
    for (unsigned k = 0; k < 16u; ++k) {
        const uint16_t us = (uint16_t)(1000u + (cmd[k] * 1000u + 500u) / 1000u);
        CHECK_EQ(f.channel[k], sbus_from_us(SBUS_SCALE_FUTABA, us));
    }
    /* The limits: 1000us is 224, 2000us is 1824 in the FUTABA scale. */
    CHECK_EQ(f.channel[0], 224u);
    CHECK_EQ(f.channel[1], 1824u);
    CHECK(!f.ch17 && !f.ch18 && !f.frame_lost && !f.failsafe);
}

TEST_CASE(the_banks_widest_endpoints_clamp_to_the_ends_of_the_raw_range)
{
    fresh();
    sbus_slot(0u, 0u, 2u, 5u, SBUS_RATE_HZ);
    CHECK(outputs_set_endpoints(&g_o, 0u, OUT_FLOOR_US, OUT_CEILING_US));
    CHECK(outputs_set_endpoints(&g_o, 1u, OUT_CEILING_US, OUT_FLOOR_US));
    CHECK(outputs_set(&g_o, 0u, 0u, g_ms));
    CHECK(outputs_set(&g_o, 1u, OUT_SPAN, g_ms));
    arm();
    pass();
    sbus_frame_t f;
    decode(0u, &f);
    /* 400us is below 895us and 2500us above 2144us: the ends of 11 bits. */
    CHECK_EQ(f.channel[0], 0u);
    CHECK_EQ(f.channel[1], 2047u);
    /* The ends of the range that survive as they are: 895us and 2144us. */
    CHECK(outputs_set_endpoints(&g_o, 0u, 895u, 2144u));
    CHECK(outputs_set(&g_o, 0u, OUT_SPAN, g_ms));
    run_ms(20u);
    decode(g_nframes - 1u, &f);
    CHECK_EQ(f.channel[0], sbus_from_us(SBUS_SCALE_FUTABA, 2144u));
}

TEST_CASE(a_slot_of_fewer_channels_sends_the_rest_at_1024)
{
    fresh();
    sbus_slot(0u, 4u, 4u, 5u, SBUS_RATE_HZ);   /* bank channels 4 to 7 */
    for (uint8_t k = 0; k < 4u; ++k) {
        CHECK(outputs_set(&g_o, (uint8_t)(4u + k), (uint16_t)(200u * (k + 1u)),
                          g_ms));
    }
    /* A channel outside the slot is commanded and must not reach the frame. */
    CHECK(outputs_set(&g_o, 3u, OUT_SPAN, g_ms));
    CHECK(outputs_set(&g_o, 8u, OUT_SPAN, g_ms));
    arm();
    pass();
    sbus_frame_t f;
    decode(0u, &f);
    for (unsigned k = 0; k < 4u; ++k) {
        CHECK_EQ(f.channel[k],
                 sbus_from_us(SBUS_SCALE_FUTABA, (uint16_t)(1000u + 200u * (k + 1u))));
    }
    for (unsigned k = 4; k < 16u; ++k) {
        CHECK_EQ(f.channel[k], 1024u);
    }
    CHECK_EQ(sbus_from_us(SBUS_SCALE_FUTABA, 1500u), 1024u);
}

TEST_CASE(the_two_digital_channels_follow_the_flags_and_nothing_else_is_set)
{
    fresh();
    sbus_slot(0u, 0u, 1u, 5u, SBUS_RATE_HZ);
    arm();
    static const struct { uint8_t in, byte; } k[] = {
        { 0u, 0x00u }, { SBUS_FLAG_CH17, 0x01u }, { SBUS_FLAG_CH18, 0x02u },
        { SBUS_FLAG_CH17 | SBUS_FLAG_CH18, 0x03u },
        /* the frame-lost and failsafe bits and the rest are not the page's */
        { SBUS_FLAG_FAILSAFE | SBUS_FLAG_FRAME_LOST, 0x00u },
        { 0xFFu, 0x03u }, { 0xFCu, 0x00u }, { 0u, 0x00u },
    };
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        out_render_sbus_flags(&g_r, k[i].in);
        pass_by(14000u);
        CHECK_EQ(g_frame[g_nframes - 1u][23], k[i].byte);
        CHECK_EQ(g_frame[g_nframes - 1u][0], SBUS_HEADER);
        CHECK_EQ(g_frame[g_nframes - 1u][24], SBUS_FOOTER);
    }
    out_render_sbus_flags(NULL, 3u);
}

TEST_CASE(a_frame_counts_in_the_scale_the_renderer_holds_from_the_next_frame)
{
    /* The bank's 1000us, 1500us and 2000us as each convention counts them
     * (protocols/sbus). */
    static const struct { uint8_t scale; uint16_t cmd; uint16_t raw; } k[] = {
        { SBUS_SCALE_FUTABA, 0u, 224u }, { SBUS_SCALE_FUTABA, 500u, 1024u },
        { SBUS_SCALE_FUTABA, 1000u, 1824u },
        { SBUS_SCALE_FRSKY, 0u, 192u }, { SBUS_SCALE_FRSKY, 500u, 992u },
        { SBUS_SCALE_FRSKY, 1000u, 1792u },
        { SBUS_SCALE_RADIOLINK, 0u, 191u }, { SBUS_SCALE_RADIOLINK, 500u, 1023u },
        { SBUS_SCALE_RADIOLINK, 1000u, 1854u },
    };

    fresh();
    sbus_slot(0u, 0u, 1u, 5u, SBUS_RATE_HZ);
    arm();
    /* Written nothing: FUTABA. */
    CHECK_EQ(g_r.sbus_scale, (uint8_t)SBUS_SCALE_FUTABA);
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        sbus_frame_t f;

        out_render_sbus_scale(&g_r, k[i].scale);
        CHECK(outputs_set(&g_o, 0u, k[i].cmd, g_ms));
        pass_by(14000u);
        decode(g_nframes - 1u, &f);
        CHECK_EQ(f.channel[0], k[i].raw);
        /* The channels the slot does not have rest at 1500us in the scale. */
        CHECK_EQ(f.channel[1], k[i].raw == 0u ? 0u
                                              : sbus_from_us(
                                                    (sbus_scale_t)k[i].scale,
                                                    1500u));
    }
    /* A value past the table selects FUTABA; NULL is ignored. */
    out_render_sbus_scale(&g_r, 2u);
    out_render_sbus_scale(&g_r, 3u);
    CHECK_EQ(g_r.sbus_scale, (uint8_t)SBUS_SCALE_FUTABA);
    out_render_sbus_scale(&g_r, 255u);
    CHECK_EQ(g_r.sbus_scale, (uint8_t)SBUS_SCALE_FUTABA);
    out_render_sbus_scale(NULL, 1u);
    CHECK_EQ(g_r.sbus_scale, (uint8_t)SBUS_SCALE_FUTABA);
}

TEST_CASE(frames_are_14000us_apart_at_rate_71_and_7000us_apart_at_rate_143)
{
    static const struct { uint16_t rate; unsigned period, frames; } k[] = {
        { SBUS_RATE_HZ, 14000u, 72u }, { SBUS_RATE_FAST_HZ, 7000u, 143u },
    };
    for (unsigned i = 0; i < 2u; ++i) {
        fresh();
        sbus_slot(0u, 0u, 16u, 5u, k[i].rate);
        arm();                     /* the first frame, due at once */
        const uint32_t t0 = g_us;
        run_ms(1000u);
        CHECK_EQ(g_nframes, k[i].frames);
        for (unsigned n = 1; n < g_nframes; ++n) {
            CHECK_EQ(g_at[n] - g_at[n - 1u], k[i].period);
        }
        CHECK_EQ(g_at[0], t0);
        CHECK_EQ(out_render_sbus_frames(&g_r), k[i].frames);
        CHECK_EQ(out_render_sbus_not_sent(&g_r), 0u);
    }
}

TEST_CASE(a_pass_late_by_less_than_half_a_period_moves_no_later_frame)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    arm();
    const uint32_t t0 = g_us;
    for (unsigned i = 0; i < 400u; ++i) {
        pass_by(1700u);
    }
    CHECK(g_nframes > 40u);
    for (unsigned n = 0; n < g_nframes; ++n) {
        const uint32_t due = t0 + 14000u * n;
        const uint32_t late = g_at[n] - due;
        if (late >= 1700u) {
            T_FAIL("frame %u is %u us after its due time", n,
                   (unsigned)late);
            return;
        }
    }
}

TEST_CASE(the_grid_runs_across_the_wrap_of_the_microsecond_clock)
{
    for (unsigned k = 0; k < 2u; ++k) {
        const uint16_t rate = (k == 0u) ? SBUS_RATE_HZ : SBUS_RATE_FAST_HZ;
        const uint32_t period = sbus_period_us(rate);
        /* Starts 30ms before the wrap and runs 100ms through it. */
        fresh_at(0u - 30000u);
        g_ms = 1000u;
        sbus_slot(0u, 0u, 16u, 5u, rate);
        arm();
        bool wrapped = false;
        for (unsigned i = 0; i < 130u; ++i) {
            const uint32_t before = g_us;
            pass();
            wrapped = wrapped || g_us < before;
        }
        CHECK(wrapped);
        CHECK(g_nframes >= 100000u / period);
        for (unsigned n = 1; n < g_nframes; ++n) {
            CHECK_EQ(g_at[n] - g_at[n - 1u], period);
        }
    }
}

TEST_CASE(a_stall_of_a_period_or_more_costs_one_frame_and_half_a_period)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    arm();
    run_ms(30u);
    const unsigned before = g_nframes;
    /* 100ms in one pass: the six frames it spans are one frame. */
    pass_by(100000u);
    CHECK_EQ(g_nframes, before + 1u);
    const uint32_t stalled = g_us;
    /* The next one is due half a period after it, then the grid goes on. */
    run_ms(6u);
    CHECK_EQ(g_nframes, before + 1u);
    run_ms(1u);
    CHECK_EQ(g_nframes, before + 2u);
    CHECK_EQ(g_at[g_nframes - 1u] - stalled, 7000u);
    run_ms(14u);
    CHECK_EQ(g_nframes, before + 3u);
    CHECK_EQ(g_at[g_nframes - 1u] - g_at[g_nframes - 2u], 14000u);
    /* A stall of exactly one period is the same. */
    const unsigned n1 = g_nframes;
    pass_by(14000u);
    pass_by(14000u);
    CHECK_EQ(g_nframes, n1 + 2u);
}

TEST_CASE(safe_sends_nothing_and_arm_sends_the_first_frame_in_its_own_pass)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    run_ms(200u);
    CHECK_EQ(g_nframes, 0u);
    CHECK_EQ(g_refused, 0u);
    arm();
    CHECK_EQ(g_nframes, 1u);
    /* Disarmed for more than half the clock: the due time followed it. */
    outputs_arm(&g_o, false, g_ms);
    for (unsigned i = 0; i < 4u; ++i) {
        pass_by(0x30000000u);
    }
    CHECK_EQ(g_nframes, 1u);
    arm();
    CHECK_EQ(g_nframes, 2u);
}

TEST_CASE(an_arm_for_the_throttle_alone_sends_nothing_on_a_surface_slot)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    outputs_arm_roles(&g_o, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), g_ms);
    run_ms(100u);
    CHECK_EQ(g_nframes, 0u);
    outputs_arm_roles(&g_o, OUT_ROLE_BIT(OUT_ROLE_SURFACE), g_ms);
    pass();
    CHECK_EQ(g_nframes, 1u);
}

TEST_CASE(a_stop_at_any_point_of_a_frame_sends_nothing_more_and_cuts_nothing)
{
    /* The frame is on the pin for 3000us; the stop comes every 100us of it
     * and once after it, as a disarm, as the failsafe edge's disarm with an
     * immediate render, and as an arm of no role. */
    for (unsigned how = 0; how < 3u; ++how) {
        for (uint32_t off = 0u; off <= 3200u; off += 100u) {
            fresh();
            sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
            arm();
            CHECK_EQ(g_nframes, 1u);
            const unsigned log0 = g_nlog;
            if (off > 0u) {
                pass_by(off);
            }
            if (how == 0u) {
                outputs_arm(&g_o, false, g_ms);
            } else if (how == 1u) {
                /* The failsafe edge: disarm and render at once, with no
                 * step in between (outputs_off() of the IOmcu). */
                outputs_arm(&g_o, false, g_ms);
                out_render_service(&g_r, &g_o);
            } else {
                outputs_arm_roles(&g_o, 0u, g_ms);
            }
            for (unsigned i = 0; i < 100u; ++i) {
                pass_by(500u);
            }
            if (g_nframes != 1u) {
                T_FAIL("how %u, stop at +%uus: %u frames", how,
                       (unsigned)off, g_nframes);
                return;
            }
            /* Nothing reached the pin but that one frame: no release, no
             * second bind, no park. */
            CHECK_EQ(g_nlog, log0);
            CHECK_EQ(g_refused, 0u);
            CHECK(out_render_bound(&g_r, 0u));
        }
    }
}

TEST_CASE(a_channel_that_timed_out_is_sent_at_its_rest_and_the_frames_go_on)
{
    fresh();
    sbus_slot(0u, 0u, 4u, 5u, SBUS_RATE_HZ);
    CHECK(outputs_set(&g_o, 0u, OUT_SPAN, g_ms));
    arm();
    pass();
    sbus_frame_t f;
    decode(0u, &f);
    CHECK_EQ(f.channel[0], 1824u);
    /* 600ms with no command: past the 500ms silence timeout. */
    pass_by(100u);
    for (unsigned i = 0; i < 600u; ++i) {
        pass();
    }
    const unsigned n = g_nframes;
    CHECK(n > 40u);
    decode(n - 1u, &f);
    CHECK_EQ(f.channel[0], 1024u);
    pass_by(14000u);
    CHECK_EQ(g_nframes, n + 1u);
}

TEST_CASE(a_frame_the_pin_refuses_is_counted_and_not_tried_before_the_next_due)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    g_stuck = true;
    arm();
    CHECK_EQ(g_nframes, 0u);
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);
    CHECK_EQ(out_render_sbus_not_sent(&g_r), 1u);
    /* The pin frees at once: the next try is the next due time, 14ms on. */
    g_stuck = false;
    run_ms(13u);
    CHECK_EQ(g_nframes, 0u);
    pass();
    CHECK_EQ(g_nframes, 1u);
    CHECK_EQ(out_render_sbus_frames(&g_r), 1u);
    CHECK_EQ(out_render_sbus_not_sent(&g_r), 1u);
}

TEST_CASE(a_frame_still_on_the_pin_is_a_skip_and_the_count_wraps_at_65536)
{
    fresh();
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    g_r.sbus_frames = 65535u;
    g_r.sbus_not_sent = 65535u;
    arm();
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);           /* 65535 + 1 */
    /* The pin holds a frame past the next due time: the next due pass finds
     * the frame of 3ms before it still on the pin. */
    g_started = g_us + 12000u;
    run_ms(14u);
    CHECK_EQ(out_render_sbus_not_sent(&g_r), 0u);          /* 65535 + 1 */
    CHECK_EQ(g_nframes, 1u);
}

TEST_CASE(the_counts_read_zero_while_no_slot_is_bound_and_restart_at_a_bind)
{
    fresh();
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);
    CHECK_EQ(out_render_sbus_frames(NULL), 0u);
    CHECK_EQ(out_render_sbus_not_sent(NULL), 0u);
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    arm();
    run_ms(100u);
    CHECK(out_render_sbus_frames(&g_r) > 5u);
    /* The slot cleared: counts 0, and 0 again when a slot is bound anew. */
    const out_slot_t none = { OUT_DRIVER_NONE, 0u, 0u, 0u, 0u };
    CHECK(outputs_configure(&g_o, 0u, &none));
    out_render_apply(&g_r, &g_o, g_rate, 0xFFFFu);
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_FAST_HZ);
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);
    CHECK_EQ(out_render_sbus_not_sent(&g_r), 0u);
    /* A rate that moved is a slot that moved: released and bound anew. */
    pass();
    CHECK(out_render_sbus_frames(&g_r) > 0u);
    const out_slot_t slow = { OUT_DRIVER_SBUS, 0u, 16u, 5u, SBUS_RATE_HZ };
    CHECK(outputs_configure(&g_o, 0u, &slow));
    g_rate[0] = SBUS_RATE_HZ;
    out_render_apply(&g_r, &g_o, g_rate, 0xFFFFu);
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);
}

TEST_CASE(a_bind_the_silicon_refuses_leaves_the_slot_unbound_and_silent)
{
    fresh();
    g_refuse = 1ull << 5;
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    CHECK(!out_render_bound(&g_r, 0u));
    arm();
    run_ms(100u);
    CHECK_EQ(g_nframes, 0u);
    CHECK_EQ(g_refused, 0u);
    CHECK_EQ(out_render_sbus_frames(&g_r), 0u);
    CHECK_EQ(out_render_sbus_not_sent(&g_r), 0u);
}

TEST_CASE(a_slot_bound_on_pio_lets_the_dshot_ports_go_first_and_pwm_does_not)
{
    fresh();
    const uint8_t pin[LINK_PG_PORTS_MAX] = { 9u, 0xFFu, 0xFFu, 0xFFu };
    const uint16_t hz[LINK_PG_PORTS_MAX] = { 600u, 50u, 50u, 50u };
    out_render_ports(&g_r, pin, hz, 0u, 1u, 9u);       /* port 0 on DShot */
    CHECK(g_nlog == 1u && g_log[0].kind == EV_BIND
          && g_log[0].driver == OUT_DRIVER_DSHOT);
    sbus_slot(0u, 0u, 16u, 5u, SBUS_RATE_HZ);
    CHECK_EQ(g_nlog, 3u);
    CHECK(g_log[1].kind == EV_RELEASE && g_log[1].pin == 9u
          && g_log[1].driver == OUT_DRIVER_DSHOT);
    CHECK(g_log[2].kind == EV_BIND && g_log[2].pin == 5u
          && g_log[2].driver == OUT_DRIVER_SBUS);
}

/* ------------------------------------------------------- the bank's rules */

TEST_CASE(the_bank_takes_one_s_bus_slot_at_71_or_143_and_1_to_16_channels)
{
    fresh();
    const out_slot_t ok71 = { OUT_DRIVER_SBUS, 0u, 16u, 5u, 71u };
    const out_slot_t ok143 = { OUT_DRIVER_SBUS, 0u, 1u, 5u, 143u };
    CHECK(outputs_configure(&g_o, 0u, &ok71));
    CHECK(outputs_configure(&g_o, 0u, &ok143));       /* itself again */
    /* Every rate between and around the two is refused. */
    static const uint16_t bad[] = { 0u, 1u, 50u, 70u, 72u, 100u, 142u, 144u,
                                    560u, 1000u, 0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        const out_slot_t s = { OUT_DRIVER_SBUS, 1u, 1u, 6u, bad[i] };
        CHECK(!outputs_configure(&g_o, 1u, &s));
    }
    /* 0 and 17 channels. */
    const out_slot_t zero = { OUT_DRIVER_SBUS, 1u, 0u, 6u, 71u };
    const out_slot_t many = { OUT_DRIVER_SBUS, 0u, 17u, 6u, 71u };
    CHECK(!outputs_configure(&g_o, 1u, &zero));
    CHECK(!outputs_configure(&g_o, 2u, &many));
    /* One line: a second S.BUS slot on another pin and other channels. */
    const out_slot_t second = { OUT_DRIVER_SBUS, 8u, 4u, 6u, 71u };
    CHECK(outputs_configure(&g_o, 0u, &(out_slot_t){ OUT_DRIVER_SBUS, 0u, 4u,
                                                     5u, 71u }));
    CHECK(!outputs_configure(&g_o, 1u, &second));
    /* The same slot may move to another pin and rate. */
    CHECK(outputs_configure(&g_o, 0u, &(out_slot_t){ OUT_DRIVER_SBUS, 0u, 4u,
                                                     7u, 143u }));
}

TEST_CASE(an_s_bus_slot_shares_no_pin_and_no_channel_with_another_slot)
{
    fresh();
    const out_slot_t sb = { OUT_DRIVER_SBUS, 0u, 4u, 5u, 71u };
    CHECK(outputs_configure(&g_o, 0u, &sb));
    /* PWM on the S.BUS pin; a PPM or two-channel PWM slot on a channel of
     * the slot.  A PWM slot of one channel on one is a copy of it
     * (test_sbus_copy). */
    const out_slot_t pwm_pin = { OUT_DRIVER_PWM, 8u, 1u, 5u, 50u };
    const out_slot_t pwm_ch  = { OUT_DRIVER_PWM, 2u, 2u, 6u, 50u };
    CHECK(!outputs_configure(&g_o, 1u, &pwm_pin));
    CHECK(!outputs_configure(&g_o, 1u, &pwm_ch));
    /* PWM beside it on its own pin and channel: the connector is shared. */
    const out_slot_t pwm_ok = { OUT_DRIVER_PWM, 4u, 1u, 6u, 50u };
    CHECK(outputs_configure(&g_o, 1u, &pwm_ok));
    /* And the other way round: S.BUS onto a PWM slot's pin. */
    fresh();
    CHECK(outputs_configure(&g_o, 0u, &pwm_ok));
    const out_slot_t onto = { OUT_DRIVER_SBUS, 0u, 4u, 6u, 71u };
    CHECK(!outputs_configure(&g_o, 1u, &onto));
    /* A pin the build reserves. */
    outputs_reserve_pins(&g_o, 1ull << 5);
    CHECK(!outputs_configure(&g_o, 1u, &sb));
}

/* An OUTPUTS page of 32 registers (slots 1 to 16 at LINK_OS_ALL) with one
 * S.BUS slot in slot @p at. */
static void page_with(uint16_t *slots, unsigned at, uint16_t rate,
                      uint8_t first, uint8_t n, uint16_t pin)
{
    outputs_slots_defaults(slots);
    outputs_slots_defaults(&slots[LINK_OS_COUNT]);
    uint16_t *r = &slots[at * LINK_OS_STRIDE];
    r[LINK_OS_DRIVER]  = LINK_DRIVER_SBUS;
    r[LINK_OS_PIN]     = pin;
    r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(first, n);
    r[LINK_OS_RATE_HZ] = rate;
}

TEST_CASE(the_outputs_page_refuses_a_wrong_rate_and_a_second_line_with_bad_value)
{
    static uint16_t slots[LINK_OS_ALL];
    fresh();
    page_with(slots, 0u, 71u, 0u, 16u, 5u);
    CHECK_EQ(outputs_slots_sbus_check(slots), 0);
    CHECK_EQ(outputs_slots_pulse_check(&g_o, slots, 0u), 0);
    page_with(slots, 3u, 143u, 0u, 1u, 5u);
    CHECK_EQ(outputs_slots_sbus_check(slots), 0);
    static const uint16_t bad[] = { 0u, 1u, 70u, 72u, 142u, 144u, 50u, 560u,
                                    0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        page_with(slots, 0u, bad[i], 0u, 1u, 5u);
        CHECK_EQ(outputs_slots_sbus_check(slots), LINK_NACK_BAD_VALUE);
        CHECK_EQ(outputs_slots_pulse_check(&g_o, slots, 0u),
                 LINK_NACK_BAD_VALUE);
    }
    /* A second S.BUS slot, on either page. */
    page_with(slots, 0u, 71u, 0u, 4u, 5u);
    uint16_t *r = &slots[(size_t)(LINK_OUT_SLOTS + 2u) * LINK_OS_STRIDE];
    r[LINK_OS_DRIVER]  = LINK_DRIVER_SBUS;
    r[LINK_OS_PIN]     = 6u;
    r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(8u, 2u);
    r[LINK_OS_RATE_HZ] = 71u;
    CHECK_EQ(outputs_slots_sbus_check(slots), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_slots_pulse_check(&g_o, slots, 0u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_slots_sbus_check(NULL), LINK_NACK_BAD_VALUE);
}

TEST_CASE(a_channel_of_an_s_bus_slot_cannot_be_a_throttle)
{
    static uint16_t slots[LINK_OS_ALL];
    static uint16_t cc[LINK_CC_ALL];
    fresh();
    page_with(slots, 0u, 71u, 2u, 4u, 5u);          /* bank channels 2 to 5 */
    outputs_chan_cfg_defaults(cc);
    outputs_chan_cfg_defaults(&cc[LINK_CC_COUNT]);
    /* All surfaces: fine, through both entry points. */
    CHECK_EQ(outputs_slots_pulse_check(&g_o, slots, 0u), 0);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&g_o, cc, slots, 0u), 0);
    /* A throttle inside the slot's channels, each position of the run. */
    for (unsigned c = 2u; c < 6u; ++c) {
        outputs_chan_cfg_defaults(cc);
        cc[c * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
        CHECK_EQ(outputs_chan_cfg_pulse_check(&g_o, cc, slots, 0u),
                 LINK_NACK_BAD_VALUE);
    }
    /* A throttle just outside the run does not matter. */
    outputs_chan_cfg_defaults(cc);
    cc[1u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    cc[6u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    CHECK_EQ(outputs_chan_cfg_pulse_check(&g_o, cc, slots, 0u), 0);
    /* The slot in force and then the role written: judged on the bank. */
    out_slot_t s = { OUT_DRIVER_SBUS, 2u, 4u, 5u, 71u };
    CHECK(outputs_configure(&g_o, 0u, &s));
    outputs_chan_cfg_defaults(cc);
    cc[3u * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    CHECK_EQ(outputs_chan_cfg_pulse_check(&g_o, cc, NULL, 0u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_pulse_check(&g_o, 0u, 0u, 0u), 0);
    CHECK(outputs_set_role(&g_o, 3u, OUT_ROLE_THROTTLE));
    CHECK_EQ(outputs_pulse_check(&g_o, 0u, 0u, 0u), LINK_NACK_BAD_VALUE);
}

TEST_CASE(a_run_past_channel_16_and_unknown_drivers_are_refused_on_the_page)
{
    static uint16_t slots[LINK_OS_ALL];
    outputs_slots_defaults(slots);
    uint16_t in[LINK_OS_STRIDE] = {
        [LINK_OS_DRIVER]  = LINK_DRIVER_SBUS,
        [LINK_OS_PIN]     = 5u,
        [LINK_OS_RANGE]   = LINK_OS_RANGE_OF(1u, 16u),
        [LINK_OS_RATE_HZ] = 71u,
    };
    CHECK_EQ(outputs_slots_write(slots, 0u, LINK_OS_STRIDE, in),
             LINK_NACK_BAD_VALUE);
    in[LINK_OS_RANGE] = LINK_OS_RANGE_OF(0u, 16u);
    CHECK_EQ(outputs_slots_write(slots, 0u, LINK_OS_STRIDE, in), 0);
    in[LINK_OS_DRIVER] = 6u;                 /* the next number, not known */
    CHECK_EQ(outputs_slots_write(slots, 0u, LINK_OS_STRIDE, in),
             LINK_NACK_BAD_VALUE);
    /* A saved page that holds one is freed, not kept as a driver. */
    slots[LINK_OS_DRIVER] = 6u;
    CHECK_EQ(outputs_slots_free_unwritable(slots), 1u);
    slots[LINK_OS_DRIVER] = LINK_DRIVER_SBUS;
    CHECK_EQ(outputs_slots_free_unwritable(slots), 0u);
}

int main(void)
{
    RUN(a_frame_carries_the_slots_channels_in_order_through_their_endpoints);
    RUN(the_banks_widest_endpoints_clamp_to_the_ends_of_the_raw_range);
    RUN(a_slot_of_fewer_channels_sends_the_rest_at_1024);
    RUN(the_two_digital_channels_follow_the_flags_and_nothing_else_is_set);
    RUN(a_frame_counts_in_the_scale_the_renderer_holds_from_the_next_frame);
    RUN(frames_are_14000us_apart_at_rate_71_and_7000us_apart_at_rate_143);
    RUN(a_pass_late_by_less_than_half_a_period_moves_no_later_frame);
    RUN(the_grid_runs_across_the_wrap_of_the_microsecond_clock);
    RUN(a_stall_of_a_period_or_more_costs_one_frame_and_half_a_period);
    RUN(safe_sends_nothing_and_arm_sends_the_first_frame_in_its_own_pass);
    RUN(an_arm_for_the_throttle_alone_sends_nothing_on_a_surface_slot);
    RUN(a_stop_at_any_point_of_a_frame_sends_nothing_more_and_cuts_nothing);
    RUN(a_channel_that_timed_out_is_sent_at_its_rest_and_the_frames_go_on);
    RUN(a_frame_the_pin_refuses_is_counted_and_not_tried_before_the_next_due);
    RUN(a_frame_still_on_the_pin_is_a_skip_and_the_count_wraps_at_65536);
    RUN(the_counts_read_zero_while_no_slot_is_bound_and_restart_at_a_bind);
    RUN(a_bind_the_silicon_refuses_leaves_the_slot_unbound_and_silent);
    RUN(a_slot_bound_on_pio_lets_the_dshot_ports_go_first_and_pwm_does_not);
    RUN(the_bank_takes_one_s_bus_slot_at_71_or_143_and_1_to_16_channels);
    RUN(an_s_bus_slot_shares_no_pin_and_no_channel_with_another_slot);
    RUN(the_outputs_page_refuses_a_wrong_rate_and_a_second_line_with_bad_value);
    RUN(a_channel_of_an_s_bus_slot_cannot_be_a_throttle);
    RUN(a_run_past_channel_16_and_unknown_drivers_are_refused_on_the_page);
    return test_summary("out_sbus");
}
