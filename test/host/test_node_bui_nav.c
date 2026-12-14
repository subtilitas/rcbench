/*
 * The round node's bench-style screens' navigation
 * (firmware/node/main/node_bui*.c): every tap goes through a target the
 * page on screen shows.  Home to SETUP to every tile, every row, its popup
 * list, keypad or keyboard and back; SAVE and the leave with UNSAVED
 * CHANGES; the idle and the link that end SETUP; CALIBRATE's steps; ZERO
 * and RESET PEAKS; the scroll's clamps.
 *
 * The failures this is about: a screen without a way back; a value taken
 * on CANCEL; a SAVE that stores nothing or leaves the copy dirty; a leave
 * that drops changes without asking; CALIBRATE going on before a face is
 * taken; a list scrolled past its end; a target the state machine acts on
 * that the page does not show.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>

#include "greatest.h"

#include "bui_scenes.h"
#include "node_bui_int.h"

/** @brief The page on screen. */
static nui_page_t s_p;

/**
 * @brief A tap through the page: the target must show and take taps.
 * @param b   the scene
 * @param act the target's action
 * @return what the caller does
 */
static nrf_act_t tap_on(bs_t *b, uint16_t act)
{
    nb_page(&b->s, &b->l, b->now, &s_p);
    const nui_item_t *it = nui_find(&s_p, act);
    if (it == NULL) {
        T_FAIL("screen %u shows no target 0x%x", b->s.scr, act);
        return NRF_ACT_NONE;
    }
    if ((it->flags & NUI_F_OFF) != 0u) {
        T_FAIL("screen %u: target 0x%x takes no tap", b->s.scr, act);
    }
    return bs_tap(b, act);
}

/** @brief Whether the page on screen shows a target dim.  @param b the
 *  scene @param act the target @return true when it shows, dim */
static bool shows_off(bs_t *b, uint16_t act)
{
    nb_page(&b->s, &b->l, b->now, &s_p);
    const nui_item_t *it = nui_find(&s_p, act);
    return it != NULL && (it->flags & NUI_F_OFF) != 0u;
}

/** @brief The boot screen goes home at 10s or with a link; SETUP opens
 *  from it without a link. */
TEST_CASE(boot_goes_home_at_10s_or_with_a_link)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    CHECK_EQ(nb_tick(&b.s, NB_BOOT_MS - 1u, false), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_BOOT);
    (void)nb_tick(&b.s, NB_BOOT_MS, false);
    CHECK_EQ(b.s.scr, NB_HOME);
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    (void)nb_tick(&b.s, 500u, true);
    CHECK_EQ(b.s.scr, NB_HOME);
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    b.l.linked = false;
    (void)tap_on(&b, NB_A_SETUP);
    CHECK_EQ(b.s.scr, NB_HUB);
    CHECK(nb_in_setup(&b.s));
    /* A role without a home keeps the boot screen. */
    bs_start(&b, RCNODE_ROLE_BALANCE, RCNODE_LANG_EN);
    (void)nb_tick(&b.s, NB_BOOT_MS * 2u, false);
    CHECK_EQ(b.s.scr, NB_BOOT);
}

/** @brief While a panel is linked SETUP is dim; a tap on it opens nothing
 *  and shows SETUP ON THE PANEL for 2s. */
TEST_CASE(setup_is_dim_while_linked)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_home(&b);
    CHECK(shows_off(&b, NB_A_SETUP));
    b.now += 100u;
    CHECK_EQ(nb_tap(&b.s, NB_A_SETUP, true, b.now, true), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_HOME);
    CHECK_EQ(b.s.note, NB_N_SETUP_PANEL);
    (void)nb_tick(&b.s, b.now + NAF_MSG_MS - 1u, true);
    CHECK_EQ(b.s.note, NB_N_SETUP_PANEL);
    (void)nb_tick(&b.s, b.now + NAF_MSG_MS, true);
    CHECK_EQ(b.s.note, NB_N_NONE);
}

/**
 * @brief Walk every tile, every row and back, in a role.
 * @param role RCNODE_ROLE_*
 */
static void walk_role(uint8_t role)
{
    static bs_t b;
    bs_start(&b, role, RCNODE_LANG_EN);
    nb_turns(&b.s, true);
    bs_setup(&b);
    uint8_t tiles[NB_T_N];
    const unsigned nt = nb_tiles(&b.s, tiles);
    CHECK_EQ(nt, 4);
    for (unsigned t = 0u; t < nt; ++t) {
        const nrf_act_t a = tap_on(&b, (uint16_t)(NB_A_TILE + tiles[t]));
        if (tiles[t] == NB_T_SCAN) {
            CHECK_EQ(a, NRF_ACT_SCAN);
            CHECK_EQ(b.s.scr, NB_SCAN);
            CHECK_EQ(tap_on(&b, NB_A_AGAIN), NRF_ACT_SCAN);
            (void)tap_on(&b, NB_A_BACK);
            CHECK_EQ(b.s.scr, NB_HUB);
            continue;
        }
        if (tiles[t] == NB_T_CAL) {
            CHECK_EQ(a, NRF_ACT_CAL);
            CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_CAL_END);
            CHECK_EQ(b.s.scr, NB_HUB);
            continue;
        }
        CHECK_EQ(b.s.scr, NB_LIST);
        uint8_t rows[NB_ROWS];
        const unsigned nr = nb_tile_rows(&b.s, tiles[t], rows);
        CHECK(nr >= 1u);
        for (unsigned r = 0u; r < nr; ++r) {
            /* The row may be below the rows shown: scroll to it. */
            nb_scroll(&b.s, (int32_t)r - (int32_t)b.s.top, b.now);
            (void)tap_on(&b, (uint16_t)(NB_A_ROW + r));
            const uint8_t k = nb_row_kind(rows[r]);
            CHECK_EQ(b.s.scr, k == NB_RK_PICK ? NB_PICK
                              : k == NB_RK_PAD ? NB_PAD : NB_KEYS);
            (void)tap_on(&b, NB_A_CANCEL);
            CHECK_EQ(b.s.scr, NB_LIST);
            if (k == NB_RK_PICK) {
                /* A popup's tag goes back as CANCEL does. */
                (void)tap_on(&b, (uint16_t)(NB_A_ROW + r));
                (void)tap_on(&b, NB_A_BACK);
                CHECK_EQ(b.s.scr, NB_LIST);
            }
        }
        (void)tap_on(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HUB);
    }
    CHECK(!nb_dirty(&b.s));
    CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_LEAVE);
    CHECK_EQ(b.s.scr, NB_HOME);
}

