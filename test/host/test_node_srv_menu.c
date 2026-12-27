/**
 * @file
 * @brief The servo node's MENU, its pages and its own settings
 *        (firmware/node/main/servo_screen/node_srv_menu.c, node_srv_uiset.c): the
 *        band's button, every button's size, what each tap and hold does,
 *        RESTART's gate, the language rule and the settings' store.
 *
 * The failures this is about: a control that is no button (a hidden tap
 * zone, a hold anywhere), a button under a finger's size, a RESTART that
 * acts with an output on, a language that ignores the node's choice or the
 * panel's, and a setting that comes back wrong after a restart.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "link_pages_identity.h"
#include "link_pages_power.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "node_srv_evq.h"
#include "node_srv_menu.h"
#include "node_srv_poll.h"
#include "node_srv_rail.h"
#include "node_srv_rst.h"
#include "node_srv_touch.h"
#include "node_srv_uiset.h"
#include "node_srv_view.h"
#include "ui_layout.h"

/** @brief A model on a page: SAFE, the IOmcu read, everything off.
 *  @param page nss_page_t.  @return The model. */
static nss_model_t on_page(uint8_t page)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.view = -1;
    m.ui.page = page;
    m.ui.bright = 75u;
    m.data = NSS_DATA_OK;
    m.pill = NSS_PILL_SAFE;
    m.rail = NSR_OFF;
    return m;
}

/** @brief A point inside a box.  @param r The box.  @param x Receives x.
 *  @param y Receives y. */
static void mid(gfx_rect_t r, int *x, int *y)
{
    *x = r.x + r.w / 2;
    *y = r.y + r.h / 2;
}

/** @brief A tap at a point, as the display task gives it.
 *  @param m The model.  @param x Screen px.  @param y Screen px.
 *  @param k Receives the action's value.  @return The action. */
static nss_act_t tap(nss_model_t *m, int x, int y, int *k)
{
    nss_press_capture(m, x, y);
    (void)nss_act(m, NSS_EV_PRESS, x, y, k);
    return nss_act(m, NSS_EV_TAP, x, y, k);
}

/** @brief A 2s hold at a point.  @param m The model.  @param x Screen px.
 *  @param y Screen px.  @return The action. */
static nss_act_t hold(nss_model_t *m, int x, int y)
{
    int k = -1;
    nss_press_capture(m, x, y);
    (void)nss_act(m, NSS_EV_PRESS, x, y, &k);
    return nss_act(m, NSS_EV_HOLD, x, y, &k);
}

TEST_CASE(every_button_is_a_finger_tall_and_wide)
{
    _Static_assert(NSS_TAP_MIN == UI_TAP_MIN, "the node's minimum is the panel's");
    for (int b = 0; b < NSM_B_COUNT; ++b) {
        const gfx_rect_t r = nsm_btn_rect(NSS_PG_MENU, b);
        CHECK(r.w >= NSS_TAP_MIN && r.h >= NSS_TAP_MIN);
        CHECK(r.y >= NSS_BAND_H && r.y + r.h <= nss_back_rect().y);
    }
    for (int b = 0; b < NSS_LANG_COUNT; ++b) {
        const gfx_rect_t r = nsm_btn_rect(NSS_PG_LANG, b);
        CHECK(r.w >= NSS_TAP_MIN && r.h >= NSS_TAP_MIN);
    }
    for (int b = 0; b < NSM_BR_COUNT; ++b) {
        const gfx_rect_t r = nsm_btn_rect(NSS_PG_BRIGHT, b);
        CHECK(r.w >= NSS_TAP_MIN && r.h >= NSS_TAP_MIN);
    }
    /* BACK, the foot's slot 0: a finger tall and wide, at the display
     * node's SETUP place (x 8, 96px wide, bottom at y 236). */
    const gfx_rect_t back = nss_back_rect();
    CHECK(back.w >= NSS_TAP_MIN && back.h >= NSS_TAP_MIN);
    CHECK_EQ(back.x, 8);
    CHECK_EQ(back.y + back.h, 236);
    /* No page's button meets another's box or BACK's zone. */
    static const struct { uint8_t pg; int n; } k_pg[] = {
        { NSS_PG_MENU, NSM_B_COUNT }, { NSS_PG_LANG, NSS_LANG_COUNT },
        { NSS_PG_BRIGHT, NSM_BR_COUNT },
    };
    for (size_t p = 0; p < sizeof k_pg / sizeof k_pg[0]; ++p) {
        for (int i = 0; i < k_pg[p].n; ++i) {
            const gfx_rect_t a = nsm_btn_rect(k_pg[p].pg, i);
            CHECK(a.y + a.h + 2 * NSS_ZONE_PAD <= back.y);
            for (int j = 0; j < i; ++j) {
                const gfx_rect_t b = nsm_btn_rect(k_pg[p].pg, j);
                CHECK(a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y
                      || b.y + b.h <= a.y);
            }
        }
    }
    CHECK_EQ(nsm_btn_rect(NSS_PG_MENU, NSM_B_COUNT).w, 0);
    CHECK_EQ(nsm_btn_rect(NSS_PG_INFO, 0).w, 0);
}

