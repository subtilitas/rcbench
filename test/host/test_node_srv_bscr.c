/**
 * @file
 * @brief The servo node's BOND screen
 *         (firmware/node/main/servo_screen/node_srv_bscr.c) and the bond on the
 *         band and the ARM card (node_srv_draw.c, node_srv_touch.c).
 *
 * The failures this is about: a pairing window, a deletion of every bond
 * or an APP MODE switch on a tap in place of the 2s hold; NO that waits for
 * the release; the comparison left by a tap on the title; an unbonded
 * central's link or ARM card that reads like the panel's; a BOND screen
 * that hides the local OFF while the rail or a port is on.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <string.h>

#include "gfx.h"
#include "node_srv_bscr.h"
#include "node_srv_draw.h"
#include "node_srv_touch.h"
#include "node_srv_view.h"

/** @brief The BOND screen's model: bonded panel, APP MODE on. */
static nss_model_t bond_model(void)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.hold_k = -1;
    m.ui.page = NSS_PG_BOND;
    m.bond.bonds = 1u;
    m.bond.link = NODE_BOND_LINK_BONDED;
    m.bond.app_mode = true;
    return m;
}

/** @brief The center of a button.  @param r Its box.  @param x, y Receive it. */
static void mid(gfx_rect_t r, int *x, int *y)
{
    *x = r.x + r.w / 2;
    *y = r.y + r.h / 2;
}

TEST_CASE(each_button_is_a_2s_hold_and_a_tap_does_nothing)
{
    nss_model_t m = bond_model();
    static const struct { int b; uint8_t hold; nss_act_t act; } k[] = {
        { NBS_B_PAIR, NSS_HOLD_B_PAIR, NSS_ACT_BOND_PAIR },
        { NBS_B_FORGET, NSS_HOLD_B_FORGET, NSS_ACT_BOND_FORGET },
        { NBS_B_APP, NSS_HOLD_B_APP, NSS_ACT_BOND_APP },
    };
    int k_out = -1;
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        int x, y;
        mid(nbs_btn_rect(&m, k[i].b), &x, &y);
        CHECK_EQ(nss_hold_on(&m, x, y), k[i].hold);
        nss_press_capture(&m, x, y);
        CHECK_EQ(nss_act(&m, NSS_EV_PRESS, x, y, &k_out), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, x, y, &k_out), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_HOLD, x, y, &k_out), k[i].act);
    }
    /* Off every button: no hold, and no peak reset on this screen. */
    CHECK_EQ(nss_hold_on(&m, 160, 120), NSS_HOLD_NONE);
    nss_press_capture(&m, 160, 120);
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, 160, 120, &k_out), NSS_ACT_NONE);
    CHECK_EQ(nbs_btn_rect(&m, NBS_B_COUNT).w, 0);
    CHECK_EQ(nbs_btn_rect(&m, -1).w, 0);
}

TEST_CASE(the_comparison_has_same_number_held_and_no_on_the_press)
{
    nss_model_t m = bond_model();
    m.bond.st = NBD_P_COMPARE;
    m.bond.num = 123456u;
    int x, y, k = -1;
    mid(nbs_btn_rect(&m, NBS_B_PAIR), &x, &y);
    CHECK_EQ(nss_hold_on(&m, x, y), NSS_HOLD_B_SAME);
    nss_press_capture(&m, x, y);
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, x, y, &k), NSS_ACT_BOND_SAME);
    mid(nbs_btn_rect(&m, NBS_B_FORGET), &x, &y);
    CHECK_EQ(nss_hold_on(&m, x, y), NSS_HOLD_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, x, y, &k), NSS_ACT_BOND_NO);
    CHECK_EQ(nbs_btn_rect(&m, NBS_B_APP).w, 0);
    /* No way back off the number, and no other hold. */
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 40, 214, &k), NSS_ACT_NONE);
    m.hold_on = NSS_HOLD_B_PAIR;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, x, y, &k), NSS_ACT_NONE);
    m.bond.st = NBD_P_WAIT;
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 40, 214, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, x, y, &k), NSS_ACT_NONE);
    mid(nbs_btn_rect(&m, NBS_B_PAIR), &x, &y);
    CHECK_EQ(nss_hold_on(&m, x, y), NSS_HOLD_NONE);
    /* A SAME hold captured before the comparison ended: nothing. */
    m.hold_on = NSS_HOLD_B_SAME;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, x, y, &k), NSS_ACT_NONE);
}

