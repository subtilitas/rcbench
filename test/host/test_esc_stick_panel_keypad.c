/**
 * @file
 * @brief ESC STICK's SETTINGS list and its keypad: the footer's SETTINGS
 * opens the list on a SAFE bench; a tap on a row's value opens the keypad;
 * OK sets the value through settings_set(), the call a "-" or "+" step ends
 * in; a value outside the range is refused with the keypad open; CANCEL and
 * the home tag change nothing; the list closes when the bench arms under it.
 *
 * Cases:
 * - a_tap_on_a_settings_value_opens_its_keypad
 * - the_range_ends_are_taken_and_a_value_past_them_refused
 * - a_digit_past_the_steps_decimals_is_not_typed
 * - a_typed_value_is_the_value_the_steps_reach
 * - cancel_and_the_home_tag_change_nothing
 * - nothing_under_the_keypad_presses
 * - an_armed_bench_closes_the_list_and_refuses_it
 * - the_footers_options_follows_the_bench_while_run_stays_refused
 * - a_lost_press_keeps_what_was_typed
 * - a_scrolled_list_opens_the_row_shown_and_takes_six_digits
 * - a_stop_over_the_keypad_sets_nothing
 *
 * SPDX-License-Identifier: MIT
 */

#include "esc_stick_panel_rig.h"

#include "ui_keypad.h"

/* The keypad's key @p key tapped, in the screen's coordinates. */
static void key(ui_key_t key)
{
    const gfx_rect_t r = ui_keypad_key_rect(esc_stick_panel_keypad(), key);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

/* @p text typed on the keypad, digit by digit; '.' is the point. */
static void type(const char *text)
{
    static const ui_key_t k_digit[10] = {
        UI_KEY_0, UI_KEY_1, UI_KEY_2, UI_KEY_3, UI_KEY_4,
        UI_KEY_5, UI_KEY_6, UI_KEY_7, UI_KEY_8, UI_KEY_9,
    };
    for (const char *p = text; *p != '\0'; ++p) {
        key((*p == '.') ? UI_KEY_DOT : k_digit[*p - '0']);
    }
}

/* The SETTINGS list on the HobbyWing profile, at the defaults. */
static void at_timing_page(void)
{
    fresh();
    descend_to_hobbywing();
    open_settings();
    CHECK(esc_stick_settings_list()->open);
}

/* A tap on setting @p id's value: its keypad. */
static void value(setting_id_t id) { set_tap(id, UI_SL_PART_VALUE); }

TEST_CASE(a_tap_on_a_settings_value_opens_its_keypad)
{
    at_timing_page();
    value(SET_STICK_BEEP_MIN);
    const ui_keypad_t *k = esc_stick_panel_keypad();
    CHECK(k->open);
    CHECK_EQ(esc_stick_panel_keypad_setting(), (int)SET_STICK_BEEP_MIN);
    CHECK_STR_EQ(k->title, ui_setting_label(SET_STICK_BEEP_MIN));
    CHECK_STR_EQ(k->unit, "ms");
    CHECK_NEAR(k->min, 20.0f, 1e-6f);
    CHECK_NEAR(k->max, 2000.0f, 1e-6f);
    CHECK_EQ(k->decimals, 0);
    /* Over the body, above the alert band. */
    CHECK(k->area.y >= 0);
    CHECK(k->area.y + k->area.h <= UI_BODY_H - UI_ALERT_H);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    stick_invalidate();
    scr->render(&cv, 0);
    const gfx_rect_t ok = ui_keypad_key_rect(k, UI_KEY_OK);
    CHECK_EQ(fb[(ok.y + ok.h / 2) * W + ok.x + 4],
             ui_theme_color(UI_C_ACCENT));
    /* The row's name opens nothing. */
    key(UI_KEY_CANCEL);
    const gfx_rect_t row = ui_setlist_row_rect(
        esc_stick_settings_list(), esc_stick_settings_row(SET_STICK_BEEP_MIN));
    tap(row.x + 60, row.y + row.h / 2);
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK_EQ(esc_stick_panel_keypad_setting(), -1);
}

TEST_CASE(the_range_ends_are_taken_and_a_value_past_them_refused)
{
    at_timing_page();
    value(SET_STICK_BEEP_MIN);
    type("20");
    key(UI_KEY_OK);
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 20);
    value(SET_STICK_BEEP_MIN);
    type("2000");
    key(UI_KEY_OK);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 2000);
    value(SET_STICK_BEEP_MIN);
    type("2001");
    key(UI_KEY_OK);
    CHECK(esc_stick_panel_keypad()->open);
    CHECK(esc_stick_panel_keypad()->refused);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 2000);
    key(UI_KEY_CLR);
    type("19");
    key(UI_KEY_OK);
    CHECK(esc_stick_panel_keypad()->refused);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 2000);
    key(UI_KEY_CANCEL);
}

