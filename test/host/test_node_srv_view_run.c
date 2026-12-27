/**
 * @file
 * @brief The servo node's screen while a paired panel holds it: the RUN page,
 *         and the panel's name in the band
 *         (firmware/node/main/servo_screen/node_srv_draw.c).
 *
 * The failures this is about: a port that runs from a panel without the
 * node's screen saying so; a page over the RUN page's STOP; a string past
 * its box; a panel without a bond named as one with.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>
#include "greatest.h"
#include "gfx.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_pages_sense_map.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "node_srv_bind.h"
#include "node_srv_draw.h"
#include "node_srv_poll.h"
#include "node_srv_rail.h"
#include "node_srv_view.h"
#include "rcnode.h"

static gfx_color_t s_fb[NSS_W * NSS_H];     /**< the screen */
static gfx_rect_t s_ink[256];               /**< every string's ink */
static int s_inks;

/** @brief gfx_text_watch_fn: keep each ink.  @param c Unused.
 *  @param ink Where a string shows. */
static void watch(const gfx_canvas_t *c, gfx_rect_t ink)
{
    (void)c;
    if (s_inks < (int)(sizeof s_ink / sizeof s_ink[0])) {
        s_ink[s_inks++] = ink;
    }
}

/**
 * @brief Whether a box lies inside another.
 * @param in The inner.  @param out The outer.
 * @return true when it does.
 */
static bool inside(gfx_rect_t in, gfx_rect_t out)
{
    return in.x >= out.x && in.y >= out.y && in.x + in.w <= out.x + out.w
           && in.y + in.h <= out.y + out.h;
}

/**
 * @brief A view of board 3 as the IOmcu starts it (every SOURCE BENCH),
 *        taken and answering, every page read, SAFE, every port on, slot k
 *        bound as a servo PWM to output k for the first @p n outputs,
 *        each with a window.
 * @param v Receives it.
 * @param n Active outputs, 0 to 9.
 */
static void board3(node_srv_view_t *v, unsigned n)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
    v->board = 3u;
    v->pol.panel = NODE_SRV_LINKED;
    v->pol.accepted = true;
    v->identity[LINK_ID_HARDWARE] = 3u;
    v->identity[LINK_ID_PROTOCOL_MINOR] = 41u;
    v->power[LINK_PW_PORT_ON] = LINK_PW_PORT_ALL;
    v->supply[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    v->supply[LINK_SP_V_MV] = 6000u;
    v->win_a[LINK_SX_FLAGS] = LINK_SX_HAVE;
    v->win_a[LINK_SX_WINDOW] = 1u;
    v->need_rows = node_srv_screen_rows(3u, 41u, 0u);
    v->read_rows = v->need_rows;
    v->prog[LINK_PG_COUNT] = 4u;
    for (unsigned q = 0; q < 4u; ++q) {
        v->prog[LINK_PG_REG(q, LINK_PG_PIN)] = LINK_PG_PIN_NONE;
        v->prog[LINK_PG_FUNC(q)] = LINK_PG_FN_NONE;
    }
    for (unsigned k = 0; k < 9u; ++k) {
        v->pass[LINK_PA_SOURCE(k)] = LINK_PA_SRC_BENCH;   /* the IOmcu's start */
        v->chan_cfg[k * LINK_CC_STRIDE + LINK_CC_ROLE] = LINK_CC_ROLE_SURFACE;
    }
    for (unsigned k = 0; k < n; ++k) {
        uint16_t *r = &v->outputs[k * LINK_OS_STRIDE];
        r[LINK_OS_DRIVER] = LINK_DRIVER_PWM;
        r[LINK_OS_PIN] = (uint16_t)(16u + 2u * k);
        r[LINK_OS_RANGE] = LINK_OS_RANGE_OF(k, 1u);
        r[LINK_OS_RATE_HZ] = 50u;
        v->pass[LINK_PA_OUT_US(k)] = (uint16_t)(1400u + 10u * k);
        uint16_t *page = k < 6u ? v->win_a : v->win_b;
        const unsigned e = k % 6u;
        page[LINK_SX_E(e, LINK_SX_E_FLAGS)] = LINK_SX_E_CURRENT | LINK_SX_E_VOLTAGE;
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MA)] = (uint16_t)(100u * (k + 1u));
        page[LINK_SX_E(e, LINK_SX_E_MAX_MA)] = (uint16_t)(300u * (k + 1u));
        page[LINK_SX_E(e, LINK_SX_E_MEAN_MV)] = 6020u;
    }
}

