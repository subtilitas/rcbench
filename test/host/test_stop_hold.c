/**
 * @file
 * @brief The band's STOP, stop and reset, on the render side: a touch on
 * an unlatched STOP is a stop and nothing more, a hold of 2s on a latched
 * one asks for the reset once, an early release shows the hint and asks
 * nothing, and the latched button reads STOPPED - HOLD 2s TO RESET, red in
 * a light frame, with the armed chip reading STOP.  Through the router,
 * as the panel feeds it.
 *
 * Cases:
 * - a_touch_on_an_unlatched_stop_starts_no_hold
 * - a_press_the_status_shows_latched_but_that_latched_starts_no_hold
 * - a_second_contact_that_takes_the_band_ends_the_hold
 * - a_stop_or_a_loss_before_the_request_is_taken_drops_it
 * - a_hold_of_1999ms_asks_nothing_and_2000ms_asks_once
 * - the_two_frames_around_the_press_credit_nothing
 * - a_slow_frame_at_the_press_ends_no_hold_before_the_latch_takes_it
 * - an_early_release_shows_the_hint_and_asks_nothing
 * - a_press_that_slides_off_stop_asks_nothing
 * - a_hold_on_the_edge_of_the_glass_resets_as_one_on_the_button
 * - a_touch_loss_during_the_hold_asks_nothing
 * - a_change_to_a_screen_without_the_band_asks_nothing
 * - a_touch_controller_failure_during_the_hold_asks_nothing
 * - a_reset_done_under_the_finger_flashes_it
 * - the_latched_stop_is_red_in_a_light_frame
 * - the_hold_fades_the_fill_to_the_frame
 * - the_armed_chip_reads_stop_while_latched
 * - stops_word_stands_in_the_large_letters
 * - the_latched_labels_fit_the_button
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "settings.h"
#include "splash_screen.h"
#include "stop_hold.h"
#include "stop_latch.h"
#include "ui_band.h"
#include "ui_screen.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "ui_widgets.h"
#include "../../shared/ui/frame/ui_band_test.h"

/** @brief The most a frame credits a hold, s; 8 of them are 2s exactly. */
#define Q 0.25f

static gfx_color_t *fb;
static gfx_canvas_t cv;

/** @brief The router on the overview, the stop latched or not. */
static void router_on(bool latched)
{
    ui_theme_set(UI_THEME_DARK);
    settings_set_store(NULL);
    settings_init();
    ui_text_set_language(UI_LANG_EN);
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    const ui_bench_status_t st = { .link_up = true,
                                   .stop_latched = latched };
    ui_router_set_status(&st);
    ui_router_set_alert(NULL);
    (void)ui_router_take_stop();
    (void)stop_hold_take_reset();
}

/** @brief The latch as the control task publishes it. */
static void latch(bool latched)
{
    const ui_bench_status_t st = { .link_up = true,
                                   .stop_latched = latched };
    ui_router_set_status(&st);
}

/** @brief One event of contact 1 at (@p x, @p y). */
static void touch(int x, int y, touch_event_type_t type, uint8_t flags)
{
    touch_event_t e;
    memset(&e, 0, sizeof(e));
    e.type = type;
    e.flags = flags;
    e.point.id = 1u;
    e.point.x = (int16_t)x;
    e.point.y = (int16_t)y;
    e.point.strength = 40;
    ui_router_event(&e);
}

/** @brief A DOWN on STOP the control task marked: a stop latched before it. */
static void press_only(void);

/** @brief press_only() and the two frames around it, which credit nothing. */
static void press_latched(void);

/** @brief The middle of STOP. */
static int sx(void) { return ui_band_stop_rect().x + ui_band_stop_rect().w / 2; }
static int sy(void) { return ui_band_stop_rect().y + ui_band_stop_rect().h / 2; }

static void press_only(void)
{
    touch(sx(), sy(), TOUCH_EVENT_DOWN, TOUCH_FLAG_STOP_LATCHED);
}

static void press_latched(void)
{
    press_only();
    ui_router_tick(0.016f);
    ui_router_tick(0.016f);
}

/** @brief A hold of 7 frames of 0.25s and 0.249s more: 1,999ms. */
static void hold_1999(void)
{
    for (int i = 0; i < 7; ++i) {
        ui_router_tick(Q);
    }
    ui_router_tick(0.249f);
}

