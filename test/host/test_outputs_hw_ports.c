/**
 * @file
 * @brief The programming ports in the IOmcu's output layer
 *         (firmware/iomcu/src/outputs_hw.c): a SERVO PWM port bound to the PWM
 *         generator, a NONE port parked (protocol 4.26), a DSHOT port bound to
 *         a DShot state machine (4.28).
 *
 * Under test: a parked port held with no generator binding and counted
 * as held; no pulse written on it, armed or not; a port moved between the
 * two functions let go the old way before it is taken the new way; a
 * port whose function and pin stay is left alone; a pin the chip does
 * not have is not held; a port without a pin let go; a session taking a
 * parked pin and the pin parked again when it comes back; a DShot port
 * bound at its kbit/s rate and moved by a rate or function change, framed
 * every 1ms only while the bank is armed for the throttle, its frame the
 * throttle, 0 at the rest, and no frame on SAFE, on ARM SURFACE or on
 * STOP; a DShot port no state machine is left for not held; a SERVO PWM
 * port's pulse 0 once the bank disarms; a PWM slot letting go a port on
 * its slice before it is bound.
 *
 * The pin drivers are fakes that count what they are asked.  The clock is
 * pico_stub/pico/stdlib.h's.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "greatest.h"

#include "link_pages_control.h"
#include "link_pages_prog.h"
#include "out_dshot.h"
#include "out_ppm.h"
#include "out_pwm.h"
#include "outputs.h"
#include "outputs_hw.h"
#include "pico/stdlib.h"
#include "port_park.h"
#include "prog_port.h"
#include "dshot.h"

uint64_t pico_stub_us;

static int g_pwm_binds, g_pwm_releases, g_pwm_writes;
static int g_parks, g_unparks;
static uint8_t g_last_pin;
static int g_dshot_binds, g_dshot_releases, g_dshot_sends, g_dshot_stops;
static uint16_t g_dshot_kbit, g_dshot_value;
static bool g_dshot_bidir, g_dshot_full;
/* State machines the fake has left when g_sm_model is set: a bind takes
 * one, a release gives it back. */
static bool g_sm_model;
static int g_sm_free;

bool out_dshot_bind(uint8_t pin, uint16_t rate_kbit, bool bidirectional)
{
    if (g_dshot_full || (g_sm_model && g_sm_free <= 0)) {
        return false;                /* no state machine left */
    }
    if (g_sm_model) {
        --g_sm_free;
    }
    ++g_dshot_binds;
    g_last_pin    = pin;
    g_dshot_kbit  = rate_kbit;
    g_dshot_bidir = bidirectional;
    return true;
}
void out_dshot_release(uint8_t pin)
{
    if (g_sm_model) {
        ++g_sm_free;
    }
    ++g_dshot_releases;
    g_last_pin = pin;
}
void out_dshot_send(uint8_t pin, uint16_t value, bool telemetry)
{
    (void)telemetry;
    ++g_dshot_sends;
    g_last_pin    = pin;
    g_dshot_value = value;
}
void out_dshot_stop(uint8_t pin)
{
    (void)pin;
    ++g_dshot_stops;
}
/* Ports are plain DShot: nothing to wake, the frame goes out at once. */
bool out_dshot_wake(uint8_t pin)
{
    (void)pin;
    return false;
}
bool out_dshot_poll(uint8_t pin, bool edt, dshot_telem_t *out)
{
    (void)pin;
    (void)edt;
    (void)out;
    return false;
}
bool out_ppm_bind(uint8_t pin, uint8_t channels, uint16_t rate_hz)
{
    (void)pin;
    (void)channels;
    (void)rate_hz;
    return true;
}
void out_ppm_release(uint8_t pin) { (void)pin; }
bool out_ppm_write(uint8_t pin, const uint16_t *channel_us, uint8_t channels)
{
    (void)pin;
    (void)channel_us;
    (void)channels;
    return true;
}
void out_ppm_stop(uint8_t pin) { (void)pin; }

