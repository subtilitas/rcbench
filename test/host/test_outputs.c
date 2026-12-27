/**
 * @file
 * @brief The output intermediary: one set of rules for every output.
 *
 * A role decides where rest is and which direction is safe; a driver table
 * refuses two drivers on one pin and two slots rendering one channel; arming,
 * clamping, slew and the silence timeout are answered here for every output.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "outputs.h"
#include "outputs_pages.h"
#include "out_pwm_map.h"
#include "link_msg.h"
#include "link_pages_control.h"
#include "link_pages_outputs.h"

static outputs_t o;

static void fresh(void)
{
    outputs_init(&o, 1000u);
}

static out_slot_t pwm_slot(uint8_t first, uint8_t pin)
{
    return (out_slot_t){ .driver = OUT_DRIVER_PWM, .first_channel = first,
                         .channels = 1, .pin = pin, .rate_hz = 50 };
}

static bool put_pwm(uint8_t slot, uint8_t first, uint8_t pin)
{
    const out_slot_t s = pwm_slot(first, pin);
    return outputs_configure(&o, slot, &s);
}

/*
 * Disarming the bank switches every output off in one call, so a failsafe
 * path cannot clear one output and leave another driving.
 */
TEST_CASE(everything_goes_to_rest_together)
{
    fresh();
    outputs_set_role(&o, 0, OUT_ROLE_THROTTLE);
    outputs_set_role(&o, 1, OUT_ROLE_SURFACE);
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, OUT_SPAN, 1000u);
    outputs_set(&o, 1, OUT_SPAN, 1000u);
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN);

    outputs_all_off(&o);
    /* A throttle rests at stopped and a surface rests centered, and both
     * happened on one call. */
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);
}

/*
 * One silence timeout for every channel: a surface goes to its rest after
 * silence the same as a throttle does.  Both keep driving; rest is centered
 * for the surface and stopped for the throttle.
 */
TEST_CASE(silence_stops_every_role)
{
    fresh();
    outputs_set_role(&o, 0, OUT_ROLE_THROTTLE);
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 800u, 1000u);
    outputs_set(&o, 1, 900u, 1000u);
    outputs_step(&o, 1100u);
    CHECK_EQ(outputs_actual(&o, 0), 800u);
    CHECK_EQ(outputs_actual(&o, 1), 900u);

    /* Inclusive, and pinned to the millisecond either side of it. */
    CHECK(!outputs_overdue(&o, 0, 1000u + OUT_DEFAULT_TIMEOUT_MS - 1u));
    CHECK(outputs_overdue(&o, 0, 1000u + OUT_DEFAULT_TIMEOUT_MS));
    outputs_step(&o, 1600u);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);
}

/*
 * Staleness is a channel's own, not the bank's.  The pages that write them
 * are written independently: a servo being dragged must not keep a throttle
 * alive, and a throttle nobody has touched must not stop a servo.
 */
TEST_CASE(one_quiet_channel_does_not_stop_the_others)
{
    fresh();
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 800u, 1000u);
    outputs_set(&o, 1, 900u, 1000u);

    /* Channel one keeps being commanded; channel zero goes quiet. */
    for (uint32_t t = 1100u; t <= 2000u; t += 100u) {
        outputs_set(&o, 1, 900u, t);
        outputs_step(&o, t);
    }
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);   /* rest */
    CHECK_EQ(outputs_actual(&o, 1), 900u);            /* still driving */
}

/*
 * Arming is idempotent: the IOmcu recomputes whether driving is allowed
 * every pass, and an arm call that stamped the clock would hold every channel
 * alive and defeat the timeout.
 */
TEST_CASE(re_arming_is_not_activity)
{
    fresh();
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 800u, 1000u);
    for (uint32_t t = 1100u; t <= 2000u; t += 100u) {
        outputs_arm(&o, true, t);      /* the loop, every pass */
        outputs_step(&o, t);
    }
    CHECK(outputs_overdue(&o, 0, 2000u));
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
}

/*
 * A throttle's slew is asymmetric and a surface's is not, and that is the
 * whole reason a channel carries a role.  Ramping a throttle down is a slew
 * limit on stopping; a surface has no safe direction to hurry towards.
 */
TEST_CASE(the_role_decides_which_direction_is_safe)
{
    fresh();
    outputs_set_role(&o, 0, OUT_ROLE_THROTTLE);
    outputs_set_slew(&o, 0, 500u);          /* half of span per second */
    outputs_set_role(&o, 1, OUT_ROLE_SURFACE);
    outputs_set_slew(&o, 1, 500u);
    outputs_arm(&o, true, 1000u);

    /* Commanded every hundred milliseconds for a second, the way a caller
     * does.  Stepping a whole second without commanding would be testing the
     * timeout instead, and it would pass by going to rest. */
    for (uint32_t t = 1100u; t <= 2000u; t += 100u) {
        outputs_set(&o, 0, 1000u, t);
        outputs_set(&o, 1, 1000u, t);
        outputs_step(&o, t);
    }
    CHECK_EQ(outputs_actual(&o, 0), 500u);  /* both ramp up alike */
    CHECK_EQ(outputs_actual(&o, 1), 1000u); /* from center, so it arrived */

    /* Then down.  The throttle goes at once; the surface is ramped. */
    outputs_set(&o, 0, 0u, 2000u);
    outputs_set(&o, 1, 0u, 2000u);
    outputs_step(&o, 2100u);                /* a tenth of a second */
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_actual(&o, 1), 950u);
}

/* A slew slow enough that a step lands under one unit must still move, or the
 * output never arrives and nothing says why. */
TEST_CASE(a_slow_slew_still_moves)
{
    fresh();
    outputs_set_slew(&o, 0, 1u);            /* one unit per second */
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 1000u, 1000u);
    const uint16_t was = outputs_actual(&o, 0);
    /* A millisecond is a thousandth of a unit: carried, not yet moved. */
    outputs_step(&o, 1001u);
    CHECK_EQ(outputs_actual(&o, 0), was);
    /* And a thousand of those milliseconds is the unit.  Stepped one at a
     * time, so it is the carry that gets there and not one long step.  The
     * command is refreshed each pass to keep the channel out of its own
     * timeout, which is what a host driving an output does. */
    for (uint32_t t = 1002u; t <= 2000u; ++t) {
        outputs_set(&o, 0, 1000u, t);
        outputs_step(&o, t);
    }
    CHECK_EQ(outputs_actual(&o, 0), (uint16_t)(was + 1u));
}

/*
 * Standing still earns no credit towards the next command.
 *
 * The remainder is carried between steps, so a channel left at its command
 * would otherwise bank a thousandth of a unit per millisecond and spend it
 * the moment a command arrives -- a rate limit that is not one for the first
 * step after any pause.
 */
TEST_CASE(a_stationary_channel_earns_no_slew_credit)
{
    fresh();
    CHECK(outputs_set_slew(&o, 0, 1u));   /* one unit a second */
    outputs_arm(&o, true, 1000u);
    /* Commanded to where it already is, for 999ms. */
    for (uint32_t t = 1001u; t <= 1999u; ++t) {
        outputs_set(&o, 0, OUT_SPAN / 2u, t);
        outputs_step(&o, t);
    }
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);

    /* Then asked to move.  One millisecond at one unit a second is a
     * thousandth of a unit, and none of the 999 before it counts. */
    outputs_set(&o, 0, OUT_SPAN, 2000u);
    outputs_step(&o, 2000u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
}

/*
 * A throttle coming down does not wait for a slew step.
 *
 * Reducing throttle is the safe direction, so it is not ramped -- and the
 * step that rounds to zero must not delay it either.  At SPEED 1% the slew is
 * 20 units a second, which is a fiftieth of a unit in the millisecond a pass
 * takes, so a drop gated behind a non-zero step would wait up to 50ms.
 */
TEST_CASE(a_throttle_coming_down_does_not_wait_for_a_slew_step)
{
    fresh();
    CHECK(outputs_set_role(&o, 0, OUT_ROLE_THROTTLE));
    CHECK(outputs_set_slew(&o, 0, 20u));
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, OUT_SPAN, 1000u);
    /* Inside the timeout, so the ramp runs rather than the channel resting:
     * 400ms at 20 units a second is 8 units up from a throttle's rest of 0. */
    outputs_step(&o, 1400u);
    CHECK_EQ(outputs_actual(&o, 0), 8u);

    /* One millisecond later, commanded to stop.  The slew step for that
     * millisecond is zero; the drop happens anyway. */
    outputs_set(&o, 0, 0u, 1401u);
    outputs_step(&o, 1401u);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
}

/*
 * A long interval is not truncated.
 *
 * The elapsed time is capped only where a longer step would arrive anyway --
 * OUT_SPAN units covers any distance a channel can be from its command -- so
 * an interval well past a minute still delivers every unit it is worth.
 */
TEST_CASE(a_long_step_is_not_truncated)
{
    fresh();
    CHECK(outputs_set_slew(&o, 0, 1u));   /* one unit a second */
    outputs_arm(&o, true, 1000u);
    outputs_step(&o, 1000u);
    /* 61 seconds, with the command refreshed so the channel is not overdue. */
    outputs_set(&o, 0, OUT_SPAN, 62000u);
    outputs_step(&o, 62000u);
    CHECK_EQ(outputs_actual(&o, 0), (uint16_t)(OUT_SPAN / 2u + 61u));
}

/*
 * How often the caller steps does not change the rate.
 *
 * Rounding each step up on its own would deliver at least one unit per call,
 * so 200 units a second rendered as 1000 whenever the caller stepped every
 * millisecond -- which is what the IOmcu's loop does, and what made
 * every SPEED from 1% to 49% on the servo screen move the horn at 50%.
 */
TEST_CASE(the_slew_rate_does_not_follow_the_step_cadence)
{
    fresh();
    CHECK(outputs_set_slew(&o, 0, 200u));
    outputs_arm(&o, true, 1000u);
    for (uint32_t t = 1001u; t <= 1400u; ++t) {
        outputs_set(&o, 0, 1000u, t);
        outputs_step(&o, t);
    }
    /* 400ms at 200 units a second is 80 units, up from the 500 rest. */
    CHECK_EQ(outputs_actual(&o, 0), 580u);
}

/*
 * Two drivers on one pin, and two slots rendering the same channel: the table
 * refuses both.
 */
TEST_CASE(a_pin_belongs_to_one_driver)
{
    fresh();
    CHECK(put_pwm(0, 0, 7));
    /* Same pin, different channel. */
    CHECK(!put_pwm(1, 1, 7));
    /* Same channel, different pin. */
    CHECK(!put_pwm(1, 0, 8));
    /* Both free, so it takes. */
    CHECK(put_pwm(1, 1, 8));

    /* And a slot may always be reconfigured against itself. */
    CHECK(put_pwm(0, 0, 7));
}

/*
 * Which pins exist, and which already carry the CAN (Controller Area Network)
 * controller or the safety line, is a property of the board rather than of
 * the protocol -- and the pin arrives from the host, so it is whatever an
 * operator typed.  A driver bound to the heartbeat input is an output that
 * cannot be seen to be wrong until the interlock stops working.
 */
TEST_CASE(a_reserved_pin_is_refused)
{
    fresh();
    outputs_reserve_pins(&o, (1ull << 3) | (1ull << 8) | (1ull << 9));

    CHECK(!outputs_pin_available(&o, 3));
    CHECK(!outputs_pin_available(&o, 9));
    CHECK(outputs_pin_available(&o, 7));
    /* A pin past the width of the mask does not exist on any board here. */
    CHECK(!outputs_pin_available(&o, OUT_MAX_PIN + 1u));

    CHECK(!put_pwm(0, 0, 3));
    CHECK(!put_pwm(0, 0, 8));
    CHECK(put_pwm(0, 0, 7));

    /* An empty mask is the panel's case: it drives no pin of its own, and
     * nothing it configures may be refused for a reason it cannot know. */
    fresh();
    CHECK(put_pwm(0, 0, 3));
}

TEST_CASE(the_outputs_page_refuses_a_pin_that_does_not_fit_the_field)
{
    uint16_t regs[LINK_OS_ALL] = { 0 };
    outputs_slots_defaults(regs);

    /* The register is sixteen bits and a pin is eight, so 259 would be
     * stored, truncated to 3 at apply, and drive the safety line. */
    const uint16_t pin = 259u;
    CHECK_EQ(outputs_slots_write(regs, LINK_OS_PIN, 1, &pin),
             LINK_NACK_BAD_VALUE);
    const uint16_t ok = 63u;
    CHECK_EQ(outputs_slots_write(regs, LINK_OS_PIN, 1, &ok), 0u);
}

/*
 * PPM (pulse-position modulation) is eight channels on one pin.  The table
 * says so, and the range it claims is the range the conflict check defends.
 */
TEST_CASE(ppm_claims_a_range_of_channels)
{
    fresh();
    const out_slot_t ppm = { .driver = OUT_DRIVER_PPM, .first_channel = 0,
                             .channels = 8, .pin = 5, .rate_hz = 22 };
    CHECK(outputs_configure(&o, 0, &ppm));
    /* Channel five is inside PPM's eight, on a different pin. */
    CHECK(!put_pwm(1, 5, 9));
    /* Channel eight is past them. */
    CHECK(put_pwm(1, 8, 9));

    /* More channels than PPM carries is refused rather than truncated. */
    out_slot_t too_many = ppm;
    too_many.channels = 9;
    CHECK(!outputs_configure(&o, 2, &too_many));
}

