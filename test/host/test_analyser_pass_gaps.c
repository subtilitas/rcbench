/**
 * @file
 * @brief The RECEIVER screen's pass-through part (analyser_pass.c): the places
 *         the other two suites leave: which feeds show ARM, a second contact
 *         beside the ARM hold, OFF on a press while the line is only asked for,
 *         an ARM refused because a SERVO run holds the surface role, and the
 *         footer and the list for a state, a reason and a pulse width the other
 *         cases do not draw.
 *
 * Cases:
 * - arm_is_shown_only_for_a_linked_iomcu_with_the_page_and_the_switch_on
 * - a_second_contact_leaves_the_arm_hold_alone_and_a_move_inside_keeps_it
 * - the_press_on_the_switch_is_off_while_the_line_is_only_asked_for
 * - a_lift_that_is_no_tap_and_a_move_ask_nothing_of_the_switch
 * - an_arm_held_for_2s_while_a_servo_run_holds_the_role_is_refused
 * - the_signature_follows_a_reversed_row_and_a_pulsing_one
 * - the_footer_names_the_state_a_reason_and_the_wait
 * - a_pulse_is_drawn_in_us_without_a_thousands_mark
 * - the_watch_ends_an_ask_when_the_page_is_gone_and_the_link_is_up
 * - safe_at_names_off_and_disarm_and_nothing_else
 * - a_finger_that_leaves_after_the_hold_fired_keeps_the_press_for_its_lift
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "rx_bound.h"

#include "analyser_pass.h"
#include "analyser_screen.h"
#include "link_pages_rx.h"
#include "rx_cancel.h"
#include "rx_pass_map.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "../../shared/ui/receiver/analyser_pass_test.h"
#include "../../shared/ui/servo/servo_screen_test.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

/** @brief SERVO's own post, as the screen's tests reach it. */
void post(servo_cmd_kind_t kind, uint16_t us);

static gfx_color_t *fb;
static gfx_canvas_t cv;

static rx_pass_feed_t live_feed(bool armed)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    f.enabled = true;
    f.want_on = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    f.armed = armed;
    f.armed_own = armed;
    return f;
}

/* LIVE, ARMED from RECEIVER, output 1 driven from channel 3 at @p us. */
static void drive_ch3(uint16_t us)
{
    rx_pass_feed_t f = live_feed(true);
    rx_link_feed_t line;

    memset(&line, 0, sizeof(line));
    line.status = (uint8_t)RX_LINK_S_RUN;
    line.have = true;
    line.frame.n = 16u;
    line.frame.us[2] = us;
    f.pulsing = 0x0001u;
    f.map[0] = 3u;
    f.min_us[0] = 900u;
    f.max_us[0] = 1900u;
    rxp_ui_feed(&f);
    rxp_ui_line(&line, 0u);
}

static void drain(void)
{
    servo_cmd_t c;

    while (servo_screen_rx_take(&c)) {
    }
    (void)rx_pass_cmd_poll(NULL, NULL);
}

static void fresh(void)
{
    rx_pass_feed_t f = live_feed(false);

    servo_fn_screen(SERVO_FN_LIVE)->reset();
    analyser_pass_reset();
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    rx_bound_mapped();
    rxp_ui_feed(&f);
    analyser_pass_leave();
    drain();
    analyser_pass_cancel();
    (void)analyser_pass_changed();
}

static touch_event_t at(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch_event_t e = { t, { id, (int16_t)(r.x + r.w / 2),
                             (int16_t)(r.y + r.h / 2), 40 }, 0u };

    return e;
}

static gfx_rect_t arm_slot(void)
{
    return ui_footer_rect(UI_FOOTER_HOLD);
}

static long ink(gfx_rect_t r)
{
    long n = 0;

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(size_t)y * W + (size_t)x] != ui_theme_color(UI_C_BG);
        }
    }
    return n;
}

TEST_CASE(arm_is_shown_only_for_a_linked_iomcu_with_the_page_and_the_switch_on)
{
    rx_pass_feed_t f;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

    fresh();
    f = live_feed(false);
    f.has_page = false;                         /* linked, an old IOmcu */
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_event(&d, 0u, 0u));
    f = live_feed(false);
    f.up = false;                               /* page flag, no link */
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_event(&d, 0u, 0u));
    f = live_feed(false);
    f.enabled = false;
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_event(&d, 0u, 0u));
    f = live_feed(false);
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));
    analyser_pass_cancel();
}

