/**
 * @file
 * @brief The round GUI for nodes (shared/dial): dk518_render_scene() draws a
 *         scene the caller built, the scene-only builders give the knob's faces
 *         from plain values, and a signed ring runs anticlockwise for a
 *         negative share.
 *
 * The failures this is about: a node's scene drawn other than the knob's
 * scene of the same content; a builder whose list, value, update or
 * switch-off body differs from the one the panel's model gives; a negative
 * share drawn clockwise, or a sign change the renderer takes for the same
 * scene; a share beyond full scale drawn past a turn.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <math.h>

#include "dial_models.h"
#include "dk518_face.h"
#include "ui_theme.h"

/** @brief Two frames: one drawn by model, one by scene. */
static gfx_color_t s_a[DK518_SIZE * DK518_SIZE];
static gfx_color_t s_b[DK518_SIZE * DK518_SIZE]; /**< the second frame */

/** @brief The body of two scenes compared: face, language, blocks, hints,
 *         rings, ticks, title.
 *  @param a one @param b the other @return true when they match */
static bool same_body(const dial_scene_t *a, const dial_scene_t *b)
{
    return a->face == b->face && a->lang == b->lang && a->deco == b->deco
           && a->ticks == b->ticks && a->tick_cur == b->tick_cur
           && a->has_title == b->has_title
           && strcmp(a->title, b->title) == 0
           && memcmp(a->block, b->block, sizeof a->block) == 0
           && memcmp(a->hint, b->hint, sizeof a->hint) == 0
           && memcmp(a->ring, b->ring, sizeof a->ring) == 0;
}

TEST_CASE(a_scene_draws_the_same_pixels_as_its_model)
{
    for (int lang = 0; lang < 2; ++lang) {
        for (int id = 0; id < DM_COUNT; ++id) {
            dial_model_t m;
            dk518_render_t ra;
            dk518_render_t rb;
            gfx_canvas_t ca;
            gfx_canvas_t cb;
            dial_scene_t s;
            dial_model(&m, id, (uint8_t)lang);
            dk518_render_init(&ra);
            dk518_render_init(&rb);
            gfx_canvas_init(&ca, s_a, DK518_SIZE, DK518_SIZE, 0);
            gfx_canvas_init(&cb, s_b, DK518_SIZE, DK518_SIZE, 0);
            CHECK_EQ(dk518_render(&ra, &ca, &m.face, &m.view), DK518_DRAWN);
            m.view.touch_press = true; /* the K518's press is a touch */
            dial_scene_build(&s, &m.face, &m.view, rb.lang);
            CHECK_EQ(dk518_render_scene(&rb, &cb, &s), DK518_DRAWN);
            CHECK(memcmp(s_a, s_b, sizeof s_a) == 0);
            CHECK_EQ(rb.lang, ra.lang);
            CHECK_EQ(dk518_render_scene(&rb, &cb, &s), DK518_SAME);
        }
    }
}

TEST_CASE(render_scene_refuses_a_bad_argument)
{
    static gfx_color_t small[240 * 240];
    dk518_render_t r;
    gfx_canvas_t c;
    dial_scene_t s;
    memset(&s, 0, sizeof s);
    dk518_render_init(&r);
    gfx_canvas_init(&c, small, 240, 240, 0);
    CHECK_EQ(dk518_render_scene(&r, &c, &s), DK518_NONE);
    gfx_canvas_init(&c, s_a, DK518_SIZE, DK518_SIZE, 0);
    CHECK_EQ(dk518_render_scene(NULL, &c, &s), DK518_NONE);
    CHECK_EQ(dk518_render_scene(&r, NULL, &s), DK518_NONE);
    CHECK_EQ(dk518_render_scene(&r, &c, NULL), DK518_NONE);
}