TEST_CASE(back_is_the_foot_button_of_every_page_but_the_overview)
{
    int k = -1;
    const gfx_rect_t br = nss_back_rect();
    const int bx = br.x + br.w / 2;
    const int by = br.y + br.h / 2;
    nss_model_t m = on_page(NSS_PG_MAIN);
    m.n = 2u;
    m.ch[0].k = 0u;
    m.ch[1].k = 4u;
    /* The overview has no button but the splash's: nothing at the band, at
     * the foot or in the old MENU corner opens MENU. */
    CHECK_EQ(tap(&m, 20, 10, &k), NSS_ACT_NONE);
    CHECK(!nss_has_back(&m));
    /* The channel view: BACK to the overview. */
    m.view = 4;
    CHECK(nss_has_back(&m));
    CHECK_EQ(tap(&m, bx, by, &k), NSS_ACT_BACK);
    CHECK_EQ(tap(&m, 20, 10, &k), NSS_ACT_NONE);
    /* The zone is the box and 4px around it, not the next button's. */
    CHECK_EQ(tap(&m, br.x - NSS_ZONE_PAD, by, &k), NSS_ACT_BACK);
    CHECK_EQ(tap(&m, br.x + br.w + NSS_ZONE_PAD - 1, by, &k), NSS_ACT_BACK);
    CHECK_EQ(tap(&m, br.x + br.w + NSS_ZONE_PAD, by, &k), NSS_ACT_NONE);
    /* A hold on it does nothing. */
    CHECK_EQ(hold(&m, bx, by), NSS_ACT_NONE);
    /* MENU: back to the overview; its pages: back to MENU. */
    m = on_page(NSS_PG_MENU);
    CHECK_EQ(tap(&m, bx, by, &k), NSS_ACT_GO);
    CHECK_EQ(k, NSS_PG_MAIN);
    static const uint8_t k_pages[] = { NSS_PG_BOND, NSS_PG_INFO, NSS_PG_LANG, NSS_PG_BRIGHT };
    for (size_t i = 0; i < sizeof k_pages; ++i) {
        m = on_page(k_pages[i]);
        k = -1;
        CHECK_EQ(tap(&m, bx, by, &k), NSS_ACT_GO);
        CHECK_EQ(k, NSS_PG_MENU);
        CHECK(nss_back_ok(&m));
    }
    /* BOND keeps its comparison: no BACK while it runs or waits. */
    m = on_page(NSS_PG_BOND);
    m.bond.st = NBD_P_COMPARE;
    CHECK_EQ(tap(&m, bx, by, &k), NSS_ACT_NONE);
    CHECK(!nss_back_ok(&m));
    m.bond.st = NBD_P_WAIT;
    CHECK_EQ(tap(&m, bx, by, &k), NSS_ACT_NONE);
    /* The ARM card has none; the splash has none. */
    m = on_page(NSS_PG_MAIN);
    m.view = 4;
    m.n = 2u;
    m.ch[1].k = 4u;
    m.ask = true;
    CHECK(!nss_back_hit(&m, bx, by));
    m = on_page(NSS_PG_SPLASH);
    CHECK(!nss_back_hit(&m, bx, by));
}

TEST_CASE(menu_buttons_open_their_pages_and_the_holds_need_2s)
{
    int k = -1;
    int x;
    int y;
    nss_model_t m = on_page(NSS_PG_MENU);
    static const struct {
        int     b;
        uint8_t page;
    } k_open[] = {
        { NSM_B_BOND, NSS_PG_BOND }, { NSM_B_INFO, NSS_PG_INFO },
        { NSM_B_LANG, NSS_PG_LANG }, { NSM_B_BRIGHT, NSS_PG_BRIGHT },
    };
    for (size_t i = 0; i < sizeof k_open / sizeof k_open[0]; ++i) {
        mid(nsm_btn_rect(NSS_PG_MENU, k_open[i].b), &x, &y);
        CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_GO);
        CHECK_EQ(k, k_open[i].page);
        CHECK_EQ(hold(&m, x, y), NSS_ACT_NONE);
    }
    /* RESET PEAKS: the hold, not the tap. */
    mid(nsm_btn_rect(NSS_PG_MENU, NSM_B_PEAKS), &x, &y);
    CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_NONE);
    CHECK_EQ(hold(&m, x, y), NSS_ACT_RESET_PEAKS);
    /* RESTART: the hold, SAFE with everything off. */
    mid(nsm_btn_rect(NSS_PG_MENU, NSM_B_RESTART), &x, &y);
    CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_NONE);
    CHECK_EQ(hold(&m, x, y), NSS_ACT_RESTART);
    /* Under the last row's zone: nothing. */
    CHECK_EQ(tap(&m, NSS_W / 2, NSS_H - 1, &k), NSS_ACT_NONE);
    CHECK_EQ(hold(&m, NSS_W / 2, NSS_H - 1), NSS_ACT_NONE);
}

