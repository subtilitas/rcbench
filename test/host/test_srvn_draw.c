/**
 * @file
 * @brief SERVO NODE's drawing (srvn_draw.c, srvn_tabs.c) through the
 *        router onto the host framebuffer: every tab and the channel view
 *        of each channel, in the states the node reports (ARMED, SAFE, an
 *        ARM asked, the rail off, starting, at its set point and tripped),
 *        with values stale, without a window, without a link, with the
 *        source list open and with a hold running.  Each picture differs
 *        from the one before its change and paints the panel.  The
 *        node is render_srvn.c's servo node(9x); its views are posed as the
 *        screenshots are.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "bolt_look.h"
#include "nav_rig.h"

#include "link_pages_power.h"
#include "link_pw_names.h"
#include "render_srvn.h"
#include "srvn_screen.h"
#include "srvn_test_sim.h"
#include "../../shared/ui/servo_node/srvn_screen_test.h"

/** @brief A frame at 60 frames a second. */
#define DT (1.0f / 60.0f)
/** @brief render_srvn.c's clock, ms. */
#define NOW 600000u

/** @brief The canvas drawn by the router: a sum of its pixels. */
static uint64_t draw(void)
{
    ui_router_tick(DT);
    srvn_screen_invalidate();
    ui_router_render(&cv, 0);
    uint64_t sum = 0u;
    for (size_t i = 0; i < (size_t)W * H; ++i) {
        sum = sum * 31u + fb[i];
    }
    return sum;
}

/** @brief SERVO NODE on top with render_srvn.c's view @p name posed. */
static void pose(const char *name)
{
    fresh();
    to_overview();
    settings_set_store(NULL);
    settings_init();
    ui_router_goto(SCREEN_SERVO_NODE);
    render_srvn_pose(name);
    ui_router_goto(SCREEN_SERVO_NODE);
}

/** @brief A tap of contact 1 at the center of a part. */
static void tap_part(srvn_part_t p, int k)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    tap(r.x + r.w / 2, UI_BAND_H + r.y + r.h / 2);
    ui_router_tick(DT);
}

/* TEST's table before a run is flat and its rows take no press; after a run
 * a row is a key.  The keys at the foot of a cut card stand clear of the cut,
 * their press areas as large as before. */
TEST_CASE(the_tables_rows_are_flat_until_a_run_has_steps)
{
    pose("snode-test");
    (void)draw();
    CHECK(!sn_test_steps());
    CHECK(!sn_test_shown(SRVN_P_T_ROW));
    static const srvn_part_t k[] = { SRVN_P_T_RUN, SRVN_P_LOG_RUN,
                                     SRVN_P_LOG_NEXT };
    for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
        const gfx_rect_t a = srvn_part_rect(k[i], 0), b = sn_card_key(k[i]);
        CHECK_EQ(a.y, b.y);
        CHECK_EQ(a.w, b.w);
        CHECK(a.w == 0 || a.h - b.h == SN_CARD_KEY_UP);
    }
}

/** @brief The view as posed, to change and set again. */
static srv_view_t posed(void)
{
    srv_view_t v;
    memcpy(&v, srvn_screen_view(), sizeof(v));
    return v;
}

/** @brief Set @p v and draw: the sum differs from @p before. */
static uint64_t changed(const srv_view_t *v, uint64_t before)
{
    srvn_screen_set_view(v, NOW);
    const uint64_t sum = draw();
    CHECK(sum != before);
    return sum;
}

/** @brief The states of the node one tab is drawn in, each against the
 *         posed one. */
