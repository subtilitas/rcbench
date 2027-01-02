/**
 * @file
 * @brief The round node's bench-style screens' navigation
 *         (firmware/node/main/screen/node_bui*.c): every tap goes through a
 *         target the page on screen shows.
 *
 * The boot screen's SETUP, the only way into SETUP, offered for the 10s
 * whether a panel is linked or not; SETUP to every tile, every row, its popup
 * list, keypad or keyboard and back; SAVE and the leave with UNSAVED CHANGES;
 * the idle that ends SETUP and the link that does not; CALIBRATE's steps;
 * ZERO, always on the ANGLE home; MAX/MIN and RESET; the pages of a long list.
 *
 *
 * The failures this is about: a screen without a way back; a value taken
 * on BACK; a SAVE that stores nothing or leaves the copy dirty; a leave
 * that drops changes without asking; CALIBRATE going on before a face is
 * taken; a list page past its end; a SETUP that opens from a home, from a
 * touch anywhere or after the 10s; a SETUP that closes when a panel
 * connects; a target the state machine acts on that the page does not
 * show.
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

/**
 * @brief Page the screen's list until a target shows: PAGE n, as a finger
 *        does.
 * @param b   the scene
 * @param act the target's action
 */
static void show_target(bs_t *b, uint16_t act)
{
    for (int k = 0; k < 12; ++k) {
        nb_page(&b->s, &b->l, b->now, &s_p);
        if (nui_find(&s_p, act) != NULL) {
            return;
        }
        if (nui_find(&s_p, NB_A_MORE) == NULL) {
            break;
        }
        (void)bs_tap(b, NB_A_MORE);
    }
    T_FAIL("screen %u never shows target 0x%x", b->s.scr, act);
}

/** @brief Whether the page on screen shows a target dim.  @param b the
 *  scene @param act the target @return true when it shows, dim */
static bool shows_off(bs_t *b, uint16_t act)
{
    nb_page(&b->s, &b->l, b->now, &s_p);
    const nui_item_t *it = nui_find(&s_p, act);
    return it != NULL && (it->flags & NUI_F_OFF) != 0u;
}

/** @brief The boot screen goes home at 10s and not before, linked or not;
 *  SETUP opens from its button, linked or not, to the last millisecond. */
TEST_CASE(boot_goes_home_at_10s_and_a_link_changes_nothing)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    CHECK_EQ(nb_tick(&b.s, NB_BOOT_MS - 1u), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_BOOT);
    (void)nb_tick(&b.s, NB_BOOT_MS);
    CHECK_EQ(b.s.scr, NB_HOME);
    /* A panel that links within the 10s ends nothing. */
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    b.l.linked = true;
    (void)nb_tick(&b.s, 500u);
    CHECK_EQ(b.s.scr, NB_BOOT);
    CHECK(!shows_off(&b, NB_A_SETUP));
    (void)nb_tick(&b.s, NB_BOOT_MS - 1u);
    CHECK_EQ(b.s.scr, NB_BOOT);
    CHECK_EQ(tap_on(&b, NB_A_SETUP), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_HUB);
    CHECK(nb_in_setup(&b.s));
    /* Unlinked: the same. */
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    b.l.linked = false;
    (void)tap_on(&b, NB_A_SETUP);
    CHECK_EQ(b.s.scr, NB_HUB);
    /* A role without a home keeps the boot screen and its SETUP. */
    bs_start(&b, RCNODE_ROLE_BALANCE, RCNODE_LANG_EN);
    (void)nb_tick(&b.s, NB_BOOT_MS * 2u);
    CHECK_EQ(b.s.scr, NB_BOOT);
    (void)tap_on(&b, NB_A_SETUP);
    CHECK_EQ(b.s.scr, NB_HUB);
}

/** @brief SETUP opens from the boot screen's button alone: after the 10s
 *  no page of the home, MAX/MIN, CALIBRATE's end or a popup shows a SETUP
 *  target, and a SETUP action sent there opens nothing. */