TEST_CASE(a_digit_past_the_steps_decimals_is_not_typed)
{
    at_timing_page();
    value(SET_STICK_V);                      /* VOLTAGE, steps of 0.1V */
    type("12.34");
    CHECK_STR_EQ(esc_stick_panel_keypad()->entry, "12.3");
    key(UI_KEY_OK);
    CHECK_NEAR(settings_get(SET_STICK_V), 12.3f, 1e-4f);
    value(SET_STICK_I);                      /* CURRENT, steps of 0.05A */
    CHECK_EQ(esc_stick_panel_keypad()->decimals, 2);
    type("1.234");
    CHECK_STR_EQ(esc_stick_panel_keypad()->entry, "1.23");
    key(UI_KEY_OK);
    CHECK_NEAR(settings_get(SET_STICK_I), 1.25f, 1e-4f);   /* the nearer */
}

/* The value the keypad sets is the value the steps reach. */
TEST_CASE(a_typed_value_is_the_value_the_steps_reach)
{
    at_timing_page();
    value(SET_STICK_I);
    type("1.25");
    key(UI_KEY_OK);
    const float typed = settings_get(SET_STICK_I);
    set_strip(1);                            /* RESET ESC STICK */
    CHECK_NEAR(settings_get(SET_STICK_I), 1.0f, 1e-4f);
    for (int i = 0; i < 5; ++i) {
        set_step(SET_STICK_I, +1);           /* 1.00A + 5 x 0.05A */
    }
    const float stepped = settings_get(SET_STICK_I);
    CHECK(typed == stepped);
    CHECK_NEAR(typed, 1.25f, 1e-4f);
    /* Neither asked for a write: SAVE does. */
    CHECK(!settings_save_asked());
}

TEST_CASE(cancel_and_the_home_tag_change_nothing)
{
    at_timing_page();
    value(SET_STICK_GAP_MIN);
    type("555");
    key(UI_KEY_CANCEL);
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK_EQ(settings_get_int(SET_STICK_GAP_MIN), 200);
    CHECK(!settings_dirty());
    /* The home tag closes the keypad, and the list stays: its value opens
     * the keypad again. */
    value(SET_STICK_GAP_MIN);
    type("555");
    CHECK(scr->back());
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK(esc_stick_settings_list()->open);
    CHECK_EQ(settings_get_int(SET_STICK_GAP_MIN), 200);
    value(SET_STICK_GAP_MIN);
    CHECK(esc_stick_panel_keypad()->open);
    /* Leaving the screen takes it with it. */
    type("555");
    scr->leave();
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK(!esc_stick_settings_list()->open);
    CHECK_EQ(settings_get_int(SET_STICK_GAP_MIN), 200);
    CHECK(!settings_dirty());
}

TEST_CASE(nothing_under_the_keypad_presses)
{
    at_timing_page();
    set_step(SET_STICK_BEEP_MIN, +1);        /* BEEP MIN 210 */
    value(SET_STICK_BEEP_MIN);
    /* The footer and BACK's place lie under the keypad. */
    CHECK(gfx_rect_contains(esc_stick_panel_keypad()->area, SET_X, SET_Y));
    CHECK(gfx_rect_contains(esc_stick_panel_keypad()->area, BACK_X, BACK_Y));
    tap(BACK_X, BACK_Y);
    CHECK(esc_stick_panel_keypad()->open);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 210);
    CHECK(!settings_save_asked());
    key(UI_KEY_CANCEL);
}

/* The list opens on a SAFE bench only: an arm under it closes it, keypad
 * and all, with nothing typed set; the footer then refuses it and says
 * why. */
TEST_CASE(an_armed_bench_closes_the_list_and_refuses_it)
{
    at_timing_page();
    set_step(SET_STICK_BEEP_MIN, +1);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 210);
    value(SET_STICK_BEEP_MIN);
    type("300");
    esc_stick_panel_bench(100u, true, 0u, 0u, true);
    scr->tick(0.02f);
    CHECK(!esc_stick_settings_list()->open);
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 210);
    ui_router_set_alert(NULL);
    open_settings();
    CHECK(!esc_stick_settings_list()->open);
    CHECK(ui_router_alert() != NULL
          && strcmp(ui_router_alert(), TR(FOOT_SETTINGS_SAFE)) == 0);
    esc_stick_panel_bench(200u, false, 0u, 0u, true);
    scr->tick(0.02f);
    open_settings();
    CHECK(esc_stick_settings_list()->open);
}

/* RUN refused for the link, whatever the bench: an arm and a disarm still
 * grey the footer's OPTIONS and bring it back, in both buffers. */
