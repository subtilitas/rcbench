/**
 * @file
 * @brief The panel's CLEAR (start_clear.c), and what waits for it.
 *
 * Under test: each condition a start step's CLEAR is held to, taken false
 * alone, before STATUS is read for it and after; the one write of the CLEAR,
 * which ends a pass-through's ask that still waits, whoever writes it.  The
 * second half runs the receiver's page, the panel's line and pass-through
 * modules and the IOmcu's pass-through against a failsafe (rx_link_rig.h):
 * PASS-THROUGH tapped in the failsafe, then the CLEAR.  The line opens again
 * by itself, an input; ENABLE stays 0, and the screen says the tap was not
 * taken.  A STOP ends the ask by its count, before its reset's CLEAR.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "link_page_ids.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_pages_status.h"
#include "link_version.h"
#include "outputs.h"
#include "rx_pass.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_map.h"
#include "start_clear.h"

/* ----------------------------------------------------- the conditions */

static const uint16_t k_01 = (uint16_t)LINK_FAULT_LINK_SILENT;

/** @brief A bench on which the CLEAR goes. */
static start_clear_t good(bool alone)
{
    const start_clear_t c = { .asked = { 3u, 5u, 7u, 9u, 11u }, .now = { 3u, 5u, 7u, 9u, 11u },
                              .touch = true, .link_up = true,
                              .alone = alone };
    return c;
}

TEST_CASE(each_condition_of_the_bench_alone_holds_the_clear_back)
{
    for (int alone = 0; alone < 2; ++alone) {
        start_clear_t c = good(alone != 0);

        CHECK(start_clear_open(&c) && start_clear_go(&c, true, k_01));
        for (int k = 0; k < 10; ++k) {
            c = good(alone != 0);
            c.now.stops += k == 0 ? 1u : 0u;
            c.now.lets_go += k == 1 ? 1u : 0u;
            c.now.resets += k == 2 ? 1u : 0u;
            c.link_up = k != 3;
            c.held = k == 4;
            c.port = k == 5;
            c.armed = k == 6;
            c.touch = k != 7;
            c.now.withdrawn += k == 8 ? 1u : 0u;
            c.now.errors += k == 9 ? 1u : 0u;
            CHECK(!start_clear_open(&c));
            CHECK(!start_clear_go(&c, true, k_01));
        }
    }
    CHECK(!start_clear_open(NULL));
    CHECK(!start_clear_go(NULL, true, k_01));
}

/* STATUS as read for the CLEAR: unanswered, or the heartbeat distrusted, no
 * CLEAR.  A supply's own ON takes FAULT 01 and no other bit with it. */
TEST_CASE(the_status_read_for_the_clear_decides)
{
    const start_clear_t arm = good(false);
    const start_clear_t on = good(true);

    CHECK(!start_clear_go(&arm, false, k_01));
    CHECK(!start_clear_go(&on, false, k_01));
    CHECK(start_clear_go(&on, true, k_01));
    CHECK(!start_clear_go(&on, true, 0u));
    for (unsigned b = 0u; b < 16u; ++b) {
        const uint16_t bit = (uint16_t)(1u << b);

        if (bit == k_01) {
            continue;
        }
        CHECK(!start_clear_go(&on, true, (uint16_t)(k_01 | bit)));
        CHECK(!start_clear_go(&on, true, bit));
        CHECK_EQ(start_clear_go(&arm, true, (uint16_t)(k_01 | bit)),
                 bit != (uint16_t)LINK_FAULT_HEARTBEAT);
    }
}

/* ---------------------------------------------------- what waits for it */

static outputs_t      g_bank;
static rx_pass_t      g_pass;     /* the IOmcu's end   */
static rx_pass_link_t g_pl;       /* the panel's       */
static uint32_t       g_stops;    /* the panel's count of STOPs */
static unsigned       g_clears;

static uint32_t stops_now(void) { return g_stops; }

static bool send(void *ctx, uint8_t reg, uint16_t value)
{
    (void)ctx;
    CHECK_EQ(reg, LINK_CT_CLEAR);
    CHECK_EQ(value, LINK_CLEAR_MAGIC);
    ++g_clears;
    g_safe = true;                  /* the failsafe goes with the write */
    return true;
}

static int pass_xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    const rx_pass_ctx_t c = {
        .armed = outputs_armed_roles(&g_bank) != 0u,
        .line_run = rx_port_state(&g_p) == LINK_RX_RUN,
        .bus = (uint8_t)RXBUS_SBUS,
    };

    (void)ctx;
    if (x->page != LINK_PAGE_RX_PASS) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        return (int)rx_pass_write(&g_pass, x->off, x->n, x->regs, &c, now_ms);
    }
    rx_pass_read(&g_pass, x->off, x->n, regs, now_ms);
    return RX_LINK_ACK;
}

static uint16_t enable(void)
{
    uint16_t v = 0xFFFFu;

    rx_pass_read(&g_pass, LINK_RP_ENABLE, 1u, &v, now_ms);
    return v;
}

