/**
 * @file
 * @brief The panel's end of RX_PASS on the PPM sum signal (rx_pass_link.c)
 *         against the IOmcu's page (rx_pass.c): only an IOmcu of link 4.58 or
 *         later is asked to pass bus 7, and every rule of the pass-through
 *         holds on it: ON writes the map and ENABLE, STOP and OFF end it with
 *         ENABLE 0 first, the panel's belief of what the IOmcu may feed
 *         (may_on, fed_may) is set by what was sent and cleared only by a read,
 *         and a map change while enabled follows the same rules as on S.BUS.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "link_window.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_map.h"
#include "ui_text.h"

#include "rx_pass_rig.h"

static rx_pass_link_t g_l;
static unsigned g_writes;     /* writes the IOmcu took                    */
static unsigned g_en_writes;  /* writes of ENABLE among them              */
static unsigned g_en1;        /* ENABLE 1 among them                      */
static unsigned g_exch;       /* exchanges made                           */
static uint16_t g_map[LINK_RP_CHANNELS];
static uint32_t g_stops;      /* the panel's count of STOPs               */
static bool g_safe;
static bool g_hw_line;
static uint16_t g_minor;      /* the minor the IOmcu reported             */

static uint32_t stops_now(void)
{
    return g_stops;
}

/* The IOmcu's end: the page as the firmware serves it. */
static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    ++g_exch;
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        ++g_writes;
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
    g_bus = (uint8_t)RXBUS_PPM;
    memset(g_map, 0, sizeof(g_map));
    g_writes = g_en_writes = g_en1 = g_exch = 0u;
    g_stops = 0u;
    g_safe = true;
    g_hw_line = true;
    g_minor = minor;
    rx_pass_link_init(&g_l);
    rx_pass_told(&g_l);
    rx_pass_link_set_stop_source(&g_l, stops_now);
    rx_pass_link_came_up(&g_l, minor, LINK_CAP_RECEIVER);
}

/* @p n ms of both ends: the IOmcu's pass each ms, the panel's every 5th. */
static void run_ms(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        g_line = g_hw_line;
        tick(1u);
        if (g_ms % 5u == 0u) {
            g_hw_line = g_line;
            (void)rx_pass_link_service(&g_l, g_ms, g_safe, g_hw_line, xchg,
                                       NULL);
        }
    }
}

static void ask(unsigned cmd, uint8_t bus)
{
    rx_pass_link_ask(&g_l, cmd, 1u, bus, g_map, false, g_ms);
}

static rx_pass_feed_t feed(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f;
}

static void map_1_to_4_panel(void)
{
    for (unsigned k = 0u; k < 4u; ++k) {
        g_map[k] = (uint16_t)(k + 1u);
    }
}

TEST_CASE(the_constants_name_58_for_the_page_and_the_link_speaks_it)
{
    CHECK_EQ(LINK_MINOR_RX_PASS_PPM, 58u);
    CHECK(LINK_PROTOCOL_MINOR >= LINK_MINOR_RX_PASS_PPM);
    CHECK(LINK_MINOR_RX_PASS_PPM > LINK_MINOR_RX_PPM);
    CHECK_EQ(RXP_LINK_MINOR_PPM, LINK_MINOR_RX_PASS_PPM);
}

TEST_CASE(an_iomcu_of_4_58_or_later_is_asked_to_pass_bus_7)
{
    static const uint16_t k_minor[] = { 58u, 59u, 120u };

    for (unsigned i = 0u; i < sizeof(k_minor) / sizeof(k_minor[0]); ++i) {
        fresh_link(k_minor[i]);
        map_1_to_4_panel();
        ask(1u, (uint8_t)RXBUS_PPM);
        run_ms(100u);
        CHECK(feed().want_on);
        CHECK(feed().enabled);
        CHECK(!feed().ppm_old);
        CHECK_EQ(g_en1, 1u);
        CHECK_EQ(reg(LINK_RP_BUS), (uint16_t)RXBUS_PPM);
        CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    }
}

