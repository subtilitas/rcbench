/*
 * The rounded rectangle's path (shared/gfx/gfx_rrect.c): the outline the
 * rings of the 172 x 320 node display follow in place of a circle.
 *
 * The failures this is about: a length that is not the four straights and
 * the four quarter circles; a point at t that does not start at the top
 * center and run clockwise; t 0.5 away from the bottom center; a path that
 * is not mirror-symmetric; the inverse (the fraction of a pixel) that does
 * not undo the point; a stroke that is wider or narrower than asked,
 * stair-stepped across, lit outside its span, or that skips the wrap past
 * 12 o'clock.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>
#include <string.h>

#include "gfx_rrect.h"

/** @brief The canvas of the tests: the node display's size. @{ */
#define W 172
#define H 320
/** @} */
/** @brief The frame. */
static gfx_color_t s_fb[W * H];

/** @brief The path 2px inside a 172 x 320 frame with radius 54.
 *  @param p receives it */
static void path(gfx_rrect_t *p)
{
    gfx_rrect_make(p, 2.0f, 2.0f, (float)W - 2.0f, (float)H - 2.0f, 54.0f);
}

TEST_CASE(the_length_is_four_straights_and_a_circle)
{
    gfx_rrect_t p;
    path(&p);
    const float want = 2.0f * ((168.0f - 108.0f) + (316.0f - 108.0f))
                       + 2.0f * 3.14159265f * 54.0f;
    CHECK(fabsf(gfx_rrect_len(&p) - want) < 0.01f);
    /* A radius past half the short side is cut to it: a stadium. */
    gfx_rrect_t s;
    gfx_rrect_make(&s, 0.0f, 0.0f, 100.0f, 200.0f, 80.0f);
    CHECK(fabsf(s.r - 50.0f) < 0.001f);
    CHECK(fabsf(gfx_rrect_len(&s) - (2.0f * 100.0f + 3.14159265f * 100.0f))
          < 0.01f);
}

TEST_CASE(t_runs_clockwise_from_the_top_center)
{
    gfx_rrect_t p;
    path(&p);
    float x = 0.0f;
    float y = 0.0f;
    gfx_rrect_point(&p, 0.0f, &x, &y);
    CHECK(fabsf(x - W / 2.0f) < 0.01f && fabsf(y - 2.0f) < 0.01f);
    gfx_rrect_point(&p, 0.5f, &x, &y);
    CHECK(fabsf(x - W / 2.0f) < 0.01f && fabsf(y - (H - 2.0f)) < 0.01f);
    /* A little after 0 lies right of the center: clockwise. */
    gfx_rrect_point(&p, 0.01f, &x, &y);
    CHECK(x > W / 2.0f && fabsf(y - 2.0f) < 0.01f);
    /* A quarter of the path is the right straight's middle: the path is
     * symmetric about both axes. */
    gfx_rrect_point(&p, 0.25f, &x, &y);
    CHECK(fabsf(x - (W - 2.0f)) < 0.01f);
    CHECK(fabsf(y - H / 2.0f) < 0.01f);
    /* t wraps: 1.0 is 0, -0.25 is 0.75. */
    float x1 = 0.0f;
    float y1 = 0.0f;
    gfx_rrect_point(&p, 1.0f, &x1, &y1);
    CHECK(fabsf(x1 - W / 2.0f) < 0.01f && fabsf(y1 - 2.0f) < 0.01f);
    gfx_rrect_point(&p, -0.25f, &x, &y);
    gfx_rrect_point(&p, 0.75f, &x1, &y1);
    CHECK(fabsf(x - x1) < 0.01f && fabsf(y - y1) < 0.01f);
}

TEST_CASE(the_path_is_mirror_symmetric_and_the_inverse_undoes_a_point)
{
    gfx_rrect_t p;
    path(&p);
    for (int k = 0; k <= 100; ++k) {
        const float t = (float)k / 100.0f;
        float ax = 0.0f;
        float ay = 0.0f;
        float bx = 0.0f;
        float by = 0.0f;
        gfx_rrect_point(&p, t, &ax, &ay);
        gfx_rrect_point(&p, 1.0f - t, &bx, &by);
        CHECK(fabsf(ax + bx - (float)W) < 0.01f);   /* about the middle */
        CHECK(fabsf(ay - by) < 0.01f);
        gfx_rrect_point(&p, 0.5f - t, &bx, &by);
        CHECK(fabsf(ax - bx) < 0.01f);              /* and about the */
        CHECK(fabsf(ay + by - (float)H) < 0.01f);   /* middle row */
        float d = 1.0f;
        const float back = gfx_rrect_t_of(&p, ax, ay, &d);
        CHECK(d < 0.01f);
        CHECK(fabsf(back - t) < 0.001f || fabsf(back - t) > 0.999f);
    }
    /* A point 3px inside the right straight is 3px from the path. */
    float d = 0.0f;
    (void)gfx_rrect_t_of(&p, (float)W - 5.0f, H / 2.0f, &d);
    CHECK(fabsf(d - 3.0f) < 0.01f);
}

