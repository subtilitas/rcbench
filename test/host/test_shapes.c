/**
 * @file
 * @brief The shapes of the panel's screens (ui_shapes.c): a card has its top
 *        left and its bottom right corner cut, a key four round ones, a
 *        neutral key an edge in the light theme, a choice of a few one raised
 *        part and no cyan face, a plot's line its width, and the marks stay
 *        clear of the corners.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "ui_text.h"
#include "gfx.h"
#include "ui_layout.h"
#include "ui_plot.h"
#include "ui_shapes.h"
#include "ui_theme.h"
#include "ui_widgets.h"

#define W 200
#define H 80

/** @brief What nothing painted. */
#define BARE 0x0821u

static gfx_color_t fb[W * H];
static gfx_canvas_t cv;

/** @brief The part drawn in the cases, px. */
static const gfx_rect_t R = { 20, 10, 160, 60 };

/** @brief A bare canvas in @p t. */
static void fresh(ui_theme_id_t t)
{
    ui_theme_set_brightness(100);
    ui_theme_set(t);
    gfx_canvas_init(&cv, fb, W, H, W);
    gfx_clear(&cv, BARE);
}

/** @brief The pixels no part painted in corner @p k of R, 12px square.
 *  @param k 0 top left, 1 top right, 2 bottom right, 3 bottom left
 *  @return how many */
static int bare(int k)
{
    const int x0 = (k == 1 || k == 2) ? R.x + R.w - 12 : R.x;
    const int y0 = (k >= 2) ? R.y + R.h - 12 : R.y;
    int n = 0;
    for (int y = y0; y < y0 + 12; ++y) {
        for (int x = x0; x < x0 + 12; ++x) {
            n += fb[y * W + x] == BARE;
        }
    }
    return n;
}

/** @brief The pixels of @p col in @p r.  @return how many */
static int count(gfx_rect_t r, gfx_color_t col)
{
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[y * W + x] == col;
        }
    }
    return n;
}

TEST_CASE(a_card_is_cut_at_two_corners)
{
    fresh(UI_THEME_DARK);
    ui_card(&cv, R, UI_PANEL);
    /* The triangle left of and over the cut: 10 pixels in its first row, 9 in
     * the next, down to 1. */
    CHECK_EQ(bare(0), 55);
    CHECK_EQ(bare(1), 0);
    CHECK_EQ(bare(2), 55);
    CHECK_EQ(bare(3), 0);
    CHECK_EQ(fb[(R.y + 30) * W + R.x], UI_EDGE);
    CHECK_EQ(fb[(R.y + 30) * W + R.x + 80], UI_PANEL);
    /* The box of a figure, cut by 5px. */
    fresh(UI_THEME_DARK);
    ui_well(&cv, R, UI_PANEL_SUNK);
    CHECK_EQ(bare(0), 15);
    CHECK_EQ(bare(1), 0);
    CHECK_EQ(bare(2), 15);
    fresh(UI_THEME_DARK);
    ui_well_edge(&cv, R, UI_PANEL_SUNK, UI_DANGER);
    CHECK_EQ(bare(0), 15);
    CHECK_EQ(fb[(R.y + 30) * W + R.x], UI_DANGER);
}

TEST_CASE(a_cards_corners_come_back_over_what_covered_them)
{
    static gfx_color_t want[W * H];
    fresh(UI_THEME_LIGHT);
    gfx_clear(&cv, UI_BG);
    ui_card(&cv, R, UI_PANEL);
    memcpy(want, fb, sizeof(want));
    /* A tint over the whole rectangle, then the corners. */
    gfx_fill_rect(&cv, R.x, R.y, 12, 12, UI_ACCENT);
    gfx_fill_rect(&cv, R.x + R.w - 12, R.y + R.h - 12, 12, 12, UI_ACCENT);
    ui_card_corners(&cv, R);
    for (int i = 0; i < 10; ++i) {
        for (int j = 0; j <= 10 - i; ++j) {
            CHECK_EQ(fb[(R.y + i) * W + R.x + j], want[(R.y + i) * W + R.x + j]);
            const int at = (R.y + R.h - 1 - i) * W + R.x + R.w - 1 - j;
            CHECK_EQ(fb[at], want[at]);
        }
    }
    CHECK_EQ(fb[(R.y + 11) * W + R.x + 11], UI_ACCENT);
    /* A frame of 2px on the same outline. */
    ui_card_frame(&cv, R, UI_WARN, 2);
    CHECK_EQ(fb[R.y * W + R.x + 2], UI_BG);
    CHECK_EQ(fb[(R.y + 30) * W + R.x], UI_WARN);
    CHECK_EQ(fb[(R.y + 30) * W + R.x + 1], UI_WARN);
}