/** @brief Every path home -> SETUP -> tile -> row -> back, in both roles. */
TEST_CASE(every_setting_opens_and_goes_back)
{
    walk_role(RCNODE_ROLE_POWER);
    walk_role(RCNODE_ROLE_ANGLE);
}

/** @brief A popup's choice is taken, CANCEL keeps the value before, the
 *  value in the accent is SETUP's copy. */
TEST_CASE(a_popup_takes_its_choice_and_cancel_keeps)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_LIGHT);
    CHECK_EQ(b.s.scr, NB_PICK);
    nb_page(&b.s, &b.l, b.now, &s_p);
    const nui_item_t *on = nui_find(&s_p, NB_A_OPT + 0u);
    CHECK(on != NULL && (on->flags & NUI_F_ON) != 0u);
    (void)tap_on(&b, NB_A_OPT + 2u);
    CHECK_EQ(b.s.edit.light, NST_LIGHT_TEMP);
    CHECK_EQ(b.s.vals.light, NST_LIGHT_OFF);
    CHECK(nb_dirty(&b.s));
    (void)tap_on(&b, NB_A_ROW + 0u);
    (void)tap_on(&b, NB_A_CANCEL);
    CHECK_EQ(b.s.edit.light, NST_LIGHT_TEMP);
    /* INA228 ADDRESS: 17 choices; the list scrolls to 0x4F. */
    (void)tap_on(&b, NB_A_BACK);
    bs_row(&b, NRF_ROW_ADDR);
    nb_scroll(&b.s, 100, b.now);
    (void)tap_on(&b, NB_A_OPT + 16u);
    CHECK_EQ(b.s.edit.i228, 0x4Fu);
    /* Scrolled back past the start: the first row. */
    (void)tap_on(&b, NB_A_ROW + 0u);
    nb_scroll(&b.s, -100, b.now);
    CHECK_EQ(b.s.ptop, 0);
    (void)tap_on(&b, NB_A_OPT + 0u);
    CHECK_EQ(b.s.edit.i228, RCNODE_I228_AUTO);
}

/** @brief The keypad takes SHUNT inside 50 to 10,000µΩ and LENGTH 0 or 10
 *  to 500mm, refuses the rest in amber, types 5 digits at most. */
TEST_CASE(the_keypad_takes_a_value_in_range)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_SHUNT);
    CHECK_EQ(b.s.scr, NB_PAD);
    bs_type(&b, "1234567");
    CHECK(strcmp(b.s.buf, "12345") == 0);
    (void)tap_on(&b, NB_A_OK);
    CHECK(b.s.bad);
    CHECK_EQ(b.s.scr, NB_PAD);
    CHECK_EQ(b.s.edit.shunt, 125u);
    (void)tap_on(&b, NB_A_DEL);
    CHECK(strcmp(b.s.buf, "1234") == 0);
    CHECK(!b.s.bad);
    (void)tap_on(&b, NB_A_CLR);
    bs_type(&b, "49");
    (void)tap_on(&b, NB_A_OK);
    CHECK(b.s.bad);
    (void)tap_on(&b, NB_A_CLR);
    bs_type(&b, "500");
    (void)tap_on(&b, NB_A_OK);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_EQ(b.s.edit.shunt, 500u);
    /* LENGTH: 0 and 500 taken, 5 refused. */
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_setup(&b);
    const uint16_t lens[3] = { 0u, 500u, 5u };
    const char *typed[3] = { "0", "500", "5" };
    for (int i = 0; i < 3; ++i) {
        bs_row(&b, NRF_ROW_LEN);
        bs_type(&b, typed[i]);
        (void)tap_on(&b, NB_A_OK);
        if (i < 2) {
            CHECK_EQ(b.s.aedit.len_mm, lens[i]);
            CHECK_EQ(b.s.scr, NB_LIST);
        } else {
            CHECK(b.s.bad);
            (void)tap_on(&b, NB_A_CANCEL);
            CHECK_EQ(b.s.aedit.len_mm, 500u);
        }
        (void)tap_on(&b, NB_A_BACK);
    }
}

/** @brief The keyboard types 16 characters at most, pages through its
 *  three pages, drops spaces at either end, takes an empty NAME as none. */
