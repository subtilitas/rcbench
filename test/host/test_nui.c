/**
 * @file
 * @brief The bench-style components of the touch nodes (shared/dial/nui*.c):
 *         the frames' safe shapes, the smallest target against the panel's
 *         7.2mm, the list's whole rows and position bar, the strip's buttons
 *         with BACK first at the bottom left, the display node's palette, and
 *         the finger's gesture: a tap on the release on its target, no tap off
 *         it, a drag that taps nothing and scrolls nothing, the hold-repeat of
 *         500ms and 150ms.
 *
 * The failures this is about: a target smaller on the glass than the
 * panel's; a row or a button whose corner lies outside the round glass; a
 * list that shows a cut row; a tap taken when the finger slid off; a drag
 * read as a tap or as a scroll; BACK in the band's tag where the display
 * node has it in the foot row; a repeat that runs on after the finger left
 * its key.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "node_ui.h"
#include "nui.h"
#include "ui_theme.h"

/** @brief The panel's smallest target, mm x 10 (48px at 6.67px/mm). */
#define PANEL_TAP_MM10 72

/** @brief Every frame's smallest target is the panel's or larger on its
 *  glass, and its drag threshold the panel's 8px (1.2mm) or more. */
TEST_CASE(targets_are_7_2mm_or_more_on_every_glass)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        const nui_frame_t *f = nui_frame((uint8_t)g);
        CHECK(f->tap * 100 >= PANEL_TAP_MM10 * f->px_per_mm10);
        CHECK(f->drag * 100 >= 12 * f->px_per_mm10);
        CHECK(f->pitch >= f->tap);
    }
    /* The round glass: 360px over 47.0mm. */
    CHECK_EQ(nui_frame(NUI_GEO_ROUND)->tap, 56);
    CHECK_EQ(nui_frame(NUI_GEO_RECT)->tap, 62);
}

/** @brief The round span is the circle's chord, symmetric, widest at the
 *  middle, none past the radius. */
TEST_CASE(round_span_is_the_chord_of_radius_174)
{
    const nui_frame_t *f = nui_frame(NUI_GEO_ROUND);
    int x0 = 0;
    int x1 = 0;
    CHECK(nui_span(f, 179, 181, &x0, &x1));
    CHECK_EQ(x0, 6);
    CHECK_EQ(x1, 354);
    CHECK(nui_span(f, 22, 78, &x0, &x1));
    CHECK_EQ(x0 + x1, 360);
    CHECK(x1 - x0 >= 145);
    CHECK(!nui_span(f, 0, 5, &x0, &x1));
    CHECK(!nui_span(f, 355, 360, &x0, &x1));
    /* Every pixel the span gives on its edge rows is inside the circle. */
    for (int y0 = 6; y0 < 300; y0 += 13) {
        if (!nui_span(f, y0, y0 + 56, &x0, &x1)) {
            continue;
        }
        const int ys[2] = { y0, y0 + 55 };
        for (int k = 0; k < 2; ++k) {
            const int dx = 2 * x0 + 1 - 360;
            const int dy = 2 * ys[k] + 1 - 360;
            CHECK(dx * dx + dy * dy <= 348 * 348);
            const int dx1 = 2 * (x1 - 1) + 1 - 360;
            CHECK(dx1 * dx1 + dy * dy <= 348 * 348);
            /* One column further is outside on the narrower row. */
        }
        CHECK(nui_inside(f, gfx_rect_make(x0, y0, x1 - x0, 56)));
        CHECK(!nui_inside(f, gfx_rect_make(x0 - 1, y0, x1 - x0, 56))
              || !nui_inside(f, gfx_rect_make(x0, y0, x1 - x0 + 1, 56)));
    }
}

/** @brief The 1.69's span follows the rounded corners and is the full
 *  width between them, 3px off the edge; its strip holds 3 targets, the
 *  round glass's 2. */
