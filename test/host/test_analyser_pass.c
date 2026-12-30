/**
 * @file
 * @brief The RECEIVER screen's pass-through part (analyser_pass.c): the switch
 *         in the footer's middle slot, its refusals, OFF on the press, the
 *         state and reason in the right slot, and the list of mapped outputs on
 *         RAW DATA.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdlib.h>
#include <string.h>

#include "button_look.h"
#include "greatest.h"
#include "rx_bound.h"

#include "analyser_pass.h"
#include "analyser_screen.h"
#include "instruments_spots.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_map.h"
#include "rxbus_auto.h"
#include "servo_screen.h"
#include "splash_screen.h"
#include "settings.h"
#include "out_bind.h"
#include "outputs_screen.h"
#include "ui_footer.h"
#include "ui_text.h"
#include "ui_theme.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "../../shared/ui/receiver/analyser_pass_test.h"

#define W UI_PANEL_W
#define H UI_PANEL_H

static gfx_color_t *fb;
static gfx_canvas_t cv;
static const ui_screen_t *scr;

static void clear_cmd(void)
{
    (void)rx_pass_cmd_poll(NULL, NULL);
}

static rx_pass_feed_t base(void)
{
    rx_pass_feed_t f;

    memset(&f, 0, sizeof(f));
    f.up = true;
    f.has_page = true;
    f.known = true;
    return f;
}

static void fresh(void)
{
    rx_pass_feed_t f = base();

    if (fb == NULL) {
        fb = calloc((size_t)W * H, sizeof(gfx_color_t));
        REQUIRE_ALLOC(fb);
    }
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    gfx_canvas_init(&cv, fb, W, H, W);
    ui_theme_set(UI_THEME_DARK);
    ui_text_set_language(UI_LANG_EN);
    for (unsigned k = 0u; k < 16u; ++k) {
        settings_set((setting_id_t)((unsigned)SET_RXP_MAP0 + k), 0.0f);
    }
    rx_bound_mapped();
    rxp_ui_feed(&f);
    clear_cmd();
    analyser_pass_cancel();
    (void)analyser_pass_changed();
    scr = analyser_screen();
    scr->reset();
    analyser_pass_reset();
}

static touch_event_t at(touch_event_type_t t, gfx_rect_t r, uint8_t id)
{
    touch_event_t e = { t, { id, (int16_t)(r.x + r.w / 2), (int16_t)(r.y + r.h / 2), 40 }, 0u };

    return e;
}

static bool tap_switch(uint8_t port, uint8_t bus)
{
    const gfx_rect_t r = analyser_pass_switch_rect();
    touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);
    touch_event_t u = at(TOUCH_EVENT_UP, r, 1u);
    const bool a = analyser_pass_event(&d, port, bus);
    const bool b = analyser_pass_event(&u, port, bus);

    return a && b;
}

static long ink(gfx_rect_t r)
{
    long n = 0;

    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            n += fb[(size_t)y * W + (size_t)x] != ui_theme_color(UI_C_BG);
        }
    }
    return n;
}

TEST_CASE(the_switch_is_the_footers_right_slot)
{
    const gfx_rect_t r = analyser_pass_switch_rect();
    const gfx_rect_t m = ui_footer_rect(UI_FOOTER_SETTINGS);

    CHECK(r.x == m.x && r.y == m.y && r.w == m.w && r.h == m.h);
    CHECK(r.h >= 48);
    /* The middle slot, ARM's, is no switch: a tap there asks nothing. */
    uint8_t port = 9u, bus = 9u;
    fresh();
    const touch_event_t d = at(TOUCH_EVENT_DOWN, ui_footer_rect(UI_FOOTER_HOLD), 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, ui_footer_rect(UI_FOOTER_HOLD), 1u);
    CHECK(!analyser_pass_event(&d, 2u, 0u));
    CHECK(!analyser_pass_event(&u, 2u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 0u);
}

/* The switch in every state, its label, its colour and its press together:
 * the label is what the press does, green ON, red OFF, grey for an ON that
 * is refused.  An ON acts on the release, an OFF on the press. */