/* A page covers what was there: its corners are the ground again, its outline
 * is closed on the cut, 3px as on a warning. */
TEST_CASE(a_page_lies_over_what_was_there)
{
    fresh(UI_THEME_DARK);
    gfx_clear(&cv, UI_ACCENT);
    ui_page(&cv, R, UI_WARN, 3);
    CHECK_EQ(bare(0), 0);
    CHECK_EQ(count(gfx_rect_make(R.x, R.y, 5, 5), UI_BG), 25);
    CHECK_EQ(count(gfx_rect_make(R.x + R.w - 5, R.y + R.h - 5, 5, 5), UI_BG),
             25);
    CHECK_EQ(count(R, UI_ACCENT), 0);
    for (int k = 10; k <= 12; ++k) {
        CHECK_EQ(fb[(R.y + 5) * W + R.x + k - 5], UI_WARN);
    }
    CHECK_EQ(fb[(R.y + 8) * W + R.x + 8], UI_PANEL);
    CHECK_EQ(fb[(R.y + 30) * W + R.x + 2], UI_WARN);
    CHECK_EQ(fb[(R.y + 30) * W + R.x + 3], UI_PANEL);
}

TEST_CASE(a_key_is_round_at_four_corners)
{
    fresh(UI_THEME_DARK);
    ui_key_face(&cv, R, UI_PANEL, UI_EDGE);
    const int n = bare(0);
    CHECK(n > 5);
    CHECK(n < 55);
    for (int k = 1; k < 4; ++k) {
        CHECK_EQ(bare(k), n);
    }
    ui_key_frame(&cv, R, UI_ACCENT);
    CHECK_EQ(fb[(R.y + 30) * W + R.x + 1], UI_ACCENT);
    CHECK_EQ(fb[(R.y + 30) * W + R.x + 2], UI_PANEL);
    /* The mark at the left is inside the key, clear of both corners. */
    const gfx_rect_t m = ui_key_mark(R);
    CHECK_EQ(m.x, R.x + 3);
    CHECK_EQ(m.w, 4);
    CHECK_EQ(m.y, R.y + UI_R_CTL);
    CHECK_EQ(m.h, R.h - 2 * UI_R_CTL);
}

/* The light theme's neutral keys have the edge, its colored ones and the dark
 * theme's the light line under the top edge. */
TEST_CASE(a_neutral_key_has_an_edge_in_the_light_theme)
{
    const gfx_font_t *f = UI_FONT_LABEL;
    static const struct {
        ui_theme_id_t theme;
        ui_color_id_t fill;
        bool          edge;
    } k[] = {
        { UI_THEME_LIGHT, UI_C_PANEL_HI, true },
        { UI_THEME_LIGHT, UI_C_PANEL, true },
        { UI_THEME_LIGHT, UI_C_PANEL_SUNK, true },
        { UI_THEME_LIGHT, UI_C_ACCENT, false },
        { UI_THEME_LIGHT, UI_C_DANGER_FILL, false },
        { UI_THEME_DARK, UI_C_PANEL_HI, false },
    };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        fresh(k[i].theme);
        CHECK_EQ(ui_theme_light(), k[i].theme == UI_THEME_LIGHT);
        ui_button_font(&cv, R, "", ui_theme_color(k[i].fill), false, true, f);
        CHECK_EQ(fb[(R.y + 30) * W + R.x] == UI_EDGE, k[i].edge);
        CHECK_EQ(fb[(R.y + R.h - 1) * W + R.x + 80] == UI_EDGE, k[i].edge);
    }
}