TEST_CASE(rectangle_span_follows_the_corners)
{
    const nui_frame_t *f = nui_frame(NUI_GEO_RECT);
    CHECK_EQ(f->w, 280);
    CHECK_EQ(f->h, 240);
    int x0 = 0;
    int x1 = 0;
    CHECK(nui_span(f, 60, 180, &x0, &x1));
    CHECK_EQ(x0, 3);
    CHECK_EQ(x1, 277);
    CHECK(nui_span(f, 4, 60, &x0, &x1));
    CHECK(x0 > 25 && x1 < 255);
    CHECK_EQ(x0, 280 - x1);
    CHECK(!nui_span(f, 0, 2, &x0, &x1));
    CHECK(!nui_span(f, 200, 239, &x0, &x1));
    CHECK_EQ(nui_strip_max(f), 3u);
    CHECK_EQ(nui_strip_max(nui_frame(NUI_GEO_ROUND)), 2u);
    CHECK_EQ(nui_strip_max(NULL), 0u);
}

/** @brief A list shows whole rows only, as many as fit, and a position bar
 *  inside the glass when not all fit; the first row is clamped. */
TEST_CASE(a_list_shows_whole_rows_and_a_position_bar)
{
    const nui_frame_t *f = nui_frame(NUI_GEO_ROUND);
    nui_row_t rows[6];
    for (int i = 0; i < 6; ++i) {
        rows[i] = (nui_row_t){ "ROW", "VAL", 0u, 0u };
    }
    nui_page_t p;
    nui_page_init(&p, NUI_GEO_ROUND);
    CHECK_EQ(nui_list(&p, f->body_y, f->body_y2, rows, 2u, 0u, 0x200u,
                      NUI_K_ROW), 2);
    CHECK_EQ(p.n, 2);
    nui_page_init(&p, NUI_GEO_ROUND);
    CHECK_EQ(nui_list(&p, f->body_y, f->body_y2, rows, 6u, 9u, 0x200u,
                      NUI_K_ROW), 3);
    CHECK_EQ(p.n, 4);
    CHECK_EQ(p.it[0].act, 0x203);
    CHECK_EQ(p.it[3].kind, NUI_K_SCROLL);
    CHECK_EQ(p.it[3].act, 0);   /* the bar is no control */
    for (unsigned i = 0u; i < p.n; ++i) {
        CHECK(nui_inside(f, p.it[i].r));
        if (p.it[i].act != 0u) {
            CHECK(p.it[i].r.h >= f->tap && p.it[i].r.w >= f->tap);
        }
        CHECK(p.it[i].r.y + p.it[i].r.h <= f->body_y2);
    }
}

/** @brief The strip's buttons share the span, each the smallest target or
 *  larger, inside the glass. */
TEST_CASE(strip_buttons_fit_the_glass)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        const nui_frame_t *f = nui_frame((uint8_t)g);
        for (unsigned n = 1u; n <= 2u; ++n) {
            nui_page_t p;
            const nui_btn_t b[2] = { { "A", 1u, 0u, 0u }, { "B", 2u, 0u, 0u } };
            nui_page_init(&p, (uint8_t)g);
            nui_strip(&p, b, n);
            CHECK_EQ(p.n, n);
            for (unsigned i = 0u; i < p.n; ++i) {
                CHECK(nui_inside(f, p.it[i].r));
                CHECK(p.it[i].r.w >= f->tap);
                CHECK(p.it[i].r.h >= f->tap);
            }
        }
    }
}

/** @brief On every frame the band's tag is a title with no tap, and BACK is
 *  the strip's first button, the leftmost of its row at the bottom, as the
 *  display node has it in the foot row. */
TEST_CASE(back_is_the_strips_first_button_on_every_frame)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        const nui_frame_t *f = nui_frame((uint8_t)g);
        CHECK(f->back_strip);
        nui_page_t p;
        nui_page_init(&p, (uint8_t)g);
        nui_band(&p, "TITLE", "BACK", 1u, NULL);
        CHECK_EQ(p.it[0].kind, NUI_K_TAG);
        CHECK_EQ(p.it[0].act, 0);
        CHECK((p.it[0].flags & NUI_F_BACK) == 0u);
        CHECK_EQ(p.back, 1);
        const nui_btn_t b = { "SAVE", 6u, 0u, 0u };
        nui_strip(&p, &b, 1u);
        const nui_item_t *bk = nui_find(&p, 1u);
        const nui_item_t *sv = nui_find(&p, 6u);
        CHECK(bk != NULL && sv != NULL);
        CHECK(bk->r.x < sv->r.x);
        CHECK_EQ(bk->r.y, f->strip_y);
        CHECK_STR_EQ(bk->text, "BACK");
        CHECK(bk->r.h >= 48 && bk->r.w >= 48);
        /* No BACK asked for: no BACK button. */
        nui_page_init(&p, (uint8_t)g);
        nui_band(&p, "TITLE", NULL, 0u, NULL);
        nui_strip(&p, &b, 1u);
        CHECK(nui_find(&p, 1u) == NULL);
        CHECK_EQ(p.n, 2);
    }
}