bool out_pwm_bind(uint8_t pin, uint16_t rate_hz)
{
    (void)rate_hz;
    ++g_pwm_binds;
    g_last_pin = pin;
    return true;
}
void out_pwm_release(uint8_t pin)
{
    ++g_pwm_releases;
    g_last_pin = pin;
}
/* The last pulse written, as the pin carries it: 0 is no pulse. */
static uint16_t g_pwm_last_us;

void out_pwm_write(uint8_t pin, uint16_t pulse_us)
{
    (void)pin;
    g_pwm_last_us = pulse_us;
    ++g_pwm_writes;
}
bool out_pwm_write_stamped(uint8_t pin, uint16_t pulse_us, uint64_t *frame_us)
{
    (void)pin;
    (void)pulse_us;
    (void)frame_us;
    ++g_pwm_writes;
    return true;
}

/* As the chip: GP0 to GP47. */
bool port_park(uint8_t pin)
{
    if (pin >= 48u) {
        return false;
    }
    ++g_parks;
    g_last_pin = pin;
    return true;
}
void port_unpark(uint8_t pin)
{
    ++g_unparks;
    g_last_pin = pin;
}

static const uint16_t k_hz[LINK_PG_PORTS_MAX] = { 50u, 50u, 50u, 50u };

static void counts_zero(void)
{
    g_pwm_binds = g_pwm_releases = g_pwm_writes = 0;
    g_parks = g_unparks = 0;
    g_dshot_binds = g_dshot_releases = g_dshot_sends = g_dshot_stops = 0;
    g_dshot_kbit = g_dshot_value = 0u;
    g_dshot_bidir = g_dshot_full = false;
    g_sm_model = false;
}

/* Port 0 on @p pin0 and port 1 on @p pin1, port 1 parked by @p parked. */
static void ports(uint8_t pin0, uint8_t pin1, uint8_t parked)
{
    const uint8_t pin[LINK_PG_PORTS_MAX] = { pin0, pin1, 0xFFu, 0xFFu };
    outputs_hw_ports(pin, k_hz, parked, 0u, 9u);
}

TEST_CASE(a_none_port_is_parked_and_held_without_the_generator)
{
    outputs_hw_init();
    counts_zero();
    ports(13u, 14u, 2u);
    CHECK_EQ(g_pwm_binds, 1);
    CHECK_EQ(g_parks, 1);
    CHECK_EQ(g_last_pin, 14u);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
    /* The same again moves nothing. */
    counts_zero();
    ports(13u, 14u, 2u);
    CHECK_EQ(g_pwm_binds + g_pwm_releases + g_parks + g_unparks, 0);
}

TEST_CASE(a_parked_port_renders_no_pulse_armed_or_not)
{
    outputs_t o;
    outputs_init(&o, 0u);
    outputs_hw_init();
    ports(0xFFu, 14u, 2u);
    outputs_hw_ports_drive(2u);
    counts_zero();
    outputs_arm(&o, true, 0u);
    outputs_hw_service(&o);
    CHECK_EQ(g_pwm_writes, 0);
    outputs_arm(&o, false, 0u);
    outputs_hw_service(&o);
    CHECK_EQ(g_pwm_writes, 0);
    /* A SERVO PWM port beside it is written, its pulse or 0. */
    ports(13u, 14u, 2u);
    outputs_hw_ports_drive(3u);
    counts_zero();
    outputs_hw_service(&o);
    CHECK_EQ(g_pwm_writes, 1);
}

/*
 * The pulse on a SERVO PWM port follows the bank's arm.  Every error, a
 * STOP and a silent link disarm the bank (the failsafe's outputs_off(), the
 * panel's error stop), in the same pass that cuts the rbmod carrier's PROG
 * 5V: the port's next frame is 0.
 */