TEST_CASE(a_choice_of_a_few_raises_one_part_and_fills_none_with_cyan)
{
    const gfx_rect_t part[2] = { { 20, 20, 78, 40 }, { 100, 20, 80, 40 } };
    static const ui_theme_id_t k_theme[] = { UI_THEME_DARK, UI_THEME_LIGHT };
    for (int t = 0; t < 2; ++t) {
        fresh(k_theme[t]);
        ui_seg_trough(&cv, part[0], part[1], true);
        /* The trough reaches 3px past the parts and fills the gap. */
        CHECK_EQ(fb[40 * W + 99], UI_PANEL_SUNK);
        CHECK(fb[40 * W + 17] != BARE);
        CHECK_EQ(fb[40 * W + 16], BARE);
        ui_seg(&cv, part[0], "A", true, UI_ACCENT, false, true, UI_FONT_BODY);
        ui_seg(&cv, part[1], "A", false, UI_ACCENT, false, true, UI_FONT_BODY);
        CHECK_EQ(fb[25 * W + 40], UI_PANEL_HI);
        CHECK_EQ(fb[25 * W + 120], UI_PANEL_SUNK);
        CHECK(count(part[0], UI_ACCENT) > 10);
        CHECK(count(part[0], UI_ACCENT) < 200);     /* its letter alone */
        CHECK_EQ(count(part[1], UI_ACCENT), 0);
        CHECK(count(part[1], UI_TEXT_DIM) > 10);
        /* A finger on the other part. */
        ui_seg(&cv, part[1], NULL, false, UI_ACCENT, true, true, UI_FONT_BODY);
        CHECK_EQ(fb[25 * W + 120], UI_PANEL);
        /* Without a press: outlined, the chosen word still tells. */
        fresh(k_theme[t]);
        ui_seg_trough(&cv, part[0], part[1], false);
        CHECK_EQ(fb[40 * W + 17], UI_EDGE);
        ui_seg(&cv, part[0], "A", true, UI_ACCENT, false, false, UI_FONT_BODY);
        ui_seg(&cv, part[1], "A", false, UI_ACCENT, true, false, UI_FONT_BODY);
        CHECK_EQ(count(part[0], UI_ACCENT), 0);
        CHECK(count(part[0], UI_TEXT_DIM) > 10);
        CHECK(count(part[1], UI_TEXT_OFF) > 10);
    }
}

TEST_CASE(a_flat_row_has_a_hairline_and_no_outline)
{
    fresh(UI_THEME_DARK);
    ui_row_flat(&cv, R, UI_PANEL);
    const gfx_color_t line = gfx_lerp(UI_PANEL, UI_EDGE, 130);
    CHECK_EQ(count(R, UI_PANEL), R.w * (R.h - 1));
    CHECK_EQ(count(gfx_rect_make(R.x, R.y + R.h - 1, R.w, 1), line), R.w);
}

/* Two parts of a choice meet in the middle of the gap: every column between
 * them belongs to one of them, none to both. */
TEST_CASE(the_parts_of_a_choice_leave_no_dead_strip)
{
    for (int gap = 4; gap <= 8; gap += 2) {
        const gfx_rect_t a = ui_seg_hit(gfx_rect_make(20, 10, 50, 40), gap);
        const gfx_rect_t b = ui_seg_hit(
            gfx_rect_make(70 + gap, 10, 50, 40), gap);
        for (int x = 20; x < 120 + gap; ++x) {
            CHECK_EQ((int)gfx_rect_contains(a, x, 30)
                     + (int)gfx_rect_contains(b, x, 30), 1);
        }
        CHECK(gfx_rect_contains(a, 69 + gap / 2, 30));
        CHECK(gfx_rect_contains(b, 70 + gap / 2, 30));
    }
    CHECK_EQ(ui_seg_hit((gfx_rect_t){ 0, 0, 0, 0 }, 8).w, 0);
}

