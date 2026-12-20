/*
 * The RX>PWM chip of the band (ui_band.c): shown while the receiver's
 * channels drive PWM outputs, in LIVE and HOLD, with its help bubble.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rx_pass_map.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"

static ui_bench_status_t status(void)
{
    ui_bench_status_t st;

    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.mode = ui_band_mode(true);
    return st;
}

static void feed_state(bool enabled, link_rxp_state_t s)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.enabled = enabled;
    f.state = (uint8_t)s;
    rxp_ui_feed(&f);
}

TEST_CASE(the_chip_stands_in_live_and_hold_and_not_otherwise)
{
    ui_bench_status_t st = status();
    gfx_rect_t r;

    ui_theme_set(UI_THEME_DARK);
    feed_state(true, LINK_RXP_LIVE);
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, &r));
    CHECK(r.w >= 80 && r.h >= 44);
    feed_state(true, LINK_RXP_HOLD);
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, NULL));
    feed_state(true, LINK_RXP_WAIT);
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, NULL));
    feed_state(true, LINK_RXP_FAILSAFE);
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, NULL));
    feed_state(true, LINK_RXP_SILENT);
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, NULL));
    feed_state(false, LINK_RXP_LIVE);
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, NULL));
    rxp_ui_feed(NULL);
    CHECK(!ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, NULL));
}

TEST_CASE(a_tap_finds_the_chip_and_its_bubble_names_what_ends_it)
{
    ui_bench_status_t st = status();
    gfx_rect_t r, help;

    feed_state(true, LINK_RXP_LIVE);
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, &r));
    CHECK_EQ(ui_band_chip_at(&st, r.x + r.w / 2, r.y + r.h / 2),
             UI_BAND_CHIP_RXPWM);
    CHECK(ui_band_help_rect(&st, UI_BAND_CHIP_RXPWM, &help));
    CHECK(help.w > 0 && help.h > 60);
}

TEST_CASE(the_chip_sits_left_of_link_and_right_of_the_servo_chip)
{
    ui_bench_status_t st = status();
    gfx_rect_t link, rx, srv;

    st.servo_id = "AB123";
    feed_state(true, LINK_RXP_LIVE);
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_LINK, &link));
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, &rx));
    CHECK(rx.x + rx.w <= link.x);
    if (ui_band_chip_rect(&st, UI_BAND_CHIP_SERVO, &srv)) {
        CHECK(srv.x + srv.w <= rx.x);
    }
}

TEST_CASE(the_chip_wears_the_accent_and_the_band_key_moves_with_it)
{
    ui_bench_status_t st = status();
    gfx_color_t fill = 0, ink = 0;
    const ui_band_stop_t stop = { 0 };
    uint32_t off, on;

    feed_state(false, LINK_RXP_OFF);
    off = ui_band_key("X", false, &st, &stop, false, UI_BAND_GUIDE_NONE);
    feed_state(true, LINK_RXP_LIVE);
    on = ui_band_key("X", false, &st, &stop, false, UI_BAND_GUIDE_NONE);
    CHECK(on != off);
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_RXPWM, &fill, &ink));
    CHECK_EQ(fill, ui_theme_color(UI_C_ACCENT));
    CHECK_EQ(ink, ui_theme_color(UI_C_TEXT_ON_LIGHT));
}

TEST_CASE(the_widest_row_drops_the_chip_rather_than_cross_the_home_tag)
{
    ui_bench_status_t st = status();
    gfx_rect_t r;

    st.armed = true;
    st.armed_roles = UI_ARMED_SERVO;
    st.run_seconds = 36000u;
    st.faults = 0x7Fu;
    st.node = UI_NODE_ARMED;
    st.servo_id = "ZZ99999";
    ui_text_set_language(UI_LANG_DE);
    feed_state(true, LINK_RXP_LIVE);
    if (ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, &r)) {
        CHECK(r.x >= 272);
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_chip_stands_in_live_and_hold_and_not_otherwise);
    RUN(a_tap_finds_the_chip_and_its_bubble_names_what_ends_it);
    RUN(the_chip_sits_left_of_link_and_right_of_the_servo_chip);
    RUN(the_chip_wears_the_accent_and_the_band_key_moves_with_it);
    RUN(the_widest_row_drops_the_chip_rather_than_cross_the_home_tag);
    return test_summary("band_rxpwm");
}