TEST_CASE(the_list_builder_gives_the_knobs_list)
{
    for (int lang = 0; lang < 2; ++lang) {
        dial_model_t m;
        dial_scene_t knob;
        dial_scene_t node;
        dial_model(&m, DM_NAVIGATION, (uint8_t)lang);
        dial_scene_build(&knob, &m.face, &m.view, DK_LANG_EN);
        memset(&node, 0, sizeof node);
        const dial_list_t l = {
            { "OUTPUTS", lang ? "SENSOREN" : "SENSORS", "PANEL" }, 3u, 9u };
        dk_text_copy(node.title, sizeof node.title, "SETUP");
        node.has_title = true;
        dial_scene_list(&node, (uint8_t)lang, &l);
        CHECK(same_body(&knob, &node));
        CHECK_EQ(node.ticks, 9);
        CHECK_EQ(node.tick_cur, 3);
    }
    /* More rows than ticks: the place is the third ring. */
    dial_scene_t s;
    memset(&s, 0, sizeof s);
    const dial_list_t many = { { NULL, "ROW", NULL }, 29u, 30u };
    dial_scene_list(&s, DK_LANG_EN, &many);
    CHECK_EQ(s.ticks, 0);
    CHECK(s.ring[2].used);
    CHECK_EQ(s.ring[2].end, GFX_RING_TURN);
    CHECK_STR_EQ(s.block[0].text, "");
    CHECK_STR_EQ(s.block[3].text, "30 / 30");
    /* No scene or no values: nothing changes. */
    const dial_scene_t before = s;
    dial_scene_list(&s, DK_LANG_EN, NULL);
    dial_scene_list(NULL, DK_LANG_EN, &many);
    dial_scene_value(&s, DK_LANG_EN, NULL);
    dial_scene_update(&s, DK_LANG_EN, NULL);
    dial_scene_switch_off(&s, DK_LANG_EN, NULL);
    CHECK(memcmp(&s, &before, sizeof s) == 0);
}

TEST_CASE(the_value_builder_gives_the_knobs_value)
{
    for (int lang = 0; lang < 2; ++lang) {
        dial_model_t m;
        dial_scene_t knob;
        dial_scene_t node;
        dial_model(&m, DM_VALUE_SET, (uint8_t)lang);
        dial_scene_build(&knob, &m.face, &m.view, DK_LANG_EN);
        memset(&node, 0, sizeof node);
        const dial_value_t v = { true, 5, 0, 60, 1, 5, 0, "min", false, true };
        dk_text_copy(node.title, sizeof node.title,
                     lang ? "DIMMEN NACH" : "DIM AFTER");
        node.has_title = true;
        dial_scene_value(&node, (uint8_t)lang, &v);
        CHECK(same_body(&knob, &node));
    }
    /* No value: "--", no ring, no unit; at a limit: WARN. */
    dial_scene_t s;
    memset(&s, 0, sizeof s);
    const dial_value_t none = { false, 7, 0, 10, 1, 7, 0, "V", true, false };
    dial_scene_value(&s, DK_LANG_EN, &none);
    CHECK_STR_EQ(s.block[0].text, "--");
    CHECK_STR_EQ(s.block[0].unit, "");
    CHECK(!s.ring[0].used);
    CHECK_EQ(s.block[0].color, UI_C_TEXT);
    memset(&s, 0, sizeof s);
    const dial_value_t lim = { true, 10, 0, 10, 1, 7, 1, NULL, true, false };
    dial_scene_value(&s, DK_LANG_EN, &lim);
    CHECK_STR_EQ(s.block[0].text, "1.0");
    CHECK_EQ(s.block[0].color, UI_C_WARN);
    CHECK_EQ(s.ring[0].end, GFX_RING_TURN);
}

TEST_CASE(the_update_and_switch_off_builders_give_the_knobs_faces)
{
    static const int ids[] = { DM_UPDATE_ASK, DM_UPDATE_SEND, DM_OFF_WARN,
                               DM_OFF_ASK };
    for (int lang = 0; lang < 2; ++lang) {
        for (unsigned i = 0; i < sizeof ids / sizeof ids[0]; ++i) {
            dial_model_t m;
            dial_scene_t knob;
            dial_scene_t node;
            dial_model(&m, ids[i], (uint8_t)lang);
            dial_scene_build(&knob, &m.face, &m.view, (uint8_t)lang);
            memset(&node, 0, sizeof node);
            if (m.view.upd != DIAL_UPD_NONE) {
                dial_scene_update(&node, knob.lang, &m.view);
            } else {
                dial_scene_switch_off(&node, knob.lang, &m.view);
            }
            CHECK(same_body(&knob, &node));
        }
    }
}