/* The star of a value that is not written is cyan, the value in its own ink;
 * a text without one is drawn as gfx_text() draws it. */
TEST_CASE(a_changed_value_has_a_cyan_star)
{
    const gfx_font_t *f = UI_FONT_LABEL;
    fresh(UI_THEME_DARK);
    CHECK_EQ(ui_text_star(&cv, 20, 10, UI_STAR "42", f, UI_TEXT),
             gfx_text_width(f, UI_STAR "42", 1));
    const int cell = gfx_text_width(f, "*", 1);
    CHECK(count(gfx_rect_make(20, 10, cell, 16), UI_ACCENT) > 5);
    CHECK_EQ(count(gfx_rect_make(20, 10, cell, 16), UI_TEXT), 0);
    CHECK(count(R, UI_TEXT) > 10);
    /* On a key: the star stays cyan. */
    fresh(UI_THEME_DARK);
    ui_button_font(&cv, R, UI_STAR "42", UI_PANEL_HI, false, true, f);
    CHECK(count(R, UI_ACCENT) > 5);
    static const gfx_align_t k[] = { GFX_ALIGN_LEFT, GFX_ALIGN_CENTER,
                                     GFX_ALIGN_RIGHT };
    static gfx_color_t was[W * H];
    for (int i = 0; i < 3; ++i) {
        fresh(UI_THEME_DARK);
        gfx_text_in(&cv, R, "42", f, UI_TEXT, 1, k[i]);
        memcpy(was, fb, sizeof(was));
        fresh(UI_THEME_DARK);
        ui_text_star_in(&cv, R, "42", f, UI_TEXT, k[i]);
        CHECK(memcmp(was, fb, sizeof(was)) == 0);
        fresh(UI_THEME_DARK);
        ui_text_star_in(&cv, R, UI_STAR "42", f, UI_TEXT, k[i]);
        CHECK(count(R, UI_ACCENT) > 5);
    }
}

/* A key's word grows to 10 x 20 where it fits with 6px at either side. */
TEST_CASE(a_keys_word_grows_where_it_fits)
{
    const gfx_rect_t k = { 0, 0, 92, 40 };
    CHECK(ui_key_text_face("RAIL OFF", k, UI_FONT_LABEL) == &gfx_font_10x20);
    CHECK(ui_key_text_face("RAIL OFF 9", k, UI_FONT_LABEL) == UI_FONT_LABEL);
    CHECK(ui_key_text_face("A", (gfx_rect_t){ 0, 0, 92, 18 }, UI_FONT_LABEL)
          == UI_FONT_LABEL);
    CHECK(ui_key_text_face("RAIL OFF", k, UI_FONT_BODY) == UI_FONT_BODY);
}

/** @brief A plot's line colour in the cases. */
#define TRACE 0x1234u

/* A plot's line is 2px, flat or steep; the focused one's width is 3px. */
TEST_CASE(a_plots_line_is_two_pixels_wide)
{
    static const int w[] = { UI_PLOT_LINE_W, UI_PLOT_FOCUS_W };
    for (int k = 0; k < 2; ++k) {
        fresh(UI_THEME_DARK);
        ui_plot_line(&cv, 10, 40, 60, 40, w[k], TRACE);
        ui_plot_line(&cv, 100, 10, 100, 70, w[k], TRACE);
        CHECK_EQ(count(gfx_rect_make(30, 0, 1, H), TRACE), w[k]);
        CHECK_EQ(count(gfx_rect_make(80, 50, W - 80, 1), TRACE), w[k]);
    }
    /* The live plot: a steady line. */
    static const ui_plot_series_t k_series[] = {
        { "VOLT", "V", TRACE, 2, 5.0f, 0 },
    };
    static ui_plot_t p;
    ui_plot_init(&p, k_series, 1, 24.0f);
    for (int i = 0; i < 100; ++i) {
        const float v[1] = { 10.0f };
        ui_plot_push(&p, v);
    }
    ui_plot_update_scales(&p, W);
    fresh(UI_THEME_DARK);
    ui_plot_render(&p, &cv, gfx_rect_make(0, 0, W, H));
    CHECK_EQ(count(gfx_rect_make(W - 20, 0, 1, H), TRACE), UI_PLOT_LINE_W);
}

