/**
 * @file
 * @brief The RX>PWM chip of the band (ui_band.c): shown while the receiver's
 *         channels drive PWM outputs, in LIVE and HOLD, with its help bubble.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "rx_pass_map.h"
#include "servo_screen.h"
#include "splash_screen.h"
#include "ui_footer.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "bolt_look.h"
#include "ui_theme.h"
#include "link_pages_rx.h"
#include "ui_widgets.h"
#include "../../shared/ui/frame/ui_band_test.h"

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

TEST_CASE(the_chip_is_red_while_pulses_go_out_and_plain_before)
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
    CHECK_EQ(fill, ui_theme_color(UI_C_PANEL_SUNK));
    CHECK_EQ(ink, ui_theme_color(UI_C_TEXT));
    /* ARMED with the servo role the pulses go out: red, an outline and the
     * bolt.  An ARM of the motor alone leaves them off. */
    static gfx_color_t px[1024 * UI_BAND_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 1024, UI_BAND_H, 1024);
    static const struct {
        bool    armed;
        uint8_t roles;
        bool    on;
    } k[] = {
        { true, UI_ARMED_SERVO, true },
        { true, UI_ARMED_SERVO | UI_ARMED_MOTOR, true },
        { true, 0u, true },
        { true, UI_ARMED_MOTOR, false },
        { false, 0u, false },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        gfx_rect_t r;
        st.armed = k[i].armed;
        st.armed_roles = k[i].roles;
        CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_RXPWM, NULL, &ink));
        CHECK_EQ(ink == ui_theme_color(UI_C_DANGER), k[i].on);
        ui_band_render(&c, "X", true, &st, NULL, false, UI_BAND_GUIDE_NONE);
        CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, &r));
        CHECK_EQ(bolts_in(&c, r), k[i].on ? 1 : 0);
        CHECK_EQ(gfx_pixel_get(&c, r.x + r.w / 2, r.y)
                     == ui_theme_color(UI_C_DANGER), k[i].on);
    }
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

/** @brief One event of contact @p id at (@p x, @p y), as the panel feeds it. */
static void touch(int x, int y, touch_event_type_t type, uint8_t id)
{
    touch_event_t e;

    memset(&e, 0, sizeof(e));
    e.type = type;
    e.point.id = id;
    e.point.x = (int16_t)x;
    e.point.y = (int16_t)y;
    e.point.strength = 40;
    ui_router_event(&e);
}

/** @brief RECEIVER on the router, the pass-through LIVE, the chip's bubble open. */
static void receiver_with_bubble(bool armed)
{
    ui_bench_status_t st = status();
    rx_pass_feed_t f;
    gfx_rect_t r;

    ui_theme_set(UI_THEME_DARK);
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.enabled = true;
    f.want_on = true;
    f.armed = armed;
    f.armed_own = armed;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    st.armed = armed;
    st.armed_roles = armed ? UI_ARMED_SERVO : 0u;
    ui_router_set_status(&st);
    ui_router_goto(SCREEN_ANALYSER);
    ui_router_tick(0.02f);
    if (ui_band_chip_rect(&st, UI_BAND_CHIP_RXPWM, &r)) {
        touch(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_DOWN, 1u);
        touch(r.x + r.w / 2, r.y + r.h / 2, TOUCH_EVENT_UP, 1u);
    }
}