TEST_CASE(the_keyboard_types_a_name)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_NAME);
    CHECK_EQ(b.s.scr, NB_KEYS);
    (void)tap_on(&b, NB_A_CHAR + 'A');
    (void)tap_on(&b, NB_A_PAGE);
    CHECK_EQ(b.s.kpage, 1);
    (void)tap_on(&b, NB_A_CHAR + 'Z');
    (void)tap_on(&b, NB_A_PAGE);
    (void)tap_on(&b, NB_A_CHAR + ' ');
    (void)tap_on(&b, NB_A_CHAR + '9');
    (void)tap_on(&b, NB_A_PAGE);
    CHECK_EQ(b.s.kpage, 0);
    CHECK(strcmp(b.s.buf, "AZ 9") == 0);
    bs_type(&b, "BCDEFGHIJKLMNOP");
    CHECK_EQ(strlen(b.s.buf), 16);
    (void)tap_on(&b, NB_A_DEL);
    CHECK_EQ(strlen(b.s.buf), 15);
    while (b.s.buf[0] != '\0') {
        (void)tap_on(&b, NB_A_DEL);
    }
    bs_type(&b, "  XT90  ");
    (void)tap_on(&b, NB_A_OK);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK(strcmp(b.s.edit.name, "XT90") == 0);
    (void)tap_on(&b, NB_A_ROW + 1u);
    CHECK(strcmp(b.s.buf, "XT90") == 0);
    for (int i = 0; i < 4; ++i) {
        (void)tap_on(&b, NB_A_DEL);
    }
    (void)tap_on(&b, NB_A_OK);
    CHECK_EQ(b.s.edit.name[0], '\0');
    /* CANCEL keeps the name before. */
    (void)tap_on(&b, NB_A_ROW + 1u);
    bs_type(&b, "Q");
    (void)tap_on(&b, NB_A_CANCEL);
    CHECK_EQ(b.s.edit.name[0], '\0');
}

/** @brief SAVE stores the copy, then reads SAVED and takes no tap; a new
 *  ROLE goes with it for the restart. */
TEST_CASE(save_stores_and_reads_saved)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    CHECK(shows_off(&b, NB_A_SAVE));
    bs_row(&b, NRF_ROW_ROLE);
    (void)tap_on(&b, NB_A_OPT + 1u);
    CHECK_EQ(b.s.role_edit, RCNODE_ROLE_ANGLE);
    (void)tap_on(&b, NB_A_BACK);
    bs_row(&b, NRF_ROW_RANGE);
    (void)tap_on(&b, NB_A_BACK);   /* the popup: nothing taken */
    CHECK_EQ(b.s.edit.range, RCNODE_RANGE_AUTO);
    (void)tap_on(&b, NB_A_ROW + 2u);
    (void)tap_on(&b, NB_A_OPT + 2u);
    CHECK(!shows_off(&b, NB_A_SAVE));
    CHECK_EQ(tap_on(&b, NB_A_SAVE), NRF_ACT_SAVE);
    CHECK_EQ(b.s.vals.range, RCNODE_RANGE_COARSE);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_EQ(b.s.note, NB_N_SAVED);
    /* The role differs until the node restarts in it. */
    CHECK(nb_dirty(&b.s));
    b.s.role = RCNODE_ROLE_ANGLE;
    CHECK(!nb_dirty(&b.s));
    CHECK(shows_off(&b, NB_A_SAVE));
}

/** @brief BACK from the hub with changes asks: STAY keeps SETUP, DISCARD
 *  leaves without storing, SAVE stores and leaves. */
TEST_CASE(leaving_with_changes_asks)
{
    static bs_t b;
    for (int k = 0; k < 3; ++k) {
        bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
        bs_setup(&b);
        bs_row(&b, NRF_ROW_ARC);
        nb_scroll(&b.s, -10, b.now);
        (void)tap_on(&b, NB_A_OPT + 0u);
        (void)tap_on(&b, NB_A_BACK);
        CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_NONE);
        CHECK_EQ(b.s.scr, NB_LEAVE);
        if (k == 0) {
            CHECK_EQ(tap_on(&b, NB_A_STAY), NRF_ACT_NONE);
            CHECK_EQ(b.s.scr, NB_HUB);
            CHECK_EQ(b.s.aedit.arc_deg, 10u);
        } else if (k == 1) {
            CHECK_EQ(tap_on(&b, NB_A_DISCARD), NRF_ACT_LEAVE);
            CHECK_EQ(b.s.scr, NB_HOME);
            CHECK_EQ(b.s.aset.arc_deg, NAF_ARC_DEFAULT);
        } else {
            CHECK_EQ(tap_on(&b, NB_A_SAVE), NRF_ACT_SAVE);
            CHECK_EQ(b.s.scr, NB_HOME);
            CHECK_EQ(b.s.aset.arc_deg, 10u);
        }
    }
}

/** @brief 60s without a tap or a link leave SETUP without storing;
 *  CALIBRATE waits; values the panel writes reach the home, not SETUP. */
TEST_CASE(idle_and_link_leave_setup)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    CHECK_EQ(nb_tick(&b.s, b.now + NB_IDLE_MS - 1u, false), NRF_ACT_NONE);
    CHECK_EQ(nb_tick(&b.s, b.now + NB_IDLE_MS, false), NRF_ACT_LEAVE);
    CHECK_EQ(b.s.scr, NB_HOME);
    bs_setup(&b);
    CHECK_EQ(nb_tick(&b.s, b.now + 20u, true), NRF_ACT_LEAVE);
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_setup(&b);
    (void)tap_on(&b, NB_A_TILE + NB_T_CAL);
    CHECK_EQ(nb_tick(&b.s, b.now + 5u * NB_IDLE_MS, false), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_CAL);
    nst_vals_t v = b.s.vals;
    strcpy(v.name, "PANEL");
    nb_vals(&b.s, &v);
    CHECK(strcmp(b.s.vals.name, "PANEL") != 0);
    (void)tap_on(&b, NB_A_BACK);
    (void)tap_on(&b, NB_A_BACK);
    nb_vals(&b.s, &v);
    CHECK(strcmp(b.s.vals.name, "PANEL") == 0);
}