/** @brief Whether one render of @p m draws a string that shows as @p want
 *         does in one of the screen's fonts. */
static bool draws(const nss_model_t *m, const nss_trace_t *t, const char *want)
{
    static const gfx_font_t *const k_font[] = { &gfx_font_8x16, &gfx_font_6x12 };
    gfx_canvas_t c;
    nss_view_t d;
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    s_inks = 0;
    gfx_text_watch(watch);
    for (unsigned f = 0u; f < 2u; ++f) {
        (void)gfx_text(&c, 4, 40, want, k_font[f], GFX_WHITE, 1);
    }
    CHECK_EQ(s_inks, 2);
    (void)nss_render(&d, &c, m, t);
    gfx_text_watch(NULL);
    bool found = false;
    for (int i = 2; i < s_inks; ++i) {
        for (int f = 0; f < 2; ++f) {
            found = found || (s_ink[i].w == s_ink[f].w && s_ink[i].h == s_ink[f].h);
        }
    }
    return found;
}

/* While a paired panel's hold runs a port: which port, which panel, whether
 * the output is on, and STOP, over every page. */
TEST_CASE(the_run_page_says_who_runs_what_and_whether_it_is_on)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    const gfx_rect_t card = gfx_rect_make(NSS_GX, NSS_GY, NSS_GW, NSS_H - NSS_GY - NSS_FOOT);
    for (int lang = 0; lang <= 1; ++lang) {
        for (unsigned k = 0u; k < 4u; ++k) {
            const bool on = (k & 1u) != 0u;
            const bool named = (k & 2u) != 0u;
            board3(&v, 6u);
            v.board = 4u;
            v.identity[LINK_ID_HARDWARE] = 4u;
            v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
            v.power[LINK_PW_RAIL_V_MV] = 5020u;
            v.pol.panel = NODE_SRV_LINKED;
            v.run_port = 3u;
            memset(v.run_addr, 0xA5, sizeof v.run_addr);
            (void)snprintf(v.who, sizeof v.who, "%s", named ? "WWWWWWWWWWWWWWWW" : "");
            v.power[LINK_PW_RAIL] = on ? 1u : 0u;
            v.power[LINK_PW_STATE] = on ? LINK_PW_STATE_RUN : LINK_PW_STATE_OFF;
            v.power[LINK_PW_PORT_ON] = on ? 1u << 2 : 0u;
            v.power[LINK_PW_FITTED] = LINK_PW_PORT_ALL;
            nss_model_t m = { .view = 2 };
            m.ui.page = k == 3u ? NSS_PG_MENU : NSS_PG_MAIN;
            m.bond.link = NODE_BOND_LINK_BONDED;
            nss_build(&m, &v, &t, (uint8_t)lang);
            CHECK_EQ(m.run_port, 3u);
            char want[48];
            (void)snprintf(want, sizeof want, nss_text(NSS_T_RUNS, m.lang), 3u);
            CHECK(draws(&m, &t, want));
            CHECK(draws(&m, &t, named ? "WWWWWWWWWWWWWWWW" : "A5:A5:A5:A5:A5:A5"));
            char volt[12];
            (void)nss_fmt_v(m.rail_mv, volt, sizeof volt);
            (void)snprintf(want, sizeof want, "%s%s%s",
                           nss_text(on ? NSS_T_OUT_ON : NSS_T_OUT_OFF, m.lang),
                           on && m.rail_mv_ok ? " " : "", on && m.rail_mv_ok ? volt : "");
            CHECK(draws(&m, &t, want));
            CHECK(draws(&m, &t, "STOP"));
            gfx_canvas_t c;
            nss_view_t d;
            gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
            nss_view_init(&d);
            s_inks = 0;
            gfx_text_watch(watch);
            CHECK(nss_render(&d, &c, &m, &t) > 0);
            gfx_text_watch(NULL);
            for (int i = 0; i < s_inks; ++i) {
                CHECK(inside(s_ink[i], gfx_rect_make(0, 0, NSS_W, NSS_BAND_H))
                      || inside(s_ink[i], card));
                for (int j = 0; j < i; ++j) {
                    gfx_rect_t o;
                    CHECK(!gfx_rect_intersect(s_ink[i], s_ink[j], &o));
                }
            }
            CHECK_EQ(nss_render(&d, &c, &m, &t), 0);
            m.rail_mv += 10u;                   /* only what changed */
            CHECK_EQ(nss_render(&d, &c, &m, &t), 1);
        }
    }
    v.ask.open = true;                          /* a card goes over it */
    nss_model_t m = { .view = -1 };
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.run_port, 0u);
}