/* Bidirectional DShot listens on the pin it drives, so "how many pins" and
 * "is it only an output" are separate questions and the table answers both. */
TEST_CASE(the_table_says_what_a_driver_is_shaped_like)
{
    /* Only bidirectional DShot listens on the pin it drives. */
    CHECK(out_driver(OUT_DRIVER_DSHOT_BIDIR)->reads_back);
    CHECK(!out_driver(OUT_DRIVER_DSHOT)->reads_back);
    CHECK(!out_driver(OUT_DRIVER_PWM)->reads_back);
    /* Only pulse drivers go through the endpoints. */
    CHECK(out_driver(OUT_DRIVER_PWM)->pulsed);
    CHECK(!out_driver(OUT_DRIVER_DSHOT)->pulsed);
    CHECK(!out_driver(OUT_DRIVER_DSHOT_BIDIR)->pulsed);
    CHECK_EQ(out_driver(OUT_DRIVER_PPM)->channels_max, 8);
    CHECK(out_driver(OUT_DRIVER_COUNT) == NULL);
}

/* A rate the driver cannot produce is refused: a servo asked for 2kHz is a
 * configuration mistake, not a fast servo. */
TEST_CASE(a_rate_outside_the_driver_is_refused)
{
    fresh();
    out_slot_t fast = pwm_slot(0, 7);
    fast.rate_hz = 2000;
    CHECK(!outputs_configure(&o, 0, &fast));
    fast.rate_hz = 10;
    CHECK(!outputs_configure(&o, 0, &fast));
}

/*
 * Endpoints are refused and commands are clamped.
 */
TEST_CASE(endpoints_are_refused_and_commands_are_clamped)
{
    fresh();
    CHECK(!outputs_set_endpoints(&o, 0, 100u, 2000u));
    CHECK(!outputs_set_endpoints(&o, 0, 1000u, 9000u));
    CHECK(!outputs_set_endpoints(&o, 0, OUT_FLOOR_US - 1u, 1110u));
    /* Refused, so the defaults still stand. */
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);

    /* A 760us tail servo's travel, 410 to 1110us, is a range. */
    CHECK(outputs_set_endpoints(&o, 0, 410u, 1110u));
    CHECK_EQ(outputs_pulse_us(&o, 0), 760u);
    CHECK(outputs_set_endpoints(&o, 0, 1000u, 2000u));

    outputs_arm(&o, true, 1000u);
    CHECK(outputs_set(&o, 0, 5000u, 1000u));   /* clamped, not refused */
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN);
    CHECK_EQ(outputs_pulse_us(&o, 0), 2000u);
}

/* The pulse is rounded to the nearest microsecond, up and down. */
TEST_CASE(a_pulse_between_its_endpoints_is_rounded_to_the_nearest_us)
{
    CHECK_EQ(out_pulse_of(0u, 900u, 2100u), 900u);
    CHECK_EQ(out_pulse_of(2u, 900u, 2100u), 902u);      /* 902.4 */
    CHECK_EQ(out_pulse_of(3u, 900u, 2100u), 904u);      /* 903.6 */
    CHECK_EQ(out_pulse_of(1u, 1000u, 1500u), 1001u);    /* 1000.5 */
    CHECK_EQ(out_pulse_of(OUT_SPAN, 900u, 2100u), 2100u);

    fresh();
    CHECK(outputs_set_endpoints(&o, 0, 900u, 2100u));
    outputs_arm(&o, true, 1000u);
    CHECK(outputs_set(&o, 0, 3u, 1000u));
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_actual(&o, 0), 3u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 904u);
    CHECK(outputs_set(&o, 0, 2u, 1010u));
    outputs_step(&o, 1020u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 902u);
}

/* An inverted pair is a mistake rather than a range, and it would make the
 * clamp unsatisfiable. */
TEST_CASE(an_inverted_range_is_straightened)
{
    fresh();
    CHECK(outputs_set_endpoints(&o, 0, 1900u, 1100u));
    CHECK_EQ(o.channel[0].min_us, 1100u);
    CHECK_EQ(o.channel[0].max_us, 1900u);
}

/* Endpoints scale the whole span, so the ends land exactly on them. */
TEST_CASE(the_pulse_spans_the_endpoints)
{
    fresh();
    CHECK(outputs_set_endpoints(&o, 0, 1100u, 1900u));
    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 0u, 1000u);
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1100u);
    outputs_set(&o, 0, OUT_SPAN, 1010u);
    outputs_step(&o, 1020u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1900u);
    outputs_set(&o, 0, OUT_SPAN / 2u, 1020u);
    outputs_step(&o, 1030u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);
}

/* Commanding while disarmed is remembered and not emitted, so arming does not
 * pick up a throttle somebody set a minute ago. */
TEST_CASE(a_command_while_disarmed_is_remembered_and_not_emitted)
{
    fresh();
    outputs_set_role(&o, 0, OUT_ROLE_THROTTLE);
    outputs_set(&o, 0, 700u, 1000u);
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(o.channel[0].command, 700u);
    CHECK(!outputs_driving(&o));
}

/*
 * outputs_driving() is the bank's armed flag and asks nothing else.  It does
 * not ask whether a channel is still being commanded -- that is per channel,
 * and it decides what a channel renders rather than whether it renders -- and
 * it cannot ask about the safety line, which the end holding the wire settles
 * before it arms.  A bank armed with every channel past the timeout still
 * drives, and what reaches the pin is the channel's rest: 1500us for a
 * surface across the default 1000 to 2000us endpoints.
 */
TEST_CASE(driving_is_armed_and_asks_nothing_about_commands)
{
    fresh();
    CHECK(!outputs_driving(&o));
    CHECK_EQ(outputs_driving(&o), outputs_armed(&o));

    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 900u, 1000u);
    outputs_step(&o, 1010u);
    CHECK(outputs_driving(&o));
    CHECK_EQ(outputs_actual(&o, 0), 900u);

    /* Every channel past the timeout, and the bank drives on. */
    const uint32_t late = 1000u + OUT_DEFAULT_TIMEOUT_MS;
    outputs_step(&o, late);
    for (uint8_t ch = 0; ch < (uint8_t)OUT_MAX_CHANNELS; ++ch) {
        CHECK(outputs_overdue(&o, ch, late));
    }
    CHECK(outputs_driving(&o));
    CHECK_EQ(outputs_driving(&o), outputs_armed(&o));
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);

    /* A disarm is what stops it. */
    outputs_arm(&o, false, late);
    CHECK(!outputs_driving(&o));
}

/*
 * A re-arm renders the slew's answer, not the command.
 *
 * outputs_arm() refreshes the clock and nothing else; the disarm before it
 * put actual at rest.  With no slew the first step is the whole distance and
 * the pin carries the remembered command for the whole timeout.  With a slew
 * the pin carries a ramp from rest, and a rate too slow to cross the distance
 * inside timeout_ms never gets there: the timeout returns the channel to rest
 * with the command still standing.
 */
TEST_CASE(a_re_arm_ramps_from_rest_when_the_channel_is_slewed)
{
    fresh();
    /* Channel 0 unslewed, channel 1 at 200 units a second: 100 units in the
     * 500ms timeout, against 400 units from rest to the command. */
    CHECK(outputs_set_slew(&o, 1, 200u));

    outputs_arm(&o, true, 1000u);
    outputs_set(&o, 0, 900u, 1000u);
    outputs_set(&o, 1, 900u, 1000u);
    outputs_step(&o, 1001u);
    CHECK_EQ(outputs_actual(&o, 0), 900u);
    /* 200 units a second is a fifth of a unit in a millisecond: carried. */
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);

    /* Disarmed, and still stepped: the loop calls outputs_step() every pass
     * whether the bank is armed or not, so the slew's elapsed time does not
     * count the disarmed gap in one lump. */
    outputs_arm(&o, false, 1001u);
    outputs_step(&o, 2000u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);

    /* Re-armed with both commands still standing.  The arm refreshes the
     * clock and nothing else. */
    outputs_arm(&o, true, 2000u);
    outputs_step(&o, 2001u);
    CHECK_EQ(outputs_actual(&o, 0), 900u);   /* the whole distance at once */
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);

    /* One millisecond before the timeout.  499ms at 200 units a second is
     * 99 units and 800 thousandths, so the ramp stands at 599 of the 900
     * commanded -- inside the header's bound of slew_per_s * timeout_ms /
     * 1000, which is 100 units here. */
    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS - 1u);
    CHECK_EQ(outputs_actual(&o, 0), 900u);
    CHECK_EQ(outputs_actual(&o, 1), 599u);
    CHECK(outputs_actual(&o, 1) - OUT_SPAN / 2u
          <= 200u * OUT_DEFAULT_TIMEOUT_MS / 1000u);

    /* At the timeout both go to rest, the slewed one without ever having
     * rendered what it was commanded.  The bank is still driving. */
    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS);
    CHECK(outputs_overdue(&o, 1, 2000u + OUT_DEFAULT_TIMEOUT_MS));
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);
    CHECK(outputs_driving(&o));
}

/*
 * Rest is the midpoint of the channel's own endpoints, not 1500us.  The
 * default 1000 to 2000us rests at 1500us; the narrow servo the servo screen
 * offers, 660 to 860us, rests at 760us.
 */
TEST_CASE(a_surface_rests_at_the_midpoint_of_its_own_endpoints)
{
    fresh();
    CHECK(outputs_set_endpoints(&o, 1, 660u, 860u));
    outputs_arm(&o, true, 1000u);
    outputs_step(&o, 1000u + OUT_DEFAULT_TIMEOUT_MS);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);
    CHECK_EQ(outputs_pulse_us(&o, 1), 760u);
}

/*
 * The timeout reaches an uncommanded channel every pass and resolves to the
 * rest it already sits at, so the bank keeps driving.  A wrong role is not
 * beyond every command either: the throttle addresses channels by role and
 * passes a surface by, and the CHANNELS page addresses them by index and
 * reaches it.
 */
TEST_CASE(the_timeout_reaches_a_channel_and_leaves_it_driving)
{
    fresh();
    outputs_arm(&o, true, 1000u);
    const uint32_t late = 1000u + OUT_DEFAULT_TIMEOUT_MS;
    outputs_step(&o, late);
    CHECK(outputs_overdue(&o, 0, late));
    CHECK(outputs_driving(&o));
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);

    /* By role: channel 0 is a surface, so a throttle command passes it by. */
    CHECK_EQ(outputs_set_role_channels(&o, OUT_ROLE_THROTTLE,
                                       (uint8_t)OUT_MAX_CHANNELS, OUT_SPAN,
                                       late),
             0u);
    outputs_step(&o, late + 1u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);

    /* By index: the CHANNELS page reaches it whatever its role. */
    uint16_t regs[LINK_CH_ALL] = { 0 };
    outputs_channels_defaults(regs);
    regs[0] = 0u;
    outputs_channels_apply_n(&o, regs, 0u, 1u, late + 1u);
    outputs_step(&o, late + 2u);
    CHECK(!outputs_overdue(&o, 0, late + 2u));
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1000u);
}

/*
 * For the first OUT_DEFAULT_TIMEOUT_MS after an arm, a channel is at its last
 * command rather than at its rest: outputs_arm() stamps every channel's
 * clock, so a command given while disarmed is not overdue.
 */
TEST_CASE(an_arm_makes_a_disarmed_command_fresh_for_the_timeout)
{
    fresh();
    outputs_set(&o, 0, 900u, 1000u);
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);   /* not emitted */

    outputs_arm(&o, true, 2000u);
    outputs_step(&o, 2001u);
    CHECK(!outputs_overdue(&o, 0, 2001u));
    CHECK_EQ(outputs_actual(&o, 0), 900u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1900u);

    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS - 1u);
    CHECK_EQ(outputs_actual(&o, 0), 900u);

    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
}

/* Disarming goes to rest with no ramp: the reason a stop exists is that
 * somebody wants it to have happened already. */
TEST_CASE(disarming_does_not_ramp)
{
    fresh();
    outputs_set_role(&o, 0, OUT_ROLE_THROTTLE);
    outputs_set_slew(&o, 0, 10u);           /* a hundred seconds end to end */
    outputs_arm(&o, true, 1000u);
    for (uint32_t t = 1400u; t <= 3000u; t += 400u) {
        outputs_set(&o, 0, 1000u, t);
        outputs_step(&o, t);
    }
    CHECK(outputs_actual(&o, 0) > 0u);
    CHECK(outputs_actual(&o, 0) < 1000u);   /* still on the way up */
    outputs_arm(&o, false, 3000u);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
}

/* Changing a role moves where rest is, and an idle channel follows it: a
 * channel left at a throttle's zero after becoming a surface reads as a
 * surface hard over. */
TEST_CASE(a_role_change_moves_rest)
{
    fresh();
    outputs_set_role(&o, 0, OUT_ROLE_THROTTLE);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    outputs_set_role(&o, 0, OUT_ROLE_SURFACE);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
}