TEST_CASE(a_signed_ring_takes_its_direction_from_the_sign)
{
    dial_scene_t s;
    memset(&s, 0, sizeof s);
    dial_scene_signed_ring(&s, 0, 225, 900, UI_C_ACCENT);
    CHECK(s.ring[0].used);
    CHECK(!s.ring[0].ccw);
    CHECK_EQ(s.ring[0].end, GFX_RING_TURN / 4u);
    CHECK_EQ(s.ring[0].color, UI_C_ACCENT);
    dial_scene_signed_ring(&s, 1, -225, 900, UI_C_TEAL);
    CHECK(s.ring[1].ccw);
    CHECK_EQ(s.ring[1].end, GFX_RING_TURN / 4u);
    /* Beyond full scale: one turn, never more. */
    dial_scene_signed_ring(&s, 2, -2000, 900, UI_C_TEAL);
    CHECK_EQ(s.ring[2].end, GFX_RING_TURN);
    CHECK(s.ring[2].ccw);
    dial_scene_signed_ring(&s, 3, INT32_MIN, 900, UI_C_TEAL);
    CHECK_EQ(s.ring[3].end, GFX_RING_TURN);
    /* Zero and a full scale of 0 or below: the track alone. */
    dial_scene_signed_ring(&s, 4, 0, 900, UI_C_TEAL);
    CHECK(s.ring[4].used);
    CHECK_EQ(s.ring[4].end, 0u);
    CHECK(!s.ring[4].ccw);
    dial_scene_signed_ring(&s, 5, -5, 0, UI_C_TEAL);
    CHECK_EQ(s.ring[5].end, 0u);
    CHECK(!s.ring[5].ccw);
    /* A ring outside the stack, or no scene, changes nothing. */
    const dial_scene_t before = s;
    dial_scene_signed_ring(&s, -1, 5, 10, UI_C_TEAL);
    dial_scene_signed_ring(&s, DIAL_RINGS, 5, 10, UI_C_TEAL);
    dial_scene_signed_ring(NULL, 0, 5, 10, UI_C_TEAL);
    CHECK(memcmp(&s, &before, sizeof s) == 0);
}

/**
 * @brief Whether a pixel within 1px of the outermost ring's middle at
 *        @p deg (clockwise from 12 o'clock) shows the ring's full colour.
 * @param fb  the frame
 * @param deg the angle, degrees
 * @return true when one does
 */
static bool lit_at(const gfx_color_t *fb, double deg)
{
    const double a = deg * 3.14159265358979323846 / 180.0;
    const int x = (int)floor(180.0 + DK518_RING_R0 * sin(a));
    const int y = (int)floor(180.0 - DK518_RING_R0 * cos(a));
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (fb[(y + dy) * DK518_SIZE + x + dx]
                == dk518_color(UI_C_ACCENT, 255u)) {
                return true;
            }
        }
    }
    return false;
}

TEST_CASE(a_negative_share_draws_anticlockwise_from_12_oclock)
{
    dk518_render_t r;
    gfx_canvas_t c;
    dial_scene_t s;
    memset(&s, 0, sizeof s);
    s.face = DIAL_FACE_OTHER;
    dk518_render_init(&r);
    gfx_canvas_init(&c, s_a, DK518_SIZE, DK518_SIZE, 0);
    /* -12.4 degrees on a full scale of 45: 27.6% of a turn, to 99 degrees
     * anticlockwise. */
    dial_scene_signed_ring(&s, 0, -124, 450, UI_C_ACCENT);
    CHECK_EQ(dk518_render_scene(&r, &c, &s), DK518_DRAWN);
    CHECK(lit_at(s_a, -10.0));
    CHECK(lit_at(s_a, -90.0));
    CHECK(!lit_at(s_a, -110.0));
    CHECK(!lit_at(s_a, 10.0));
    CHECK(!lit_at(s_a, 90.0));
    /* The same share positive: the mirror image, a new scene. */
    dial_scene_signed_ring(&s, 0, 124, 450, UI_C_ACCENT);
    CHECK_EQ(dk518_render_scene(&r, &c, &s), DK518_DRAWN);
    CHECK(lit_at(s_a, 10.0));
    CHECK(lit_at(s_a, 90.0));
    CHECK(!lit_at(s_a, 110.0));
    CHECK(!lit_at(s_a, -10.0));
    CHECK(!lit_at(s_a, -90.0));
    CHECK_EQ(dk518_render_scene(&r, &c, &s), DK518_SAME);
    /* The lit pixels of the two arcs agree in number within 1%. */
    long cw = 0;
    long ccw = 0;
    const gfx_color_t on = dk518_color(UI_C_ACCENT, 255u);
    for (int i = 0; i < DK518_SIZE * DK518_SIZE; ++i) {
        cw += s_a[i] == on;
    }
    dial_scene_signed_ring(&s, 0, -124, 450, UI_C_ACCENT);
    dk518_render_scene(&r, &c, &s);
    for (int i = 0; i < DK518_SIZE * DK518_SIZE; ++i) {
        ccw += s_a[i] == on;
    }
    CHECK(cw > 0);
    CHECK(labs(cw - ccw) * 100L <= cw);
}