TEST_CASE(back_is_the_foot_button_and_the_title_is_no_target)
{
    nss_model_t m = bond_model();
    int k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 20, 214, &k), NSS_ACT_GO);
    CHECK_EQ(k, NSS_PG_MENU);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 20, 5, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 120, 5, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, 40, NSS_BAND_H + 10, &k), NSS_ACT_NONE);
    /* ALL OFF keeps its press. */
    m.rail_asked = true;
    const gfx_rect_t off = nbs_off_rect(&m);
    CHECK(off.w > 0);
    CHECK_EQ(nss_act(&m, NSS_EV_TAP, off.x + 2, off.y + 2, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, off.x + 2, off.y + 2, &k), NSS_ACT_ALL_OFF);
    m.rail_asked = false;
    /* The ARM card covers the BOND screen: its hold is its button. */
    m.ask = true;
    const gfx_rect_t b = nss_ask_hold_rect();
    CHECK_EQ(nss_hold_on(&m, b.x + 10, b.y + 10), NSS_HOLD_ASK);
    CHECK_EQ(nss_hold_on(&m, 40, 60), NSS_HOLD_NONE);
}

/* The rail or a port on: ALL OFF on the press in every pairing state,
 * the comparison and its wait included, and never a hold. */
TEST_CASE(all_off_acts_on_the_press_in_every_pairing_state)
{
    static const uint8_t k_st[] = { NBD_P_CLOSED, NBD_P_OPEN, NBD_P_WAIT, NBD_P_COMPARE,
                                    NBD_P_PAIRED, NBD_P_FAILED, NBD_P_FULL };
    for (int on = 0; on < 2; ++on) {
        for (size_t i = 0; i < sizeof k_st; ++i) {
            nss_model_t m = bond_model();
            m.bond.st = k_st[i];
            m.rail_asked = on == 0;
            m.ports_on = on == 1;
            const gfx_rect_t r = nbs_off_rect(&m);
            CHECK(r.w > 0);
            int x, y, k = -1;
            mid(r, &x, &y);
            CHECK_EQ(nss_hold_on(&m, x, y), NSS_HOLD_NONE);
            CHECK_EQ(nss_act(&m, NSS_EV_PRESS, x, y, &k), NSS_ACT_ALL_OFF);
            /* Clear of the buttons and the state's text. */
            for (int b = 0; b < NBS_B_COUNT; ++b) {
                const gfx_rect_t br = nbs_btn_rect(&m, b);
                CHECK(br.w == 0 || br.y + br.h + 2 * NSS_ZONE_PAD <= r.y);
            }
        }
    }
    /* Nothing on: no box, and the press there does nothing. */
    nss_model_t m = bond_model();
    CHECK_EQ(nbs_off_rect(&m).w, 0);
    int k = -1;
    CHECK_EQ(nss_act(&m, NSS_EV_PRESS, 264, 46, &k), NSS_ACT_NONE);
}

/** @brief A frame to draw into. */
static gfx_color_t s_fb[NSS_W * NSS_H];

/**
 * @brief Draw @p m and count the pixels of @p col in @p r.
 * @param m The model.  @param r The box.  @param col The colour.
 * @return The count.
 */
static unsigned count_in(const nss_model_t *m, gfx_rect_t r, gfx_color_t col)
{
    static nss_trace_t t;
    gfx_canvas_t c;
    nss_view_t v;
    memset(s_fb, 0, sizeof s_fb);
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&v);
    (void)nss_render(&v, &c, m, &t);
    unsigned n = 0u;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += s_fb[y * NSS_W + x] == col ? 1u : 0u;
        }
    }
    return n;
}