TEST_CASE(restart_waits_for_safe_with_the_rail_and_every_port_off)
{
    int x;
    int y;
    mid(nsm_btn_rect(NSS_PG_MENU, NSM_B_RESTART), &x, &y);
    nss_model_t m = on_page(NSS_PG_MENU);
    CHECK(nsm_restart_ok(&m));
    m.pill = NSS_PILL_ARMED;
    CHECK(!nsm_restart_ok(&m));
    CHECK_EQ(hold(&m, x, y), NSS_ACT_NONE);
    m = on_page(NSS_PG_MENU);
    m.pill = NSS_PILL_FAILSAFE;
    CHECK(!nsm_restart_ok(&m));
    m = on_page(NSS_PG_MENU);
    m.rail = NSR_ON;
    CHECK(!nsm_restart_ok(&m));
    m = on_page(NSS_PG_MENU);
    m.rail = NSR_STARTING;
    CHECK(!nsm_restart_ok(&m));
    m = on_page(NSS_PG_MENU);
    m.rail_asked = true;
    CHECK(!nsm_restart_ok(&m));
    m = on_page(NSS_PG_MENU);
    m.ports_on = true;
    CHECK(!nsm_restart_ok(&m));
    CHECK_EQ(hold(&m, x, y), NSS_ACT_NONE);
    m = on_page(NSS_PG_MENU);
    m.data = NSS_DATA_LOST;
    CHECK(!nsm_restart_ok(&m));
    /* A hold captured while allowed, the rail on by the time it fires:
     * nothing. */
    m = on_page(NSS_PG_MENU);
    int k = -1;
    nss_press_capture(&m, x, y);
    CHECK_EQ(m.hold_on, NSS_HOLD_RESTART);
    m.rail_asked = true;
    CHECK_EQ(nss_act(&m, NSS_EV_HOLD, x, y, &k), NSS_ACT_NONE);
}

/** @brief A view the RESTART judgement passes: linked, SAFE, nothing read
 *  missing, the rail and every port off.  @param v Receives it. */
static void quiet_view(node_srv_view_t *v)
{
    memset(v, 0, sizeof *v);
    v->linked = true;
}

TEST_CASE(restart_is_judged_on_the_live_view_and_agrees_with_the_button)
{
    node_srv_view_t v;
    nss_trace_t t;
    nss_model_t m;
    nss_trace_init(&t);
    quiet_view(&v);
    CHECK_EQ(nss_restart_check(&v), NSS_RS_OK);
    /* Each change after the screen's last frame refuses, and the button's
     * model refuses with it (the card hides the buttons). */
    const struct {
        const char *what;
        nss_rs_t    why;
    } k_cases[] = {
        { "the policy is ARMED", NSS_RS_NOT_SAFE },
        { "the IOmcu reports ARMED", NSS_RS_NOT_SAFE },
        { "the IOmcu is lost", NSS_RS_DATA },
        { "a page is unread", NSS_RS_DATA },
        { "RAIL reads 1", NSS_RS_RAIL },
        { "a RAIL ON is under way", NSS_RS_RAIL },
        { "the PD mini the node switched on is on", NSS_RS_RAIL },
        { "a port is on", NSS_RS_PORT },
        { "an ARM card is open", NSS_RS_CARD },
    };
    for (unsigned i = 0; i < sizeof k_cases / sizeof k_cases[0]; ++i) {
        quiet_view(&v);
        switch (i) {
        case 0: v.pol.arm = NODE_SRV_ARMED; break;
        case 1: v.status[LINK_ST_STATE] = LINK_STATE_ARMED; break;
        case 2: v.pol.iomcu_lost = true; break;
        case 3: v.need_rows = 1u; break;
        case 4: v.power[LINK_PW_RAIL] = 1u; break;
        case 5: v.pw_rail_busy = true; break;
        case 6: v.pw_sup_mine = true; v.supply[LINK_SP_OUTPUT] = 1u; break;
        case 7: v.power[LINK_PW_PORT_ON] = 1u; break;
        default: v.ask.open = true; break;
        }
        const nss_rs_t r = nss_restart_check(&v);
        if (r != k_cases[i].why) {
            printf("restart check: %s gave %d\n", k_cases[i].what, (int)r);
        }
        CHECK_EQ(r, k_cases[i].why);
        CHECK(nss_restart_why(r)[0] != '\0');
        if (i != 8u) {
            memset(&m, 0, sizeof m);
            m.view = -1;
            nss_build(&m, &v, &t, RCNODE_LANG_EN);
            CHECK(!nsm_restart_ok(&m));
        }
    }
    quiet_view(&v);
    memset(&m, 0, sizeof m);
    m.view = -1;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK(nsm_restart_ok(&m));
}