TEST_CASE(an_iomcu_of_4_57_and_before_is_not_asked_and_the_screen_is_told_why)
{
    static const uint16_t k_minor[] = { 55u, 56u, 57u };

    for (unsigned i = 0u; i < sizeof(k_minor) / sizeof(k_minor[0]); ++i) {
        fresh_link(k_minor[i]);
        map_1_to_4_panel();
        CHECK(feed().ppm_old);
        ask(1u, (uint8_t)RXBUS_PPM);
        CHECK(!feed().want_on);
        CHECK(!rx_pass_link_wants_line(&g_l));
        CHECK_EQ(feed().reason, RXP_R_PPM_OLD);
        run_ms(300u);
        /* Nothing of the ask reaches it: no map, no ENABLE of either value. */
        CHECK_EQ(g_en_writes, 0u);
        CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
        CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
        CHECK(!rx_pass_link_servo_block(&g_l));
        /* S.BUS and SUMD on the same IOmcu are asked as before. */
        g_bus = (uint8_t)RXBUS_SBUS;
        ask(1u, (uint8_t)RXBUS_SBUS);
        run_ms(100u);
        CHECK(feed().want_on);
        CHECK_EQ(g_en1, 1u);
        CHECK_EQ(feed().reason, RXP_R_NONE);
        ask(2u, (uint8_t)RXBUS_SBUS);
        run_ms(100u);
        g_bus = (uint8_t)RXBUS_SUMD;
        ask(1u, (uint8_t)RXBUS_SUMD);
        run_ms(100u);
        CHECK(feed().want_on);
        CHECK_EQ(g_en1, 2u);
    }
}

TEST_CASE(the_old_iomcu_refusal_names_the_reason_in_both_languages_and_off_clears_it)
{
    char buf[48];
    rx_pass_feed_t f;

    fresh_link(57u);
    ask(1u, (uint8_t)RXBUS_PPM);
    f = feed();
    for (int l = 0; l < 2; ++l) {
        ui_text_set_language(l == 0 ? UI_LANG_EN : UI_LANG_DE);
        CHECK(rxp_reason_text(&f, buf, sizeof(buf)));
        CHECK(strstr(buf, "4.58") != NULL);
        CHECK(strstr(buf, "PPM") != NULL);
        CHECK(strlen(buf) <= 31u);
    }
    ui_text_set_language(UI_LANG_EN);
    ask(2u, (uint8_t)RXBUS_PPM);
    CHECK_EQ(feed().reason, RXP_R_NONE);
}

TEST_CASE(an_iomcu_that_refuses_enable_on_bus_7_ends_the_ask_with_the_refused_reason)
{
    /* An IOmcu of 4.58 whose line is on a bus it does not decode: the page
     * says BAD_VALUE and the ask ends; nothing stays enabled. */
    fresh_link(58u);
    map_1_to_4_panel();
    g_bus = (uint8_t)RXBUS_EXBUS;
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    CHECK(!feed().want_on);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(feed().reason, RXP_R_REFUSED);
}

TEST_CASE(a_stop_ends_the_ppm_ask_and_enable_0_goes_out_first)
{
    fresh_link(58u);
    map_1_to_4_panel();
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    CHECK(feed().enabled);
    CHECK(rx_pass_link_servo_block(&g_l));
    ++g_stops;                                  /* the panel's STOP */
    CHECK(rx_pass_link_check_stop(&g_l));
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_STOP);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    {
        const unsigned off_before = g_en_writes;

        CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, xchg, NULL), 1u);
        CHECK_EQ(g_en_writes, off_before + 1u);
        CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    }
    run_ms(50u);
    CHECK(!rx_pass_link_servo_block(&g_l));
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
}