/* Nothing addresses a channel or slot that is not there. */
TEST_CASE(out_of_range_is_refused_everywhere)
{
    fresh();
    CHECK(!outputs_set(&o, OUT_MAX_CHANNELS, 500u, 1000u));
    CHECK(!outputs_set_role(&o, OUT_MAX_CHANNELS, OUT_ROLE_SURFACE));
    CHECK(!outputs_set_slew(&o, OUT_MAX_CHANNELS, 10u));
    CHECK(!outputs_set_endpoints(&o, OUT_MAX_CHANNELS, 1000u, 2000u));
    CHECK(!put_pwm(OUT_MAX_SLOTS, 0, 1));
    CHECK(!outputs_set_role(&o, 0, (out_role_t)7));
    CHECK_EQ(outputs_actual(&o, OUT_MAX_CHANNELS), 0u);
    CHECK_EQ(outputs_pulse_us(&o, OUT_MAX_CHANNELS), 0u);

    /* And a null bank is refused rather than followed. */
    CHECK(!outputs_set(NULL, 0, 0, 0));
    CHECK(!outputs_configure(NULL, 0, NULL));
    CHECK(outputs_overdue(NULL, 0, 0));
    CHECK(outputs_overdue(&o, OUT_MAX_CHANNELS, 0));
    CHECK(!outputs_driving(NULL));
    outputs_init(NULL, 0);
    outputs_arm(NULL, true, 0);
    outputs_step(NULL, 0);
    outputs_all_off(NULL);
}

/* A slot cleared with NONE gives its pin and channels back. */
TEST_CASE(clearing_a_slot_frees_what_it_held)
{
    fresh();
    CHECK(put_pwm(0, 0, 7));
    CHECK(!put_pwm(1, 0, 7));
    const out_slot_t none = { .driver = OUT_DRIVER_NONE };
    CHECK(outputs_configure(&o, 0, &none));
    CHECK(put_pwm(1, 0, 7));
}

/* The timeout is wrap-safe: a bench left running for forty-nine days must not
 * decide it has been silent since before the counter turned over. */
TEST_CASE(the_timeout_survives_the_wrap)
{
    const uint32_t near_wrap = (uint32_t)0u - 250u;
    outputs_init(&o, near_wrap);
    outputs_arm(&o, true, near_wrap);
    outputs_set(&o, 0, 800u, near_wrap);
    /* The deadline itself is past the turnover, which is where a naive
     * comparison fires a whole interval early. */
    CHECK(near_wrap + OUT_DEFAULT_TIMEOUT_MS < near_wrap);
    CHECK(!outputs_overdue(&o, 0, near_wrap + 125u));
    CHECK(!outputs_overdue(&o, 0, near_wrap + OUT_DEFAULT_TIMEOUT_MS - 1u));
    CHECK(outputs_overdue(&o, 0, near_wrap + OUT_DEFAULT_TIMEOUT_MS));
}



/* ------------------------------------------------- the pages as outputs */

static uint16_t chan_cfg[LINK_CC_ALL];
static uint16_t slots[LINK_OS_ALL];
static uint16_t chans[LINK_CH_ALL];

static void fresh_pages(void)
{
    fresh();
    outputs_chan_cfg_defaults(chan_cfg);
    outputs_slots_defaults(slots);
    outputs_channels_defaults(chans);
}

/* A whole servo, set up the way the panel sets one up: configure the channel,
 * claim a slot, then command it, and the pulse comes back as microseconds. */
TEST_CASE(a_servo_is_configured_then_commanded)
{
    fresh_pages();
    /* channel 0: surface, no slew, 1000..2000 */
    chan_cfg[LINK_CC_ROLE]   = LINK_CC_ROLE_SURFACE;
    chan_cfg[LINK_CC_MIN_US] = 1000u;
    chan_cfg[LINK_CC_MAX_US] = 2000u;
    CHECK_EQ(outputs_chan_cfg_write(chan_cfg, 0, LINK_CC_STRIDE, chan_cfg), 0);
    outputs_chan_cfg_apply(&o, chan_cfg);

    /* slot 0: PWM (pulse-width modulation) on pin 9, channel 0 */
    slots[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    slots[LINK_OS_PIN]     = 9u;
    slots[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    slots[LINK_OS_RATE_HZ] = 50u;
    CHECK_EQ(outputs_slots_write(slots, 0, LINK_OS_STRIDE, slots), 0);
    outputs_slots_apply(&o, slots);
    CHECK_EQ(o.slot[0].driver, OUT_DRIVER_PWM);
    CHECK_EQ(o.slot[0].pin, 9);

    outputs_arm(&o, true, 1000u);
    const uint16_t probe[] = { 0u, 250u, 500u, 750u, LINK_CH_SPAN };
    const uint16_t want[]  = { 1000u, 1250u, 1500u, 1750u, 2000u };
    for (unsigned i = 0; i < 5; ++i) {
        chans[0] = probe[i];
        CHECK_EQ(outputs_channels_write(chans, 0, 1, chans), 0);
        outputs_channels_apply(&o, chans, 1000u);
        outputs_step(&o, 1010u);
        CHECK_EQ(outputs_pulse_us(&o, 0), want[i]);
    }
}

/* Clearing the slot stops the output; the channel keeps its command but with
 * nothing rendering it that is inert. */
TEST_CASE(clearing_the_slot_stops_the_output)
{
    fresh_pages();
    slots[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    slots[LINK_OS_PIN]     = 9u;
    slots[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    slots[LINK_OS_RATE_HZ] = 50u;
    outputs_slots_apply(&o, slots);
    CHECK_EQ(o.slot[0].driver, OUT_DRIVER_PWM);

    slots[LINK_OS_DRIVER] = LINK_DRIVER_NONE;
    outputs_slots_apply(&o, slots);
    CHECK_EQ(o.slot[0].driver, OUT_DRIVER_NONE);
}

/* A channel config with an impossible endpoint is refused, and the refusal
 * changes nothing. */
TEST_CASE(an_impossible_endpoint_is_refused_atomically)
{
    fresh_pages();
    uint16_t in[LINK_CC_STRIDE] = {
        [LINK_CC_ROLE]   = LINK_CC_ROLE_SURFACE,
        [LINK_CC_SLEW]   = 0u,
        [LINK_CC_MIN_US] = 100u,      /* below the floor */
        [LINK_CC_MAX_US] = 2000u,
    };
    CHECK_EQ(outputs_chan_cfg_write(chan_cfg, 0, LINK_CC_STRIDE, in),
             LINK_NACK_BAD_VALUE);
    /* untouched: still the default range */
    CHECK_EQ(chan_cfg[LINK_CC_MIN_US], LINK_CC_DEFAULT_MIN);

    in[LINK_CC_MIN_US] = 9000u;       /* above the ceiling */
    CHECK_EQ(outputs_chan_cfg_write(chan_cfg, 0, LINK_CC_STRIDE, in),
             LINK_NACK_BAD_VALUE);
    /* an unknown role is refused too */
    in[LINK_CC_MIN_US] = 1000u;
    in[LINK_CC_ROLE]   = 7u;
    CHECK_EQ(outputs_chan_cfg_write(chan_cfg, 0, LINK_CC_STRIDE, in),
             LINK_NACK_BAD_VALUE);
}

TEST_CASE(the_throttle_range_reaches_throttles_and_leaves_surfaces_alone)
{
    /* A page read back from the IOmcu: a motor on channel 0, a servo on
     * channel 1 whose range the SERVO screen named, the rest untouched. */
    fresh_pages();
    chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_ROLE]   = LINK_CC_ROLE_THROTTLE;
    chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_SLEW]   = 40u;
    chan_cfg[1 * LINK_CC_STRIDE + LINK_CC_MIN_US] = 900u;
    chan_cfg[1 * LINK_CC_STRIDE + LINK_CC_MAX_US] = 2100u;
    uint16_t before[LINK_CC_ALL] = { 0 };
    memcpy(before, chan_cfg, sizeof(before));

    CHECK(outputs_chan_cfg_set_throttle_range(chan_cfg, 980u, 2020u));
    CHECK_EQ(chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_MIN_US], 980);
    CHECK_EQ(chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_MAX_US], 2020);
    /* Everything else on the page is as it was, the motor's slew included. */
    for (unsigned i = 0; i < LINK_CC_COUNT; ++i) {
        if (i == 0 * LINK_CC_STRIDE + LINK_CC_MIN_US
            || i == 0 * LINK_CC_STRIDE + LINK_CC_MAX_US) {
            continue;
        }
        if (chan_cfg[i] != before[i]) {
            T_FAIL("register %u moved from %u to %u", i, before[i],
                   chan_cfg[i]);
        }
    }

    /* And the result is a page the IOmcu accepts. */
    uint16_t copy[LINK_CC_ALL] = { 0 };
    memcpy(copy, chan_cfg, sizeof(copy));
    CHECK_EQ(outputs_chan_cfg_write(chan_cfg, 0, LINK_CC_COUNT, copy), 0u);
}

TEST_CASE(a_throttle_range_the_page_would_refuse_changes_nothing)
{
    fresh_pages();
    chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    CHECK(!outputs_chan_cfg_set_throttle_range(chan_cfg, LINK_CC_FLOOR_US - 1u,
                                                2000u));
    CHECK(!outputs_chan_cfg_set_throttle_range(chan_cfg, 1000u, 2600u));
    CHECK(!outputs_chan_cfg_set_throttle_range(chan_cfg, 2000u, 1000u));
    CHECK(!outputs_chan_cfg_set_throttle_range(chan_cfg, 1500u, 1500u));
    CHECK(!outputs_chan_cfg_set_throttle_range(NULL, 1000u, 2000u));
    CHECK_EQ(chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_MIN_US], LINK_CC_DEFAULT_MIN);
    CHECK_EQ(chan_cfg[0 * LINK_CC_STRIDE + LINK_CC_MAX_US], LINK_CC_DEFAULT_MAX);
}