/** @brief The band drawn into the canvas. */
static void draw(void)
{
    if (fb == NULL) {
        fb = calloc((size_t)UI_PANEL_W * UI_PANEL_H, sizeof(gfx_color_t));
    }
    gfx_canvas_init(&cv, fb, UI_PANEL_W, UI_PANEL_H, UI_PANEL_W);
    ui_router_invalidate();
    ui_router_render(&cv, 0);
}

/** @brief The pixel at (@p x, @p y) of the canvas. */
static gfx_color_t px(int x, int y)
{
    return fb[(size_t)y * UI_PANEL_W + (size_t)x];
}

TEST_CASE(a_touch_on_an_unlatched_stop_starts_no_hold)
{
    router_on(false);
    touch(sx(), sy(), TOUCH_EVENT_DOWN, 0);
    CHECK(ui_router_take_stop());
    /* The control task latches it; the same press held on resets nothing. */
    latch(true);
    for (int i = 0; i < 20; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    CHECK(stop_hold_held_s() == 0.0f);
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    CHECK(!stop_hold_take_reset());
}

TEST_CASE(a_press_the_status_shows_latched_but_that_latched_starts_no_hold)
{
    /* The snapshot can carry the press's own stop before the press is
     * dispatched: only the control task's mark makes a reset's hold. */
    router_on(true);
    touch(sx(), sy(), TOUCH_EVENT_DOWN, 0);
    CHECK(ui_router_take_stop());
    for (int i = 0; i < 20; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    CHECK(stop_hold_held_s() == 0.0f);
}

TEST_CASE(a_second_contact_that_takes_the_band_ends_the_hold)
{
    router_on(true);
    press_latched();
    ui_router_tick(1.0f);
    gfx_rect_t chip;
    const ui_bench_status_t st = { .link_up = true, .stop_latched = true };
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_ARMED, &chip));
    touch_event_t e;
    memset(&e, 0, sizeof(e));
    e.type = TOUCH_EVENT_DOWN;
    e.point.id = 2u;
    e.point.x = (int16_t)(chip.x + chip.w / 2);
    e.point.y = (int16_t)(chip.y + chip.h / 2);
    ui_router_event(&e);
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    e.type = TOUCH_EVENT_UP;
    ui_router_event(&e);
    for (int i = 0; i < 12; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
}

TEST_CASE(a_stop_or_a_loss_before_the_request_is_taken_drops_it)
{
    /* The hold completes; a new press on STOP comes before the frame takes
     * the request: that press is a later STOP, and the request goes. */
    router_on(true);
    press_latched();
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    press_latched();
    CHECK(!stop_hold_take_reset());
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    /* The same with a touch loss in place of the press. */
    press_latched();
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    ui_router_cancel_gestures();
    CHECK(!stop_hold_take_reset());
}

TEST_CASE(a_hold_of_1999ms_asks_nothing_and_2000ms_asks_once)
{
    router_on(true);
    press_latched();
    /* Still a STOP at the press. */
    CHECK(ui_router_take_stop());
    hold_1999();
    CHECK(!stop_hold_take_reset());
    ui_router_tick(0.001f);
    CHECK(stop_hold_take_reset());
    for (int i = 0; i < 20; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    CHECK(!stop_hold_take_reset());
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(the_two_frames_around_the_press_credit_nothing)
{
    /* The frame that dispatches the press and the one after it carry an
     * interval that began before the press. */
    router_on(true);
    press_only();
    ui_router_tick(Q);
    ui_router_tick(Q);
    CHECK(stop_hold_held_s() == 0.0f);
    hold_1999();
    CHECK(!stop_hold_take_reset());
    ui_router_tick(0.001f);
    CHECK(stop_hold_take_reset());
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    /* Each press starts the count again. */
    press_only();
    ui_router_tick(Q);
    ui_router_tick(Q);
    CHECK(stop_hold_held_s() == 0.0f);
    ui_router_tick(Q);
    CHECK(stop_hold_held_s() == Q);
}

/**
 * @brief The panel's frames around one hold, on a clock in ms: the control
 *        task applies the press at @p press_ms, the frame whose top is at
 *        @p top_ms dispatches it, and 16ms frames follow.  The frame after
 *        the one the hold fires in takes the request, as panel_frame.c does.
 * @param press_ms when the control task applied the press
 * @param top_ms   the top of the frame that dispatches it
 * @param before_s the time that frame is credited with, s
 * @param after_ms the top of the frame after it, from @p top_ms
 * @return the time from the press to the request's stamp, ms
 */
static unsigned hold_span_ms(unsigned press_ms, unsigned top_ms,
                             float before_s, unsigned after_ms)
{
    router_on(true);
    press_only();
    ui_router_tick(before_s);
    unsigned now = top_ms + after_ms;
    ui_router_tick((float)after_ms / 1000.0f);
    for (int i = 0; i < 1000; ++i) {
        now += 16u;
        if (stop_hold_take_reset()) {
            touch(sx(), sy(), TOUCH_EVENT_UP, 0);
            return now - press_ms;
        }
        ui_router_tick(0.016f);
    }
    return 0u;
}

TEST_CASE(a_slow_frame_at_the_press_ends_no_hold_before_the_latch_takes_it)
{
    /* The control task refuses a hold stamped less than 1900ms after the
     * press it applied (stop_latch.c). */
    /* A 250ms frame, the press 1ms before the next frame's top. */
    CHECK(hold_span_ms(999u, 1000u, Q, 16u) >= STOP_LATCH_HOLD_SEEN_MS);
    /* A 1s stall, the same. */
    CHECK(hold_span_ms(999u, 1000u, 1.0f, 16u) >= STOP_LATCH_HOLD_SEEN_MS);
    /* The dispatching frame itself takes 250ms, the press at its end. */
    CHECK(hold_span_ms(1249u, 1000u, 0.016f, 250u)
          >= STOP_LATCH_HOLD_SEEN_MS);
    /* Even frames: the hold is 2s and the two frames. */
    CHECK(hold_span_ms(1000u, 1000u, 0.016f, 16u) >= 2000u);
    CHECK(hold_span_ms(1000u, 1000u, 0.016f, 16u) <= 2064u);
}

TEST_CASE(an_early_release_shows_the_hint_and_asks_nothing)
{
    router_on(true);
    press_latched();
    hold_1999();
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    CHECK(!stop_hold_take_reset());
    const char *a = ui_router_alert();
    CHECK(a != NULL && strcmp(a, TR(HOLD_HINT_STOP_RESET)) == 0);
    /* And the time does not carry over to the next press. */
    press_latched();
    ui_router_tick(Q);
    CHECK(!stop_hold_take_reset());
    CHECK(stop_hold_held_s() == Q);
}

TEST_CASE(a_press_that_slides_off_stop_asks_nothing)
{
    router_on(true);
    press_latched();
    ui_router_tick(1.0f);
    touch(ui_band_stop_rect().x - 20, sy(), TOUCH_EVENT_MOVE, 0);
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    /* Sliding back on does not resume it. */
    touch(sx(), sy(), TOUCH_EVENT_MOVE, 0);
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    CHECK(ui_router_alert() == NULL);
}

/* STOP takes the glass above it and right of it: a finger in the corner
 * holds the reset, and one that slides from the button to the edge goes on
 * holding.  Released early there, the hint shows as on the button. */
TEST_CASE(a_hold_on_the_edge_of_the_glass_resets_as_one_on_the_button)
{
    router_on(true);
    touch(UI_PANEL_W - 1, 0, TOUCH_EVENT_DOWN, TOUCH_FLAG_STOP_LATCHED);
    CHECK(ui_router_take_stop());
    ui_router_tick(0.016f);
    ui_router_tick(0.016f);
    hold_1999();
    CHECK(!stop_hold_take_reset());
    ui_router_tick(0.001f);
    CHECK(stop_hold_take_reset());
    touch(UI_PANEL_W - 1, 0, TOUCH_EVENT_UP, 0);

    router_on(true);
    press_latched();
    ui_router_tick(1.0f);
    const float held = stop_hold_held_s();
    touch(UI_PANEL_W - 1, sy(), TOUCH_EVENT_MOVE, 0);
    ui_router_tick(Q);
    CHECK(stop_hold_held_s() > held);
    touch(UI_PANEL_W - 1, sy(), TOUCH_EVENT_UP, 0);
    CHECK(!stop_hold_take_reset());
    const char *a = ui_router_alert();
    CHECK(a != NULL && strcmp(a, TR(HOLD_HINT_STOP_RESET)) == 0);
}

TEST_CASE(a_touch_loss_during_the_hold_asks_nothing)
{
    router_on(true);
    press_latched();
    ui_router_tick(1.5f);
    ui_router_cancel_gestures();
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    CHECK(stop_hold_held_s() == 0.0f);
}

TEST_CASE(a_change_to_a_screen_without_the_band_asks_nothing)
{
    /* Such a change drops the router's press on STOP: the finger that
     * stays on the glass holds nothing, and the next screen's band starts
     * no hold of its own.  Between two screens with the band the hold goes
     * on (test_self_goto). */
    router_on(true);
    press_latched();
    ui_router_tick(1.0f);
    ui_router_goto(SCREEN_BUSFAULT);
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    CHECK(stop_hold_held_s() == 0.0f);
    /* Back on the overview the press is still not the router's. */
    ui_router_goto(SCREEN_OVERVIEW);
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    CHECK(!stop_hold_take_reset());
}

TEST_CASE(a_touch_controller_failure_during_the_hold_asks_nothing)
{
    /* The control task counts a break when the controller goes unanswered
     * for 100ms; the frame answers it with stop_hold_cancel().  The finger
     * the controller last reported is not one the hold can count on. */
    router_on(true);
    press_latched();
    ui_router_tick(1.75f);
    stop_hold_cancel();
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(!stop_hold_take_reset());
    CHECK(stop_hold_held_s() == 0.0f);
}

TEST_CASE(a_reset_done_under_the_finger_flashes_it)
{
    router_on(true);
    press_latched();
    for (int i = 0; i < 8; ++i) {
        ui_router_tick(Q);
    }
    CHECK(stop_hold_take_reset());
    /* The hold flashes as it fires: 300ms, of which the 2s of frames
     * above spent none after the firing frame. */
    CHECK(stop_hold_flash_ms() > 0);
    const int left = stop_hold_flash_ms();
    /* The control task confirms and releases the latch: the flash under
     * way runs on, not restarted. */
    latch(false);
    ui_router_tick(0.016f);
    CHECK(stop_hold_flash_ms() > 0);
    CHECK(stop_hold_flash_ms() <= left);
    touch(sx(), sy(), TOUCH_EVENT_UP, 0);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(the_latched_stop_is_red_in_a_light_frame)
{
    const gfx_rect_t r = ui_band_stop_rect();
    router_on(false);
    draw();
    CHECK(px(r.x + r.w / 2, r.y + 1) != ui_theme_color(UI_C_TEXT));
    CHECK_EQ(px(r.x + 6, r.y + r.h / 2), ui_theme_color(UI_C_DANGER_FILL));
    latch(true);
    draw();
    /* The 3px frame on every side, the red inside it. */
    CHECK_EQ(px(r.x + r.w / 2, r.y + 1), ui_theme_color(UI_C_TEXT));
    CHECK_EQ(px(r.x + r.w / 2, r.y + r.h - 2), ui_theme_color(UI_C_TEXT));
    CHECK_EQ(px(r.x + 1, r.y + r.h / 2), ui_theme_color(UI_C_TEXT));
    CHECK_EQ(px(r.x + r.w - 2, r.y + r.h / 2), ui_theme_color(UI_C_TEXT));
    CHECK_EQ(px(r.x + 5, r.y + r.h / 2), ui_theme_color(UI_C_DANGER_FILL));
    /* Dark in the light theme, where a light frame is lost on the band. */
    ui_theme_set(UI_THEME_LIGHT);
    draw();
    CHECK_EQ(px(r.x + r.w / 2, r.y + 1), ui_theme_color(UI_C_TEXT));
    CHECK(px(r.x + r.w / 2, r.y + 1) != px(r.x + r.w / 2, r.y - 1));
    ui_theme_set(UI_THEME_DARK);
}

TEST_CASE(the_hold_fades_the_fill_to_the_frame)
{
    const gfx_rect_t r = ui_band_stop_rect();
    router_on(true);
    press_latched();
    ui_router_tick(Q);
    ui_router_tick(Q);
    ui_router_tick(Q);
    ui_router_tick(Q);
    draw();
    CHECK_EQ(px(r.x + 5, r.y + r.h / 2),
             ui_hold_fill(ui_theme_color(UI_C_DANGER_FILL),
                          ui_theme_color(UI_C_TEXT), 1.0f));
}

TEST_CASE(the_armed_chip_reads_stop_while_latched)
{
    router_on(false);
    ui_bench_status_t st = { .link_up = true };
    const uint32_t safe_key = ui_band_key("X", false, &st, NULL, false,
                                          UI_BAND_GUIDE_NONE);
    gfx_color_t fill = 0;
    gfx_color_t ink = 0;
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_ARMED, &fill, &ink));
    CHECK(fill != ui_theme_color(UI_C_DANGER_FILL));
    st.stop_latched = true;
    CHECK(ui_band_key("X", false, &st, NULL, false, UI_BAND_GUIDE_NONE)
          != safe_key);
    CHECK(ui_band_chip_colors(&st, UI_BAND_CHIP_ARMED, &fill, &ink));
    CHECK_EQ(fill, ui_theme_color(UI_C_DANGER_FILL));
    /* Wider than SAFE's chip by the label's two cells. */
    gfx_rect_t stop_chip;
    gfx_rect_t safe_chip;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_ARMED, &stop_chip));
    st.stop_latched = false;
    CHECK(ui_band_chip_rect(&st, UI_BAND_CHIP_ARMED, &safe_chip));
    CHECK_EQ(stop_chip.w - safe_chip.w,
             gfx_text_width(UI_FONT_BAND, "STOP", 1)
                 - gfx_text_width(UI_FONT_BAND, TR(BAND_SAFE), 1));
}