TEST_CASE(the_switch_says_what_its_press_does_in_every_state)
{
    static const struct {
        bool want, enabled, armed, down;
        uint8_t state;
        ui_action_t look;
    } k[] = {
        { false, false, false, false, LINK_RXP_OFF, UI_ACTION_AVAILABLE },
        { false, false, true,  false, LINK_RXP_OFF, UI_ACTION_REFUSED },
        { false, false, false, true,  LINK_RXP_OFF, UI_ACTION_REFUSED },
        { true,  false, false, false, LINK_RXP_OFF, UI_ACTION_ACTIVE },
        { true,  true,  false, false, LINK_RXP_WAIT, UI_ACTION_ACTIVE },
        { true,  true,  false, false, LINK_RXP_LIVE, UI_ACTION_ACTIVE },
        { true,  true,  true,  false, LINK_RXP_LIVE, UI_ACTION_ACTIVE },
        { false, true,  false, false, LINK_RXP_LIVE, UI_ACTION_ACTIVE },
        { true,  true,  false, false, LINK_RXP_FAILSAFE, UI_ACTION_ACTIVE },
    };
    const gfx_rect_t r = analyser_pass_switch_rect();
    const touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, r, 1u);

    for (int lang = 0; lang < 2; ++lang) {
        for (size_t i = 0; i < sizeof(k) / sizeof(k[0]); ++i) {
            rx_pass_feed_t f = base();
            const bool on = k[i].look == UI_ACTION_ACTIVE;

            fresh();
            ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
            f.want_on = k[i].want;
            f.enabled = k[i].enabled;
            f.armed = k[i].armed;
            f.up = !k[i].down;
            f.state = k[i].state;
            rxp_ui_feed(&f);
            analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
            CHECK(button_looks(fb, r, on ? TR(RXP_SWITCH_OFF)
                                         : TR(RXP_SWITCH_ON),
                               k[i].look, UI_FONT_BODY));
            (void)rx_pass_cmd_poll(NULL, NULL);
            CHECK(analyser_pass_event(&d, 0u, (uint8_t)RXBUS_SBUS));
            CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), on ? 2u : 0u);
            (void)analyser_pass_event(&u, 0u, (uint8_t)RXBUS_SBUS);
            if (k[i].look == UI_ACTION_AVAILABLE) {
                CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
            }
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_tap_on_the_switch_asks_for_on_on_the_chosen_port_and_bus)
{
    uint8_t port = 9u, bus = 9u;

    fresh();
    CHECK(tap_switch(2u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 1u);
    CHECK_EQ(port, 2u);
    CHECK_EQ(bus, 0u);
    CHECK(tap_switch(3u, 2u));
    CHECK_EQ(rx_pass_cmd_poll(&port, &bus), 1u);
    CHECK_EQ(bus, 2u);
}

TEST_CASE(on_acts_on_the_release_and_only_on_a_tap_that_ends_on_the_switch)
{
    const gfx_rect_t r = analyser_pass_switch_rect();
    touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);
    touch_event_t up_off = at(TOUCH_EVENT_UP, (gfx_rect_t){ 10, 10, 10, 10 }, 1u);
    touch_event_t up_other = at(TOUCH_EVENT_UP, r, 2u);

    fresh();
    CHECK(analyser_pass_event(&d, 0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);          /* not on the press */
    CHECK(analyser_pass_event(&up_off, 0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);          /* the finger left */
    CHECK(analyser_pass_event(&d, 0u, 0u));
    CHECK(!analyser_pass_event(&up_other, 0u, 0u));      /* another contact */
    analyser_pass_cancel();
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
}

TEST_CASE(a_press_outside_the_switch_is_not_its_event)
{
    touch_event_t d = at(TOUCH_EVENT_DOWN, (gfx_rect_t){ 100, 100, 10, 10 }, 1u);
    touch_event_t m = at(TOUCH_EVENT_MOVE, (gfx_rect_t){ 100, 100, 10, 10 }, 1u);

    fresh();
    CHECK(!analyser_pass_event(&d, 0u, 0u));
    CHECK(!analyser_pass_event(&m, 0u, 0u));
}

TEST_CASE(off_acts_on_the_press_and_is_never_refused)
{
    rx_pass_feed_t f = base();
    const gfx_rect_t r = analyser_pass_switch_rect();
    touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);

    fresh();
    f.want_on = true;
    f.armed = true;                      /* even armed */
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
    f.want_on = false;
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    CHECK(analyser_pass_event(&d, 0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
}

TEST_CASE(an_on_that_cannot_work_is_refused_and_says_why)
{
    rx_pass_feed_t f = base();

    fresh();
    f.up = false;
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
    f.up = true;
    f.has_page = false;
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
    f.has_page = true;
    f.armed = true;
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, 0u));
    /* Posted for the link module to end with its reason (RXP_R_ARMED). */
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    f.armed = false;
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, (uint8_t)RXBUS_EXBUS));         /* not on outputs */
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    CHECK(tap_switch(0u, 0u));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
}

TEST_CASE(ppm_is_offered_to_an_iomcu_of_4_58_and_refused_before_it)
{
    rx_pass_feed_t f = base();

    fresh();
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, (uint8_t)RXBUS_PPM));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    /* The page of an IOmcu before 4.58 refuses bus 7: the tap asks nothing. */
    f.ppm_old = true;
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, (uint8_t)RXBUS_PPM));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);          /* the link refuses it */
    /* S.BUS and SUMD are still taken by the same IOmcu. */
    CHECK(tap_switch(0u, (uint8_t)RXBUS_SBUS));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    CHECK(tap_switch(0u, (uint8_t)RXBUS_SUMD));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    /* A bus the IOmcu does not decode at all is refused as before. */
    CHECK(tap_switch(0u, (uint8_t)RXBUS_EXBUS));
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    CHECK(strstr(TR(RXP_REFUSE_PPM_OLD), "4.58") != NULL);
    CHECK(strstr(TR(RXP_REFUSE_BUS), "PPM") != NULL);
    ui_text_set_language(UI_LANG_DE);
    CHECK(strstr(TR(RXP_REFUSE_PPM_OLD), "4.58") != NULL);
    CHECK(strstr(TR(RXP_REFUSE_BUS), "PPM") != NULL);
}