TEST_CASE(a_second_contact_leaves_the_arm_hold_alone_and_a_move_inside_keeps_it)
{
    servo_cmd_t c;
    const touch_event_t d1 = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t d2 = at(TOUCH_EVENT_DOWN, arm_slot(), 2u);
    const touch_event_t m1 = at(TOUCH_EVENT_MOVE, arm_slot(), 1u);
    const touch_event_t m2 = at(TOUCH_EVENT_MOVE, arm_slot(), 2u);
    const touch_event_t u2 = at(TOUCH_EVENT_UP, arm_slot(), 2u);

    fresh();
    CHECK(analyser_pass_event(&d1, 0u, 0u));
    CHECK(!analyser_pass_event(&d2, 0u, 0u));   /* the slot is held already */
    CHECK(!analyser_pass_event(&m2, 0u, 0u));   /* not the hold's contact */
    CHECK(!analyser_pass_event(&u2, 0u, 0u));
    CHECK(analyser_pass_event(&m1, 0u, 0u));    /* inside: the hold goes on */
    for (int i = 0; i < 21; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));            /* 2.1s: the ARM is asked */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_ARM);
    analyser_pass_cancel();
}

TEST_CASE(the_press_on_the_switch_is_off_while_the_line_is_only_asked_for)
{
    rx_pass_feed_t f = live_feed(false);
    touch_event_t d;

    fresh();
    f.enabled = false;                          /* asked, not yet open */
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    d = at(TOUCH_EVENT_DOWN, analyser_pass_switch_rect(), 1u);
    CHECK(analyser_pass_stop_press(&d));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);   /* OFF, on the press */
    /* Neither asked nor enabled: the press is no stop. */
    drain();
    f.want_on = false;
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_stop_press(&d));
    /* A press elsewhere, and any event that is no press, are no stop. */
    f = live_feed(true);
    rxp_ui_feed(&f);
    d = at(TOUCH_EVENT_DOWN, (gfx_rect_t){ 10, 100, 20, 20 }, 1u);
    CHECK(!analyser_pass_stop_press(&d));
    d = at(TOUCH_EVENT_MOVE, arm_slot(), 1u);
    CHECK(!analyser_pass_stop_press(&d));
    /* The bench armed by another owner: DISARM is not this screen's. */
    f = live_feed(true);
    f.armed_own = false;
    rxp_ui_feed(&f);
    d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    CHECK(!analyser_pass_stop_press(&d));
    f = live_feed(true);
    rxp_ui_feed(&f);
    CHECK(analyser_pass_stop_press(&d));
    CHECK(servo_screen_rx_take(&(servo_cmd_t){ 0 }));   /* the DISARM */
    drain();
}

TEST_CASE(a_lift_that_is_no_tap_and_a_move_ask_nothing_of_the_switch)
{
    rx_pass_feed_t f = live_feed(false);
    const gfx_rect_t r = analyser_pass_switch_rect();
    touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);
    touch_event_t m = at(TOUCH_EVENT_MOVE, r, 1u);
    touch_event_t u = at(TOUCH_EVENT_UP, r, 1u);

    fresh();
    f.enabled = false;
    f.want_on = false;
    f.state = (uint8_t)LINK_RXP_OFF;
    rxp_ui_feed(&f);
    drain();
    CHECK(analyser_pass_event(&d, 0u, (uint8_t)RXBUS_SBUS));
    CHECK(analyser_pass_event(&m, 0u, (uint8_t)RXBUS_SBUS));
    u.flags = TOUCH_FLAG_NO_TAP;
    CHECK(analyser_pass_event(&u, 0u, (uint8_t)RXBUS_SBUS));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u); /* no ON was asked */
    /* A lift of another contact is not the switch's. */
    CHECK(analyser_pass_event(&d, 0u, (uint8_t)RXBUS_SBUS));
    u = at(TOUCH_EVENT_UP, r, 2u);
    CHECK(!analyser_pass_event(&u, 0u, (uint8_t)RXBUS_SBUS));
    analyser_pass_cancel();
}

TEST_CASE(an_arm_held_for_2s_while_a_servo_run_holds_the_role_is_refused)
{
    servo_cmd_t c;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, arm_slot(), 1u);

    fresh();
    post(SERVO_CMD_ARM, 0u);                    /* SERVO's own ARM stands */
    CHECK(servo_screen_holds_surface_role());
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 25; ++i) {
        analyser_pass_tick(0.1f);
    }
    (void)analyser_pass_event(&u, 0u, 0u);
    /* The screen's wait did not start: no ask of its own is posted, and the
     * one command that stands is SERVO's. */
    CHECK(servo_screen_holds_surface_role());
    while (servo_screen_rx_take(&c)) {
        CHECK(!c.bank || c.kind != SERVO_CMD_ARM);
    }
    analyser_pass_cancel();
    servo_fn_screen(SERVO_FN_LIVE)->reset();
}