/* An unknown driver number is refused before it reaches the table. */
TEST_CASE(an_unknown_driver_is_refused)
{
    fresh_pages();
    uint16_t in[LINK_OS_STRIDE] = {
        [LINK_OS_DRIVER]  = 99u,
        [LINK_OS_PIN]     = 9u,
        [LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1),
        [LINK_OS_RATE_HZ] = 50u,
    };
    CHECK_EQ(outputs_slots_write(slots, 0, LINK_OS_STRIDE, in),
             LINK_NACK_BAD_VALUE);
    /* and both DShot drivers are known, so they store */
    in[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT;
    CHECK_EQ(outputs_slots_write(slots, 0, LINK_OS_STRIDE, in), 0);
    in[LINK_OS_DRIVER] = LINK_DRIVER_DSHOT_BIDIR;
    CHECK_EQ(outputs_slots_write(slots, 0, LINK_OS_STRIDE, in), 0);
}

/* The slew on the channel-config page is in span units per second, so it
 * reaches the bank without conversion. */
TEST_CASE(the_slew_is_span_units)
{
    fresh_pages();
    chan_cfg[LINK_CC_SLEW] = 500u;    /* half a span per second */
    outputs_chan_cfg_apply(&o, chan_cfg);
    CHECK_EQ(o.channel[0].slew_per_s, 500u);
}

/* PPM claims eight channels on one pin, and the range register carries that. */
TEST_CASE(the_range_register_packs_first_and_count)
{
    fresh_pages();
    slots[LINK_OS_DRIVER]  = LINK_DRIVER_PPM;
    slots[LINK_OS_PIN]     = 5u;
    slots[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 8);
    slots[LINK_OS_RATE_HZ] = 22u;
    CHECK_EQ(LINK_OS_FIRST(slots[LINK_OS_RANGE]), 0);
    CHECK_EQ(LINK_OS_CHANNELS(slots[LINK_OS_RANGE]), 8);
    outputs_slots_apply(&o, slots);
    CHECK_EQ(o.slot[0].driver, OUT_DRIVER_PPM);
    CHECK_EQ(o.slot[0].channels, 8);
}

/* A command past the span is clamped in the store, so a read-back is honest. */
TEST_CASE(a_channel_command_is_clamped_in_place)
{
    fresh_pages();
    const uint16_t in[1] = { 5000u };
    CHECK_EQ(outputs_channels_write(chans, 0, 1, in), 0);
    CHECK_EQ(chans[0], LINK_CH_SPAN);
}

/* Writing off the end of any page is refused. */
TEST_CASE(writing_off_a_page_end_is_refused)
{
    fresh_pages();
    const uint16_t z[4] = { 0, 0, 0, 0 };
    CHECK_EQ(outputs_chan_cfg_write(chan_cfg, LINK_CC_COUNT, 1, z),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(outputs_slots_write(slots, LINK_OS_COUNT, 1, z),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(outputs_channels_write(chans, LINK_CH_COUNT, 1, z),
             LINK_NACK_BAD_RANGE);
    /* and nulls are refused rather than followed */
    CHECK_EQ(outputs_chan_cfg_write(NULL, 0, 1, z), LINK_NACK_BAD_RANGE);
    outputs_chan_cfg_apply(NULL, chan_cfg);
    outputs_slots_apply(&o, NULL);
    outputs_channels_apply(NULL, chans, 0);
}

TEST_CASE(the_throttle_reaches_every_motor_channel_and_no_other)
{
    /*
     * One slider, several pins.  A bench binds an ESC (electronic speed
     * controller) and a servo at once, and the throttle drives the motors
     * without disturbing the surface beside them.
     */
    outputs_t b;
    outputs_init(&b, 0u);
    CHECK(outputs_set_role(&b, 0, OUT_ROLE_THROTTLE));
    CHECK(outputs_set_role(&b, 1, OUT_ROLE_SURFACE));
    CHECK(outputs_set_role(&b, 2, OUT_ROLE_THROTTLE));
    const uint16_t surface_was = OUT_SPAN / 4u;
    CHECK(outputs_set(&b, 1, surface_was, 0u));

    CHECK_EQ(outputs_set_role_channels(&b, OUT_ROLE_THROTTLE,
                                       (uint8_t)LINK_OUT_CHANNELS,
                                       OUT_SPAN / 2u, 10u), 2);
    outputs_arm(&b, true, 10u);
    outputs_step(&b, 10u);
    CHECK_EQ(outputs_actual(&b, 0), OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&b, 2), OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&b, 1), surface_was);
}

TEST_CASE(the_throttle_stops_at_the_page_it_was_given)
{
    /* The bank is wider than the page.  A channel above the limit is not a
     * bound pin, and the fan-out must not reach it. */
    outputs_t b;
    outputs_init(&b, 0u);
    for (uint8_t ch = 0; ch < OUT_MAX_CHANNELS; ++ch) {
        CHECK(outputs_set_role(&b, ch, OUT_ROLE_THROTTLE));
    }
    CHECK_EQ(outputs_set_role_channels(&b, OUT_ROLE_THROTTLE,
                                       (uint8_t)LINK_OUT_CHANNELS,
                                       OUT_SPAN, 5u), LINK_OUT_CHANNELS);
    outputs_arm(&b, true, 5u);
    outputs_step(&b, 5u);
    CHECK_EQ(outputs_actual(&b, LINK_OUT_CHANNELS - 1u), OUT_SPAN);
    /* Never commanded, so it sits at the rest of its role. */
    CHECK_EQ(outputs_actual(&b, LINK_OUT_CHANNELS), 0u);

    /* A limit past the bank is clamped to the bank, and a null bank is not
     * followed. */
    CHECK_EQ(outputs_set_role_channels(&b, OUT_ROLE_THROTTLE, 255u,
                                       OUT_SPAN, 6u), OUT_MAX_CHANNELS);
    CHECK_EQ(outputs_set_role_channels(NULL, OUT_ROLE_THROTTLE, 8u, 0u, 6u),
             0);
}

TEST_CASE(a_channel_write_keeps_only_the_channels_it_named_alive)
{
    /*
     * The timeout is per channel because the pages that write them are
     * written independently.  A servo refreshed at 10Hz to hold its
     * position must not stamp the clock of a surface nobody is driving, or
     * that surface never reaches its rest.
     */
    fresh_pages();
    outputs_t b;
    outputs_init(&b, 0u);
    outputs_arm(&b, true, 0u);

    const uint16_t two[2] = { LINK_CH_SPAN / 4u, LINK_CH_SPAN / 2u };
    CHECK_EQ(outputs_channels_write(chans, 0, 2, two), 0);
    outputs_channels_apply_n(&b, chans, 0u, 2u, 0u);

    /* 600ms later only channel 0 is written again, one register. */
    const uint16_t one[1] = { LINK_CH_SPAN / 4u };
    CHECK_EQ(outputs_channels_write(chans, 0, 1, one), 0);
    outputs_channels_apply_n(&b, chans, 0u, 1u, 600u);

    CHECK(!outputs_overdue(&b, 0, 600u));
    CHECK(outputs_overdue(&b, 1, 600u));

    /* And the one nobody commanded goes to its rest, while the other holds. */
    outputs_step(&b, 600u);
    CHECK_EQ(outputs_actual(&b, 0), OUT_SPAN / 4u);
    CHECK_EQ(outputs_actual(&b, 1), OUT_SPAN / 2u);   /* a surface rests mid */
}

TEST_CASE(a_channel_range_outside_the_page_is_refused_rather_than_wrapped)
{
    fresh_pages();
    outputs_t b;
    outputs_init(&b, 0u);
    /* Past the end, and a count that runs past it: neither may write. */
    outputs_channels_apply_n(&b, chans, (uint8_t)LINK_CH_COUNT, 1u, 10u);
    outputs_channels_apply_n(&b, chans, (uint8_t)(LINK_CH_COUNT - 1u), 8u, 10u);
    outputs_channels_apply_n(NULL, chans, 0u, 1u, 10u);
    outputs_channels_apply_n(&b, NULL, 0u, 1u, 10u);
    /* The whole page still applies through the plain call. */
    outputs_channels_apply(&b, chans, 10u);
    CHECK(!outputs_overdue(&b, 0, 10u));
}

/* ------------------------------------------- the RP2350's PWM pin fold */

/*
 * The slice and channel each GPIO reaches, stated rather than recomputed.
 * These are the numbers the pico-sdk's PWM_GPIO_SLICE_NUM produces, and the
 * IOmcu's PWM driver decides from them which pins may be bound at once.
 */
/*
 * The IOmcu's boot order, in the calls firmware/iomcu/src/main.c makes:
 * the pages get their defaults, the bank is initialised, the configuration is
 * applied, and the channels page is filled from the bank rather than applied
 * to it.  A surface nobody has commanded is then asked for its center, and
 * the first arm holds it there.
 *
 * The page's default is zero, which is a throttle's rest and a surface's low
 * endpoint.  Applied as commands it asks a bound surface for its endpoint,
 * and outputs_arm() restamps every channel's clock, so the staleness timeout
 * cannot return it to center for a further OUT_DEFAULT_TIMEOUT_MS.
 */
TEST_CASE(boot_arms_an_uncommanded_surface_at_its_center)
{
    fresh_pages();
    chan_cfg[LINK_CC_ROLE]   = LINK_CC_ROLE_SURFACE;
    chan_cfg[LINK_CC_MIN_US] = 1000u;
    chan_cfg[LINK_CC_MAX_US] = 2000u;
    outputs_chan_cfg_apply(&o, chan_cfg);

    slots[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    slots[LINK_OS_PIN]     = 9u;
    slots[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    slots[LINK_OS_RATE_HZ] = 50u;
    outputs_slots_apply(&o, slots);

    outputs_channels_from_bank(&o, chans);
    CHECK_EQ(chans[0], OUT_SPAN / 2u);

    outputs_arm(&o, true, 2000u);
    outputs_step(&o, 2001u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);

    /* And it is still there at the far side of the timeout, so nothing has
     * merely been hidden by the staleness rest arriving. */
    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS + 1u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);
}

/*
 * The same bench with a narrow servo: 660..860us, where the low endpoint is
 * the servo's hard stop.  Center is 760us and that is where an uncommanded
 * channel arms.
 */
TEST_CASE(a_narrow_servo_arms_at_its_center_not_its_stop)
{
    fresh_pages();
    chan_cfg[LINK_CC_ROLE]   = LINK_CC_ROLE_SURFACE;
    chan_cfg[LINK_CC_MIN_US] = 660u;
    chan_cfg[LINK_CC_MAX_US] = 860u;
    outputs_chan_cfg_apply(&o, chan_cfg);
    outputs_channels_from_bank(&o, chans);

    outputs_arm(&o, true, 2000u);
    outputs_step(&o, 2001u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 760u);
}

/*
 * The failsafe edge fills the page the same way.  The disarm puts every pin
 * at rest and leaves the commands in place, and the page says what the bank
 * holds: a channel nobody commanded reads its center, and a channel that was
 * commanded reads what it was asked for.  A zeroed page would report the
 * first at its low endpoint while the pin rested at center.
 */
TEST_CASE(a_failsafe_leaves_an_uncommanded_surface_reading_its_center)
{
    fresh_pages();
    chan_cfg[LINK_CC_ROLE]   = LINK_CC_ROLE_SURFACE;
    chan_cfg[LINK_CC_MIN_US] = 1000u;
    chan_cfg[LINK_CC_MAX_US] = 2000u;
    outputs_chan_cfg_apply(&o, chan_cfg);
    outputs_channels_from_bank(&o, chans);

    outputs_arm(&o, true, 2000u);
    CHECK(outputs_set(&o, 0, 800u, 2000u));
    outputs_step(&o, 2001u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1800u);

    outputs_arm(&o, false, 2100u);      /* the failsafe edge */
    outputs_channels_from_bank(&o, chans);
    CHECK_EQ(chans[0], 800u);
    CHECK_EQ(chans[1], OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&o, 0), OUT_SPAN / 2u);
}

/*
 * What the mirror exists to avoid, kept as a case so it is not reintroduced:
 * a zero-filled page applied as commands puts a surface at its endpoint, and
 * an arm holds it there for the whole timeout.
 */
TEST_CASE(a_zero_page_applied_as_commands_reaches_the_endpoint)
{
    fresh_pages();
    chan_cfg[LINK_CC_ROLE]   = LINK_CC_ROLE_SURFACE;
    chan_cfg[LINK_CC_MIN_US] = 1000u;
    chan_cfg[LINK_CC_MAX_US] = 2000u;
    outputs_chan_cfg_apply(&o, chan_cfg);

    outputs_channels_apply(&o, chans, 1500u);   /* chans is all zero */
    outputs_arm(&o, true, 2000u);
    outputs_step(&o, 2001u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1000u);

    /* The arm restamped the clock, so the rest does not arrive until a whole
     * timeout after the arm rather than after the command. */
    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS - 1u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1000u);
    outputs_step(&o, 2000u + OUT_DEFAULT_TIMEOUT_MS);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1500u);
}

/* A throttle's rest is zero, so the mirror leaves it there. */
TEST_CASE(the_mirror_leaves_a_throttle_at_zero)
{
    fresh_pages();
    CHECK_EQ(outputs_set_role(&o, 0, OUT_ROLE_THROTTLE), true);
    outputs_channels_from_bank(&o, chans);
    CHECK_EQ(chans[0], 0u);
    CHECK_EQ(outputs_command(&o, 0), 0u);
}

/* A role change puts the bank's command at the new rest, and the CHANNELS
 * page reads it: the register written under the old role goes.  A channel
 * whose role stays keeps its register. */