TEST_CASE(a_servo_pwm_port_drops_its_pulse_when_the_bank_disarms)
{
    outputs_t o;
    outputs_init(&o, 0u);
    outputs_hw_init();
    CHECK(outputs_set_role(&o, 9u, OUT_ROLE_SURFACE));
    CHECK(outputs_set_endpoints(&o, 9u, 1000u, 2000u));
    CHECK(outputs_set(&o, 9u, 500u, 0u));
    ports(13u, 0xFFu, 0u);           /* port 0 SERVO PWM on channel 9 */
    outputs_hw_ports_drive(1u);
    outputs_arm(&o, true, 0u);
    outputs_step(&o, 1000u);
    outputs_hw_service(&o);
    CHECK(g_pwm_last_us >= 1000u);
    outputs_arm(&o, false, 0u);
    outputs_hw_service(&o);
    CHECK_EQ(g_pwm_last_us, 0u);
    /* And with the drive bit gone, armed or not. */
    outputs_arm(&o, true, 0u);
    outputs_hw_ports_drive(0u);
    outputs_hw_service(&o);
    CHECK_EQ(g_pwm_last_us, 0u);
}

/*
 * A slot bound as PWM lets go a SERVO PWM port on its slice first: the
 * rbmod carrier's J2-1 (GP1) beside J1-4 (GP0), slice 0.  The port is
 * held again by the next outputs_hw_ports() if the slice leaves it room.
 */
TEST_CASE(a_pwm_slot_lets_go_a_port_on_its_slice_first)
{
    outputs_t o;
    outputs_init(&o, 0u);
    outputs_hw_init();
    ports(0u, 14u, 0u);              /* GP0 and GP14, both SERVO PWM */
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
    const out_slot_t pwm = { .driver = OUT_DRIVER_PWM, .first_channel = 0,
                             .channels = 1, .pin = 1, .rate_hz = 333 };
    CHECK(outputs_configure(&o, 0u, &pwm));
    const uint16_t rate[OUT_MAX_SLOTS] = { 333u };
    counts_zero();
    outputs_hw_apply(&o, rate);
    CHECK_EQ(g_pwm_releases, 1);     /* GP0, not GP14 */
    CHECK_EQ(outputs_hw_ports_bound(), 2u);
    CHECK(outputs_hw_bound(0u));
}

TEST_CASE(a_function_change_lets_go_the_old_way_first)
{
    outputs_hw_init();
    ports(0xFFu, 14u, 0u);           /* SERVO PWM */
    counts_zero();
    ports(0xFFu, 14u, 2u);           /* to NONE */
    CHECK_EQ(g_pwm_releases, 1);
    CHECK_EQ(g_parks, 1);
    CHECK_EQ(g_unparks, 0);
    CHECK_EQ(outputs_hw_ports_bound(), 2u);
    counts_zero();
    ports(0xFFu, 14u, 0u);           /* back */
    CHECK_EQ(g_unparks, 1);
    CHECK_EQ(g_pwm_binds, 1);
    CHECK_EQ(g_pwm_releases, 0);
    /* A rate change moves a SERVO PWM port, not a parked one. */
    ports(0xFFu, 14u, 2u);
    counts_zero();
    const uint8_t pin[LINK_PG_PORTS_MAX] = { 0xFFu, 14u, 0xFFu, 0xFFu };
    const uint16_t hz[LINK_PG_PORTS_MAX] = { 50u, 333u, 50u, 50u };
    outputs_hw_ports(pin, hz, 2u, 0u, 9u);
    CHECK_EQ(g_pwm_binds + g_pwm_releases + g_parks + g_unparks, 0);
}

TEST_CASE(a_pin_the_chip_has_not_is_not_held_and_no_pin_lets_go)
{
    outputs_hw_init();
    counts_zero();
    ports(0xFFu, 48u, 2u);
    CHECK_EQ(outputs_hw_ports_bound(), 0u);
    ports(0xFFu, 47u, 2u);
    CHECK_EQ(outputs_hw_ports_bound(), 2u);
    counts_zero();
    ports(0xFFu, 0xFFu, 2u);         /* a wire page takes the pin */
    CHECK_EQ(g_unparks, 1);
    CHECK_EQ(g_last_pin, 47u);
    CHECK_EQ(outputs_hw_ports_bound(), 0u);
    outputs_hw_ports(NULL, k_hz, 0u, 0u, 9u);
    outputs_hw_ports(NULL, NULL, 0u, 0u, 9u);
}

/* A session on a NONE port: the wire page takes the parked pin (the port
 * handed no pin), the SERVO PWM port beside it stays bound, and the give
 * back parks the pin again. */