/** @brief CALIBRATE: NEXT only on a face taken, BACK gathers the face
 *  before, the sixth asks for the solve, the result goes back to the hub;
 *  REFUSED offers AGAIN. */
TEST_CASE(calibrate_steps_on_and_back)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_setup(&b);
    CHECK_EQ(tap_on(&b, NB_A_TILE + NB_T_CAL), NRF_ACT_CAL);
    CHECK_EQ(b.s.cal.step, 0);
    CHECK(shows_off(&b, NB_A_NEXT));
    CHECK(shows_off(&b, NB_A_PREV));
    CHECK_EQ(nb_tap(&b.s, NB_A_NEXT, false, b.now, false), NRF_ACT_NONE);
    for (unsigned k = 0u; k + 1u < NAF_CAL_STEPS; ++k) {
        nb_cal_taken(&b.s, true);
        CHECK_EQ(tap_on(&b, NB_A_NEXT), NRF_ACT_CAL);
        CHECK_EQ(b.s.cal.step, k + 1u);
        CHECK(!b.s.cal.taken);
    }
    CHECK_EQ(tap_on(&b, NB_A_PREV), NRF_ACT_CAL);
    CHECK_EQ(b.s.cal.step, NAF_CAL_STEPS - 2u);
    nb_cal_taken(&b.s, true);
    CHECK_EQ(tap_on(&b, NB_A_NEXT), NRF_ACT_CAL);
    nb_cal_taken(&b.s, true);
    CHECK_EQ(tap_on(&b, NB_A_NEXT), NRF_ACT_CAL_SOLVE);
    nb_cal_done(&b.s, false, NULL, false);
    CHECK(b.s.cal.done);
    CHECK_EQ(tap_on(&b, NB_A_AGAIN), NRF_ACT_CAL);
    CHECK_EQ(b.s.cal.step, 0);
    CHECK(!b.s.cal.done);
    nb_cal_done(&b.s, true, NULL, true);
    CHECK(b.s.cal.ok && b.s.cal.saved);
    CHECK_EQ(tap_on(&b, NB_A_DONE), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_HUB);
    /* A start the console refuses goes back to the hub. */
    (void)tap_on(&b, NB_A_TILE + NB_T_CAL);
    nb_cal_abort(&b.s);
    CHECK_EQ(b.s.scr, NB_HUB);
}

/** @brief ZERO asks for the zero; its answer stands 2s.  MAX/MIN's RESET
 *  PEAKS asks for the reset; the tag goes home.  No target holds: a tap
 *  acts once. */
TEST_CASE(zero_and_reset_are_taps)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    b.l.linked = false;
    bs_home(&b);
    CHECK_EQ(tap_on(&b, NB_A_ZERO), NRF_ACT_ZERO);
    nb_zero_done(&b.s, NAF_ZERO_TAKEN, b.now);
    CHECK_EQ(b.s.note, NB_N_ZERO_SET);
    (void)nb_tick(&b.s, b.now + NAF_MSG_MS, false);
    CHECK_EQ(b.s.note, NB_N_NONE);
    nb_page(&b.s, &b.l, b.now, &s_p);
    for (unsigned i = 0u; i < s_p.n; ++i) {
        CHECK((s_p.it[i].flags & NUI_F_REPEAT) == 0u);
    }
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_home(&b);
    CHECK_EQ(tap_on(&b, NB_A_PEAKS), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_PEAKS);
    CHECK_EQ(tap_on(&b, NB_A_RESET), NRF_ACT_RESET);
    CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_HOME);
    /* The POWER home has no ZERO. */
    CHECK_EQ(nb_tap(&b.s, NB_A_ZERO, false, b.now, true), NRF_ACT_NONE);
}

/** @brief The power popup's OFF and KEEP ON are targets; the focused one
 *  is framed. */
TEST_CASE(the_power_popup_offers_off_and_keep_on)
{
    static bs_t b;
    CHECK_EQ(bs_scene("off-ask", RCNODE_LANG_EN, &b), 0);
    bs_page(&b, &s_p);
    const nui_item_t *keep = nui_find(&s_p, NB_A_KEEP);
    const nui_item_t *off = nui_find(&s_p, NB_A_OFF);
    CHECK(keep != NULL && off != NULL);
    CHECK((keep->flags & NUI_F_ON) != 0u);
    CHECK((off->flags & NUI_F_ON) == 0u);
    b.o.focus_off = true;
    bs_page(&b, &s_p);
    CHECK((nui_find(&s_p, NB_A_OFF)->flags & NUI_F_ON) != 0u);
}

/**
 * @brief A page's strip on the C6-1.47 upright: BACK is a button of its
 *        own, the leftmost of the strip's row, 7.2mm or more.
 * @param p the page
 * @return BACK's item, NULL when the page has none
 */