/* What has power is what the page says: a port by its switch, every port
 * without one with the rail, the rail alone, the rail on its way; also
 * between two ports. */
TEST_CASE(the_run_page_says_what_has_power)
{
    static const struct {
        uint16_t fitted, on, state;
        int say;
        bool volt;
    } k[] = {
        { 0x1FFu, 0x004u, LINK_PW_STATE_RUN, NSS_T_OUT_ON, true },
        { 0x1FFu, 0x000u, LINK_PW_STATE_RUN, NSS_T_R_ON, true },
        { 0x000u, 0x000u, LINK_PW_STATE_RUN, NSS_T_OUT_ALL, true },
        { 0x000u, 0x000u, LINK_PW_STATE_OFF, NSS_T_OUT_OFF, false },
        { 0x000u, 0x000u, LINK_PW_STATE_FAULT, NSS_T_OUT_OFF, false },
        { 0x0FFu, 0x000u, LINK_PW_STATE_RUN, NSS_T_OUT_ON, true },
        { 0x000u, 0x000u, 0xFFu, NSS_T_R_STARTING, false },
        { 0x1FFu, 0x1FFu, LINK_PW_STATE_RUN, NSS_T_OUT_ALL, true },
    };
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    for (unsigned i = 0u; i < 4u * sizeof k / sizeof k[0]; ++i) {
        const unsigned c = i / 4u;
        board3(&v, 6u);
        v.board = 4u;
        v.identity[LINK_ID_HARDWARE] = 4u;
        v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
        v.power[LINK_PW_RAIL_V_MV] = 5020u;
        v.identity[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
        v.power[LINK_PW_FITTED] = k[c].fitted;
        v.power[LINK_PW_PORT_ON] = k[c].on;
        v.power[LINK_PW_STATE] = k[c].state;
        v.pol.panel = NODE_SRV_LINKED;
        v.run_port = 3u;
        v.run_next = (i & 2u) != 0u;
        nss_model_t m = { .view = -1 };
        m.bond.link = NODE_BOND_LINK_BONDED;
        nss_build(&m, &v, &t, (uint8_t)(i & 1u));
        char volt[12], want[48];
        (void)nss_fmt_v(5020u, volt, sizeof volt);
        (void)snprintf(want, sizeof want, "%s%s%s", nss_text(k[c].say, m.lang),
                       k[c].volt ? " " : "", k[c].volt ? volt : "");
        if (!draws(&m, &t, want)) {
            T_FAIL("case %u, language %u: not \"%s\"", c, i & 1u, want);
        }
    }
}

/* Between two ports of a row the page stays, with the port that is done. */
TEST_CASE(the_run_page_stays_between_two_ports_with_its_stop)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    for (int lang = 0; lang <= 1; ++lang) {
        board3(&v, 6u);
        v.pol.panel = NODE_SRV_LINKED;
        v.run_port = 3u;
        nss_model_t m = { .view = -1 };
        m.bond.link = NODE_BOND_LINK_BONDED;
        nss_build(&m, &v, &t, (uint8_t)lang);
        gfx_canvas_t c;
        nss_view_t d;
        gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
        nss_view_init(&d);
        CHECK(nss_render(&d, &c, &m, &t) > 0);
        v.run_next = true;
        nss_build(&m, &v, &t, (uint8_t)lang);
        CHECK(m.run_next);
        CHECK_EQ(nss_render(&d, &c, &m, &t), 1);        /* it changes */
        char want[48];
        (void)snprintf(want, sizeof want, nss_text(NSS_T_NEXT, m.lang), 3u);
        CHECK(draws(&m, &t, want));
        CHECK(draws(&m, &t, nss_text(NSS_T_OUT_OFF, m.lang)));
        CHECK(draws(&m, &t, "STOP"));
    }
}