TEST_CASE(a_stop_before_an_on_is_applied_leaves_no_enable_for_bus_7)
{
    fresh_link(58u);
    map_1_to_4_panel();
    ask(1u, (uint8_t)RXBUS_PPM);
    ++g_stops;
    rx_pass_link_stop(&g_l);
    run_ms(200u);
    CHECK_EQ(g_en1, 0u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
}

TEST_CASE(the_ppm_ask_without_a_stop_source_is_refused_and_writes_nothing)
{
    fresh_link(58u);
    rx_pass_link_set_stop_source(&g_l, NULL);
    map_1_to_4_panel();
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    CHECK(!feed().want_on);
    CHECK_EQ(g_en_writes, 0u);
}

TEST_CASE(the_iomcu_cutting_the_ppm_pass_through_ends_the_ask_and_it_stays_off)
{
    fresh_link(58u);
    map_1_to_4_panel();
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    CHECK(feed().enabled);
    g_hw_line = false;                          /* the line stops listening */
    run_ms(100u);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_CUT);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    g_hw_line = true;
    run_ms(300u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(g_en1, 1u);
}

TEST_CASE(a_map_change_while_ppm_is_enabled_adds_its_output_to_what_may_be_fed)
{
    fresh_link(58u);
    map_1_to_4_panel();
    g_map[2] = 0u;
    g_map[3] = 0u;
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    CHECK(feed().enabled);
    CHECK_EQ(g_l.fed_may, 0x0003u);
    /* A new entry for output 3 (index 2), sent while the IOmcu may be
     * enabled: counted at once, answered or not. */
    g_map[2] = 5u;
    ask(0u, (uint8_t)RXBUS_PPM);
    run_ms(30u);
    CHECK_EQ(reg(LINK_RP_MAP + 2u), 5u);
    CHECK((g_l.fed_may & 0x0004u) != 0u);
    CHECK((feed().fed & 0x0004u) != 0u);
    /* The bank is ARMED on the IOmcu: the change is refused with BUSY, and
     * what the panel believes stays. */
    arm();
    g_map[3] = 6u;
    ask(0u, (uint8_t)RXBUS_PPM);
    run_ms(60u);
    CHECK_EQ(reg(LINK_RP_MAP + 3u), 0u);
    CHECK((rx_pass_link_map_diff(&g_l) & 0x0008u) != 0u);
    CHECK(!rx_pass_link_arm_ok(&g_l));
    CHECK(rx_pass_link_servo_block(&g_l));
}

TEST_CASE(an_off_clears_what_may_be_fed_only_with_a_read_that_shows_enable_0)
{
    fresh_link(58u);
    map_1_to_4_panel();
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    CHECK(g_l.fed_may != 0u);
    ask(2u, (uint8_t)RXBUS_PPM);
    CHECK(g_l.may_on);
    CHECK(rx_pass_link_servo_block(&g_l));
    run_ms(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(g_l.fed_may, 0u);
    CHECK(!g_l.may_on);
    CHECK(!rx_pass_link_servo_block(&g_l));
}

/* The three ONs the panel refuses before it asks: a bus the IOmcu does not
 * decode, PPM with an IOmcu of 4.57, and any bus with the bench ARMED. */
static void refused_on(unsigned kind)
{
    rx_pass_link_set_armed(&g_l, kind == 2u);
    ask(1u, kind == 0u ? (uint8_t)RXBUS_EXBUS
            : kind == 1u ? (uint8_t)RXBUS_PPM : (uint8_t)RXBUS_SBUS);
    rx_pass_link_set_armed(&g_l, false);
}

TEST_CASE(a_refused_on_leaves_a_running_pass_through_and_its_beliefs_alone)
{
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        fresh_link(57u);
        g_bus = (uint8_t)RXBUS_SBUS;
        map_1_to_4_panel();
        ask(1u, (uint8_t)RXBUS_SBUS);
        run_ms(100u);
        CHECK(feed().enabled);
        CHECK(g_l.may_on);
        CHECK(g_l.fed_may != 0u);
        const uint16_t fed = g_l.fed_may;
        const unsigned en1 = g_en1;

        refused_on(kind);
        /* The ask, its line and the belief that the IOmcu feeds outputs
         * stand; nothing is written and the pass-through goes on. */
        CHECK(feed().want_on);
        CHECK(rx_pass_link_wants_line(&g_l));
        CHECK(g_l.may_on);
        CHECK_EQ(g_l.fed_may, fed);
        run_ms(100u);
        CHECK(feed().enabled);
        CHECK_EQ(g_en1, en1);
        CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
        CHECK(rx_pass_link_servo_block(&g_l));
        /* The way to ENABLE 0 is the usual one. */
        ask(2u, (uint8_t)RXBUS_SBUS);
        run_ms(100u);
        CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
        CHECK(!g_l.may_on);
    }
}

TEST_CASE(a_refused_on_after_a_stop_keeps_the_off_owed_and_the_belief)
{
    for (unsigned kind = 0u; kind < 3u; ++kind) {
        fresh_link(57u);
        g_bus = (uint8_t)RXBUS_SBUS;
        map_1_to_4_panel();
        ask(1u, (uint8_t)RXBUS_SBUS);
        run_ms(100u);
        CHECK(feed().enabled);
        ++g_stops;                              /* the panel's STOP */
        CHECK(rx_pass_link_check_stop(&g_l));
        CHECK(!feed().want_on);
        /* A refused ON before the owed ENABLE 0 is sent. */
        refused_on(kind);
        CHECK(!feed().want_on);
        CHECK(g_l.may_on);
        CHECK(g_l.fed_may != 0u);
        CHECK(rx_pass_link_servo_block(&g_l));
        CHECK_EQ(rx_pass_link_urgent(&g_l, g_ms, xchg, NULL), 1u);
        CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
        run_ms(50u);
        CHECK(!rx_pass_link_servo_block(&g_l));
    }
}

TEST_CASE(a_restart_of_the_iomcu_as_an_older_one_makes_bus_7_a_refusal_again)
{
    fresh_link(58u);
    map_1_to_4_panel();
    CHECK(!feed().ppm_old);
    rx_pass_link_came_up(&g_l, 57u, LINK_CAP_RECEIVER);
    CHECK(feed().ppm_old);
    ask(1u, (uint8_t)RXBUS_PPM);
    CHECK_EQ(feed().reason, RXP_R_PPM_OLD);
    rx_pass_link_came_up(&g_l, 58u, LINK_CAP_RECEIVER);
    CHECK(!feed().ppm_old);
    /* A board without the receiver pages has no page, not a refusal. */
    rx_pass_link_came_up(&g_l, 58u, 0u);
    CHECK(!feed().ppm_old);
    CHECK(!feed().has_page);
}

TEST_CASE(a_link_that_goes_down_ends_the_ppm_ask)
{
    fresh_link(58u);
    map_1_to_4_panel();
    ask(1u, (uint8_t)RXBUS_PPM);
    run_ms(100u);
    rx_pass_link_lost(&g_l);
    CHECK(!feed().want_on);
    CHECK_EQ(feed().reason, RXP_R_LINK);
    CHECK(!feed().ppm_old);
}

int main(void)
{
    RUN(the_constants_name_58_for_the_page_and_the_link_speaks_it);
    RUN(an_iomcu_of_4_58_or_later_is_asked_to_pass_bus_7);
    RUN(an_iomcu_of_4_57_and_before_is_not_asked_and_the_screen_is_told_why);
    RUN(the_old_iomcu_refusal_names_the_reason_in_both_languages_and_off_clears_it);
    RUN(an_iomcu_that_refuses_enable_on_bus_7_ends_the_ask_with_the_refused_reason);
    RUN(a_stop_ends_the_ppm_ask_and_enable_0_goes_out_first);
    RUN(a_stop_before_an_on_is_applied_leaves_no_enable_for_bus_7);
    RUN(the_ppm_ask_without_a_stop_source_is_refused_and_writes_nothing);
    RUN(the_iomcu_cutting_the_ppm_pass_through_ends_the_ask_and_it_stays_off);
    RUN(a_map_change_while_ppm_is_enabled_adds_its_output_to_what_may_be_fed);
    RUN(an_off_clears_what_may_be_fed_only_with_a_read_that_shows_enable_0);
    RUN(a_refused_on_leaves_a_running_pass_through_and_its_beliefs_alone);
    RUN(a_refused_on_after_a_stop_keeps_the_off_owed_and_the_belief);
    RUN(a_restart_of_the_iomcu_as_an_older_one_makes_bus_7_a_refusal_again);
    RUN(a_link_that_goes_down_ends_the_ppm_ask);
    return test_summary("rx_pass_ppm_link");
}
