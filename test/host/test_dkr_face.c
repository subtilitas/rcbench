/*
 * The round GUI's scenes drawn on a 172 x 320 portrait display
 * (shared/dial/dkr_draw.c), the Waveshare ESP32-C6-Touch-LCD-1.47's.
 *
 * The failures this is about: a ring that does not run along the
 * screen's edge from 12 o'clock, clockwise for a positive share and
 * anticlockwise for a negative one, as the round face's ring runs; a
 * half turn that lights the wrong side; a track drawn where the arc is,
 * or none; the text area reaching into the rings; cells that overlap or
 * leave the text area; a string outside the text area or its cell; a
 * scene drawn again when nothing changed, or not drawn when it did; a
 * canvas of another size drawn on.  The faces the node builds are drawn
 * through this renderer by test_node_rface and test_node_aface as well.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "dk518_face.h"
#include "dkr_face.h"
#include "gfx_rrect.h"
#include "ui_theme.h"

/** @brief The frame. */
static gfx_color_t s_fb[DKR_W * DKR_H];

/** @brief A canvas over the frame.  @param c receives it */
static void canvas(gfx_canvas_t *c)
{
    gfx_canvas_init(c, s_fb, DKR_W, DKR_H, 0);
}

/** @brief A pixel of the frame.  @param x column @param y row
 *  @return its colour */
static gfx_color_t px(int x, int y)
{
    return s_fb[(size_t)y * DKR_W + (size_t)x];
}

/** @brief An empty scene of the OTHER face.  @param s receives it */
static void empty(dial_scene_t *s)
{
    memset(s, 0, sizeof *s);
    s->face = DIAL_FACE_OTHER;
}

/** @brief What the strings of a face did. */
typedef struct {
    int strings;  /**< strings drawn */
    int outside;  /**< outside the text area (DKR_TEXT_IN) */
    int off_cell; /**< cell strings outside their cell */
} seen_t;

/** @brief dkr_seen_fn: checks each string.  @param ctx seen_t
 *  @param t the string */
static void on_seen(void *ctx, const dkr_seen_t *t)
{
    seen_t *s = ctx;
    ++s->strings;
    if (!dkr_box_inside(t->box, t->in)) {
        ++s->outside;
    }
    if (t->cell >= 0) {
        const gfx_rect_t c = dkr_cell_rect(t->cell);
        if (t->box.x < c.x || t->box.y < c.y
            || t->box.x + t->box.w > c.x + c.w
            || t->box.y + t->box.h > c.y + c.h) {
            ++s->off_cell;
        }
    }
}

TEST_CASE(the_text_area_lies_inside_the_innermost_ring)
{
    /* The outline: R5.75mm on the 17.75mm of 172 columns, 55.7px. */
    CHECK_EQ(DKR_OUTLINE_R, 56);
    const int inner = dkr_ring_inset(DIAL_RINGS - 1) + DKR_RING_W;
    CHECK(DKR_TEXT_IN > inner);
    CHECK(DKR_SHAPE_IN > inner && DKR_SHAPE_IN <= DKR_TEXT_IN);
    CHECK_EQ(dkr_ring_inset(0), DKR_RING_IN0);
    CHECK_EQ(dkr_ring_inset(1) - dkr_ring_inset(0), DKR_RING_PITCH);
    /* The inside test: the middle is in, a corner pixel and the edge's
     * columns are out. */
    CHECK(dkr_box_inside(gfx_rect_make(80, 150, 10, 10), DKR_TEXT_IN));
    CHECK(!dkr_box_inside(gfx_rect_make(DKR_TEXT_IN, DKR_TEXT_IN, 4, 4),
                          DKR_TEXT_IN));
    CHECK(!dkr_box_inside(gfx_rect_make(DKR_TEXT_IN - 1, 150, 4, 4),
                          DKR_TEXT_IN));
    CHECK(dkr_box_inside(gfx_rect_make(DKR_TEXT_IN, 150, 4, 4),
                         DKR_TEXT_IN));
    CHECK(dkr_box_inside(gfx_rect_make(0, 0, 0, 0), DKR_TEXT_IN));
    /* Six cells inside the text area, none over another. */
    for (int i = 0; i < DIAL_CELLS; ++i) {
        const gfx_rect_t c = dkr_cell_rect(i);
        CHECK(c.w > 0 && c.h > 0);
        CHECK(dkr_box_inside(c, DKR_TEXT_IN));
        for (int k = i + 1; k < DIAL_CELLS; ++k) {
            gfx_rect_t o;
            CHECK(!gfx_rect_intersect(c, dkr_cell_rect(k), &o));
        }
    }
    CHECK_EQ(dkr_cell_rect(DIAL_CELLS).w, 0);
    CHECK_EQ(dkr_cell_rect(-1).w, 0);
}