TEST_CASE(a_restart_taken_refuses_every_on_arm_and_run_and_restarts_after_the_off)
{
    node_srv_view_t v;
    nsx_t x;
    quiet_view(&v);
    memset(&x, 0, sizeof x);
    /* Nothing is refused before a RESTART is taken. */
    for (unsigned k = EV_KA; k <= EV_RESTART; ++k) {
        CHECK(!nsx_refuses(&x, (uint8_t)k));
    }
    CHECK(!nsx_due(&x, 100000u, true));
    /* The rail came on between the hold's start and the request: refused,
     * nothing taken, nothing refused after it. */
    v.power[LINK_PW_RAIL] = 1u;
    CHECK_EQ(nsx_take(&x, &v, false, 1000u), NSS_RS_RAIL);
    CHECK(!x.taken);
    CHECK(!nsx_refuses(&x, EV_PW_ON));
    CHECK(!nsx_due(&x, 100000u, true));
    /* An ON waiting in the switch refuses it too. */
    v.power[LINK_PW_RAIL] = 0u;
    CHECK_EQ(nsx_take(&x, &v, true, 1000u), NSS_RS_RAIL);
    CHECK(!x.taken);
    /* Taken: the gate shuts for the operations that switch or arm. */
    CHECK_EQ(nsx_take(&x, &v, false, 1000u), NSS_RS_OK);
    CHECK(x.taken);
    const uint8_t k_shut[] = { EV_ARM, EV_PW_ON, EV_PW_ON_BLE, EV_ACCEPT, EV_RUN,
                               EV_ASK_HOLD };
    for (size_t i = 0; i < sizeof k_shut; ++i) {
        CHECK(nsx_refuses(&x, k_shut[i]));
    }
    const uint8_t k_open[] = { EV_KA, EV_ASK_RELEASE, EV_RUN_END, EV_RESTART };
    for (size_t i = 0; i < sizeof k_open; ++i) {
        CHECK(!nsx_refuses(&x, k_open[i]));
    }
    /* 100ms at the earliest with the OFF answered, 500ms at the latest. */
    CHECK(!nsx_due(&x, 1099u, true));
    CHECK(nsx_due(&x, 1100u, true));
    CHECK(!nsx_due(&x, 1499u, false));
    CHECK(nsx_due(&x, 1500u, false));
    /* The clock's wrap does not shorten the wait. */
    nsx_t w = { false, 0u };
    CHECK_EQ(nsx_take(&w, &v, false, 0xFFFFFFF0u), NSS_RS_OK);
    CHECK(!nsx_due(&w, 0x20u, true));
    CHECK(nsx_due(&w, 0x80u, true));
}

TEST_CASE(language_and_brightness_take_their_choice_on_the_tap)
{
    int k = -1;
    int x;
    int y;
    nss_model_t m = on_page(NSS_PG_LANG);
    for (int b = 0; b < NSS_LANG_COUNT; ++b) {
        mid(nsm_btn_rect(NSS_PG_LANG, b), &x, &y);
        CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_LANG);
        CHECK_EQ(k, b);
    }
    m = on_page(NSS_PG_BRIGHT);
    mid(nsm_btn_rect(NSS_PG_BRIGHT, NSM_BR_UP), &x, &y);
    CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_BRIGHT);
    CHECK_EQ(k, 100);
    mid(nsm_btn_rect(NSS_PG_BRIGHT, NSM_BR_DOWN), &x, &y);
    CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_BRIGHT);
    CHECK_EQ(k, 50);
    /* At the ends the button does nothing. */
    m.ui.bright = NSU_BRIGHT_MIN;
    CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_NONE);
    m.ui.bright = NSU_BRIGHT_MAX;
    mid(nsm_btn_rect(NSS_PG_BRIGHT, NSM_BR_UP), &x, &y);
    CHECK_EQ(tap(&m, x, y, &k), NSS_ACT_NONE);
}