TEST_CASE(a_session_takes_a_parked_pin_and_parks_it_again)
{
    outputs_hw_init();
    ports(13u, 14u, 2u);
    counts_zero();
    ports(13u, 0xFFu, 2u);           /* the session takes port 1 */
    CHECK_EQ(g_unparks, 1);
    CHECK_EQ(g_last_pin, 14u);
    CHECK_EQ(g_pwm_releases + g_pwm_binds + g_parks, 0);
    CHECK_EQ(outputs_hw_ports_bound(), 1u);
    counts_zero();
    ports(13u, 14u, 2u);             /* and gives it back */
    CHECK_EQ(g_parks, 1);
    CHECK_EQ(g_last_pin, 14u);
    CHECK_EQ(g_pwm_releases + g_pwm_binds + g_unparks, 0);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
}

/* Port 1 on @p pin1 as DShot at @p kbit, port 0 SERVO PWM on GP13. */
static void dshot_port(uint8_t pin1, uint16_t kbit)
{
    const uint8_t pin[LINK_PG_PORTS_MAX] = { 13u, pin1, 0xFFu, 0xFFu };
    const uint16_t rate[LINK_PG_PORTS_MAX] = { 50u, kbit, 50u, 50u };
    outputs_hw_ports(pin, rate, 0u, 2u, 9u);
}

TEST_CASE(a_dshot_port_is_bound_at_its_bit_rate_and_moved_by_it)
{
    outputs_hw_init();
    counts_zero();
    dshot_port(14u, 300u);
    CHECK_EQ(g_dshot_binds, 1);
    CHECK_EQ(g_dshot_kbit, 300u);
    CHECK(!g_dshot_bidir);           /* plain: no telemetry wire */
    CHECK_EQ(g_last_pin, 14u);
    CHECK_EQ(g_pwm_binds, 1);        /* port 0, SERVO PWM */
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
    /* The same again moves nothing. */
    counts_zero();
    dshot_port(14u, 300u);
    CHECK_EQ(g_dshot_binds + g_dshot_releases + g_pwm_binds
             + g_pwm_releases, 0);
    /* DSHOT300 to DSHOT600: let go and bound again at the new rate. */
    dshot_port(14u, 600u);
    CHECK_EQ(g_dshot_releases, 1);
    CHECK_EQ(g_dshot_binds, 1);
    CHECK_EQ(g_dshot_kbit, 600u);
    /* DSHOT150, the slowest the slots offer. */
    counts_zero();
    dshot_port(14u, 150u);
    CHECK_EQ(g_dshot_kbit, 150u);
    /* To SERVO PWM at 50Hz: the DShot way let go, the generator taken. */
    counts_zero();
    ports(13u, 14u, 0u);
    CHECK_EQ(g_dshot_releases, 1);
    CHECK_EQ(g_pwm_releases, 0);
    CHECK_EQ(g_pwm_binds, 1);
    /* And back: the generator let go, a state machine taken. */
    counts_zero();
    dshot_port(14u, 300u);
    CHECK_EQ(g_pwm_releases, 1);
    CHECK_EQ(g_dshot_binds, 1);
    /* To NONE: parked, no state machine. */
    counts_zero();
    ports(13u, 14u, 2u);
    CHECK_EQ(g_dshot_releases, 1);
    CHECK_EQ(g_parks, 1);
    /* A session takes the pin: the DShot port lets it go. */
    dshot_port(14u, 300u);
    counts_zero();
    dshot_port(0xFFu, 300u);
    CHECK_EQ(g_dshot_releases, 1);
    CHECK_EQ(outputs_hw_ports_bound(), 1u);
}

/* ESC_WIRE holds a DShot port: ports_bind() names no pin for it, and it comes
 * back at its rate with the other port not touched. */
TEST_CASE(a_held_dshot_port_is_let_go_alone_and_comes_back_the_same)
{
    outputs_hw_init();
    dshot_port(14u, 300u);
    counts_zero();
    dshot_port(PROG_PORT_NO_PIN, 300u);
    CHECK_EQ(g_dshot_releases, 1);
    CHECK_EQ(g_last_pin, 14u);
    CHECK_EQ(g_dshot_binds + g_pwm_binds + g_pwm_releases, 0);
    CHECK_EQ(outputs_hw_ports_bound(), 1u);
    counts_zero();
    dshot_port(14u, 300u);
    CHECK_EQ(g_dshot_binds, 1);
    CHECK_EQ(g_dshot_kbit, 300u);
    CHECK(!g_dshot_bidir);
    CHECK_EQ(g_dshot_releases + g_pwm_binds + g_pwm_releases, 0);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
}

