/*
 * The round node's bench-style screens on the glass
 * (firmware/node/main/node_bui*.c): every scene the docs show, in English
 * and German, lies inside the safe circle (radius 174 about the middle,
 * 6px inside the glass's edge); every target is 56px (7.3mm) or more in
 * both directions, over the 48px of the display node and the servo node,
 * and the panel's 7.2mm or more; no two targets overlap and nothing lies
 * under a target; every text fits its item; no page runs out of items.
 * The same on the C6-1.47's frames, upright and turned; CALIBRATE turned
 * in both directions with no two boxes on top of each other and its
 * targets hit through the turned touch.  Every screen with a way back has
 * BACK as the bottom left button, in the word of the display node, and no
 * page names CANCEL.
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

#include "greatest.h"

#include "bui_scenes.h"
#include "dial_text.h"
#include "node_bui_int.h"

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
 *  word, as the bottom left target, on the round 1.85 and the C6-1.47
 *  upright, in both languages; UNSAVED CHANGES has STAY there. */
TEST_CASE(back_is_the_bottom_left_target_on_every_screen_with_a_way_back)
{
    static bs_t b;
    static nui_page_t p;
    unsigned seen = 0u;
    for (unsigned g = 0u; g < 2u; ++g) {
        g_bs_geo = g == 0u ? NUI_GEO_ROUND : NUI_GEO_PORT;
        for (uint8_t lang = 0u; lang < 2u; ++lang) {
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
    }
    CHECK(seen > 100u);
    /* The popups and homes have none. */
    g_bs_geo = NUI_GEO_ROUND;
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
 *  both languages and on every frame; the bar is gone after the 10s. */
TEST_CASE(the_boot_screen_is_the_display_nodes_splash)
{
    static bs_t b;
    static nui_page_t p;
    for (unsigned g = 0u; g < (unsigned)NUI_GEO_N; ++g) {
        g_bs_geo = (uint8_t)g;
        for (uint8_t lang = 0u; lang < 2u; ++lang) {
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
                    /* The turned frame is the ANGLE role's. */
                    const bool ang = g == (unsigned)NUI_GEO_LAND;
                    const bool de = lang == RCNODE_LANG_DE;
                    role = role || strcmp(t, ang ? (de ? "WINKELMODUL"
                                                       : "ANGLE NODE")
                                                 : (de ? "LEISTUNGSMODUL"
                                                       : "POWER NODE")) == 0;
                    name = name || strcmp(t, ang ? (de ? "WINKEL-3A10"
                                                       : "ANGLE-3A10")
                                                 : (de ? "LEISTUNG-3A10"
                                                       : "POWER-3A10")) == 0;
                    fw = fw || (strstr(t, "0.24.0") != NULL
                                && strstr(t, "FIRMWARE") != NULL);
                    credit = credit || strcmp(t, "JuWi made") == 0;
                }
                if (!(mark && role && name && fw && credit)) {
                    T_FAIL("geo %u lang %u: mark %d role %d name %d fw %d "
                           "credit %d", g, lang, mark, role, name, fw,
                           credit);
                }
                const nui_item_t *btn = nui_find(&p, NB_A_SETUP);
                CHECK(btn != NULL && btn->kind == NUI_K_BTN);
                CHECK(btn != NULL && !(btn->flags & NUI_F_OFF));
                CHECK(btn != NULL && strcmp(btn->text, "SETUP") == 0);
                CHECK(btn != NULL && btn->r.h >= nui_frame(p.geo)->tap);
                if (g == (unsigned)NUI_GEO_ROUND && btn != NULL) {
                    CHECK(btn->r.w >= 200 && btn->r.h >= 56);
                }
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
    CHECK(t != NULL && strcmp(t->text, "NODE") == 0);
    const nui_item_t *m = nui_find(&pd, NB_A_TILE + NB_T_SENSOR);
    CHECK(m != NULL && strcmp(m->sub, "ADRESSE, SHUNT, BEREICH") == 0);
}

/**
 * @brief A turned page's touch: every point of the upright glass lands on
 *        one point of the turned frame, each once; every point that lands
 *        in a target's box hits that target (nui_hit()).
 * @param p    the page: NUI_GEO_LAND, or NUI_GEO_PORT for USB-C at the
 *             bottom
 * @param turn NUI_TURN_LEFT, NUI_TURN_RIGHT or NUI_TURN_BOTTOM
 * @param name the scene, for the message
 */
static void check_turn_touch(const nui_page_t *p, uint8_t turn,
                             const char *name)
{
    const int fw = nui_frame(p->geo)->w;
    const int fh = nui_frame(p->geo)->h;
    static uint8_t seen[172 * 320];
    static unsigned hits[NUI_ITEMS];
    memset(seen, 0, sizeof seen);
    memset(hits, 0, sizeof hits);
    for (int py = 0; py < 320; ++py) {
        for (int px = 0; px < 172; ++px) {
            int x = -1;
            int y = -1;
            nui_turn_point(turn, 172, 320, px, py, &x, &y);
            if (x < 0 || x >= fw || y < 0 || y >= fh) {
                T_FAIL("%s/%u: %d,%d lands outside at %d,%d", name, turn, px,
                       py, x, y);
                return;
            }
            ++seen[y * fw + x];
            for (unsigned i = 0u; i < p->n; ++i) {
                if (p->it[i].act != 0u
                    && gfx_rect_contains(p->it[i].r, x, y)) {
                    ++hits[i];
                    if (nui_hit(p, x, y, NULL) != p->it[i].act) {
                        T_FAIL("%s/%u: %d,%d misses \"%s\"", name, turn, x,
                               y, p->it[i].text);
                        return;
                    }
                }
            }
        }
    }
    for (size_t k = 0u; k < sizeof seen; ++k) {
        if (seen[k] != 1u) {
            T_FAIL("%s/%u: frame point %zu landed on %u times", name, turn, k,
                   seen[k]);
            return;
        }
    }
    for (unsigned i = 0u; i < p->n; ++i) {
        if (p->it[i].act != 0u
            && hits[i] != (unsigned)(p->it[i].r.w * p->it[i].r.h)) {
            T_FAIL("%s/%u: \"%s\" takes %u of its %d points", name, turn,
                   p->it[i].text, hits[i], p->it[i].r.w * p->it[i].r.h);
        }
    }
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

/** @brief CALIBRATE turned, USB-C at the left and at the right (320 x
 *  172) and at the bottom (172 x 320), English and German: every step
 *  from 1 to 6 held, taken, begun again and warming, the result accepted
 *  and refused, fits the frame with no two boxes on top of each other;
 *  the step's name is the turn's (TOP or BOTTOM EDGE UP on steps 5 and 6
 *  in landscape, LEFT or RIGHT EDGE UP with USB-C at the bottom); BACK
 *  and NEXT, AGAIN and DONE take the touch in every turn. */
TEST_CASE(calibrate_turned_fits_and_takes_the_touch)
{
    static bs_t b;
    static nui_page_t p;
    static const uint8_t k_turns[3] = { NST_TURN_LEFT, NST_TURN_RIGHT,
                                        NST_TURN_BOTTOM };
    for (unsigned t = 0u; t < 3u; ++t) {
        g_bs_geo = k_turns[t] == NST_TURN_BOTTOM ? NUI_GEO_PORT
                                                 : NUI_GEO_LAND;
        for (uint8_t lang = 0u; lang < 2u; ++lang) {
            for (unsigned v = 0u; v < NAF_CAL_STEPS * 4u + 2u; ++v) {
                bs_start(&b, RCNODE_ROLE_ANGLE, lang);
                b.s.vals.turn = k_turns[t];
                bs_setup(&b);
                (void)bs_tap(&b, NB_A_TILE + NB_T_CAL);
                CHECK_EQ(nb_turn(&b.s), k_turns[t]);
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
                snprintf(name, sizeof name, "cal-turn-%u", v);
                check_page(&p, name, (uint8_t)(lang + 10u * t));
                check_apart(&p, name, (unsigned)(lang + 10u * t));
                check_turn_touch(&p, k_turns[t], name);
                if (step < NAF_CAL_STEPS) {
                    const char *want = dial_text(
                        lang == RCNODE_LANG_DE ? DK_LANG_DE : DK_LANG_EN,
                        naf_cal_name(step, k_turns[t]));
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
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief ORIENTATION's popup on the C6-1.47 upright, English and
 *  German: its 4 choices fit on every page, each shows on one of them, and
 *  each one taken is the value SAVE stores. */
TEST_CASE(orientation_popup_offers_4_choices_that_fit)
{
    static bs_t b;
    static nui_page_t p;
    static const dial_text_id_t k_word[NST_TURN_N] = {
        DIAL_N_TURN_NONE, DIAL_N_TURN_LEFT, DIAL_N_TURN_RIGHT,
        DIAL_N_TURN_BOTTOM,
    };
    g_bs_geo = NUI_GEO_PORT;
    CHECK_EQ(NST_TURN_N, 4u);
    for (uint8_t lang = 0u; lang < 2u; ++lang) {
        bs_start(&b, RCNODE_ROLE_ANGLE, lang);
        bs_setup(&b);
        bs_row(&b, NRF_ROW_TURN);
        CHECK_EQ(b.s.scr, NB_PICK);
        CHECK_EQ(nb_opts(&b.s, NRF_ROW_TURN), NST_TURN_N);
        bool seen[NST_TURN_N] = { false, false, false, false };
        for (int k = 0; k < 6; ++k) {
            (void)nui_clipped();
            bs_page(&b, &p);
            check_page(&p, "turn-pick", lang);
            for (unsigned c = 0u; c < NST_TURN_N; ++c) {
                const nui_item_t *it = nui_find(&p, (uint16_t)(NB_A_OPT + c));
                if (it != NULL) {
                    seen[c] = true;
                    CHECK_STR_EQ(it->text,
                                 dial_text(lang == RCNODE_LANG_DE
                                               ? DK_LANG_DE : DK_LANG_EN,
                                           k_word[c]));
                }
            }
            if (nui_find(&p, NB_A_MORE) != NULL) {
                (void)bs_tap(&b, NB_A_MORE);
            }
        }
        for (unsigned c = 0u; c < NST_TURN_N; ++c) {
            CHECK(seen[c]);
        }
        nb_opt_take(&b.s, NRF_ROW_TURN, NST_TURN_BOTTOM);
        CHECK_EQ(b.s.edit.turn, NST_TURN_BOTTOM);
        nb_opt_take(&b.s, NRF_ROW_TURN, NST_TURN_N);   /* out of range */
        CHECK_EQ(b.s.edit.turn, NST_TURN_BOTTOM);
    }
    g_bs_geo = NUI_GEO_ROUND;
}

int main(void)
{
    RUN(every_scene_fits_every_glass_in_both_languages);
    RUN(back_is_the_bottom_left_target_on_every_screen_with_a_way_back);
    RUN(the_boot_screen_is_the_display_nodes_splash);
    RUN(every_popup_place_and_keyboard_page_fits);
    RUN(the_keys_reach_every_character);
    RUN(the_language_switch_reaches_the_pages);
    RUN(calibrate_turned_fits_and_takes_the_touch);
    RUN(orientation_popup_offers_4_choices_that_fit);
    return test_summary("node_bui");
}