/** @brief The router on RECEIVER, a screen with the band. */
static void on_receiver(void)
{
    ui_router_init();
    for (int i = 0; i < SPLASH_STEP_COUNT; ++i) {
        splash_screen_set((splash_step_t)i, SPLASH_OK, "");
    }
    ui_router_tick(2.0f);
    ui_router_goto(SCREEN_OVERVIEW);
    ui_router_goto(SCREEN_ANALYSER);
}

/* A tap for CRSF: an ON to an IOmcu of 4.60; with an older one a notice that
 * names CRSF and 4.60, and the ON the link module refuses. */
TEST_CASE(crsf_is_offered_to_an_iomcu_of_4_60_and_refused_before_it)
{
    on_receiver();
    for (int lang = 0; lang < 2; ++lang) {
        rx_pass_feed_t f = base();
        uint8_t bus = 0u;

        fresh();
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        rxp_ui_feed(&f);
        ui_router_set_alert(NULL);
        CHECK(tap_switch(0u, (uint8_t)RXBUS_CRSF));
        CHECK_EQ(rx_pass_cmd_poll(NULL, &bus), 1u);
        CHECK_EQ(bus, (uint8_t)RXBUS_CRSF);
        CHECK(ui_router_alert() == NULL);
        f.crsf_old = true;
        rxp_ui_feed(&f);
        CHECK(tap_switch(0u, (uint8_t)RXBUS_CRSF));
        CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
        CHECK(ui_router_alert() != NULL
              && strcmp(ui_router_alert(), TR(RXP_REFUSE_CRSF_OLD)) == 0);
        CHECK(strstr(TR(RXP_REFUSE_CRSF_OLD), "CRSF") != NULL);
        CHECK(strstr(TR(RXP_REFUSE_CRSF_OLD), "4.60") != NULL);
        CHECK(strstr(TR(RXP_REFUSE_BUS), "CRSF") != NULL);
    }
    ui_router_set_alert(NULL);
    ui_text_set_language(UI_LANG_EN);
}

/* AUTO chosen: the screen asks for the bus the search has found, and for none
 * while it searches, with a notice that says so. */
TEST_CASE(with_auto_an_on_asks_for_the_bus_found_and_is_refused_before)
{
    static const uint8_t k_bus[] = {
        (uint8_t)RXBUS_SBUS, (uint8_t)RXBUS_SUMD, (uint8_t)RXBUS_CRSF,
        (uint8_t)RXBUS_PPM
    };
    const gfx_rect_t r = analyser_pass_switch_rect();
    const touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);
    const touch_event_t u = at(TOUCH_EVENT_UP, r, 1u);

    for (int lang = 0; lang < 2; ++lang) {
        for (unsigned k = 0u; k < 4u; ++k) {
            rx_pass_feed_t f = base();
            rx_link_feed_t l;
            uint8_t bus = 0u;

            fresh();
            ui_router_goto(SCREEN_ANALYSER);
            ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
            settings_set(SET_RX_BUS, (float)RXBUS_CHOICE_AUTO);
            rxp_ui_feed(&f);
            memset(&l, 0, sizeof(l));
            l.status = (uint8_t)RX_LINK_S_RUN;
            l.bus = l.open_bus = k_bus[k];
            l.auto_state = (uint8_t)RXBUS_AUTO_TRYING;
            analyser_screen_feed(&l);
            ui_router_set_alert(NULL);
            scr->event(&d);
            scr->event(&u);
            CHECK_EQ(rx_pass_cmd_poll(NULL, &bus), 1u);
            CHECK_EQ(bus, RXBUS_AUTO_ASK);
            CHECK(ui_router_alert() != NULL
                  && strcmp(ui_router_alert(), TR(RXP_REFUSE_NO_BUS)) == 0);
            ui_router_set_alert(NULL);
            l.auto_state = (uint8_t)RXBUS_AUTO_FOUND;
            l.silent = true;            /* found, and quiet since */
            analyser_screen_feed(&l);
            scr->event(&d);
            scr->event(&u);
            CHECK_EQ(rx_pass_cmd_poll(NULL, &bus), 1u);
            CHECK_EQ(bus, k_bus[k]);
            CHECK(ui_router_alert() == NULL);
            /* A bus chosen is asked for whatever the line reports. */
            settings_set(SET_RX_BUS, (float)(RXBUS_SUMD + 1));
            scr->event(&d);
            scr->event(&u);
            CHECK_EQ(rx_pass_cmd_poll(NULL, &bus), 1u);
            CHECK_EQ(bus, RXBUS_SUMD);
        }
    }
    settings_set(SET_RX_BUS, (float)RXBUS_CHOICE_AUTO);
    ui_text_set_language(UI_LANG_EN);
    ui_router_set_alert(NULL);
}

/* The panel's side of a tap: the link module takes the posted command, the
 * control task serves it, and the feed goes back to the screen.  The IOmcu
 * answers every read with zeros and counts every write. */
static unsigned g_link_writes;

static int xchg_zero(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    if (x->write) {
        ++g_link_writes;
    } else {
        memset(regs, 0, (size_t)x->n * sizeof(regs[0]));
    }
    return RX_LINK_ACK;
}

static uint32_t no_stops(void)
{
    return 0u;
}