/* A slot returned from ESC_WIRE lets no DShot port go; an apply would. */
TEST_CASE(a_returned_slot_leaves_a_dshot_port_alone)
{
    outputs_t o;
    uint16_t rate[OUT_MAX_SLOTS];
    const out_slot_t s = { OUT_DRIVER_DSHOT, 0u, 1u, 2u, 300u };

    outputs_hw_init();
    outputs_init(&o, 0u);
    CHECK(outputs_configure(&o, 0u, &s));
    memset(rate, 0, sizeof(rate));
    rate[0] = 300u;
    outputs_hw_apply(&o, rate);
    dshot_port(14u, 300u);
    outputs_hw_apply_only(&o, rate, 0xFEu);
    counts_zero();
    CHECK(outputs_hw_return_slot(&o, rate, 0u));
    CHECK_EQ(g_dshot_binds, 1);
    CHECK_EQ(g_last_pin, 2u);
    CHECK_EQ(g_dshot_releases, 0);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
}

TEST_CASE(a_dshot_port_no_state_machine_is_left_for_is_not_held)
{
    outputs_hw_init();
    counts_zero();
    g_dshot_full = true;
    dshot_port(14u, 300u);
    CHECK_EQ(outputs_hw_ports_bound(), 1u);
    /* Not held is not let go, and nothing is sent on it. */
    outputs_t o;
    outputs_init(&o, 0u);
    (void)outputs_set_role(&o, 10u, OUT_ROLE_THROTTLE);
    outputs_arm(&o, true, 0u);
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends + g_dshot_stops + g_dshot_releases, 0);
    /* A state machine free again: the next bind takes it. */
    g_dshot_full = false;
    dshot_port(0xFFu, 300u);
    dshot_port(14u, 300u);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
}

/* The bank as iomcu_pages.c leaves it for a DShot port 1: channel 10 a
 * throttle. */
static void throttle_bank(outputs_t *o)
{
    outputs_init(o, 0u);
    (void)outputs_set_role(o, 10u, OUT_ROLE_THROTTLE);
    (void)outputs_set_slew(o, 10u, 0u);
}

TEST_CASE(a_dshot_port_frames_every_ms_only_while_armed_for_the_throttle)
{
    outputs_t o;
    throttle_bank(&o);
    outputs_hw_init();
    pico_stub_us = 1000000u;
    dshot_port(14u, 300u);
    counts_zero();
    /* SAFE: no frame, the line held stopped. */
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 0);
    CHECK_EQ(g_dshot_stops, 1);
    /* ARM SURFACE (the SERVO screen's) is no arm for a motor. */
    outputs_arm_roles(&o, OUT_ROLE_BIT(OUT_ROLE_SURFACE), 0u);
    counts_zero();
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 0);
    CHECK_EQ(g_dshot_stops, 1);
    /* ARM THROTTLE: frame 0 at the rest, at once. */
    outputs_arm_roles(&o, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), 0u);
    counts_zero();
    g_dshot_value = 0xFFFFu;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 1);
    CHECK_EQ(g_dshot_value, 0u);
    CHECK_EQ(g_last_pin, 14u);
    /* No second frame inside the 1ms period; the next at 1ms. */
    pico_stub_us += 999u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 1);
    pico_stub_us += 1u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 2);
    /* The throttle: full span is DShot 2047. */
    (void)outputs_set(&o, 10u, OUT_SPAN, 0u);
    outputs_step(&o, 0u);
    pico_stub_us += 1000u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_value, 2047u);
    /* STOP disarms: the frames stop at once, mid-period. */
    pico_stub_us += 500u;
    outputs_arm(&o, false, 0u);
    counts_zero();
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 0);
    CHECK_EQ(g_dshot_stops, 1);
}