TEST_CASE(a_role_change_takes_the_channels_register_to_the_new_rest)
{
    fresh_pages();
    uint16_t was[LINK_CC_ALL] = { 0 };
    chan_cfg[LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    chan_cfg[LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    outputs_chan_cfg_apply(&o, chan_cfg);
    const uint16_t in[2] = { 300u, 800u };
    CHECK_EQ(outputs_channels_write(chans, 0, 2, in), 0);
    outputs_channels_apply_n(&o, chans, 0, 2, 100u);

    memcpy(was, chan_cfg, sizeof(was));
    chan_cfg[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    outputs_chan_cfg_apply(&o, chan_cfg);
    CHECK_EQ(outputs_command(&o, 0), OUT_SPAN / 2u);
    CHECK_EQ(chans[0], 300u);                   /* stale before the follow */
    outputs_channels_follow_roles(&o, was, chan_cfg, chans);
    CHECK_EQ(chans[0], OUT_SPAN / 2u);
    CHECK_EQ(chans[1], 800u);
    CHECK_EQ(outputs_command(&o, 1), 800u);

    /* And back to a throttle: zero. */
    memcpy(was, chan_cfg, sizeof(was));
    chan_cfg[LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    outputs_chan_cfg_apply(&o, chan_cfg);
    outputs_channels_follow_roles(&o, was, chan_cfg, chans);
    CHECK_EQ(chans[0], 0u);

    outputs_channels_follow_roles(NULL, was, chan_cfg, chans);
    outputs_channels_follow_roles(&o, NULL, chan_cfg, chans);
    outputs_channels_follow_roles(&o, was, NULL, chans);
    outputs_channels_follow_roles(&o, was, chan_cfg, NULL);
    CHECK_EQ(chans[1], 800u);
}

/* A stored page is not one a write took: a pin register above 63 is no pin.
 * Narrowed to 8 bits, 258 would bind GPIO 2.  The apply leaves the slot
 * cleared, and the restore sets its driver to 0 with an unknown driver's. */
TEST_CASE(a_stored_slot_with_a_pin_past_the_top_starts_unbound)
{
    fresh_pages();
    slots[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    slots[LINK_OS_PIN]     = 258u;
    slots[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(0, 1);
    slots[LINK_OS_RATE_HZ] = 50u;
    uint16_t *one = &slots[LINK_OS_STRIDE];
    one[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
    one[LINK_OS_PIN]     = 9u;
    one[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(1, 1);
    one[LINK_OS_RATE_HZ] = 50u;
    uint16_t *two = &slots[2 * LINK_OS_STRIDE];
    two[LINK_OS_DRIVER]  = 77u;
    two[LINK_OS_PIN]     = 10u;
    outputs_slots_apply(&o, slots);
    CHECK_EQ(o.slot[0].driver, OUT_DRIVER_NONE);
    CHECK_EQ(o.slot[1].driver, OUT_DRIVER_PWM);
    CHECK_EQ(o.slot[1].pin, 9);
    CHECK_EQ(o.slot[2].driver, OUT_DRIVER_NONE);

    CHECK_EQ(outputs_slots_free_unwritable(slots), 2u);
    CHECK_EQ(slots[LINK_OS_DRIVER], 0u);
    CHECK_EQ(one[LINK_OS_DRIVER], LINK_DRIVER_PWM);
    CHECK_EQ(two[LINK_OS_DRIVER], 0u);
    CHECK_EQ(outputs_slots_free_unwritable(slots), 0u);
    CHECK_EQ(outputs_slots_free_unwritable(NULL), 0u);
}

/* Neither argument is trusted. */
TEST_CASE(the_mirror_refuses_a_null_side)
{
    fresh_pages();
    outputs_channels_from_bank(NULL, chans);
    outputs_channels_from_bank(&o, NULL);
    CHECK_EQ(outputs_command(NULL, 0), 0u);
    CHECK_EQ(outputs_command(&o, (uint8_t)OUT_MAX_CHANNELS), 0u);
}

TEST_CASE(the_pwm_fold_puts_each_pin_on_a_named_slice_and_channel)
{
    static const struct { uint8_t pin, slice, chan; } k[] = {
        {  0u,  0u, 0u }, {  1u,  0u, 1u }, {  2u,  1u, 0u }, {  3u,  1u, 1u },
        { 14u,  7u, 0u }, { 15u,  7u, 1u },
        /* The fold: GP16 lands back on slice 0 channel A, where GP0 is. */
        { 16u,  0u, 0u }, { 17u,  0u, 1u }, { 22u,  3u, 0u }, { 28u,  6u, 0u },
        { 31u,  7u, 1u },
        /* Above GP31 four slices serve sixteen pins, so it folds at eight. */
        { 32u,  8u, 0u }, { 33u,  8u, 1u }, { 39u, 11u, 1u },
        { 40u,  8u, 0u }, { 47u, 11u, 1u },
    };
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        CHECK_EQ(out_pwm_slice_of(k[i].pin), k[i].slice);
        CHECK_EQ(out_pwm_channel_of(k[i].pin), k[i].chan);
    }
    /* Twelve slices of two channels is what the arithmetic has to reach. */
    CHECK_EQ(out_pwm_slice_of(38u), OUT_PWM_SLICES - 1u);
    CHECK_EQ(out_pwm_channel_of(39u), OUT_PWM_CHANNELS - 1u);
}

/*
 * The pairs that share one compare register, which is one pulse width.
 *
 * Every pair named here is two free pins of the IOmcu's own header, so
 * an operator ticking pins on the OUTPUTS page can reach all six.
 */
TEST_CASE(two_header_pins_sixteen_apart_are_one_compare_register)
{
    static const uint8_t k_collide[][2] = {
        {  0u, 16u }, {  1u, 17u }, {  2u, 18u },
        {  4u, 20u }, {  5u, 21u }, {  6u, 22u },
    };
    for (unsigned i = 0; i < sizeof(k_collide) / sizeof(k_collide[0]); ++i) {
        CHECK(out_pwm_same_compare(k_collide[i][0], k_collide[i][1]));
        CHECK(out_pwm_same_compare(k_collide[i][1], k_collide[i][0]));
        CHECK(out_pwm_same_slice(k_collide[i][0], k_collide[i][1]));
    }

    /* The two channels of one slice: one wrap, two compare registers, so a
     * shared frame rate and two independent pulse widths. */
    static const uint8_t k_slice_only[][2] = {
        {  0u,  1u }, {  2u, 19u }, {  6u,  7u }, { 13u, 28u }, { 26u, 27u },
    };
    for (unsigned i = 0; i < sizeof(k_slice_only) / sizeof(k_slice_only[0]);
         ++i) {
        CHECK(out_pwm_same_slice(k_slice_only[i][0], k_slice_only[i][1]));
        CHECK(!out_pwm_same_compare(k_slice_only[i][0], k_slice_only[i][1]));
    }

    /* Different slices share nothing at all. */
    CHECK(!out_pwm_same_slice(0u, 2u));
    CHECK(!out_pwm_same_compare(0u, 2u));
    CHECK(!out_pwm_same_slice(31u, 32u));

    /* A pin against itself is the same register, which is what makes
     * rebinding a pin already bound a question about the pin, not the fold. */
    CHECK(out_pwm_same_compare(7u, 7u));
}

/*
 * The whole fold as one rule: below GP32 a collision is exactly sixteen pins
 * apart, at and above it exactly eight, and nothing crosses between the two
 * ranges.  Stated as the distance rather than as the slice arithmetic, so a
 * wrong divisor or a wrong mask fails here instead of agreeing with itself.
 */
TEST_CASE(the_only_pins_sharing_a_compare_register_are_the_folded_pairs)
{
    for (unsigned a = 0; a < OUT_PWM_GPIOS; ++a) {
        for (unsigned b = a + 1u; b < OUT_PWM_GPIOS; ++b) {
            const bool folded = (b < 32u) ? (b - a == 16u)
                                          : (a >= 32u && b - a == 8u);
            if (out_pwm_same_compare((uint8_t)a, (uint8_t)b) != folded) {
                T_FAIL("GP%u and GP%u: compare sharing is %d, want %d",
                       a, b, (int)out_pwm_same_compare((uint8_t)a, (uint8_t)b),
                       (int)folded);
            }
        }
    }
}

/* A pin the part does not have reaches no register, so it shares none. */
/*
 * The SERVO page: one frame rate for every PWM output whose first channel
 * is a surface.  A throttle, a PPM frame and a DShot bit rate keep their
 * own, and 0 is each slot's own.
 */
TEST_CASE(the_servo_rate_reaches_pwm_surfaces_and_nothing_else)
{
    fresh();
    CHECK(outputs_set_role(&o, 0, OUT_ROLE_SURFACE));
    CHECK(outputs_set_role(&o, 1, OUT_ROLE_THROTTLE));
    CHECK(outputs_set_role(&o, 2, OUT_ROLE_SURFACE));
    CHECK(outputs_set_role(&o, 3, OUT_ROLE_THROTTLE));
    CHECK(put_pwm(0, 0, 4));                   /* surface, slice 2 */
    CHECK(put_pwm(1, 1, 9));                   /* throttle, slice 4 */
    const out_slot_t ppm = { .driver = OUT_DRIVER_PPM, .first_channel = 2,
                             .channels = 1, .pin = 13, .rate_hz = 40 };
    CHECK(outputs_configure(&o, 2, &ppm));
    const out_slot_t dshot = { .driver = OUT_DRIVER_DSHOT, .first_channel = 3,
                               .channels = 1, .pin = 15, .rate_hz = 300 };
    CHECK(outputs_configure(&o, 3, &dshot));

    uint16_t rate[OUT_MAX_SLOTS];
    outputs_slot_rates(&o, 333u, rate);
    CHECK_EQ(rate[0], 333u);
    CHECK_EQ(rate[1], 50u);
    CHECK_EQ(rate[2], 40u);
    CHECK_EQ(rate[3], 300u);
    outputs_slot_rates(&o, 0u, rate);
    CHECK_EQ(rate[0], 50u);
}

/* A rate outside the PWM driver's 40 to 560Hz is refused; 0 and the ends
 * are taken. */
TEST_CASE(a_servo_rate_outside_the_pwm_range_is_refused)
{
    fresh();
    const uint16_t bad[] = { 39u, 561u, 0xFFFFu };
    for (unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK_EQ(outputs_servo_rate_check(&o, bad[i]), LINK_NACK_BAD_VALUE);
    }
    const uint16_t good[] = { 40u, 560u, 0u };
    for (unsigned i = 0; i < sizeof(good) / sizeof(good[0]); ++i) {
        CHECK_EQ(outputs_servo_rate_check(&o, good[i]), 0u);
    }
    CHECK_EQ(outputs_servo_rate_check(NULL, 50u), LINK_NACK_BAD_VALUE);
}

/*
 * The two channels of a slice share a frame rate.  A rate that would move a
 * surface away from the throttle beside it on its slice is refused, and
 * nothing changes; two surfaces on one slice move together, and 0 always
 * goes back.
 */
TEST_CASE(a_servo_rate_that_would_split_a_slice_is_refused)
{
    fresh();
    CHECK(outputs_set_role(&o, 0, OUT_ROLE_SURFACE));
    CHECK(outputs_set_role(&o, 1, OUT_ROLE_THROTTLE));
    CHECK(put_pwm(0, 0, 0));                   /* GP0: slice 0, A */
    CHECK(put_pwm(1, 1, 1));                   /* GP1: slice 0, B */
    CHECK_EQ(outputs_servo_rate_check(&o, 560u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_servo_rate_check(&o, 50u), 0u);   /* no split */
    CHECK_EQ(outputs_servo_rate_check(&o, 0u), 0u);

    CHECK(outputs_set_role(&o, 1, OUT_ROLE_SURFACE));
    CHECK_EQ(outputs_servo_rate_check(&o, 560u), 0u);
    uint16_t rate[OUT_MAX_SLOTS];
    outputs_slot_rates(&o, 560u, rate);
    CHECK_EQ(rate[0], 560u);
    CHECK_EQ(rate[1], 560u);
}

/*
 * Under a SERVO rate, a CHAN_CFG that turns one of two surfaces on a slice
 * into a throttle, or an OUTPUTS page that binds a throttle beside a
 * surface, would split the slice: both are refused.  Neither matters while
 * the rate is each slot's own.
 */
TEST_CASE(a_page_that_would_split_a_slice_under_the_servo_rate_is_refused)
{
    fresh_pages();
    for (unsigned ch = 0; ch < 2u; ++ch) {
        uint16_t *r = &chan_cfg[ch * LINK_CC_STRIDE];
        r[LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    chan_cfg[2 * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    outputs_chan_cfg_apply(&o, chan_cfg);
    for (unsigned sl = 0; sl < 2u; ++sl) {
        uint16_t *r = &slots[sl * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
        r[LINK_OS_PIN]     = (uint16_t)sl;          /* GP0, GP1: slice 0 */
        r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(sl, 1);
        r[LINK_OS_RATE_HZ] = 50u;
    }
    outputs_slots_apply(&o, slots);
    CHECK_EQ(outputs_servo_rate_check(&o, 560u), 0u);

    uint16_t cc[LINK_CC_ALL] = { 0 };
    memcpy(cc, chan_cfg, sizeof(cc));
    cc[1 * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    CHECK_EQ(outputs_chan_cfg_rate_check(&o, cc, 560u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_chan_cfg_rate_check(&o, cc, 0u), 0u);
    CHECK_EQ(outputs_chan_cfg_rate_check(&o, chan_cfg, 560u), 0u);
    CHECK_EQ(o.channel[1].role, OUT_ROLE_SURFACE);   /* the bank untouched */

    /* Slot 1 becomes a throttle on GP1 (channel 2), beside the surface. */
    uint16_t os[LINK_OS_ALL] = { 0 };
    memcpy(os, slots, sizeof(os));
    os[1 * LINK_OS_STRIDE + LINK_OS_RANGE] = LINK_OS_RANGE_OF(2, 1);
    CHECK_EQ(outputs_slots_rate_check(&o, os, 560u), LINK_NACK_BAD_VALUE);
    os[1 * LINK_OS_STRIDE + LINK_OS_PIN] = 4u;     /* GP4: slice 2 */
    CHECK_EQ(outputs_slots_rate_check(&o, os, 560u), 0u);
    CHECK_EQ(o.slot[1].pin, 1u);                   /* the bank untouched */
    CHECK_EQ(outputs_chan_cfg_rate_check(NULL, cc, 560u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_slots_rate_check(&o, NULL, 560u), LINK_NACK_BAD_VALUE);
}

/* ------------------------------------- a pulse no longer than its frame */

/*
 * The longest pulse a frame carries is the frame's last count: one
 * microsecond under the period, rounded down.  0 for a rate of 0 and for a
 * period the sixteen-bit counter cannot hold.
 */
TEST_CASE(the_longest_pulse_is_one_count_under_the_period)
{
    static const struct {
        uint16_t hz;
        uint16_t longest;
    } k[] = {
        { 560u, 1784u },  { 500u, 1999u },  { 400u, 2499u },
        { 333u, 3002u },  { 50u, 19999u },  { 40u, 24999u },
        { 16u, 62499u },  { 15u, 0u },      { 0u, 0u },
        { 65535u, 14u },
    };
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        CHECK_EQ(out_pwm_pulse_max(k[i].hz), k[i].longest);
    }
    /* The pages' ceiling fits every frame up to 400Hz less one count, and
     * the PWM driver's whole range down to its floor. */
    CHECK(LINK_CC_CEILING_US <= out_pwm_pulse_max(333u));
    CHECK(LINK_CC_CEILING_US > out_pwm_pulse_max(400u));
    CHECK(LINK_CC_FLOOR_US <= out_pwm_pulse_max(560u));
}

/* A PWM slot on GP0 rendering channel 0 at @p hz, as the OUTPUTS page
 * writes it. */
static void slot_at(uint16_t *os, unsigned sl, uint16_t pin, unsigned ch,
                    uint16_t driver, uint16_t hz)
{
    uint16_t *r = &os[sl * LINK_OS_STRIDE];
    r[LINK_OS_DRIVER]  = driver;
    r[LINK_OS_PIN]     = pin;
    r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(ch, 1);
    r[LINK_OS_RATE_HZ] = hz;
}

static void range_of(uint16_t *cc, unsigned ch, uint16_t min_us,
                     uint16_t max_us)
{
    cc[ch * LINK_CC_STRIDE + LINK_CC_MIN_US] = min_us;
    cc[ch * LINK_CC_STRIDE + LINK_CC_MAX_US] = max_us;
}

/*
 * A CHAN_CFG page is refused when it would leave an endpoint at or over
 * the period of the PWM output that renders it: at 560Hz (period 1785us)
 * 1784us is taken and 1785 and 1786us refused; at 500Hz (2000us) 1999
 * is taken and 2000 and 2001 refused; at 400Hz (2500us) 2499 is taken
 * and 2500 refused, 2501 being over the ceiling already.  At 333 and 50Hz
 * the ceiling is the limit.  Either end counts, and the bank is not
 * touched by the judging.
 */
TEST_CASE(a_chan_cfg_endpoint_longer_than_its_frame_is_refused)
{
    static const struct {
        uint16_t hz;
        uint16_t period;
    } k[] = { { 560u, 1785u }, { 500u, 2000u }, { 400u, 2500u } };
    for (unsigned i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        fresh_pages();
        slot_at(slots, 0u, 0u, 0u, LINK_DRIVER_PWM, k[i].hz);
        range_of(chan_cfg, 0u, 1000u, 1500u);
        outputs_chan_cfg_apply(&o, chan_cfg);
        outputs_slots_apply(&o, slots);
        CHECK_EQ(o.slot[0].driver, OUT_DRIVER_PWM);

        uint16_t cc[LINK_CC_ALL] = { 0 };
        memcpy(cc, chan_cfg, sizeof(cc));
        range_of(cc, 0u, 1000u, (uint16_t)(k[i].period - 1u));
        CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u), 0u);
        range_of(cc, 0u, 1000u, k[i].period);
        CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u),
                 LINK_NACK_BAD_VALUE);
        CHECK_EQ(o.channel[0].max_us, 1500u);   /* the bank untouched */
        if (k[i].period + 1u <= LINK_CC_CEILING_US) {
            range_of(cc, 0u, 1000u, (uint16_t)(k[i].period + 1u));
            CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u),
                     LINK_NACK_BAD_VALUE);
        } else {
            /* Over the ceiling the write itself refuses it. */
            const uint16_t v = (uint16_t)(k[i].period + 1u);
            CHECK_EQ(outputs_chan_cfg_write(cc, LINK_CC_MAX_US, 1u, &v),
                     LINK_NACK_BAD_VALUE);
        }
        /* A reversed pair is judged by its longer end. */
        range_of(cc, 0u, k[i].period, 1000u);
        CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u),
                 LINK_NACK_BAD_VALUE);
        range_of(cc, 0u, (uint16_t)(k[i].period - 1u), 1000u);
        CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u), 0u);
        /* A channel no PWM slot renders is not judged. */
        range_of(cc, 0u, 1000u, 1500u);
        range_of(cc, 1u, 1000u, 2500u);
        CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u), 0u);
    }
    const uint16_t slow[] = { 333u, 50u };
    for (unsigned i = 0; i < sizeof(slow) / sizeof(slow[0]); ++i) {
        fresh_pages();
        slot_at(slots, 0u, 0u, 0u, LINK_DRIVER_PWM, slow[i]);
        outputs_slots_apply(&o, slots);
        range_of(chan_cfg, 0u, 400u, 2500u);
        CHECK_EQ(outputs_chan_cfg_pulse_check(&o, chan_cfg, NULL, 0u), 0u);
    }
    CHECK_EQ(outputs_chan_cfg_pulse_check(NULL, chan_cfg, NULL, 0u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, NULL, NULL, 0u),
             LINK_NACK_BAD_VALUE);
}

/*
 * An OUTPUTS page is refused when it would run a PWM slot faster than its
 * channel's endpoints allow: 1000 to 2000us is refused at 560 and 500Hz
 * and taken at 499 and 400Hz.  PPM and DShot slots are not judged.  The
 * bank is not touched by the judging.
 */
TEST_CASE(an_outputs_rate_too_fast_for_the_endpoints_is_refused)
{
    fresh_pages();
    outputs_chan_cfg_apply(&o, chan_cfg);   /* 1000 to 2000us */
    uint16_t os[LINK_OS_ALL] = { 0 };
    memcpy(os, slots, sizeof(os));
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_PWM, 560u);
    CHECK_EQ(outputs_slots_pulse_check(&o, os, 0u), LINK_NACK_BAD_VALUE);
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_PWM, 500u);
    CHECK_EQ(outputs_slots_pulse_check(&o, os, 0u), LINK_NACK_BAD_VALUE);
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_PWM, 499u);
    CHECK_EQ(outputs_slots_pulse_check(&o, os, 0u), 0u);
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_PWM, 400u);
    CHECK_EQ(outputs_slots_pulse_check(&o, os, 0u), 0u);
    CHECK_EQ(o.slot[0].driver, OUT_DRIVER_NONE);   /* the bank untouched */
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_DSHOT, 600u);
    CHECK_EQ(outputs_slots_pulse_check(&o, os, 0u), 0u);
    CHECK_EQ(outputs_slots_pulse_check(NULL, os, 0u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_slots_pulse_check(&o, NULL, 0u), LINK_NACK_BAD_VALUE);
}