TEST_CASE(the_language_is_the_nodes_choice_or_the_linked_panels)
{
    CHECK_EQ(nss_lang_pick(NSS_LANG_PANEL, true, RCNODE_LANG_DE), RCNODE_LANG_DE);
    CHECK_EQ(nss_lang_pick(NSS_LANG_PANEL, true, RCNODE_LANG_EN), RCNODE_LANG_EN);
    /* No panel linked: English, as before the setting. */
    CHECK_EQ(nss_lang_pick(NSS_LANG_PANEL, false, RCNODE_LANG_DE), RCNODE_LANG_EN);
    /* The node's own choice wins over the panel's, linked or not. */
    CHECK_EQ(nss_lang_pick(NSS_LANG_EN, true, RCNODE_LANG_DE), RCNODE_LANG_EN);
    CHECK_EQ(nss_lang_pick(NSS_LANG_DE, true, RCNODE_LANG_EN), RCNODE_LANG_DE);
    CHECK_EQ(nss_lang_pick(NSS_LANG_DE, false, RCNODE_LANG_EN), RCNODE_LANG_DE);
    /* A value out of range counts as FROM THE PANEL. */
    CHECK_EQ(nss_lang_pick(9u, true, RCNODE_LANG_DE), RCNODE_LANG_DE);
    /* nss_build() applies it. */
    node_srv_view_t v;
    memset(&v, 0, sizeof v);
    nss_trace_t t;
    nss_trace_init(&t);
    nss_model_t m = on_page(NSS_PG_MENU);
    m.ui.lang_set = NSS_LANG_DE;
    nss_build(&m, &v, &t, RCNODE_LANG_EN);
    CHECK_EQ(m.lang, RCNODE_LANG_DE);
    CHECK_EQ(m.ui.page, NSS_PG_MENU);
    CHECK_EQ(m.ui.bright, 75u);
}

/** A RAM store: one value per key, what the last call saw. */
typedef struct {
    uint8_t lang;      /**< "lang" */
    uint8_t bright;    /**< "bright" */
    bool    has_lang;  /**< stored */
    bool    has_bright; /**< stored */
    bool    fail;      /**< every call fails */
    int     writes;    /**< set calls */
} fake_t;

/** @brief The fake's byte for a record.  @param f The fake.
 *  @param r The record.  @param has Receives its stored flag.
 *  @return The byte, NULL for another key. */
static uint8_t *slot(fake_t *f, const ncore_rec_t *r, bool **has)
{
    if (strcmp(r->ns, "srvui") != 0) {
        return NULL;
    }
    if (strcmp(r->key, "lang") == 0) {
        *has = &f->has_lang;
        return &f->lang;
    }
    if (strcmp(r->key, "bright") == 0) {
        *has = &f->has_bright;
        return &f->bright;
    }
    return NULL;
}

static ncore_read_t fake_get(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    fake_t *f = ctx;
    bool *has = NULL;
    const uint8_t *v = slot(f, r, &has);
    if (f->fail || v == NULL || n != 1u) {
        return NCORE_READ_ERROR;
    }
    if (!*has) {
        return NCORE_READ_NONE;
    }
    *(uint8_t *)buf = *v;
    return NCORE_READ_OK;
}

static bool fake_set(void *ctx, const ncore_rec_t *r, const void *buf, size_t n)
{
    fake_t *f = ctx;
    bool *has = NULL;
    uint8_t *v = slot(f, r, &has);
    f->writes++;
    if (f->fail || v == NULL || n != 1u) {
        return false;
    }
    *v = *(const uint8_t *)buf;
    *has = true;
    return true;
}

static bool fake_erase(void *ctx, const ncore_rec_t *r)
{
    (void)ctx;
    (void)r;
    return true;
}

TEST_CASE(the_settings_survive_a_restart_and_a_bad_value_loads_the_default)
{
    fake_t f;
    memset(&f, 0, sizeof f);
    const ncore_store_t s = { fake_get, fake_set, fake_erase, &f };
    nsu_t u;
    /* Nothing stored: FROM THE PANEL, 100%. */
    nsu_load(&s, &u);
    CHECK_EQ(u.lang_set, NSS_LANG_PANEL);
    CHECK_EQ(u.bright, NSU_BRIGHT_MAX);
    /* Saved, then loaded as after a restart. */
    CHECK(nsu_save_lang(&s, NSS_LANG_DE));
    CHECK(nsu_save_bright(&s, 50u));
    nsu_load(&s, &u);
    CHECK_EQ(u.lang_set, NSS_LANG_DE);
    CHECK_EQ(u.bright, 50u);
    /* Out of range: refused, nothing written. */
    const int w = f.writes;
    CHECK(!nsu_save_lang(&s, NSS_LANG_COUNT));
    CHECK(!nsu_save_bright(&s, 0u));
    CHECK(!nsu_save_bright(&s, 60u));
    CHECK(!nsu_save_bright(&s, 125u));
    CHECK_EQ(f.writes, w);
    /* A stored value out of range loads as the default. */
    f.lang = 7u;
    f.bright = 0u;
    nsu_load(&s, &u);
    CHECK_EQ(u.lang_set, NSS_LANG_PANEL);
    CHECK_EQ(u.bright, NSU_BRIGHT_MAX);
    f.bright = 30u;
    nsu_load(&s, &u);
    CHECK_EQ(u.bright, NSU_BRIGHT_MAX);
    /* A failing store: the defaults, and a save says so. */
    f.fail = true;
    nsu_load(&s, &u);
    CHECK_EQ(u.lang_set, NSS_LANG_PANEL);
    CHECK_EQ(u.bright, NSU_BRIGHT_MAX);
    CHECK(!nsu_save_lang(&s, NSS_LANG_EN));
}

