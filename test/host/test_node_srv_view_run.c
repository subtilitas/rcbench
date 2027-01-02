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
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "nui.h"
#include "node_srv_bind.h"
#include "node_srv_draw.h"
#include "node_srv_poll.h"
#include "node_srv_rail.h"
#include "node_srv_view.h"
#include "power_page.h"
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
    const gfx_color_t red = NUI_C_ON;
    const gfx_color_t green = NUI_C_OK;
    const gfx_color_t amber = NUI_C_WARN;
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

/** @brief Whether two strings' cells overlap by more than a row: the last
 *         row of a cell is free under a capital or a digit.
 *  @param a one @param b the other @return true when they do */
static bool share(gfx_rect_t a, gfx_rect_t b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h - 1
           && b.y < a.y + a.h - 1;
}

/**
 * @brief Whether a string stands whole in a box: ink of its size there.
 * @param want The text.  @param box The box.  @param to The render's inks.
 * @return true when it does.
 */
static bool whole(const char *want, gfx_rect_t box, int to)
{
    static gfx_color_t px[NSS_W * 40];
    gfx_canvas_t c;
    gfx_canvas_init(&c, px, NSS_W, 40, 0);
    s_inks = to;
    gfx_text_watch(watch);
    (void)gfx_text(&c, 0, 4, want, &gfx_font_6x12, GFX_WHITE, 1);
    gfx_text_watch(NULL);
    CHECK_EQ(s_inks, to + 1);
    bool found = false;
    for (int i = 0; i < to; ++i) {
        found = found || (inside(s_ink[i], box) && s_ink[i].w == s_ink[to].w
                          && s_ink[i].h == s_ink[to].h);
    }
    return found;
}

/**
 * @brief One render of the overview: every sign of the rail strip and of the
 *        band stands whole in its line, and no string lies on another or on
 *        the bolt.
 * @param m The model.  @param t The traces.
 * @param why The strip's second line. @param named The band's name or word.
 */
static void signs_stand(const nss_model_t *m, const nss_trace_t *t,
                        const char *why, const char *named)
{
    static const int k_state[] = { NSS_T_R_OFF, NSS_T_R_STARTING, NSS_T_R_ON,
                                   NSS_T_R_FAULT };
    const gfx_rect_t g = nss_graph_rect(m->n);
    const gfx_rect_t strip = gfx_rect_make(NSS_STRIP_X, g.y + 1,
                                           g.x + g.w - 1 - NSS_STRIP_X, 26);
    const gfx_rect_t band = gfx_rect_make(0, 0, NSS_W, NSS_BAND_H);
    gfx_canvas_t c;
    nss_view_t d;
    char s[48];
    char num[16];
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    s_inks = 0;
    gfx_text_watch(watch);
    (void)nss_render(&d, &c, m, t);
    gfx_text_watch(NULL);
    const int n = s_inks;
    /* The rail's word with its voltage, whole, beside the current. */
    const bool on = m->rail == (uint8_t)NSR_ON;
    (void)nss_fmt_v(m->rail_mv, num, sizeof num);
    (void)snprintf(s, sizeof s, "%s%s%s", nss_text(k_state[m->rail], m->lang),
                   on ? " " : "", on ? num : "");
    CHECK(whole(s, strip, n));
    (void)nss_fmt_a(m->top_ma, num, sizeof num);
    CHECK(whole(num, strip, n));
    CHECK(whole(why, strip, n));
    if (m->bond.app_mode && m->rail_why[0] == '\0') {
        CHECK(whole(nss_text(NSS_T_FREE, m->lang), strip, n));
    }
    CHECK(whole(nss_text(nss_pill_text(m), m->lang), band, n));
    CHECK(whole(named, band, n));
    const gfx_rect_t bolt = gfx_rect_make(NSS_STRIP_X, g.y + 3, 7, 11);
    for (int i = 0; i < n; ++i) {
        CHECK(!(on && share(s_ink[i], bolt)));
        for (int k = i + 1; k < n; ++k) {
            if (share(s_ink[i], s_ink[k])) {
                T_FAIL("strings overlap at %d, %d and %d, %d", s_ink[i].x, s_ink[i].y,
                       s_ink[k].x, s_ink[k].y);
            }
        }
    }
}