TEST_CASE(every_state_draws_and_a_change_redraws)
{
    static const uint8_t k_st[] = {
        NBD_P_CLOSED, NBD_P_OPEN, NBD_P_COMPARE, NBD_P_WAIT,
        NBD_P_PAIRED, NBD_P_FAILED, NBD_P_FULL,
    };
    const gfx_rect_t area = gfx_rect_make(4, 78, NSS_W - 8, 52);
    const gfx_color_t text = GFX_WHITE;
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    const gfx_color_t green = GFX_RGB(25, 230, 140);
    const gfx_color_t red = GFX_RGB(255, 45, 85);
    nss_model_t m = bond_model();
    uint32_t sums[sizeof k_st];
    for (size_t i = 0; i < sizeof k_st; ++i) {
        m.bond.st = k_st[i];
        m.bond.num = 123456u;
        m.bond.secs = 21u;
        sums[i] = nbs_sum(&m);
        const unsigned lit = count_in(&m, area, text) + count_in(&m, area, amber)
                             + count_in(&m, area, green) + count_in(&m, area, red);
        if (k_st[i] == NBD_P_CLOSED) {
            CHECK_EQ(count_in(&m, area, amber) + count_in(&m, area, green), 0u);
        } else {
            CHECK(lit > 0u);
        }
        for (size_t j = 0; j < i; ++j) {
            CHECK(sums[j] != sums[i]);
        }
    }
    m.bond.st = NBD_P_CLOSED;
    const uint32_t s0 = nbs_sum(&m);
    m.bond.app_mode = false;
    CHECK(nbs_sum(&m) != s0);
    m.bond.link = NODE_BOND_LINK_OPEN;
    m.hold_on = NSS_HOLD_B_APP;
    m.hold_pm = 500u;
    CHECK(count_in(&m, nbs_btn_rect(&m, NBS_B_APP), amber) > 0u);
    m.bond.link = NODE_BOND_LINK_NONE;
    CHECK(count_in(&m, gfx_rect_make(0, 22, NSS_W, 56), text) > 0u);
}

TEST_CASE(the_app_mode_button_names_its_action_and_the_row_names_the_state)
{
    nss_model_t m = bond_model();
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    const gfx_color_t green = GFX_RGB(25, 230, 140);
    const gfx_rect_t row = gfx_rect_make(120, 62, NSS_W - 120, 18);
    const gfx_rect_t btn = nbs_btn_rect(&m, NBS_B_APP);
    CHECK_EQ(btn.w, 140);
    CHECK(btn.x + btn.w <= NSS_W);
    /* The three buttons do not overlap and stay on the screen. */
    for (int b = 0; b < (int)NBS_B_APP; ++b) {
        const gfx_rect_t r = nbs_btn_rect(&m, b);
        CHECK(r.x + r.w < nbs_btn_rect(&m, b + 1).x);
    }
    /* Each word is an action and fits the button at the small font. */
    const struct { int id; const char *en; const char *de; } k_w[] = {
        { NSS_T_B_SW_OFF, "SWITCH APP MODE OFF", "APP MODE AUSSCHALTEN" },
        { NSS_T_B_SW_ON, "SWITCH APP MODE ON", "APP MODE EINSCHALTEN" },
    };
    for (size_t i = 0; i < sizeof k_w / sizeof k_w[0]; ++i) {
        CHECK_STR_EQ(nss_text(k_w[i].id, RCNODE_LANG_EN), k_w[i].en);
        CHECK_STR_EQ(nss_text(k_w[i].id, RCNODE_LANG_DE), k_w[i].de);
        CHECK(gfx_text_width(&gfx_font_6x12, k_w[i].en, 1) <= btn.w - 6);
        CHECK(gfx_text_width(&gfx_font_6x12, k_w[i].de, 1) <= btn.w - 6);
    }
    /* ON in green and OFF in amber on the row, whatever the button says. */
    m.bond.app_mode = true;
    CHECK(count_in(&m, row, green) > 0u);
    CHECK_EQ(count_in(&m, row, amber), 0u);
    m.bond.app_mode = false;
    CHECK(count_in(&m, row, amber) > 0u);
    CHECK_EQ(count_in(&m, row, green), 0u);
}

