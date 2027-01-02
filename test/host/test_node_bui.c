/**
 * @file
 * @brief The touch nodes' bench-style screens on the glass
 *         (firmware/node/main/screen/node_bui*.c): every scene the docs show,
 *         in English and German, lies inside the safe circle (radius 174 about
 *         the middle, 6px inside the glass's edge) on the round 1.85 and inside
 *         the rounded outline, 3px off the edge, on the 1.69; every target is
 *         56px (7.3mm) or more, on the 1.69 62px (7.2mm) or more, in both
 *         directions, over the 48px of the display node and the servo node, and
 *         the panel's 7.2mm or more; no two targets overlap and nothing lies
 *         under a target; every text fits its item; no page runs out of items.
 *
 * Every step of CALIBRATE draws with no two boxes on top of each other. Every
 * screen with a way back has BACK as the bottom left button, in the word of
 * the display node, and no page names CANCEL.
 *
 *
 * The failures this is about: a German word that runs out of its button;
 * a row or a key cut by the round edge; a button too small to hit on a
 * 47mm glass; two targets on top of each other, so a tap does what the
 * one underneath shows; BACK anywhere but the bottom left; a CANCEL where
 * BACK stands on the display node.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "bui_scenes.h"
#include "dial_text.h"
#include "node_bui_int.h"
#include "render_versions.h"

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
        if (it->act != 0u && it->kind != NUI_K_BTN && it->kind != NUI_K_ROW
            && it->kind != NUI_K_OPT && it->kind != NUI_K_TILE
            && it->kind != NUI_K_KEY) {
            T_FAIL("%s/%u: item %u (kind %u) takes a tap and is no drawn "
                   "control", name, lang, i, it->kind);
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
        if (it->r.w < 48 || it->r.h < 48) {
            T_FAIL("%s/%u: target \"%s\" %dx%d under the display node's 48px",
                   name, lang, it->text, it->r.w, it->r.h);
        }
        if (strcmp(it->text, "CANCEL") == 0 || strcmp(it->text, "ABBRECHEN") == 0
            || strcmp(it->text, "ABBRUCH") == 0) {
            T_FAIL("%s/%u: a CANCEL button where BACK stands", name, lang);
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

/** @brief Whether a text of the page, its band's word included, starts with
 *  @p w. */
static bool page_shows(const nui_page_t *p, const char *w)
{
    const size_t n = strlen(w);
    for (unsigned i = 0u; i < p->n; ++i) {
        if (strncmp(p->it[i].text, w, n) == 0
            || strncmp(p->it[i].sub, w, n) == 0
            || strncmp(p->it[i].val, w, n) == 0) {
            return true;
        }
    }
    return false;
}

/** @brief Every scene in both languages: inside, large enough, apart,
 *  fitting. */
