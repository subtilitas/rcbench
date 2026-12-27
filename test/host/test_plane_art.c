/**
 * @file
 * @brief The drawing of every type at every combination of its counts
 *         (plane_art.h): each position has a place, no two dots are closer than
 *         a tap target, no label lies on a dot or on another label, everything
 *         is inside the drawing and clear of the button in its corner, and
 *         every label and name fits in English and German.
 *
 * All through the screen as well: the controls of a page overlap nowhere and
 * are 48px or more.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "plane_screen_rig.h"

#include "../../shared/ui/plane/plane_art.h"
#include "../../shared/ui/plane/plane_int.h"

/* Calls @p fn for every combination of @p type's counts. */
static unsigned each_plane(plane_type_t type, void (*fn)(const plane_t *p))
{
    plane_ask_t ask[PLANE_ASK_COUNT];
    plane_range_t r[PLANE_ASK_COUNT];
    unsigned at[PLANE_ASK_COUNT] = { 0u }, n = 0u, runs = 0u;
    for (int a = 0; a < (int)PLANE_ASK_COUNT; ++a) {
        if (plane_ask(type, (plane_ask_t)a, &r[n])) {
            ask[n++] = (plane_ask_t)a;
        }
    }
    for (;;) {
        plane_t p = fresh(type);
        for (unsigned i = 0u; i < n; ++i) {
            CHECK_EQ(plane_set_count(&p, ask[i], r[i].min + at[i]), PLANE_OK);
        }
        fn(&p);
        ++runs;
        unsigned i = 0u;
        while (i < n && ++at[i] > (unsigned)(r[i].max - r[i].min)) {
            at[i++] = 0u;
        }
        if (i == n) {
            return runs;
        }
    }
}

static bool meet(gfx_rect_t a, gfx_rect_t b)
{
    gfx_rect_t both;
    return gfx_rect_intersect(a, b, &both) && !gfx_rect_empty(both);
}

static bool inside(gfx_rect_t r)
{
    return r.x >= 0 && r.y >= 0 && r.x + r.w <= PLANE_ART_W
           && r.y + r.h <= PLANE_ART_H + 3;
}

static gfx_rect_t dot_of(const plane_spot_t *s)
{
    return gfx_rect_make(s->x - PLANE_ART_DOT, s->y - PLANE_ART_DOT,
                         2 * PLANE_ART_DOT, 2 * PLANE_ART_DOT);
}

/* The label's ink in its box, by its alignment. */
static gfx_rect_t ink_of(const plane_t *p, plane_key_t key,
                         const plane_spot_t *s)
{
    char buf[64];
    const int w = 10 * gfx_text_cells(pl_pos_label(p, key, buf, sizeof(buf)));
    CHECK(w > 0);
    CHECK(w <= s->label.w);
    int x = s->label.x;
    if (s->align == (uint8_t)GFX_ALIGN_CENTER) {
        x += (s->label.w - w) / 2;
    } else if (s->align == (uint8_t)GFX_ALIGN_RIGHT) {
        x += s->label.w - w;
    }
    return gfx_rect_make(x, s->label.y, w, s->label.h);
}

/* The button in the drawing's corner, in its units. */
static const gfx_rect_t k_corner = { 485, 5, 155, 48 };

static void drawing_is_clear(const plane_t *p)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    plane_spot_t s[PLANE_SHOWN_MAX];
    gfx_rect_t ink[PLANE_SHOWN_MAX];
    CHECK(n > 0u);
    for (size_t i = 0u; i < n; ++i) {
        CHECK(plane_art_spot(p, keys[i], &s[i]));
        plane_pos_info_t info;
        CHECK(plane_pos_info(p, keys[i], &info));
        CHECK_EQ(s[i].surface, info.hinge && p->type != PLANE_SERVOS);
        ink[i] = ink_of(p, keys[i], &s[i]);
        CHECK(inside(dot_of(&s[i])));
        CHECK(inside(ink[i]));
        CHECK(!meet(dot_of(&s[i]), k_corner));
        CHECK(!meet(ink[i], k_corner));
        if (info.side == PLANE_SIDE_LEFT) {
            CHECK(s[i].x < PLANE_ART_W / 2);
        } else if (info.side == PLANE_SIDE_RIGHT) {
            CHECK(s[i].x > PLANE_ART_W / 2);
        }
    }
    for (size_t i = 0u; i < n; ++i) {
        for (size_t j = 0u; j < n; ++j) {
            CHECK(!meet(ink[i], dot_of(&s[j])));
            if (i < j) {
                if (meet(ink[i], ink[j])) {
                    char a[64], b[64];
                    T_FAIL("type %u: %s meets %s", (unsigned)p->type,
                           pl_pos_label(p, keys[i], a, sizeof(a)),
                           pl_pos_label(p, keys[j], b, sizeof(b)));
                }
                const int dx = s[i].x - s[j].x, dy = s[i].y - s[j].y;
                CHECK(dx * dx + dy * dy >= UI_TAP_MIN * UI_TAP_MIN);
            }
        }
    }
}