TEST_CASE(each_ring_follows_the_outline_inside_the_one_before)
{
    for (int i = 0; i < DIAL_RINGS; ++i) {
        gfx_rrect_t p;
        dkr_ring_path(i, &p);
        const float c = (float)dkr_ring_inset(i) + DKR_RING_W / 2.0f;
        CHECK(fabsf(p.x0 - c) < 0.01f && fabsf(p.y0 - c) < 0.01f);
        CHECK(fabsf(p.x1 - (DKR_W - c)) < 0.01f);
        CHECK(fabsf(p.y1 - (DKR_H - c)) < 0.01f);
        /* The same corner centers as the outline: concentric. */
        CHECK(fabsf(p.r - (DKR_OUTLINE_R - c)) < 0.01f);
        float x = 0.0f;
        float y = 0.0f;
        gfx_rrect_point(&p, 0.5f, &x, &y);
        CHECK(fabsf(x - DKR_W / 2.0f) < 0.01f);
        if (i > 0) {
            gfx_rrect_t o;
            dkr_ring_path(i - 1, &o);
            CHECK(gfx_rrect_len(&p) < gfx_rrect_len(&o));
        }
    }
}

TEST_CASE(a_half_turn_lights_the_right_side_and_anticlockwise_the_left)
{
    dial_scene_t s;
    dkr_render_t r;
    gfx_canvas_t c;
    canvas(&c);
    empty(&s);
    s.ring[0].used = true;
    s.ring[0].color = UI_C_ACCENT;
    s.ring[0].end = GFX_RING_TURN / 2u;
    dkr_render_init(&r);
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    const gfx_color_t arc = dk518_color(UI_C_ACCENT, 255u);
    const gfx_color_t track = dk518_color(UI_C_ACCENT, 56u);
    const int in = dkr_ring_inset(0);
    CHECK_EQ(px(DKR_W - 1 - in, DKR_H / 2), arc);   /* 3 o'clock */
    CHECK_EQ(px(DKR_W - 2 - in, DKR_H / 2), arc);
    CHECK_EQ(px(in, DKR_H / 2), track);             /* 9 o'clock */
    CHECK_EQ(px(DKR_W / 2 + 10, in), arc);          /* just past 12 */
    CHECK_EQ(px(DKR_W / 2 - 10, in), track);        /* just before 12 */
    s.ring[0].ccw = true;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    CHECK_EQ(px(DKR_W - 1 - in, DKR_H / 2), track);
    CHECK_EQ(px(in, DKR_H / 2), arc);
    CHECK_EQ(px(DKR_W / 2 - 10, in), arc);
    /* A full turn lights both sides, none lights neither. */
    s.ring[0].ccw = false;
    s.ring[0].end = GFX_RING_TURN;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    CHECK_EQ(px(in, DKR_H / 2), arc);
    CHECK_EQ(px(DKR_W - 1 - in, DKR_H / 2), arc);
    s.ring[0].end = 0u;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    CHECK_EQ(px(in, DKR_H / 2), track);
    CHECK_EQ(px(DKR_W - 1 - in, DKR_H / 2), track);
    /* Inside the ring the background. */
    CHECK_EQ(px(DKR_W / 2, DKR_H / 2), dk518_color(UI_C_BG, 255u));
}

