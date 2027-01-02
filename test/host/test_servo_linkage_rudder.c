/**
 * @file
 * @brief TRAVEL USED on RUDDER (servo_linkage_rudder.c): the MAX of each side
 *        against the two targets, for a servo that is not programmed.  The
 *        key under the state lines, the view it opens, its controls, and
 *        every text within its place in both languages.
 *
 * The AS5600 is on with its center at count 2048; 256 counts are 22.5°.
 *
 * Cases:
 * - the_key_opens_a_view_that_keeps_the_drive_buttons
 * - zero_and_both_ends_give_the_share_and_the_levers
 * - a_target_is_typed_on_the_view
 * - back_and_another_screen_close_the_view
 * - a_drag_and_a_lost_touch_do_nothing
 * - a_held_step_key_keeps_the_keypad_closed
 * - the_drive_buttons_drive_in_the_view_while_armed
 * - every_text_fits_in_both_languages
 * - a_part_repaint_shows_what_a_whole_one_does
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_screen_rig.h"

#include "servo_linkage_int.h"
#include "servo_rudder_int.h"
#include "ui_help.h"
#include "../../shared/ui/frame/ui_help_test.h"

/** @brief The view's controls, as lkr_rect() takes them. */
enum { KEY = 1, LO, HI, BACK };

/** @brief The AS5600's center count in these cases. */
#define CENTER_COUNT 2048

/** @brief A reading.  @param counts from the center, signed */
static void reading(int counts)
{
    static uint32_t at_ms = 1000u;
    at_ms += 40u;
    const servo_test_enc_t e = {
        .valid = true, .raw = (uint16_t)((CENTER_COUNT + counts) & 4095),
        .taken_ms = at_ms };
    servo_screen_encoder(&e);
}

/** @brief A tap in a rectangle's middle.  @param r it */
static void tap_on(gfx_rect_t r)
{
    CHECK(r.w >= UI_TAP_MIN && r.h >= UI_TAP_MIN);
    tap(r.x + r.w / 2, r.y + r.h / 2);
}

/** @brief Whether two rectangles share a pixel.  @return true then */
static bool overlap(gfx_rect_t a, gfx_rect_t b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h
           && b.y < a.y + a.h;
}

/** @brief RUDDER with a zero, the surface at 45° both ways. */
static void swept(void)
{
    fresh();
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ENC_CENTER, (float)CENTER_COUNT);
    settings_set(SET_RUDDER_DEFL_LO, 20.0f);
    settings_set(SET_RUDDER_DEFL_HI, 18.0f);
    go(SERVO_FN_RUDDER);
    reading(0);
    tap_on(rudder_rect(RUD_C_ZERO));
    reading(-512);
    reading(512);
}

TEST_CASE(the_key_opens_a_view_that_keeps_the_drive_buttons)
{
    swept();
    const gfx_rect_t k = lkr_rect(KEY), st = rudder_state_rect();
    CHECK(!lkr_viewed());
    CHECK(k.y >= st.y + st.h && k.y + k.h <= 436);
    CHECK_EQ(lkr_rect(LO).w, 0);
    CHECK_EQ(lkr_rect(BACK).w, 0);
    CHECK_EQ(lkr_rect(0).w, 0);
    CHECK_EQ(lkr_rect(5).w, 0);
    scr->render(&cv, 0);
    tap_on(k);
    CHECK(lkr_viewed());
    CHECK_EQ(lkr_rect(KEY).w, 0);
    CHECK_EQ(lkr_rect(5).w, 0);
    CHECK_EQ(rudder_rect(RUD_C_LENGTH).w, 0);
    CHECK_EQ(rudder_rect(RUD_C_MINUS).w, 0);
    CHECK(!rudder_steps_shown());
    /* Every control is a finger's size, and none lies on another. */
    gfx_rect_t r[9];
    int n = 0;
    for (int i = LO; i <= BACK; ++i) {
        r[n++] = lkr_rect(i);
    }
    for (int i = RUD_C_1000; i <= RUD_C_RESET; ++i) {
        r[n++] = rudder_rect((rudder_ctl_t)i);
    }
    for (int i = 0; i < n; ++i) {
        CHECK(r[i].w >= UI_TAP_MIN && r[i].h >= UI_TAP_MIN);
        CHECK(r[i].x + r[i].w <= 528);
        CHECK(!overlap(r[i], lkr_lines_rect()));
        for (int j = 0; j < i; ++j) {
            CHECK(!overlap(r[i], r[j]));
        }
    }
    scr->render(&cv, 0);
}