/* A tap on the switch for @p bus with the IOmcu at @p minor and the bench
 * ARMED or not; returns the footer's reason text. */
static const char *tap_through_link(uint16_t minor, bool armed, uint8_t bus,
                                    rx_pass_link_t *l, char *buf, size_t cap)
{
    rx_pass_feed_t f;
    uint8_t port = 0u;
    uint8_t cbus = 0u;
    uint16_t map[LINK_RP_CHANNELS];

    fresh();
    memset(map, 0, sizeof(map));
    g_link_writes = 0u;
    rx_pass_link_init(l);
    rx_pass_told(l);
    rx_pass_link_set_stop_source(l, no_stops);
    rx_pass_link_came_up(l, minor, LINK_CAP_RECEIVER);
    rx_pass_link_set_armed(l, armed);
    rx_pass_link_feed(l, &f);
    rxp_ui_feed(&f);
    CHECK(tap_switch(0u, bus));
    const unsigned cmd = rx_pass_cmd_poll(&port, &cbus);

    if (cmd != 0u) {
        rx_pass_link_ask(l, cmd, port, cbus, map, false, 1000u);
    }
    for (uint32_t t = 1000u; t < 1400u; t += 5u) {
        (void)rx_pass_link_service(l, t, !armed, false, xchg_zero, NULL);
    }
    rx_pass_link_feed(l, &f);
    rxp_ui_feed(&f);
    CHECK(!f.want_on);
    CHECK(!rx_pass_link_wants_line(l));
    (void)rxp_reason_text(&f, buf, cap);
    return buf;
}

TEST_CASE(a_tap_on_ppm_with_an_iomcu_before_4_58_names_the_reason_in_the_footer_and_writes_nothing)
{
    rx_pass_link_t l;
    char buf[48];

    for (int lang = 0; lang < 2; ++lang) {
        (void)tap_through_link(57u, false, (uint8_t)RXBUS_PPM, &l, buf,
                               sizeof(buf));
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        (void)rxp_reason_text(rxp_ui_state(), buf, sizeof(buf));
        CHECK(strstr(buf, "PPM") != NULL);
        CHECK(strstr(buf, "4.58") != NULL);
        CHECK_EQ(strcmp(buf, TR(RXP_WHY_PPM_OLD)), 0);
        CHECK_EQ(rxp_ui_state()->reason, (uint8_t)RXP_R_PPM_OLD);
        CHECK_EQ(g_link_writes, 0u);
    }
    ui_text_set_language(UI_LANG_EN);
    /* 4.58 is asked: the same tap holds the line and sends ENABLE later. */
    {
        rx_pass_feed_t f;
        uint8_t port = 0u;
        uint8_t cbus = 0u;
        const uint16_t map[LINK_RP_CHANNELS] = { 0u };

        fresh();
        rx_pass_link_init(&l);
        rx_pass_told(&l);
        rx_pass_link_set_stop_source(&l, no_stops);
        rx_pass_link_came_up(&l, 58u, LINK_CAP_RECEIVER);
        rx_pass_link_feed(&l, &f);
        rxp_ui_feed(&f);
        CHECK(tap_switch(0u, (uint8_t)RXBUS_PPM));
        const unsigned cmd = rx_pass_cmd_poll(&port, &cbus);

        CHECK_EQ(cmd, 1u);
        rx_pass_link_ask(&l, cmd, port, cbus, map, false, 1000u);
        CHECK(rx_pass_link_wants_line(&l));
    }
}

TEST_CASE(a_tap_with_the_bench_armed_names_the_reason_in_the_footer_and_writes_nothing)
{
    rx_pass_link_t l;
    char buf[48];

    (void)tap_through_link(58u, true, (uint8_t)RXBUS_SBUS, &l, buf,
                           sizeof(buf));
    CHECK_EQ(strcmp(buf, TR(RXP_WHY_ARMED)), 0);
    CHECK_EQ(rxp_ui_state()->reason, (uint8_t)RXP_R_ARMED);
    CHECK_EQ(g_link_writes, 0u);
}

TEST_CASE(a_tap_on_a_bus_the_iomcu_does_not_decode_names_the_reason_and_writes_nothing)
{
    rx_pass_link_t l;
    char buf[48];

    (void)tap_through_link(60u, false, (uint8_t)RXBUS_EXBUS, &l, buf,
                           sizeof(buf));
    CHECK_EQ(strcmp(buf, TR(RXP_WHY_REFUSED)), 0);
    CHECK_EQ(rxp_ui_state()->reason, (uint8_t)RXP_R_REFUSED);
    CHECK_EQ(g_link_writes, 0u);
}

TEST_CASE(every_reason_an_ask_can_end_with_has_a_footer_text_of_its_own)
{
    rx_pass_feed_t f = base();
    char seen[(unsigned)RXP_R_COUNT][48];

    fresh();
    ui_text_set_language(UI_LANG_EN);
    for (unsigned r = 1u; r < (unsigned)RXP_R_COUNT; ++r) {
        f.reason = (uint8_t)r;
        CHECK(rxp_reason_text(&f, seen[r], sizeof(seen[r])));
        /* Not the idle line, and no two reasons share a text. */
        CHECK(strcmp(seen[r], TR(RXP_WHY_IDLE)) != 0);
        for (unsigned q = 1u; q < r; ++q) {
            CHECK(strcmp(seen[r], seen[q]) != 0);
        }
    }
}