/** @brief @p n ms of both ends. */
static void run(unsigned n)
{
    while (n-- > 0u) {
        ms(1u);
        rx_pass_step(&g_pass, rx_port_state(&g_p) == LINK_RX_RUN, now_ms);
        outputs_step(&g_bank, now_ms);
        if (now_ms % 5u == 0u) {
            (void)rx_pass_link_service(
                &g_pl, now_ms, true,
                rx_link_running(&g_l, 1u, (uint8_t)RXBUS_SBUS), pass_xchg,
                NULL);
        }
    }
}

/** @brief RECEIVER open on S.BUS, port 2, in the IOmcu's failsafe or out of
 *         it, output 1 mapped. */
static void receiver(bool safe)
{
    const out_slot_t s = { .driver = OUT_DRIVER_PWM, .first_channel = 0u,
                           .channels = 1u, .pin = 2u, .rate_hz = 50u };

    rig_fresh(RXBUS_SBUS);
    outputs_init(&g_bank, now_ms);
    CHECK(outputs_configure(&g_bank, 0u, &s));
    rx_pass_init(&g_pass, &g_bank);
    rx_pass_link_init(&g_pl);
    rx_pass_told(&g_pl);
    rx_pass_link_set_stop_source(&g_pl, stops_now);
    rx_pass_link_came_up(&g_pl, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    g_clears = 0u;
    g_safe = safe;
    rx_link_want(&g_l, true, 1u, g_bus);
    run(500u);
}

static void tap_on(void)
{
    static const uint16_t k_map[LINK_RP_CHANNELS] = { 1u };

    rx_pass_link_ask(&g_pl, 1u, 1u, (uint8_t)RXBUS_SBUS, k_map, false, now_ms);
}

static uint8_t reason(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_pl, &f);
    return f.reason;
}

/* The tap at 0ms, the CLEAR at any time of the 3000ms the ask stands: ENABLE
 * is never 1.  The line runs again, no output is armed, and the ask reads
 * not taken in both languages.  A tap after the CLEAR is taken. */
TEST_CASE(a_pass_through_asked_in_the_failsafe_does_not_start_with_the_clear)
{
    for (unsigned at = 100u; at < RXP_LINK_OPEN_MS; at += 400u) {
        char line[64];

        receiver(false);
        CHECK(rx_port_state(&g_p) == LINK_RX_FREE);
        tap_on();
        run(at);
        CHECK(rx_pass_link_wants_line(&g_pl));
        CHECK_EQ(enable(), 0u);

        CHECK(start_clear_write(&g_pl, send, NULL));
        CHECK_EQ(g_clears, 1u);
        for (unsigned i = 0u; i < 40u; ++i) {
            run(100u);
            CHECK_EQ(enable(), 0u);
            CHECK_EQ(outputs_armed_roles(&g_bank), 0u);
        }
        CHECK(rx_port_state(&g_p) == LINK_RX_RUN);
        CHECK_EQ(reason(), RXP_R_CLEAR);

        rx_pass_feed_t f;
        rx_pass_link_feed(&g_pl, &f);
        ui_text_set_language(UI_LANG_EN);
        CHECK(rxp_reason_text(&f, line, sizeof(line)));
        CHECK_STR_EQ(line, "NOT TAKEN: TAP AGAIN");
        ui_text_set_language(UI_LANG_DE);
        CHECK(rxp_reason_text(&f, line, sizeof(line)));
        CHECK_STR_EQ(line, "NICHT ÜBERNOMMEN: NEU TIPPEN");
        ui_text_set_language(UI_LANG_EN);

        tap_on();
        run(500u);
        CHECK_EQ(enable(), 1u);
    }
}

/* ARM writes a CLEAR with no failsafe about: a pass-through that runs is
 * RECEIVER's own ARM's and stays on. */
TEST_CASE(a_pass_through_that_runs_stays_over_the_clear)
{
    receiver(true);
    tap_on();
    run(500u);
    CHECK_EQ(enable(), 1u);
    CHECK(start_clear_write(&g_pl, send, NULL));
    run(1000u);
    CHECK_EQ(enable(), 1u);
    CHECK(rx_pass_link_wants_line(&g_pl));
    /* No module and no writer: nothing breaks. */
    rx_pass_link_clearing(NULL);
    CHECK(!start_clear_write(&g_pl, NULL, NULL));
    CHECK(start_clear_write(NULL, send, NULL));
}

/* A STOP is counted before its reset can write: the ask ends with it, not
 * with the CLEAR, and none is left for the CLEAR to start. */
TEST_CASE(a_stop_ends_the_ask_before_its_reset_writes_the_clear)
{
    receiver(false);
    tap_on();
    run(200u);
    CHECK(rx_pass_link_wants_line(&g_pl));
    ++g_stops;
    run(5u);
    CHECK(!rx_pass_link_wants_line(&g_pl));
    CHECK_EQ(reason(), RXP_R_STOP);
    g_safe = true;      /* the CLEAR as a bare write, the drop left out */
    run(4000u);
    CHECK_EQ(enable(), 0u);
}

int main(void)
{
    RUN(each_condition_of_the_bench_alone_holds_the_clear_back);
    RUN(the_status_read_for_the_clear_decides);
    RUN(a_pass_through_asked_in_the_failsafe_does_not_start_with_the_clear);
    RUN(a_pass_through_that_runs_stays_over_the_clear);
    RUN(a_stop_ends_the_ask_before_its_reset_writes_the_clear);
    return test_summary("start_clear");
}
