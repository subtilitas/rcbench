/**
 * @file
 * @brief TRAVEL USED (servo_linkage_card.c) on RUDDER AUTO's screen after a
 *        run on a KST servo: when it takes the READY card's place and when it
 *        gives it back, its keys, FULL TRAVEL's keypad, every text within the
 *        card in both languages, and the linkage check in the run's result.
 *        The run is servo_rauto_kst_rig.h's.
 *
 * Cases:
 * - a_run_opens_the_card_and_ready_brings_the_rows_back
 * - travel_over_graph_toggles_the_card
 * - full_travel_is_typed_on_the_card
 * - the_card_goes_at_the_next_start_and_while_armed
 * - another_screen_starts_with_ready
 * - a_drag_off_a_key_does_nothing
 * - a_press_elsewhere_is_named
 * - every_line_fits_the_card_in_both_languages
 * - a_run_that_measured_one_side_has_no_card
 * - the_guide_marks_the_card_in_both_languages
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_rauto_kst_rig.h"

#include "servo_linkage_int.h"
#include "servo_rudder_int.h"
#include "ui_help.h"
#include "help_check.h"

/** @brief A tap in a rectangle's middle.  @param r it */
static void tap_on(gfx_rect_t r)
{
    CHECK(r.w > 0);
    screen_tap(r.x + r.w / 2, r.y + r.h / 2);
}

/** @brief A run to its PASS, the bench SAFE after it. */
static void ran(void)
{
    ra_setup(true, true);
    CHECK(!lk_shown());
    CHECK_EQ(lk_key_rect().w, 0);
    ra_hold_start();
    CHECK(servo_screen_rauto_running());
    CHECK(!lk_shown());
    CHECK_EQ(lk_key_rect().w, 0);
    ra_run_out();
    CHECK(strstr(ra.report, "PASS") != NULL);
}

/* 150 counts turn the surface 32.7° at 1000us and at 2000us, 20° are asked:
 * 61% of the travel. */
TEST_CASE(a_run_opens_the_card_and_ready_brings_the_rows_back)
{
    ran();
    servo_linkage_t l;
    CHECK(lk_shown());
    CHECK(lk_now(&l));
    CHECK(l.used_pct >= 60u && l.used_pct <= 62u);
    CHECK_EQ(l.full, 150u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_LITTLE);
    CHECK_EQ(l.arm.x10, 7u);
    CHECK_EQ(l.horn.x10, 15u);
    CHECK(strstr(ra.report, "LINKAGE") != NULL);
    scr->render(&cv, 0);
    scr->render(&cv, 1);
    /* The card holds no row: a tap where METER's stood does nothing. */
    screen_tap(SV_RDY_X, SV_RDY_ROW_Y(0));
    CHECK(lk_shown());
    CHECK(!servo_screen_keypad()->open);
    const uint32_t sig = ready_sig();
    tap_on(lk_ready_rect());
    CHECK(!lk_shown());
    CHECK(ready_sig() != sig);
    scr->render(&cv, 0);
}

TEST_CASE(travel_over_graph_toggles_the_card)
{
    ran();
    const gfx_rect_t k = lk_key_rect(), g2 = rauto_rect(RA_C_HI);
    CHECK_EQ(k.y, g2.y);
    CHECK(k.x >= g2.x + g2.w + 8 && k.h >= UI_TAP_MIN);
    CHECK(k.x + k.w <= 620);
    CHECK(gfx_text_width(&gfx_font_10x20, "TRAVEL", 1) + 8 <= k.w);
    tap_on(k);
    CHECK(!lk_shown());
    scr->render(&cv, 0);
    tap_on(k);
    CHECK(lk_shown());
}

TEST_CASE(full_travel_is_typed_on_the_card)
{
    ran();
    tap_on(lk_full_rect());
    CHECK(servo_screen_keypad()->open);
    const ui_keypad_t *kp = servo_screen_keypad();
    CHECK_NEAR(kp->min, 50.0f, 0.01f);
    CHECK_NEAR(kp->max, 255.0f, 0.01f);
    go(SERVO_FN_RAUTO);             /* the keypad closes unused */
    CHECK(!servo_screen_keypad()->open);
    settings_set(SET_RUDDER_FULL, 200.0f);
    servo_linkage_t l;
    CHECK(lk_now(&l));
    CHECK_EQ(l.full, 200u);
    CHECK(l.used_pct >= 45u && l.used_pct <= 47u);
    CHECK_EQ(l.verdict, SERVO_LINKAGE_LITTLE);
    /* Under the value the servo was read with, that one counts. */
    settings_set(SET_RUDDER_FULL, 100.0f);
    CHECK(lk_now(&l));
    CHECK_EQ(l.full, 150u);
    settings_set(SET_RUDDER_FULL, 150.0f);
}