/* The overview says that a paired panel may start a run without a hold here:
 * with a bond, APP MODE on and board 4, beside VIN and inside the strip. */
TEST_CASE(the_overview_says_that_a_panel_may_start_by_itself)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    for (unsigned k = 0u; k < 16u; ++k) {
        const int lang = (int)(k / 8u);
        board3(&v, 9u);
        v.board = (k & 1u) != 0u ? 4u : 3u;
        v.identity[LINK_ID_HARDWARE] = v.board;
        v.identity[LINK_ID_PROTOCOL_MAJOR] = LINK_PROTOCOL_MAJOR;
        v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
        v.power[LINK_PW_VIN_MV] = 15020u;
        v.pol.panel = NODE_SRV_LINKED;
        nss_model_t m = { .view = -1 };
        m.bond.app_mode = (k & 2u) != 0u;
        m.bond.bonds = (k & 4u) != 0u ? 1u : 0u;
        nss_build(&m, &v, &t, (uint8_t)lang);
        const char *say = nss_text(NSS_T_FREE, m.lang);
        const bool want = (k & 7u) == 7u;
        const int w = gfx_text_width(&gfx_font_6x12, say, 1);
        gfx_canvas_t c;
        nss_view_t d;
        gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
        nss_view_init(&d);
        s_inks = 0;
        gfx_text_watch(watch);
        (void)nss_render(&d, &c, &m, &t);
        gfx_text_watch(NULL);
        const gfx_rect_t g = nss_graph_rect(m.n);
        bool found = false;
        for (int i = 0; i < s_inks; ++i) {
            const bool there = s_ink[i].w == w && s_ink[i].y >= g.y + 14
                               && s_ink[i].y < g.y + 26 && s_ink[i].x > NSS_STRIP_X;
            found = found || there;
            CHECK(!there || inside(s_ink[i], g));
        }
        if (found != want) {
            T_FAIL("board %u, APP MODE %d, bonds %u: said %d, why %s", (unsigned)v.board,
                   m.bond.app_mode, m.bond.bonds, found, m.rail_why);
        }
    }
}

/* A paired panel is named on every page with a band, under a STOP too; one
 * without a bond is not. */
TEST_CASE(the_band_names_the_paired_panel_on_every_page)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    static const uint8_t k_link[] = { NODE_SRV_LINKED, NODE_SRV_STOPPED,
                                      NODE_SRV_PANEL_LOST };
    for (unsigned i = 0u; i < 3u; ++i) {
        for (uint8_t pg = 0u; pg < (uint8_t)NSS_PG_COUNT; ++pg) {
            if (pg == (uint8_t)NSS_PG_SPLASH) {
                continue;                       /* no band */
            }
            board3(&v, 3u);
            v.pol.panel = k_link[i];
            (void)snprintf(v.who, sizeof v.who, "rcbench_1A2B_Wg_");
            nss_model_t m = { .view = -1 };
            m.ui.page = pg;
            m.bond.link = NODE_BOND_LINK_BONDED;
            nss_build(&m, &v, &t, RCNODE_LANG_EN);
            CHECK(draws(&m, &t, "rcbench_1A2B_Wg_"));
            m.bond.link = NODE_BOND_LINK_OPEN;
            nss_build(&m, &v, &t, RCNODE_LANG_EN);
            CHECK_EQ(m.who[0], '\0');
        }
    }
}

/**
 * @brief The pixels of a colour in a box, the model drawn whole.
 * @param m The model.  @param t The traces.  @param r The box.
 * @param col The colour.
 * @return How many.
 */