/*
 * The SERVO page's rate is the one a surface runs at, so it is judged too:
 * a 50Hz surface of 1000 to 2000us refuses 560Hz and takes 499Hz; at
 * 1000 to 1784us it takes 560Hz.  A throttle keeps its own rate.  Going
 * back to 0 is judged as well: a 400Hz surface that took 2500us under a
 * 50Hz SERVO rate refuses 0.  Ports named as channels are judged at the
 * rate given.
 */
TEST_CASE(the_rate_a_surface_runs_at_is_judged_against_its_endpoints)
{
    fresh_pages();
    chan_cfg[1 * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_THROTTLE;
    outputs_chan_cfg_apply(&o, chan_cfg);
    slot_at(slots, 0u, 0u, 0u, LINK_DRIVER_PWM, 50u);   /* surface, slice 0 */
    slot_at(slots, 1u, 4u, 1u, LINK_DRIVER_PWM, 50u);   /* throttle, slice 2 */
    outputs_slots_apply(&o, slots);
    CHECK_EQ(outputs_pulse_check(&o, 0u, 0u, 0u), 0u);
    CHECK_EQ(outputs_pulse_check(&o, 560u, 0u, 0u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_pulse_check(&o, 500u, 0u, 0u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_pulse_check(&o, 499u, 0u, 0u), 0u);

    range_of(chan_cfg, 0u, 1000u, 1784u);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, chan_cfg, NULL, 560u), 0u);
    range_of(chan_cfg, 0u, 1000u, 1785u);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, chan_cfg, NULL, 560u),
             LINK_NACK_BAD_VALUE);
    range_of(chan_cfg, 0u, 1000u, 1784u);
    outputs_chan_cfg_apply(&o, chan_cfg);
    CHECK_EQ(outputs_pulse_check(&o, 560u, 0u, 0u), 0u);   /* throttle: 50Hz */

    /* A bank channel named as a port, at the rate given. */
    CHECK(outputs_set_endpoints(&o, 9u, 1000u, 2000u));
    CHECK_EQ(outputs_pulse_check(&o, 560u, (uint16_t)(1u << 9), 560u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_pulse_check(&o, 0u, (uint16_t)(1u << 9), 50u), 0u);
    CHECK(outputs_set_endpoints(&o, 9u, 410u, 1110u));
    CHECK_EQ(outputs_pulse_check(&o, 560u, (uint16_t)(1u << 9), 560u), 0u);

    /* Back to 0 is a rate too. */
    fresh_pages();
    slot_at(slots, 0u, 0u, 0u, LINK_DRIVER_PWM, 400u);
    outputs_slots_apply(&o, slots);
    range_of(chan_cfg, 0u, 1000u, 2500u);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, chan_cfg, NULL, 50u), 0u);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, chan_cfg, NULL, 0u),
             LINK_NACK_BAD_VALUE);
    outputs_chan_cfg_apply(&o, chan_cfg);
    CHECK_EQ(outputs_pulse_check(&o, 0u, 0u, 0u), LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_pulse_check(&o, 50u, 0u, 0u), 0u);
    CHECK_EQ(outputs_pulse_check(NULL, 0u, 0u, 0u), LINK_NACK_BAD_VALUE);
}

/*
 * A BIND commit puts a CHAN_CFG and an OUTPUTS page in force together, so
 * its CHAN_CFG page is judged with its own slots: 2000us bound at 50Hz
 * in place of a 560Hz tail servo is taken, though the slot in force would
 * refuse it, and 2000us with a 560Hz slot is refused.
 */
TEST_CASE(a_bind_commit_judges_its_pages_together)
{
    fresh_pages();
    range_of(chan_cfg, 0u, 410u, 1110u);
    outputs_chan_cfg_apply(&o, chan_cfg);
    slot_at(slots, 0u, 0u, 0u, LINK_DRIVER_PWM, 560u);
    outputs_slots_apply(&o, slots);
    CHECK_EQ(outputs_pulse_check(&o, 0u, 0u, 0u), 0u);

    uint16_t cc[LINK_CC_ALL] = { 0 };
    uint16_t os[LINK_OS_ALL] = { 0 };
    memcpy(cc, chan_cfg, sizeof(cc));
    memcpy(os, slots, sizeof(os));
    range_of(cc, 0u, 1000u, 2000u);
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_PWM, 50u);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, NULL, 0u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, os, 0u), 0u);
    slot_at(os, 0u, 0u, 0u, LINK_DRIVER_PWM, 560u);
    CHECK_EQ(outputs_chan_cfg_pulse_check(&o, cc, os, 0u),
             LINK_NACK_BAD_VALUE);
    CHECK_EQ(o.slot[0].rate_hz, 560u);   /* the bank untouched */
    CHECK_EQ(o.channel[0].max_us, 1110u);
}

/*
 * A stored OUTPUTS page restored under stored endpoints: a PWM slot whose
 * channel's endpoint does not fit the frame of its own rate starts with
 * driver 0, and the others are kept -- a slot that fits, one at 50Hz with
 * the ceiling, and a DShot slot, whose rate is a bit rate.
 */
TEST_CASE(a_stored_slot_with_a_pulse_longer_than_its_frame_starts_unbound)
{
    fresh_pages();
    range_of(chan_cfg, 0u, 1000u, 2000u);
    range_of(chan_cfg, 1u, 1000u, 1784u);
    range_of(chan_cfg, 2u, 400u, 2500u);
    range_of(chan_cfg, 3u, 1000u, 2000u);
    range_of(chan_cfg, 4u, 1785u, 1000u);
    outputs_chan_cfg_apply(&o, chan_cfg);
    slot_at(slots, 0u, 0u, 0u, LINK_DRIVER_PWM, 560u);   /* 2000 at 560 */
    slot_at(slots, 1u, 4u, 1u, LINK_DRIVER_PWM, 560u);   /* 1784 at 560 */
    slot_at(slots, 2u, 6u, 2u, LINK_DRIVER_PWM, 50u);    /* 2500 at 50 */
    slot_at(slots, 3u, 8u, 3u, LINK_DRIVER_DSHOT, 600u);
    slot_at(slots, 4u, 10u, 4u, LINK_DRIVER_PWM, 560u);  /* reversed 1785 */
    CHECK_EQ(outputs_slots_free_long(&o, slots), 2u);
    CHECK_EQ(slots[0 * LINK_OS_STRIDE + LINK_OS_DRIVER], 0u);
    CHECK_EQ(slots[0 * LINK_OS_STRIDE + LINK_OS_PIN], 0u);
    CHECK_EQ(slots[1 * LINK_OS_STRIDE + LINK_OS_DRIVER], LINK_DRIVER_PWM);
    CHECK_EQ(slots[2 * LINK_OS_STRIDE + LINK_OS_DRIVER], LINK_DRIVER_PWM);
    CHECK_EQ(slots[3 * LINK_OS_STRIDE + LINK_OS_DRIVER], LINK_DRIVER_DSHOT);
    CHECK_EQ(slots[4 * LINK_OS_STRIDE + LINK_OS_DRIVER], 0u);
    CHECK_EQ(slots[4 * LINK_OS_STRIDE + LINK_OS_RATE_HZ], 560u);
    /* What is left passes the check an OUTPUTS write meets. */
    outputs_slots_apply(&o, slots);
    CHECK_EQ(outputs_pulse_check(&o, 0u, 0u, 0u), 0u);
    CHECK_EQ(outputs_slots_free_long(&o, slots), 0u);
    CHECK_EQ(outputs_slots_free_long(NULL, slots), 0u);
    CHECK_EQ(outputs_slots_free_long(&o, NULL), 0u);
}

/*
 * The silicon's verdict on an OUTPUTS write: a slot the write changed, or
 * one it unbound, that the bank holds with a driver and the silicon did not
 * bind refuses the write; a slot left unbound before it does not.
 */
