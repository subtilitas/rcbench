/**
 * @file
 * @brief The panel's end of RX_PASS on CRSF (rx_pass_link.c) against the
 *         IOmcu's page (rx_pass.c): only an IOmcu of link 4.60 or later is
 *         asked to pass bus 3; an older one is asked nothing and the screen is
 *         told why in both languages; STOP and a lost link end the ask as on
 *         the other buses.
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "link_window.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_map.h"
#include "rxbus_auto.h"
#include "ui_text.h"

#include "rx_pass_rig.h"

#define CRSF ((uint8_t)RXBUS_CRSF)

static rx_pass_link_t g_l;
static unsigned g_en_writes;  /* writes of ENABLE the IOmcu got          */
static unsigned g_en1;        /* ENABLE 1 among them                     */
static uint32_t g_stops;      /* the panel's count of STOPs              */

static uint32_t stops_now(void)
{
    return g_stops;
}

/* The IOmcu's end: the page as the firmware serves it. */
static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    CHECK(link_window_ok(x->off, x->n));
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        if (x->off == (uint8_t)LINK_RP_ENABLE) {
            ++g_en_writes;
            g_en1 += x->regs[0] != 0u ? 1u : 0u;
        }
        return (int)wr(x->off, x->n, x->regs);
    }
    rx_pass_read(&g_p, x->off, x->n, regs, g_ms);
    return RX_LINK_ACK;
}

static void fresh_link(uint16_t minor)
{
    fresh();
    g_bus = CRSF;
    g_en_writes = g_en1 = 0u;
    g_stops = 0u;
    rx_pass_link_init(&g_l);
    rx_pass_told(&g_l);
    rx_pass_link_set_stop_source(&g_l, stops_now);
    rx_pass_link_came_up(&g_l, minor, LINK_CAP_RECEIVER);
}

/* @p n ms of both ends: the IOmcu's pass each ms, the panel's every 5th. */
static void run_ms(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        tick(1u);
        if (g_ms % 5u == 0u) {
            (void)rx_pass_link_service(&g_l, g_ms, true, g_line, xchg, NULL);
        }
    }
}

static void ask(unsigned cmd, uint8_t bus)
{
    static const uint16_t map[LINK_RP_CHANNELS] = { 1u, 2u };

    rx_pass_link_ask(&g_l, cmd, 1u, bus, map, false, g_ms);
}

static rx_pass_feed_t feed(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f;
}

TEST_CASE(an_iomcu_of_4_60_or_later_is_asked_to_pass_bus_3)
{
    static const uint16_t k_minor[] = { 60u, 61u, 120u };

    CHECK_EQ(RXP_LINK_MINOR_CRSF, 60u);
    CHECK(LINK_PROTOCOL_MINOR >= RXP_LINK_MINOR_CRSF);
    for (unsigned i = 0u; i < 3u; ++i) {
        fresh_link(k_minor[i]);
        /* The S.BUS scale is not part of this ask. */
        rx_pass_link_set_scale(&g_l, 1u);
        ask(1u, CRSF);
        run_ms(100u);
        CHECK(feed().want_on);
        CHECK(feed().enabled);
        CHECK(!feed().crsf_old);
        CHECK_EQ(feed().bus, CRSF);
        CHECK_EQ(feed().fed, 3u);
        CHECK_EQ(g_en1, 1u);
        CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
        CHECK(rx_pass_link_arm_ok(&g_l));
    }
}

