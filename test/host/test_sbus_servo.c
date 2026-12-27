/**
 * @file
 * @brief One servo of an S.BUS line (SBUS_CTL's SERVO register, sbus_page.c)
 *         with the IOmcu's own servo page and renderer: 8 channels on one S.BUS
 *         slot, the SERVO page's sweep, hold and resume and a position, with
 *         servo 3 named.
 *
 * Asserted on the encoded S.BUS frames the pin takes: the channel of servo 3
 * (index 2) moves and every other channel of the 16 stays at 1024 (1500us, the
 * rest), frame after frame.  With SERVO 0 or past the slot, as after an IOmcu
 * restart, the sweep, hold and resume are refused and no channel moves.  The
 * firmware's glue (target_sync() in firmware/iomcu/src/iomcu_pages.c) calls
 * sbus_page_aim(), as target() does.
 *
 *
 * Not tested here: that a servo takes these frames.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "dshot.h"
#include "link_msg.h"
#include "link_pages_sbus.h"
#include "link_pages_servo.h"
#include "out_render.h"
#include "outputs.h"
#include "sbus.h"
#include "sbus_page.h"
#include "servo_page.h"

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
static servo_page_t g_sv;
static sbus_page_t  g_sb;

static void fresh(void)
{
    g_nlog = 0u;
    g_us = 1000000u;
    g_ms = 1000u;
    g_refuse = 0u;
    g_nframes = 0u;
    g_refused = 0u;
    g_started = 0u;
    g_in_flight = false;
    g_stuck = false;
    out_render_init(&g_r);
    outputs_init(&g_o, g_ms);
    servo_page_init(&g_sv);
    sbus_page_init(&g_sb);
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        g_rate[i] = 50u;
    }
    /* 8 channels on one S.BUS slot, from bank channel 0, on pin 5. */
    const out_slot_t s = { OUT_DRIVER_SBUS, 0u, 8u, 5u, SBUS_RATE_HZ };
    CHECK(outputs_configure(&g_o, 0u, &s));
    g_rate[0] = SBUS_RATE_HZ;
    out_render_apply(&g_r, &g_o, g_rate, 0xFFFFu);
}

/* The IOmcu's target_sync() for the SERVO page with no programming port as
 * the tester's target, after SERVO was written. */
static void target(uint16_t servo)
{
    const uint16_t v = servo;
    CHECK_EQ(sbus_page_write(&g_sb, LINK_SB_SERVO, 1u, &v, false), 0u);
    sbus_page_aim(&g_sb, &g_o, &g_sv);
}

/* One pass @p step_us on: the clock, the page's step, the bank, the pins. */
static void pass_by(uint32_t step_us)
{
    g_us += step_us;
    g_ms += step_us / 1000u;
    (void)servo_page_step(&g_sv, &g_o, g_ms);
    outputs_step(&g_o, g_ms);
    out_render_service(&g_r, &g_o);
}

static void arm(void)
{
    pass_by(0u);
    outputs_arm(&g_o, true, g_ms);
    pass_by(0u);
}

/* The 16 channels of frame @p i. */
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

/* Register @p r of the SERVO page. */
static uint16_t servo_page_read_reg(servo_page_t *p, uint8_t r)
{
    uint16_t v = 0xFFFFu;
    servo_page_read(p, r, 1u, &v);
    return v;
}

/* Writes the sweep registers: a triangle of 1Hz, 400 either side. */
static uint8_t sweep_write(void)
{
    const uint16_t r[4] = { 3u, 1000u, 400u, 0u };
    return servo_page_write(&g_sv, LINK_SV_SWEEP, 4u, r, &g_o, g_ms);
}

/* Passes of 1ms for @p ms, the sweep written again every 100ms as the panel
 * repeats it. */
static void run_ms(unsigned ms, bool repeat)
{
    for (unsigned i = 0; i < ms; ++i) {
        if (repeat && i % 100u == 0u) {
            (void)sweep_write();
        }
        pass_by(1000u);
    }
}

