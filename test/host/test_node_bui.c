/*
 * The round node's bench-style screens on the glass
 * (firmware/node/main/node_bui*.c): every scene the docs show, in English
 * and German, lies inside the safe circle (radius 174 about the middle,
 * 6px inside the glass's edge); every target is 56px (7.3mm) or more in
 * both directions, the panel's 7.2mm or more; no two targets overlap and
 * nothing lies under a target; every text fits its item; no page runs out
 * of items.  The same on the C6-1.47's frames, upright and turned.
 *
 * The failures this is about: a German word that runs out of its button;
 * a row or a key cut by the round edge; a button too small to hit on a
 * 47mm glass; two targets on top of each other, so a tap does what the
 * one underneath shows.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>

#include "greatest.h"

#include "bui_scenes.h"

/** @brief The frame drawn into. */
static gfx_color_t s_fb[360 * 360];

/**
 * @brief Check one page; the caller set nui_clipped() back before building
 *        it.
 * @param p    the page
 * @param name the scene, for the message
 * @param lang RCNODE_LANG_*
 */
static void check_page(const nui_page_t *p, const char *name, uint8_t lang)
{
    const nui_frame_t *f = nui_frame(p->geo);
    if (p->full) {
        T_FAIL("%s/%u: page full", name, lang);
    }
    for (unsigned i = 0u; i < p->n; ++i) {
        const nui_item_t *it = &p->it[i];
        if (it->kind == NUI_K_RIM) {
            continue;
        }
        if (!nui_inside(f, it->r)) {
            T_FAIL("%s/%u: item %u (kind %u, \"%s\") at %d,%d %dx%d outside",
                   name, lang, i, it->kind, it->text, it->r.x, it->r.y,
                   it->r.w, it->r.h);
        }
        if (it->act == 0u) {
            /* Nothing drawn under a target: a text there is hidden by the
             * button or reads as its label. */
            for (unsigned k = 0u; k < p->n; ++k) {
                gfx_rect_t o;
                if (p->it[k].act != 0u
                    && gfx_rect_intersect(it->r, p->it[k].r, &o) && o.w > 0
                    && o.h > 0) {
                    T_FAIL("%s/%u: \"%s\" (kind %u) under target \"%s\"",
                           name, lang, it->text, it->kind, p->it[k].text);
                }
            }
            continue;
        }
        if (it->r.w < f->tap || it->r.h < f->tap) {
            T_FAIL("%s/%u: target \"%s\" %dx%d under %dpx", name, lang,
                   it->text, it->r.w, it->r.h, f->tap);
        }
        for (unsigned k = i + 1u; k < p->n; ++k) {
            gfx_rect_t o;
            if (p->it[k].act != 0u
                && gfx_rect_intersect(it->r, p->it[k].r, &o) && o.w > 0
                && o.h > 0) {
                T_FAIL("%s/%u: targets \"%s\" and \"%s\" overlap", name,
                       lang, it->text, p->it[k].text);
            }
        }
    }
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, f->w, f->h, 0);
    nui_draw(p, &c, 0u);
    const unsigned cut = nui_clipped();
    if (cut != 0u) {
        T_FAIL("%s/%u: %u texts cut", name, lang, cut);
        /* Name them: each item drawn alone. */
        for (unsigned i = 0u; i < p->n; ++i) {
            static nui_page_t one;
            one = *p;
            one.n = 1u;
            one.it[0] = p->it[i];
            (void)nui_clipped();
            nui_draw(&one, &c, 0u);
            if (nui_clipped() != 0u) {
                printf("      cut: kind %u \"%s\" / \"%s\" / \"%s\" %dx%d\n",
                       p->it[i].kind, p->it[i].text, p->it[i].sub,
                       p->it[i].val, p->it[i].r.w, p->it[i].r.h);
            }
        }
    }
}

/** @brief Every scene in both languages on every frame it is drawn on:
 *  inside, large enough, apart, fitting. */
