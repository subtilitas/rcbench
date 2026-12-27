/**
 * @file
 * @brief A node board's status LED (shared/ncore/ncore_led.c).
 *
 * The failures this is about: a node that advertises and shows nothing,
 * a blue that stays lit and drains the cell, a green that never ends or
 * shows again on every step of a link, a BOOT key window without its
 * prompt, a blink that stops or stutters across the ms clock's wrap, and
 * a colour above the low level.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "ncore_led.h"

#include <stdint.h>

/** Inputs: a central, advertising, the key window. */
static ncore_led_in_t in(bool linked, bool adv, bool key)
{
    const ncore_led_in_t i = { linked, adv, key };
    return i;
}

/** Lit steps of NCORE_LED_STEP_MS from @p t0 over @p ms, colour @p c. */
static unsigned lit_steps(ncore_led_t *l, const ncore_led_in_t *i,
                          uint32_t t0, uint32_t ms, ncore_led_color_t c)
{
    unsigned n = 0u;
    for (uint32_t t = 0u; t < ms; t += NCORE_LED_STEP_MS) {
        const ncore_led_color_t got = ncore_led_step(l, i, t0 + t);
        CHECK(got == c || got == NCORE_LED_OFF);
        n += got == c ? 1u : 0u;
    }
    return n;
}

TEST_CASE(advertising_blinks_blue_100ms_every_2s_starting_lit)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t a = in(false, true, false);
    CHECK_EQ(ncore_led_step(&l, &a, 5000u), NCORE_LED_BLUE);
    CHECK_EQ(ncore_led_step(&l, &a, 5099u), NCORE_LED_BLUE);
    CHECK_EQ(ncore_led_step(&l, &a, 5100u), NCORE_LED_OFF);
    CHECK_EQ(ncore_led_step(&l, &a, 6999u), NCORE_LED_OFF);
    CHECK_EQ(ncore_led_step(&l, &a, 7000u), NCORE_LED_BLUE);
    /* Over 10 periods, 4 steps of 25ms lit in each: 5% of the time. */
    CHECK_EQ(lit_steps(&l, &a, 7000u, 20000u, NCORE_LED_BLUE), 40u);
}

TEST_CASE(a_missed_step_keeps_the_phase)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t a = in(false, true, false);
    (void)ncore_led_step(&l, &a, 0u);
    /* The task stalled for 7.05s: 3 whole periods and 1,050ms. */
    CHECK_EQ(ncore_led_step(&l, &a, 7050u), NCORE_LED_OFF);
    CHECK_EQ(ncore_led_step(&l, &a, 8000u), NCORE_LED_BLUE);
    CHECK_EQ(ncore_led_step(&l, &a, 8100u), NCORE_LED_OFF);
}

TEST_CASE(a_link_shows_green_for_1s_once_then_dark)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t a = in(false, true, false);
    const ncore_led_in_t up = in(true, false, false);
    (void)ncore_led_step(&l, &a, 100u);
    CHECK_EQ(ncore_led_step(&l, &up, 1000u), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &up, 1999u), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &up, 2000u), NCORE_LED_OFF);
    CHECK_EQ(lit_steps(&l, &up, 2000u, 60000u, NCORE_LED_GREEN), 0u);
}

TEST_CASE(a_dropped_link_blinks_blue_at_once_and_the_next_link_is_green)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t a = in(false, true, false);
    const ncore_led_in_t up = in(true, false, false);
    (void)ncore_led_step(&l, &up, 0u);
    (void)ncore_led_step(&l, &up, 5000u);
    CHECK_EQ(ncore_led_step(&l, &a, 5010u), NCORE_LED_BLUE);
    CHECK_EQ(ncore_led_step(&l, &a, 5110u), NCORE_LED_OFF);
    CHECK_EQ(ncore_led_step(&l, &up, 5200u), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &up, 6200u), NCORE_LED_OFF);
}

TEST_CASE(a_link_that_drops_inside_the_green_ends_it)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t up = in(true, false, false);
    const ncore_led_in_t dark = in(false, false, false);
    CHECK_EQ(ncore_led_step(&l, &up, 0u), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &dark, 300u), NCORE_LED_OFF);
    CHECK_EQ(ncore_led_step(&l, &up, 400u), NCORE_LED_GREEN);
}

TEST_CASE(no_central_and_no_advertising_is_dark)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t dark = in(false, false, false);
    CHECK_EQ(lit_steps(&l, &dark, 0u, 10000u, NCORE_LED_BLUE), 0u);
}