static void states(srvn_tab_t tab)
{
    pose("snode");
    tap_part(SRVN_P_TAB, (int)tab);
    const uint64_t base = draw();
    srv_view_t v = posed();   /* SAFE, an ARM asked on the node's screen */
    v.f.arm = RCNODE_SRV_ARM_ASK;
    v.w.win.state = RCNODE_SRV_ARM_ASK;
    (void)changed(&v, base);

    v = posed();   /* the rail off: no current, no port power */
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    v.f.port_on = 0u;
    v.f.rail_mv = 0u;
    v.pw.state = LINK_PW_STATE_OFF;
    v.pw.want = 0u;
    v.w.win.have_i = 0u;
    (void)changed(&v, base);

    v = posed();   /* the rail starting */
    v.pw.state = 3u;
    (void)changed(&v, base);

    v = posed();   /* a trip: the rail stopped with a reason */
    v.f.tripped = (uint16_t)(LINK_PW_TRIP_CF(3) | LINK_PW_TRIP_CRIT_N | LINK_PW_TRIP_RAIL);
    v.pw.state = LINK_PW_STATE_FAULT;
    v.pw.reason = LINK_PW_REASON_CRIT;
    v.trips = 1u;
    (void)changed(&v, base);
    ui_router_set_alert(NULL);

    v = posed();   /* the rail packet stale: no set point, no state */
    v.pw_fresh = false;
    memset(&v.pw, 0, sizeof(v.pw));
    (void)changed(&v, base);

    v = posed();   /* the window stale: every value "--" */
    v.win_fresh = false;
    v.w.have_pst = false;
    (void)changed(&v, base);

    v = posed();   /* no frame: the node's state unknown */
    v.fresh = false;
    memset(&v.f, 0, sizeof(v.f));
    (void)changed(&v, base);

    v = posed();   /* a node built before the stream */
    v.win_st = (uint8_t)SRV_WINS_NONE;
    v.win_fresh = false;
    v.w.have_win = false;
    (void)changed(&v, base);

    v = posed();   /* the panel stopped */
    v.stopped = true;
    (void)changed(&v, base);

    v = posed();   /* the link gone */
    memset(&v, 0, sizeof(v));
    v.link = (uint8_t)SRV_LINK_CONNECTING;
    (void)changed(&v, base);
}

/** @brief A frame drawn over a cleared canvas paints more than a few
 *         pixels: the screen drew, not only the band. */
static void check_painted(void)
{
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    (void)draw();
    unsigned black = 0u;
    for (size_t i = 0; i < (size_t)W * H; ++i) {
        black += fb[i] == 0u ? 1u : 0u;
    }
    CHECK(black < (unsigned)(W * H / 100));
}

TEST_CASE(every_screenshot_view_draws_and_paints_the_panel)
{
    static const char *const k_views[] = {
        "snode", "snode-source", "snode-pass", "snode-power", "snode-raise",
        "snode-channel", "snode-fault", "snode-graph", "snode-graph-pulse",
        "snode-graph-volt", "snode-log", "snode-log-ended", "snode-test",
        "snode-test-list", "snode-test-run", "snode-test-done", "snode-test-steps",
        "snode-bus", "snode-bus-ask",
    };
    uint64_t sums[sizeof(k_views) / sizeof(k_views[0])];
    for (size_t i = 0; i < sizeof(k_views) / sizeof(k_views[0]); ++i) {
        pose(k_views[i]);
        CHECK_EQ(ui_router_current(), SCREEN_SERVO_NODE);
        check_painted();
        sums[i] = draw();
        for (size_t j = 0; j < i; ++j) {
            CHECK(sums[i] != sums[j]);
        }
    }
}

TEST_CASE(channels_draws_every_node_state)
{
    states(SRVN_TAB_CHANNELS);
}

TEST_CASE(pass_draws_every_node_state)
{
    states(SRVN_TAB_PASS);
}

TEST_CASE(power_draws_every_node_state)
{
    states(SRVN_TAB_POWER);
}

