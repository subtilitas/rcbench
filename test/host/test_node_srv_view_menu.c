/**
 * @file
 * @brief The servo node's boot splash and the pages that follow it
 *        (firmware/node/main/servo_screen/node_srv_spl.c, node_ui.c): the 10s timer,
 *        what ends it, the MENU button, an open page staying open while a
 *        central connects, and the splash's drawing.
 *
 * The failures this is about: a splash that ends with a panel linking and
 * makes BOND unreachable, a splash that ends at boot because the rail
 * reads as asked while the IOmcu's pages wait, a MENU button off its place
 * or size, and a bar that redraws the whole screen.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "gfx.h"
#include "link_pages_power.h"
#include "node_srv_draw.h"
#include "node_srv_poll.h"
#include "node_srv_spl.h"
#include "node_srv_touch.h"
#include "node_srv_view.h"
#include "rcnode.h"

/** @brief A canvas for the drawing test. */
static gfx_color_t s_fb[NSS_W * NSS_H];

TEST_CASE(the_splash_lasts_10s_with_a_menu_button_of_200_by_52)
{
    nss_model_t m = { .view = -1 };
    m.data = NSS_DATA_OK;
    nspl_start(&m, 5000u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    const gfx_rect_t b = nspl_btn_rect();
    CHECK_EQ(b.x, 60);
    CHECK_EQ(b.y, 164);
    CHECK_EQ(b.w, 200);
    CHECK_EQ(b.h, 52);
    CHECK_EQ(m.ui.splash_w, NSS_W);
    /* The bar shortens with the time; the page stays until 10s. */
    CHECK(!nspl_step(&m, 5000u));
    CHECK(nspl_step(&m, 7500u));
    CHECK_EQ(m.ui.splash_w, 240);
    CHECK(!nspl_step(&m, 7500u));                 /* the same px */
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nspl_step(&m, 14999u));
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nspl_step(&m, 15000u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
    CHECK(!nspl_step(&m, 16000u));                /* off the splash: nothing */
    /* A clock that wraps inside the 10s does not end it early. */
    nspl_start(&m, 0xFFFFF000u);
    CHECK(nspl_step(&m, 0xFFFFF800u));
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nspl_step(&m, 0xFFFFF000u + 4000u));
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    CHECK(nspl_step(&m, 0xFFFFF000u + 10000u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
}

TEST_CASE(a_panel_linking_does_not_end_the_splash_but_a_live_output_does)
{
    nss_model_t m = { .view = -1 };
    nspl_start(&m, 0u);
    m.link = NSS_LINK_LINKED;
    (void)nspl_step(&m, 1000u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    /* While POWER is unread, rail_asked reads true: no end. */
    m.rail_asked = true;
    (void)nspl_step(&m, 2000u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    /* POWER read and live: the overview, with RAIL OFF at hand. */
    m.power_live = true;
    CHECK(nspl_step(&m, 3000u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
}

/** @brief A view that waits for a page besides POWER, POWER read with @p power.
 *  @param v Receives it.  @param rail POWER's RAIL.  @param ports POWER's PORT_ON. */
static void power_only(node_srv_view_t *v, uint16_t rail, uint16_t ports)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->need_rows = (1u << NODE_SRV_ROW_POWER) | (1u << NODE_SRV_ROW_STATUS);
    v->read_rows = 1u << NODE_SRV_ROW_POWER;
    v->power[LINK_PW_RAIL] = rail;
    v->power[LINK_PW_PORT_ON] = ports;
}

TEST_CASE(power_read_and_live_ends_the_splash_while_another_page_is_unread)
{
    nss_trace_t t;
    nss_trace_init(&t);
    static node_srv_view_t v;
    nss_model_t m = { .view = -1 };
    /* The rail on, one other page unread: the model waits, POWER is live. */
    power_only(&v, 1u, 0u);
    nspl_start(&m, 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);
    CHECK(m.power_live);
    CHECK(nspl_step(&m, 100u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
    /* A port on, the rail off. */
    power_only(&v, 0u, 0x0004u);
    nspl_start(&m, 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.data, NSS_DATA_WAIT);
    CHECK(m.power_live);
    CHECK(nspl_step(&m, 100u));
    CHECK_EQ(m.ui.page, NSS_PG_MAIN);
    /* POWER read and everything off: the splash stays. */
    power_only(&v, 0u, 0u);
    nspl_start(&m, 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(!m.power_live);
    (void)nspl_step(&m, 100u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
    /* POWER unread: RAIL OFF is offered conservatively, the splash stays. */
    power_only(&v, 1u, 0x0004u);
    v.read_rows = 0u;
    nspl_start(&m, 0u);
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(m.rail_asked);
    CHECK(!m.power_live);
    (void)nspl_step(&m, 100u);
    CHECK_EQ(m.ui.page, NSS_PG_SPLASH);
}

TEST_CASE(a_tap_on_the_splash_button_opens_menu_with_or_without_a_link)
{
    for (int linked = 0; linked < 2; ++linked) {
        nss_model_t m = { .view = -1 };
        m.link = linked ? NSS_LINK_LINKED : NSS_LINK_STANDALONE;
        nspl_start(&m, 0u);
        const gfx_rect_t b = nspl_btn_rect();
        int k = -1;
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, b.x + b.w / 2, b.y + b.h / 2, &k), NSS_ACT_GO);
        CHECK_EQ(k, NSS_PG_MENU);
        /* Only a tap: not the press, a hold, a drag or a tap beside it. */
        CHECK_EQ(nss_act(&m, NSS_EV_PRESS, b.x + 5, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_HOLD, b.x + 5, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_DRAG, b.x + 5, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, b.x - NSS_ZONE_PAD - 1, b.y + 5, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_act(&m, NSS_EV_TAP, 10, 10, &k), NSS_ACT_NONE);
        CHECK_EQ(nss_hold_on(&m, b.x + 5, b.y + 5), NSS_HOLD_NONE);
    }
}

TEST_CASE(an_open_menu_stays_open_while_a_central_links_or_leaves)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    nss_model_t m = { .view = -1 };
    memset(&v, 0, sizeof v);
    m.ui.page = NSS_PG_BOND;
    v.pol.panel = NODE_SRV_STANDALONE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ui.page, NSS_PG_BOND);
    v.pol.panel = NODE_SRV_LINKED;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ui.page, NSS_PG_BOND);
    v.pol.panel = NODE_SRV_PANEL_LOST;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.ui.page, NSS_PG_BOND);
}

TEST_CASE(the_splash_draws_whole_then_only_its_bar_and_names_the_role)
{
    nss_trace_t t;
    nss_trace_init(&t);
    nss_model_t m = { .view = -1 };
    (void)snprintf(m.ui.name, sizeof m.ui.name, "rcbench-srv-1A2B");
    (void)snprintf(m.ui.fw, sizeof m.ui.fw, "0.24.1-rc4");
    gfx_canvas_t c;
    nss_view_t d;
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    nspl_start(&m, 0u);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
    /* The bar alone moves; the button does not. */
    const gfx_rect_t b = nspl_btn_rect();
    const gfx_color_t face = s_fb[(b.y + 3) * NSS_W + b.x + 3];
    const gfx_color_t bar = s_fb[(NUI_BAR_Y + 2) * NSS_W + NSS_W - 3];
    CHECK(nspl_step(&m, 1000u));
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    CHECK(s_fb[(NUI_BAR_Y + 2) * NSS_W + NSS_W - 3] != bar);
    CHECK_EQ(s_fb[(b.y + 3) * NSS_W + b.x + 3], face);
    /* The role and the button word, both languages. */
    CHECK_STR_EQ(nss_text(NSS_T_ROLE, RCNODE_LANG_EN), "SERVO NODE");
    CHECK_STR_EQ(nss_text(NSS_T_ROLE, RCNODE_LANG_DE), "SERVO MODUL");
    CHECK_STR_EQ(nss_text(NSS_T_MENU, RCNODE_LANG_DE), "MENÜ");
    CHECK_STR_EQ(nss_text(NSS_T_BACK, RCNODE_LANG_DE), "ZURÜCK");
    /* The splash ends: the overview draws whole. */
    m.ui.page = NSS_PG_MAIN;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 3);
    /* The ARM card covers the splash and the splash comes back under it. */
    nspl_start(&m, 0u);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
    m.ask = true;
    CHECK(nss_render(&d, &c, &m, &t) >= 2);
    m.ask = false;
    CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
}

TEST_CASE(the_screen_of_an_image_without_its_gate_fits)
{
    static const int ids[] = { NSS_T_BAD_FW, NSS_T_BAD_OFF, NSS_T_BAD_FLASH };
    gfx_canvas_t c;
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    for (uint8_t lang = RCNODE_LANG_EN; lang <= RCNODE_LANG_DE; ++lang) {
        int warn = 0;
        for (size_t k = 0; k < sizeof ids / sizeof ids[0]; ++k) {
            CHECK(gfx_text_width(&gfx_font_10x20, nss_text(ids[k], lang), 1) <= NSS_W);
        }
        nspl_draw_refused(&c, lang);
        for (int i = 0; i < NSS_W * NSS_H; ++i) {
            warn += s_fb[i] == NUI_C_WARN;
        }
        CHECK(warn > 100);
    }
}

int main(void)
{
    RUN(the_splash_lasts_10s_with_a_menu_button_of_200_by_52);
    RUN(the_screen_of_an_image_without_its_gate_fits);
    RUN(a_panel_linking_does_not_end_the_splash_but_a_live_output_does);
    RUN(power_read_and_live_ends_the_splash_while_another_page_is_unread);
    RUN(a_tap_on_the_splash_button_opens_menu_with_or_without_a_link);
    RUN(an_open_menu_stays_open_while_a_central_links_or_leaves);
    RUN(the_splash_draws_whole_then_only_its_bar_and_names_the_role);
    return test_summary("node_srv_view_menu");
}
