/**
 * @file test_nav_success.c
 * @brief The alert band's success (ui_router_set_success()): its colour, its
 *        time, and the alert and the notice that go before it.
 *
 * Cases:
 * - a_success_is_green_and_neither_an_alert_nor_a_notice
 * - the_text_on_the_green_reads_as_well_as_on_the_amber
 * - a_success_shows_for_4_s_and_a_tap_clears_it
 * - an_alert_and_a_notice_replace_a_success
 * - a_success_waits_for_an_alert_and_for_a_notice
 * - a_waiting_notice_keeps_its_place_before_a_success
 * - a_held_alert_covers_a_success_and_the_one_waiting
 * - stop_a_fault_and_a_switch_to_safe_clear_a_success
 * - a_success_leaves_the_status_band_as_it_is
 *
 * SPDX-License-Identifier: MIT
 */

#include <math.h>

#include "nav_rig.h"

/** @brief A tap on the alert band: 4px under its top edge. */
#define BAND_TAP_Y (UI_ALERT_Y + 4)

/** @brief The menu with no text on the alert band. */
static void menu(void)
{
    fresh();
    to_overview();
}

/** @brief The alert band's fill in a whole frame. */
static gfx_color_t band_fill(void)
{
    ui_router_invalidate();
    ui_router_render(&cv, 0);
    return fb[(size_t)(H - UI_ALERT_H + 2) * W + 4];
}

/** @brief Whether the band shows @p text as a success. */
static bool success_is(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, text) == 0 && ui_router_alert_is_success();
}

/** @brief Whether the band shows @p text as a notice. */
static bool notice_is(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, text) == 0 && ui_router_alert_is_notice();
}

/** @brief Whether the band shows @p text as an alert. */
static bool alert_is(const char *text)
{
    const char *a = ui_router_alert();
    return a != NULL && strcmp(a, text) == 0 && !ui_router_alert_is_notice()
        && !ui_router_alert_is_success();
}

TEST_CASE(a_success_is_green_and_neither_an_alert_nor_a_notice)
{
    menu();
    CHECK(!ui_router_alert_is_success());
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        ui_theme_set((ui_theme_id_t)th);
        ui_router_set_success("ASW 28 SAVED");
        CHECK(success_is("ASW 28 SAVED"));
        CHECK(!ui_router_alert_is_notice());
        CHECK_EQ(band_fill(), ui_theme_color(UI_C_OK_BAND));
        ui_router_set_notice("a notice");
        CHECK(notice_is("a notice"));
        CHECK_EQ(band_fill(), ui_theme_color(UI_C_WARN));
        ui_router_set_alert("an alert");
        CHECK(alert_is("an alert"));
        CHECK_EQ(band_fill(), ui_theme_color(UI_C_DANGER));
        ui_router_set_alert(NULL);
    }
    ui_theme_set(UI_THEME_DARK);
    ui_router_set_success(NULL);
    CHECK(ui_router_alert() == NULL);
}

/** @brief The WCAG relative luminance of 0xRRGGBB, 0 to 1. */
static double luminance(uint32_t rgb)
{
    static const double k_w[3] = { 0.2126, 0.7152, 0.0722 };
    double sum = 0.0;
    for (int i = 0; i < 3; ++i) {
        const double c = (double)((rgb >> (16 - 8 * i)) & 0xFFu) / 255.0;
        sum += k_w[i] * ((c <= 0.03928) ? c / 12.92
                                        : pow((c + 0.055) / 1.055, 2.4));
    }
    return sum;
}

/** @brief The WCAG contrast of the band's dark text on a fill of a theme. */
static double text_on(ui_theme_id_t th, ui_color_id_t fill)
{
    return (luminance(ui_theme_rgb24(th, fill)) + 0.05)
         / (luminance(ui_theme_rgb24(th, UI_C_TEXT_ON_LIGHT)) + 0.05);
}

TEST_CASE(the_text_on_the_green_reads_as_well_as_on_the_amber)
{
    for (int th = 0; th < (int)UI_THEME_COUNT; ++th) {
        const double green = text_on((ui_theme_id_t)th, UI_C_OK_BAND);
        const double amber = text_on((ui_theme_id_t)th, UI_C_WARN);
        if (green < amber) {
            T_FAIL("theme %d: %.2f on the green, %.2f on the amber", th,
                   green, amber);
        }
    }
}

TEST_CASE(a_success_shows_for_4_s_and_a_tap_clears_it)
{
    menu();
    ui_router_set_success("ASW 28 SAVED");
    ui_router_tick(1.0f);           /* the frame it arrives in: no time */
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_set_success("Bixler SAVED");      /* a later one starts anew */
    ui_router_tick(1.0f);
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(success_is("Bixler SAVED"));
    ui_router_tick(0.5f);
    CHECK(ui_router_alert() == NULL);

    ui_router_set_success("ASW 28 SAVED");
    tap(400, BAND_TAP_Y);
    CHECK(ui_router_alert() == NULL);
    CHECK_EQ(ui_router_current(), SCREEN_OVERVIEW);
}

