/**
 * @file
 * @brief The panel's ENABLE of RX_PASS (rx_pass_link.c) over random
 *         interleavings of ON, OFF, stop edges, a lost request, a lost answer,
 *         lost reads and the IOmcu's cut and bus flags, against the IOmcu's
 *         page (rx_pass.c).
 *
 * Invariants:
 * - ENABLE 1 is written only while the ask is ON, never for an ON that a stop
 *   or an OFF has ended, and never again for an ON after a status read
 *   ENABLE 0 following its ENABLE 1.
 * - Whenever the ask is not ON and the faults stop, an ENABLE 0 is sent until
 *   a read confirms it: the IOmcu ends at ENABLE 0.
 *
 * Cases:
 * - an_enable_in_force_survives_a_replacement_on_and_a_stop_in_one_pass
 * - a_stop_drained_between_the_urgent_pass_and_the_service_ends_the_on
 * - the_servo_gate_holds_until_a_read_after_the_ack_confirms_nothing_is_fed
 * - a_lost_link_keeps_the_belief_until_a_read_after_it_returns
 * - random_interleavings_keep_both_invariants
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_window.h"
#include "rx_pass_link.h"
#include "rx_pass_told.h"
#include "rx_pass_rig.h"

static rx_pass_link_t g_l;
static bool      g_hw_line;        /* the receiver line listens */
static unsigned  g_lose_req;       /* ENABLE writes not applied, unanswered */
static unsigned  g_lose_ack;       /* ENABLE writes applied, unanswered */
static bool      g_deaf_reads;     /* reads go unanswered */
static unsigned  g_on_serial;      /* ONs asked */
static unsigned  g_stop_serial;    /* the ON serial when the last stop or OFF came */
static unsigned  g_en1_serial;     /* the ON serial of the last ENABLE 1 sent */
static unsigned  g_zero_serial;    /* the ON that read ENABLE 0 after its ENABLE 1 */
static bool      g_deaf_after_en1; /* reads are lost once an ENABLE 1 is acknowledged */
static uint32_t  g_stops;          /* the panel's count of STOPs */
static unsigned  g_bad;            /* invariant 1 violations */
static uint16_t  g_map[LINK_RP_CHANNELS];

static uint32_t stops_now(void)
{
    return g_stops;
}

static int xchg(void *ctx_, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx_;
    if (!link_window_ok(x->off, x->n)) {
        return RX_LINK_NO_ANSWER;
    }
    if (x->write) {
        const bool en1 = x->off == (uint8_t)LINK_RP_ENABLE && x->regs[0] == 1u;

        if (en1) {
            if (!rx_pass_link_wants_line(&g_l) || g_on_serial <= g_stop_serial
                || g_zero_serial == g_on_serial) {
                ++g_bad;
            }
            g_en1_serial = g_on_serial;
            if (g_lose_req != 0u) {
                --g_lose_req;
                return RX_LINK_NO_ANSWER;
            }
        }
        if (en1 && g_lose_ack != 0u) {
            --g_lose_ack;
            (void)wr(x->off, x->n, x->regs);
            return RX_LINK_NO_ANSWER;
        }
        {
            const int ack = (int)wr(x->off, x->n, x->regs);

            if (en1 && ack == 0 && g_deaf_after_en1) {
                g_deaf_reads = true;
            }
            return ack;
        }
    }
    if (g_deaf_reads) {
        return RX_LINK_NO_ANSWER;
    }
    rx_pass_read(&g_p, x->off, x->n, regs, g_ms);
    if (x->off == 0u && regs[LINK_RP_ENABLE] == 0u && g_en1_serial == g_on_serial
        && g_on_serial != 0u) {
        g_zero_serial = g_on_serial;
    }
    return RX_LINK_ACK;
}

static void fresh_link(void)
{
    fresh();
    memset(g_map, 0, sizeof(g_map));
    for (unsigned k = 0u; k < LINK_RP_CHANNELS; ++k) {
        g_map[k] = (uint16_t)(k + 1u);
    }
    g_hw_line = true;
    g_lose_req = g_lose_ack = 0u;
    g_deaf_reads = false;
    g_on_serial = g_stop_serial = g_en1_serial = g_zero_serial = 0u;
    g_bad = 0u;
    g_stops = 0u;
    g_deaf_after_en1 = false;
    rx_pass_link_init(&g_l);
    rx_pass_told(&g_l);
    rx_pass_link_set_stop_source(&g_l, stops_now);
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
}