TEST_CASE(setup_opens_from_the_boot_button_alone)
{
    static bs_t b;
    static const uint8_t k_roles[2] = { RCNODE_ROLE_POWER,
                                        RCNODE_ROLE_ANGLE };
    for (unsigned r = 0u; r < 2u; ++r) {
        for (unsigned linked = 0u; linked < 2u; ++linked) {
            bs_start(&b, k_roles[r], RCNODE_LANG_EN);
            b.l.linked = linked != 0u;
            bs_home(&b);
            CHECK_EQ(b.s.scr, NB_HOME);
            nb_page(&b.s, &b.l, b.now, &s_p);
            CHECK(nui_find(&s_p, NB_A_SETUP) == NULL);
            /* A SETUP sent to the home does nothing, whatever the clock. */
            for (uint32_t t = 0u; t < 4u; ++t) {
                b.now += t * 20000u;
                CHECK_EQ(nb_tap(&b.s, NB_A_SETUP, false, b.now), NRF_ACT_NONE);
                CHECK_EQ(b.s.scr, NB_HOME);
                CHECK(!nb_in_setup(&b.s));
            }
            if (k_roles[r] == RCNODE_ROLE_POWER) {
                (void)tap_on(&b, NB_A_PEAKS);
                nb_page(&b.s, &b.l, b.now, &s_p);
                CHECK(nui_find(&s_p, NB_A_SETUP) == NULL);
                CHECK_EQ(nb_tap(&b.s, NB_A_SETUP, false, b.now), NRF_ACT_NONE);
                CHECK_EQ(b.s.scr, NB_PEAKS);
            }
        }
    }
    /* On the boot screen the button is there before the 10s end. */
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    nb_page(&b.s, &b.l, 0u, &s_p);
    const nui_item_t *btn = nui_find(&s_p, NB_A_SETUP);
    CHECK(btn != NULL && btn->kind == NUI_K_BTN);
    CHECK(btn != NULL && btn->r.h >= 56 && btn->r.w >= 200);
}

/** @brief An open SETUP stays open when a panel connects or leaves: the
 *  state takes no link, and its pages show the same targets either way. */
TEST_CASE(an_open_setup_stays_open_when_a_panel_connects)
{
    static bs_t b;
    static nui_page_t p0;
    static nui_page_t p1;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    b.l.linked = false;
    (void)tap_on(&b, NB_A_SETUP);
    CHECK_EQ(b.s.scr, NB_HUB);
    nb_page(&b.s, &b.l, b.now, &p0);
    b.l.linked = true;
    CHECK_EQ(nb_tick(&b.s, b.now + 20u), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_HUB);
    nb_page(&b.s, &b.l, b.now, &p1);
    /* The band's state line differs (PANEL, LOCAL); the targets do not. */
    unsigned n0 = 0u;
    unsigned n1 = 0u;
    for (unsigned i = 0u; i < p0.n; ++i) {
        n0 += p0.it[i].act != 0u ? 1u : 0u;
        if (p0.it[i].act != 0u) {
            CHECK(nui_find(&p1, p0.it[i].act) != NULL);
        }
    }
    for (unsigned i = 0u; i < p1.n; ++i) {
        n1 += p1.it[i].act != 0u ? 1u : 0u;
        if (p1.it[i].act != 0u) {
            CHECK(nui_find(&p0, p1.it[i].act) != NULL);
        }
    }
    CHECK_EQ(n0, n1);
    (void)tap_on(&b, NB_A_TILE + NB_T_SENSOR);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_EQ(nb_tick(&b.s, b.now + 30000u), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_LIST);
    b.l.linked = false;
    CHECK_EQ(nb_tick(&b.s, b.now + 40000u), NRF_ACT_NONE);
    CHECK_EQ(b.s.scr, NB_LIST);
}

/**
 * @brief Walk every tile, every row and back, in a role.
 * @param role RCNODE_ROLE_*
 */
static void walk_role(uint8_t role)
{
    static bs_t b;
    bs_start(&b, role, RCNODE_LANG_EN);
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
        const unsigned nr = nb_tile_rows(tiles[t], rows);
        CHECK(nr >= 1u);
        for (unsigned r = 0u; r < nr; ++r) {
            /* The row may be on another page of the list. */
            show_target(&b, (uint16_t)(NB_A_ROW + r));
            (void)tap_on(&b, (uint16_t)(NB_A_ROW + r));
            const uint8_t k = nb_row_kind(rows[r]);
            CHECK_EQ(b.s.scr, k == NB_RK_PICK ? NB_PICK
                              : k == NB_RK_PAD ? NB_PAD : NB_KEYS);
            (void)tap_on(&b, NB_A_BACK);
            CHECK_EQ(b.s.scr, NB_LIST);
        }
        (void)tap_on(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HUB);
    }
    CHECK(!nb_dirty(&b.s));
    CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_LEAVE);
    CHECK_EQ(b.s.scr, NB_HOME);
}

