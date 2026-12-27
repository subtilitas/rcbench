/**
 * @file
 * @brief A PWM output that copies one channel of an S.BUS line: a PWM slot of
 *         one channel on a bank channel the S.BUS slot renders.
 *
 * The pin carries the pulse the frame carries for that channel
 * (outputs_pulse_us(), through the channel's endpoints and slew), and stops
 * with the bus: SAFE, a disarm, an error (outputs_all_off()) and a lost
 * heartbeat leave no pulse and no frame.
 *
 *
 * Asserted for each of the 8 channels, on the encoded frame the S.BUS pin
 * takes and the pulse the PWM pin is told: sbus_from_us(SBUS_SCALE_FUTABA, pulse) is the
 * frame's channel.
 *
 * Not tested here: that a servo takes either signal.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "dshot.h"
#include "link_msg.h"
#include "link_pages.h"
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

/* The last pulse each pin was told, and how many it was told. */
static uint16_t g_pwm[32];
static unsigned g_pwm_n[32];

void out_render_hw_pwm(uint8_t pin, uint16_t pulse_us)
{
    g_pwm[pin] = pulse_us;
    ++g_pwm_n[pin];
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

#define BUS_PIN 6u
#define COPY_PIN 5u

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
    memset(g_pwm, 0, sizeof(g_pwm));
    memset(g_pwm_n, 0, sizeof(g_pwm_n));
    out_render_init(&g_r);
    outputs_init(&g_o, g_ms);
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        g_rate[i] = 50u;
    }
}

static void bind_all(void)
{
    out_render_apply(&g_r, &g_o, g_rate, 0xFFFFu);
}

/* The S.BUS slot, 8 channels from bank channel 0, and a copy of S.BUS
 * channel @p n (1 to 8) on COPY_PIN. */
static void line_with_copy(uint8_t n, bool copy_first)
{
    const out_slot_t bus = { OUT_DRIVER_SBUS, 0u, 8u, BUS_PIN, SBUS_RATE_HZ };
    const out_slot_t copy = { OUT_DRIVER_PWM, (uint8_t)(n - 1u), 1u, COPY_PIN,
                              50u };
    g_rate[0] = SBUS_RATE_HZ;
    g_rate[1] = 50u;
    if (copy_first) {
        CHECK(outputs_configure(&g_o, 1u, &copy));
        CHECK(outputs_configure(&g_o, 0u, &bus));
    } else {
        CHECK(outputs_configure(&g_o, 0u, &bus));
        CHECK(outputs_configure(&g_o, 1u, &copy));
    }
    bind_all();
}

static void pass_by(uint32_t step_us)
{
    g_us += step_us;
    g_ms += step_us / 1000u;
    outputs_step(&g_o, g_ms);
    out_render_service(&g_r, &g_o);
}

static void arm(void)
{
    pass_by(0u);
    outputs_arm(&g_o, true, g_ms);
    pass_by(0u);
}

static void run_ms(unsigned ms)
{
    for (unsigned i = 0; i < ms; ++i) {
        pass_by(1000u);
    }
}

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

/* ----------------------------------------------------------- the cases */

TEST_CASE(the_pwm_pulse_is_the_pulse_the_frame_carries_for_each_channel)
{
    static const uint16_t cmd[] = { 0u, 1u, 250u, 500u, 750u, 999u, OUT_SPAN };
    for (uint8_t n = 1; n <= 8u; ++n) {
        for (unsigned order = 0; order < 2u; ++order) {
            fresh();
            line_with_copy(n, order == 1u);
            arm();
            for (unsigned c = 0; c < sizeof(cmd) / sizeof(cmd[0]); ++c) {
                CHECK(outputs_set(&g_o, (uint8_t)(n - 1u), cmd[c], g_ms));
                run_ms(30u);
                sbus_frame_t f;
                CHECK(g_nframes > 0u);
                decode(g_nframes - 1u, &f);
                CHECK(g_pwm[COPY_PIN] != 0u);
                CHECK_EQ(f.channel[n - 1u], sbus_from_us(SBUS_SCALE_FUTABA, g_pwm[COPY_PIN]));
                /* The pulse is the channel's: 1000us + the command. */
                CHECK_EQ(g_pwm[COPY_PIN],
                         (uint16_t)(1000u + (cmd[c] * 1000u + 500u) / 1000u));
            }
        }
    }
}

