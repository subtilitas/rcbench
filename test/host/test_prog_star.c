/**
 * @file
 * @brief A changed value of ESC STICK, of the ESC signal wire session and of
 * the YGE bus has the cyan star before it (UI_STAR).  Every value a profile
 * or a map names is measured with its star: it stands as whole as without the
 * star, in both languages.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"
#include "esc_frame_int.h"
#include "esc_profile.h"
#include "esc_stick_pages_int.h"
#include "esc_wire_int.h"
#include "ew_map.h"
#include "openyge_map.h"
#include "ui_text.h"
#include "ui_widgets.h"
#include "yge_panel_int.h"

/* The widest value seen since the last widest_begin(). */
static char g_widest[96];
static int g_wide;

static void widest_begin(void)
{
    g_wide = 0;
    g_widest[0] = '\0';
}

/* Notes the width of @p value at 10 x 20, without a star. */
static void note(const char *value)
{
    const int w = gfx_text_width(EF_FONT, value, 1);
    if (w > g_wide) {
        g_wide = w;
        snprintf(g_widest, sizeof(g_widest), "%s", value);
    }
}

/* The widest noted fits @p room px behind the star alone. */
static void fits(const char *what, int room)
{
    CHECK(g_wide > 0);
    const int w = g_wide + gfx_text_width(EF_FONT, "*", 1);
    if (w > room) {
        T_FAIL("%s: \"%s\" is %dpx with its star, in %dpx", what, g_widest, w,
               room);
    }
}

/* The star of a text that fills its box stands before it without the blank,
 * in the accent, and nothing is drawn outside the box. */
TEST_CASE(a_value_that_fills_its_box_keeps_its_star)
{
    static gfx_color_t px[60 * 24];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, 60, 24, 60);
    static const struct {
        const char *text;
        int first;        /* the column the star's cell starts at */
    } k[] = { { "* AB", 15 }, { "* ABC", 5 }, { "* ABCD", 5 } };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        gfx_clear(&c, UI_BG);
        ui_text_star_in(&c, gfx_rect_make(5, 2, 50, 20), k[i].text, EF_FONT,
                        UI_TEXT, GFX_ALIGN_RIGHT);
        int lo = 60;
        int hi = -1;
        int star = 0;
        for (int x = 0; x < 60; ++x) {
            for (int y = 0; y < 24; ++y) {
                if (px[y * 60 + x] != UI_BG) {
                    lo = x < lo ? x : lo;
                    hi = x > hi ? x : hi;
                }
                star += px[y * 60 + x] == UI_ACCENT ? 1 : 0;
            }
        }
        CHECK(star > 10);
        CHECK(lo >= k[i].first && lo < k[i].first + 10);
        CHECK(hi < 55);
    }
}

TEST_CASE(every_value_of_a_profile_fits_with_its_star)
{
    for (size_t p = 0u; p < esc_profiles_builtin_count; ++p) {
        const esc_profile_t *e = &esc_profiles_builtin[p];
        for (unsigned i = 0u; i < e->item_count; ++i) {
            for (unsigned k = 0u; k < e->items[i].value_count; ++k) {
                char v[64];
                widest_begin();
                snprintf(v, sizeof(v), "%u %s",
                         (unsigned)e->items[i].values[k].number,
                         e->items[i].values[k].name);
                /* A longer one is cut to the column's 25 cells with or
                 * without the star; the side column has it whole. */
                if (gfx_text_width(EF_FONT, v, 1) <= CTRL_W) {
                    note(v);
                    fits(e->id, CTRL_W + SP_CELL);
                }
            }
        }
    }
}

TEST_CASE(every_value_on_the_signal_wire_fits_with_its_star)
{
    static const struct {
        const ew_field_t *f;
        const size_t *n;
    } k_map[] = { { ew_map_s, &ew_map_s_count }, { ew_map_bj, &ew_map_bj_count },
                  { ew_map_am, &ew_map_am_count } };
    char v[32];
    for (size_t m = 0u; m < sizeof(k_map) / sizeof(k_map[0]); ++m) {
        for (size_t i = 0u; i < *k_map[m].n; ++i) {
            const ew_field_t *f = &k_map[m].f[i];
            widest_begin();
            for (unsigned raw = 0u; raw <= 0xFFu; ++raw) {
                if (ew_field_ok(f, (uint8_t)raw)) {
                    (void)ew_field_text(f, (uint8_t)raw, v, sizeof(v));
                    ewp_units_shown(v, sizeof(v));
                    note(v);
                }
            }
            if (g_wide > 0) {
                fits(f->name, EF_VAL_W);
            }
        }
    }
    for (size_t i = 0u; i < EW_E32_KEYS; ++i) {
        widest_begin();
        for (int x = INT16_MIN; x <= INT16_MAX; ++x) {
            if (ew_key_ok(&ew_map_e32[i], (int16_t)x)) {
                (void)ew_key_text(&ew_map_e32[i], (int16_t)x, v, sizeof(v));
                ewp_units_shown(v, sizeof(v));
                note(v);
            }
        }
        if (g_wide > 0) {
            fits(ew_map_e32[i].key, EF_VAL_W);
        }
    }
}

TEST_CASE(every_value_of_a_yge_fits_with_its_star)
{
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (int tab = 1; tab < YGP_TABS; ++tab) {
            ygp_row_t r;
            for (int i = 0; ygp_row(tab, i, &r); ++i) {
                char v[32];
                widest_begin();
                for (unsigned x = 0u; x <= 0xFFFFu; ++x) {
                    ygp_value_text(&r, (uint16_t)x, v, sizeof(v));
                    note(v);
                }
                fits(ygp_row_name(&r), EF_VAL_W);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    ui_theme_set(UI_THEME_DARK);
    RUN(a_value_that_fills_its_box_keeps_its_star);
    RUN(every_value_of_a_profile_fits_with_its_star);
    RUN(every_value_on_the_signal_wire_fits_with_its_star);
    RUN(every_value_of_a_yge_fits_with_its_star);
    return test_summary("prog_star");
}