TEST_CASE(the_channel_view_draws_each_channel_and_state)
{
    pose("snode");
    uint64_t before = 0u;
    for (int k = 0; k < 9; ++k) {
        tap_part(SRVN_P_TAB, SRVN_TAB_CHANNELS);
        tap_part(SRVN_P_ROW, k);
        CHECK_EQ(srvn_screen_channel(), k);
        const uint64_t sum = draw();
        CHECK(sum != before);
        before = sum;
    }
    tap_part(SRVN_P_TAB, SRVN_TAB_CHANNELS);
    tap_part(SRVN_P_ROW, 1);
    const uint64_t base = draw();
    /* PORT OFF in the footer: a red outline, over what the footer clears. */
    const gfx_rect_t off = srvn_part_rect(SRVN_P_CH_PORT, 0);
    CHECK_EQ(fb[(size_t)(UI_BAND_H + off.y + off.h / 2) * W + (size_t)off.x + 6u],
             UI_PANEL_SUNK);
    CHECK_EQ(fb[(size_t)(UI_BAND_H + off.y + off.h / 2) * W + (size_t)off.x + 1u],
             UI_DANGER);
    srv_view_t v = posed();
    v.f.arm = RCNODE_SRV_SAFE;
    v.w.win.state = RCNODE_SRV_SAFE;
    for (unsigned k = 0; k < 9u; ++k) {
        v.w.win.ch[k].out_us = 0u;
    }
    (void)changed(&v, base);
    v = posed();
    v.win_fresh = false;
    (void)changed(&v, base);
    v = posed();
    v.w.win.ch[1].mean_ma = 7900;   /* past the plot's top */
    v.w.peak_ma[1] = 7900;
    (void)changed(&v, base);
    /* Through the channels by its own keys, both ways around. */
    tap_part(SRVN_P_CH_NEXT, 0);
    CHECK_EQ(srvn_screen_channel(), 2);
    tap_part(SRVN_P_CH_PREV, 0);
    tap_part(SRVN_P_CH_PREV, 0);
    CHECK_EQ(srvn_screen_channel(), 0);
    (void)draw();
    tap_part(SRVN_P_CH_BACK, 0);
    CHECK_EQ(srvn_screen_channel(), -1);
}

TEST_CASE(the_source_list_draws_for_each_channel)
{
    pose("snode-source");
    uint64_t before = draw();
    for (int k = 0; k < 9; ++k) {
        tap_part(SRVN_P_SRC, k);
        if (srvn_screen_list() < 0) {
            tap_part(SRVN_P_SRC, k);
        }
        CHECK_EQ(srvn_screen_list(), k);
        const uint64_t sum = draw();
        CHECK(sum != before);
        before = sum;
    }
}

TEST_CASE(a_running_hold_draws_its_progress)
{
    pose("snode-power");
    const uint64_t base = draw();
    const gfx_rect_t r = srvn_part_rect(SRVN_P_ACTIVE_ON, 0);
    const int x = r.x + r.w / 2, y = UI_BAND_H + r.y + r.h / 2;
    touch(x, y, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 60; ++i) {
        ui_router_tick(DT);
    }
    const uint64_t held = draw();
    CHECK(held != base);
    touch(x, y, TOUCH_EVENT_UP, 1);
    (void)draw();
    /* The rail strip's button and a port's, the rail off. */
    pose("snode-source");
    const gfx_rect_t rr = srvn_part_rect(SRVN_P_RAIL, 0);
    touch(rr.x + rr.w / 2, UI_BAND_H + rr.y + rr.h / 2, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 30; ++i) {
        ui_router_tick(DT);
    }
    (void)draw();
    touch(rr.x + rr.w / 2, UI_BAND_H + rr.y + rr.h / 2, TOUCH_EVENT_UP, 1);
    (void)draw();
}

/** @brief A part's fill as drawn, 6px in from its left, at half height. */
static gfx_color_t fill_of(srvn_part_t p, int k)
{
    const gfx_rect_t r = srvn_part_rect(p, k);
    return fb[(size_t)(UI_BAND_H + r.y + r.h / 2) * W + (size_t)(r.x + 6)];
}

/** @brief CHANNELS' first row and its rows' pitch, px (srvn_int.h). @{ */
#define FIRST_ROW_Y 120
#define ROW_PITCH   35
/** @} */

/** @brief The pixels of @p col in the body box @p r. */
static int ink_of(gfx_rect_t r, gfx_color_t col)
{
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(size_t)(UI_BAND_H + y) * W + (size_t)x] == col ? 1 : 0;
        }
    }
    return n;
}

/* TEST's three keys: each word keeps 12px or more to both ends of its key,
 * in both languages, and the keys stand 8px apart. */