/** @brief The strings a scene drew, joined by '|'. */
static char s_said[256];

/** @brief Keep a string and hold its cells to radius 150.  @param ctx unused
 *         @param t the string */
static void said(void *ctx, const dk518_seen_t *t)
{
    (void)ctx;
    CHECK(dk518_box_inside(t->box, DK518_R_TEXT));
    strncat(s_said, t->s, sizeof s_said - strlen(s_said) - 1u);
    strncat(s_said, "|", sizeof s_said - strlen(s_said) - 1u);
}

/* A text no font holds whole: its last part goes first, a word is cut by
 * characters, a number never. */
TEST_CASE(a_text_too_long_drops_its_parts_and_never_cuts_a_number)
{
    static const struct {
        const char *text;
        const char *drawn;
        uint8_t     kind;
        uint8_t     lines;
        int16_t     y;
        bool        cut;
    } k[] = {
        { "ONE TWO", "ONE TWO|", DIAL_B_TEXT, 0u, 120, false },
        { "ONE TWO", "ONE TWO|", DIAL_B_TEXT, 9u, 120, false },
        { "VOLTAGE  123456789012345678901234567890123456", "VOLTAGE|",
          DIAL_B_TEXT, 1u, 120, true },
        { "123456789012345678901234567890123456789012345", "", DIAL_B_TEXT,
          1u, 120, true },
        { "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA",
          "AAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA|", DIAL_B_TEXT, 1u, 120,
          true },
        { "AAAA", "", DIAL_B_TEXT, 1u, 0, true },          /* off the glass */
        { "\xE2\x82\xAC", "\xE2\x82\xAC|", DIAL_B_TEXT, 1u, 120, true },
        { "-12.5", "-12.5|V|", DIAL_B_NUMBER, 1u, 120, false },
        { "123456789012345678901234567890123456789012345", "",
          DIAL_B_NUMBER, 1u, 120, true },
    };
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_a, DK518_SIZE, DK518_SIZE, 0);
    for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
        dk518_render_t r;
        dial_scene_t s;
        memset(&s, 0, sizeof s);
        s.face = DIAL_FACE_OTHER;
        dk_text_copy(s.block[0].text, sizeof s.block[0].text, k[i].text);
        dk_text_copy(s.block[0].unit, sizeof s.block[0].unit, "V");
        s.block[0].y = k[i].y;
        s.block[0].kind = k[i].kind;
        s.block[0].lines = k[i].lines;
        s.block[0].color = UI_C_TEXT;
        dk518_render_init(&r);
        r.seen = said;
        s_said[0] = '\0';
        CHECK_EQ(dk518_render_scene(&r, &c, &s), DK518_DRAWN);
        CHECK_STR_EQ(s_said, k[i].drawn);
        CHECK_EQ(r.shortened, k[i].cut ? 1u : 0u);
    }
}

TEST_CASE(the_ink_of_nothing_is_empty)
{
    gfx_rect_t b = gfx_rect_make(1, 2, 3, 4);
    CHECK(!dial_ink(NULL, "A", 0, 0, &b));
    CHECK_EQ(b.w, 0);
    CHECK(!dial_ink(&gfx_font_8x16, NULL, 0, 0, &b));
    CHECK(!dial_ink(&gfx_font_8x16, "  ", 0, 0, &b));
    /* The numeral face holds neither a letter nor its '?'. */
    CHECK(!dial_ink(&gfx_font_num_32x44, "A", 0, 0, &b));
    CHECK(dial_ink(&gfx_font_8x16, "\xE2\x82\xAC", 0, 0, &b)); /* as '?' */
    CHECK(b.w > 0 && b.h > 0);
}

int main(void)
{
    RUN(a_text_too_long_drops_its_parts_and_never_cuts_a_number);
    RUN(the_ink_of_nothing_is_empty);
    RUN(a_scene_draws_the_same_pixels_as_its_model);
    RUN(render_scene_refuses_a_bad_argument);
    RUN(the_list_builder_gives_the_knobs_list);
    RUN(the_value_builder_gives_the_knobs_value);
    RUN(the_update_and_switch_off_builders_give_the_knobs_faces);
    RUN(a_signed_ring_takes_its_direction_from_the_sign);
    RUN(a_negative_share_draws_anticlockwise_from_12_oclock);
    return test_summary("dk518_scene");
}