TEST_CASE(zero_and_both_ends_give_the_share_and_the_levers)
{
    servo_linkage_t l;
    char left[LK_TEXT], right[8];
    fresh();
    settings_set(SET_ENC_EN, 1.0f);
    settings_set(SET_ENC_CENTER, (float)CENTER_COUNT);
    go(SERVO_FN_RUDDER);
    reading(-512);
    reading(512);
    CHECK(!lkr_now(&l));            /* from the sensor's center, not a zero */
    (void)lkr_line(0, left, right);
    CHECK_STR_EQ(left, TR(RUD_NOT_ZEROED));
    char key_text[32];
    CHECK_STR_EQ(lkr_key_text(key_text, sizeof(key_text)), "TRAVEL USED");
    reading(0);
    tap_on(rudder_rect(RUD_C_ZERO));
    reading(512);
    CHECK(!lkr_now(&l));
    (void)lkr_line(0, left, right);
    CHECK_STR_EQ(left, "DRIVE 1000us AND 2000us");
    (void)lkr_line(1, left, right);
    CHECK_STR_EQ(left, "");

    swept();
    CHECK(lkr_now(&l));
    CHECK_EQ(l.side_pct[0], 44u);
    CHECK_EQ(l.side_pct[1], 40u);
    CHECK_EQ(l.full, 0u);
    CHECK_STR_EQ(lkr_key_text(key_text, sizeof(key_text)), "TRAVEL USED 44%");
    static const struct { const char *left, *right; } k_line[] = {
        { "44% TOO LITTLE", "" },
        { "-20.0° OF 45.0°", "44%" },
        { "+18.0° OF 45.0°", "40%" },
        { "CHANGE ONE LEVER", "THEN" },
        { "SERVO ARM 0.5x, SHORTER", "92%" },
        { "RUDDER HORN 2.0x, LONGER", "96%" },
        { "THEN RESET MAX, DRIVE BOTH ENDS", "" },
        { "", "" },
    };
    for (int i = 0; i < 8; ++i) {
        (void)lkr_line(i, left, right);
        CHECK_STR_EQ(left, k_line[i].left);
        if (i != 4 && i != 5) {
            CHECK_STR_EQ(right, k_line[i].right);
        } else {
            CHECK(l.arm.then_pct > 80u && l.arm.then_pct <= 100u);
        }
    }
    /* A linkage that fits has no lever to change and nothing to repeat. */
    settings_set(SET_RUDDER_DEFL_LO, 40.0f);
    CHECK_EQ(lkr_line(0, left, right), (int)UI_C_OK);
    CHECK_STR_EQ(left, "89% GOOD");
    (void)lkr_line(3, left, right);
    CHECK_STR_EQ(left, "THE LEVERS FIT");
    (void)lkr_line(6, left, right);
    CHECK_STR_EQ(left, "");
    /* RESET MAX: both ends again. */
    tap_on(rudder_rect(RUD_C_RESET));
    CHECK(!lkr_now(&l));
}

TEST_CASE(a_target_is_typed_on_the_view)
{
    swept();
    tap_on(lkr_rect(KEY));
    for (int k = LO; k <= HI; ++k) {
        tap_on(lkr_rect(k));
        CHECK(servo_screen_keypad()->open);
        CHECK_NEAR(servo_screen_keypad()->min, 0.5f, 0.01f);
        CHECK_NEAR(servo_screen_keypad()->max, 90.0f, 0.01f);
        scr->render(&cv, 0);
        CHECK(lkr_viewed());
        swept();                        /* the keypad closes unused */
        tap_on(lkr_rect(KEY));
    }
}

TEST_CASE(back_and_another_screen_close_the_view)
{
    swept();
    tap_on(lkr_rect(KEY));
    CHECK(lkr_viewed());
    tap_on(lkr_rect(BACK));
    CHECK(!lkr_viewed());
    CHECK(rudder_rect(RUD_C_LENGTH).w > 0);
    tap_on(lkr_rect(KEY));
    go(SERVO_FN_RAUTO);
    CHECK(!lkr_viewed());
    CHECK_EQ(lkr_rect(KEY).w, 0);
    go(SERVO_FN_RUDDER);
    CHECK(!lkr_viewed());
}

TEST_CASE(a_drag_and_a_lost_touch_do_nothing)
{
    swept();
    const gfx_rect_t k = lkr_rect(KEY);
    ev(k.x + 20, k.y + 20, TOUCH_EVENT_DOWN, 1);
    CHECK(lkr_pressed());
    scr->render(&cv, 0);
    ev(k.x + 20, k.y - 90, TOUCH_EVENT_MOVE, 1);
    ev(k.x + 20, k.y - 90, TOUCH_EVENT_UP, 1);
    CHECK(!lkr_pressed());
    CHECK(!lkr_viewed());
    ev(k.x + 20, k.y + 20, TOUCH_EVENT_DOWN, 1);
    rudder_cancel();
    CHECK(!lkr_pressed());
    ev(k.x + 20, k.y + 20, TOUCH_EVENT_UP, 1);
    CHECK(!lkr_viewed());
}