TEST_CASE(the_changed_flag_follows_the_report_the_map_and_the_press)
{
    rx_pass_feed_t f = base();

    fresh();
    CHECK(!analyser_pass_changed());
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_WAIT;
    rxp_ui_feed(&f);
    CHECK(analyser_pass_changed());
    CHECK(!analyser_pass_changed());
    CHECK(rxp_map_set(0u, 2u));
    CHECK(analyser_pass_changed());
    {
        const gfx_rect_t r = analyser_pass_switch_rect();
        touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);

        f.enabled = false;
        rxp_ui_feed(&f);
        (void)analyser_pass_changed();
        CHECK(analyser_pass_event(&d, 0u, 0u));
        CHECK(analyser_pass_changed());                  /* the press shows */
        analyser_pass_cancel();
        CHECK(analyser_pass_changed());
    }
}

TEST_CASE(the_footer_draws_the_switch_and_the_state_in_both_languages)
{
    rx_pass_feed_t f = base();
    const gfx_rect_t sw = analyser_pass_switch_rect();
    const gfx_rect_t st = ui_footer_rect(UI_FOOTER_HOLD);

    fresh();
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
        analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
        CHECK(ink(sw) > 500);
        CHECK(ink(st) > 20);
    }
    ui_text_set_language(UI_LANG_EN);
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    /* On: red, the word a press does is OFF. */
    CHECK(fb[(size_t)(sw.y + 4) * W + (size_t)(sw.x + 40)]
          == ui_theme_color(UI_C_DANGER_FILL));
    CHECK_STR_EQ(TR(RXP_SWITCH_OFF), "PASS-THROUGH OFF");
    CHECK_STR_EQ(TR(RXP_SWITCH_ON), "PASS-THROUGH ON");
    /* Off: green while an ON would be taken, grey with a bus it is not. */
    f.enabled = false;
    f.want_on = false;
    rxp_ui_feed(&f);
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
    CHECK(fb[(size_t)(sw.y + 4) * W + (size_t)(sw.x + 40)]
          == ui_theme_color(UI_C_OK));
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_AUTO_ASK);
    CHECK(fb[(size_t)(sw.y + 4) * W + (size_t)(sw.x + 40)]
          != ui_theme_color(UI_C_OK));
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_FAILSAFE;
    rxp_ui_feed(&f);
    analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
}

TEST_CASE(the_list_names_each_mapped_output_and_says_when_none_is)
{
    rx_pass_feed_t f = base();
    const gfx_rect_t area = { 308, 78, 440, 240 };

    fresh();
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_list(&cv, 308, 78);
    CHECK(ink(area) > 100);
    CHECK(rxp_map_set(0u, 3u));
    CHECK(rxp_map_set(1u, (uint16_t)(4u | LINK_RP_MAP_REVERSE)));
    CHECK(rxp_map_set(15u, 16u));
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    f.pulsing = 0x0001u;
    rxp_ui_feed(&f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_list(&cv, 308, 78);
    CHECK(ink(area) > 300);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK(rxp_map_set(k, (uint16_t)(k + 1u)));
    }
    ui_text_set_language(UI_LANG_DE);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    analyser_pass_draw_list(&cv, 308, 78);
    CHECK(ink(area) > 600);
}

/* Pins: the list draws inside analyser_pass_list_rect() for 0 to 16 mapped
 * outputs in both languages, and the rectangle has the height of its rows
 * and two columns past 8. */