TEST_CASE(the_footers_options_follows_the_bench_while_run_stays_refused)
{
    const size_t n = (size_t)W * UI_BODY_H * sizeof(gfx_color_t);
    gfx_color_t *px = calloc((size_t)W * H * 2u, sizeof(gfx_color_t));
    REQUIRE_ALLOC(px);
    gfx_color_t *whole = px + (size_t)W * H;
    gfx_canvas_t cv1, cw;
    gfx_canvas_init(&cv1, px, W, H, W);
    gfx_canvas_init(&cw, whole, W, H, W);
    fresh();
    descend_to_hobbywing();
    for (uint32_t k = 0u; k < 3u; ++k) {
        esc_stick_panel_bench(100u * k, k == 1u, 0u, 0u, false);
        scr->tick(0.02f);
        scr->render(&cv, 0);
        scr->render(&cv1, 1);
        stick_invalidate();
        scr->render(&cw, 0);
        CHECK_EQ(memcmp(fb, whole, n), 0);
        CHECK_EQ(memcmp(px, whole, n), 0);
        scr->render(&cv, 0);
        scr->render(&cv1, 1);
    }
    free(px);
}

TEST_CASE(a_lost_press_keeps_what_was_typed)
{
    at_timing_page();
    value(SET_STICK_LONG);
    type("12");
    const gfx_rect_t r = ui_keypad_key_rect(esc_stick_panel_keypad(),
                                            UI_KEY_3);
    touch_event_t e = { .type = TOUCH_EVENT_DOWN,
                        .point = { .id = 2, .x = (int16_t)(r.x + r.w / 2),
                                   .y = (int16_t)(r.y + r.h / 2),
                                   .strength = 40 } };
    scr->event(&e);
    CHECK(esc_stick_panel_keypad()->pressed >= 0);
    CHECK(esc_stick_pages.has_press(2));
    scr->cancel();
    CHECK(esc_stick_panel_keypad()->pressed < 0);
    CHECK(!esc_stick_pages.has_press(2));
    CHECK(esc_stick_panel_keypad()->open);
    CHECK_STR_EQ(esc_stick_panel_keypad()->entry, "12");
}

/* Scrolled down to the last rows, a value opens the keypad of the row
 * drawn there: Timeout, whose 600000ms is a six-digit entry. */
TEST_CASE(a_scrolled_list_opens_the_row_shown_and_takes_six_digits)
{
    at_timing_page();
    value(SET_STICK_TIMEOUT);
    CHECK(esc_stick_settings_list()->scroll > 0);
    CHECK_EQ(esc_stick_panel_keypad_setting(), (int)SET_STICK_TIMEOUT);
    type("600001");
    key(UI_KEY_OK);
    CHECK(esc_stick_panel_keypad()->refused);
    CHECK_EQ(settings_get_int(SET_STICK_TIMEOUT), 180000);
    key(UI_KEY_DEL);
    type("0");
    CHECK_STR_EQ(esc_stick_panel_keypad()->entry, "600000");
    key(UI_KEY_OK);
    CHECK(!esc_stick_panel_keypad()->open);
    CHECK_EQ(settings_get_int(SET_STICK_TIMEOUT), 600000);
    /* The last row, Hysteresis. */
    value(SET_STICK_HYST);
    CHECK_EQ(esc_stick_panel_keypad_setting(), (int)SET_STICK_HYST);
    key(UI_KEY_CANCEL);
}

/* A STOP while the keypad is open leaves it open with what was typed and
 * sets nothing. */
TEST_CASE(a_stop_over_the_keypad_sets_nothing)
{
    at_timing_page();
    value(SET_STICK_BEEP_MIN);
    type("300");
    esc_stick_panel_bench(100u, false, 1u, 0u, true);    /* a STOP */
    scr->tick(0.02f);
    CHECK(esc_stick_panel_keypad()->open);
    CHECK_STR_EQ(esc_stick_panel_keypad()->entry, "300");
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 200);
    key(UI_KEY_CANCEL);
    CHECK_EQ(settings_get_int(SET_STICK_BEEP_MIN), 200);
}

int main(void)
{
    RUN(a_tap_on_a_settings_value_opens_its_keypad);
    RUN(the_range_ends_are_taken_and_a_value_past_them_refused);
    RUN(a_digit_past_the_steps_decimals_is_not_typed);
    RUN(a_typed_value_is_the_value_the_steps_reach);
    RUN(cancel_and_the_home_tag_change_nothing);
    RUN(nothing_under_the_keypad_presses);
    RUN(an_armed_bench_closes_the_list_and_refuses_it);
    RUN(the_footers_options_follows_the_bench_while_run_stays_refused);
    RUN(a_lost_press_keeps_what_was_typed);
    RUN(a_scrolled_list_opens_the_row_shown_and_takes_six_digits);
    RUN(a_stop_over_the_keypad_sets_nothing);
    return test_summary("esc_stick_panel_keypad");
}