TEST_CASE(every_type_and_count_has_a_clear_drawing_in_both_languages)
{
    static const unsigned k_runs[PLANE_TYPE_COUNT] = {
        180u, 40u, 180u, 30u, 10u, 4u,
    };
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int t = 0; t < (int)PLANE_TYPE_COUNT; ++t) {
            CHECK_EQ(each_plane((plane_type_t)t, drawing_is_clear),
                     k_runs[t]);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* The whole names: 25 cells of 12px on the card.  NEXT's button holds 29 of
 * 10px and cuts a longer name; no two rows of a list read the same. */
static void names_fit(const plane_t *p)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(p, keys);
    for (size_t i = 0u; i < n; ++i) {
        char name[64];
        (void)pl_pos_name(p, keys[i], name, sizeof(name));
        CHECK(gfx_text_cells(name) <= 25);
        for (size_t j = 0u; j < i; ++j) {
            char other[64];
            CHECK(strcmp(name, pl_pos_name(p, keys[j], other, sizeof(other)))
                  != 0);
        }
    }
}

TEST_CASE(every_position_has_a_name_of_its_own_that_fits)
{
    for (int lang = 0; lang < (int)UI_LANG_COUNT; ++lang) {
        ui_text_set_language((ui_lang_t)lang);
        for (int t = 0; t < (int)PLANE_TYPE_COUNT; ++t) {
            (void)each_plane((plane_type_t)t, names_fit);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* No two controls of what shows meet, and each is a tap target. */
static void controls_are_apart(void)
{
    plane_part_t all[PL_PARTS_MAX];
    const int n = pl_parts(all);
    CHECK(n > 0);
    CHECK(n < PL_PARTS_MAX);
    for (int i = 0; i < n; ++i) {
        CHECK(all[i].r.w >= UI_TAP_MIN);
        CHECK(all[i].r.h >= UI_TAP_MIN);
        CHECK(all[i].r.x >= 0 && all[i].r.x + all[i].r.w <= UI_PANEL_W);
        CHECK(all[i].r.y >= 0
              && all[i].r.y + all[i].r.h <= UI_ALERT_Y - UI_BAND_H);
        for (int j = 0; j < i; ++j) {
            CHECK(!meet(all[i].r, all[j].r));
        }
    }
}

static void screen_draws(const plane_t *p)
{
    *plane_ctl_edit() = *p;
    plane_ctl_edited();
    static const plane_page_t k_page[] = {
        PLANE_PAGE_SETUP, PLANE_PAGE_PLANE, PLANE_PAGE_ANGLES,
    };
    for (size_t i = 0u; i < sizeof(k_page) / sizeof(k_page[0]); ++i) {
        if (k_page[i] == PLANE_PAGE_ANGLES
            && plane_groups(p, NULL) == 0u) {
            continue;
        }
        pl_go(k_page[i]);
        controls_are_apart();
    }
    draw();
}

TEST_CASE(every_types_pages_have_their_controls_apart)
{
    pcard_fresh();
    on_plane();
    plane_ctl_new(PLANE_GLIDER);
    for (int t = 0; t < (int)PLANE_TYPE_COUNT; ++t) {
        (void)each_plane((plane_type_t)t, screen_draws);
    }
}

TEST_CASE(a_position_the_plane_does_not_have_has_no_place)
{
    const plane_t p = fresh(PLANE_DELTA);
    plane_spot_t s = { .x = 7 };
    CHECK(!plane_art_spot(&p, PLANE_K_AILERON_L1, &s));
    CHECK(!plane_art_spot(NULL, PLANE_K_ELEVON_L1, &s));
    CHECK(!plane_art_spot(&p, PLANE_K_ELEVON_L1, NULL));
    CHECK(!plane_art_spot(&p, PLANE_K_NONE, &s));
    CHECK_EQ(s.x, 7);
    int x = PLANE_ART_W / 2, y = PLANE_ART_H / 2;
    plane_art_map(gfx_rect_make(100, 50, 320, 400), &x, &y);
    CHECK_EQ(x, 260);
    CHECK_EQ(y, 250);
    plane_art_draw(NULL, &p, gfx_rect_make(0, 0, 10, 10), PLANE_K_NONE);
}

int main(void)
{
    RUN(every_type_and_count_has_a_clear_drawing_in_both_languages);
    RUN(every_position_has_a_name_of_its_own_that_fits);
    RUN(every_types_pages_have_their_controls_apart);
    RUN(a_position_the_plane_does_not_have_has_no_place);
    return test_summary("plane_art");
}