/* From frame @p from on: channel @p only moved (some frame differs from 1024)
 * and no other channel left 1024.  Returns the largest distance of @p only. */
static unsigned only_moves(unsigned from, unsigned only)
{
    unsigned reach = 0u;
    for (unsigned i = from; i < g_nframes; ++i) {
        sbus_frame_t f;
        decode(i, &f);
        for (unsigned k = 0; k < 16u; ++k) {
            const unsigned d = (f.channel[k] > 1024u) ? f.channel[k] - 1024u
                                                      : 1024u - f.channel[k];
            if (k == only) {
                reach = (d > reach) ? d : reach;
            } else {
                CHECK_EQ(f.channel[k], 1024u);
            }
        }
    }
    return reach;
}

/* ----------------------------------------------------------- the cases */

TEST_CASE(a_sweep_on_servo_3_moves_channel_3_alone)
{
    fresh();
    target(3u);
    arm();
    CHECK_EQ(sweep_write(), 0u);
    run_ms(900u, true);
    CHECK(g_nframes > 40u);
    /* Over 400 of 1000 command units either side: 400us, 660 raw. */
    CHECK(only_moves(1u, 2u) > 300u);
}

TEST_CASE(a_hold_and_its_resume_keep_to_channel_3)
{
    fresh();
    target(3u);
    arm();
    CHECK_EQ(sweep_write(), 0u);
    run_ms(300u, true);
    const uint16_t hold = LINK_SV_HOLD;
    CHECK_EQ(servo_page_write(&g_sv, LINK_SV_SWEEP, 1u, &hold, &g_o, g_ms), 0u);
    const unsigned held_from = g_nframes;
    run_ms(300u, false);
    /* A hold repeated by the panel keeps the channel where the sweep got to. */
    CHECK(g_nframes > held_from + 10u);
    CHECK(only_moves(1u, 2u) > 0u);
    const uint16_t resume = LINK_SV_RESUME;
    CHECK_EQ(servo_page_write(&g_sv, LINK_SV_SWEEP, 1u, &resume, &g_o, g_ms),
             0u);
    const unsigned resumed = g_nframes;
    run_ms(200u, false);
    CHECK(g_nframes > resumed);
    (void)only_moves(resumed, 2u);
}

TEST_CASE(a_position_on_servo_3_is_its_channel_alone)
{
    fresh();
    target(3u);
    arm();
    /* The panel's CHANNELS write of the one channel it names. */
    CHECK(outputs_set(&g_o, 2u, 900u, g_ms));
    run_ms(100u, false);
    CHECK_EQ(only_moves(1u, 2u), sbus_from_us(SBUS_SCALE_FUTABA, 1900u) - 1024u);
}

TEST_CASE(servo_past_the_slot_or_0_refuses_the_sweep_and_moves_nothing)
{
    /* The IOmcu restarted: SERVO is 0 and no write has landed yet. */
    fresh();
    sbus_page_aim(&g_sb, &g_o, &g_sv);
    arm();
    CHECK_EQ(sweep_write(), LINK_NACK_BAD_VALUE);
    const uint16_t hold = LINK_SV_HOLD;
    CHECK_EQ(servo_page_write(&g_sv, LINK_SV_SWEEP, 1u, &hold, &g_o, g_ms),
             LINK_NACK_BAD_VALUE);
    const uint16_t resume = LINK_SV_RESUME;
    CHECK_EQ(servo_page_write(&g_sv, LINK_SV_SWEEP, 1u, &resume, &g_o, g_ms),
             LINK_NACK_BAD_VALUE);
    run_ms(400u, true);
    CHECK(g_nframes > 20u);
    CHECK_EQ(only_moves(1u, 99u), 0u);           /* no channel left 1024 */
    /* A SERVO the slot does not have: the same. */
    for (uint16_t v = 9u; v <= 16u; ++v) {
        target(v);
        CHECK_EQ(sweep_write(), LINK_NACK_BAD_VALUE);
    }
    CHECK_EQ(servo_page_read_reg(&g_sv, LINK_SV_SWEEP), 0u);
    /* A write that stops a sweep is still taken. */
    const uint16_t stop = 0u;
    CHECK_EQ(servo_page_write(&g_sv, LINK_SV_SWEEP, 1u, &stop, &g_o, g_ms),
             0u);
    /* Naming a servo opens it. */
    target(3u);
    CHECK_EQ(sweep_write(), 0u);
}