/** @brief Every path boot -> SETUP -> tile -> row -> back, in both roles. */
TEST_CASE(every_setting_opens_and_goes_back)
{
    walk_role(RCNODE_ROLE_POWER);
    walk_role(RCNODE_ROLE_ANGLE);
}

/** @brief A popup's choice is taken, BACK keeps the value before, the
 *  value on the blue face is SETUP's copy. */
TEST_CASE(a_popup_takes_its_choice_and_back_keeps)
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
    (void)tap_on(&b, NB_A_BACK);
    CHECK_EQ(b.s.edit.light, NST_LIGHT_TEMP);
    /* INA228 ADDRESS: 17 choices on pages; PAGE n reaches 0x4F. */
    (void)tap_on(&b, NB_A_BACK);
    bs_row(&b, NRF_ROW_ADDR);
    CHECK(nb_page_rows(&b.s, 17u, NULL) < 17u);
    show_target(&b, NB_A_OPT + 16u);
    (void)tap_on(&b, NB_A_OPT + 16u);
    CHECK_EQ(b.s.edit.i228, 0x4Fu);
    /* The popup opens on the page of the value in force; PAGE n goes round
     * to the first page. */
    (void)tap_on(&b, NB_A_ROW + 1u);
    const unsigned per = nb_page_rows(&b.s, 17u, NULL);
    CHECK_EQ(b.s.ptop, 16u / per * per);
    for (int k = 0; k < 8 && b.s.ptop != 0u; ++k) {
        (void)tap_on(&b, NB_A_MORE);
    }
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
            (void)tap_on(&b, NB_A_BACK);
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
    /* BACK keeps the name before. */
    (void)tap_on(&b, NB_A_ROW + 1u);
    bs_type(&b, "Q");
    (void)tap_on(&b, NB_A_BACK);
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
    (void)tap_on(&b, NB_A_BACK);
    bs_row(&b, NRF_ROW_RANGE);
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
        show_target(&b, NB_A_OPT + 0u);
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

/** @brief 60s without a tap leave SETUP without storing; a link does not;
 *  CALIBRATE waits; values the panel writes reach the home, not SETUP. */
TEST_CASE(idle_leaves_setup_and_a_link_does_not)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    CHECK_EQ(nb_tick(&b.s, b.now + NB_IDLE_MS - 1u), NRF_ACT_NONE);
    CHECK_EQ(nb_tick(&b.s, b.now + NB_IDLE_MS), NRF_ACT_LEAVE);
    CHECK_EQ(b.s.scr, NB_HOME);
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    b.l.linked = true;
    CHECK_EQ(nb_tick(&b.s, b.now + 20u), NRF_ACT_NONE);
    CHECK(nb_in_setup(&b.s));
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_setup(&b);
    (void)tap_on(&b, NB_A_TILE + NB_T_CAL);
    CHECK_EQ(nb_tick(&b.s, b.now + 5u * NB_IDLE_MS), NRF_ACT_NONE);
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

/** @brief CALIBRATE: NEXT only on a face taken, BACK ends it and keeps the
 *  calibration before, the sixth asks for the solve, the result goes back
 *  to the hub; REFUSED offers AGAIN. */