TEST_CASE(an_unchanged_scene_is_not_drawn_again)
{
    dial_scene_t s;
    dkr_render_t r;
    gfx_canvas_t c;
    canvas(&c);
    empty(&s);
    s.has_title = true;
    strcpy(s.title, "ANGLE-3A10");
    dkr_render_init(&r);
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_SAME);
    s.bars = 3u;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    r.valid = false;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    /* Another size, or a NULL, draws nothing. */
    gfx_canvas_t sq;
    gfx_canvas_init(&sq, s_fb, 172, 172, 0);
    CHECK_EQ(dkr_render_scene(&r, &sq, &s), DKR_NONE);
    CHECK_EQ(dkr_render_scene(NULL, &c, &s), DKR_NONE);
    CHECK_EQ(dkr_render_scene(&r, NULL, &s), DKR_NONE);
    CHECK_EQ(dkr_render_scene(&r, &c, NULL), DKR_NONE);
    CHECK(!dkr_render_init(NULL));
}

TEST_CASE(a_lists_ticks_show_the_focus_in_the_accent)
{
    dial_scene_t s;
    dkr_render_t r;
    gfx_canvas_t c;
    canvas(&c);
    empty(&s);
    dkr_render_init(&r);
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    const gfx_color_t accent = dk518_color(UI_C_ACCENT, 255u);
    int lit = 0;
    for (int i = 0; i < DKR_W * DKR_H; ++i) {
        lit += s_fb[i] == accent;
    }
    CHECK_EQ(lit, 0);
    s.ticks = 5u;
    s.tick_cur = 2u;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    for (int y = 0; y < DKR_H; ++y) {
        for (int x = 0; x < DKR_W; ++x) {
            const bool rim = !dkr_box_inside(gfx_rect_make(x, y, 1, 1),
                                             DKR_SHAPE_IN);
            if (px(x, y) == accent) {
                CHECK(rim);       /* the ticks stay in the ring band */
                ++lit;
            }
        }
    }
    CHECK(lit > 0);
}

TEST_CASE(six_wide_cells_keep_their_strings_inside)
{
    static const char *const v[DIAL_CELLS] = {
        "25.15", "-123.4", "3456", "12345", "278.0", "71.5",
    };
    static const char *const u[DIAL_CELLS] = {
        "V", "A", "W", "mAh", "Wh", "°C",
    };
    dial_scene_t s;
    dkr_render_t r;
    gfx_canvas_t c;
    seen_t seen;
    canvas(&c);
    empty(&s);
    s.face = DIAL_FACE_READING;
    s.has_title = true;
    strcpy(s.title, "POWER-3A10");
    s.pill = DIAL_PILL_WORD;
    strcpy(s.pill_text, "PANEL");
    s.bars = 4u;
    s.bars_color = UI_C_OK;
    s.batt_known = true;
    s.batt_pct = 80u;
    for (int i = 0; i < DIAL_CELLS; ++i) {
        s.cell[i].used = true;
        s.cell[i].color = UI_C_TEXT;
        snprintf(s.cell[i].label, sizeof s.cell[i].label, "%s",
                 i == 3 ? "VERBRAUCHT" : "VOLT");
        snprintf(s.cell[i].value, sizeof s.cell[i].value, "%s", v[i]);
        snprintf(s.cell[i].unit, sizeof s.cell[i].unit, "%s", u[i]);
        s.ring[i].used = true;
        s.ring[i].color = UI_C_ACCENT;
        s.ring[i].end = GFX_RING_TURN / (uint32_t)(i + 2);
    }
    memset(&seen, 0, sizeof seen);
    dkr_render_init(&r);
    r.seen = on_seen;
    r.seen_ctx = &seen;
    CHECK_EQ(dkr_render_scene(&r, &c, &s), DKR_DRAWN);
    CHECK(seen.strings >= 3 * DIAL_CELLS + 2);
    CHECK_EQ(seen.outside, 0);
    CHECK_EQ(seen.off_cell, 0);
    CHECK_EQ(r.shortened, 0u);
}

int main(void)
{
    RUN(the_text_area_lies_inside_the_innermost_ring);
    RUN(each_ring_follows_the_outline_inside_the_one_before);
    RUN(a_half_turn_lights_the_right_side_and_anticlockwise_the_left);
    RUN(an_unchanged_scene_is_not_drawn_again);
    RUN(a_lists_ticks_show_the_focus_in_the_accent);
    RUN(six_wide_cells_keep_their_strings_inside);
    return test_summary("dkr_face");
}