/* The pill's word: SICHER promises that nothing on the node is on, so it
 * stands only while all of it reads as off.  The word is in the band's hash:
 * a rail that goes on with the pill unchanged draws the band again. */
TEST_CASE(the_german_pill_says_sicher_only_with_rail_and_ports_off)
{
    static node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    gfx_canvas_t c;
    nss_view_t d;

    nss_trace_init(&t);
    board3(&v, 2u);
    v.power[LINK_PW_PORT_ON] = 0u;
    v.supply[LINK_SP_V_MV] = 0u;
    nss_build(&m, &v, &t, RCNODE_LANG_DE);
    m.ui.page = NSS_PG_MAIN;
    CHECK_EQ(m.pill, NSS_PILL_SAFE);
    CHECK(nss_all_off(&m));
    CHECK_STR_EQ(nss_text(nss_pill_text(&m), RCNODE_LANG_DE),
                 nss_text(NSS_T_SAFE, RCNODE_LANG_DE));
    CHECK_EQ(nss_pill_rect(&m).w, NSS_PILL_W);
    gfx_canvas_init(&c, s_fb, NSS_W, NSS_H, 0);
    nss_view_init(&d);
    (void)nss_render(&d, &c, &m, &t);
    CHECK_EQ(nss_render(&d, &c, &m, &t), 0);

    for (int i = 0; i < 15; ++i) {
        nss_model_t w = m;
        switch (i) {
        case 0: w.rail = (uint8_t)NSR_ON;             break;
        case 1: w.rail = (uint8_t)NSR_STARTING;       break;
        case 2: w.rail = (uint8_t)NSR_FAULT;          break;
        case 3: w.rail_asked = true;                  break;
        case 4: w.ports_on = true;                    break;
        case 5: w.data = NSS_DATA_WAIT;               break;
        case 6: w.data = NSS_DATA_LOST;               break;
        case 7: w.link = NSS_LINK_PANEL_LOST;         break;
        case 8: w.port_held = true;                   break;
        case 9: w.sup_off = false;                    break;
        case 10: w.arm_idle = false;                  break;
        case 11: w.no_fault = false;                  break;
        case 13: w.unread = true;                     break;
        case 12: w.rail_mv_ok = true; w.rail_mv = NSS_RAIL_OFF_MV; break;
        default: w.link = NSS_LINK_STOP;              break;
        }
        CHECK(!nss_all_off(&w));
        CHECK_EQ(nss_pill_text(&w), NSS_T_SIGNAL_OFF);
        CHECK_STR_EQ(nss_text(nss_pill_text(&w), RCNODE_LANG_EN), "SAFE");
        CHECK_STR_EQ(nss_text(nss_pill_text(&w), RCNODE_LANG_DE),
                     "SIGNAL AUS");
        /* 10 cells of 6px with 3px on each side, its right edge in place. */
        CHECK_EQ(nss_pill_rect(&w).w, 66);
        CHECK_EQ(nss_pill_rect(&w).x + nss_pill_rect(&w).w,
                 NSS_PILL_X + NSS_PILL_W);
    }
    m.ports_on = true;
    CHECK(nss_render(&d, &c, &m, &t) > 0);
    m.lang = RCNODE_LANG_EN;
    CHECK_EQ(nss_pill_rect(&m).w, NSS_PILL_W);
    m.pill = NSS_PILL_ARMED;
    CHECK_EQ(nss_pill_text(&m), NSS_T_ARMED);
    m.pill = NSS_PILL_FAILSAFE;
    CHECK_EQ(nss_pill_text(&m), NSS_T_FAILSAFE);
}