TEST_CASE(an_iomcu_before_4_60_is_asked_nothing_and_the_screen_is_told_why)
{
    for (uint16_t minor = 55u; minor < 60u; ++minor) {
        char buf[48];
        rx_pass_feed_t f;

        fresh_link(minor);
        ask(1u, CRSF);
        f = feed();
        CHECK(f.crsf_old);
        CHECK(!f.want_on);
        CHECK(!rx_pass_link_wants_line(&g_l));
        CHECK_EQ(f.reason, RXP_R_CRSF_OLD);
        run_ms(300u);
        CHECK_EQ(g_en_writes, 0u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
        CHECK(!rx_pass_link_servo_block(&g_l));
        for (int l = 0; l < 2; ++l) {
            ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
            CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
            CHECK(strstr(buf, "CRSF") != NULL);
            CHECK(strstr(buf, "4.60") != NULL);
            CHECK(strlen(buf) <= 31u);
        }
        ui_text_set_language(UI_LANG_EN);
        /* The buses it knows are asked as before. */
        g_bus = (uint8_t)RXBUS_SUMD;
        ask(1u, (uint8_t)RXBUS_SUMD);
        run_ms(100u);
        CHECK(feed().enabled);
        CHECK_EQ(feed().reason, RXP_R_NONE);
    }
}

/* AUTO chosen and no bus found: refused with a reason of its own, and a
 * pass-through that runs is left alone. */
TEST_CASE(an_on_without_a_bus_found_is_refused_and_writes_nothing)
{
    char buf[48];
    rx_pass_feed_t f;

    fresh_link(60u);
    ask(1u, RXBUS_AUTO_ASK);
    f = feed();
    CHECK_EQ(f.reason, RXP_R_NO_BUS);
    CHECK(!f.want_on);
    CHECK(!rx_pass_link_wants_line(&g_l));
    run_ms(300u);
    CHECK_EQ(g_en_writes, 0u);
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
        CHECK(strstr(buf, "AUTO") != NULL);
    }
    ui_text_set_language(UI_LANG_EN);
    ask(1u, CRSF);
    run_ms(100u);
    ask(1u, RXBUS_AUTO_ASK);
    run_ms(100u);
    CHECK(feed().enabled);
    CHECK_EQ(feed().reason, RXP_R_NONE);
    CHECK_EQ(g_en_writes, 1u);
}

/* A refused ON on CRSF leaves a pass-through on another bus as it is. */
TEST_CASE(a_refused_crsf_on_leaves_a_running_pass_through_alone)
{
    fresh_link(59u);
    g_bus = (uint8_t)RXBUS_SUMD;
    ask(1u, (uint8_t)RXBUS_SUMD);
    run_ms(100u);
    ask(1u, CRSF);
    run_ms(100u);
    CHECK(feed().want_on);
    CHECK(feed().enabled);
    CHECK_EQ(feed().bus, RXBUS_SUMD);
    CHECK_EQ(g_en_writes, 1u);
}

TEST_CASE(a_restart_of_the_iomcu_as_an_older_one_makes_it_a_refusal_again)
{
    fresh_link(60u);
    CHECK(!feed().crsf_old);
    rx_pass_link_came_up(&g_l, 59u, LINK_CAP_RECEIVER);
    CHECK(feed().crsf_old);
    CHECK(!feed().ppm_old);
    rx_pass_link_came_up(&g_l, 60u, LINK_CAP_RECEIVER);
    CHECK(!feed().crsf_old);
    /* A board without the receiver pages has no page, not a refusal. */
    rx_pass_link_came_up(&g_l, 60u, 0u);
    CHECK(!feed().crsf_old);
    CHECK(!feed().has_page);
}

TEST_CASE(a_stop_and_a_lost_link_end_the_ask_and_a_new_tap_is_needed)
{
    for (unsigned kind = 0u; kind < 2u; ++kind) {
        fresh_link(60u);
        ask(1u, CRSF);
        run_ms(100u);
        CHECK(feed().enabled);
        if (kind == 0u) {
            ++g_stops;
            run_ms(5u);
            CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
        } else {
            rx_pass_link_lost(&g_l);
        }
        CHECK(!feed().want_on);
        CHECK_EQ(feed().reason, kind == 0u ? RXP_R_STOP : RXP_R_LINK);
        run_ms(500u);
        CHECK_EQ(g_en1, 1u);
    }
}

int main(void)
{
    RUN(an_iomcu_of_4_60_or_later_is_asked_to_pass_bus_3);
    RUN(an_iomcu_before_4_60_is_asked_nothing_and_the_screen_is_told_why);
    RUN(an_on_without_a_bus_found_is_refused_and_writes_nothing);
    RUN(a_refused_crsf_on_leaves_a_running_pass_through_alone);
    RUN(a_restart_of_the_iomcu_as_an_older_one_makes_it_a_refusal_again);
    RUN(a_stop_and_a_lost_link_end_the_ask_and_a_new_tap_is_needed);
    return test_summary("rx_pass_crsf_link");
}