TEST_CASE(the_keys_of_test_keep_their_words_off_their_ends)
{
    static const struct {
        srvn_part_t part;
        int text;
    } k[] = { { SRVN_P_T_RUN, TX_SNT_START }, { SRVN_P_T_GRAPH, TX_GK_KEY },
              { SRVN_P_T_REPORT, TX_FM_KIND_REPORT } };
    pose("snode-test");
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (size_t i = 0u; i < sizeof k / sizeof k[0]; ++i) {
            const gfx_rect_t r = sn_card_key(k[i].part);
            const char *s = ui_tr((ui_text_id_t)k[i].text);
            const gfx_font_t *f = ui_key_text_face(s, r, UI_FONT_LABEL);
            CHECK(gfx_text_width(f, s, 1) + 2 * 12 <= r.w);
            if (i > 0u) {
                const gfx_rect_t p = sn_card_key(k[i - 1u].part);
                CHECK_EQ(r.x, p.x + p.w + 8);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* ARM NODE, RAIL ON, a port's ON and ARM + START as ARM on every screen:
 * green at rest, fading under the finger; HV SERVO, a choice, stays
 * neutral.  What is on is red: the OFF buttons and the words. */
TEST_CASE(the_holds_that_switch_on_are_green_and_what_is_on_is_red)
{
    pose("snode-test");
    (void)draw();
    CHECK_EQ(fill_of(SRVN_P_RAIL, 0), UI_OK);
    CHECK_EQ(fill_of(SRVN_P_ARM, 0), UI_OK);
    CHECK_EQ(fill_of(SRVN_P_T_RUN, 0), UI_OK);
    CHECK_EQ(fill_of(SRVN_P_T_HV, 0), UI_PANEL_HI);
    const gfx_rect_t r = srvn_part_rect(SRVN_P_ARM, 0);
    touch(r.x + 20, UI_BAND_H + r.y + 20, TOUCH_EVENT_DOWN, 1);
    for (int i = 0; i < 60; ++i) {
        ui_router_tick(DT);
    }
    (void)draw();
    CHECK(fill_of(SRVN_P_ARM, 0) != UI_OK);
    CHECK(fill_of(SRVN_P_ARM, 0) != UI_WARN);
    touch(r.x + 20, UI_BAND_H + r.y + 20, TOUCH_EVENT_UP, 1);

    pose("snode-power");
    (void)draw();
    CHECK_EQ(fill_of(SRVN_P_RAIL, 0), UI_DANGER_FILL);
    /* One port's OFF is an outline with red words; ALL PORTS OFF is full. */
    const gfx_rect_t off = srvn_part_rect(SRVN_P_PORT, 0);
    CHECK_EQ(fill_of(SRVN_P_PORT, 0), UI_PANEL_SUNK);
    CHECK_EQ(fb[(size_t)(UI_BAND_H + off.y + off.h / 2) * W + (size_t)off.x], UI_DANGER);
    CHECK_EQ(fb[(size_t)(UI_BAND_H + off.y + off.h / 2) * W + (size_t)off.x + 1u], UI_DANGER);
    CHECK(ink_of(gfx_rect_make(off.x + 8, off.y + 8, off.w - 16, off.h - 16), UI_DANGER) > 40);
    CHECK_EQ(fill_of(SRVN_P_ALL_OFF, 0), UI_DANGER_FILL);
    CHECK_EQ(fill_of(SRVN_P_PORT, 6), UI_OK);
    CHECK_EQ(fill_of(SRVN_P_ACTIVE_ON, 0), UI_OK);
    /* The strip's RAIL ON 6.02V: red, no green word. */
    const gfx_rect_t rail = srvn_part_rect(SRVN_P_RAIL, 0);
    const gfx_rect_t word = gfx_rect_make(rail.x + rail.w + 10, rail.y + 8, 140,
                                          rail.h - 16);
    CHECK(ink_of(word, UI_DANGER) > 100);
    CHECK_EQ(ink_of(word, UI_OK), 0);

    /* CHANNELS: a port's ON takes the bolt with the rail on, and none with
     * the rail off and the switch still closed. */
    pose("snode");
    tap_part(SRVN_P_TAB, (int)SRVN_TAB_CHANNELS);
    (void)draw();
    const gfx_rect_t rows = gfx_rect_make(0, UI_BAND_H + FIRST_ROW_Y, W,
                                          (int)RCNODE_SRV_CH * ROW_PITCH);
    CHECK(bolts_in(&cv, rows) > 0);
    srv_view_t v = posed();
    v.f.flags &= (uint16_t)~(RCNODE_SF_RAIL | RCNODE_SF_RAIL_BUSY);
    v.pw.state = LINK_PW_STATE_OFF;
    CHECK(v.f.port_on != 0u);
    srvn_screen_set_view(&v, NOW);
    (void)draw();
    CHECK_EQ(bolts_in(&cv, rows), 0);
    /* BUS & PROG's rows end in the same tag. */
    tap_part(SRVN_P_TAB, (int)SRVN_TAB_BUS);
    (void)draw();
    CHECK_EQ(bolts_in(&cv, rows), 0);
    v.f.flags |= RCNODE_SF_RAIL;
    v.pw.state = LINK_PW_STATE_RUN;
    srvn_screen_set_view(&v, NOW);
    (void)draw();
    CHECK(bolts_in(&cv, rows) > 0);
}

TEST_CASE(the_light_theme_draws_every_tab)
{
    pose("snode");
    const uint64_t dark = draw();
    ui_theme_set(UI_THEME_LIGHT);
    uint64_t before = dark;
    for (int t = 0; t < (int)SRVN_TABS; ++t) {
        tap_part(SRVN_P_TAB, t);
        const uint64_t sum = draw();
        CHECK(sum != before);
        before = sum;
    }
    tap_part(SRVN_P_TAB, SRVN_TAB_CHANNELS);
    tap_part(SRVN_P_ROW, 3);
    CHECK(draw() != before);
    ui_theme_set(UI_THEME_DARK);
}

TEST_CASE(test_draws_its_states_its_lists_and_its_refusals)
{
    pose("snode-test-done");
    uint64_t before = draw();
    /* The MOVE and SAG LIMIT lists, then each choice. */
    static const srvn_part_t k_tags[] = { SRVN_P_T_MOVE, SRVN_P_T_SAG };
    for (size_t i = 0; i < sizeof(k_tags) / sizeof(k_tags[0]); ++i) {
        tap_part(k_tags[i], 0);
        const uint64_t open = draw();
        CHECK(open != before);
        tap_part(SRVN_P_T_LIST, 1);
        before = draw();
        CHECK(before != open);
    }
    /* A stale view: the rows read "--". */
    srv_view_t v = posed();
    v.fresh = false;
    before = changed(&v, before);
    /* The steps of a row and back. */
    v.fresh = true;
    before = changed(&v, before);
    tap_part(SRVN_P_T_ROW, 0);
    const uint64_t steps = draw();
    CHECK(steps != before);
    /* The steps are read, not pressed: a tap on them does nothing, the way
     * back closes them. */
    CHECK(!sn_test_shown(SRVN_P_T_ROW));
    tap_part(SRVN_P_T_ROW, 0);
    tap_part(SRVN_P_T_ROW, 1);
    CHECK(draw() == steps);
    CHECK(sn_test_back());
    CHECK(draw() == before);
    ui_theme_set(UI_THEME_LIGHT);
    CHECK(draw() != before);
    ui_theme_set(UI_THEME_DARK);
}

/* A tap on a row opens its channel under the finger: the second tap of a
 * double tap finds nothing there that acts on the press. */
TEST_CASE(no_row_opens_a_port_off_under_the_finger)
{
    const gfx_rect_t off = srvn_part_rect(SRVN_P_CH_PORT, 0);
    CHECK(!gfx_rect_empty(off));
    for (int k = 0; k < (int)RCNODE_SRV_CH; ++k) {
        const gfx_rect_t r = srvn_part_rect(SRVN_P_ROW, k);
        CHECK(r.y + r.h <= off.y || off.y + off.h <= r.y
              || r.x + r.w <= off.x || off.x + off.w <= r.x);
    }
}

/* Every OFF on the glass beside an open source list acts on its press, the
 * port's of a channel's view among them; a hold ON under it waits. */
TEST_CASE(an_off_acts_with_the_source_list_open)
{
    static const srvn_part_t k_off[] = { SRVN_P_CH_PORT, SRVN_P_RAIL };
    for (int on = 0; on < 2; ++on) {
        for (size_t i = 0u; i < 2u; ++i) {
            pose("snode");
            srv_view_t v = posed();
            v.f.arm = RCNODE_SRV_SAFE;
            v.w.win.state = RCNODE_SRV_SAFE;
            v.f.port_on = (uint16_t)(on != 0 ? 0x0002u : 0u);
            srvn_screen_set_view(&v, NOW);
            tap_part(SRVN_P_TAB, SRVN_TAB_CHANNELS);
            tap_part(SRVN_P_ROW, 1);
            tap_part(SRVN_P_CH_SRC, 0);
            CHECK_EQ(srvn_screen_list(), 1);
            srvn_req_t r;
            while (srvn_screen_take(&r)) {
            }
            const gfx_rect_t off = srvn_part_rect(k_off[i], 0);
            touch(off.x + 20, UI_BAND_H + off.y + 20, TOUCH_EVENT_DOWN, 3);
            memset(&r, 0, sizeof(r));
            const bool sent = srvn_screen_take(&r);
            if (k_off[i] == SRVN_P_RAIL) {
                CHECK(sent && r.kind == SRVN_REQ_RAIL && r.on == 0u);
            } else {
                CHECK_EQ(sent, on != 0);
                CHECK(!sent || (r.kind == SRVN_REQ_PORT && r.on == 0u
                                && r.a == 0x0002u));
            }
            touch(off.x + 20, UI_BAND_H + off.y + 20, TOUCH_EVENT_UP, 3);
        }
    }
}

/** @brief A string's box as drawn, and the ones of one frame. @{ */
static gfx_rect_t s_ink[256];
static int s_inks; /**< the boxes */
/** @} */

/** @brief Keep a string's box.  @param c unused @param ink the box */
static void watch(const gfx_canvas_t *c, gfx_rect_t ink)
{
    (void)c;
    if (s_inks < (int)(sizeof(s_ink) / sizeof(s_ink[0]))) {
        s_ink[s_inks++] = ink;
    }
}

/** @brief How often a colour stands in a box of the body.  @param r the box
 *  @param col the colour @return the pixels */
static int pixels(gfx_rect_t r, gfx_color_t col)
{
    int n = 0;
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(UI_BAND_H + y) * W + x] == col;
        }
    }
    return n;
}