TEST_CASE(brightness_steps_by_25_and_never_reaches_0)
{
    CHECK_EQ(nsu_bright_step(100u, true), 100u);
    CHECK_EQ(nsu_bright_step(100u, false), 75u);
    CHECK_EQ(nsu_bright_step(50u, false), 25u);
    CHECK_EQ(nsu_bright_step(25u, false), 25u);
    CHECK_EQ(nsu_bright_step(25u, true), 50u);
    /* A value that is no step counts as 100%. */
    CHECK_EQ(nsu_bright_step(0u, false), 75u);
    CHECK_EQ(nsu_bright_step(33u, true), 100u);
    CHECK(nsu_bright_ok(25u) && nsu_bright_ok(100u));
    CHECK(!nsu_bright_ok(0u) && !nsu_bright_ok(20u) && !nsu_bright_ok(110u));
}

TEST_CASE(a_drag_down_from_the_top_opens_nothing)
{
    int k = -1;
    nss_model_t m = on_page(NSS_PG_MAIN);
    CHECK_EQ(nss_act(&m, NSS_EV_DRAG, 200, 5, &k), NSS_ACT_NONE);
    CHECK_EQ(nss_act(&m, NSS_EV_DRAG, 20, 5, &k), NSS_ACT_NONE);
    m.ui.page = NSS_PG_MENU;
    CHECK_EQ(nss_act(&m, NSS_EV_DRAG, 200, 5, &k), NSS_ACT_NONE);
    m = on_page(NSS_PG_SPLASH);
    CHECK_EQ(nss_act(&m, NSS_EV_DRAG, 200, 5, &k), NSS_ACT_NONE);
}

TEST_CASE(the_pages_draw_and_redraw_only_on_a_change)
{
    static gfx_color_t fb[NSS_W * NSS_H];
    gfx_canvas_t c;
    gfx_canvas_init(&c, fb, NSS_W, NSS_H, 0);
    static const uint8_t k_pages[] = { NSS_PG_MENU, NSS_PG_INFO, NSS_PG_LANG, NSS_PG_BRIGHT };
    for (size_t i = 0; i < sizeof k_pages; ++i) {
        for (uint8_t L = 0; L < 2u; ++L) {
            nss_model_t m = on_page(k_pages[i]);
            m.lang = L;
            const uint32_t h = nsm_sum(&m);
            nsm_draw(&c, &m);
            CHECK_EQ(nsm_sum(&m), h);
            CHECK(nsm_title(&m)[0] != '\0');
        }
    }
    nss_model_t m = on_page(NSS_PG_MENU);
    const uint32_t h = nsm_sum(&m);
    m.rail_asked = true;   /* RESTART greys */
    CHECK(nsm_sum(&m) != h);
    m = on_page(NSS_PG_MENU);
    m.hold_on = NSS_HOLD_PEAKS;
    m.hold_pm = 400u;
    CHECK(nsm_sum(&m) != h);
}

/* The IOmcu's firmware rc (IDENTITY register 9, from 4.50) reaches the INFO
 * tab: "-rcN", nothing for a final release, "-rc?" when the IOmcu reports
 * none; a changed rc redraws the tab. */
