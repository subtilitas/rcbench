/**
 * @file
 * @brief The throttle asked and the throttle sent (firmware/panel/main/
 *        panel_throttle.c, the panel's own code): the clamp at a command and
 *        in a pass without one, the bank's channel, the snapshot's view.
 *
 * Cases:
 * - a_command_goes_out_as_asked_without_a_baseline
 * - a_pass_lowers_the_throttle_without_a_command
 * - a_command_over_the_limit_is_capped_in_the_bank_too
 * - clear_on_a_running_motor_changes_nothing_until_safe
 * - a_disarm_takes_the_asked_throttle_with_it
 * - the_option_off_lets_the_throttle_through
 * - a_stick_position_is_not_held
 * - the_view_reads_0_while_the_throttle_is_not_armed
 *
 * SPDX-License-Identifier: MIT
 */
#include <math.h>
#include <string.h>

#include "greatest.h"

#include "esp_timer.h"
#include "link_pages_control.h"
#include "outputs.h"
#include "panel_bench.h"
#include "panel_control_settings.h"
#include "panel_throttle.h"
#include "settings.h"

outputs_t s_out;
arming_t  s_arm;
uint16_t  s_throttle_hundredths;
throttle_ask_t s_throttle_ask;

int64_t esp_timer_get_time(void) { return 5000000; }

/** @brief The bank's command for the throttle, OUT_SPAN units. */
static uint16_t banked(void)
{
    return s_out.channel[PANEL_CH_THROTTLE].command;
}

/** @brief A BASELINE run handed over by the render loop. */
static void hand_over(uint32_t seq, uint16_t throttle)
{
    const rpm_limit_ref_t r = { .seq = seq, .throttle = throttle,
                                .rpm = 6380u };
    throttle_limit_reference(&r);
}

/** @brief A bench of MOTOR & ESC's, ARMED at 0%, the option as set. */
static void bench(bool on)
{
    settings_set_observer(control_settings_edited);
    settings_init();
    settings_set(SET_BAL_LIMIT, on ? 1.0f : 0.0f);
    control_settings_publish();
    control_settings_take();
    outputs_init(&s_out, now_ms());
    (void)outputs_set_role(&s_out, PANEL_CH_THROTTLE, OUT_ROLE_THROTTLE);
    hand_over(0u, 0u);
    throttle_limit_init();
    throttle_to_zero();
    outputs_arm_roles(&s_out, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), now_ms());
    throttle_limit_service();
}

TEST_CASE(a_command_goes_out_as_asked_without_a_baseline)
{
    static const struct {
        float    pct;
        uint16_t sent;
        uint16_t bank;
    } k[] = {
        { 0.0f, 0u, 0u }, { 0.01f, 1u, 0u }, { 52.0f, 5200u, 520u },
        { 99.99f, 9999u, 1000u }, { 100.0f, 10000u, 1000u },
        { 250.0f, 10000u, 1000u }, { -3.0f, 0u, 0u }, { NAN, 0u, 0u },
    };
    bench(true);
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        throttle_ask(k[i].pct, false);
        CHECK_EQ(s_throttle_hundredths, k[i].sent);
        CHECK_EQ(banked(), k[i].bank);
    }
}

TEST_CASE(a_pass_lowers_the_throttle_without_a_command)
{
    bench(true);
    throttle_ask(64.0f, false);
    CHECK_EQ(s_throttle_hundredths, 6400);
    hand_over(1u, 5200u);
    CHECK_EQ(s_throttle_hundredths, 6400);      /* not before the pass */
    throttle_limit_service();
    CHECK_EQ(s_throttle_hundredths, 5200);
    CHECK_EQ(banked(), 520);
    CHECK_EQ(s_throttle_ask.hundredths, 6400);  /* the bar stands */
    rpm_limit_out_t v;
    throttle_limit_view(&v);
    CHECK_EQ(v.out, 5200);
    CHECK_EQ(v.ceiling, 5200);
    CHECK_EQ(v.rpm, 6380);
    CHECK(v.limited);
}