TEST_CASE(the_copy_follows_the_channels_endpoints_and_the_other_channels_stay)
{
    fresh();
    line_with_copy(3u, false);
    CHECK(outputs_set_endpoints(&g_o, 2u, 1200u, 1800u));
    arm();
    CHECK(outputs_set(&g_o, 2u, OUT_SPAN, g_ms));
    CHECK(outputs_set(&g_o, 4u, 100u, g_ms));
    run_ms(30u);
    sbus_frame_t f;
    decode(g_nframes - 1u, &f);
    CHECK_EQ(g_pwm[COPY_PIN], 1800u);
    CHECK_EQ(f.channel[2], sbus_from_us(SBUS_SCALE_FUTABA, 1800u));
    /* The channel next to the copy and the one a servo would be on are
     * their own: only channel 5 differs from rest. */
    CHECK_EQ(f.channel[4], sbus_from_us(SBUS_SCALE_FUTABA, 1100u));
    CHECK_EQ(f.channel[3], 1024u);
    CHECK_EQ(g_pwm_n[BUS_PIN], 0u);              /* the bus pin gets no pulse */
}

TEST_CASE(a_stop_leaves_neither_a_pulse_nor_a_frame)
{
    for (unsigned how = 0; how < 3u; ++how) {
        fresh();
        line_with_copy(2u, false);
        arm();
        CHECK(outputs_set(&g_o, 1u, 700u, g_ms));
        run_ms(40u);
        CHECK(g_pwm[COPY_PIN] != 0u);
        const unsigned frames = g_nframes;
        if (how == 0u) {
            outputs_arm(&g_o, false, g_ms);       /* SAFE */
        } else if (how == 1u) {
            outputs_all_off(&g_o);                /* an error */
            outputs_arm(&g_o, false, g_ms);
        } else {
            outputs_arm(&g_o, true, g_ms);        /* nothing commanded: the */
            run_ms(600u);                         /* timeout rests it */
        }
        pass_by(0u);
        if (how < 2u) {
            CHECK_EQ(g_pwm[COPY_PIN], 0u);        /* no pulse */
            run_ms(100u);
            CHECK_EQ(g_nframes, frames);          /* no frame */
            CHECK_EQ(g_pwm[COPY_PIN], 0u);
        } else {
            /* A channel left unwritten rests at 1500us on both outputs. */
            sbus_frame_t f;
            decode(g_nframes - 1u, &f);
            CHECK_EQ(f.channel[1], sbus_from_us(SBUS_SCALE_FUTABA, g_pwm[COPY_PIN]));
        }
    }
}

TEST_CASE(only_a_pwm_slot_of_one_channel_may_share_a_channel_of_the_line)
{
    fresh();
    const out_slot_t bus = { OUT_DRIVER_SBUS, 0u, 8u, BUS_PIN, SBUS_RATE_HZ };
    CHECK(outputs_configure(&g_o, 0u, &bus));
    const out_slot_t two = { OUT_DRIVER_PWM, 0u, 2u, COPY_PIN, 50u };
    CHECK(!outputs_configure(&g_o, 1u, &two));      /* two channels */
    const out_slot_t ppm = { OUT_DRIVER_PPM, 0u, 8u, 7u, 40u };
    CHECK(!outputs_configure(&g_o, 1u, &ppm));
    const out_slot_t dshot = { OUT_DRIVER_DSHOT, 3u, 1u, 7u, 300u };
    CHECK(!outputs_configure(&g_o, 1u, &dshot));
    const out_slot_t one = { OUT_DRIVER_PWM, 3u, 1u, COPY_PIN, 50u };
    CHECK(outputs_configure(&g_o, 1u, &one));
    /* A second copy of the same channel is a second slot on it: refused. */
    const out_slot_t again = { OUT_DRIVER_PWM, 3u, 1u, 4u, 50u };
    CHECK(!outputs_configure(&g_o, 2u, &again));
    /* The copy's pin is not the bus's. */
    const out_slot_t same_pin = { OUT_DRIVER_PWM, 4u, 1u, BUS_PIN, 50u };
    CHECK(!outputs_configure(&g_o, 2u, &same_pin));
    /* Another channel of the line on another pin is a copy of that one. */
    const out_slot_t other = { OUT_DRIVER_PWM, 4u, 1u, 4u, 50u };
    CHECK(outputs_configure(&g_o, 2u, &other));
    /* Two PWM slots elsewhere still may not share a channel. */
    const out_slot_t a = { OUT_DRIVER_PWM, 12u, 1u, 8u, 50u };
    const out_slot_t b = { OUT_DRIVER_PWM, 12u, 1u, 9u, 50u };
    CHECK(outputs_configure(&g_o, 3u, &a));
    CHECK(!outputs_configure(&g_o, 4u, &b));
}