/** @brief The background and the stroke's colour of the stroke tests. @{ */
#define BG 0x0000u
#define FG 0xFFFFu
/** @} */

/** @brief Clear the frame and stroke a span of the path.
 *  @param t0 the span's start @param t1 its end */
static void stroke(float t0, float t1)
{
    gfx_canvas_t c;
    gfx_rrect_t p;
    gfx_canvas_init(&c, s_fb, W, H, 0);
    gfx_clear(&c, BG);
    path(&p);
    gfx_rrect_stroke(&c, &p, 2.0f, t0, t1, FG);
}

/** @brief A pixel.  @param x column @param y row @return its colour */
static gfx_color_t at(int x, int y)
{
    return s_fb[(size_t)y * W + (size_t)x];
}

TEST_CASE(a_stroke_is_its_width_across_and_lit_in_its_span_only)
{
    stroke(0.0f, 0.5f);
    /* The right straight at mid height: the path at x 170, 2px wide,
     * covers columns 169 and 170 in full; 168 and 171 stay dark. */
    CHECK_EQ(at(169, H / 2), FG);
    CHECK_EQ(at(170, H / 2), FG);
    CHECK_EQ(at(168, H / 2), BG);
    CHECK_EQ(at(171, H / 2), BG);
    /* The left side is outside the span. */
    CHECK_EQ(at(2, H / 2), BG);
    CHECK_EQ(at(3, H / 2), BG);
    /* Across a corner the coverage falls off smoothly: some pixels
     * partly lit, none outside 2px + 1px of the path. */
    int part = 0;
    gfx_rrect_t p;
    path(&p);
    for (int y = 0; y < 80; ++y) {
        for (int x = W / 2; x < W; ++x) {
            const gfx_color_t v = at(x, y);
            float d = 0.0f;
            (void)gfx_rrect_t_of(&p, (float)x + 0.5f, (float)y + 0.5f, &d);
            if (v != BG && v != FG) {
                ++part;
            }
            if (d > 2.0f) {
                CHECK_EQ(v, BG);
            }
        }
    }
    CHECK(part > 20);
}

TEST_CASE(a_span_past_12_oclock_wraps)
{
    stroke(0.9f, 0.1f);
    CHECK_EQ(at(W / 2, 2), FG);            /* 12 o'clock */
    CHECK_EQ(at(W / 2, 1), FG);
    CHECK_EQ(at(W / 2, H - 3), BG);        /* 6 o'clock */
    stroke(0.1f, 0.1f);                    /* an empty span */
    CHECK_EQ(at(W / 2, 2), BG);
    CHECK_EQ(at(169, H / 2), BG);
    stroke(0.0f, 1.0f);                    /* the whole path */
    CHECK_EQ(at(W / 2, H - 3), FG);
    CHECK_EQ(at(2, H / 2), FG);
}

TEST_CASE(a_dash_pattern_lights_its_dashes)
{
    gfx_canvas_t c;
    gfx_rrect_t p;
    gfx_canvas_init(&c, s_fb, W, H, 0);
    gfx_clear(&c, BG);
    path(&p);
    gfx_rrect_dashes(&c, &p, 2.0f, 24, 0.5f, FG);
    int lit = 0;
    int dark = 0;
    for (int x = 60; x < 112; ++x) {
        lit += at(x, 2) == FG;
        dark += at(x, 2) == BG;
    }
    CHECK(lit > 0 && dark > 0);
}

int main(void)
{
    RUN(the_length_is_four_straights_and_a_circle);
    RUN(t_runs_clockwise_from_the_top_center);
    RUN(the_path_is_mirror_symmetric_and_the_inverse_undoes_a_point);
    RUN(a_stroke_is_its_width_across_and_lit_in_its_span_only);
    RUN(a_span_past_12_oclock_wraps);
    RUN(a_dash_pattern_lights_its_dashes);
    return test_summary("gfx_rrect");
}