TEST_CASE(the_signature_follows_a_reversed_row_and_a_pulsing_one)
{
    rx_pass_feed_t f = live_feed(false);

    fresh();
    CHECK(rxp_map_set(0u, 3u));
    f.pulsing = 0u;
    rxp_ui_feed(&f);
    (void)analyser_pass_changed();
    CHECK(!analyser_pass_changed());
    CHECK(rxp_map_set(0u, (uint16_t)(3u | LINK_RP_MAP_REVERSE)));
    CHECK(analyser_pass_changed());             /* reversed */
    CHECK(!analyser_pass_changed());
    f.pulsing = 0x0001u;
    rxp_ui_feed(&f);
    CHECK(analyser_pass_changed());             /* pulsing */
    drive_ch3(1500u);
    CHECK(analyser_pass_changed());             /* driven */
    drive_ch3(1501u);
    CHECK(analyser_pass_changed());             /* its width */
    drive_ch3(1501u);
    CHECK(!analyser_pass_changed());
    rxp_ui_line(NULL, 0u);
}

TEST_CASE(the_footer_names_the_state_a_reason_and_the_wait)
{
    rx_pass_feed_t f;
    const gfx_rect_t nm = ui_footer_rect(UI_FOOTER_NAME);
    const gfx_rect_t st = arm_slot();

    fresh();
    /* HOLD is a state of a working line: no warning colour. */
    f = live_feed(false);
    f.state = (uint8_t)LINK_RXP_HOLD;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(ink(nm) > 50);
    /* A short reason follows the state on one line. */
    f = live_feed(false);
    f.flags = LINK_RP_F_DROPPED;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(ink(nm) > 50);
    /* In German the reason is short enough to share the line. */
    ui_text_set_language(UI_LANG_DE);
    f = live_feed(false);
    f.flags = LINK_RP_F_MISSING;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(ink(nm) > 50);
    ui_text_set_language(UI_LANG_EN);
    /* Off with the reason of an end: the right slot warns. */
    f = live_feed(false);
    f.enabled = false;
    f.want_on = false;
    f.state = (uint8_t)LINK_RXP_OFF;
    f.reason = (uint8_t)RXP_R_STOP;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(ink(st) > 20);
    /* A silent line. */
    f = live_feed(false);
    f.state = (uint8_t)LINK_RXP_SILENT;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(ink(nm) > 50);
    /* Enabled and no link: the state text in the right slot. */
    f = live_feed(false);
    f.up = false;
    f.state = (uint8_t)LINK_RXP_FAILSAFE;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(ink(st) > 20);
    /* An ARM waiting for the bench says ARMING. */
    {
        const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);

        fresh();
        CHECK(analyser_pass_event(&d, 0u, 0u));
        for (int i = 0; i < 21; ++i) {
            analyser_pass_tick(0.1f);
        }
        memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
        analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
        CHECK(ink(st) > 1000);
        analyser_pass_cancel();
    }
}

/* The list drawn on an empty screen: its pixels. */
static long list_ink(void)
{
    const gfx_rect_t area = { 308, 78, 440, 240 };

    gfx_fill_rect(&cv, 0, 0, W, H, ui_theme_color(UI_C_BG));
    analyser_pass_draw_list(&cv, area.x, area.y);
    return ink(area);
}

/** @brief Whether the list's first row reads output 0 on CH3 with @p val.
 *  @param val the value  @return true when its pixels are that text's */
static bool first_row_reads(const char *val)
{
    static gfx_color_t want[16 * W];
    gfx_canvas_t w;
    char name[8], line[48];

    (void)list_ink();
    rxp_out_name(0u, name, sizeof(name));
    (void)snprintf(line, sizeof(line), TR(RXP_LIST_ROW), name, 3u, val);
    gfx_canvas_init(&w, want, W, 16, W);
    gfx_fill_rect(&w, 0, 0, W, 16, ui_theme_color(UI_C_BG));
    gfx_text(&w, 308, 0, line, UI_FONT_FINE, ui_theme_color(UI_C_TEXT), 1);
    for (int yy = 0; yy < 16; ++yy) {
        if (memcmp(&fb[(size_t)(78 + 28 + yy) * W + 308u],
                   &want[(size_t)yy * W + 308u],
                   27u * 8u * sizeof(gfx_color_t)) != 0) {
            return false;
        }
    }
    return true;
}

/* A pulse as on every other screen, without a thousands mark: in German
 * `1,412us` would read as 1.4us. */