/** @brief Every colour of the nodes' screens is the panel's dark theme's. */
TEST_CASE(the_palette_is_the_panels_dark_theme)
{
    for (unsigned id = 0u; id < (unsigned)UI_C_COUNT; ++id) {
        const uint32_t c = ui_theme_rgb24(UI_THEME_DARK, (ui_color_id_t)id);
        CHECK_EQ(nui_color((uint8_t)id),
                 GFX_RGB((c >> 16) & 0xFFu, (c >> 8) & 0xFFu, c & 0xFFu));
    }
}

/** @brief A word on a face has the ink that reads better: dark on the red of
 *  STOP, on amber, green and the accent, light on a key and a card. */
TEST_CASE(a_word_on_a_face_has_the_better_ink)
{
    static const uint8_t k_dark[] = { UI_C_DANGER_FILL, UI_C_DANGER, UI_C_WARN,
                                      UI_C_OK, UI_C_ACCENT, UI_C_EDGE_HI };
    static const uint8_t k_light[] = { UI_C_BG, UI_C_PANEL, UI_C_PANEL_HI,
                                       UI_C_PANEL_SUNK, UI_C_EDGE };
    for (size_t i = 0u; i < sizeof k_dark; ++i) {
        CHECK_EQ(nui_ink(nui_color(k_dark[i])), NUI_C_INK);
    }
    for (size_t i = 0u; i < sizeof k_light; ++i) {
        CHECK_EQ(nui_ink(nui_color(k_light[i])), NUI_C_TEXT);
    }
}

/** @brief A canvas for the shapes: 40 x 40. */
static gfx_color_t g_shape[40 * 40];

/** @brief A card is cut at the top left and the bottom right corner, a key
 *  round at all four and a tag cut at the other two; each fills its box. */
TEST_CASE(a_card_is_cut_and_a_key_is_round)
{
    gfx_canvas_t c;
    gfx_canvas_init(&c, g_shape, 40, 40, 40);
    const gfx_rect_t r = gfx_rect_make(0, 0, 40, 40);
    const gfx_color_t bg = NUI_C_BG;
    gfx_clear(&c, bg);
    nui_card(&c, r, NUI_C_CARD, NUI_C_EDGE);
    CHECK_EQ(g_shape[0], bg);
    CHECK_EQ(g_shape[40 * 40 - 1], bg);
    CHECK_EQ(g_shape[39], NUI_C_EDGE);
    CHECK_EQ(g_shape[39 * 40], NUI_C_EDGE);
    gfx_clear(&c, bg);
    nui_key(&c, r, NUI_C_KEY, NUI_C_ACCENT);
    CHECK_EQ(g_shape[0], bg);
    CHECK_EQ(g_shape[39], bg);
    CHECK_EQ(g_shape[39 * 40], bg);
    CHECK_EQ(g_shape[40 * 40 - 1], bg);
    CHECK_EQ(g_shape[20], NUI_C_ACCENT);
    CHECK_EQ(g_shape[20 * 40 + 20], NUI_C_KEY);
    gfx_clear(&c, bg);
    nui_tag(&c, r, "", nui_font(NUI_FONT_8), 10);
    CHECK_EQ(g_shape[0], NUI_C_ACCENT);
    CHECK_EQ(g_shape[39], bg);
    CHECK_EQ(g_shape[39 * 40], bg);
    CHECK_EQ(g_shape[40 * 40 - 1], NUI_C_ACCENT);
}

/** @brief A page holds NUI_ITEMS items; one more goes to the spare and
 *  marks the page full. */