TEST_CASE(every_scene_fits_every_glass_in_both_languages)
{
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        g_bs_geo = (uint8_t)g;
        for (uint8_t lang = 0u; lang < 2u; ++lang) {
            for (size_t i = 0u; i < BS_N; ++i) {
                static bs_t b;
                static nui_page_t p;
                if (!bs_on_frame(k_bs_names[i], g_bs_geo)) {
                    continue;
                }
                if (bs_scene(k_bs_names[i], lang, &b) != 0) {
                    T_FAIL("%s: unknown scene", k_bs_names[i]);
                    continue;
                }
                (void)nui_clipped();
                bs_page(&b, &p);
                check_page(&p, k_bs_names[i], (uint8_t)(lang + 10u * g));
            }
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief Every popup list of every row, scrolled to every place, and the
 *  keyboard's every page: inside and large enough. */
TEST_CASE(every_popup_place_and_keyboard_page_fits)
{
    static const uint8_t k_rows[] = {
        NRF_ROW_ROLE, NRF_ROW_ADDR, NRF_ROW_RANGE, NRF_ROW_LIGHT,
        NRF_ROW_AXIS, NRF_ROW_ARC, NRF_ROW_AUTO_OFF, NRF_ROW_DIM,
    };
    for (uint8_t lang = 0u; lang < 2u; ++lang) {
        for (size_t r = 0u; r < sizeof k_rows; ++r) {
            static bs_t b;
            static nui_page_t p;
            const bool ang = k_rows[r] >= NRF_ROW_AXIS;
            bs_start(&b, ang ? RCNODE_ROLE_ANGLE : RCNODE_ROLE_POWER, lang);
            bs_setup(&b);
            bs_row(&b, k_rows[r]);
            CHECK_EQ(b.s.scr, NB_PICK);
            for (int k = 0; k < 20; ++k) {
                (void)nui_clipped();
                bs_page(&b, &p);
                check_page(&p, "pick", lang);
                nb_scroll(&b.s, 1, b.now);
            }
        }
        static bs_t b;
        static nui_page_t p;
        bs_start(&b, RCNODE_ROLE_POWER, lang);
        bs_setup(&b);
        bs_row(&b, NRF_ROW_NAME);
        for (unsigned k = 0u; k < NB_KPAGES; ++k) {
            (void)nui_clipped();
            bs_page(&b, &p);
            check_page(&p, "keys", lang);
            (void)bs_tap(&b, NB_A_PAGE);
        }
    }
}

/** @brief The keyboard reaches every character NAME takes, the keypad
 *  every digit; each key's action is its character. */
TEST_CASE(the_keys_reach_every_character)
{
    static bs_t b;
    static nui_page_t p;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_NAME);
    const char *want = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_. ";
    for (const char *c = want; *c != '\0'; ++c) {
        bool found = false;
        for (unsigned k = 0u; k < NB_KPAGES && !found; ++k) {
            b.s.kpage = (uint8_t)k;
            bs_page(&b, &p);
            found = nui_find(&p, (uint16_t)(NB_A_CHAR + (uint8_t)*c)) != NULL;
        }
        if (!found) {
            T_FAIL("no key for '%c'", *c);
        }
    }
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_SHUNT);
    bs_page(&b, &p);
    for (unsigned c = '0'; c <= '9'; ++c) {
        CHECK(nui_find(&p, (uint16_t)(NB_A_CHAR + c)) != NULL);
    }
    CHECK(nui_find(&p, NB_A_OK) != NULL);
    CHECK(nui_find(&p, NB_A_CANCEL) != NULL);
    CHECK(nui_find(&p, NB_A_DEL) != NULL);
    CHECK(nui_find(&p, NB_A_CLR) != NULL);
}

/** @brief Every scene's text changes with the language: the German page
 *  differs from the English one where the words differ. */
TEST_CASE(the_language_switch_reaches_the_pages)
{
    static bs_t en;
    static bs_t de;
    static nui_page_t pe;
    static nui_page_t pd;
    static const char *const k_names[] = { "setup-hub", "setup-leave",
                                           "cal-step", "off-ask",
                                           "angle-steep" };
    for (size_t i = 0u; i < sizeof k_names / sizeof k_names[0]; ++i) {
        CHECK_EQ(bs_scene(k_names[i], RCNODE_LANG_EN, &en), 0);
        CHECK_EQ(bs_scene(k_names[i], RCNODE_LANG_DE, &de), 0);
        bs_page(&en, &pe);
        bs_page(&de, &pd);
        CHECK(memcmp(&pe, &pd, sizeof pe) != 0);
    }
    CHECK_EQ(bs_scene("setup-hub", RCNODE_LANG_DE, &de), 0);
    bs_page(&de, &pd);
    CHECK(strcmp(pd.it[0].text, "SETUP") == 0);
    const nui_item_t *t = nui_find(&pd, NB_A_TILE + NB_T_NODE);
    CHECK(t != NULL && strcmp(t->text, "NODE") == 0);
    const nui_item_t *m = nui_find(&pd, NB_A_TILE + NB_T_SENSOR);
    CHECK(m != NULL && strcmp(m->sub, "ADRESSE, SHUNT, BEREICH") == 0);
}

int main(void)
{
    RUN(every_scene_fits_every_glass_in_both_languages);
    RUN(every_popup_place_and_keyboard_page_fits);
    RUN(the_keys_reach_every_character);
    RUN(the_language_switch_reaches_the_pages);
    return test_summary("node_bui");
}