TEST_CASE(the_list_draws_inside_its_rectangle)
{
    static const ui_lang_t langs[] = { UI_LANG_EN, UI_LANG_DE };
    rx_pass_feed_t f = base();
    gfx_rect_t r;

    CHECK_EQ(analyser_pass_list_rect(308, 78, 0u).h, 28 + 16);
    CHECK_EQ(analyser_pass_list_rect(308, 78, 1u).h, 28 + 16);
    CHECK_EQ(analyser_pass_list_rect(308, 78, 2u).h, 28 + 24 + 16);
    CHECK_EQ(analyser_pass_list_rect(308, 78, 8u).h, 28 + 7 * 24 + 16);
    CHECK_EQ(analyser_pass_list_rect(308, 78, 9u).h, 28 + 7 * 24 + 16);
    CHECK_EQ(analyser_pass_list_rect(308, 78, 16u).h, 28 + 7 * 24 + 16);
    r = analyser_pass_list_rect(308, 78, 8u);
    CHECK(r.w >= 27 * 8);
    CHECK(r.w < 220 + 27 * 8);
    r = analyser_pass_list_rect(308, 78, 9u);
    CHECK_EQ(r.w, 220 + 27 * 8);
    CHECK(analyser_pass_list_rect(308, 78, 0u).w > 27 * 8);
    CHECK_EQ(r.x, 308);
    CHECK_EQ(r.y, 78);
    for (unsigned lg = 0u; lg < 2u; ++lg) {
        for (unsigned n = 0u; n <= 16u; ++n) {
            int outside = 0;

            fresh();
            ui_text_set_language(langs[lg]);
            for (unsigned k = 0u; k < n; ++k) {
                /* FAILSAFE and REV: the widest a row could be. */
                CHECK(rxp_map_set(k, (uint16_t)((k + 1u)
                                                | LINK_RP_MAP_REVERSE)));
            }
            f.enabled = true;
            f.state = (uint8_t)LINK_RXP_FAILSAFE;
            rxp_ui_feed(&f);
            r = analyser_pass_list_rect(308, 78, n);
            memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
            analyser_pass_draw_list(&cv, 308, 78);
            for (int y = 0; y < H; ++y) {
                for (int x = 0; x < W; ++x) {
                    const bool in = x >= r.x && x < r.x + r.w && y >= r.y
                                    && y < r.y + r.h;

                    outside += !in && fb[y * W + x] != 0;
                }
            }
            CHECK_EQ(outside, 0);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

/* Pins: a row has 27 cells.  With FAILSAFE, a GPIO and a channel of two
 * digits REV has no room and is left out; with a channel of one digit it
 * stands. */
TEST_CASE(a_row_without_room_for_rev_leaves_it_out)
{
    const gfx_rect_t area = { 308, 78, 440, 240 };
    rx_pass_feed_t f = base();
    bind_reading_t r;
    outbind_t b;
    uint8_t servo = 0u;
    char name[8];
    long ink_rev[2];

    fresh();
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            servo = p;
        }
    }
    outbind_init(&b);
    outbind_set_board(&b, OUTBIND_BOARD_PICO_HEADER);
    outbind_set_proto(&b, servo);
    CHECK(outbind_toggle(&b, outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 13u)));
    memset(&r, 0, sizeof(r));
    r.state = BIND_READ_OK;
    r.bind = b;
    outputs_screen_set_reading(&r);
    rxp_out_name(0u, name, sizeof(name));
    CHECK_STR_EQ(name, "GPIO 13");
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_FAILSAFE;
    rxp_ui_feed(&f);
    for (unsigned c = 0u; c < 2u; ++c) {
        const uint16_t ch = c == 0u ? 16u : 6u;

        for (unsigned i = 0u; i < 2u; ++i) {
            CHECK(rxp_map_set(0u, (uint16_t)(ch
                                             | (i == 1u ? LINK_RP_MAP_REVERSE
                                                        : 0u))));
            gfx_fill_rect(&cv, 0, 0, W, H, ui_theme_color(UI_C_BG));
            analyser_pass_draw_list(&cv, area.x, area.y);
            ink_rev[i] = ink(area);
        }
        if (c == 0u) {
            CHECK_EQ(ink_rev[0], ink_rev[1]);
        } else {
            CHECK(ink_rev[1] > ink_rev[0]);
        }
    }
    r.state = BIND_READ_NONE;
    outputs_screen_set_reading(&r);
}

TEST_CASE(the_endpoints_are_asked_only_while_the_list_is_on_screen)
{
    rx_pass_feed_t f = base();
    touch_event_t d, u;

    fresh();
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    scr->enter();
    scr->tick(0.016f);
    CHECK(!rx_pass_ends_poll());                 /* CHANNELS, nothing mapped */
    CHECK(rxp_map_set(0u, 1u));
    scr->tick(0.016f);
    CHECK(!rx_pass_ends_poll());                 /* mapped, but the lanes shown */
    d = at(TOUCH_EVENT_DOWN, (gfx_rect_t){ AN_TAB_X(1) - 10, IN_TAB_Y - 10, 20, 20 }, 1u);
    u = at(TOUCH_EVENT_UP, (gfx_rect_t){ AN_TAB_X(1) - 10, IN_TAB_Y - 10, 20, 20 }, 1u);
    scr->event(&d);
    scr->event(&u);
    scr->tick(0.016f);
    CHECK(rx_pass_ends_poll());                  /* RAW DATA, one output mapped */
    CHECK(rxp_map_set(0u, 0u));
    scr->tick(0.016f);
    CHECK(!rx_pass_ends_poll());                 /* nothing to show */
    CHECK(rxp_map_set(0u, 1u));
    scr->tick(0.016f);
    CHECK(rx_pass_ends_poll());
    scr->leave();
    CHECK(!rx_pass_ends_poll());
}