TEST_CASE(the_iomcus_rc_reaches_the_model_and_its_text)
{
    char t[8];
    node_srv_rc_text(t, sizeof t, 3u);
    CHECK_STR_EQ(t, "-rc3");
    node_srv_rc_text(t, sizeof t, 255u);
    CHECK_STR_EQ(t, "-rc255");
    node_srv_rc_text(t, sizeof t, 0u);
    CHECK_STR_EQ(t, "");
    node_srv_rc_text(t, sizeof t, NODE_SRV_RC_UNKNOWN);
    CHECK_STR_EQ(t, "-rc?");
    node_srv_rc_text(t, 0u, 3u);              /* no room: nothing written */
    node_srv_rc_text(NULL, sizeof t, 3u);

    static node_srv_view_t v;
    nss_trace_t tr;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&tr);
    memset(&v, 0, sizeof v);
    v.board = 4u;
    v.identity[LINK_ID_HARDWARE] = 4u;
    v.identity[LINK_ID_PROTOCOL_MAJOR] = 4u;
    v.identity[LINK_ID_PROTOCOL_MINOR] = 50u;
    v.identity[LINK_ID_FIRMWARE_MINOR] = 24u;
    v.identity[LINK_ID_FIRMWARE_PATCH] = 1u;
    v.identity[LINK_ID_FIRMWARE_RC] = 3u;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_rc, (uint16_t)3u);
    CHECK_EQ(m.io_fw[2], 1u);
    v.identity[LINK_ID_FIRMWARE_RC] = NODE_SRV_RC_UNKNOWN;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_rc, (uint16_t)NODE_SRV_RC_UNKNOWN);

    m = on_page(NSS_PG_INFO);
    m.io_major = 4u;
    m.io_rc = 3u;
    const uint32_t hi = nsm_sum(&m);
    m.io_rc = 4u;
    CHECK(nsm_sum(&m) != hi);
    m.io_rc = NODE_SRV_RC_UNKNOWN;
    CHECK(nsm_sum(&m) != hi);
}

/* NODE INFO's IOMCU HEARTBEAT row: the model takes the view's verdict,
 * the page redraws when it moves and reads SEEN, NOT SEEN or --- in both
 * languages. */
TEST_CASE(node_info_shows_whether_the_iomcu_sees_the_heartbeat)
{
    static node_srv_view_t v;
    nss_trace_t tr;
    nss_model_t m = { .view = -1 };
    nss_trace_init(&tr);
    memset(&v, 0, sizeof v);
    v.board = 4u;
    v.identity[LINK_ID_HARDWARE] = 4u;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_hb, (uint8_t)NODE_SRV_HB_UNKNOWN);
    v.linked = true;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_hb, (uint8_t)NODE_SRV_HB_UNKNOWN);
    v.read_rows |= 1u << NODE_SRV_ROW_STATUS;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_hb, (uint8_t)NODE_SRV_HB_SEEN);
    v.status[LINK_ST_FAULTS] = (uint16_t)LINK_FAULT_HEARTBEAT;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_hb, (uint8_t)NODE_SRV_HB_NOT_SEEN);
    v.pol.iomcu_lost = true;
    nss_build(&m, &v, &tr, RCNODE_LANG_EN);
    CHECK_EQ(m.io_hb, (uint8_t)NODE_SRV_HB_UNKNOWN);

    CHECK_STR_EQ(nss_text(NSS_T_I_HB_SEEN, RCNODE_LANG_EN), "SEEN");
    CHECK_STR_EQ(nss_text(NSS_T_I_HB_NOT, RCNODE_LANG_EN), "NOT SEEN");
    CHECK_STR_EQ(nss_text(NSS_T_I_HB_NONE, RCNODE_LANG_EN), "---");
    CHECK_STR_EQ(nss_text(NSS_T_I_HB, RCNODE_LANG_EN), "IOMCU HEARTBEAT");
    CHECK_STR_EQ(nss_text(NSS_T_I_HB_SEEN, RCNODE_LANG_DE), "ERKANNT");
    CHECK_STR_EQ(nss_text(NSS_T_I_HB_NOT, RCNODE_LANG_DE), "NICHT ERKANNT");

    m = on_page(NSS_PG_INFO);
    m.io_hb = NODE_SRV_HB_UNKNOWN;
    const uint32_t a = nsm_sum(&m);
    m.io_hb = (uint8_t)NODE_SRV_HB_SEEN;
    const uint32_t b = nsm_sum(&m);
    m.io_hb = (uint8_t)NODE_SRV_HB_NOT_SEEN;
    const uint32_t c = nsm_sum(&m);
    CHECK(a != b && b != c && a != c);

    /* The row draws, differently for each verdict and each language. */
    static gfx_color_t px[NSS_W * NSS_H];
    gfx_canvas_t cv;
    gfx_canvas_init(&cv, px, NSS_W, NSS_H, 0);
    uint32_t sum[3][2];
    for (int h = 0; h < 3; ++h) {
        for (int l = 0; l < 2; ++l) {
            m.io_hb = (uint8_t)h;
            m.lang = (uint8_t)(l == 0 ? RCNODE_LANG_EN : RCNODE_LANG_DE);
            nsm_draw(&cv, &m);
            uint32_t s = 2166136261u;
            for (int y = 168; y < 184; ++y) {
                for (int x = 0; x < NSS_W; ++x) {
                    s = (s ^ (uint32_t)px[y * NSS_W + x]) * 16777619u;
                }
            }
            sum[h][l] = s;
        }
    }
    CHECK(sum[0][0] != sum[1][0] && sum[1][0] != sum[2][0] && sum[0][0] != sum[2][0]);
    CHECK(sum[1][0] != sum[1][1] && sum[2][0] != sum[2][1]);
}