/* A line that does not start at channel 1 or end at channel 8: a PWM slot of
 * one channel below it, past its end, or put in before it is configured is
 * judged against the channels the line renders. */
TEST_CASE(a_copy_is_inside_the_run_of_a_line_that_does_not_start_at_the_first)
{
    fresh();
    const out_slot_t bus = { OUT_DRIVER_SBUS, 2u, 4u, BUS_PIN, SBUS_RATE_HZ };
    CHECK(outputs_configure(&g_o, 0u, &bus));          /* channels 2..5 */
    const out_slot_t below = { OUT_DRIVER_PWM, 1u, 1u, COPY_PIN, 50u };
    CHECK(outputs_configure(&g_o, 1u, &below));        /* its own channel */
    CHECK(outputs_configure(&g_o, 2u, &(const out_slot_t){
        OUT_DRIVER_PWM, 2u, 1u, 4u, 50u }));           /* the line's first */
    CHECK(outputs_configure(&g_o, 3u, &(const out_slot_t){
        OUT_DRIVER_PWM, 5u, 1u, 7u, 50u }));           /* the line's last */
    CHECK(!outputs_configure(&g_o, 4u, &(const out_slot_t){
        OUT_DRIVER_PWM, 1u, 1u, 8u, 50u }));          /* channel 1 twice */
    CHECK(outputs_configure(&g_o, 4u, &(const out_slot_t){
        OUT_DRIVER_PWM, 6u, 1u, 8u, 50u }));          /* past the run */
    CHECK(!outputs_configure(&g_o, 5u, &(const out_slot_t){
        OUT_DRIVER_PWM, 6u, 1u, 9u, 50u }));          /* channel 6 twice */
}

/* The line is configured after the PWM slot it takes the channel of. */
TEST_CASE(a_line_configured_after_its_copy_takes_the_same_channel)
{
    fresh();
    CHECK(outputs_configure(&g_o, 0u, &(const out_slot_t){
        OUT_DRIVER_PWM, 3u, 1u, COPY_PIN, 50u }));
    const out_slot_t bus = { OUT_DRIVER_SBUS, 0u, 8u, BUS_PIN, SBUS_RATE_HZ };
    CHECK(outputs_configure(&g_o, 1u, &bus));
    CHECK(!outputs_configure(&g_o, 2u, &(const out_slot_t){
        OUT_DRIVER_PWM, 2u, 2u, 4u, 50u }));          /* two channels */
}

int main(void)
{
    RUN(the_pwm_pulse_is_the_pulse_the_frame_carries_for_each_channel);
    RUN(the_copy_follows_the_channels_endpoints_and_the_other_channels_stay);
    RUN(a_stop_leaves_neither_a_pulse_nor_a_frame);
    RUN(only_a_pwm_slot_of_one_channel_may_share_a_channel_of_the_line);
    RUN(a_copy_is_inside_the_run_of_a_line_that_does_not_start_at_the_first);
    RUN(a_line_configured_after_its_copy_takes_the_same_channel);
    return test_summary("sbus_copy");
}