/* APP MODE on lets a paired panel start alone: the screen says so, and only
 * where the node takes it. */
TEST_CASE(the_screen_says_what_app_mode_lets_a_paired_panel_do)
{
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    const gfx_rect_t line = gfx_rect_make(0, 90, NSS_W, 24);
    nss_model_t m = bond_model();
    m.bond.st = NBD_P_CLOSED;
    for (uint8_t l = 0u; l < 2u; ++l) {
        m.lang = l;
        m.board = 4u;
        m.io_major = 4u;
        m.io_minor = 44u;
        m.bond.app_mode = true;
        CHECK(count_in(&m, line, amber) > 0u);
        CHECK(gfx_text_width(&gfx_font_6x12, nss_text(NSS_T_B_FREE, l), 1) <= NSS_W - 8);
        const uint32_t with = nbs_sum(&m);
        m.io_minor = 43u;
        CHECK_EQ(count_in(&m, line, amber), 0u);
        CHECK(nbs_sum(&m) != with);
        m.io_minor = 44u;
        m.board = 3u;
        CHECK_EQ(count_in(&m, line, amber), 0u);
        m.board = 4u;
        m.bond.app_mode = false;
        CHECK_EQ(count_in(&m, line, amber), 0u);
    }
}

/* The node runs in a mode it has not stored, or could not read: the row is red
 * in every state, and the line says what a restart does. */
TEST_CASE(an_app_mode_not_stored_or_not_read_is_on_the_screen)
{
    const gfx_color_t red = GFX_RGB(255, 45, 85);
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    const gfx_rect_t row = gfx_rect_make(120, 62, NSS_W - 120, 18);
    const gfx_rect_t line = gfx_rect_make(0, 90, NSS_W, 24);
    const int k_id[] = { NSS_T_B_APP_UNREAD, NSS_T_B_APP_UNSAVED };
    for (uint8_t l = 0u; l < 2u; ++l) {
        nss_model_t m = bond_model();
        m.lang = l;
        m.board = 4u;
        m.io_major = 4u;
        m.io_minor = 44u;
        m.bond.st = NBD_P_CLOSED;
        m.bond.app_mode = true;             /* the line it goes before */
        CHECK_EQ(count_in(&m, row, red) + count_in(&m, line, red), 0u);
        const uint32_t kept = nbs_sum(&m);
        for (int n = NBD_APP_UNREAD; n <= NBD_APP_UNSAVED; ++n) {
            m.bond.app_note = (uint8_t)n;
            CHECK(nbs_sum(&m) != kept);
            CHECK(count_in(&m, row, red) > 0u);
            CHECK(count_in(&m, line, red) > 0u);
            CHECK_EQ(count_in(&m, line, amber), 0u);
            CHECK(gfx_text_width(&gfx_font_6x12, nss_text(k_id[n - 1], l), 1)
                  <= NSS_W - 8);
            m.bond.st = NBD_P_OPEN;
            CHECK(count_in(&m, row, red) > 0u);
            m.bond.st = NBD_P_CLOSED;
        }
        CHECK(strcmp(nss_text(k_id[0], l), nss_text(k_id[1], l)) != 0);
    }
}