TEST_CASE(calibrate_steps_on_and_back_ends_it)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    bs_setup(&b);
    CHECK_EQ(tap_on(&b, NB_A_TILE + NB_T_CAL), NRF_ACT_CAL);
    CHECK_EQ(b.s.cal.step, 0);
    CHECK(shows_off(&b, NB_A_NEXT));
    CHECK_EQ(nb_tap(&b.s, NB_A_NEXT, false, b.now), NRF_ACT_NONE);
    for (unsigned k = 0u; k + 1u < NAF_CAL_STEPS; ++k) {
        nb_cal_taken(&b.s, true);
        CHECK_EQ(tap_on(&b, NB_A_NEXT), NRF_ACT_CAL);
        CHECK_EQ(b.s.cal.step, k + 1u);
        CHECK(!b.s.cal.taken);
    }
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
    /* BACK on a step ends the run and keeps the calibration before. */
    CHECK_EQ(tap_on(&b, NB_A_TILE + NB_T_CAL), NRF_ACT_CAL);
    nb_cal_taken(&b.s, true);
    (void)tap_on(&b, NB_A_NEXT);
    CHECK_EQ(tap_on(&b, NB_A_BACK), NRF_ACT_CAL_END);
    CHECK_EQ(b.s.scr, NB_HUB);
    /* A start the console refuses goes back to the hub. */
    (void)tap_on(&b, NB_A_TILE + NB_T_CAL);
    nb_cal_abort(&b.s);
    CHECK_EQ(b.s.scr, NB_HUB);
}

/** @brief ZERO is always on the ANGLE home and asks for the zero; its answer
 *  stands 2s.  MAX/MIN's RESET asks for the reset; BACK goes home.  No
 *  target holds: a tap acts once. */
TEST_CASE(zero_and_reset_are_taps)
{
    static bs_t b;
    bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_EN);
    b.l.linked = false;
    bs_home(&b);
    CHECK_EQ(tap_on(&b, NB_A_ZERO), NRF_ACT_ZERO);
    nb_zero_done(&b.s, NAF_ZERO_TAKEN, b.now);
    CHECK_EQ(b.s.note, NB_N_ZERO_SET);
    (void)nb_tick(&b.s, b.now + NAF_MSG_MS);
    CHECK_EQ(b.s.note, NB_N_NONE);
    /* No touch needed, and none hides it: an hour on, still there. */
    nb_page(&b.s, &b.l, b.now + 3600000u, &s_p);
    CHECK(nui_find(&s_p, NB_A_ZERO) != NULL);
    CHECK(!shows_off(&b, NB_A_ZERO));
    /* Linked, the panel holds the zero: ZERO shows dim, a tap on it still
     * asks the node, which answers ZERO ON THE PANEL. */
    b.l.linked = true;
    CHECK(shows_off(&b, NB_A_ZERO));
    b.l.linked = false;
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
    CHECK_EQ(nb_tap(&b.s, NB_A_ZERO, false, b.now), NRF_ACT_NONE);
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
 * @brief A page's strip: BACK is a button of its own, the leftmost of the
 *        strip's row, at the bottom.
 * @param p the page
 * @return BACK's item, NULL when the page has none
 */
static const nui_item_t *strip_back(const nui_page_t *p)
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

/** @brief On the round 1.85 and the 1.69 the band is no target;
 *  every screen that goes back has BACK first on its strip, the bottom
 *  left, and it goes back. */