TEST_CASE(off_and_disarm_act_on_the_press_under_an_open_list_or_a_held_control)
{
    rx_pass_feed_t f = base();
    servo_cmd_t c;
    const gfx_rect_t face = { 325, 8, 130, 48 };
    const gfx_rect_t sw = analyser_pass_switch_rect();
    const gfx_rect_t arm = ui_footer_rect(UI_FOOTER_HOLD);
    touch_event_t d, u;

    fresh();
    f.enabled = true;
    f.want_on = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    scr->enter();
    scr->render(&cv, 0);
    /* The bus list open: OFF still acts on its press. */
    d = at(TOUCH_EVENT_DOWN, face, 1u);
    u = at(TOUCH_EVENT_UP, face, 1u);
    scr->event(&d);
    scr->event(&u);
    d = at(TOUCH_EVENT_DOWN, sw, 2u);
    scr->event(&d);
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
    u = at(TOUCH_EVENT_UP, sw, 2u);
    scr->event(&u);
    /* A control held by another finger: the same. */
    fresh();
    rxp_ui_feed(&f);
    scr->enter();
    d = at(TOUCH_EVENT_DOWN, face, 1u);
    scr->event(&d);
    d = at(TOUCH_EVENT_DOWN, sw, 2u);
    scr->event(&d);
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);
    scr->cancel();
    /* DISARM, under an open list and under a held control. */
    f.armed = true;
    f.armed_own = true;
    fresh();
    rxp_ui_feed(&f);
    scr->enter();
    d = at(TOUCH_EVENT_DOWN, face, 1u);
    u = at(TOUCH_EVENT_UP, face, 1u);
    scr->event(&d);
    scr->event(&u);
    d = at(TOUCH_EVENT_DOWN, arm, 2u);
    scr->event(&d);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    fresh();
    rxp_ui_feed(&f);
    scr->enter();
    d = at(TOUCH_EVENT_DOWN, face, 1u);
    scr->event(&d);
    d = at(TOUCH_EVENT_DOWN, arm, 2u);
    scr->event(&d);
    CHECK(servo_screen_rx_take(&c));
    CHECK_EQ((int)c.kind, (int)SERVO_CMD_DISARM);
    scr->cancel();
    /* ON and ARM stay guarded: an open list takes the press instead. */
    f.armed = false;
    f.armed_own = false;
    f.enabled = false;
    f.want_on = false;
    f.state = (uint8_t)LINK_RXP_OFF;
    fresh();
    rxp_ui_feed(&f);
    scr->enter();
    d = at(TOUCH_EVENT_DOWN, face, 1u);
    u = at(TOUCH_EVENT_UP, face, 1u);
    scr->event(&d);
    scr->event(&u);
    d = at(TOUCH_EVENT_DOWN, sw, 2u);
    u = at(TOUCH_EVENT_UP, sw, 2u);
    scr->event(&d);
    scr->event(&u);
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
    scr->cancel();
}

TEST_CASE(the_hold_of_arm_follows_its_own_contact_past_another_control_held)
{
    rx_pass_feed_t f = base();
    servo_cmd_t c;
    const gfx_rect_t face = { 325, 8, 130, 48 };
    const gfx_rect_t arm = ui_footer_rect(UI_FOOTER_HOLD);
    touch_event_t d, u;

    fresh();
    f.enabled = true;
    f.want_on = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    scr->enter();
    /* ARM down, a second finger on the bus selector (another control held),
     * ARM lifts at 1s: the hold ends with its contact, and no ARM comes. */
    d = at(TOUCH_EVENT_DOWN, arm, 1u);
    scr->event(&d);
    d = at(TOUCH_EVENT_DOWN, face, 2u);
    scr->event(&d);
    for (int i = 0; i < 10; ++i) {
        scr->tick(0.1f);
    }
    u = at(TOUCH_EVENT_UP, arm, 1u);
    scr->event(&u);
    for (int i = 0; i < 30; ++i) {
        scr->tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    u = at(TOUCH_EVENT_UP, face, 2u);
    scr->event(&u);
    scr->cancel();
    /* The same with an open list. */
    fresh();
    rxp_ui_feed(&f);
    scr->enter();
    d = at(TOUCH_EVENT_DOWN, arm, 1u);
    scr->event(&d);
    d = at(TOUCH_EVENT_DOWN, face, 2u);
    u = at(TOUCH_EVENT_UP, face, 2u);
    scr->event(&d);
    scr->event(&u);
    for (int i = 0; i < 10; ++i) {
        scr->tick(0.1f);
    }
    u = at(TOUCH_EVENT_UP, arm, 1u);
    scr->event(&u);
    for (int i = 0; i < 30; ++i) {
        scr->tick(0.1f);
    }
    CHECK(!servo_screen_rx_take(&c));
    /* And a hold that is kept for 2s with a second finger down arms. */
    fresh();
    rxp_ui_feed(&f);
    scr->enter();
    d = at(TOUCH_EVENT_DOWN, arm, 1u);
    scr->event(&d);
    d = at(TOUCH_EVENT_DOWN, face, 2u);
    scr->event(&d);
    for (int i = 0; i < 22; ++i) {
        scr->tick(0.1f);
    }
    CHECK(servo_screen_rx_take(&c));
    scr->cancel();
}

TEST_CASE(the_screen_routes_the_switch_and_repaints_on_a_report)
{
    rx_pass_feed_t f = base();
    const gfx_rect_t r = analyser_pass_switch_rect();
    touch_event_t d = at(TOUCH_EVENT_DOWN, r, 1u);
    touch_event_t u = at(TOUCH_EVENT_UP, r, 1u);

    fresh();
    scr->enter();
    scr->render(&cv, 0);
    scr->event(&d);
    scr->event(&u);
    CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    f.enabled = true;
    f.state = (uint8_t)LINK_RXP_LIVE;
    rxp_ui_feed(&f);
    scr->tick(0.016f);
    memset(fb, 0, (size_t)W * H * sizeof(gfx_color_t));
    scr->render(&cv, 1);
    CHECK(fb[(size_t)(r.y + 4) * W + (size_t)(r.x + 40)]
          == ui_theme_color(UI_C_DANGER_FILL));
    scr->leave();
}

/* The entry draws the state it finds: the first tick after it asks for no
 * repaint, so a screen with nothing new idles on its cached frame; a change
 * of the report afterwards asks for one. */
TEST_CASE(the_first_tick_after_the_entry_asks_for_no_repaint_and_a_change_does)
{
    rx_pass_feed_t f;

    fresh();
    analyser_pass_seed();
    analyser_pass_tick(0.05f);
    CHECK(!analyser_pass_changed());
    CHECK(!analyser_pass_changed());
    f = base();
    f.frames = (uint16_t)(f.frames + 1u);
    rxp_ui_feed(&f);
    CHECK(analyser_pass_changed());
    CHECK(!analyser_pass_changed());
}

/* No output mapped, or the outputs not read: an ON would open the line and
 * drive nothing.  It is grey, the footer names why, a tap says it and posts
 * nothing; an output mapped offers it again, and OFF is never refused. */
TEST_CASE(an_on_without_an_output_to_drive_is_grey_and_posts_nothing)
{
    const gfx_rect_t r = analyser_pass_switch_rect();
    const gfx_rect_t st = ui_footer_rect(UI_FOOTER_HOLD);
    const char *const full[] = { TR(RXP_LIST_NONE), TR(RXP_MAP_UNREAD),
                                 TR(OUT_NOT_MAPPED) };
    long said[3];

    on_receiver();
    for (int k = 0; k < 3; ++k) {
        rx_pass_feed_t f = base();

        fresh();
        if (k == 0) {
            settings_set(SET_RXP_MAP0, 0.0f);
        } else {
            rx_bound_read(k == 1 ? BIND_READ_NONE : BIND_READ_ODD);
        }
        analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
        CHECK(button_looks(fb, r, TR(RXP_SWITCH_ON), UI_ACTION_REFUSED,
                           UI_FONT_BODY));
        ui_router_set_alert(NULL);
        CHECK(tap_switch(0u, (uint8_t)RXBUS_SBUS));
        CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 0u);
        CHECK(ui_router_alert() != NULL
              && strcmp(ui_router_alert(), full[k]) == 0);
        said[k] = ink(st);
        f.want_on = true;
        rxp_ui_feed(&f);
        (void)tap_switch(0u, (uint8_t)RXBUS_SBUS);
        CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 2u);      /* OFF */
        f.want_on = false;
        rxp_ui_feed(&f);
        rx_bound_mapped();
        analyser_pass_draw_footer(&cv, (uint8_t)RXBUS_SBUS);
        CHECK(button_looks(fb, r, TR(RXP_SWITCH_ON), UI_ACTION_AVAILABLE,
                           UI_FONT_BODY));
        CHECK(ink(st) != said[k]);
        CHECK(tap_switch(0u, (uint8_t)RXBUS_SBUS));
        CHECK_EQ(rx_pass_cmd_poll(NULL, NULL), 1u);
    }
    CHECK(said[0] != said[1]);
    CHECK(said[1] != said[2]);                /* the CAN works: no cable */
}