TEST_CASE(the_card_goes_at_the_next_start_and_while_armed)
{
    ran();
    CHECK(lk_shown());
    ra.armed = true;
    ra_ms(100u);
    CHECK(!lk_shown());             /* READY's first line says ARMED */
    ra.armed = false;
    ra_ms(100u);
    CHECK(lk_shown());
    ra_pd_reading(true);
    ra_ms(100u);
    ra_hold_start();
    CHECK(!lk_shown());
    CHECK(servo_screen_rauto_running() || svs_seq_busy());
    rig_stop(true);
    servo_screen_cancel_arm();
    ra_ms(200u);
    CHECK(!servo_screen_rauto_running());
    CHECK(!lk_shown());             /* nothing measured yet */
}

TEST_CASE(another_screen_starts_with_ready)
{
    ran();
    go(SERVO_FN_LIMRUN);
    CHECK(!lk_shown());
    CHECK_EQ(lk_key_rect().w, 0);
    go(SERVO_FN_RAUTO);
    CHECK(!lk_shown());
    CHECK(lk_key_rect().w > 0);
    lk_reset();
    CHECK(!lk_pressed());
}

TEST_CASE(a_drag_off_a_key_does_nothing)
{
    ran();
    const gfx_rect_t r = lk_ready_rect();
    ev(r.x + 20, r.y + 20, TOUCH_EVENT_DOWN, 1);
    CHECK(lk_pressed());
    ev(r.x + 200, r.y + 20, TOUCH_EVENT_MOVE, 1);
    ev(r.x + 200, r.y + 20, TOUCH_EVENT_UP, 1);
    CHECK(!lk_pressed());
    CHECK(lk_shown());
    /* A press lost with its touch. */
    ev(r.x + 20, r.y + 20, TOUCH_EVENT_DOWN, 1);
    CHECK(lk_pressed());
    lk_cancel();
    CHECK(!lk_pressed());
    ev(r.x + 20, r.y + 20, TOUCH_EVENT_UP, 1);
    CHECK(lk_shown());
}

/* ZERO held: its release would be lost under a keypad. */
TEST_CASE(a_press_elsewhere_is_named)
{
    ran();
    const gfx_rect_t f = lk_full_rect(), k = lk_key_rect();
    const gfx_rect_t z = rudder_rect(RUD_C_ZERO);
    ev(z.x + 10, z.y + 10, TOUCH_EVENT_DOWN, 1);
    ev(f.x + 20, f.y + 20, TOUCH_EVENT_DOWN, 2);
    CHECK(!lk_pressed());
    ev(f.x + 20, f.y + 20, TOUCH_EVENT_UP, 2);
    ev(k.x + 20, k.y + 20, TOUCH_EVENT_DOWN, 2);
    CHECK(!lk_pressed());
    ev(k.x + 20, k.y + 20, TOUCH_EVENT_UP, 2);
    ev(z.x + 10, z.y + 10, TOUCH_EVENT_UP, 1);
    CHECK(!servo_screen_keypad()->open);
    CHECK(lk_shown());
    /* The other way round: ZERO pressed while FULL TRAVEL is held. */
    ev(f.x + 20, f.y + 20, TOUCH_EVENT_DOWN, 1);
    CHECK(lk_pressed());
    ev(z.x + 10, z.y + 10, TOUCH_EVENT_DOWN, 2);
    ev(f.x + 20, f.y + 20, TOUCH_EVENT_UP, 1);
    CHECK(!servo_screen_keypad()->open);
    ev(z.x + 10, z.y + 10, TOUCH_EVENT_UP, 2);
}