static unsigned feed_fed_may(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f.fed_may;
}

static unsigned feed_reason(void)
{
    rx_pass_feed_t f;

    rx_pass_link_feed(&g_l, &f);
    return f.reason;
}

static void run(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        g_line = g_hw_line;
        tick(1u);
        if (g_ms % 5u == 0u) {
            g_hw_line = g_line;
            (void)rx_pass_link_service(&g_l, g_ms, true, g_hw_line, xchg, NULL);
        }
    }
}

static void on(void)
{
    ++g_on_serial;
    rx_pass_link_ask(&g_l, 1u, 1u, (uint8_t)RXBUS_SBUS, g_map, false, g_ms);
}

static void off(void)
{
    g_stop_serial = g_on_serial;
    rx_pass_link_ask(&g_l, 2u, 1u, (uint8_t)RXBUS_SBUS, g_map, false, g_ms);
}

static void stop(void)
{
    g_stop_serial = g_on_serial;
    ++g_stops;
    rx_pass_link_stop(&g_l);
}

/* A STOP the command drain takes after the pass sampled its stop edge: only
 * the count moves, and the service must find it. */
static void drained_stop(void)
{
    g_stop_serial = g_on_serial;
    ++g_stops;
}

/* The repro: ENABLE 1 in force, a new ON taken in the pass of a stop. */
TEST_CASE(an_enable_in_force_survives_a_replacement_on_and_a_stop_in_one_pass)
{
    fresh_link();
    on();
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    on();                               /* a replacement ON ... */
    stop();                             /* ... and the stop edge of its pass */
    CHECK(!rx_pass_link_wants_line(&g_l));
    g_deaf_reads = true;                /* the OFF's first answers are lost */
    g_lose_ack = 0u;
    run(10u);
    g_deaf_reads = false;
    run(60u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);  /* the ENABLE 0 was owed and sent */
    CHECK_EQ(g_bad, 0u);
}

/* The repro: an ON is accepted, the drain then takes a STOP, and the service
 * runs: no ENABLE 1, the ON ends with STOP, and an ON after it runs. */