/** @brief Build the German model of @p v and read its pill.
 *  @param v The view.  @return nss_pill_text(). */
static int pill_built(const node_srv_view_t *v)
{
    nss_trace_t t;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&t);
    nss_build(&m, v, &t, RCNODE_LANG_DE);
    return nss_pill_text(&m);
}

/* Board 3's own POWER page, with the port switches and without them: its
 * ports read off as soon as the rail is off, so the pill says SICHER. */
TEST_CASE(board_3_reads_its_ports_off_with_the_rail_off)
{
    static node_srv_view_t v;
    static const uint16_t k_fitted[] = { 0u, LINK_PW_PORT_ALL };
    for (size_t i = 0; i < sizeof k_fitted / sizeof k_fitted[0]; ++i) {
        power_page_t p;
        memset(&p, 0, sizeof p);
        p.fitted = k_fitted[i];
        p.want = 0x5u;                  /* PORT_WANT outlives RAIL 0 */
        board3(&v, 2u);
        v.supply[LINK_SP_V_MV] = 0u;
        p.rail = true;
        power_read(&p, 0u, LINK_PW_COUNT, v.power);
        CHECK(v.power[LINK_PW_PORT_ON] != 0u);
        CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
        p.rail = false;
        power_read(&p, 0u, LINK_PW_COUNT, v.power);
        CHECK_EQ(v.power[LINK_PW_PORT_ON], 0u);
        CHECK_EQ(pill_built(&v), NSS_T_SAFE);
        p.held_on = 0x1u;               /* a write holds the port on */
        power_read(&p, 0u, LINK_PW_COUNT, v.power);
        CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
    }
}

/* A programmer holds a port with the rail off: SUPPLY says so on boards 3
 * and 4, with no module on its wiring too. */
TEST_CASE(a_programmer_on_a_port_is_not_sicher)
{
    static node_srv_view_t v;
    for (uint16_t board = 3u; board <= 4u; ++board) {
        board3(&v, 2u);
        v.board = board;
        v.identity[LINK_ID_HARDWARE] = board;
        v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
        v.need_rows = node_srv_screen_rows(board, LINK_MINOR_RSN9_RAIL, 0u);
        v.read_rows = v.need_rows;
        v.power[LINK_PW_PORT_ON] = 0u;
        v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
        v.supply[LINK_SP_FLAGS] = 0u;
        CHECK_EQ(pill_built(&v), NSS_T_SAFE);
        v.supply[LINK_SP_FLAGS] = LINK_SP_PORT;
        CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
        v.supply[LINK_SP_FLAGS] = 0u;
        CHECK_EQ(pill_built(&v), NSS_T_SAFE);
    }
}

/* The PD mini with the rail off: on counts whoever switched it on, and an
 * enabled module that is silent or may be on is not off. */