TEST_CASE(naming_no_servo_stops_a_running_sweep_at_once)
{
    fresh();
    target(3u);
    arm();
    CHECK_EQ(sweep_write(), 0u);
    run_ms(200u, true);
    target(0u);
    CHECK_EQ(servo_page_read_reg(&g_sv, LINK_SV_SWEEP), 0u);
    const unsigned from = g_nframes;
    run_ms(300u, true);                          /* writes are refused */
    unsigned still = 0u;
    for (unsigned i = from + 2u; i < g_nframes; ++i) {
        sbus_frame_t f;
        decode(i, &f);
        if (i > from + 2u) {
            sbus_frame_t g;
            decode(i - 1u, &g);
            still += (memcmp(f.channel, g.channel, sizeof(f.channel)) != 0)
                         ? 1u : 0u;
        }
    }
    CHECK_EQ(still, 0u);                         /* the frames stand still */
}

TEST_CASE(without_an_s_bus_slot_the_standard_target_stays)
{
    fresh();
    const out_slot_t none = { OUT_DRIVER_NONE, 0u, 0u, 0u, 0u };
    CHECK(outputs_configure(&g_o, 0u, &none));
    sbus_page_aim(&g_sb, &g_o, &g_sv);
    arm();
    CHECK_EQ(sweep_write(), 0u);
}

TEST_CASE(servo_names_the_channel_of_the_slot_and_only_that)
{
    fresh();
    uint8_t ch = 9u;
    for (uint16_t s = 1; s <= 8u; ++s) {
        const uint16_t w = s;
        CHECK_EQ(sbus_page_write(&g_sb, LINK_SB_SERVO, 1u, &w, false), 0u);
        CHECK(sbus_page_servo_channel(&g_sb, &g_o, &ch));
        CHECK_EQ(ch, s - 1u);
    }
    const uint16_t v = 9u;
    CHECK_EQ(sbus_page_write(&g_sb, LINK_SB_SERVO, 1u, &v, false), 0u);
    CHECK(!sbus_page_servo_channel(&g_sb, &g_o, &ch));
    const out_slot_t none = { OUT_DRIVER_NONE, 0u, 0u, 0u, 0u };
    CHECK(outputs_configure(&g_o, 0u, &none));
    CHECK(!sbus_page_servo_channel(&g_sb, &g_o, &ch));
    CHECK(!sbus_page_servo_channel(NULL, &g_o, &ch));
    CHECK(!sbus_page_servo_channel(&g_sb, NULL, &ch));
    CHECK(!sbus_page_servo_channel(&g_sb, &g_o, NULL));
    sbus_page_aim(NULL, &g_o, &g_sv);
    sbus_page_aim(&g_sb, NULL, &g_sv);
    sbus_page_aim(&g_sb, &g_o, NULL);
}

int main(void)
{
    RUN(a_sweep_on_servo_3_moves_channel_3_alone);
    RUN(a_hold_and_its_resume_keep_to_channel_3);
    RUN(a_position_on_servo_3_is_its_channel_alone);
    RUN(servo_past_the_slot_or_0_refuses_the_sweep_and_moves_nothing);
    RUN(naming_no_servo_stops_a_running_sweep_at_once);
    RUN(without_an_s_bus_slot_the_standard_target_stays);
    RUN(servo_names_the_channel_of_the_slot_and_only_that);
    return test_summary("sbus_servo");
}