TEST_CASE(a_stop_drained_between_the_urgent_pass_and_the_service_ends_the_on)
{
    fresh_link();
    on();
    drained_stop();
    run(100u);
    CHECK(!rx_pass_link_wants_line(&g_l));
    CHECK_EQ(feed_reason(), RXP_R_STOP);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(g_bad, 0u);
    on();                               /* the next ON is under the new count */
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    /* And with ENABLE 1 in force: the drained stop owes the ENABLE 0. */
    drained_stop();
    run(60u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK_EQ(g_bad, 0u);
}

/* The SERVO gate is a belief, not the last read: from an ENABLE 1 sent, an
 * output may be fed until a status read after it says ENABLE 0 or not fed. */
TEST_CASE(the_servo_gate_holds_until_a_read_after_the_ack_confirms_nothing_is_fed)
{
    fresh_link();
    run(30u);                           /* a status read: ENABLE 0, FED 0 */
    CHECK(!rx_pass_link_servo_block(&g_l));
    g_deaf_after_en1 = true;
    on();
    run(100u);                          /* ENABLE 1 acked, the reads lost */
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    CHECK(reg(LINK_RP_FED) != 0u);
    CHECK(rx_pass_link_servo_block(&g_l));      /* the old read says FED 0 */
    run(400u);                          /* and the retries time out */
    CHECK(rx_pass_link_servo_block(&g_l));
    g_deaf_reads = false;               /* the link recovers: FED is read */
    g_deaf_after_en1 = false;
    run(30u);
    CHECK(rx_pass_link_servo_block(&g_l));      /* it feeds */
    off();                              /* OFF: ENABLE 0 acked, not yet read */
    g_deaf_reads = true;
    run(30u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK(rx_pass_link_servo_block(&g_l));      /* an ack alone never clears */
    g_deaf_reads = false;
    run(700u);                          /* a read after: ENABLE 0, FED 0 */
    CHECK(!rx_pass_link_servo_block(&g_l));
    CHECK_EQ(g_bad, 0u);
}

/* A link that drops does not prove the IOmcu stopped feeding: the gate stays
 * shut from the link's return until a status read says ENABLE 0. */
TEST_CASE(a_lost_link_keeps_the_belief_until_a_read_after_it_returns)
{
    fresh_link();
    on();
    run(100u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 1u);
    CHECK(rx_pass_link_servo_block(&g_l));
    rx_pass_link_lost(&g_l);                    /* the link drops ... */
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
    CHECK(rx_pass_link_servo_block(&g_l));      /* ... and is back, unread */
    CHECK(feed_fed_may() != 0u);
    /* The IOmcu did not reboot: the panel finds ENABLE 1 and switches it
     * off, and the gate opens with the read that says ENABLE 0. */
    run(200u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK(!rx_pass_link_servo_block(&g_l));
    rx_pass_link_ask(&g_l, 1u, 1u, (uint8_t)RXBUS_SBUS, g_map, false, g_ms);
    run(100u);
    CHECK(rx_pass_link_servo_block(&g_l));
    /* The IOmcu cleared ENABLE on its own (a silent link): a read says 0. */
    rx_pass_link_lost(&g_l);
    g_p.enabled = false;
    rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS, LINK_CAP_RECEIVER);
    CHECK(rx_pass_link_servo_block(&g_l));      /* unread: still shut */
    run(60u);
    CHECK_EQ(reg(LINK_RP_ENABLE), 0u);
    CHECK(!rx_pass_link_servo_block(&g_l));
    CHECK_EQ(feed_fed_may(), 0u);
}

TEST_CASE(random_interleavings_keep_both_invariants)
{
    uint32_t seed = 12345u;

    for (unsigned it = 0u; it < 400u; ++it) {
        fresh_link();
        for (unsigned step = 0u; step < 120u; ++step) {
            seed = seed * 1664525u + 1013904223u;
            switch ((seed >> 24) % 15u) {
            case 0: on(); break;
            case 1: off(); break;
            case 2: stop(); break;
            case 3: on(); stop(); break;        /* a replacement and a stop */
            case 12:                            /* a map change, enabled or not */
                g_map[(seed >> 8) % LINK_RP_CHANNELS] =
                    (uint16_t)((seed >> 12) % 3u == 0u ? 0u : 1u + (seed >> 14) % 16u);
                rx_pass_link_ask(&g_l, 0u, 1u, (uint8_t)RXBUS_SBUS, g_map,
                                 false, g_ms);
                break;
            case 13:                            /* the link drops and returns */
                rx_pass_link_lost(&g_l);
                rx_pass_link_came_up(&g_l, LINK_MINOR_RX_PASS,
                                     LINK_CAP_RECEIVER);
                break;
            case 11: g_deaf_after_en1 = !g_deaf_after_en1; break;
            case 9: drained_stop(); break;      /* the drain, after the sample */
            case 10: on(); drained_stop(); break;
            case 4: g_lose_ack = 1u + (seed >> 8) % 3u; break;
            case 5: g_lose_req = 1u + (seed >> 8) % 2u; break;
            case 6: g_deaf_reads = !g_deaf_reads; break;
            case 7: g_hw_line = !g_hw_line; break;      /* cut, then back */
            case 8:                                      /* the line's bus changes */
                g_p.enabled = false;
                g_p.state = (uint8_t)LINK_RXP_OFF;
                g_p.flags |= LINK_RP_F_BUS;
                break;
            default: break;
            }
            run(5u + (seed >> 16) % 25u);
            /* Whatever the IOmcu feeds, the SERVO gate is shut. */
            if (reg(LINK_RP_FED) != 0u && !rx_pass_link_servo_block(&g_l)) {
                T_FAIL("run %u: the IOmcu feeds outputs and the SERVO gate "
                       "is open", it);
                return;
            }
        }
        CHECK_EQ(g_bad, 0u);
        /* The faults stop: an ask that is not ON leaves the IOmcu at ENABLE 0. */
        g_lose_ack = g_lose_req = 0u;
        g_deaf_reads = false;
        g_hw_line = true;
        run(400u);
        if (!rx_pass_link_wants_line(&g_l)) {
            if (reg(LINK_RP_ENABLE) != 0u) {
                T_FAIL("run %u: not ON and the IOmcu still reads ENABLE 1", it);
                return;
            }
        }
        CHECK_EQ(g_bad, 0u);
    }
}

int main(void)
{
    RUN(an_enable_in_force_survives_a_replacement_on_and_a_stop_in_one_pass);
    RUN(a_stop_drained_between_the_urgent_pass_and_the_service_ends_the_on);
    RUN(the_servo_gate_holds_until_a_read_after_the_ack_confirms_nothing_is_fed);
    RUN(a_lost_link_keeps_the_belief_until_a_read_after_it_returns);
    RUN(random_interleavings_keep_both_invariants);
    return test_summary("rx_pass_link_prop");
}