static const nui_item_t *c6_back(const nui_page_t *p)
{
    const nui_item_t *bk = nui_find(p, NB_A_BACK);
    if (bk == NULL) {
        return NULL;
    }
    for (unsigned i = 0u; i < p->n; ++i) {
        const nui_item_t *it = &p->it[i];
        if (it->kind == NUI_K_BTN && it->r.y == bk->r.y && it->r.x < bk->r.x) {
            return NULL;   /* not the leftmost */
        }
    }
    return bk;
}

/** @brief The C6-1.47 upright: the band is no target; every screen that
 *  goes back has BACK first on its strip, and it goes back as the round
 *  glass's tag does. */
TEST_CASE(c6_back_is_the_strips_first_button)
{
    static bs_t b;
    static nui_page_t p;
    g_bs_geo = NUI_GEO_PORT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_page(&b, &p);
    CHECK_EQ(p.it[0].kind, NUI_K_TAG);
    CHECK_EQ(p.it[0].act, 0u);
    const nui_item_t *bk = c6_back(&p);
    CHECK(bk != NULL && bk->r.w >= 70 && bk->r.h >= 70);
    CHECK(bk != NULL && bk->r.y == nui_frame(NUI_GEO_PORT)->strip_y);
    (void)bs_tap(&b, NB_A_TILE + NB_T_SENSOR);
    CHECK_EQ(b.s.scr, NB_LIST);
    bs_page(&b, &p);
    CHECK(c6_back(&p) != NULL);
    (void)bs_tap(&b, NB_A_BACK);
    CHECK_EQ(b.s.scr, NB_HUB);
    (void)bs_tap(&b, NB_A_TILE + NB_T_SCAN);
    bs_page(&b, &p);
    CHECK(c6_back(&p) != NULL);
    (void)bs_tap(&b, NB_A_BACK);
    CHECK_EQ(b.s.scr, NB_HUB);
    bs_page(&b, &p);
    (void)bs_tap(&b, NB_A_BACK);
    CHECK_EQ(b.s.scr, NB_HOME);
    bs_page(&b, &p);
    CHECK(nui_find(&p, NB_A_BACK) == NULL);
    (void)bs_tap(&b, NB_A_PEAKS);
    bs_page(&b, &p);
    CHECK(c6_back(&p) != NULL);
    CHECK(nui_find(&p, NB_A_RESET) != NULL);
    (void)bs_tap(&b, NB_A_BACK);
    CHECK_EQ(b.s.scr, NB_HOME);
    /* CALIBRATE: BACK ends it, NEXT beside it. */
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_DE);
    bs_setup(&b);
    (void)bs_tap(&b, NB_A_TILE + NB_T_CAL);
    CHECK_EQ(b.s.scr, NB_CAL);
    bs_page(&b, &p);
    CHECK(c6_back(&p) != NULL);
    CHECK(nui_find(&p, NB_A_NEXT) != NULL);
    CHECK(nui_find(&p, NB_A_PREV) == NULL);
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief The C6-1.47's stepper: SHUNT and LENGTH from the value in force,
 *  by their steps, held to their ranges; OK takes, CANCEL keeps. */
TEST_CASE(c6_steppers_step_inside_the_range)
{
    static bs_t b;
    static nui_page_t p;
    g_bs_geo = NUI_GEO_PORT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_SHUNT);
    CHECK_EQ(b.s.scr, NB_PAD);
    CHECK_STR_EQ(b.s.buf, "125");
    bs_page(&b, &p);
    const nui_item_t *k = nui_find(&p, NB_A_PLUS);
    CHECK(k != NULL && (k->flags & NUI_F_REPEAT) != 0u && k->r.w >= 70
          && k->r.h >= 70);
    CHECK(nui_find(&p, NB_A_CHAR + '1') == NULL);   /* no keypad */
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "130");
    (void)bs_tap(&b, NB_A_MINUS);
    (void)bs_tap(&b, NB_A_MINUS);
    CHECK_STR_EQ(b.s.buf, "120");
    for (int i = 0; i < 40; ++i) {
        (void)bs_tap(&b, NB_A_MINUS);
    }
    CHECK_STR_EQ(b.s.buf, "50");
    (void)bs_tap(&b, NB_A_CANCEL);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_EQ(b.s.edit.shunt, 125u);
    bs_row(&b, NRF_ROW_SHUNT);
    for (int i = 0; i < 400; ++i) {
        (void)bs_tap(&b, NB_A_PLUS);
    }
    CHECK_STR_EQ(b.s.buf, "10000");
    (void)bs_tap(&b, NB_A_OK);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_EQ(b.s.edit.shunt, 10000u);
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_LEN);
    const unsigned was = (unsigned)strtoul(b.s.buf, NULL, 10);
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_EQ((unsigned)strtoul(b.s.buf, NULL, 10),
             naf_len_turn((uint16_t)was, 1));
    for (int i = 0; i < 200; ++i) {
        (void)bs_tap(&b, NB_A_MINUS);
    }
    CHECK_STR_EQ(b.s.buf, "0");
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "10");
    (void)bs_tap(&b, NB_A_OK);
    CHECK_EQ(b.s.aedit.len_mm, 10u);
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief The C6-1.47's NAME: < > move the cursor, - + change the
 *  character under it through the keyboard's characters, at the end a new
 *  one; OK takes the name without the spaces at its ends. */