/* STOP's word: 16 x 28 letters, 2.9mm tall on the 7" panel, whole inside the
 * round key, in both themes. */
TEST_CASE(stops_word_stands_in_the_large_letters)
{
    static gfx_color_t got[UI_PANEL_W * UI_BAND_H];
    static gfx_color_t want[UI_PANEL_W * UI_BAND_H];
    gfx_canvas_t c, w;
    const gfx_rect_t r = ui_band_stop_rect();
    gfx_canvas_init(&c, got, UI_PANEL_W, UI_BAND_H, UI_PANEL_W);
    gfx_canvas_init(&w, want, UI_PANEL_W, UI_BAND_H, UI_PANEL_W);
    CHECK_EQ(gfx_text_height(UI_FONT_HEAD, 1), 28);
    CHECK(ui_text_fits(UI_FONT_HEAD, "STOP", r.w, r.h, UI_R_CTL));
    for (int t = 0; t < 2; ++t) {
        ui_theme_set(t == 0 ? UI_THEME_DARK : UI_THEME_LIGHT);
        ui_bench_status_t st = { .link_up = true };
        ui_band_render(&c, "X", true, &st, NULL, false, UI_BAND_GUIDE_NONE);
        memcpy(want, got, sizeof(want));
        ui_button_font(&w, r, "STOP", ui_theme_color(UI_C_DANGER_FILL), false,
                       true, UI_FONT_HEAD);
        CHECK(memcmp(want, got, sizeof(want)) == 0);
    }
    ui_theme_set(UI_THEME_DARK);
}