/* What iomcu_pages.c's control_write() does with a CONTROL frame: the arm,
 * then THROTTLE (0 to 10000) to every throttle channel up to the last
 * programming port's. */
static void control_frame(outputs_t *o, uint8_t roles, uint16_t thr,
                          uint32_t now)
{
    outputs_arm_roles(o, roles, now);
    (void)outputs_set_role_channels(
        o, OUT_ROLE_THROTTLE, (uint8_t)(PROG_PORT_CHANNEL0 + LINK_PG_PORTS_MAX),
        (uint16_t)(((uint32_t)thr * OUT_SPAN) / LINK_THROTTLE_MAX), now);
}

/*
 * A re-arm as the IOmcu's main loop runs it: the CONTROL frame, then
 * outputs_step(), then the service.  The frame that arms carries the
 * page's THROTTLE and sets the port's command before the first frame goes
 * out, so the first frame after a re-arm is that throttle, not the one
 * the port ran at before the disarm.  The panel's MOTOR & ESC writes
 * THROTTLE 0 before ARM (mo_throttle_from_zero()), and SAFE from the gate
 * sets the page's THROTTLE to 0 (safety_gate.c): the first frame is then
 * DShot 0, MOTOR_STOP.
 */
TEST_CASE(a_dshot_port_rearmed_sends_the_arming_frames_throttle_first)
{
    outputs_t o;
    throttle_bank(&o);
    outputs_hw_init();
    pico_stub_us = 2000000u;
    uint32_t now = 0u;
    dshot_port(14u, 300u);
    const uint8_t thr = OUT_ROLE_BIT(OUT_ROLE_THROTTLE);
    /* Running at full throttle. */
    control_frame(&o, thr, LINK_THROTTLE_MAX, now);
    outputs_step(&o, now);
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_value, 2047u);
    /* STOP: no frame. */
    control_frame(&o, 0u, LINK_THROTTLE_MAX, ++now);
    outputs_step(&o, now);
    counts_zero();
    pico_stub_us += 1000u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 0);
    /* Re-armed with THROTTLE 0: the first frame is MOTOR_STOP. */
    control_frame(&o, thr, 0u, ++now);
    outputs_step(&o, now);
    counts_zero();
    g_dshot_value = 0xFFFFu;
    pico_stub_us += 1000u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 1);
    CHECK_EQ(g_dshot_value, (uint16_t)DSHOT_CMD_MOTOR_STOP);
    /* The page's THROTTLE is what a re-arm runs at: 50.00% is the frame
     * dshot_throttle() makes of half the span. */
    control_frame(&o, 0u, 0u, ++now);
    outputs_step(&o, now);
    outputs_hw_service(&o);
    control_frame(&o, thr, 5000u, ++now);
    outputs_step(&o, now);
    pico_stub_us += 1000u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_value, dshot_throttle(OUT_SPAN / 2u, OUT_SPAN));
    /* ARM SURFACE alone after it: no frame, whatever THROTTLE holds. */
    control_frame(&o, OUT_ROLE_BIT(OUT_ROLE_SURFACE), 5000u, ++now);
    outputs_step(&o, now);
    counts_zero();
    pico_stub_us += 1000u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 0);
}

/* The port's own drive bit is the tester's, for SERVO PWM: a DShot port
 * needs none and ignores one. */
TEST_CASE(a_dshot_port_ignores_the_tester_drive_bit)
{
    outputs_t o;
    throttle_bank(&o);
    outputs_hw_init();
    dshot_port(14u, 300u);
    outputs_hw_ports_drive(0u);
    outputs_arm_roles(&o, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), 0u);
    counts_zero();
    pico_stub_us += 1000u;
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 1);
    outputs_hw_ports_drive(2u);
    outputs_arm(&o, false, 0u);
    counts_zero();
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 0);
}