TEST_CASE(the_pd_mini_on_or_not_known_is_not_sicher)
{
    static node_srv_view_t v;
    static const struct { uint16_t en, out, flags; int word; } k[] = {
        { 1u, 0u, LINK_SP_ONLINE, NSS_T_SAFE },
        { 1u, 1u, LINK_SP_ONLINE | LINK_SP_ON | LINK_SP_LIVE, NSS_T_SIGNAL_OFF },
        { 1u, 0u, LINK_SP_ONLINE | LINK_SP_ON, NSS_T_SIGNAL_OFF },
        { 1u, 1u, LINK_SP_ONLINE, NSS_T_SIGNAL_OFF },   /* asked, not on yet */
        { 1u, 0u, LINK_SP_ONLINE | LINK_SP_LIVE, NSS_T_SIGNAL_OFF },
        { 1u, 0u, 0u, NSS_T_SIGNAL_OFF },               /* silent */
        { 0u, 0u, 0u, NSS_T_SAFE },                     /* none enabled */
        { 0u, 0u, LINK_SP_LIVE, NSS_T_SIGNAL_OFF },
        { 0u, 0u, LINK_SP_WIRE_WAIT, NSS_T_SIGNAL_OFF },  /* being rewired */
    };
    for (size_t i = 0; i < sizeof k / sizeof k[0]; ++i) {
        for (int mine = 0; mine < 2; ++mine) {
            board3(&v, 2u);
            v.power[LINK_PW_PORT_ON] = 0u;
            v.supply[LINK_SP_ENABLE] = k[i].en;
            v.supply[LINK_SP_V_MV] = 0u;
            v.supply[LINK_SP_OUTPUT] = k[i].out;
            v.supply[LINK_SP_FLAGS] = k[i].flags;
            v.pw_sup_mine = mine != 0;
            CHECK_EQ(pill_built(&v), k[i].word);
        }
    }
    v.supply[LINK_SP_FLAGS] = LINK_SP_ONLINE;
    v.read_rows &= ~(1u << NODE_SRV_ROW_SUPPLY);        /* never read */
    CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
    /* An IOmcu without the page: board 4 has no PD mini to ask for. */
    v.read_rows = v.need_rows;
    v.absent_rows = 1u << NODE_SRV_ROW_SUPPLY;
    CHECK(!node_srv_sup_off(&v));
    v.board = NODE_SRV_IOMCU_BOARD_RSN9;
    CHECK(node_srv_sup_off(&v));
}

/* STATUS or POWER refused by the IOmcu: its row counts as read for the tiles
 * and its zeros are no off. */
TEST_CASE(a_refused_status_or_power_is_not_sicher)
{
    static node_srv_view_t v;
    for (uint16_t board = 3u; board <= 4u; ++board) {
        board3(&v, 2u);
        v.board = board;
        v.identity[LINK_ID_HARDWARE] = board;
        v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
        v.need_rows = node_srv_screen_rows(board, LINK_MINOR_RSN9_RAIL, 0u);
        v.read_rows = v.need_rows;
        v.power[LINK_PW_PORT_ON] = 0u;
        v.supply[LINK_SP_V_MV] = 0u;
        CHECK_EQ(pill_built(&v), NSS_T_SAFE);
        v.absent_rows = 1u << NODE_SRV_ROW_POWER;
        CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
        v.absent_rows = 1u << NODE_SRV_ROW_STATUS;
        CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
        v.absent_rows = 0u;
        v.read_rows &= ~(1u << NODE_SRV_ROW_POWER);
        CHECK_EQ(pill_built(&v), NSS_T_SIGNAL_OFF);
    }
}

/* An ARM under way, its card, a fault, a trip and a rail that still shows
 * voltage: each takes SICHER from the pill. */
TEST_CASE(an_arm_under_way_a_fault_and_a_live_rail_are_not_sicher)
{
    static node_srv_view_t v;
    for (int i = 0; i < 9; ++i) {
        int want = NSS_T_SIGNAL_OFF;
        board3(&v, 2u);
        v.power[LINK_PW_PORT_ON] = 0u;
        v.supply[LINK_SP_V_MV] = 0u;
        switch (i) {
        case 0: want = NSS_T_SAFE;                                 break;
        case 1: v.pol.arm = NODE_SRV_ARM_WAIT;                     break;
        case 2: v.pol.arm = NODE_SRV_ARM_WRITE;                    break;
        case 3: v.ask.open = true;                                 break;
        case 4: v.status[LINK_ST_FAULTS] = LINK_FAULT_STORE_OFF;   break;
        case 5: v.power[LINK_PW_TRIPPED] = 1u;                     break;
        case 6: v.supply[LINK_SP_V_MV] = NSS_RAIL_OFF_MV;          break;
        case 7:                 /* board 4, its controller OFF again */
            v.board = 4u;
            v.identity[LINK_ID_HARDWARE] = 4u;
            v.identity[LINK_ID_PROTOCOL_MINOR] = LINK_MINOR_RSN9_RAIL;
            v.need_rows = node_srv_screen_rows(4u, LINK_MINOR_RSN9_RAIL, 0u);
            v.read_rows = v.need_rows;
            v.power[LINK_PW_STATE] = LINK_PW_STATE_OFF;
            CHECK_EQ(pill_built(&v), NSS_T_SAFE);
            v.power[LINK_PW_TRIPPED] = 1u;
            break;
        default: v.supply[LINK_SP_V_MV] = NSS_RAIL_OFF_MV - 1u;
                 want = NSS_T_SAFE;                                break;
        }
        CHECK_EQ(pill_built(&v), want);
    }
}