/** @brief The strip's states, one bit or two each. */
typedef struct {
    unsigned rail;   /**< srvn_rail_t's four, and 4: the node's state unknown */
    unsigned stream; /**< 0 fresh, 1 stale, 2 none */
    bool     ports;  /**< every port on */
    bool     log;    /**< a log runs */
    bool     named;  /**< the logger gave its longest name */
    bool     gaps;   /**< the most gaps */
    uint16_t trips;  /**< a rail fault's trip causes, LINK_PW_TRIP_* and the
                          ports; 0 for a reason of the node's */
    bool     days;   /**< the log runs as long as its clock counts */
} strip_case_t;

/** @brief Draw the strip in a state, with the largest figures.
 *  @param k the state @param base the view as posed */
static void strip_draw(const strip_case_t *k, const srv_view_t *base)
{
    srv_view_t v;
    memcpy(&v, base, sizeof(v));
    static const uint8_t k_state[4] = { LINK_PW_STATE_OFF, 3u,
                                        LINK_PW_STATE_RUN,
                                        LINK_PW_STATE_FAULT };
    v.f.vin_mv = 30000u;
    v.f.rail_mv = 26000u;
    v.pw.set_mv = 26000u;
    v.f.port_on = k->ports ? RCNODE_SPT_PORTS : 0u;
    v.f.flags &= (uint16_t)~RCNODE_SF_RAIL;
    v.pw.reason = LINK_PW_REASON_NONE;
    if (k->rail < 4u) {
        v.pw.state = k_state[k->rail];
    } else {
        v.fresh = false;
    }
    if (k->rail == 2u) {
        v.f.flags |= RCNODE_SF_RAIL;
    }
    v.f.tripped = k->trips;
    if (k->rail == 3u && k->trips == 0u) {
        v.pw.reason = LINK_PW_REASON_PORT_MISSING;
        v.pw.want = RCNODE_SPT_PORTS;
        v.pw.check = LINK_PW_CK_CHECKED;
    }
    for (unsigned c = 0u; c < RCNODE_SRV_CH; ++c) {
        v.w.win.ch[c].mean_ma = 11000;
    }
    v.w.per_s = 200u;
    v.w.gaps = k->gaps ? 4294967295u : 3u;
    v.win_st = (uint8_t)(k->stream == 2u ? SRV_WINS_NONE : SRV_WINS_ON);
    v.win_fresh = k->stream == 0u;
    srvn_screen_set_view(&v, NOW);
    sn.log.on = k->log;
    sn.log.id = 7u;
    sn.log.t_ms = k->days ? UINT32_MAX : 5999000u;
    memset(&sn.log.card, 0, sizeof(sn.log.card));
    sn.log.card.id = 7u;
    snprintf(sn.log.card.name, sizeof(sn.log.card.name), "%s",
             k->named ? "WWWWWWWW.CSV" : "");
    srvn_screen_invalidate();
    s_inks = 0;
    gfx_text_watch(watch);
    ui_router_render(&cv, 0);
    gfx_text_watch(NULL);
}