TEST_CASE(back_is_the_strips_first_button_on_both_frames)
{
    static bs_t b;
    static nui_page_t p;
    static const uint8_t k_geo[2] = { NUI_GEO_ROUND, NUI_GEO_RECT };
    for (unsigned g = 0u; g < 2u; ++g) {
        g_bs_geo = k_geo[g];
        const nui_frame_t *f = nui_frame(k_geo[g]);
        bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
        bs_setup(&b);
        bs_page(&b, &p);
        CHECK_EQ(p.it[0].kind, NUI_K_TAG);
        CHECK_EQ(p.it[0].act, 0u);
        const nui_item_t *bk = strip_back(&p);
        CHECK(bk != NULL && bk->r.w >= 56 && bk->r.h >= f->tap);
        CHECK(bk != NULL && bk->r.y == f->strip_y);
        CHECK(bk != NULL && strcmp(bk->text, "BACK") == 0);
        (void)bs_tap(&b, NB_A_TILE + NB_T_SENSOR);
        CHECK_EQ(b.s.scr, NB_LIST);
        bs_page(&b, &p);
        CHECK(strip_back(&p) != NULL);
        (void)bs_tap(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HUB);
        (void)bs_tap(&b, NB_A_TILE + NB_T_SCAN);
        bs_page(&b, &p);
        CHECK(strip_back(&p) != NULL);
        (void)bs_tap(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HUB);
        bs_page(&b, &p);
        (void)bs_tap(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HOME);
        bs_page(&b, &p);
        CHECK(nui_find(&p, NB_A_BACK) == NULL);
        (void)bs_tap(&b, NB_A_PEAKS);
        bs_page(&b, &p);
        CHECK(strip_back(&p) != NULL);
        CHECK(nui_find(&p, NB_A_RESET) != NULL);
        (void)bs_tap(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HOME);
        /* German: ZURÜCK. */
        bs_start(&b, RCNODE_ROLE_ANGLE, RCNODE_LANG_DE);
        bs_setup(&b);
        (void)bs_tap(&b, NB_A_TILE + NB_T_CAL);
        CHECK_EQ(b.s.scr, NB_CAL);
        bs_page(&b, &p);
        bk = strip_back(&p);
        CHECK(bk != NULL && strcmp(bk->text, "ZURÜCK") == 0);
        CHECK(nui_find(&p, NB_A_NEXT) != NULL);
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief The 1.69's stepper: SHUNT and LENGTH from the value in force,
 *  by their steps, held to their ranges; OK takes, BACK keeps. */
TEST_CASE(rect_steppers_step_inside_the_range)
{
    static bs_t b;
    static nui_page_t p;
    g_bs_geo = NUI_GEO_RECT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_SHUNT);
    CHECK_EQ(b.s.scr, NB_PAD);
    CHECK_STR_EQ(b.s.buf, "125");
    bs_page(&b, &p);
    const nui_item_t *k = nui_find(&p, NB_A_PLUS);
    CHECK(k != NULL && (k->flags & NUI_F_REPEAT) != 0u && k->r.w >= 62
          && k->r.h >= 62);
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
    (void)bs_tap(&b, NB_A_BACK);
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

/** @brief The 1.69's NAME: < > move the cursor, - + change the
 *  character under it through the keyboard's characters, at the end a new
 *  one; OK takes the name without the spaces at its ends. */
TEST_CASE(rect_name_takes_cursor_and_characters)
{
    static bs_t b;
    static nui_page_t p;
    g_bs_geo = NUI_GEO_RECT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_NAME);
    CHECK_EQ(b.s.scr, NB_KEYS);
    bs_type(&b, "F5B");
    bs_page(&b, &p);
    CHECK(nui_find(&p, NB_A_LEFT) != NULL);
    CHECK(nui_find(&p, NB_A_RIGHT) != NULL);
    CHECK(nui_find(&p, NB_A_BACK) != NULL);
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

/** @brief The 1.69's NAME field shows the whole name, the cursor's
 *  character in brackets, at every length and every cursor place, and no
 *  text is cut. */
TEST_CASE(rect_name_shows_every_length_and_cursor)
{
    static bs_t b;
    static nui_page_t p;
    static gfx_color_t fb[280 * 240];
    const char *full = "F5B-PACK_XT90-AB";   /* 16, RCNODE_UNAME_MAX */
    g_bs_geo = NUI_GEO_RECT;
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
            gfx_canvas_init(&c, fb, 280, 240, 0);
            (void)nui_clipped();
            nui_draw(&p, &c, 0u);
            CHECK_EQ(nui_clipped(), 0u);
        }
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief SHUNT's - never goes under 50uΩ, its + never over 10,000uΩ. */
TEST_CASE(rect_shunt_stays_in_its_range_at_both_ends)
{
    static bs_t b;
    g_bs_geo = NUI_GEO_RECT;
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

/** @brief Nothing on a node screen is a hidden tap zone: every target the
 *  state machine takes is drawn as a button, row, tile, choice or key, and
 *  a finger that moves is no tap and moves nothing. */
TEST_CASE(no_hidden_zone_no_hold_and_no_swipe)
{
    static bs_t b;
    static nui_page_t p;
    static const char *const k_scenes[] = {
        "boot", "meter", "angle", "extremes", "setup-hub", "setup-sensor",
        "setup-addr", "setup-shunt", "setup-name", "setup-scan",
        "setup-leave", "cal-step", "cal-result", "off-ask",
    };
    for (size_t i = 0u; i < sizeof k_scenes / sizeof k_scenes[0]; ++i) {
        CHECK_EQ(bs_scene(k_scenes[i], RCNODE_LANG_EN, &b), 0);
        bs_page(&b, &p);
        for (unsigned k = 0u; k < p.n; ++k) {
            const nui_item_t *it = &p.it[k];
            if (it->act == 0u) {
                continue;
            }
            const bool shown = it->kind == NUI_K_BTN || it->kind == NUI_K_ROW
                               || it->kind == NUI_K_OPT
                               || it->kind == NUI_K_TILE
                               || it->kind == NUI_K_KEY;
            if (!shown) {
                T_FAIL("%s: item %u (kind %u) takes a tap and is no control",
                       k_scenes[i], k, it->kind);
            }
            CHECK((it->flags & NUI_F_REPEAT) == 0u);
        }
    }
    /* A finger that goes down on a row and moves 70px is no tap, and the
     * list does not move: nothing in the event scrolls. */
    CHECK_EQ(bs_scene("setup-sensor", RCNODE_LANG_EN, &b), 0);
    bs_page(&b, &p);
    const nui_item_t *row = nui_find(&p, NB_A_ROW + 1u);
    CHECK(row != NULL);
    nui_touch_t t;
    nui_touch_init(&t);
    nui_ev_t ev;
    const int x = row->r.x + row->r.w / 2;
    const int y = row->r.y + row->r.h / 2;
    nui_touch_step(&t, &p, true, x, y, 1000u, &ev);
    for (int d = 5; d <= 70; d += 5) {
        nui_touch_step(&t, &p, true, x, y + d, 1000u + (uint32_t)d, &ev);
        CHECK_EQ(ev.tap, 0u);
    }
    nui_touch_step(&t, &p, false, x, y + 70, 1100u, &ev);
    CHECK_EQ(ev.tap, 0u);
    CHECK_EQ(b.s.top, 0);
    /* The same finger lifted where it went down is a tap on the row. */
    nui_touch_step(&t, &p, true, x, y, 2000u, &ev);
    nui_touch_step(&t, &p, false, x, y, 2020u, &ev);
    CHECK_EQ(ev.tap, NB_A_ROW + 1u);
    /* A long press is one tap on its release: no hold fires. */
    nui_touch_step(&t, &p, true, x, y, 3000u, &ev);
    unsigned taps = 0u;
    for (uint32_t k = 20u; k <= 6000u; k += 20u) {
        nui_touch_step(&t, &p, true, x, y, 3000u + k, &ev);
        taps += ev.tap != 0u ? 1u : 0u;
    }
    CHECK_EQ(taps, 0u);
    nui_touch_step(&t, &p, false, x, y, 9100u, &ev);
    CHECK_EQ(ev.tap, NB_A_ROW + 1u);
}

/** @brief BATTERY, the 1.69's: a tile of either role; the cell in mV, "--"
 *  without a reading; the line "CHARGE OVER USB-C"; open for longer than
 *  SETUP's idle time; BACK to the hub.  The round glass has no tile, and
 *  its action opens nothing there. */
TEST_CASE(battery_shows_the_cell_in_mv_on_the_169_alone)
{
    static bs_t b;
    static nui_page_t p;
    static const uint8_t k_role[2] = { RCNODE_ROLE_POWER, RCNODE_ROLE_ANGLE };
    for (unsigned r = 0u; r < 2u; ++r) {
        g_bs_geo = NUI_GEO_RECT;
        bs_start(&b, k_role[r], RCNODE_LANG_EN);
        bs_setup(&b);
        bs_page(&b, &p);
        CHECK(nui_find(&p, NB_A_TILE + NB_T_BATT) != NULL);
        CHECK(!nb_on_batt(&b.s));
        (void)bs_tap(&b, NB_A_TILE + NB_T_BATT);
        CHECK(nb_on_batt(&b.s));
        b.l.cell_mv = 3987u;
        bs_page(&b, &p);
        bool val = false;
        bool usb = false;
        for (unsigned i = 0u; i < p.n; ++i) {
            val = val || (strcmp(p.it[i].val, "3987") == 0
                          && strcmp(p.it[i].unit, "mV") == 0);
            usb = usb || strcmp(p.it[i].text, "CHARGE OVER USB-C") == 0;
            CHECK(strstr(p.it[i].text, "2000mAh") == NULL);
        }
        CHECK(val && usb);
        b.l.cell_mv = 0xFFFFu;   /* NCORE_BAT_ERR */
        bs_page(&b, &p);
        for (unsigned i = 0u; i < p.n; ++i) {
            CHECK(strcmp(p.it[i].val, "65535") != 0);
        }
        CHECK_EQ(nb_tick(&b.s, b.now + 10u * NB_IDLE_MS), NRF_ACT_NONE);
        CHECK(nb_on_batt(&b.s));
        (void)bs_tap(&b, NB_A_BACK);
        CHECK_EQ(b.s.scr, NB_HUB);
        g_bs_geo = NUI_GEO_ROUND;
        bs_start(&b, k_role[r], RCNODE_LANG_EN);
        bs_setup(&b);
        bs_page(&b, &p);
        CHECK(nui_find(&p, NB_A_TILE + NB_T_BATT) == NULL);
        (void)nb_tap(&b.s, NB_A_TILE + NB_T_BATT, false, b.now);
        CHECK_EQ(b.s.scr, NB_HUB);
    }
    CHECK(!nb_on_batt(NULL));
}

/** @brief BOARD on both glasses: XT90 writes shunt, factor and direction, the
 *  rows and the changes show them, OWN VALUES changes nothing, SAVE hands them
 *  over. */
TEST_CASE(the_board_sets_three_values_with_one_pick)
{
    static bs_t b;
    static const uint8_t k_geo[2] = { NUI_GEO_ROUND, NUI_GEO_RECT };
    for (unsigned g = 0u; g < 2u; ++g) {
        g_bs_geo = k_geo[g];
        char v[NUI_TXT];
        bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
        bs_setup(&b);
        nb_row_value(&b.s, RCNODE_LANG_EN, NRF_ROW_BOARD, v, sizeof v);
        CHECK_STR_EQ(v, "OWN VALUES");        /* 125uOhm is no board's */
        bs_row(&b, NRF_ROW_BOARD);
        CHECK_EQ(b.s.scr, NB_PICK);
        CHECK_EQ(nb_opt_now(&b.s, NRF_ROW_BOARD), INA228_BOARD_OWN);
        (void)bs_tap(&b, NB_A_OPT + INA228_BOARD_XT90);
        CHECK_EQ(b.s.scr, NB_LIST);
        CHECK_EQ(b.s.edit.shunt, 500u);
        CHECK_EQ(b.s.edit.factor, 4030u);
        CHECK(b.s.edit.reversed);
        nb_row_value(&b.s, RCNODE_LANG_EN, NRF_ROW_BOARD, v, sizeof v);
        CHECK_STR_EQ(v, "XT90");
        nb_row_value(&b.s, RCNODE_LANG_DE, NRF_ROW_DIR, v, sizeof v);
        CHECK_STR_EQ(v, "UMGEKEHRT");
        nb_row_value(&b.s, RCNODE_LANG_EN, NRF_ROW_FACTOR, v, sizeof v);
        CHECK_STR_EQ(v, "4.030");
        uint8_t rows[NRF_ROW_N];
        CHECK_EQ(nb_changed(&b.s, rows), 4u);
        CHECK_EQ(rows[0], NRF_ROW_BOARD);
        (void)bs_tap(&b, NB_A_BACK);
        bs_row(&b, NRF_ROW_BOARD);
        (void)bs_tap(&b, NB_A_OPT + INA228_BOARD_OWN);
        CHECK_EQ(b.s.edit.factor, 4030u);
        (void)bs_tap(&b, NB_A_BACK);
        bs_row(&b, NRF_ROW_DIR);
        CHECK_EQ(nb_opt_now(&b.s, NRF_ROW_DIR), 1u);
        (void)bs_tap(&b, NB_A_OPT);
        CHECK(!b.s.edit.reversed);
        nb_row_value(&b.s, RCNODE_LANG_DE, NRF_ROW_BOARD, v, sizeof v);
        CHECK_STR_EQ(v, "EIGENE WERTE");
        CHECK_EQ(bs_tap(&b, NB_A_SAVE), NRF_ACT_SAVE);
        CHECK_EQ(b.s.vals.factor, 4030u);
        /* A factor that cannot be read: said on the row and on no board. */
        b.s.edit.factor = NST_FACTOR_UNREAD;
        nb_row_value(&b.s, RCNODE_LANG_EN, NRF_ROW_FACTOR, v, sizeof v);
        CHECK_STR_EQ(v, "NOT READABLE");
        nb_row_value(&b.s, RCNODE_LANG_EN, NRF_ROW_BOARD, v, sizeof v);
        CHECK_STR_EQ(v, "NOT READABLE");
    }
    g_bs_geo = NUI_GEO_ROUND;
}

/** @brief VOLTAGE FACTOR: typed on the round glass with the point three
 *  digits from the right, stepped by 0.010 on the 1.69, 1.000 to 10.000. */
TEST_CASE(the_factor_is_typed_or_stepped_inside_its_range)
{
    static bs_t b;
    char v[NUI_TXT];
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    bs_row(&b, NRF_ROW_FACTOR);
    CHECK_EQ(b.s.scr, NB_PAD);
    nb_pad_text(&b.s, v, sizeof v);
    CHECK_STR_EQ(v, "");
    nb_pad_range(RCNODE_LANG_EN, NRF_ROW_FACTOR, v, sizeof v);
    CHECK(strstr(v, "1.000") != NULL && strstr(v, "10.000") != NULL);
    static const char *const k_no[] = { "999", "10001", "0" };
    for (unsigned i = 0u; i < 3u; ++i) {
        bs_type(&b, k_no[i]);
        (void)bs_tap(&b, NB_A_OK);
        CHECK(b.s.bad);
        (void)bs_tap(&b, NB_A_CLR);
    }
    bs_type(&b, "4030");
    nb_pad_text(&b.s, v, sizeof v);
    CHECK_STR_EQ(v, "4.030");
    (void)bs_tap(&b, NB_A_OK);
    CHECK_EQ(b.s.scr, NB_LIST);
    CHECK_EQ(b.s.edit.factor, 4030u);
    CHECK_EQ(b.s.edit.shunt, 125u);
    g_bs_geo = NUI_GEO_RECT;
    bs_start(&b, RCNODE_ROLE_POWER, RCNODE_LANG_EN);
    bs_setup(&b);
    b.s.edit.factor = NST_FACTOR_UNREAD;
    bs_row(&b, NRF_ROW_FACTOR);
    CHECK_STR_EQ(b.s.buf, "1000");            /* unreadable: from 1.000 */
    (void)bs_tap(&b, NB_A_MINUS);
    CHECK_STR_EQ(b.s.buf, "1000");
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "1010");
    snprintf(b.s.buf, sizeof b.s.buf, "%u", 9995u);
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "10000");
    (void)bs_tap(&b, NB_A_PLUS);
    CHECK_STR_EQ(b.s.buf, "10000");
    (void)bs_tap(&b, NB_A_OK);
    CHECK_EQ(b.s.edit.factor, 10000u);
    g_bs_geo = NUI_GEO_ROUND;
}

int main(void)
{
    RUN(boot_goes_home_at_10s_and_a_link_changes_nothing);
    RUN(setup_opens_from_the_boot_button_alone);
    RUN(an_open_setup_stays_open_when_a_panel_connects);
    RUN(no_hidden_zone_no_hold_and_no_swipe);
    RUN(every_setting_opens_and_goes_back);
    RUN(a_popup_takes_its_choice_and_back_keeps);
    RUN(the_keypad_takes_a_value_in_range);
    RUN(the_keyboard_types_a_name);
    RUN(save_stores_and_reads_saved);
    RUN(leaving_with_changes_asks);
    RUN(idle_leaves_setup_and_a_link_does_not);
    RUN(calibrate_steps_on_and_back_ends_it);
    RUN(zero_and_reset_are_taps);
    RUN(the_power_popup_offers_off_and_keep_on);
    RUN(back_is_the_strips_first_button_on_both_frames);
    RUN(rect_steppers_step_inside_the_range);
    RUN(rect_name_takes_cursor_and_characters);
    RUN(rect_name_shows_every_length_and_cursor);
    RUN(rect_shunt_stays_in_its_range_at_both_ends);
    RUN(battery_shows_the_cell_in_mv_on_the_169_alone);
    RUN(the_board_sets_three_values_with_one_pick);
    RUN(the_factor_is_typed_or_stepped_inside_its_range);
    return test_summary("node_bui_nav");
}