int main(void)
{
    RUN(the_switch_is_the_footers_right_slot);
    RUN(the_switch_says_what_its_press_does_in_every_state);
    RUN(a_tap_on_the_switch_asks_for_on_on_the_chosen_port_and_bus);
    RUN(on_acts_on_the_release_and_only_on_a_tap_that_ends_on_the_switch);
    RUN(a_press_outside_the_switch_is_not_its_event);
    RUN(off_acts_on_the_press_and_is_never_refused);
    RUN(an_on_that_cannot_work_is_refused_and_says_why);
    RUN(an_on_without_an_output_to_drive_is_grey_and_posts_nothing);
    RUN(ppm_is_offered_to_an_iomcu_of_4_58_and_refused_before_it);
    RUN(crsf_is_offered_to_an_iomcu_of_4_60_and_refused_before_it);
    RUN(with_auto_an_on_asks_for_the_bus_found_and_is_refused_before);
    RUN(a_tap_on_ppm_with_an_iomcu_before_4_58_names_the_reason_in_the_footer_and_writes_nothing);
    RUN(a_tap_with_the_bench_armed_names_the_reason_in_the_footer_and_writes_nothing);
    RUN(a_tap_on_a_bus_the_iomcu_does_not_decode_names_the_reason_and_writes_nothing);
    RUN(every_reason_an_ask_can_end_with_has_a_footer_text_of_its_own);
    RUN(the_changed_flag_follows_the_report_the_map_and_the_press);
    RUN(the_footer_draws_the_switch_and_the_state_in_both_languages);
    RUN(the_list_names_each_mapped_output_and_says_when_none_is);
    RUN(the_list_draws_inside_its_rectangle);
    RUN(a_row_without_room_for_rev_leaves_it_out);
    RUN(the_endpoints_are_asked_only_while_the_list_is_on_screen);
    RUN(off_and_disarm_act_on_the_press_under_an_open_list_or_a_held_control);
    RUN(the_hold_of_arm_follows_its_own_contact_past_another_control_held);
    RUN(the_screen_routes_the_switch_and_repaints_on_a_report);
    RUN(the_first_tick_after_the_entry_asks_for_no_repaint_and_a_change_does);
    return test_summary("analyser_pass");
}
