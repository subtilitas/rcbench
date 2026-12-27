/**
 * @file
 * @brief The bank's two masks for a receiver's pass-through (outputs.h): the
 *         channels a receiver feeds, which take no command from any other
 *         writer, and the channels muted, which carry no pulse and rest while
 *         the arm stays as it is.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "outputs.h"

static outputs_t o;

static void fresh(void)
{
    outputs_init(&o, 1000u);
    outputs_arm(&o, true, 1000u);
}

TEST_CASE(a_fed_channel_takes_a_command_from_the_feed_alone)
{
    fresh();
    outputs_set_fed(&o, 0x0005u, 1000u);
    CHECK(!outputs_set(&o, 0u, 900u, 1001u));
    CHECK(!outputs_set(&o, 2u, 900u, 1001u));
    CHECK(outputs_set(&o, 1u, 900u, 1001u));
    CHECK_EQ(outputs_command(&o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(outputs_command(&o, 1u), 900u);
    /* The role writer reaches the unfed ones and counts them all. */
    (void)outputs_set_role_channels(&o, OUT_ROLE_SURFACE, 4u, 100u, 1002u);
    CHECK_EQ(outputs_command(&o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(outputs_command(&o, 1u), 100u);
    CHECK_EQ(outputs_command(&o, 3u), 100u);
    CHECK(outputs_feed(&o, 0u, 700u, 1003u));
    CHECK_EQ(outputs_command(&o, 0u), 700u);
    CHECK(outputs_feed(&o, 0u, 1001u, 1003u));
    CHECK_EQ(outputs_command(&o, 0u), OUT_SPAN);
    CHECK(!outputs_feed(&o, 1u, 700u, 1003u));
    CHECK(!outputs_feed(&o, 16u, 700u, 1003u));
    CHECK(!outputs_feed(&o, 255u, 700u, 1003u));
    CHECK(!outputs_feed(NULL, 0u, 700u, 1003u));
}

TEST_CASE(a_channel_that_leaves_the_fed_set_goes_to_its_roles_rest)
{
    fresh();
    CHECK(outputs_set_role(&o, 1u, OUT_ROLE_THROTTLE));
    outputs_set_fed(&o, 0x0003u, 1000u);
    CHECK(outputs_feed(&o, 0u, 900u, 1000u));
    CHECK(outputs_feed(&o, 1u, 900u, 1000u));
    outputs_step(&o, 1001u);
    CHECK_EQ(outputs_actual(&o, 0u), 900u);
    outputs_set_fed(&o, 0x0001u, 2000u);
    CHECK_EQ(outputs_command(&o, 1u), 0u);
    CHECK_EQ(outputs_actual(&o, 1u), 0u);
    CHECK_EQ(outputs_command(&o, 0u), 900u);
    outputs_set_fed(&o, 0x0000u, 2001u);
    CHECK_EQ(outputs_command(&o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(outputs_actual(&o, 0u), OUT_SPAN / 2u);
    /* Not overdue: the rest was commanded now. */
    CHECK(!outputs_overdue(&o, 0u, 2001u));
    CHECK(outputs_set(&o, 0u, 300u, 2002u));
    /* The same mask again leaves nothing behind. */
    outputs_set_fed(&o, 0x0000u, 9999u);
    CHECK_EQ(outputs_command(&o, 0u), 300u);
    outputs_set_fed(NULL, 1u, 0u);
}

TEST_CASE(a_muted_channel_is_not_driven_and_rests_with_the_arm_in_place)
{
    fresh();
    outputs_set_fed(&o, 0x000Fu, 1000u);
    CHECK(outputs_feed(&o, 0u, 900u, 1000u));
    CHECK(outputs_feed(&o, 1u, 900u, 1000u));
    outputs_step(&o, 1001u);
    CHECK(outputs_channel_driving(&o, 0u));
    outputs_set_muted(&o, 0x0001u);
    CHECK(!outputs_channel_driving(&o, 0u));
    CHECK(outputs_channel_driving(&o, 1u));
    outputs_step(&o, 1002u);
    CHECK_EQ(outputs_actual(&o, 0u), OUT_SPAN / 2u);
    CHECK_EQ(outputs_pulse_us(&o, 0u), 1500u);
    CHECK_EQ(outputs_actual(&o, 1u), 900u);
    CHECK(outputs_armed(&o));
    CHECK(outputs_driving(&o));
    /* The command is kept: let go, it is where the feed put it. */
    CHECK_EQ(outputs_command(&o, 0u), 900u);
    outputs_set_muted(&o, 0x0000u);
    outputs_step(&o, 1003u);
    CHECK_EQ(outputs_actual(&o, 0u), 900u);
}

TEST_CASE(a_muted_channel_lets_go_from_rest_and_a_slew_ramps_it)
{
    fresh();
    CHECK(outputs_set_slew(&o, 0u, 1000u));
    outputs_set_fed(&o, 0x0001u, 1000u);
    outputs_set_muted(&o, 0x0001u);
    CHECK(outputs_feed(&o, 0u, 1000u, 1000u));
    for (uint32_t t = 1001u; t <= 1100u; ++t) {
        CHECK(outputs_feed(&o, 0u, 1000u, t));
        outputs_step(&o, t);
        CHECK_EQ(outputs_actual(&o, 0u), OUT_SPAN / 2u);
    }
    outputs_set_muted(&o, 0x0000u);
    outputs_step(&o, 1110u);
    /* 10ms at 1000 units a second: 10 units from rest. */
    CHECK_EQ(outputs_actual(&o, 0u), OUT_SPAN / 2u + 10u);
    CHECK(outputs_feed(&o, 0u, 1000u, 1111u));
    outputs_step(&o, 1111u);
    CHECK_EQ(outputs_actual(&o, 0u), OUT_SPAN / 2u + 11u);
}

TEST_CASE(a_muted_slot_renders_no_pulse_and_the_others_do)
{
    const out_slot_t a = { .driver = OUT_DRIVER_PWM, .first_channel = 0u,
                           .channels = 1u, .pin = 2u, .rate_hz = 50u };
    const out_slot_t b = { .driver = OUT_DRIVER_PWM, .first_channel = 1u,
                           .channels = 1u, .pin = 4u, .rate_hz = 50u };

    fresh();
    CHECK(outputs_configure(&o, 0u, &a));
    CHECK(outputs_configure(&o, 1u, &b));
    CHECK(outputs_slot_driving(&o, 0u));
    outputs_set_muted(&o, 0x0001u);
    CHECK(!outputs_slot_driving(&o, 0u));
    CHECK(outputs_slot_driving(&o, 1u));
    /* A mute leaves a disarmed bank as quiet as it was. */
    outputs_arm(&o, false, 2000u);
    CHECK(!outputs_slot_driving(&o, 1u));
    outputs_set_muted(&o, 0x0000u);
    CHECK(!outputs_slot_driving(&o, 0u));
    outputs_set_muted(NULL, 1u);
}

TEST_CASE(a_fed_channel_that_is_not_refreshed_goes_to_rest_at_the_timeout)
{
    fresh();
    outputs_set_fed(&o, 0x0001u, 1000u);
    CHECK(outputs_feed(&o, 0u, 900u, 1000u));
    outputs_step(&o, 1499u);
    CHECK_EQ(outputs_actual(&o, 0u), 900u);
    outputs_step(&o, 1500u);
    CHECK_EQ(outputs_actual(&o, 0u), OUT_SPAN / 2u);
    CHECK(outputs_keepalive(&o, 0u, 1500u));
    outputs_step(&o, 1501u);
    CHECK_EQ(outputs_actual(&o, 0u), 900u);
}

TEST_CASE(a_channel_that_joins_the_fed_set_starts_at_rest_not_at_the_benchs_command)
{
    fresh();
    CHECK(outputs_set(&o, 1u, OUT_SPAN, 1000u));
    outputs_set_fed(&o, 0x0002u, 1001u);
    CHECK_EQ(outputs_command(&o, 1u), OUT_SPAN / 2u);
    /* A channel that stays in the set keeps the receiver's value. */
    CHECK(outputs_feed(&o, 1u, 300u, 1002u));
    outputs_set_fed(&o, 0x0003u, 1003u);
    CHECK_EQ(outputs_command(&o, 1u), 300u);
    CHECK_EQ(outputs_command(&o, 0u), OUT_SPAN / 2u);
}

int main(void)
{
    RUN(a_fed_channel_takes_a_command_from_the_feed_alone);
    RUN(a_channel_that_leaves_the_fed_set_goes_to_its_roles_rest);
    RUN(a_channel_that_joins_the_fed_set_starts_at_rest_not_at_the_benchs_command);
    RUN(a_muted_channel_is_not_driven_and_rests_with_the_arm_in_place);
    RUN(a_muted_channel_lets_go_from_rest_and_a_slew_ramps_it);
    RUN(a_muted_slot_renders_no_pulse_and_the_others_do);
    RUN(a_fed_channel_that_is_not_refreshed_goes_to_rest_at_the_timeout);
    return test_summary("outputs_fed");
}