TEST_CASE(c6_name_takes_cursor_and_characters)
{
    static bs_t b;
    static nui_page_t p;
    g_bs_geo = NUI_GEO_PORT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_NAME);
    CHECK_EQ(b.s.scr, NB_KEYS);
    bs_type(&b, "F5B");
    bs_page(&b, &p);
    CHECK(nui_find(&p, NB_A_LEFT) != NULL);
    CHECK(nui_find(&p, NB_A_RIGHT) != NULL);
    CHECK(nui_find(&p, NB_A_CANCEL) != NULL);
    CHECK(nui_find(&p, NB_A_OK) != NULL);
    CHECK(strstr(p.it[0].text, "[_]") != NULL);
    (void)bs_tap(&b, NB_A_PLUS);           /* a new character: A */
    CHECK_STR_EQ(b.s.buf, "F5BA");
    (void)bs_tap(&b, NB_A_MINUS);          /* A back past the start */
    CHECK_EQ(b.s.buf[3], ' ');
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "F5BA");
    (void)bs_tap(&b, NB_A_LEFT);
    (void)bs_tap(&b, NB_A_PLUS);           /* B to C */
    CHECK_STR_EQ(b.s.buf, "F5CA");
    for (int i = 0; i < 10; ++i) {
        (void)bs_tap(&b, NB_A_LEFT);
    }
    CHECK_EQ(b.s.cur, 0u);
    for (int i = 0; i < 30; ++i) {
        (void)bs_tap(&b, NB_A_RIGHT);
    }
    CHECK_EQ(b.s.cur, 4u);                 /* one past the end */
    (void)bs_tap(&b, NB_A_MINUS);          /* SPACE: dropped by OK */
    (void)bs_tap(&b, NB_A_OK);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_STR_EQ(b.s.edit.name, "F5CA");
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief ORIENTATION turns the boot screen, the home and CALIBRATE;
 *  SETUP's hub draws upright.  CALIBRATE holds the turn it started in for
 *  the whole run, AGAIN included; it ends with its run.  A turn out of
 *  range and a screen that does not turn read upright. */
TEST_CASE(boot_home_and_calibrate_turn)
{
    static bs_t b;
    static const uint8_t k_turns[] = { NST_TURN_NONE, NST_TURN_LEFT,
                                       NST_TURN_RIGHT, NST_TURN_BOTTOM };
    g_bs_geo = NUI_GEO_PORT;
    for (size_t i = 0u; i < sizeof k_turns; ++i) {
        const uint8_t t = k_turns[i];
        bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
        b.s.vals.turn = t;
        CHECK(nb_turnable(&b.s));
        CHECK_EQ(nb_turn(&b.s), t);
        bs_home(&b);
        CHECK(nb_turnable(&b.s));
        CHECK_EQ(nb_turn(&b.s), t);
        bs_setup(&b);
        CHECK(!nb_turnable(&b.s));
        CHECK_EQ(nb_turn(&b.s), NST_TURN_NONE);
        CHECK_EQ(tap_on(&b, NB_A_TILE + NB_T_CAL), NRF_ACT_CAL);
        CHECK_EQ(b.s.scr, NB_CAL);
        CHECK(nb_turnable(&b.s));
        CHECK_EQ(nb_turn(&b.s), t);
        /* ORIENTATION changed under the run: the run keeps its turn. */
        b.s.vals.turn = (uint8_t)((t + 1u) % NST_TURN_N);
        nb_cal_taken(&b.s, true);
        CHECK_EQ(tap_on(&b, NB_A_NEXT), NRF_ACT_CAL);
        CHECK_EQ(nb_turn(&b.s), t);
        static const uint16_t g[NAF_CAL_STEPS] = { 1000u, 1000u, 1000u,
                                                   1000u, 1000u, 1000u };
        nb_cal_done(&b.s, false, g, false);
        CHECK_EQ(nb_turn(&b.s), t);   /* the result as the steps */
        /* AGAIN begins a run: it takes the turn in force. */
        CHECK_EQ(tap_on(&b, NB_A_AGAIN), NRF_ACT_CAL);
        CHECK_EQ(nb_turn(&b.s), (t + 1u) % NST_TURN_N);
        b.s.vals.turn = t;
        CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_CAL_END);
        CHECK_EQ(b.s.scr, NB_HUB);
        CHECK_EQ(nb_turn(&b.s), NST_TURN_NONE);
    }
    /* Out of range: upright, on the home and in CALIBRATE. */
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    b.s.vals.turn = NST_TURN_N;
    CHECK_EQ(nb_turn(&b.s), NST_TURN_NONE);
    bs_setup(&b);
    (void)tap_on(&b, NB_A_TILE + NB_T_CAL);
    CHECK_EQ(b.s.cal.turn, NST_TURN_NONE);
    CHECK_EQ(nb_turn(&b.s), NST_TURN_NONE);
    /* A screen that does not turn: the 1.85, the POWER role. */
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    nb_turns(&b.s, false);
    b.s.vals.turn = NST_TURN_RIGHT;
    CHECK(!nb_turnable(&b.s));
    CHECK_EQ(nb_turn(&b.s), NST_TURN_NONE);
    bs_setup(&b);
    (void)tap_on(&b, NB_A_TILE + NB_T_CAL);
    CHECK_EQ(b.s.cal.turn, NST_TURN_NONE);
    CHECK_EQ(nb_turn(&b.s), NST_TURN_NONE);
    CHECK_EQ(nb_turn(NULL), NST_TURN_NONE);
    CHECK(!nb_turnable(NULL));
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief The C6-1.47's NAME field shows the whole name, the cursor's
 *  character in brackets, at every length and every cursor place, and no
 *  text is cut. */