TEST_CASE(off_and_disarm_act_on_the_press_with_the_chips_bubble_open)
{
    servo_cmd_t c;
    const gfx_rect_t sw = ui_footer_rect(UI_FOOTER_SETTINGS);
    const gfx_rect_t arm = ui_footer_rect(UI_FOOTER_HOLD);

    /* DISARM, the bench ARMED: the press is the screen's and acts. */
    receiver_with_bubble(true);
    while (servo_screen_rx_take(&c)) {
    }
    touch(arm.x + arm.w / 2, UI_BAND_H + arm.y + arm.h / 2,
          TOUCH_EVENT_DOWN, 2u);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    /* OFF, the pass-through on. */
    receiver_with_bubble(false);
    (void)rx_pass_cmd_poll(NULL, NULL);
    touch(sw.x + sw.w / 2, UI_BAND_H + sw.y + sw.h / 2, TOUCH_EVENT_DOWN, 2u);
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
    /* ARM is not a stop: with the bubble open the press only closes it. */
    receiver_with_bubble(false);
    while (servo_screen_rx_take(&c)) {
    }
    touch(arm.x + arm.w / 2, UI_BAND_H + arm.y + arm.h / 2,
          TOUCH_EVENT_DOWN, 2u);
    for (int i = 0; i < 30; ++i) {
        ui_router_tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    touch(arm.x + arm.w / 2, UI_BAND_H + arm.y + arm.h / 2, TOUCH_EVENT_UP, 2u);
}

/** @brief The pills' canvas, px. @{ */
#define PILL_W 200
#define PILL_H 200
/** @} */

/*
 * A pill without a dot is its fill alone but for its label, which stands in
 * the pill's middle (point 17); with a dot the label starts at the inset.  On
 * the amber and red fills of the band's chips a black dot reads as a state of
 * its own.
 */
TEST_CASE(a_pill_without_a_dot_has_its_label_in_the_middle)
{
    gfx_color_t *fb = calloc((size_t)PILL_W * PILL_H, sizeof(gfx_color_t));
    REQUIRE_ALLOC(fb);
    gfx_canvas_t cv;
    gfx_canvas_init(&cv, fb, PILL_W, PILL_H, PILL_W);
    ui_theme_set(UI_THEME_DARK);
    const gfx_color_t fill = ui_theme_color(UI_C_WARN);
    const gfx_color_t ink = ui_fill_ink(fill);
    static const int k_h[2] = { 26, 44 };
    for (int k = 0; k < 2; ++k) {
        const int h = k_h[k];
        const gfx_rect_t a = { 40, 40, 140, (int16_t)h };
        const gfx_rect_t b = { 40, 140, 140, (int16_t)h };
        memset(fb, 0, (size_t)PILL_W * PILL_H * sizeof(gfx_color_t));
        ui_pill_ink(&cv, a, "SAFE", UI_PILL_NO_DOT, fill, ink, 24,
                    UI_FONT_LABEL);
        ui_pill_ink(&cv, b, "SAFE", ui_theme_color(UI_C_OK), fill, ink, 24,
                    UI_FONT_LABEL);
        /* The ring's radius is 7 at most, round x 12. */
        const int cy = a.y + h / 2;
        bool dot = false;
        for (int y = cy - 7; y <= cy + 7; ++y) {
            for (int x = a.x + 12 - 2; x < a.x + 24; ++x) {
                CHECK_EQ(fb[(size_t)y * PILL_W + x], fill);
                dot |= fb[(size_t)(y + 100) * PILL_W + x] != fill;
            }
        }
        CHECK(dot);
        /* The label is the same, moved from the inset to the middle: 4
         * cells of 8px in 140px start at 54. */
        for (int y = cy - 8; y < cy + 8; ++y) {
            for (int x = 14; x < 126; ++x) {
                const int from = x - 54 + 24;
                CHECK_EQ(fb[(size_t)y * PILL_W + a.x + x],
                         from < 24 || x >= 54 + 32
                             ? fill
                             : fb[(size_t)(y + 100) * PILL_W + b.x + from]);
            }
        }
    }
    free(fb);
}

int main(void)
{
    RUN(the_chip_stands_in_live_and_hold_and_not_otherwise);
    RUN(a_tap_finds_the_chip_and_its_bubble_names_what_ends_it);
    RUN(the_chip_sits_left_of_link_and_right_of_the_servo_chip);
    RUN(the_chip_is_red_while_pulses_go_out_and_plain_before);
    RUN(the_widest_row_drops_the_chip_rather_than_cross_the_home_tag);
    RUN(off_and_disarm_act_on_the_press_with_the_chips_bubble_open);
    RUN(a_pill_without_a_dot_has_its_label_in_the_middle);
    return test_summary("band_rxpwm");
}