TEST_CASE(an_outputs_write_the_silicon_did_not_bind_is_refused)
{
    fresh_pages();
    for (unsigned sl = 0; sl < 3u; ++sl) {
        uint16_t *r = &slots[sl * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER]  = LINK_DRIVER_PWM;
        r[LINK_OS_PIN]     = (uint16_t)(sl * 4u);
        r[LINK_OS_RANGE]   = LINK_OS_RANGE_OF(sl, 1);
        r[LINK_OS_RATE_HZ] = 50u;
    }
    outputs_slots_apply(&o, slots);
    uint16_t next[LINK_OS_ALL] = { 0 };
    memcpy(next, slots, sizeof(next));

    CHECK_EQ(outputs_slots_changed(slots, next), 0u);
    next[1 * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 55u;
    next[2 * LINK_OS_STRIDE + LINK_OS_RATE_HZ] = 60u;
    CHECK_EQ(outputs_slots_changed(slots, next), 0x06u);
    CHECK_EQ(outputs_slots_changed(NULL, next), 0xFFFFu);

    /* Slots 0 and 1 were bound; slot 2 was left unbound before. */
    const uint8_t before = 0x03u;
    outputs_slots_apply(&o, next);
    uint8_t watch = (uint8_t)(outputs_slots_changed(slots, next) | before);
    CHECK_EQ(outputs_bind_check(&o, watch, 0x07u), 0u);
    /* The changed slot 1 not bound: refused. */
    CHECK_EQ(outputs_bind_check(&o, watch, 0x05u), LINK_NACK_BAD_VALUE);
    /* An unchanged slot 0 that was bound and no longer is: refused. */
    CHECK_EQ(outputs_bind_check(&o, watch, 0x06u), LINK_NACK_BAD_VALUE);
    /* The changed slot 2 not bound: refused, it was changed. */
    CHECK_EQ(outputs_bind_check(&o, watch, 0x03u), LINK_NACK_BAD_VALUE);
    /* A slot nobody touched, unbound before and after: not judged. */
    watch = 0x03u;
    CHECK_EQ(outputs_bind_check(&o, watch, 0x03u), 0u);
    /* A slot without a driver needs no binding. */
    CHECK_EQ(outputs_bind_check(&o, 0xFFu, 0x07u), 0u);
    CHECK_EQ(outputs_bind_check(NULL, 0xFFu, 0xFFu), LINK_NACK_BAD_VALUE);
}

TEST_CASE(a_pin_past_the_bank_reaches_no_slice)
{
    CHECK_EQ(out_pwm_slice_of((uint8_t)OUT_PWM_GPIOS), OUT_PWM_NONE);
    CHECK_EQ(out_pwm_channel_of((uint8_t)OUT_PWM_GPIOS), OUT_PWM_NONE);
    CHECK_EQ(out_pwm_slice_of(255u), OUT_PWM_NONE);
    CHECK(!out_pwm_same_slice((uint8_t)OUT_PWM_GPIOS, 0u));
    CHECK(!out_pwm_same_slice(0u, (uint8_t)OUT_PWM_GPIOS));
    CHECK(!out_pwm_same_compare((uint8_t)OUT_PWM_GPIOS,
                                (uint8_t)OUT_PWM_GPIOS));
    CHECK(!out_pwm_same_compare(255u, 0u));
}

/*
 * Each driver number on the wire reaches the bank as that driver, and reads
 * back from the bank as the number written: one slot per driver on one page.
 */
TEST_CASE(each_driver_number_on_the_wire_is_that_driver_in_the_bank)
{
    static const struct {
        uint16_t     wire;
        out_driver_t bank;
        uint16_t     rate;
        uint16_t     pin;
    } k_slot[] = {
        { LINK_DRIVER_PWM,         OUT_DRIVER_PWM,         50u,  4u },
        { LINK_DRIVER_PPM,         OUT_DRIVER_PPM,         40u,  9u },
        { LINK_DRIVER_DSHOT,       OUT_DRIVER_DSHOT,       300u, 13u },
        { LINK_DRIVER_DSHOT_BIDIR, OUT_DRIVER_DSHOT_BIDIR, 600u, 15u },
        { LINK_DRIVER_SBUS,        OUT_DRIVER_SBUS,        71u,  16u },
    };
    const unsigned n = sizeof(k_slot) / sizeof(k_slot[0]);
    fresh_pages();
    for (unsigned i = 0; i < n; ++i) {
        const uint16_t in[LINK_OS_STRIDE] = {
            [LINK_OS_DRIVER]  = k_slot[i].wire,
            [LINK_OS_PIN]     = k_slot[i].pin,
            [LINK_OS_RANGE]   = LINK_OS_RANGE_OF(i, 1),
            [LINK_OS_RATE_HZ] = k_slot[i].rate,
        };
        CHECK_EQ(outputs_slots_write(slots, (uint8_t)(i * LINK_OS_STRIDE),
                                     LINK_OS_STRIDE, in), 0);
    }
    outputs_slots_apply(&o, slots);
    for (unsigned i = 0; i < n; ++i) {
        CHECK_EQ(o.slot[i].driver, k_slot[i].bank);
        CHECK_EQ(o.slot[i].pin, k_slot[i].pin);
        CHECK_EQ(o.slot[i].rate_hz, k_slot[i].rate);
        CHECK_EQ(link_driver_of(o.slot[i].driver), k_slot[i].wire);
    }
    /* The two DShot drivers differ in the one thing the pin is asked:
     * whether it is read back. */
    CHECK(!out_driver(o.slot[2].driver)->reads_back);
    CHECK(out_driver(o.slot[3].driver)->reads_back);
    /* S.BUS is a pulsed output on one pin with up to 16 channels, at the
     * two rates 71 and 143. */
    CHECK(!out_driver(o.slot[4].driver)->reads_back);
    CHECK(out_driver(o.slot[4].driver)->pulsed);
    CHECK_EQ(out_driver(OUT_DRIVER_SBUS)->channels_min, 1);
    CHECK_EQ(out_driver(OUT_DRIVER_SBUS)->channels_max, 16);
    CHECK_EQ(out_driver(OUT_DRIVER_SBUS)->pins, 1);
    for (unsigned i = n; i < LINK_OUT_SLOTS; ++i) {
        CHECK_EQ(o.slot[i].driver, OUT_DRIVER_NONE);
    }
}

/*
 * A keepalive says a channel is still watched and leaves what it was asked:
 * it holds the silence timeout off for 500ms from its own time, the
 * command and the other channels are as they were, and a channel the bank
 * does not have is refused.
 */
TEST_CASE(a_keepalive_holds_off_the_timeout_and_changes_no_command)
{
    fresh();
    outputs_arm(&o, true, 1000u);
    CHECK(outputs_set(&o, 0, 800u, 1000u));
    CHECK(outputs_set(&o, 1, 300u, 1000u));
    CHECK(outputs_keepalive(&o, 0, 1400u));
    CHECK_EQ(o.channel[0].command, 800u);
    CHECK(!outputs_overdue(&o, 0, 1000u + OUT_DEFAULT_TIMEOUT_MS));
    CHECK(outputs_overdue(&o, 1, 1000u + OUT_DEFAULT_TIMEOUT_MS));
    CHECK(!outputs_overdue(&o, 0, 1400u + OUT_DEFAULT_TIMEOUT_MS - 1u));
    CHECK(outputs_overdue(&o, 0, 1400u + OUT_DEFAULT_TIMEOUT_MS));
    /* The last channel is one; the one past it is not. */
    CHECK(outputs_keepalive(&o, (uint8_t)(OUT_MAX_CHANNELS - 1u), 1400u));
    CHECK(!outputs_overdue(&o, (uint8_t)(OUT_MAX_CHANNELS - 1u), 1899u));
    CHECK(!outputs_keepalive(&o, (uint8_t)OUT_MAX_CHANNELS, 1400u));
    CHECK(!outputs_keepalive(NULL, 0, 1400u));
}

/* ------------------------------------------------------------ arm roles */

#define T_BIT OUT_ROLE_BIT(OUT_ROLE_THROTTLE)
#define S_BIT OUT_ROLE_BIT(OUT_ROLE_SURFACE)

/* A motor on slot 0 (channel 0, GP0) and a servo on slot 1 (channel 1,
 * GP1), both commanded. */
static void motor_and_servo(void)
{
    fresh();
    CHECK(put_pwm(0, 0, 0));
    CHECK(put_pwm(1, 1, 1));
    CHECK(outputs_set_role(&o, 0, OUT_ROLE_THROTTLE));
    CHECK(outputs_set_role(&o, 1, OUT_ROLE_SURFACE));
    CHECK(outputs_set(&o, 0, 700u, 1000u));
    CHECK(outputs_set(&o, 1, 900u, 1000u));
}

/*
 * An arm for the throttle drives the motor and leaves the servo beside it
 * without a pulse, at its rest whatever it was commanded.  The other way
 * round for an arm for the surfaces.
 */
TEST_CASE(an_arm_drives_only_the_roles_it_names)
{
    motor_and_servo();
    outputs_arm_roles(&o, T_BIT, 1000u);
    outputs_step(&o, 1010u);
    CHECK(outputs_armed(&o));
    CHECK(outputs_driving(&o));
    CHECK_EQ(outputs_armed_roles(&o), T_BIT);
    CHECK(outputs_role_armed(&o, OUT_ROLE_THROTTLE));
    CHECK(!outputs_role_armed(&o, OUT_ROLE_SURFACE));
    CHECK(outputs_channel_driving(&o, 0));
    CHECK(!outputs_channel_driving(&o, 1));
    CHECK(outputs_slot_driving(&o, 0));
    CHECK(!outputs_slot_driving(&o, 1));
    CHECK_EQ(outputs_actual(&o, 0), 700u);
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);
    /* The command is kept: what an arm for the surfaces would drive. */
    CHECK_EQ(outputs_command(&o, 1), 900u);

    outputs_arm(&o, false, 1020u);
    CHECK_EQ(outputs_armed_roles(&o), 0u);
    CHECK(!outputs_channel_driving(&o, 0));
    CHECK(!outputs_slot_driving(&o, 0));

    CHECK(outputs_set(&o, 0, 700u, 1030u));
    CHECK(outputs_set(&o, 1, 900u, 1030u));
    outputs_arm_roles(&o, S_BIT, 1030u);
    outputs_step(&o, 1040u);
    CHECK_EQ(outputs_armed_roles(&o), S_BIT);
    CHECK(!outputs_channel_driving(&o, 0));
    CHECK(outputs_channel_driving(&o, 1));
    CHECK(!outputs_slot_driving(&o, 0));
    CHECK(outputs_slot_driving(&o, 1));
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_actual(&o, 1), 900u);
}

/* outputs_arm() is every role, and so is a bank nobody narrowed. */
TEST_CASE(a_plain_arm_is_every_role)
{
    motor_and_servo();
    CHECK_EQ(o.roles, OUT_ROLES_ALL);
    outputs_arm(&o, true, 1000u);
    outputs_step(&o, 1010u);
    CHECK_EQ(outputs_armed_roles(&o), OUT_ROLES_ALL);
    CHECK(outputs_slot_driving(&o, 0));
    CHECK(outputs_slot_driving(&o, 1));
    CHECK_EQ(outputs_actual(&o, 0), 700u);
    CHECK_EQ(outputs_actual(&o, 1), 900u);
    /* And after an arm for one role and a disarm. */
    outputs_arm(&o, false, 1020u);
    outputs_arm_roles(&o, T_BIT, 1030u);
    outputs_arm(&o, false, 1040u);
    outputs_arm(&o, true, 1050u);
    CHECK_EQ(outputs_armed_roles(&o), OUT_ROLES_ALL);
}

/*
 * The limits of the set: 0 disarms, bits past OUT_ROLES_ALL are ignored,
 * and a set of only those is no role and disarms too.
 */
TEST_CASE(an_arm_with_no_role_is_a_disarm)
{
    motor_and_servo();
    outputs_arm_roles(&o, T_BIT, 1000u);
    outputs_arm_roles(&o, 0u, 1010u);
    CHECK(!outputs_armed(&o));
    CHECK_EQ(outputs_actual(&o, 0), 0u);

    outputs_arm_roles(&o, (uint8_t)(S_BIT | 0xF0u), 1020u);
    CHECK_EQ(outputs_armed_roles(&o), S_BIT);
    outputs_arm_roles(&o, 0xF0u, 1030u);
    CHECK(!outputs_armed(&o));
    CHECK_EQ(outputs_armed_roles(&o), 0u);
    /* NULL is nothing, and answers nothing. */
    outputs_arm_roles(NULL, T_BIT, 1040u);
    CHECK_EQ(outputs_armed_roles(NULL), 0u);
    CHECK(!outputs_role_armed(NULL, OUT_ROLE_THROTTLE));
    CHECK(!outputs_channel_driving(NULL, 0));
    CHECK(!outputs_channel_driving(&o, OUT_MAX_CHANNELS));
    CHECK(!outputs_slot_driving(NULL, 0));
    CHECK(!outputs_slot_driving(&o, OUT_MAX_SLOTS));
    /* An empty slot drives nothing armed or not. */
    outputs_arm(&o, true, 1050u);
    CHECK(!outputs_slot_driving(&o, 2));
}

/*
 * A change of set while armed is applied at once: the role that leaves is
 * at rest with no ramp and no carried part-unit, and the role that joins is
 * fresh, as at an arm, however long it sat out.
 */