TEST_CASE(a_command_over_the_limit_is_capped_in_the_bank_too)
{
    bench(true);
    hand_over(1u, 5200u);
    throttle_limit_service();
    throttle_ask(100.0f, false);
    CHECK_EQ(s_throttle_hundredths, 5200);
    CHECK_EQ(banked(), 520);
    throttle_ask(40.0f, false);
    CHECK_EQ(s_throttle_hundredths, 4000);
    CHECK_EQ(banked(), 400);
}

TEST_CASE(clear_on_a_running_motor_changes_nothing_until_safe)
{
    bench(true);
    hand_over(1u, 5200u);
    throttle_ask(64.0f, false);
    hand_over(0u, 0u);
    for (int i = 0; i < 100; ++i) {
        throttle_limit_service();
        CHECK_EQ(s_throttle_hundredths, 5200);
        CHECK_EQ(banked(), 520);
    }
    outputs_arm(&s_out, false, now_ms());
    throttle_to_zero();
    throttle_limit_service();
    CHECK_EQ(s_throttle_hundredths, 0);
    outputs_arm_roles(&s_out, OUT_ROLE_BIT(OUT_ROLE_THROTTLE), now_ms());
    throttle_ask(64.0f, false);
    CHECK_EQ(s_throttle_hundredths, 6400);
}

TEST_CASE(a_disarm_takes_the_asked_throttle_with_it)
{
    bench(true);
    hand_over(1u, 5200u);
    throttle_ask(64.0f, false);
    throttle_to_zero();             /* a disarm, a STOP, an error */
    for (int i = 0; i < 3; ++i) {
        throttle_limit_service();
        CHECK_EQ(s_throttle_hundredths, 0);
        CHECK_EQ(banked(), 0);
    }
}

TEST_CASE(the_option_off_lets_the_throttle_through)
{
    bench(false);
    hand_over(1u, 5200u);
    throttle_ask(64.0f, false);
    throttle_limit_service();
    CHECK_EQ(s_throttle_hundredths, 6400);
    bench(true);
    CHECK(control_settings()->bal_limit);
}

TEST_CASE(a_stick_position_is_not_held)
{
    bench(true);
    hand_over(1u, 5200u);
    throttle_ask(100.0f, true);
    CHECK_EQ(s_throttle_hundredths, 10000);
    throttle_limit_service();
    CHECK_EQ(s_throttle_hundredths, 10000);
    /* And the run after it on LIVE is held again. */
    throttle_to_zero();
    throttle_limit_service();
    rpm_limit_out_t v;
    throttle_limit_view(&v);
    CHECK_EQ(v.ceiling, 5200);
}

TEST_CASE(the_view_reads_0_while_the_throttle_is_not_armed)
{
    bench(true);
    throttle_ask(30.0f, false);
    rpm_limit_out_t v;
    throttle_limit_view(&v);
    CHECK_EQ(v.out, 3000);
    outputs_arm_roles(&s_out, OUT_ROLE_BIT(OUT_ROLE_SURFACE), now_ms());
    throttle_limit_view(&v);
    CHECK_EQ(v.out, 0);
}

int main(void)
{
    RUN(a_command_goes_out_as_asked_without_a_baseline);
    RUN(a_pass_lowers_the_throttle_without_a_command);
    RUN(a_command_over_the_limit_is_capped_in_the_bank_too);
    RUN(clear_on_a_running_motor_changes_nothing_until_safe);
    RUN(a_disarm_takes_the_asked_throttle_with_it);
    RUN(the_option_off_lets_the_throttle_through);
    RUN(a_stick_position_is_not_held);
    RUN(the_view_reads_0_while_the_throttle_is_not_armed);
    return test_summary("panel_throttle");
}