/* German words are longer: no text pushes a sign of the overview out of its
 * line, in either language, with the longest name, reason and voltage. */
TEST_CASE(every_sign_of_the_overview_stands_whole_in_both_languages)
{
    static node_srv_view_t v;
    static const uint8_t k_lang[] = { RCNODE_LANG_EN, RCNODE_LANG_DE };
    static const uint8_t k_pill[] = { NSS_PILL_SAFE, NSS_PILL_ARMED, NSS_PILL_FAILSAFE };
    static const char k_why[] = "WWWWWWWWWWWWWWWWWWWWWWWWWWWWWWW";
    nss_trace_t t;
    nss_trace_init(&t);
    for (unsigned q = 0u; q < 2u * 4u * 3u * 2u * 2u * 2u * 2u; ++q) {
        nss_model_t m = { .view = -1 };
        unsigned r = q;
        board3(&v, r % 2u == 0u ? 9u : 2u);
        r /= 2u;
        nss_build(&m, &v, &t, RCNODE_LANG_EN);
        m.ui.page = NSS_PG_MAIN;
        m.lang = k_lang[r % 2u];
        r /= 2u;
        m.rail = (uint8_t)(r % 4u);
        r /= 4u;
        m.pill = k_pill[r % 3u];
        r /= 3u;
        m.rail_mv_ok = true;
        m.rail_mv = 26000u;
        m.vin_ok = true;
        m.vin_mv = 30000u;
        m.top_ma = 90000;
        m.board = 4u;
        m.io_major = 4u;
        m.io_minor = LINK_MINOR_RSN9_RAIL;
        m.bond.bonds = 1u;
        m.bond.app_mode = r % 2u != 0u;
        r /= 2u;
        (void)snprintf(m.rail_why, sizeof m.rail_why, "%s", r % 2u != 0u ? k_why : "");
        r /= 2u;
        m.link = NSS_LINK_LINKED;
        m.bond.link = NODE_BOND_LINK_BONDED;
        (void)snprintf(m.who, sizeof m.who, "%s", r % 2u != 0u ? "WWWWWWWWWWWWWWWW" : "");
        signs_stand(&m, &t, m.rail_why[0] != '\0' ? m.rail_why : "VIN 30.00V",
                    m.who[0] != '\0' ? m.who : nss_text(NSS_T_BONDED, m.lang));
    }
}

int main(void)
{
    RUN(the_german_pill_says_sicher_only_with_rail_and_ports_off);
    RUN(board_3_reads_its_ports_off_with_the_rail_off);
    RUN(a_programmer_on_a_port_is_not_sicher);
    RUN(the_pd_mini_on_or_not_known_is_not_sicher);
    RUN(a_refused_status_or_power_is_not_sicher);
    RUN(an_arm_under_way_a_fault_and_a_live_rail_are_not_sicher);
    RUN(every_sign_of_the_overview_stands_whole_in_both_languages);
    RUN(what_is_on_is_red_with_a_bolt_and_an_on_key_green);
    RUN(the_run_page_says_what_has_power);
    RUN(the_run_page_stays_between_two_ports_with_its_stop);
    RUN(the_overview_says_that_a_panel_may_start_by_itself);
    RUN(the_run_page_says_who_runs_what_and_whether_it_is_on);
    RUN(the_band_names_the_paired_panel_on_every_page);
    return test_summary("node_srv_view_run");
}