TEST_CASE(c6_name_shows_every_length_and_cursor)
{
    static bs_t b;
    static nui_page_t p;
    static gfx_color_t fb[172 * 320];
    const char *full = "F5B-PACK_XT90-AB";   /* 16, RCNODE_UNAME_MAX */
    g_bs_geo = NUI_GEO_PORT;
    for (size_t len = 0u; len <= RCNODE_UNAME_MAX; ++len) {
        for (size_t cur = 0u; cur <= len && cur < RCNODE_UNAME_MAX; ++cur) {
            bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
            bs_setup(&b);
            bs_row(&b, NRF_ROW_NAME);
            memcpy(b.s.buf, full, len);
            b.s.buf[len] = '\0';
            b.s.cur = (uint8_t)cur;
            bs_page(&b, &p);
            char want[RCNODE_UNAME_MAX + 4u];
            snprintf(want, sizeof want, "%.*s[%c]%s", (int)cur, full,
                     cur < len ? full[cur] : '_',
                     cur < len ? b.s.buf + cur + 1u : "");
            const nui_item_t *f = NULL;
            for (unsigned i = 0u; i < p.n; ++i) {
                if (p.it[i].kind == NUI_K_FIELD) {
                    f = &p.it[i];
                }
            }
            if (f == NULL || strcmp(f->text, want) != 0) {
                T_FAIL("len %u cur %u: \"%s\", want \"%s\"",
                       (unsigned)len, (unsigned)cur,
                       f != NULL ? f->text : "(none)", want);
            }
            gfx_canvas_t c;
            gfx_canvas_init(&c, fb, 172, 320, 0);
            (void)nui_clipped();
            nui_draw(&p, &c, 0u);
            CHECK_EQ(nui_clipped(), 0u);
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief SHUNT's - never goes under 50uΩ, its + never over 10,000uΩ. */
TEST_CASE(c6_shunt_stays_in_its_range_at_both_ends)
{
    static bs_t b;
    g_bs_geo = NUI_GEO_PORT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_SHUNT);
    for (unsigned v = 50u; v <= 55u; ++v) {
        snprintf(b.s.buf, sizeof b.s.buf, "%u", v);
        (void)bs_tap(&b, NB_A_MINUS);
        CHECK_STR_EQ(b.s.buf, "50");
    }
    CHECK_EQ(b.s.scr, NB_PAD);
    snprintf(b.s.buf, sizeof b.s.buf, "%u", 9990u);
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "10000");
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "10000");
    (void)bs_tap(&b, NB_A_MINUS);
    CHECK_STR_EQ(b.s.buf, "9900");
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief The ANGLE home hides ZERO and SETUP: on the round 1.85 a touch
 *  shows them and presses nothing; they stand 5s after the last touch. */
TEST_CASE(a_tap_shows_the_round_angle_homes_buttons_for_5s)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    b.l.linked = false;
    bs_home(&b);
    b.s.btn_on = false;                   /* hidden, as at the start */
    nb_page(&b.s, &b.l, b.now, &s_p);
    CHECK(nui_find(&s_p, NB_A_ZERO) == NULL);
    CHECK(nui_find(&s_p, NB_A_SETUP) == NULL);
    /* The touch that shows them: its tap goes nowhere. */
    CHECK(nb_touch(&b.s, true, false, b.now));
    CHECK(nb_btns_shown(&b.s, b.now));
    b.now += 80u;
    CHECK(nb_touch(&b.s, false, false, b.now));  /* the release: dropped */
    CHECK(!nb_touch(&b.s, false, false, b.now + 20u));
    nb_page(&b.s, &b.l, b.now, &s_p);
    CHECK(nui_find(&s_p, NB_A_ZERO) != NULL);
    CHECK(nui_find(&s_p, NB_A_SETUP) != NULL);
    /* A touch while shown is a tap as ever and restarts the 5s. */
    b.now += 3000u;
    CHECK(!nb_touch(&b.s, true, false, b.now));
    CHECK(!nb_touch(&b.s, false, false, b.now + 50u));
    CHECK(nb_btns_shown(&b.s, b.now + 50u + NB_BTN_MS - 1u));
    (void)nb_touch(&b.s, false, false, b.now + 50u + NB_BTN_MS);
    CHECK(!nb_btns_shown(&b.s, b.now + 50u + NB_BTN_MS));
    CHECK_EQ(nb_hold_pm(&b.s, b.now), 0u);
    CHECK(!nb_touch(NULL, true, false, 0u));
    CHECK(!nb_btns_shown(NULL, 0u));
}

/** @brief The C6-1.47 shows them after a 5s hold with its progress; a
 *  release before shows nothing; the hold presses nothing. */