/* The 1ms period across the microsecond clock's wrap at 2^32us. */
TEST_CASE(a_dshot_port_period_survives_the_clock_wrap)
{
    outputs_t o;
    throttle_bank(&o);
    outputs_hw_init();
    pico_stub_us = 0xFFFFFC00u;      /* 1,024us before the wrap */
    dshot_port(14u, 300u);
    outputs_arm_roles(&o, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), 0u);
    counts_zero();
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 1);
    pico_stub_us += 999u;            /* not due, still before the wrap */
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 1);
    pico_stub_us += 1u;              /* due, 24us before the wrap */
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 2);
    pico_stub_us += 1000u;           /* due, past the wrap */
    outputs_hw_service(&o);
    CHECK_EQ(g_dshot_sends, 3);
}

/*
 * The slots come first: a DShot slot bound anew takes the state machine a
 * DShot port held, and the port binds again on what is left.  A PWM slot
 * moves no port.
 */
TEST_CASE(a_dshot_slot_bound_anew_goes_before_a_dshot_port)
{
    outputs_t o;
    outputs_init(&o, 0u);
    outputs_hw_init();
    uint16_t rate[OUT_MAX_SLOTS];
    for (unsigned i = 0; i < OUT_MAX_SLOTS; ++i) {
        rate[i] = 50u;
    }
    outputs_hw_apply(&o, rate);
    counts_zero();
    g_sm_model = true;
    g_sm_free  = 1;                  /* one state machine left */
    dshot_port(14u, 300u);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
    CHECK_EQ(g_sm_free, 0);
    /* A PWM slot: the port keeps its state machine. */
    const out_slot_t pwm = { .driver = OUT_DRIVER_PWM, .first_channel = 0,
                             .channels = 1, .pin = 4, .rate_hz = 50 };
    CHECK(outputs_configure(&o, 0, &pwm));
    outputs_hw_apply(&o, rate);
    CHECK_EQ(g_dshot_releases, 0);
    dshot_port(14u, 300u);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
    /* A DShot slot: the port lets go first and the slot binds. */
    const out_slot_t esc = { .driver = OUT_DRIVER_DSHOT, .first_channel = 1,
                             .channels = 1, .pin = 0, .rate_hz = 300 };
    CHECK(outputs_configure(&o, 1, &esc));
    rate[1] = 300u;
    outputs_hw_apply(&o, rate);
    CHECK_EQ(g_dshot_releases, 1);
    CHECK(outputs_hw_bound(1u));
    CHECK_EQ(outputs_hw_ports_bound(), 1u);
    /* The ports follow on what is left: none, so port 1 is not held. */
    dshot_port(14u, 300u);
    CHECK_EQ(outputs_hw_ports_bound(), 1u);
    /* With the slot gone, the port binds again. */
    const out_slot_t off = { .driver = OUT_DRIVER_NONE };
    CHECK(outputs_configure(&o, 1, &off));
    outputs_hw_apply(&o, rate);
    dshot_port(14u, 300u);
    CHECK_EQ(outputs_hw_ports_bound(), 3u);
    counts_zero();
}

int main(void)
{
    RUN(a_none_port_is_parked_and_held_without_the_generator);
    RUN(a_parked_port_renders_no_pulse_armed_or_not);
    RUN(a_servo_pwm_port_drops_its_pulse_when_the_bank_disarms);
    RUN(a_pwm_slot_lets_go_a_port_on_its_slice_first);
    RUN(a_function_change_lets_go_the_old_way_first);
    RUN(a_pin_the_chip_has_not_is_not_held_and_no_pin_lets_go);
    RUN(a_session_takes_a_parked_pin_and_parks_it_again);
    RUN(a_dshot_port_is_bound_at_its_bit_rate_and_moved_by_it);
    RUN(a_dshot_port_no_state_machine_is_left_for_is_not_held);
    RUN(a_dshot_port_frames_every_ms_only_while_armed_for_the_throttle);
    RUN(a_dshot_port_ignores_the_tester_drive_bit);
    RUN(a_dshot_port_rearmed_sends_the_arming_frames_throttle_first);
    RUN(a_dshot_port_period_survives_the_clock_wrap);
    RUN(a_held_dshot_port_is_let_go_alone_and_comes_back_the_same);
    RUN(a_returned_slot_leaves_a_dshot_port_alone);
    RUN(a_dshot_slot_bound_anew_goes_before_a_dshot_port);
    return test_summary("outputs_hw_ports");
}