static unsigned count(const nss_model_t *m, const nss_trace_t *t, gfx_rect_t r,
                      gfx_color_t col)
{
    gfx_canvas_t c;
    nss_view_t d;
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    CHECK(nss_render(&d, &c, m, t) > 0);
    unsigned n = 0u;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += s_fb[y * NSS_W + x] == col ? 1u : 0u;
        }
    }
    return n;
}

/* Point 8 of the look: what is on is red behind a bolt, on the strip, in the
 * channel view and on the RUN page; a key that switches on is green. */
TEST_CASE(what_is_on_is_red_with_a_bolt_and_an_on_key_green)
{
    const gfx_color_t red = GFX_RGB(255, 45, 85);
    const gfx_color_t green = GFX_RGB(25, 230, 140);
    const gfx_color_t amber = GFX_RGB(255, 200, 61);
    static node_srv_view_t v;
    nss_trace_t t;
    nss_trace_init(&t);
    board3(&v, 6u);
    nss_model_t m = { .view = -1 };
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    m.on_ok = true;
    const gfx_rect_t strip = gfx_rect_make(NSS_STRIP_X, NSS_GY + 2, 120, 12);
    const gfx_rect_t bolt = gfx_rect_make(NSS_STRIP_X, NSS_GY + 3, 7, 11);
    m.rail = 0u;
    CHECK_EQ(count(&m, &t, strip, red), 0u);
    CHECK(count(&m, &t, nss_rail_rect(false), green) > 0u);
    CHECK_EQ(count(&m, &t, nss_rail_rect(false), amber), 0u);
    m.hold_on = NSS_HOLD_RAIL;                       /* the hold's bar too */
    m.hold_pm = 500u;
    CHECK(count(&m, &t, nss_rail_rect(false), green) > 100u);
    CHECK_EQ(count(&m, &t, nss_rail_rect(false), amber), 0u);
    m.hold_on = NSS_HOLD_NONE;
    m.rail = 1u;                                     /* starting: no bolt */
    CHECK(count(&m, &t, strip, amber) > 0u);
    m.rail = 2u;
    CHECK(count(&m, &t, strip, red) > 0u);
    CHECK(count(&m, &t, bolt, red) > 20u);
    CHECK_EQ(count(&m, &t, strip, green), 0u);
    /* The channel view: PORT POWER, right of its last row. */
    const gfx_rect_t port = gfx_rect_make(164, NSS_CV_ROW_Y + 3 * NSS_CV_PITCH + 13, 60, 20);
    m.view = (int8_t)m.ch[0].k;
    m.ch[0].pwr_off = false;
    const unsigned word = count(&m, &t, port, red);
    CHECK(word > 60u);                               /* ON and its bolt */
    CHECK_EQ(count(&m, &t, port, green), 0u);
    m.ch[0].pwr_off = true;
    CHECK_EQ(count(&m, &t, port, red), 0u);
    CHECK(count(&m, &t, port, amber) > 0u);
    /* The RUN page: red from the rail on, amber while it starts. */
    const gfx_rect_t line = gfx_rect_make(NSS_GX + 2, NSS_GY + 60, NSS_GW - 4, 20);
    m.view = -1;
    m.run_port = 3u;
    m.run_out = (uint8_t)NSS_OUT_STARTING;
    CHECK_EQ(count(&m, &t, line, red), 0u);
    CHECK(count(&m, &t, line, amber) > 0u);
    m.run_out = (uint8_t)NSS_OUT_RAIL;
    CHECK(count(&m, &t, line, red) > 0u);
    CHECK_EQ(count(&m, &t, line, amber), 0u);
}

int main(void)
{
    RUN(what_is_on_is_red_with_a_bolt_and_an_on_key_green);
    RUN(the_run_page_says_what_has_power);
    RUN(the_run_page_stays_between_two_ports_with_its_stop);
    RUN(the_overview_says_that_a_panel_may_start_by_itself);
    RUN(the_run_page_says_who_runs_what_and_whether_it_is_on);
    RUN(the_band_names_the_paired_panel_on_every_page);
    return test_summary("node_srv_view_run");
}