TEST_CASE(an_alert_and_a_notice_replace_a_success)
{
    menu();
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_notice("a notice");
    CHECK(notice_is("a notice"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);       /* it does not come back */

    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_alert("an alert");
    CHECK(alert_is("an alert"));
    ui_router_tick(0.0f);
    ui_router_tick(UI_NOTICE_SHOW_S + 1.0f);
    CHECK(alert_is("an alert"));            /* with the alert's own 30s */
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_success_waits_for_an_alert_and_for_a_notice)
{
    menu();
    ui_router_set_alert("an alert");
    ui_router_set_success("ASW 28 SAVED");
    CHECK(alert_is("an alert"));
    tap(400, BAND_TAP_Y);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_set_alert(NULL);

    ui_router_set_notice("a notice");
    ui_router_tick(0.0f);
    ui_router_set_success("ASW 28 SAVED");
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(notice_is("a notice"));
    ui_router_tick(0.5f);
    CHECK(success_is("ASW 28 SAVED"));
    ui_router_tick(0.0f);
    ui_router_tick(UI_NOTICE_SHOW_S - 0.5f);
    CHECK(success_is("ASW 28 SAVED"));      /* its own 4s */
    ui_router_tick(0.5f);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_waiting_notice_keeps_its_place_before_a_success)
{
    menu();
    ui_router_set_alert("an alert");
    ui_router_set_notice("a notice");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_alert(NULL);
    CHECK(notice_is("a notice"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);

    ui_router_set_alert("an alert");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_set_notice("a notice");
    ui_router_set_alert(NULL);
    CHECK(notice_is("a notice"));
    ui_router_set_alert(NULL);
    CHECK(ui_router_alert() == NULL);
}

TEST_CASE(a_held_alert_covers_a_success_and_the_one_waiting)
{
    menu();
    ui_router_set_success("ASW 28 SAVED");
    ui_router_hold_alert("a held alert");
    CHECK(alert_is("a held alert"));
    ui_router_hold_alert(NULL);
    CHECK(ui_router_alert() == NULL);

    /* A success waits behind the notice the held alert replaces: it shows
     * once the held alert is taken back, and not over it. */
    ui_router_set_notice("a notice");
    ui_router_set_success("ASW 28 SAVED");
    ui_router_hold_alert("a held alert");
    CHECK(alert_is("a held alert"));
    CHECK_EQ(band_fill(), ui_theme_color(UI_C_DANGER));
    ui_router_hold_alert(NULL);
    CHECK(success_is("ASW 28 SAVED"));
}

/** @brief The bench's status: the link up, @p faults, ARMED or SAFE. */
static void status(uint16_t faults, bool armed)
{
    ui_bench_status_t st;
    memset(&st, 0, sizeof(st));
    st.link_up = true;
    st.armed = armed;
    st.faults = faults;
    ui_router_set_status(&st);
}

TEST_CASE(stop_a_fault_and_a_switch_to_safe_clear_a_success)
{
    const gfx_rect_t stop = ui_band_stop_rect();
    for (int waits = 0; waits < 2; ++waits) {
        for (int by = 0; by < 3; ++by) {
            menu();
            status(0u, by == 2);
            (void)ui_router_take_stop();
            if (waits != 0) {
                ui_router_set_notice("a notice");
            }
            ui_router_set_success("ASW 28 SAVED");
            CHECK(ui_router_alert() != NULL);
            if (by == 0) {
                touch(stop.x + stop.w / 2, stop.y + stop.h / 2,
                      TOUCH_EVENT_DOWN, 1);
                CHECK(ui_router_take_stop());       /* the press acts */
            } else {
                status((by == 1) ? LINK_FAULT_HEARTBEAT : 0u, false);
            }
            ui_router_tick(0.016f);
            CHECK(ui_router_alert() == NULL);
        }
    }
    status(0u, false);
}

/* What is ARMED, what is on and STOP stand in the status band at the top;
 * the alert band's fill covers none of it. */
TEST_CASE(a_success_leaves_the_status_band_as_it_is)
{
    menu();
    status(0u, true);
    (void)band_fill();
    const size_t n = (size_t)(H - UI_ALERT_H) * W;
    gfx_color_t *was = malloc(n * sizeof(*was));
    REQUIRE_ALLOC(was);
    memcpy(was, fb, n * sizeof(*was));
    ui_router_set_success("ASW 28 SAVED");
    CHECK_EQ(band_fill(), ui_theme_color(UI_C_OK_BAND));
    CHECK(memcmp(was, fb, n * sizeof(*was)) == 0);
    free(was);
    status(0u, false);
}

int main(void)
{
    RUN(a_success_is_green_and_neither_an_alert_nor_a_notice);
    RUN(the_text_on_the_green_reads_as_well_as_on_the_amber);
    RUN(a_success_shows_for_4_s_and_a_tap_clears_it);
    RUN(an_alert_and_a_notice_replace_a_success);
    RUN(a_success_waits_for_an_alert_and_for_a_notice);
    RUN(a_waiting_notice_keeps_its_place_before_a_success);
    RUN(a_held_alert_covers_a_success_and_the_one_waiting);
    RUN(stop_a_fault_and_a_switch_to_safe_clear_a_success);
    RUN(a_success_leaves_the_status_band_as_it_is);
    return test_summary("nav_success");
}