/** @brief Whether a string of a width starts at a column of the strip.
 *  @param x the column, -1 for any @param w the width @return true when one
 *  does */
static bool strip_has(int x, int w)
{
    bool hit = false;
    for (int i = 0; i < s_inks; ++i) {
        hit = hit || (s_ink[i].y >= SN_STRIP_Y
                      && s_ink[i].y < SN_STRIP_Y + SN_STRIP_H
                      && s_ink[i].w == w && (x < 0 || s_ink[i].x == x));
    }
    return hit;
}

/** @brief Hold the drawn strip to its state.  @param k the state */
static void strip_holds(const strip_case_t *k)
{
    const int x0 = SN_X0 + SN_RAIL_W + 6;
    const int top = SN_STRIP_Y;   /* the boxes stand in the body */
    char s[64] = "";
    const srv_view_t *v = srvn_screen_view();
    const srvn_rail_t r = srvn_rail(v);
    const bool up = srvn_up(v);
    CHECK_EQ(up, k->rail < 4u);
    CHECK(!up || (unsigned)r == k->rail);
    /* No string lies on another, on the sign's dot or past the strip. */
    int sign = SN_X1;
    if (k->log) {
        snprintf(s, sizeof(s), "%s %s", k->named ? "WWWWWWWW" : TR(SVN_LOG_WAIT),
                 k->days ? "71582:47" : "99:59");
        const int w = gfx_text_width(UI_FONT_LABEL, s, 1);
        CHECK(strip_has(SN_X1 - 12 - w, w));
        sign = SN_X1 - 12 - w - 16;
        const gfx_rect_t dot = gfx_rect_make(sign, SN_STRIP_Y + SN_STRIP_H / 2 - 6,
                                             12, 13);
        CHECK(pixels(dot, UI_DANGER) > 90);
    }
    for (int i = 0; i < s_inks; ++i) {
        const gfx_rect_t a = s_ink[i];
        if (a.y < top || a.y >= top + SN_STRIP_H || a.x < x0) {
            continue;
        }
        CHECK(a.x + a.w <= SN_X1 - 8);
        CHECK(a.x + a.w <= sign || (k->log && a.x >= sign + 14));
        for (int j = i + 1; j < s_inks; ++j) {
            const gfx_rect_t b = s_ink[j];
            CHECK(b.y < top || b.y >= top + SN_STRIP_H || a.x + a.w <= b.x
                  || b.x + b.w <= a.x);
        }
    }
    /* The rail's word with its bolt and voltage. */
    const bool on = up && r == SRVN_RAIL_ON;
    if (on) {
        snprintf(s, sizeof(s), TR(SVN_ST_ON), "26.00V");
        CHECK(pixels(gfx_rect_make(x0 + 10, SN_STRIP_Y + 14, UI_BOLT_W, 20),
                     UI_DANGER) > 20);
    } else {
        snprintf(s, sizeof(s), "%s", !up ? TR(SVN_ST_NONE)
                 : r == SRVN_RAIL_STARTING ? TR(SVN_ST_STARTING)
                 : r == SRVN_RAIL_FAULT ? TR(SVN_ST_FAULT) : TR(SVN_ST_OFF));
    }
    CHECK(strip_has(x0 + 10 + (on ? UI_BOLT_W : 0),
                    gfx_text_width(&gfx_font_10x20, s, 1)));
    if (!up) {
        return;
    }
    /* What is wrong stays: the fault's reason, a port on without the rail,
     * a stream that is stale or missing.  So do the set point and TOTAL. */
    if (r == SRVN_RAIL_FAULT) {
        CHECK(srvn_fault_text(v, s, sizeof(s)) > 0u);
        /* A field of the strip holds 39 characters; the watch gives no room
         * to a space at the end. */
        s[s[38] == ' ' ? 38 : 39] = '\0';
        CHECK(strip_has(-1, gfx_text_width(UI_FONT_LABEL, s, 1)));
    } else {
        snprintf(s, sizeof(s), TR(SVN_SET), "26.00V");
        CHECK(strip_has(-1, gfx_text_width(UI_FONT_LABEL, s, 1)));
        CHECK(pixels(gfx_rect_make(x0, SN_STRIP_Y, sign - x0, SN_STRIP_H),
                     UI_CURR) > 0);
    }
    const bool warn = k->stream != 0u || (k->ports && r == SRVN_RAIL_OFF)
                      || r == SRVN_RAIL_STARTING;
    CHECK_EQ(pixels(gfx_rect_make(x0, SN_STRIP_Y, sign - x0, SN_STRIP_H),
                    UI_WARN) > 0, warn);
    if (k->stream == 2u) {
        CHECK(strip_has(-1, gfx_text_width(UI_FONT_LABEL,
                                           TR(SVN_NO_STREAM_SHORT), 1)));
    }
    /* What gives way goes from the right: VIN never before the rate. */
    snprintf(s, sizeof(s), TR(SVN_RATE), 200u, k->gaps ? 4294967295ul : 3ul);
    const bool rate = strip_has(-1, gfx_text_width(UI_FONT_LABEL, s, 1));
    const bool vin = strip_has(-1, gfx_text_width(UI_FONT_LABEL, "VIN 30.00V", 1));
    CHECK(vin || !rate || k->stream != 0u);
    CHECK(k->log || (rate && vin) || k->stream == 2u);
}