static gfx_rect_t s_ink[64];
static int s_inks;
static void watch(const gfx_canvas_t *c, gfx_rect_t ink)
{
    (void)c;
    if (s_inks < 64) {
        s_ink[s_inks++] = ink;
    }
}

/* NODE INFO's LINK row names the paired panel beside its word, 16
 * characters at the most, and is drawn again when the name comes. */
TEST_CASE(node_info_names_the_panel_on_the_link)
{
    static gfx_color_t px[NSS_W * NSS_H];
    gfx_canvas_t cv;
    gfx_canvas_init(&cv, px, NSS_W, NSS_H, 0);
    for (uint8_t l = 0u; l < 2u; ++l) {
        for (uint8_t link = 0u; link <= (uint8_t)NSS_LINK_IOMCU_LOST; ++link) {
            nss_model_t m = on_page(NSS_PG_INFO);
            m.lang = l;
            m.link = link;
            const uint32_t before = nsm_sum(&m);
            int wide[2];
            for (int k = 0; k < 2; ++k) {
                (void)snprintf(m.who, sizeof m.who, "%s", k == 0 ? "" : "WWWWWWWWWWWWWWWW");
                s_inks = 0;
                gfx_text_watch(watch);
                nsm_draw(&cv, &m);
                gfx_text_watch(NULL);
                wide[k] = 0;
                for (int i = 0; i < s_inks; ++i) {
                    CHECK(s_ink[i].x >= 0 && s_ink[i].x + s_ink[i].w <= NSS_W);
                    wide[k] += s_ink[i].w;
                }
            }
            CHECK(nsm_sum(&m) != before);
            CHECK(wide[1] >= wide[0] + 16 * 6);
        }
    }
}

/* The overview's title: the servo node by either board, SERVO NODE(9x) once
 * IDENTITY reads board 4; the longest one fits beside a panel's name of 16
 * characters in the large face. */
TEST_CASE(the_title_names_the_servo_node_9x_on_board_4)
{
    nss_model_t m;
    memset(&m, 0, sizeof m);
    m.lang = RCNODE_LANG_EN;
    CHECK_STR_EQ(nsm_title(&m), "SERVO NODE");
    m.board = 3u;
    CHECK_STR_EQ(nsm_title(&m), "SERVO NODE");
    m.board = 4u;
    CHECK_STR_EQ(nsm_title(&m), "SERVO NODE(9x)");
    m.lang = RCNODE_LANG_DE;
    CHECK_STR_EQ(nsm_title(&m), "SERVO MODUL(9x)");
    const int who_x = NSS_PILL_X - 5 - 16 * 6;
    const int room = who_x - (NSS_LINK_X - NSS_DOT_X) - 6 - NSS_TITLE_X;
    CHECK(gfx_text_width(&gfx_font_8x16, nsm_title(&m), 1) <= room);
    m.ui.page = NSS_PG_MENU;
    CHECK_STR_EQ(nsm_title(&m), "MENÜ");
}

int main(void)
{
    RUN(node_info_names_the_panel_on_the_link);
    RUN(every_button_is_a_finger_tall_and_wide);
    RUN(back_is_the_foot_button_of_every_page_but_the_overview);
    RUN(menu_buttons_open_their_pages_and_the_holds_need_2s);
    RUN(restart_waits_for_safe_with_the_rail_and_every_port_off);
    RUN(restart_is_judged_on_the_live_view_and_agrees_with_the_button);
    RUN(a_restart_taken_refuses_every_on_arm_and_run_and_restarts_after_the_off);
    RUN(language_and_brightness_take_their_choice_on_the_tap);
    RUN(the_language_is_the_nodes_choice_or_the_linked_panels);
    RUN(the_settings_survive_a_restart_and_a_bad_value_loads_the_default);
    RUN(brightness_steps_by_25_and_never_reaches_0);
    RUN(a_drag_down_from_the_top_opens_nothing);
    RUN(the_pages_draw_and_redraw_only_on_a_change);
    RUN(the_iomcus_rc_reaches_the_model_and_its_text);
    RUN(node_info_shows_whether_the_iomcu_sees_the_heartbeat);
    RUN(the_title_names_the_servo_node_9x_on_board_4);
    return test_summary("node_srv_menu");
}