TEST_CASE(every_bond_control_is_a_finger_tall_and_the_zones_stay_apart)
{
    nss_model_t m = bond_model();
    m.rail_asked = true;
    for (int cmp = 0; cmp < 2; ++cmp) {
        m.bond.st = cmp ? NBD_P_COMPARE : NBD_P_CLOSED;
        gfx_rect_t r[NBS_B_COUNT + 2];
        int n = 0;
        for (int b = 0; b < NBS_B_COUNT; ++b) {
            if (nbs_btn_rect(&m, b).w > 0) {
                r[n++] = nbs_btn_rect(&m, b);
            }
        }
        r[n++] = nbs_off_rect(&m);
        r[n++] = nss_back_rect();
        for (int i = 0; i < n; ++i) {
            CHECK(r[i].h >= NSS_TAP_MIN);
            CHECK(r[i].w >= NSS_TAP_MIN);
            CHECK(r[i].y + r[i].h <= NSS_H);
            for (int j = 0; j < i; ++j) {
                /* The touch zones (the box and 4px around it) never meet. */
                CHECK(r[i].x + r[i].w + 2 * NSS_ZONE_PAD <= r[j].x
                      || r[j].x + r[j].w + 2 * NSS_ZONE_PAD <= r[i].x
                      || r[i].y + r[i].h + 2 * NSS_ZONE_PAD <= r[j].y
                      || r[j].y + r[j].h + 2 * NSS_ZONE_PAD <= r[i].y);
            }
        }
    }
}

TEST_CASE(all_off_draws_while_the_rail_is_on)
{
    nss_model_t m = bond_model();
    m.bond.st = NBD_P_COMPARE;
    const gfx_rect_t r = gfx_rect_make(216, 188, 96, 48);
    const gfx_color_t red = GFX_RGB(255, 45, 85);
    const unsigned off = count_in(&m, r, red);
    m.rail_asked = true;
    CHECK(count_in(&m, r, red) > off);
}

TEST_CASE(the_band_names_a_link_without_a_bond_in_amber)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.link = NSS_LINK_LINKED;
    const gfx_rect_t word = gfx_rect_make(NSS_LINK_X, 0, NSS_PILL_X - NSS_LINK_X, NSS_BAND_H);
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    const gfx_color_t text = GFX_RGB(242, 246, 250);
    m.bond.link = NODE_BOND_LINK_OPEN;
    CHECK(count_in(&m, word, amber) > 0u);
    m.bond.link = NODE_BOND_LINK_BONDED;
    CHECK_EQ(count_in(&m, word, amber), 0u);
    CHECK(count_in(&m, word, text) > 0u);
    CHECK_STR_EQ(nss_text(NSS_T_APP_LINK, RCNODE_LANG_EN), "APP LINK");
    CHECK_STR_EQ(nss_text(NSS_T_BONDED, RCNODE_LANG_DE), "BONDED");
}

TEST_CASE(the_arm_card_names_an_unbonded_central_in_amber)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.ask = true;
    m.ask_roles = 0xFFFFu;
    const gfx_rect_t line = gfx_rect_make(NSS_GX, NSS_GY + 44, NSS_GW, 14);
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    const gfx_color_t green = GFX_RGB(25, 230, 140);
    CHECK(count_in(&m, line, amber) > 0u);
    CHECK_EQ(count_in(&m, line, green), 0u);
    m.ask_bonded = true;
    CHECK(count_in(&m, line, green) > 0u);
    CHECK_EQ(count_in(&m, line, amber), 0u);
}

int main(void)
{
    RUN(each_button_is_a_2s_hold_and_a_tap_does_nothing);
    RUN(the_comparison_has_same_number_held_and_no_on_the_press);
    RUN(back_is_the_foot_button_and_the_title_is_no_target);
    RUN(all_off_acts_on_the_press_in_every_pairing_state);
    RUN(every_state_draws_and_a_change_redraws);
    RUN(the_app_mode_button_names_its_action_and_the_row_names_the_state);
    RUN(the_screen_says_what_app_mode_lets_a_paired_panel_do);
    RUN(an_app_mode_not_stored_or_not_read_is_on_the_screen);
    RUN(every_bond_control_is_a_finger_tall_and_the_zones_stay_apart);
    RUN(all_off_draws_while_the_rail_is_on);
    RUN(the_band_names_a_link_without_a_bond_in_amber);
    RUN(the_arm_card_names_an_unbonded_central_in_amber);
    return test_summary("node_srv_bscr");
}