TEST_CASE(the_key_window_blinks_white_and_wins_over_the_link)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t up = in(true, false, false);
    const ncore_led_in_t key = in(true, false, true);
    (void)ncore_led_step(&l, &up, 0u);
    CHECK_EQ(ncore_led_step(&l, &key, 500u), NCORE_LED_WHITE);
    CHECK_EQ(ncore_led_step(&l, &key, 599u), NCORE_LED_WHITE);
    CHECK_EQ(ncore_led_step(&l, &key, 600u), NCORE_LED_OFF);
    CHECK_EQ(ncore_led_step(&l, &key, 1000u), NCORE_LED_WHITE);
    /* 30s of window: 60 flashes of 4 steps. */
    CHECK_EQ(lit_steps(&l, &key, 1000u, 30000u, NCORE_LED_WHITE), 240u);
    /* The window ends long after the green: dark. */
    CHECK_EQ(ncore_led_step(&l, &up, 31000u), NCORE_LED_OFF);
}

TEST_CASE(a_key_window_inside_the_green_leaves_the_rest_of_it)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t up = in(true, false, false);
    const ncore_led_in_t key = in(true, false, true);
    (void)ncore_led_step(&l, &up, 0u);
    CHECK_EQ(ncore_led_step(&l, &key, 200u), NCORE_LED_WHITE);
    CHECK_EQ(ncore_led_step(&l, &up, 600u), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &up, 1000u), NCORE_LED_OFF);
}

TEST_CASE(the_patterns_run_on_across_the_clock_wrap)
{
    ncore_led_t l;
    ncore_led_init(&l);
    const ncore_led_in_t a = in(false, true, false);
    const uint32_t t0 = UINT32_MAX - 3000u;
    CHECK_EQ(ncore_led_step(&l, &a, t0), NCORE_LED_BLUE);
    /* 10 periods across the wrap: 4 lit steps in each. */
    CHECK_EQ(lit_steps(&l, &a, t0, 20000u, NCORE_LED_BLUE), 40u);
    CHECK_EQ(ncore_led_step(&l, &a, t0 + 20000u), NCORE_LED_BLUE);
    CHECK_EQ(ncore_led_step(&l, &a, t0 + 20100u), NCORE_LED_OFF);

    const ncore_led_in_t up = in(true, false, false);
    const uint32_t t1 = UINT32_MAX - 500u;
    CHECK_EQ(ncore_led_step(&l, &up, t1), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &up, t1 + 999u), NCORE_LED_GREEN);
    CHECK_EQ(ncore_led_step(&l, &up, t1 + 1000u), NCORE_LED_OFF);
}

TEST_CASE(each_colour_lights_its_channels_at_the_low_level_only)
{
    uint8_t rgb[3];
    ncore_led_rgb(NCORE_LED_OFF, rgb);
    CHECK(rgb[0] == 0u && rgb[1] == 0u && rgb[2] == 0u);
    ncore_led_rgb(NCORE_LED_BLUE, rgb);
    CHECK(rgb[0] == 0u && rgb[1] == 0u && rgb[2] == NCORE_LED_LEVEL);
    ncore_led_rgb(NCORE_LED_GREEN, rgb);
    CHECK(rgb[0] == 0u && rgb[1] == NCORE_LED_LEVEL && rgb[2] == 0u);
    ncore_led_rgb(NCORE_LED_WHITE, rgb);
    CHECK(rgb[0] == NCORE_LED_LEVEL && rgb[1] == NCORE_LED_LEVEL
          && rgb[2] == NCORE_LED_LEVEL);
    CHECK_EQ(NCORE_LED_LEVEL, 8u);
}

int main(void)
{
    RUN(advertising_blinks_blue_100ms_every_2s_starting_lit);
    RUN(a_missed_step_keeps_the_phase);
    RUN(a_link_shows_green_for_1s_once_then_dark);
    RUN(a_dropped_link_blinks_blue_at_once_and_the_next_link_is_green);
    RUN(a_link_that_drops_inside_the_green_ends_it);
    RUN(no_central_and_no_advertising_is_dark);
    RUN(the_key_window_blinks_white_and_wins_over_the_link);
    RUN(a_key_window_inside_the_green_leaves_the_rest_of_it);
    RUN(the_patterns_run_on_across_the_clock_wrap);
    RUN(each_colour_lights_its_channels_at_the_low_level_only);
    return test_summary("ncore_led");
}