TEST_CASE(a_full_page_says_so)
{
    nui_page_t p;
    nui_page_init(&p, NUI_GEO_ROUND);
    for (int i = 0; i < NUI_ITEMS; ++i) {
        (void)nui_add(&p, NUI_K_TEXT, gfx_rect_make(0, 0, 1, 1), 0u);
    }
    CHECK(!p.full);
    const nui_item_t *it = nui_add(&p, NUI_K_TEXT, gfx_rect_make(0, 0, 1, 1), 7u);
    CHECK(p.full);
    CHECK(it == &p.spare);
    CHECK_EQ(p.n, NUI_ITEMS);
}

/** @brief nui_fit() takes the largest font that fits and falls back from
 *  the numerals for a text they do not hold. */
TEST_CASE(fit_takes_the_largest_that_fits)
{
    CHECK_EQ(nui_fit("12.4", 200, 50, NUI_FONT_N32), NUI_FONT_N32);
    CHECK_EQ(nui_fit("12.4", 100, 50, NUI_FONT_N32), NUI_FONT_N24);
    CHECK_EQ(nui_fit("--", 200, 50, NUI_FONT_N32), NUI_FONT_N32);
    CHECK_EQ(nui_fit("AB", 200, 50, NUI_FONT_N32), NUI_FONT_16);
    CHECK_EQ(nui_fit("SETUP", 50, 20, NUI_FONT_16), NUI_FONT_10);
    CHECK_EQ(nui_fit("VERY LONG TEXT INDEED", 20, 20, NUI_FONT_16),
             NUI_FONT_6);
    char b[6];
    nui_copy(b, sizeof b, "AB\xC3\x84\xC3\x84");
    CHECK(strcmp(b, "AB\xC3\x84") == 0);
    nui_copy(b, sizeof b, NULL);
    CHECK_EQ(b[0], '\0');
}

/** @brief The time of the case, ms. */
static uint32_t s_now;

/** @brief One read.  @param t the gesture @param p the page @param down a
 *  finger @param x column @param y row @return what it gave */
static nui_ev_t step(nui_touch_t *t, const nui_page_t *p, bool down, int x,
                     int y)
{
    nui_ev_t ev;
    nui_touch_step(t, p, down, x, y, s_now, &ev);
    s_now += 20u;
    return ev;
}

/** @brief A page with two buttons and a repeat key.  @param p the page */
static void two_buttons(nui_page_t *p)
{
    nui_page_init(p, NUI_GEO_ROUND);
    nui_item_t *a = nui_add(p, NUI_K_BTN, gfx_rect_make(100, 100, 60, 60), 1u);
    a->flags = 0u;
    nui_item_t *b = nui_add(p, NUI_K_BTN, gfx_rect_make(200, 100, 60, 60), 2u);
    b->flags = NUI_F_OFF;
    nui_item_t *r = nui_add(p, NUI_K_KEY, gfx_rect_make(100, 200, 60, 60), 3u);
    r->flags = NUI_F_REPEAT;
}

/** @brief A tap acts on the release on its target, a target that takes
 *  none says so, a release off the target taps nothing. */
TEST_CASE(a_tap_acts_on_the_release_on_its_target)
{
    nui_page_t p;
    nui_touch_t t;
    two_buttons(&p);
    nui_touch_init(&t);
    nui_ev_t ev = step(&t, &p, true, 120, 120);
    CHECK_EQ(ev.tap, 0);
    CHECK_EQ(nui_touch_pressed(&t, &p), 1);
    ev = step(&t, &p, true, 122, 121);
    CHECK_EQ(ev.tap, 0);
    ev = step(&t, &p, false, 0, 0);
    CHECK_EQ(ev.tap, 1);
    CHECK(!ev.tap_off);
    (void)step(&t, &p, true, 220, 120);
    CHECK_EQ(nui_touch_pressed(&t, &p), 0);
    ev = step(&t, &p, false, 0, 0);
    CHECK_EQ(ev.tap, 2);
    CHECK(ev.tap_off);
    /* Down on a target, slid off it within the drag threshold: no tap. */
    (void)step(&t, &p, true, 158, 120);
    (void)step(&t, &p, true, 164, 120);
    CHECK_EQ(nui_touch_pressed(&t, &p), 0);
    ev = step(&t, &p, false, 0, 0);
    CHECK_EQ(ev.tap, 0);
    /* Down beside every target: nothing. */
    (void)step(&t, &p, true, 10, 180);
    ev = step(&t, &p, false, 0, 0);
    CHECK_EQ(ev.tap, 0);
}