TEST_CASE(a_tick_box_and_a_scroll_bar_draw_in_their_box)
{
    const gfx_rect_t b = { 40, 20, 24, 24 };
    fresh(UI_THEME_DARK);
    ui_tick_box(&cv, b, UI_EDGE_HI, NULL);
    CHECK_EQ(fb[32 * W + 40], UI_EDGE_HI);
    CHECK_EQ(fb[32 * W + 52], BARE);
    const gfx_color_t mark = UI_ACCENT;
    ui_tick_box(&cv, b, UI_EDGE_HI, &mark);
    CHECK_EQ(fb[32 * W + 52], UI_ACCENT);
    CHECK_EQ(fb[32 * W + 43], BARE);
    fresh(UI_THEME_DARK);
    ui_scroll_bar(&cv, gfx_rect_make(100, 4, 16, 70),
                  gfx_rect_make(100, 30, 16, 24), UI_ACCENT);
    CHECK_EQ(fb[20 * W + 108], UI_PANEL_SUNK);
    CHECK_EQ(fb[40 * W + 108], UI_ACCENT);
    CHECK_EQ(fb[4 * W + 100], BARE);
}

/* The word of an output that is on keeps its bolt at either end and in the
 * middle; where both do not fit, the red word stands alone. */
TEST_CASE(the_bolt_goes_with_its_word_and_the_word_stays_where_both_do_not_fit)
{
    const gfx_font_t *f = UI_FONT_BODY;
    const int word = gfx_text_width(f, "ON", 1);
    const int w = UI_BOLT_W + word;
    const gfx_align_t k_at[] = { GFX_ALIGN_LEFT, GFX_ALIGN_CENTER,
                                 GFX_ALIGN_RIGHT };
    const int k_x[] = { R.x, R.x + (R.w - w) / 2, R.x + R.w - w };
    for (int i = 0; i < 3; ++i) {
        fresh(UI_THEME_DARK);
        ui_text_on_in(&cv, R, "ON", f, k_at[i]);
        const gfx_rect_t bolt = { (int16_t)k_x[i], R.y, UI_BOLT_W, R.h };
        const gfx_rect_t text = { (int16_t)(k_x[i] + UI_BOLT_W), R.y,
                                  (int16_t)word, R.h };
        CHECK(count(bolt, UI_DANGER) > 10);
        CHECK(count(text, UI_DANGER) > 20);
        CHECK_EQ(count(R, UI_DANGER), count(bolt, UI_DANGER)
                                          + count(text, UI_DANGER));
    }
    fresh(UI_THEME_DARK);
    const gfx_rect_t slim = { R.x, R.y, (int16_t)(word + 2), R.h };
    ui_text_on_in(&cv, slim, "ON", f, GFX_ALIGN_LEFT);
    CHECK(count(slim, UI_DANGER) > 20);
    CHECK_EQ(count(R, UI_DANGER), count(slim, UI_DANGER));
}

int main(void)
{
    RUN(a_card_is_cut_at_two_corners);
    RUN(a_cards_corners_come_back_over_what_covered_them);
    RUN(a_page_lies_over_what_was_there);
    RUN(a_key_is_round_at_four_corners);
    RUN(a_neutral_key_has_an_edge_in_the_light_theme);
    RUN(a_choice_of_a_few_raises_one_part_and_fills_none_with_cyan);
    RUN(a_flat_row_has_a_hairline_and_no_outline);
    RUN(the_parts_of_a_choice_leave_no_dead_strip);
    RUN(a_changed_value_has_a_cyan_star);
    RUN(a_keys_word_grows_where_it_fits);
    RUN(a_plots_line_is_two_pixels_wide);
    RUN(a_tick_box_and_a_scroll_bar_draw_in_their_box);
    RUN(the_bolt_goes_with_its_word_and_the_word_stays_where_both_do_not_fit);
    return test_summary("shapes");
}