TEST_CASE(the_latched_labels_fit_the_button)
{
    const gfx_rect_t r = ui_band_stop_rect();
    /* Inside the 3px frame with 4px at each side. */
    const int room = r.w - 2 * 3 - 2 * 4;
    const ui_lang_t langs[2] = { UI_LANG_EN, UI_LANG_DE };
    for (int i = 0; i < 2; ++i) {
        ui_text_set_language(langs[i]);
        CHECK(gfx_text_width(UI_FONT_BAND, TR(STOP_LATCHED_1), 1) <= room);
        CHECK(gfx_text_width(UI_FONT_LABEL, TR(STOP_LATCHED_2), 1) <= room);
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(a_touch_on_an_unlatched_stop_starts_no_hold);
    RUN(a_press_the_status_shows_latched_but_that_latched_starts_no_hold);
    RUN(a_second_contact_that_takes_the_band_ends_the_hold);
    RUN(a_stop_or_a_loss_before_the_request_is_taken_drops_it);
    RUN(a_hold_of_1999ms_asks_nothing_and_2000ms_asks_once);
    RUN(the_two_frames_around_the_press_credit_nothing);
    RUN(a_slow_frame_at_the_press_ends_no_hold_before_the_latch_takes_it);
    RUN(an_early_release_shows_the_hint_and_asks_nothing);
    RUN(a_press_that_slides_off_stop_asks_nothing);
    RUN(a_hold_on_the_edge_of_the_glass_resets_as_one_on_the_button);
    RUN(a_touch_loss_during_the_hold_asks_nothing);
    RUN(a_change_to_a_screen_without_the_band_asks_nothing);
    RUN(a_touch_controller_failure_during_the_hold_asks_nothing);
    RUN(a_reset_done_under_the_finger_flashes_it);
    RUN(the_latched_stop_is_red_in_a_light_frame);
    RUN(the_hold_fades_the_fill_to_the_frame);
    RUN(the_armed_chip_reads_stop_while_latched);
    RUN(stops_word_stands_in_the_large_letters);
    RUN(the_latched_labels_fit_the_button);
    free(fb);
    return test_summary("stop_hold");
}