TEST_CASE(a_held_step_key_keeps_the_keypad_closed)
{
    swept();
    tap_on(lkr_rect(KEY));
    const gfx_rect_t z = rudder_rect(RUD_C_ZERO), t = lkr_rect(LO);
    ev(z.x + 9, z.y + 9, TOUCH_EVENT_DOWN, 1);
    ev(t.x + 9, t.y + 9, TOUCH_EVENT_DOWN, 2);
    CHECK(!lkr_pressed());
    ev(t.x + 9, t.y + 9, TOUCH_EVENT_UP, 2);
    ev(z.x + 9, z.y + 99, TOUCH_EVENT_UP, 1);
    CHECK(!servo_screen_keypad()->open);
    ev(t.x + 9, t.y + 9, TOUCH_EVENT_DOWN, 1);
    ev(z.x + 9, z.y + 9, TOUCH_EVENT_DOWN, 2);
    ev(t.x + 9, t.y + 9, TOUCH_EVENT_UP, 1);
    CHECK(!servo_screen_keypad()->open);
    ev(z.x + 9, z.y + 99, TOUCH_EVENT_UP, 2);
}

TEST_CASE(the_drive_buttons_drive_in_the_view_while_armed)
{
    swept();
    tap_on(lkr_rect(KEY));
    servo_cmd_t c, last = { .kind = SERVO_CMD_NONE };
    while (servo_screen_take(&c)) { }
    tap_on(rudder_rect(RUD_C_1000));
    CHECK(!servo_screen_take(&c));
    servo_screen_set_armed(true);
    while (servo_screen_take(&c)) { }
    tap_on(rudder_rect(RUD_C_1000));
    while (servo_screen_take(&c)) {
        last = c;
    }
    CHECK_EQ(last.kind, SERVO_CMD_POSITION);
    CHECK_EQ(last.value_us, 1000u);
}

TEST_CASE(every_text_fits_in_both_languages)
{
    static const float k_target[] = { 18.0f, 40.0f, 66.0f, 90.0f };
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t t = 0u; t < sizeof(k_target) / sizeof(k_target[0]); ++t) {
            swept();
            ui_text_set_language((ui_lang_t)lang);
            settings_set(SET_RUDDER_DEFL_LO, k_target[t]);
            settings_set(SET_RUDDER_DEFL_HI, k_target[t]);
            for (int i = 0; i < 7; ++i) {
                char left[LK_TEXT], right[8];
                (void)lkr_line(i, left, right);
                CHECK(gfx_text_cells(left) + gfx_text_cells(right) <= 39);
            }
            char key_text[32];
            CHECK(gfx_text_cells(lkr_key_text(key_text, sizeof(key_text)))
                  <= 39);
        }
        CHECK(gfx_text_cells(TR(LK_DRIVE)) <= 40);
        ui_help_page_t p;
        tap_on(lkr_rect(KEY));
        scr->render(&cv, 0);
        CHECK(ui_help_page(scr, false, 0, &p));
        CHECK_EQ(p.title, TX_HG_LK_TITLE);
        CHECK_EQ(p.count, 3);
        for (int k = 0; k < p.count; ++k) {
            const int rows = ui_help_item_rows(&p, k);
            CHECK(rows >= 1 && rows <= UI_HELP_ROWS);
        }
        CHECK(ui_help_text_bottom(&p, false) <= ui_help_text_limit());
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_part_repaint_shows_what_a_whole_one_does)
{
    swept();
    two_buffers();
    for (int view = 0; view < 2; ++view) {
        CHECK(both_whole_in(8, 8, 620, 428));
        reading(-700 - 100 * view);     /* a new MAX: another share */
        CHECK(both_whole_in(8, 8, 620, 428));
        tap_on(view == 0 ? lkr_rect(KEY) : lkr_rect(BACK));
        CHECK(both_whole_in(8, 8, 620, 428));
    }
}

int main(void)
{
    RUN(the_key_opens_a_view_that_keeps_the_drive_buttons);
    RUN(zero_and_both_ends_give_the_share_and_the_levers);
    RUN(a_target_is_typed_on_the_view);
    RUN(back_and_another_screen_close_the_view);
    RUN(a_drag_and_a_lost_touch_do_nothing);
    RUN(a_held_step_key_keeps_the_keypad_closed);
    RUN(the_drive_buttons_drive_in_the_view_while_armed);
    RUN(every_text_fits_in_both_languages);
    RUN(a_part_repaint_shows_what_a_whole_one_does);
    return test_summary("servo_linkage_rudder");
}