TEST_CASE(a_role_switch_while_armed_rests_the_old_and_stamps_the_new)
{
    motor_and_servo();
    CHECK(outputs_set_slew(&o, 0, 300u));
    outputs_arm_roles(&o, T_BIT, 1000u);
    for (uint32_t t = 1001u; t <= 1400u; ++t) {
        CHECK(outputs_set(&o, 0, 700u, t));
        outputs_step(&o, t);
    }
    CHECK(outputs_actual(&o, 0) > 0u);
    CHECK(outputs_overdue(&o, 1, 1600u));      /* the servo sat out 600ms */

    outputs_arm_roles(&o, S_BIT, 1600u);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(o.channel[0].slew_rem, 0u);
    CHECK(!outputs_overdue(&o, 1, 1600u));
    outputs_step(&o, 1601u);
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_actual(&o, 1), 900u);

    /* Re-asserting the set is not activity: the servo still times out. */
    for (uint32_t t = 1700u; t <= 2200u; t += 100u) {
        outputs_arm_roles(&o, S_BIT, t);
        outputs_step(&o, t);
    }
    CHECK(outputs_overdue(&o, 1, 2200u));
    CHECK_EQ(outputs_actual(&o, 1), OUT_SPAN / 2u);
}

/*
 * A PPM (pulse-position modulation) frame carries every channel or none.  A
 * slot that mixes roles drives when one of them is armed, with the others
 * held at their rest inside the frame.
 */
TEST_CASE(a_mixed_ppm_frame_drives_with_its_unarmed_channels_at_rest)
{
    fresh();
    const out_slot_t ppm = { .driver = OUT_DRIVER_PPM, .first_channel = 0,
                             .channels = 2, .pin = 5, .rate_hz = 50 };
    CHECK(outputs_configure(&o, 0, &ppm));
    CHECK(outputs_set_role(&o, 0, OUT_ROLE_THROTTLE));
    CHECK(outputs_set(&o, 0, 600u, 1000u));
    CHECK(outputs_set(&o, 1, 950u, 1000u));
    outputs_arm_roles(&o, S_BIT, 1000u);
    outputs_step(&o, 1010u);
    CHECK(outputs_slot_driving(&o, 0));
    CHECK(!outputs_channel_driving(&o, 0));
    CHECK_EQ(outputs_actual(&o, 0), 0u);
    CHECK_EQ(outputs_pulse_us(&o, 0), 1000u);
    CHECK_EQ(outputs_actual(&o, 1), 950u);
}

/*
 * The CONTROL ARM value and the bank's roles: 1 is every role (a panel
 * before 4.18), the role bits name theirs, and a value the page refuses
 * arms nothing.
 */
TEST_CASE(an_arm_value_maps_to_its_roles_and_back)
{
    CHECK_EQ(outputs_arm_roles_of(0u), 0u);
    CHECK_EQ(outputs_arm_roles_of(LINK_ARM_ALL), OUT_ROLES_ALL);
    CHECK_EQ(outputs_arm_roles_of(LINK_ARM_THROTTLE), T_BIT);
    CHECK_EQ(outputs_arm_roles_of(LINK_ARM_SURFACE), S_BIT);
    CHECK_EQ(outputs_arm_roles_of(LINK_ARM_ROLES), OUT_ROLES_ALL);
    CHECK_EQ(outputs_arm_roles_of(LINK_ARM_ALL | LINK_ARM_THROTTLE), 0u);
    CHECK_EQ(outputs_arm_roles_of(0x0008u), 0u);
    CHECK_EQ(outputs_arm_roles_of(0xFFFFu), 0u);

    CHECK_EQ(outputs_arm_value_of(0u), 0u);
    CHECK_EQ(outputs_arm_value_of(T_BIT), LINK_ARM_THROTTLE);
    CHECK_EQ(outputs_arm_value_of(S_BIT), LINK_ARM_SURFACE);
    CHECK_EQ(outputs_arm_value_of(OUT_ROLES_ALL), LINK_ARM_ROLES);
    CHECK_EQ(outputs_arm_value_of(0xF0u), 0u);
    for (uint8_t r = 1u; r <= OUT_ROLES_ALL; ++r) {
        CHECK_EQ(outputs_arm_roles_of(outputs_arm_value_of(r)), r);
    }
}

/*
 * The ARM value the panel writes: 1 to an IOmcu older than minor 18,
 * else the named roles, and 1 again when no role is named.
 */
TEST_CASE(the_panel_writes_the_arm_value_its_coprocessor_understands)
{
    const uint8_t sets[] = { 0u, T_BIT, S_BIT, OUT_ROLES_ALL, 0xF0u };
    const uint16_t want_new[] = { LINK_ARM_ALL, LINK_ARM_THROTTLE,
                                  LINK_ARM_SURFACE, LINK_ARM_ROLES,
                                  LINK_ARM_ALL };
    const uint16_t minors[] = { 0u, 17u, 18u, 19u };
    for (unsigned m = 0; m < sizeof minors / sizeof minors[0]; ++m) {
        for (unsigned i = 0; i < sizeof sets; ++i) {
            const uint16_t got = outputs_arm_value_for(minors[m], sets[i]);
            CHECK_EQ(got, minors[m] < 18u ? LINK_ARM_ALL : want_new[i]);
            CHECK(got != 0u);
        }
    }
}

/*
 * The wire values are what the docs, the CHANGELOG and an older or newer
 * panel state.
 */
_Static_assert(LINK_ARM_ALL == 0x0001u && LINK_ARM_THROTTLE == 0x0002u
               && LINK_ARM_SURFACE == 0x0004u && LINK_ARM_ROLES == 0x0006u,
               "the ARM values are wire values");
_Static_assert(LINK_MINOR_ARM_ROLE == 18u, "role arm starts at minor 18");

/*
 * The restamp at a change of set: only the roles that join are fresh.  An
 * arm after a quiet minute leaves nothing overdue; a role that stays armed
 * and silent keeps its age.
 */
TEST_CASE(a_change_of_set_restamps_only_the_roles_that_join)
{
    outputs_init(&o, 0u);
    CHECK(outputs_set_role(&o, 0, OUT_ROLE_THROTTLE));
    outputs_arm_roles(&o, T_BIT, 60000u);
    CHECK(!outputs_overdue(&o, 0, 60001u));
    outputs_step(&o, 60001u);
    CHECK(!outputs_overdue(&o, 0, 60001u));

    motor_and_servo();
    outputs_arm_roles(&o, T_BIT, 1000u);
    outputs_arm_roles(&o, OUT_ROLES_ALL, 1600u);
    CHECK(outputs_overdue(&o, 0, 1600u));      /* kept its age */
    CHECK(!outputs_overdue(&o, 1, 1600u));     /* joined: fresh */

    motor_and_servo();
    outputs_arm(&o, true, 5000u);
    CHECK(!outputs_overdue(&o, 0, 5000u));
    CHECK(!outputs_overdue(&o, 1, 5000u));
}

/*
 * The predicates stop at the end of the arrays.  Past the last slot the
 * bank's own fields follow, and past the last channel the first slot: both
 * are laid so that reading them would answer true.
 */
TEST_CASE(the_driving_predicates_stop_at_the_array_ends)
{
    motor_and_servo();
    o.timeout_ms = 0x0100u;       /* reads as slot[8]: first 0, one channel */
    outputs_arm_roles(&o, OUT_ROLES_ALL, 1000u);
    CHECK(outputs_channel_driving(&o, 0));
    CHECK(!outputs_channel_driving(&o, OUT_MAX_CHANNELS));
    CHECK(!outputs_slot_driving(&o, OUT_MAX_SLOTS));

    /* A slot reaching past the last channel reads no channel past it; what
     * follows the last channel reads as a surface. */
    fresh();
    o.channel[OUT_MAX_CHANNELS - 1u].role = OUT_ROLE_THROTTLE;
    o.slot[0] = (out_slot_t){ .driver = OUT_DRIVER_PWM,
                              .first_channel = OUT_MAX_CHANNELS - 1u,
                              .channels = 3u, .pin = 5, .rate_hz = 50 };
    outputs_arm_roles(&o, S_BIT, 1000u);
    CHECK(!outputs_slot_driving(&o, 0));
    outputs_arm_roles(&o, T_BIT, 1010u);
    CHECK(outputs_slot_driving(&o, 0));
}

int main(void)
{
    RUN(a_channel_write_keeps_only_the_channels_it_named_alive);
    RUN(a_channel_range_outside_the_page_is_refused_rather_than_wrapped);
    RUN(the_throttle_reaches_every_motor_channel_and_no_other);
    RUN(the_throttle_stops_at_the_page_it_was_given);
    RUN(everything_goes_to_rest_together);
    RUN(silence_stops_every_role);
    RUN(one_quiet_channel_does_not_stop_the_others);
    RUN(re_arming_is_not_activity);
    RUN(the_role_decides_which_direction_is_safe);
    RUN(a_slow_slew_still_moves);
    RUN(the_slew_rate_does_not_follow_the_step_cadence);
    RUN(a_stationary_channel_earns_no_slew_credit);
    RUN(a_long_step_is_not_truncated);
    RUN(a_throttle_coming_down_does_not_wait_for_a_slew_step);
    RUN(a_pin_belongs_to_one_driver);
    RUN(a_reserved_pin_is_refused);
    RUN(the_outputs_page_refuses_a_pin_that_does_not_fit_the_field);
    RUN(ppm_claims_a_range_of_channels);
    RUN(the_table_says_what_a_driver_is_shaped_like);
    RUN(a_rate_outside_the_driver_is_refused);
    RUN(endpoints_are_refused_and_commands_are_clamped);
    RUN(a_pulse_between_its_endpoints_is_rounded_to_the_nearest_us);
    RUN(an_inverted_range_is_straightened);
    RUN(the_pulse_spans_the_endpoints);
    RUN(a_command_while_disarmed_is_remembered_and_not_emitted);
    RUN(driving_is_armed_and_asks_nothing_about_commands);
    RUN(a_re_arm_ramps_from_rest_when_the_channel_is_slewed);
    RUN(a_surface_rests_at_the_midpoint_of_its_own_endpoints);
    RUN(the_timeout_reaches_a_channel_and_leaves_it_driving);
    RUN(an_arm_makes_a_disarmed_command_fresh_for_the_timeout);
    RUN(disarming_does_not_ramp);
    RUN(a_role_change_moves_rest);
    RUN(out_of_range_is_refused_everywhere);
    RUN(clearing_a_slot_frees_what_it_held);
    RUN(the_timeout_survives_the_wrap);
    RUN(a_servo_is_configured_then_commanded);
    RUN(clearing_the_slot_stops_the_output);
    RUN(an_impossible_endpoint_is_refused_atomically);
    RUN(the_throttle_range_reaches_throttles_and_leaves_surfaces_alone);
    RUN(a_throttle_range_the_page_would_refuse_changes_nothing);
    RUN(an_unknown_driver_is_refused);
    RUN(the_slew_is_span_units);
    RUN(the_range_register_packs_first_and_count);
    RUN(a_channel_command_is_clamped_in_place);
    RUN(writing_off_a_page_end_is_refused);
    RUN(boot_arms_an_uncommanded_surface_at_its_center);
    RUN(a_narrow_servo_arms_at_its_center_not_its_stop);
    RUN(a_failsafe_leaves_an_uncommanded_surface_reading_its_center);
    RUN(a_zero_page_applied_as_commands_reaches_the_endpoint);
    RUN(the_mirror_leaves_a_throttle_at_zero);
    RUN(a_role_change_takes_the_channels_register_to_the_new_rest);
    RUN(a_stored_slot_with_a_pin_past_the_top_starts_unbound);
    RUN(the_mirror_refuses_a_null_side);
    RUN(the_pwm_fold_puts_each_pin_on_a_named_slice_and_channel);
    RUN(two_header_pins_sixteen_apart_are_one_compare_register);
    RUN(the_only_pins_sharing_a_compare_register_are_the_folded_pairs);
    RUN(a_pin_past_the_bank_reaches_no_slice);
    RUN(an_outputs_write_the_silicon_did_not_bind_is_refused);
    RUN(the_servo_rate_reaches_pwm_surfaces_and_nothing_else);
    RUN(a_servo_rate_outside_the_pwm_range_is_refused);
    RUN(a_servo_rate_that_would_split_a_slice_is_refused);
    RUN(a_page_that_would_split_a_slice_under_the_servo_rate_is_refused);
    RUN(the_longest_pulse_is_one_count_under_the_period);
    RUN(a_chan_cfg_endpoint_longer_than_its_frame_is_refused);
    RUN(an_outputs_rate_too_fast_for_the_endpoints_is_refused);
    RUN(the_rate_a_surface_runs_at_is_judged_against_its_endpoints);
    RUN(a_bind_commit_judges_its_pages_together);
    RUN(a_stored_slot_with_a_pulse_longer_than_its_frame_starts_unbound);
    RUN(each_driver_number_on_the_wire_is_that_driver_in_the_bank);
    RUN(a_keepalive_holds_off_the_timeout_and_changes_no_command);
    RUN(an_arm_drives_only_the_roles_it_names);
    RUN(a_plain_arm_is_every_role);
    RUN(an_arm_with_no_role_is_a_disarm);
    RUN(a_role_switch_while_armed_rests_the_old_and_stamps_the_new);
    RUN(a_mixed_ppm_frame_drives_with_its_unarmed_channels_at_rest);
    RUN(an_arm_value_maps_to_its_roles_and_back);
    RUN(the_panel_writes_the_arm_value_its_coprocessor_understands);
    RUN(a_change_of_set_restamps_only_the_roles_that_join);
    RUN(the_driving_predicates_stop_at_the_array_ends);
    return test_summary("outputs");
}