TEST_CASE(every_scene_fits_the_glass_in_both_languages)
{
    for (unsigned v = 0u; v < 2u * (unsigned)NUI_GEO_N; ++v) {
        const uint8_t lang = (uint8_t)(v % 2u);
        g_bs_geo = (uint8_t)(v / 2u);
        for (size_t i = 0u; i < BS_N; ++i) {
            if (!bs_on_frame(k_bs_names[i], g_bs_geo)) {
                continue;
            }
            static bs_t b;
            static nui_page_t p;
            if (bs_scene(k_bs_names[i], lang, &b) != 0) {
                T_FAIL("%s: unknown scene", k_bs_names[i]);
                continue;
            }
            (void)nui_clipped();
            bs_page(&b, &p);
            check_page(&p, k_bs_names[i], lang);
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/**
 * @brief Whether a target is the page's bottom left: no target ends lower,
 *        and none in the lowest row stands further left.
 * @param p  the page
 * @param it the target
 * @return true when it is
 */
static bool bottom_left(const nui_page_t *p, const nui_item_t *it)
{
    for (unsigned i = 0u; i < p->n; ++i) {
        const nui_item_t *o = &p->it[i];
        if (o == it || o->act == 0u) {
            continue;
        }
        const int ob = o->r.y + o->r.h;
        const int ib = it->r.y + it->r.h;
        if (ob > ib || (ob == ib && o->r.x < it->r.x)) {
            return false;
        }
    }
    return true;
}

/** @brief Every screen with a way back has BACK, in the display node's
 *  word, as the bottom left target, in both languages; UNSAVED CHANGES has
 *  STAY there. */
TEST_CASE(back_is_the_bottom_left_target_on_every_screen_with_a_way_back)
{
    static bs_t b;
    static nui_page_t p;
    unsigned seen = 0u;
    for (unsigned v = 0u; v < 2u * (unsigned)NUI_GEO_N; ++v) {
        const uint8_t lang = (uint8_t)(v % 2u);
        g_bs_geo = (uint8_t)(v / 2u);
        for (size_t i = 0u; i < BS_N; ++i) {
            const char *n = k_bs_names[i];
            const bool back = strncmp(n, "setup-", 6) == 0
                              || strcmp(n, "extremes") == 0
                              || (strncmp(n, "cal-", 4) == 0
                                  && strcmp(n, "cal-result") != 0
                                  && strcmp(n, "cal-refused") != 0);
            if (!back || !bs_on_frame(n, g_bs_geo)
                || bs_scene(n, lang, &b) != 0) {
                continue;
            }
            bs_page(&b, &p);
            const bool leave = strcmp(n, "setup-leave") == 0;
            const nui_item_t *bk = nui_find(&p, leave ? NB_A_STAY
                                                      : NB_A_BACK);
            if (bk == NULL) {
                T_FAIL("%s/%u: no BACK", n, lang);
                continue;
            }
            ++seen;
            if (!bottom_left(&p, bk)) {
                T_FAIL("%s/%u: BACK is not the bottom left", n, lang);
            }
            const char *want = leave ? (lang == RCNODE_LANG_DE ? "BLEIBEN"
                                                               : "STAY")
                                     : lang == RCNODE_LANG_DE ? "ZURÜCK"
                                                              : "BACK";
            if (strcmp(bk->text, want) != 0) {
                T_FAIL("%s/%u: BACK reads \"%s\"", n, lang, bk->text);
            }
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
    CHECK(seen > 100u);
    /* The popups and homes have none. */
    CHECK_EQ(bs_scene("meter", RCNODE_LANG_EN, &b), 0);
    bs_page(&b, &p);
    CHECK(nui_find(&p, NB_A_BACK) == NULL);
    CHECK_EQ(bs_scene("angle", RCNODE_LANG_EN, &b), 0);
    bs_page(&b, &p);
    CHECK(nui_find(&p, NB_A_BACK) == NULL);
}

/** @brief The boot screen has the display node's splash lines: `rcbench`,
 *  the role, the node's name, FIRMWARE and the version, `JuWi made`, a bar
 *  that shortens with the time left and a big SETUP; linked or not, in
 *  both languages; the bar is gone after the 10s. */
TEST_CASE(the_boot_screen_is_the_display_nodes_splash)
{
    static bs_t b;
    static nui_page_t p;
    for (unsigned g = 0u; g < 2u * (unsigned)NUI_GEO_N; ++g) {
        const uint8_t lang = (uint8_t)(g % 2u);
        g_bs_geo = (uint8_t)(g / 2u);
        for (unsigned linked = 0u; linked < 2u; ++linked) {
            CHECK_EQ(bs_scene(linked != 0u ? "boot-linked" : "boot", lang,
                              &b), 0);
            bs_page(&b, &p);
            bool mark = false;
            bool role = false;
            bool name = false;
            bool fw = false;
            bool credit = false;
            for (unsigned i = 0u; i < p.n; ++i) {
                const char *t = p.it[i].text;
                mark = mark || strcmp(t, "rcbench") == 0;
                const bool de = lang == RCNODE_LANG_DE;
                role = role || strcmp(t, de ? "LEISTUNGSMODUL"
                                            : "POWER NODE") == 0;
                name = name || strcmp(t, de ? "LEISTUNG-3A10"
                                            : "POWER-3A10") == 0;
                fw = fw || (strstr(t, ex_version(EX_VER_RUNNING).text)
                                != NULL
                            && strstr(t, "FIRMWARE") != NULL);
                credit = credit || strcmp(t, "JuWi made") == 0;
            }
            if (!(mark && role && name && fw && credit)) {
                T_FAIL("lang %u: mark %d role %d name %d fw %d credit %d",
                       lang, mark, role, name, fw, credit);
            }
            const nui_item_t *btn = nui_find(&p, NB_A_SETUP);
            CHECK(btn != NULL && btn->kind == NUI_K_BTN);
            CHECK(btn != NULL && !(btn->flags & NUI_F_OFF));
            CHECK(btn != NULL && strcmp(btn->text, "SETUP") == 0);
            CHECK(btn != NULL && btn->r.h >= nui_frame(p.geo)->tap);
            CHECK(btn != NULL && btn->r.w >= 200 && btn->r.h >= 56);
            /* The bar shortens with the time left. */
            int last = 2000;
            for (uint32_t t = 0u; t < NB_BOOT_MS; t += 1000u) {
                b.now = t;
                bs_page(&b, &p);
                int v = -1;
                for (unsigned i = 0u; i < p.n; ++i) {
                    if (p.it[i].kind == NUI_K_BAR) {
                        v = p.it[i].v;
                    }
                }
                CHECK(v >= 0 && v <= 1000 && v < last);
                last = v;
            }
            b.now = NB_BOOT_MS - 1u;
            bs_page(&b, &p);
            CHECK(nui_find(&p, NB_A_SETUP) != NULL);
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
    /* The ANGLE role's name of the node. */
    CHECK_EQ(bs_scene("boot", RCNODE_LANG_DE, &b), 0);
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_DE);
    bs_page(&b, &p);
    bool angle = false;
    for (unsigned i = 0u; i < p.n; ++i) {
        angle = angle || strcmp(p.it[i].text, "WINKELMODUL") == 0;
    }
    CHECK(angle);
}

/** @brief Every popup list of every row, paged to every page, and the
 *  keyboard's every page: inside and large enough. */
TEST_CASE(every_popup_place_and_keyboard_page_fits)
{
    static const uint8_t k_rows[] = {
        NRF_ROW_ROLE, NRF_ROW_ADDR, NRF_ROW_RANGE, NRF_ROW_LIGHT,
        NRF_ROW_BOARD, NRF_ROW_DIR,
        NRF_ROW_AXIS, NRF_ROW_ARC, NRF_ROW_AUTO_OFF, NRF_ROW_DIM,
    };
    for (unsigned g = 0u; g < 2u * (unsigned)NUI_GEO_N; ++g) {
        const uint8_t lang = (uint8_t)(g % 2u);
        g_bs_geo = (uint8_t)(g / 2u);
        for (size_t r = 0u; r < sizeof k_rows; ++r) {
            static bs_t b;
            static nui_page_t p;
            const bool ang = r >= 6u;    /* from NODE AXIS on */
            bs_start(&b, ang ? RCNODE_ROLE_ANGLE : RCNODE_ROLE_POWER, lang);
            bs_setup(&b);
            bs_row(&b, k_rows[r]);
            CHECK_EQ(b.s.scr, NB_PICK);
            for (int k = 0; k < 20; ++k) {
                (void)nui_clipped();
                bs_page(&b, &p);
                check_page(&p, "pick", lang);
                if (nui_find(&p, NB_A_MORE) != NULL) {
                    (void)bs_tap(&b, NB_A_MORE);
                }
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
            if (g_bs_geo == NUI_GEO_ROUND) {
                (void)bs_tap(&b, NB_A_PAGE);
            }
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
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
    CHECK(nui_find(&p, NB_A_BACK) != NULL);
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
    CHECK(t != NULL && strcmp(t->text, "MODUL") == 0);
    const nui_item_t *m = nui_find(&pd, NB_A_TILE + NB_T_SENSOR);
    CHECK(m != NULL && strcmp(m->sub, "PLATINE, ADRESSE, SHUNT") == 0);
}

/** @brief No two of a page's drawn boxes overlap, targets or not.
 *  @param p the page @param name the scene, for the message
 *  @param lang RCNODE_LANG_* */
static void check_apart(const nui_page_t *p, const char *name, unsigned lang)
{
    for (unsigned i = 0u; i < p->n; ++i) {
        for (unsigned k = i + 1u; k < p->n; ++k) {
            gfx_rect_t o;
            if (p->it[i].kind != NUI_K_RIM && p->it[k].kind != NUI_K_RIM
                && gfx_rect_intersect(p->it[i].r, p->it[k].r, &o) && o.w > 0
                && o.h > 0) {
                T_FAIL("%s/%u: \"%s\" (kind %u) and \"%s\" (kind %u) overlap",
                       name, lang, p->it[i].text, p->it[i].kind,
                       p->it[k].text, p->it[k].kind);
            }
        }
    }
}

/** @brief CALIBRATE in English and German: every step from 1 to 6 held,
 *  taken, begun again and warming, the result accepted and refused, fits
 *  the glass with no two boxes on top of each other and shows the step's
 *  name; BACK and NEXT, AGAIN and DONE are there. */
/** @brief The nodes' own words (node_text.def) that a page chooses by the
 *  language: the open page, built from the same state, follows a switch
 *  there and back at the next build; a word without German stays. */
TEST_CASE(the_nodes_own_words_follow_a_switch_on_the_open_page)
{
    static const struct {
        const char *scene;   /**< a scene that shows it */
        const char *en;      /**< its English */
        const char *de;      /**< its German */
    } k_word[] = {
        { "setup-name-digits", "SPACE", "LEER" },
        { "setup-role", "ANGLE", "WINKEL" },
        { "angle-local", "LOCAL", "LOKAL" },
        { "meter", "pk ", "max " },
        { "meter", "min ", "min " },
        { "meter", "PANEL", "PANEL" },
        { "extremes", "MAX", "MAX" },
        { "extremes", "MIN", "MIN" },
    };
    static const uint8_t k_lang[] = { RCNODE_LANG_EN, RCNODE_LANG_DE,
                                      RCNODE_LANG_EN };
    g_bs_geo = NUI_GEO_ROUND;
    for (size_t w = 0u; w < sizeof k_word / sizeof k_word[0]; ++w) {
        static bs_t b;
        static nui_page_t p;
        CHECK_EQ(bs_scene(k_word[w].scene, RCNODE_LANG_EN, &b), 0);
        for (size_t i = 0u; i < sizeof k_lang; ++i) {
            const bool de = k_lang[i] == RCNODE_LANG_DE;
            const char *want = de ? k_word[w].de : k_word[w].en;
            const char *other = de ? k_word[w].en : k_word[w].de;
            b.l.lang = k_lang[i];
            bs_page(&b, &p);
            if (!page_shows(&p, want)) {
                T_FAIL("%s: no \"%s\" in language %u", k_word[w].scene, want,
                       k_lang[i]);
            }
            if (strcmp(want, other) != 0 && page_shows(&p, other)) {
                T_FAIL("%s: \"%s\" in language %u", k_word[w].scene, other,
                       k_lang[i]);
            }
        }
    }
}

TEST_CASE(calibrate_fits_in_every_state)
{
    static bs_t b;
    static nui_page_t p;
    for (unsigned g2 = 0u; g2 < 2u * (unsigned)NUI_GEO_N; ++g2) {
        const uint8_t lang = (uint8_t)(g2 % 2u);
        g_bs_geo = (uint8_t)(g2 / 2u);
        for (unsigned v = 0u; v < NAF_CAL_STEPS * 4u + 2u; ++v) {
            bs_start(&b, RCNODE_ROLE_ANGLE, lang);
            bs_setup(&b);
            (void)bs_tap(&b, NB_A_TILE + NB_T_CAL);
            const unsigned step = v / 4u;
            naf_live_t *a = &b.l.ang;
            if (step >= NAF_CAL_STEPS) {
                static const uint16_t g[NAF_CAL_STEPS] = {
                    1001u, 999u, 1000u, 1002u, 998u, 1000u };
                nb_cal_done(&b.s, v % 2u == 0u, g, v % 2u == 0u);
            } else {
                b.s.cal.step = (uint8_t)step;
                a->cal_ms = 1200u;
                a->cal_spread_mg = 999u;
                if (v % 4u == 1u) {
                    nb_cal_taken(&b.s, true);
                    a->cal_mg = 1002u;
                } else if (v % 4u == 2u) {
                    a->cal_why = NAF_WHY_MOVED;
                    a->cal_why_mg = 999u;
                } else if (v % 4u == 3u) {
                    a->cal_why = NAF_WHY_WARMING;
                    a->warming = true;
                    a->warm_rated = true;
                    a->warm = -99;
                }
            }
            (void)nui_clipped();
            bs_page(&b, &p);
            char name[24];
            snprintf(name, sizeof name, "cal-%u", v);
            check_page(&p, name, lang);
            check_apart(&p, name, lang);
            if (step < NAF_CAL_STEPS) {
                const char *want = dial_text(
                    lang == RCNODE_LANG_DE ? DK_LANG_DE : DK_LANG_EN,
                    naf_cal_name(step));
                bool shown = false;
                for (unsigned i = 0u; i < p.n; ++i) {
                    shown = shown || strcmp(p.it[i].text, want) == 0;
                }
                CHECK(shown);
                CHECK(nui_find(&p, NB_A_NEXT) != NULL);
                CHECK(nui_find(&p, NB_A_BACK) != NULL);
            } else {
                CHECK(nui_find(&p, NB_A_DONE) != NULL);
                CHECK((nui_find(&p, NB_A_AGAIN) != NULL) == (v % 2u != 0u));
            }
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/**
 * @brief Whether a page shows a text.
 * @param p    the page
 * @param want the text
 * @return true when an item holds it
 */
static bool page_has(const nui_page_t *p, const char *want)
{
    for (unsigned i = 0u; i < p->n; ++i) {
        if (strstr(p->it[i].text, want) != NULL
            || strstr(p->it[i].sub, want) != NULL
            || strstr(p->it[i].val, want) != NULL) {
            return true;
        }
    }
    return false;
}

/** @brief No page names a charger limit, on either frame in either
 *  language: no "2000mAh" and no "2A" in an item's text.  BATTERY EMPTY ends
 *  on "CHARGE OVER USB-C" on both frames. */
TEST_CASE(no_page_names_a_charger_limit_and_battery_empty_asks_for_usb)
{
    static const char *const k_ask[2] = { "CHARGE OVER USB-C",
                                          "ÜBER USB-C LADEN" };
    static bs_t b;
    static nui_page_t p;
    unsigned seen = 0u;
    for (unsigned v = 0u; v < 2u; ++v) {
        g_bs_geo = v == 0u ? NUI_GEO_RECT : NUI_GEO_ROUND;
        for (size_t k = 0u; k < 2u * BS_N; ++k) {
            const char *n = k_bs_names[k / 2u];
            const uint8_t lang = (uint8_t)(k % 2u);
            if (!bs_on_frame(n, g_bs_geo) || bs_scene(n, lang, &b) != 0) {
                continue;
            }
            ++seen;
            bs_page(&b, &p);
            if (page_has(&p, "2000mAh") || page_has(&p, "UP TO 2A")
                || page_has(&p, "BIS ZU 2A")) {
                T_FAIL("%s/%u names a charger limit", n, lang);
            }
        }
        for (uint8_t lang = 0u; lang < 2u; ++lang) {
            CHECK_EQ(bs_scene("battery-empty", lang, &b), 0);
            bs_page(&b, &p);
            CHECK(page_has(&p, k_ask[lang]));
            check_page(&p, "battery-empty", lang);
        }
    }
    CHECK(seen > 160u);
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief The hinge hint "LAY THE HINGE LEVEL" / "SCHARNIER WAAGERECHT
 *  LEGEN" in amber (calibrated, 0.62g) and in red (0.31g), on both frames
 *  in both languages: shown, and no text cut by the glass. */
TEST_CASE(the_hinge_level_hint_fits_in_amber_and_red)
{
    static const char *const k_hint[2] = { "LAY THE HINGE LEVEL",
                                           "SCHARNIER WAAGERECHT LEGEN" };
    static const float k_q[2] = { 0.62f, 0.31f };
    static bs_t b;
    static nui_page_t p;
    for (unsigned v = 0u; v < 8u; ++v) {   /* language, frame, state */
        const uint8_t lang = (uint8_t)(v % 2u);
        g_bs_geo = (v & 2u) != 0u ? NUI_GEO_RECT : NUI_GEO_ROUND;
        CHECK_EQ(bs_scene("angle-steep", lang, &b), 0);
        b.l.ang.cal = true;
        b.l.ang.q = k_q[(v >> 2) & 1u];
        bs_page(&b, &p);
        bool shown = false;
        for (unsigned i = 0u; i < p.n; ++i) {
            shown = shown || strcmp(p.it[i].text, k_hint[lang]) == 0;
        }
        CHECK(shown);
        check_page(&p, "angle-steep", lang);
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief A node whose axis cannot be read says so on its home and in
 *  MOUNT; SAVE stores an axis only once one is chosen. */
TEST_CASE(an_axis_that_cannot_be_read_waits_for_a_choice)
{
    static bs_t b;
    static nui_page_t p;
    g_bs_geo = NUI_GEO_ROUND;
    CHECK_EQ(bs_scene("angle-axis", RCNODE_LANG_EN, &b), 0);
    bs_page(&b, &p);
    bool asks = false;
    for (unsigned i = 0u; i < p.n; ++i) {
        asks = asks || strcmp(p.it[i].text, "SET THE AXIS IN SETUP") == 0;
    }
    CHECK(asks);
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    naf_set_t a;
    naf_set_default(&a);
    a.axis = NAF_AXIS_UNREAD;
    nb_aset(&b.s, &a);
    bs_setup(&b);
    char v[24];
    nb_row_value(&b.s, RCNODE_LANG_EN, NRF_ROW_AXIS, v, sizeof v);
    CHECK_STR_EQ(v, "NOT READABLE");
    CHECK(!nb_dirty(&b.s));
    bs_row(&b, NRF_ROW_AXIS);
    CHECK_EQ(b.s.ptop, 0u);
    bs_page(&b, &p);
    for (unsigned i = 0u; i < 2u; ++i) {   /* neither X nor Y is in force */
        const nui_item_t *o = nui_find(&p, (uint16_t)(NB_A_OPT + i));
        CHECK(o != NULL && (o->flags & NUI_F_ON) == 0u);
    }
    (void)bs_tap(&b, NB_A_OPT + 0u);
    CHECK_EQ(b.s.aedit.axis, NAF_AXIS_X);
    CHECK(nb_dirty(&b.s));
}

int main(void)
{
    RUN(every_scene_fits_the_glass_in_both_languages);
    RUN(back_is_the_bottom_left_target_on_every_screen_with_a_way_back);
    RUN(the_boot_screen_is_the_display_nodes_splash);
    RUN(every_popup_place_and_keyboard_page_fits);
    RUN(the_keys_reach_every_character);
    RUN(the_language_switch_reaches_the_pages);
    RUN(the_nodes_own_words_follow_a_switch_on_the_open_page);
    RUN(calibrate_fits_in_every_state);
    RUN(no_page_names_a_charger_limit_and_battery_empty_asks_for_usb);
    RUN(the_hinge_level_hint_fits_in_amber_and_red);
    RUN(an_axis_that_cannot_be_read_waits_for_a_choice);
    return test_summary("node_bui");
}