/* A running log shows its sign in every state, in both languages: the rail's
 * word, a fault and a warning stay whole, and the plain figures give way. */
TEST_CASE(the_strip_shows_a_running_log_in_every_state)
{
    pose("snode-log");
    const srv_view_t base = posed();
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (unsigned q = 0u; q < 5u * 3u * 16u; ++q) {
            const strip_case_t k = {
                .rail = q % 5u, .stream = q / 5u % 3u,
                .ports = (q / 15u & 1u) != 0u, .log = (q / 15u & 2u) != 0u,
                .named = (q / 15u & 4u) != 0u, .gaps = (q / 15u & 8u) != 0u,
            };
            strip_draw(&k, &base);
            strip_holds(&k);
        }
        /* A rail fault with every mix of trip causes, beside a stream that
         * is there, stale or missing, without a log, with the longest name
         * and with the longest time beside it. */
        for (unsigned q = 1u; q < 32u * 3u * 3u; ++q) {
            strip_case_t k = { .rail = 3u, .stream = q / 32u % 3u,
                               .log = q >= 96u, .named = true, .gaps = true,
                               .days = q >= 192u };
            k.trips = (uint16_t)(((q & 1u) != 0u ? 0x0101u : 0u)
                                 | ((q & 2u) != 0u ? LINK_PW_TRIP_CRIT_N : 0u)
                                 | ((q & 4u) != 0u ? LINK_PW_TRIP_THERMAL : 0u)
                                 | ((q & 8u) != 0u ? LINK_PW_TRIP_LIMIT : 0u)
                                 | ((q & 16u) != 0u ? LINK_PW_TRIP_RAIL : 0u));
            if (k.trips != 0u) {
                strip_draw(&k, &base);
                strip_holds(&k);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

int main(void)
{
    RUN(the_strip_shows_a_running_log_in_every_state);
    RUN(every_screenshot_view_draws_and_paints_the_panel);
    RUN(the_tables_rows_are_flat_until_a_run_has_steps);
    RUN(channels_draws_every_node_state);
    RUN(pass_draws_every_node_state);
    RUN(power_draws_every_node_state);
    RUN(the_channel_view_draws_each_channel_and_state);
    RUN(the_source_list_draws_for_each_channel);
    RUN(a_running_hold_draws_its_progress);
    RUN(the_keys_of_test_keep_their_words_off_their_ends);
    RUN(the_holds_that_switch_on_are_green_and_what_is_on_is_red);
    RUN(the_light_theme_draws_every_tab);
    RUN(test_draws_its_states_its_lists_and_its_refusals);
    RUN(no_row_opens_a_port_off_under_the_finger);
    RUN(an_off_acts_with_the_source_list_open);
    return test_summary("srvn_draw");
}
