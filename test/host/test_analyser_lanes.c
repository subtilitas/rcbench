/**
 * @file
 * @brief The RECEIVER screen's lanes (analyser_lanes.c): the colour of a trace
 *         in failsafe, a bar that points down, a trace on a canvas that leaves
 *         no room, and the lanes an open list covers: a lane is skipped only
 *         when the list touches it on every side.
 *
 * Cases:
 * - a_failsafe_frame_draws_in_the_danger_colour_and_a_silent_one_in_faint
 * - a_channel_below_neutral_draws_a_bar_to_the_left
 * - a_canvas_too_narrow_for_the_trough_draws_the_label_and_no_trace
 * - a_lane_is_skipped_only_when_the_covering_rectangle_touches_it
 * - the_position_is_clamped_to_the_travel
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "analyser_lanes_int.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;
static int16_t g_hist[16][HIST];
static uint16_t g_us[16];

static void fresh(void)
{
    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    for (unsigned c = 0u; c < 16u; ++c) {
        g_us[c] = (uint16_t)(1500u + 20u * c);
        for (unsigned i = 0u; i < HIST; ++i) {
            g_hist[c][i] = (i == 50u) ? (int16_t)HIST_GAP
                                      : (int16_t)(((int)i * 9 - 900) % 1000);
        }
    }
}

static analyser_lanes_t lanes(void)
{
    const analyser_lanes_t l = { .hist = g_hist, .head = 0u, .filled = HIST,
                                 .us = g_us, .n = 16u, .have = true,
                                 .silent = false, .failsafe = false };

    return l;
}

static long accent(gfx_rect_t r)
{
    long n = 0;

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(size_t)y * W + (size_t)x] == ui_theme_color(UI_C_ACCENT);
        }
    }
    return n;
}

static long ink(gfx_rect_t r)
{
    long n = 0;

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(size_t)y * W + (size_t)x] != 0;
        }
    }
    return n;
}

static gfx_rect_t lane_rect(int ch)
{
    return gfx_rect_make(UI_MARGIN + 8 + (ch / ROWS) * COL_W,
                         LANE_TOP + (ch % ROWS) * LANE_H, LANE_W, LANE_H);
}

static bool has_pixel(gfx_color_t col)
{
    for (size_t i = 0u; i < (size_t)W * H; ++i) {
        if (fb[i] == col) {
            return true;
        }
    }
    return false;
}

TEST_CASE(a_failsafe_frame_draws_in_the_danger_colour_and_a_silent_one_in_faint)
{
    analyser_lanes_t l = lanes();

    fresh();
    analyser_lanes_draw(&cv, &l, NULL);
    CHECK(has_pixel(ui_theme_color(UI_C_ACCENT)));
    CHECK(!has_pixel(ui_theme_color(UI_C_DANGER)));
    fresh();
    l.failsafe = true;
    analyser_lanes_draw(&cv, &l, NULL);
    CHECK(has_pixel(ui_theme_color(UI_C_DANGER)));
    fresh();
    l.silent = true;
    analyser_lanes_draw(&cv, &l, NULL);
    CHECK(!has_pixel(ui_theme_color(UI_C_DANGER)));
    /* A failsafe flag of a frame that was never decoded colours nothing. */
    fresh();
    l.silent = false;
    l.have = false;
    analyser_lanes_draw(&cv, &l, NULL);
    CHECK(!has_pixel(ui_theme_color(UI_C_DANGER)));
}

TEST_CASE(a_channel_below_neutral_draws_a_bar_to_the_left)
{
    analyser_lanes_t l = lanes();
    const int bar_mid = UI_MARGIN + 8 + LAB_W + TRACE_W + BAR_GAP + BAR_W / 2;
    const gfx_rect_t left = { (int16_t)(bar_mid - BAR_W / 2 + 3),
                              (int16_t)(LANE_TOP + 4), (int16_t)(BAR_W / 2 - 4),
                              (int16_t)(LANE_H - 8) };
    long before, after;

    fresh();
    g_us[0] = 1500u;                            /* neutral */
    analyser_lanes_draw(&cv, &l, NULL);
    before = accent(left);
    fresh();
    g_us[0] = 1000u;                            /* full travel down */
    g_us[1] = 1480u;                            /* a hair below: still 3px wide */
    analyser_lanes_draw(&cv, &l, NULL);
    after = accent(left);
    CHECK(after > before);
}

TEST_CASE(a_canvas_too_narrow_for_the_trough_draws_the_label_and_no_trace)
{
    analyser_lanes_t l = lanes();
    gfx_canvas_t narrow;
    const gfx_rect_t label = { 0, LANE_TOP, UI_MARGIN + 8 + LAB_W, LANE_H };
    const gfx_rect_t beyond = { UI_MARGIN + 8 + LAB_W, 0,
                                (int16_t)(W - UI_MARGIN - 8 - LAB_W), H };

    fresh();
    /* The canvas ends where the label does: the trough lies off it. */
    gfx_canvas_init(&narrow, fb, UI_MARGIN + 8 + LAB_W - 4, H, W);
    analyser_lanes_draw(&narrow, &l, NULL);
    CHECK(ink(label) > 0);
    CHECK_EQ(ink(beyond), 0L);
}

TEST_CASE(a_lane_is_skipped_only_when_the_covering_rectangle_touches_it)
{
    analyser_lanes_t l = lanes();
    const gfx_rect_t lane0 = lane_rect(0);
    const gfx_rect_t all = { 0, 0, W, H };
    const gfx_rect_t left_of = { 0, 0, UI_MARGIN + 8, H };
    const gfx_rect_t right_of = { (int16_t)(W - 4), 0, 4, H };
    const gfx_rect_t below = { 0, (int16_t)(H - 4), W, 4 };
    const gfx_rect_t above = { 0, 0, W, (int16_t)LANE_TOP };

    fresh();
    analyser_lanes_draw(&cv, &l, &all);
    CHECK_EQ(ink(lane0), 0L);                   /* covered: not drawn */
    {
        const gfx_rect_t on_lane = lane0;

        fresh();
        analyser_lanes_draw(&cv, &l, &on_lane);
        CHECK_EQ(ink(lane0), 0L);
    }
    {
        const gfx_rect_t *none[] = { &left_of, &right_of, &below, &above };

        for (size_t i = 0u; i < sizeof(none) / sizeof(none[0]); ++i) {
            fresh();
            analyser_lanes_draw(&cv, &l, none[i]);
            CHECK(ink(lane0) > 100);            /* touched on no side */
        }
    }
}

TEST_CASE(the_position_is_clamped_to_the_travel)
{
    CHECK_EQ(analyser_lanes_position(1500u), 0);
    CHECK_EQ(analyser_lanes_position(2000u), 1000);
    CHECK_EQ(analyser_lanes_position(2500u), 1000);
    CHECK_EQ(analyser_lanes_position(1000u), -1000);
    CHECK_EQ(analyser_lanes_position(0u), -1000);
}

int main(void)
{
    RUN(a_failsafe_frame_draws_in_the_danger_colour_and_a_silent_one_in_faint);
    RUN(a_channel_below_neutral_draws_a_bar_to_the_left);
    RUN(a_canvas_too_narrow_for_the_trough_draws_the_label_and_no_trace);
    RUN(a_lane_is_skipped_only_when_the_covering_rectangle_touches_it);
    RUN(the_position_is_clamped_to_the_travel);
    return test_summary("analyser_lanes");
}