TEST_CASE(a_pulse_is_drawn_in_us_without_a_thousands_mark)
{
    long narrow, none;

    fresh();
    CHECK(rxp_map_set(0u, 3u));
    drive_ch3(1512u);
    CHECK(first_row_reads("1412us"));
    drive_ch3(1000u);
    CHECK(first_row_reads("900us"));
    narrow = list_ink();
    rxp_ui_line(NULL, 0u);                          /* -- */
    none = list_ink();
    CHECK(narrow > none);
    CHECK(none > 100);
}

TEST_CASE(the_watch_ends_an_ask_when_the_page_is_gone_and_the_link_is_up)
{
    rx_pass_feed_t f;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    servo_cmd_t c;

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 21; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));            /* an ARM is out */
    f = live_feed(false);
    f.has_page = false;                         /* the IOmcu lost its page */
    rxp_ui_feed(&f);
    analyser_pass_tick(0.1f);
    CHECK(servo_screen_rx_take(&c));            /* taken back */
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
}

TEST_CASE(safe_at_names_off_and_disarm_and_nothing_else)
{
    rx_pass_feed_t f;
    const gfx_rect_t sw = analyser_pass_switch_rect();
    const gfx_rect_t arm = arm_slot();
    const int sx = sw.x + sw.w / 2, sy = sw.y + sw.h / 2;
    const int ax = arm.x + arm.w / 2, ay = arm.y + arm.h / 2;

    fresh();
    f = live_feed(false);
    f.enabled = false;                          /* asked, not yet open */
    rxp_ui_feed(&f);
    CHECK(analyser_pass_safe_at(sx, sy));       /* OFF */
    f.want_on = false;
    f.enabled = true;                           /* open */
    rxp_ui_feed(&f);
    CHECK(analyser_pass_safe_at(sx, sy));
    f.enabled = false;                          /* neither: ON is not a stop */
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_safe_at(sx, sy));
    CHECK(!analyser_pass_safe_at(ax, ay));
    f = live_feed(false);
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_safe_at(ax, ay));      /* ARM is not a stop */
    f = live_feed(true);
    rxp_ui_feed(&f);
    CHECK(analyser_pass_safe_at(ax, ay));       /* DISARM is */
    CHECK(!analyser_pass_safe_at(ax, ay - 200));
    f.armed_own = false;                        /* armed by another screen */
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_safe_at(ax, ay));
    f = live_feed(true);
    f.enabled = false;                          /* no ARM or DISARM shown */
    f.want_on = false;
    rxp_ui_feed(&f);
    CHECK(!analyser_pass_safe_at(ax, ay));
}

TEST_CASE(a_finger_that_leaves_after_the_hold_fired_keeps_the_press_for_its_lift)
{
    servo_cmd_t c;
    const touch_event_t d = at(TOUCH_EVENT_DOWN, arm_slot(), 1u);
    const touch_event_t away = at(TOUCH_EVENT_MOVE, (gfx_rect_t){ 10, 100, 20, 20 }, 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, (gfx_rect_t){ 10, 100, 20, 20 }, 1u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    for (int i = 0; i < 21; ++i) {
        analyser_pass_tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));            /* the ARM is asked */
    CHECK(analyser_pass_event(&away, 0u, 0u));  /* the hold cannot be left */
    CHECK(analyser_pass_hold_event(&u));        /* its lift is still its own */
    CHECK(!analyser_pass_hold_event(&u));       /* and then it is gone */
    analyser_pass_cancel();
}

int main(void)
{
    RUN(arm_is_shown_only_for_a_linked_iomcu_with_the_page_and_the_switch_on);
    RUN(a_second_contact_leaves_the_arm_hold_alone_and_a_move_inside_keeps_it);
    RUN(the_press_on_the_switch_is_off_while_the_line_is_only_asked_for);
    RUN(a_lift_that_is_no_tap_and_a_move_ask_nothing_of_the_switch);
    RUN(an_arm_held_for_2s_while_a_servo_run_holds_the_role_is_refused);
    RUN(the_signature_follows_a_reversed_row_and_a_pulsing_one);
    RUN(the_footer_names_the_state_a_reason_and_the_wait);
    RUN(a_pulse_is_drawn_in_us_without_a_thousands_mark);
    RUN(the_watch_ends_an_ask_when_the_page_is_gone_and_the_link_is_up);
    RUN(safe_at_names_off_and_disarm_and_nothing_else);
    RUN(a_finger_that_leaves_after_the_hold_fired_keeps_the_press_for_its_lift);
    return test_summary("analyser_pass_gaps");
}