/** @brief A move past the threshold is a drag: no tap, and nothing
 *  scrolls: the event holds a tap and nothing else. */
TEST_CASE(a_drag_taps_nothing_and_scrolls_nothing)
{
    nui_page_t p;
    nui_touch_t t;
    two_buttons(&p);
    nui_touch_init(&t);
    nui_ev_t ev;
    (void)step(&t, &p, true, 130, 130);
    for (int y = 130; y >= 0; y -= 10) {
        ev = step(&t, &p, true, 130, y);
        CHECK_EQ(ev.tap, 0);
    }
    CHECK_EQ(nui_touch_pressed(&t, &p), 0);
    for (int y = 0; y <= 200; y += 10) {
        ev = step(&t, &p, true, 130, y);
        CHECK_EQ(ev.tap, 0);
    }
    ev = step(&t, &p, false, 0, 0);
    CHECK_EQ(ev.tap, 0);
    /* The same finger that stays where it went down taps. */
    (void)step(&t, &p, true, 130, 130);
    ev = step(&t, &p, false, 0, 0);
    CHECK_EQ(ev.tap, 1);
}

/** @brief A repeat key acts on the press, again after 500ms, then every
 *  150ms, and stops when the finger leaves it. */
TEST_CASE(a_repeat_key_acts_on_the_press_and_repeats)
{
    nui_page_t p;
    nui_touch_t t;
    two_buttons(&p);
    nui_touch_init(&t);
    s_now = 1000u;
    int taps = 0;
    nui_ev_t ev = step(&t, &p, true, 130, 230);
    taps += ev.tap == 3u;
    CHECK_EQ(taps, 1);
    /* 1020 to 1480: none; 1500 the second; then 1650, 1800, 1950. */
    while (s_now < 1500u) {
        ev = step(&t, &p, true, 130, 230);
        taps += ev.tap == 3u;
    }
    CHECK_EQ(taps, 1);
    while (s_now <= 1960u) {
        ev = step(&t, &p, true, 130, 230);
        taps += ev.tap == 3u;
    }
    CHECK_EQ(taps, 5);
    /* Off the key: no more. */
    for (int i = 0; i < 20; ++i) {
        ev = step(&t, &p, true, 300, 300);
        taps += ev.tap == 3u;
    }
    ev = step(&t, &p, false, 0, 0);
    taps += ev.tap == 3u;
    CHECK_EQ(taps, 5);
}

/** @brief The hit is the last added target holding the point. */
TEST_CASE(hit_finds_the_topmost_target)
{
    nui_page_t p;
    nui_page_init(&p, NUI_GEO_ROUND);
    (void)nui_add(&p, NUI_K_BTN, gfx_rect_make(0, 0, 100, 100), 1u);
    (void)nui_add(&p, NUI_K_TEXT, gfx_rect_make(0, 0, 100, 100), 0u);
    nui_item_t *b = nui_add(&p, NUI_K_BTN, gfx_rect_make(50, 50, 10, 10), 2u);
    b->flags = NUI_F_OFF;
    bool off = false;
    CHECK_EQ(nui_hit(&p, 10, 10, &off), 1);
    CHECK(!off);
    CHECK_EQ(nui_hit(&p, 55, 55, &off), 2);
    CHECK(off);
    CHECK_EQ(nui_hit(&p, 150, 10, NULL), 0);
    CHECK(nui_find(&p, 2) == b);
    CHECK(nui_find(&p, 9) == NULL);
}

/** @brief A title wider than the rectangle's band drops its first words, a
 *  last word stays whole however long it is. */