TEST_CASE(a_5s_hold_shows_the_c6147_angle_homes_buttons)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    nb_frame(&b.s, NUI_GEO_PORT);
    b.l.linked = false;
    bs_home(&b);
    b.s.btn_on = false;
    CHECK(nb_touch(&b.s, true, false, b.now));
    CHECK(!nb_btns_shown(&b.s, b.now));
    CHECK(nb_touch(&b.s, true, false, b.now + 2500u));
    CHECK_EQ(nb_hold_pm(&b.s, b.now + 2500u), 500u);
    nb_page(&b.s, &b.l, b.now + 2500u, &s_p);
    CHECK(nui_find(&s_p, NB_A_ZERO) == NULL);
    /* Let go at 4.9s: nothing shows. */
    CHECK(nb_touch(&b.s, false, false, b.now + NB_HOLD_MS - 100u));
    CHECK(!nb_btns_shown(&b.s, b.now + NB_HOLD_MS));
    CHECK_EQ(nb_hold_pm(&b.s, b.now + NB_HOLD_MS), 0u);
    /* Held 5s: shown, and its release presses nothing. */
    b.now += 10000u;
    CHECK(nb_touch(&b.s, true, false, b.now));
    CHECK(nb_touch(&b.s, true, false, b.now + NB_HOLD_MS - 1u));
    CHECK(!nb_btns_shown(&b.s, b.now + NB_HOLD_MS - 1u));
    CHECK(nb_touch(&b.s, true, false, b.now + NB_HOLD_MS));
    CHECK(nb_btns_shown(&b.s, b.now + NB_HOLD_MS));
    CHECK(nb_touch(&b.s, false, false, b.now + NB_HOLD_MS + 20u));
    b.now += NB_HOLD_MS + 20u;
    nb_page(&b.s, &b.l, b.now, &s_p);
    CHECK(nui_find(&s_p, NB_A_ZERO) != NULL);
    /* 5s after the last touch they hide; a short tap then shows nothing. */
    (void)nb_touch(&b.s, false, false, b.now + NB_BTN_MS);
    CHECK(!nb_btns_shown(&b.s, b.now + NB_BTN_MS));
    b.now += NB_BTN_MS + 100u;
    CHECK(nb_touch(&b.s, true, false, b.now));
    CHECK(nb_touch(&b.s, false, false, b.now + 100u));
    CHECK(!nb_btns_shown(&b.s, b.now + 100u));
    /* The landscape frame holds as well. */
    nb_frame(&b.s, NUI_GEO_LAND);
    b.now += 1000u;
    CHECK(nb_touch(&b.s, true, false, b.now));
    CHECK(!nb_btns_shown(&b.s, b.now + 100u));
}

/** @brief A power popup over the ANGLE home with its buttons hidden takes
 *  the first tap on either board: nb_touch() drops none of its taps and
 *  shows nothing; a hold under way when the popup comes ends. */
TEST_CASE(a_popup_over_the_hidden_home_takes_its_first_tap)
{
    static bs_t b;
    static const uint8_t k_geo[] = { NUI_GEO_ROUND, NUI_GEO_PORT,
                                     NUI_GEO_LAND };
    for (size_t g = 0u; g < sizeof k_geo; ++g) {
        bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
        nb_frame(&b.s, k_geo[g]);
        b.l.linked = false;
        bs_home(&b);
        b.s.btn_on = false;
        /* The popup's OFF tapped: down and up, both its own. */
        CHECK(!nb_touch(&b.s, true, true, b.now));
        CHECK(!nb_touch(&b.s, false, true, b.now + 80u));
        CHECK_EQ(b.s.scr, NB_HOME);
        /* A hold that began on the home ends when the popup comes. */
        b.s.btn_on = false;
        b.now += 1000u;
        CHECK(nb_touch(&b.s, true, false, b.now));
        CHECK(!nb_touch(&b.s, true, true, b.now + 1000u));
        CHECK(!b.s.holding);
        CHECK(!nb_touch(&b.s, false, true, b.now + 1100u));
    }
}

/** @brief Another screen's touch counts: home shows them 5s after it. */
TEST_CASE(a_touch_in_setup_leaves_home_with_its_buttons)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    b.l.linked = false;
    bs_home(&b);
    (void)tap_on(&b, NB_A_SETUP);
    CHECK_EQ(b.s.scr, NB_HUB);
    b.s.btn_on = false;
    CHECK(!nb_touch(&b.s, true, false, b.now));
    CHECK(!nb_touch(&b.s, false, false, b.now + 50u));
    (void)bs_tap(&b, NB_A_BACK);
    CHECK_EQ(b.s.scr, NB_HOME);
    CHECK(nb_btns_shown(&b.s, b.now));
    /* The POWER home keeps its buttons: nothing hides there. */
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_home(&b);
    b.s.btn_on = false;
    CHECK(!nb_touch(&b.s, true, false, b.now));
    nb_page(&b.s, &b.l, b.now, &s_p);
    CHECK(nui_find(&s_p, NB_A_SETUP) != NULL);
}

int main(void)
{
    RUN(boot_goes_home_at_10s_or_with_a_link);
    RUN(setup_is_dim_while_linked);
    RUN(a_tap_shows_the_round_angle_homes_buttons_for_5s);
    RUN(a_5s_hold_shows_the_c6147_angle_homes_buttons);
    RUN(a_touch_in_setup_leaves_home_with_its_buttons);
    RUN(a_popup_over_the_hidden_home_takes_its_first_tap);
    RUN(every_setting_opens_and_goes_back);
    RUN(a_popup_takes_its_choice_and_cancel_keeps);
    RUN(the_keypad_takes_a_value_in_range);
    RUN(the_keyboard_types_a_name);
    RUN(save_stores_and_reads_saved);
    RUN(leaving_with_changes_asks);
    RUN(idle_and_link_leave_setup);
    RUN(calibrate_steps_on_and_back);
    RUN(zero_and_reset_are_taps);
    RUN(the_power_popup_offers_off_and_keep_on);
    RUN(c6_back_is_the_strips_first_button);
    RUN(c6_steppers_step_inside_the_range);
    RUN(c6_name_takes_cursor_and_characters);
    RUN(boot_home_and_calibrate_turn);
    RUN(c6_name_shows_every_length_and_cursor);
    RUN(c6_shunt_stays_in_its_range_at_both_ends);
    return test_summary("node_bui_nav");
}