TEST_CASE(every_line_fits_the_card_in_both_languages)
{
    static const servo_linkage_side_t k_side[][2] = {
        { { 20.0f, 45.0f, 150u }, { 18.0f, 45.0f, 150u } },
        { { 90.0f, 123.4f, 150u }, { 90.0f, 123.4f, 150u } },
        { { 20.0f, 18.0f, 150u }, { 20.0f, 18.0f, 150u } },
        { { 20.0f, 22.0f, 150u }, { 20.0f, 22.0f, 150u } },
        { { 66.0f, 88.0f, 150u }, { 66.0f, 88.0f, 150u } },
        { { 90.0f, 1.0f, 150u }, { 90.0f, 1.0f, 150u } },
        { { 64.8f, 90.0f, 150u }, { 64.8f, 90.0f, 150u } },
    };
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (size_t i = 0u; i < sizeof(k_side) / sizeof(k_side[0]); ++i) {
            servo_linkage_t l;
            servo_linkage_check(k_side[i], 150u, 0u, &l);
            for (int n = 0; n <= (int)LK_LINES; ++n) {
                char left[LK_TEXT], right[8];
                lk_line(&l, (lk_line_t)n, left, right);
                CHECK(gfx_text_cells(left) + gfx_text_cells(right) <= 34);
                CHECK_EQ(left[0] != '\0',
                         n < (int)LK_L_ARM
                             || (n == (int)LK_L_ARM
                                 && l.arm.x10 + l.horn.x10 > 0u)
                             || (n == (int)LK_L_HORN && l.arm.x10 > 0u
                                 && l.horn.x10 > 0u));
            }
            CHECK(20 * 4 + 12 + 10 * gfx_text_cells(lk_word(&l, NULL)) <= 356);
        }
        CHECK(gfx_text_cells(TR(LK_AGAIN)) <= 35);
        CHECK(gfx_text_cells(TR(LK_FULL)) <= 18);
        CHECK(gfx_text_cells(TR(LK_KEY)) <= 8);
    }
    ui_text_set_language(UI_LANG_EN);
    servo_linkage_t none;
    char left[LK_TEXT] = "x", right[8] = "x";
    memset(&none, 0, sizeof(none));
    lk_line(&none, LK_L_LO, left, right);
    CHECK_STR_EQ(left, "");
    CHECK_STR_EQ(right, "");
}

TEST_CASE(a_run_that_measured_one_side_has_no_card)
{
    ra_setup(true, true);
    ra_hold_start();
    for (int i = 0; i < 40000 && servo_screen_rauto_running()
                    && servo_screen_rauto_phase() != SERVO_RAUTO_PH_SEARCH;
         ++i) {
        ra_ms(1u);
    }
    ra_ms(2000u);
    rig_stop(true);
    servo_screen_cancel_arm();
    ra_ms(500u);
    CHECK(!lk_shown());
    CHECK_EQ(lk_key_rect().w, 0);
    CHECK(strstr(ra.report, "LINKAGE") == NULL);
}

/* The guide's last page while the card shows: TRAVEL USED, FULL TRAVEL,
 * READY and METER, each on its control, in place of the READY card's page. */
TEST_CASE(the_guide_marks_the_card_in_both_languages)
{
    ran();
    const gfx_rect_t full = lk_full_rect(), ready = lk_ready_rect();
    const gfx_rect_t rail = ready_rail_rect(), row = ready_row_rect(0);
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        scr->render(&cv, 0);
        const struct { const char *label; ui_text_id_t text; gfx_rect_t r; }
            k[] = {
            { TR(LK_TITLE), TX_HG_LK_CARD,
              gfx_rect_make(row.x, row.y, row.w, READY_ROW_H + 8) },
            { TR(LK_FULL), TX_HG_LK_FULL, full },
            { TR(RDY_TITLE), TX_HG_LK_READY, ready },
            { TR(RDY_METER), TX_HG_SV_RDY_RAIL, rail },
        };
        const int last = ui_help_count(scr, false) - 1;
        ui_help_page_t p;
        if (!(ui_help_page(scr, false, last, &p))) {
            T_FAIL("the page is missing");
            return;
        }
        CHECK_EQ(p.title, TX_HG_LK_TITLE);
        CHECK_EQ(p.side, UI_HELP_DOCK_LEFT);
        CHECK(!p.armed_ok);
        if (p.count != 4) {
            T_FAIL("%d items, not 4", p.count);
            return;
        }
        for (int i = 0; i < 4; ++i) {
            CHECK_STR_EQ(p.item[i].label, k[i].label);
            CHECK_EQ(p.item[i].text, k[i].text);
            CHECK(same(p.item[i].rect, k[i].r));
            for (int n = 0; n < i; ++n) {
                CHECK(!near(p.item[i].rect, p.item[n].rect, 0));
            }
        }
        check_pages(scr, lang == 0 ? "the card, EN" : "the card, DE");
    }
    ui_text_set_language(UI_LANG_EN);
    tap_on(lk_ready_rect());
    ui_help_page_t p;
    if (!(ui_help_page(scr, false, ui_help_count(scr, false) - 1, &p))) {
        T_FAIL("the page is missing");
        return;
    }
    CHECK(p.title != TX_HG_LK_TITLE);
}

int main(void)
{
    RUN(a_run_opens_the_card_and_ready_brings_the_rows_back);
    RUN(travel_over_graph_toggles_the_card);
    RUN(full_travel_is_typed_on_the_card);
    RUN(the_card_goes_at_the_next_start_and_while_armed);
    RUN(another_screen_starts_with_ready);
    RUN(a_drag_off_a_key_does_nothing);
    RUN(a_press_elsewhere_is_named);
    RUN(every_line_fits_the_card_in_both_languages);
    RUN(a_run_that_measured_one_side_has_no_card);
    RUN(the_guide_marks_the_card_in_both_languages);
    return test_summary("servo_linkage_card");
}