TEST_CASE(a_title_too_wide_for_the_band_drops_its_first_words)
{
    static const struct {
        const char *title;
        const char *shown;
    } k[] = {
        { "MESSBEREICH", "MESSBEREICH" },
        { "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW-MESSBEREICH", "MESSBEREICH" },
        { "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW"
          " END", "END" },
        { NULL, "" },
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        nui_page_t p;
        nui_page_init(&p, NUI_GEO_RECT);
        nui_band(&p, k[i].title, NULL, 0u, NULL);
        const nui_item_t *tag = NULL;
        for (unsigned j = 0; j < p.n; ++j) {
            if (p.it[j].kind == NUI_K_TAG) {
                tag = &p.it[j];
            }
        }
        CHECK(tag != NULL);
        if (tag != NULL) {
            CHECK_STR_EQ(tag->text, k[i].shown);
            CHECK(gfx_text_width(nui_font(NUI_FONT_6), tag->text, 1)
                  <= tag->r.w - 8);
        }
    }
    /* One word alone, and a mark at the very end, leave nothing to drop. */
    static const char *const k_whole[] = {
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW",
        "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW-",
    };
    for (size_t i = 0; i < 2u; ++i) {
        nui_page_t p;
        nui_page_init(&p, NUI_GEO_RECT);
        nui_band(&p, k_whole[i], NULL, 0u, NULL);
        CHECK_EQ(p.n, 1);
        CHECK_EQ(p.it[0].text[0], 'W');
    }
}

/** @brief After a read that came late the key repeats once, and then at its
 *  period again: no burst for the time it missed. */
TEST_CASE(a_repeat_key_read_late_repeats_once)
{
    nui_page_t p;
    nui_touch_t t;
    nui_ev_t ev;
    two_buttons(&p);
    nui_touch_init(&t);
    nui_touch_step(&t, &p, true, 120, 220, 1000u, &ev);
    CHECK_EQ(ev.tap, 3);
    const uint32_t late = 1000u + NUI_REPEAT_MS + 5u * NUI_REPEAT_EVERY_MS;
    nui_touch_step(&t, &p, true, 120, 220, late, &ev);
    CHECK_EQ(ev.tap, 3);
    nui_touch_step(&t, &p, true, 120, 220, late + 1u, &ev);
    CHECK_EQ(ev.tap, 0);
    nui_touch_step(&t, &p, true, 120, 220, late + NUI_REPEAT_EVERY_MS - 1u,
                   &ev);
    CHECK_EQ(ev.tap, 0);
    nui_touch_step(&t, &p, true, 120, 220, late + NUI_REPEAT_EVERY_MS, &ev);
    CHECK_EQ(ev.tap, 3);
    /* Held on, but beside the key: no repeat; and nothing on the release. */
    nui_touch_step(&t, &p, true, 175, 220, late + 1000u, &ev);
    CHECK_EQ(ev.tap, 0);
    nui_touch_step(&t, &p, false, 0, 0, late + 1010u, &ev);
    CHECK_EQ(ev.tap, 0);
}

/** @brief No frame has no strip. */
TEST_CASE(no_frame_takes_no_strip_buttons)
{
    CHECK_EQ(nui_strip_max(NULL), 0);
}

int main(void)
{
    RUN(targets_are_7_2mm_or_more_on_every_glass);
    RUN(round_span_is_the_chord_of_radius_174);
    RUN(rectangle_span_follows_the_corners);
    RUN(a_list_shows_whole_rows_and_a_position_bar);
    RUN(strip_buttons_fit_the_glass);
    RUN(back_is_the_strips_first_button_on_every_frame);
    RUN(the_palette_is_the_panels_dark_theme);
    RUN(a_word_on_a_face_has_the_better_ink);
    RUN(a_card_is_cut_and_a_key_is_round);
    RUN(a_full_page_says_so);
    RUN(fit_takes_the_largest_that_fits);
    RUN(a_tap_acts_on_the_release_on_its_target);
    RUN(a_drag_taps_nothing_and_scrolls_nothing);
    RUN(a_repeat_key_acts_on_the_press_and_repeats);
    RUN(hit_finds_the_topmost_target);
    RUN(a_title_too_wide_for_the_band_drops_its_first_words);
    RUN(a_repeat_key_read_late_repeats_once);
    RUN(no_frame_takes_no_strip_buttons);
    return test_summary("nui");
}
