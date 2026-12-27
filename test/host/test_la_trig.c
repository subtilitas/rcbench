/**
 * @file
 * @brief The bench logic analyser's trigger over an edge stream and its UART
 *         decoder (protocols/la/la_trig.c, la_uart.c).
 *
 * Under test: NONE, EDGE and LEVEL on the stream's first events, EDGE
 * blind to the span's unselected pins; 8N1 bytes at 19,200 and 115,200
 * baud over 1us stamps; a UART pattern read from a ring across its end;
 * a stop bit held low, which drops the byte and every pattern through it;
 * a sender 3% fast and 3% slow, which decodes, and 6% slow, which does
 * not; a pattern that overlaps itself; a byte that ends with no edge after
 * it; a start bit too short to be one; a line that starts low; stamps
 * that wrap inside a byte; an edge on a sample's own stamp, which the
 * sample reads before it.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "la_cfg.h"
#include "la_trig.h"
#include "la_uart.h"

#define MAXEV 512u
#define STAMP_HZ 1000000.0

/* A synthetic edge stream: the UART line on bit 2 of the span, another
 * pin of the span on bit 0.  Times are in stamp ticks from @c base. */
typedef struct {
    uint32_t st[MAXEV];
    uint32_t ts[MAXEV];
    uint32_t start[16]; /* the event of each byte's start bit */
    uint32_t bytes;
    uint32_t n;
    uint32_t state;
    uint32_t base;
    double   t;
} line_t;

#define UART_BIT 2u
#define OTHER_BIT 0u

static line_t   L;
static la_trig_t T;

/* An event at time @p t with the state as it is. */
static void push(double t)
{
    if (L.n < MAXEV) {
        L.st[L.n] = L.state;
        L.ts[L.n] = L.base + (uint32_t)t;
        L.n++;
    }
}

/* The line at @p level from time @p t on; an event when it changes. */
static void level(uint32_t lv, double t)
{
    const uint32_t now = (L.state >> UART_BIT) & 1u;
    if (now != lv) {
        L.state ^= 1u << UART_BIT;
        push(t);
    }
}

/* A new stream: event 0 at time 0, the line high. */
static void fresh(uint32_t base)
{
    memset(&L, 0, sizeof(L));
    L.base  = base;
    L.state = 1u << UART_BIT;
    push(0.0);
    L.t = 50.0;
}

/* One 8N1 byte at @p baud; the stop bit low when @p stop_low, the line
 * going high after it. */
static void send(uint8_t b, double baud, int stop_low)
{
    const double bit = STAMP_HZ / baud;
    if (L.bytes < 16u) {
        L.start[L.bytes++] = L.n;
    }
    level(0u, L.t);
    for (uint32_t k = 0u; k < 8u; k++) {
        level((b >> k) & 1u, L.t + (double)(k + 1u) * bit);
    }
    level(stop_low ? 0u : 1u, L.t + 9.0 * bit);
    L.t += 10.0 * bit;
    level(1u, L.t);
}

/* An edge of the other pin of the span at the present time. */
static void other(void)
{
    L.state ^= 1u << OTHER_BIT;
    push(L.t);
    L.t += 3.0;
}

/* A plan for a UART trigger on gpio 15 at @p baud: the span 13 to 16, the
 * line on bit 2. */
static la_plan_t plan_uart(uint32_t baud, const uint8_t *pat, uint8_t len,
                           la_trigdef_t *d)
{
    la_req_t r;
    la_plan_t p;
    la_req_default(&r);
    r.pin_count = 2;
    r.pins[0] = 13;
    r.pins[1] = 15;
    memset(d, 0, sizeof(*d));
    d->kind = LA_TRIG_UART;
    d->gpio = 15;
    d->baud = baud;
    d->len  = len;
    memcpy(d->pattern, pat, len);
    r.trig = *d;
    (void)la_cfg_check(&la_board_rbmod, &r, NULL, &p);
    return p;
}

/* The stream into the trigger; the event it fired on, or -1. */
static long feed(void)
{
    for (uint32_t i = 0u; i < L.n; i++) {
        if (la_trig_event(&T, L.st[i], L.ts[i])) {
            return (long)T.index;
        }
    }
    if (la_trig_idle(&T, L.base + (uint32_t)L.t + 1000u)) {
        return (long)T.index;
    }
    return -1;
}

/* The trigger for a pattern at @p baud over the present stream. */
static long run_uart(uint32_t baud, const uint8_t *pat, uint8_t len)
{
    la_trigdef_t d;
    const la_plan_t p = plan_uart(baud, pat, len, &d);
    CHECK_EQ(p.err, LA_OK);
    la_trig_init(&T, &d, &p);
    return feed();
}

TEST_CASE(none_fires_on_event_0_edge_on_a_selected_change)
{
    la_trigdef_t d;
    memset(&d, 0, sizeof(d));
    la_plan_t p;
    memset(&p, 0, sizeof(p));
    p.mask = 1u << UART_BIT;
    p.span_base = 13;
    d.kind = LA_TRIG_NONE;
    la_trig_init(&T, &d, &p);
    CHECK(la_trig_event(&T, 0x4u, 77u));
    CHECK_EQ(T.index, 0u);
    CHECK_EQ(T.stamp, 77u);
    CHECK(!la_trig_event(&T, 0x0u, 78u));

    /* EDGE: the other pin of the span changes first and does not fire. */
    d.kind = LA_TRIG_EDGE;
    la_trig_init(&T, &d, &p);
    CHECK(!la_trig_event(&T, 0x4u, 10u));
    CHECK(!la_trig_event(&T, 0x5u, 20u));
    CHECK(!la_trig_event(&T, 0x4u, 30u));
    CHECK(la_trig_event(&T, 0x0u, 40u));
    CHECK_EQ(T.index, 3u);
    CHECK_EQ(T.stamp, 40u);
    CHECK_EQ(T.end, 40u);
    /* An unknown trigger never fires. */
    d.kind = (la_trig_kind_t)9;
    la_trig_init(&T, &d, &p);
    CHECK(!la_trig_event(&T, 0x4u, 1u));
    CHECK(!la_trig_idle(&T, 100u));
}

TEST_CASE(level_fires_on_the_first_event_at_the_level)
{
    la_trigdef_t d;
    memset(&d, 0, sizeof(d));
    la_plan_t p;
    memset(&p, 0, sizeof(p));
    p.span_base = 13;
    d.kind  = LA_TRIG_LEVEL;
    d.gpio  = 15;
    d.level = 0;
    la_trig_init(&T, &d, &p);
    CHECK(!la_trig_event(&T, 0x4u, 1u));
    CHECK(!la_trig_event(&T, 0x5u, 2u));
    CHECK(la_trig_event(&T, 0x1u, 3u));
    CHECK_EQ(T.index, 2u);
    /* Event 0 already at the level. */
    d.level = 1;
    la_trig_init(&T, &d, &p);
    CHECK(la_trig_event(&T, 0x4u, 9u));
    CHECK_EQ(T.index, 0u);
}

TEST_CASE(bytes_decode_at_19200_and_115200_baud)
{
    static const uint8_t all[] = { 0x00, 0xFF, 0x55, 0xAA, 0x0F, 0x80, 0x01 };
    const uint32_t bauds[2] = { 19200u, 115200u };
    for (uint32_t k = 0u; k < 2u; k++) {
        fresh(1000u);
        for (uint32_t i = 0u; i < sizeof(all); i++) {
            send(all[i], bauds[k], 0);
            L.t += 7.0;
        }
        CHECK_EQ(run_uart(bauds[k], all, (uint8_t)sizeof(all)), L.start[0]);
        CHECK_EQ(T.uart.bytes, 7u);
        CHECK_EQ(T.uart.framing, 0u);
        CHECK_EQ(T.stamp, L.ts[L.start[0]]);
    }
}

TEST_CASE(a_pattern_matches_across_the_end_of_a_ring)
{
    static const uint8_t pat[2] = { 0x55, 0xAA };
    fresh(5000u);
    send(0x12, 19200.0, 0);
    other();
    send(0x55, 19200.0, 0);
    send(0xAA, 19200.0, 0);
    other();
    const uint32_t cap = 64u;
    CHECK(L.n < cap);
    /* Event 0 in slot cap - 20: the pattern's bytes lie on both sides of
     * the ring's end. */
    const uint32_t from = cap - 20u;
    CHECK(L.start[1] < 20u);
    CHECK(L.start[2] + 9u > 20u);
    uint32_t stamps[64];
    uint8_t  states[64];
    memset(stamps, 0, sizeof(stamps));
    memset(states, 0, sizeof(states));
    for (uint32_t i = 0u; i < L.n; i++) {
        stamps[(from + i) % cap] = L.ts[i];
        states[(from + i) % cap] = (uint8_t)L.st[i];
    }
    la_trigdef_t d;
    const la_plan_t p = plan_uart(19200u, pat, 2u, &d);
    CHECK(p.ring);
    la_trig_init(&T, &d, &p);
    const uint32_t got = la_trig_ring(&T, stamps, states, cap, from, L.n);
    CHECK(T.fired);
    CHECK_EQ(T.index, L.start[1]);
    CHECK_EQ(T.stamp, L.ts[L.start[1]]);
    /* It fired at the other pin's edge after the 0xAA, the first event
     * past the stop bit's middle. */
    CHECK_EQ(got, L.n);
    CHECK(T.end > T.stamp);
    /* Fired, it reads no more. */
    CHECK_EQ(la_trig_ring(&T, stamps, states, cap, from, L.n), 0u);
    CHECK_EQ(la_trig_ring(&T, stamps, states, 0u, from, L.n), 0u);
}

TEST_CASE(the_ring_read_stops_at_the_event_that_fires)
{
    la_trigdef_t d;
    memset(&d, 0, sizeof(d));
    la_plan_t p;
    memset(&p, 0, sizeof(p));
    p.mask = 0x1u;
    d.kind = LA_TRIG_EDGE;
    la_trig_init(&T, &d, &p);
    const uint32_t stamps[4] = { 30u, 40u, 10u, 20u };
    const uint8_t  states[4] = { 1u, 1u, 0u, 0u };
    /* From slot 2: states 0, 0, 1 (fires), 1. */
    CHECK_EQ(la_trig_ring(&T, stamps, states, 4u, 2u, 9u), 3u);
    CHECK_EQ(T.index, 2u);
    CHECK_EQ(T.stamp, 30u);
    la_trig_init(&T, &d, &p);
    CHECK_EQ(la_trig_ring(&T, stamps, states, 4u, 2u, 2u), 2u);
    CHECK(!T.fired);
}

TEST_CASE(a_low_stop_bit_drops_the_byte_and_the_pattern)
{
    static const uint8_t pat[2] = { 0x55, 0xAA };
    fresh(0u);
    send(0x55, 19200.0, 0);
    send(0xAA, 19200.0, 1);
    L.t += 200.0;
    send(0x55, 19200.0, 0);
    send(0xAA, 19200.0, 0);
    CHECK_EQ(run_uart(19200u, pat, 2u), L.start[2]);
    CHECK_EQ(T.uart.framing, 1u);
    CHECK_EQ(T.uart.bytes, 3u);

    /* No good pair after it: nothing fires. */
    fresh(0u);
    send(0x55, 19200.0, 0);
    send(0xAA, 19200.0, 1);
    L.t += 200.0;
    CHECK_EQ(run_uart(19200u, pat, 2u), -1);
    CHECK(!T.fired);
    CHECK_EQ(T.uart.framing, 1u);

    /* A framing error between the two bytes breaks the pattern too. */
    fresh(0u);
    send(0x55, 19200.0, 0);
    send(0x00, 19200.0, 1);
    send(0xAA, 19200.0, 0);
    CHECK_EQ(run_uart(19200u, pat, 2u), -1);
}

TEST_CASE(a_sender_3_percent_off_decodes)
{
    static const uint8_t pat[3] = { 0x00, 0x7F, 0xFE };
    const double rates[2] = { 19200.0 * 1.03, 19200.0 * 0.97 };
    for (uint32_t k = 0u; k < 2u; k++) {
        fresh(0u);
        send(0x00, rates[k], 0);
        send(0x7F, rates[k], 0);
        send(0xFE, rates[k], 0);
        CHECK_EQ(run_uart(19200u, pat, 3u), L.start[0]);
        CHECK_EQ(T.uart.framing, 0u);
    }
}

TEST_CASE(a_sender_6_percent_slow_does_not)
{
    /* The stop bit's sample falls into data bit 7, which is 0. */
    static const uint8_t pat[1] = { 0x00 };
    fresh(0u);
    send(0x00, 19200.0 * 0.94, 0);
    CHECK_EQ(run_uart(19200u, pat, 1u), -1);
    CHECK_EQ(T.uart.framing, 1u);
}

TEST_CASE(a_pattern_that_overlaps_itself_is_found)
{
    static const uint8_t pat[3] = { 0x55, 0x55, 0xAA };
    fresh(0u);
    send(0x55, 115200.0, 0);
    send(0x55, 115200.0, 0);
    send(0x55, 115200.0, 0);
    send(0xAA, 115200.0, 0);
    CHECK_EQ(run_uart(115200u, pat, 3u), L.start[1]);
}

TEST_CASE(a_byte_with_no_edge_after_it_ends_when_time_passes)
{
    /* 0x80: data bit 7 high, so the last edge is the rise into bit 7. */
    static const uint8_t pat[1] = { 0x80 };
    fresh(0u);
    send(0x80, 19200.0, 0);
    la_trigdef_t d;
    const la_plan_t p = plan_uart(19200u, pat, 1u, &d);
    la_trig_init(&T, &d, &p);
    for (uint32_t i = 0u; i < L.n; i++) {
        CHECK(!la_trig_event(&T, L.st[i], L.ts[i]));
    }
    /* Before the stop bit's middle, 9.5 bits of 52.08us after the start. */
    const uint32_t s = L.ts[L.start[0]];
    CHECK(!la_trig_idle(&T, s + 494u));
    CHECK(la_trig_idle(&T, s + 497u));
    CHECK_EQ(T.end, s + 494u);
    CHECK(!la_trig_idle(&T, s + 900u));
}

TEST_CASE(a_short_low_pulse_is_no_start_bit)
{
    static const uint8_t pat[1] = { 0x31 };
    fresh(0u);
    /* 10us low at 19,200 baud: the start bit's middle is at 26us. */
    level(0u, L.t);
    level(1u, L.t + 10.0);
    L.t += 100.0;
    send(0x31, 19200.0, 0);
    CHECK_EQ(run_uart(19200u, pat, 1u), L.start[0]);
    CHECK_EQ(T.uart.glitches, 1u);
    CHECK_EQ(T.uart.bytes, 1u);
}

TEST_CASE(a_line_that_starts_low_waits_for_high)
{
    static const uint8_t pat[1] = { 0x42 };
    fresh(0u);
    L.state = 0u; /* event 0 with the line low */
    L.st[0] = 0u;
    L.t = 300.0;
    level(1u, L.t);
    L.t += 100.0;
    send(0x42, 9600.0, 0);
    CHECK_EQ(run_uart(9600u, pat, 1u), L.start[0]);
    CHECK_EQ(T.uart.bytes, 1u);
    CHECK_EQ(T.uart.glitches, 0u);
}

TEST_CASE(stamps_that_wrap_inside_a_byte_decode)
{
    static const uint8_t pat[2] = { 0xC3, 0x3C };
    fresh(0xFFFFFF00u);
    send(0xC3, 19200.0, 0);
    send(0x3C, 19200.0, 0);
    CHECK(L.ts[L.n - 1u] < 0x1000u);
    CHECK_EQ(run_uart(19200u, pat, 2u), L.start[0]);
}

TEST_CASE(the_decoder_alone_reports_framing_and_idles)
{
    la_uart_t u;
    la_uart_byte_t b;
    la_uart_init(&u, 0u, 1000000u, 1u);
    CHECK_EQ(u.bit_q16, 0u);
    /* 100,000 baud on 1us stamps: 10 ticks a bit. */
    la_uart_init(&u, 100000u, 1000000u, 1u);
    CHECK_EQ(la_uart_edge(&u, 0u, 1000u, 1u, &b), LA_UART_NONE);
    /* The line stays low past the stop bit: a break. */
    CHECK_EQ(la_uart_until(&u, 1200u, &b), LA_UART_FRAMING);
    CHECK_EQ(b.value, 0u);
    CHECK_EQ(b.end, 1095u);
    CHECK_EQ(b.index, 1u);
    /* A fall while waiting for high is not a start bit. */
    CHECK_EQ(la_uart_edge(&u, 0u, 1300u, 2u, &b), LA_UART_NONE);
    CHECK_EQ(la_uart_edge(&u, 1u, 1400u, 3u, &b), LA_UART_NONE);
    CHECK_EQ(la_uart_until(&u, 2000u, &b), LA_UART_NONE);
    CHECK_EQ(u.framing, 1u);
}

TEST_CASE(a_sample_at_an_edge_stamp_reads_the_level_before_it)
{
    /* 100,000 baud on 1us stamps: data bit 0's middle is at 1015, and the
     * rise into bit 1 lands on it.  Bit 0 reads low: 0xFE. */
    la_uart_t u;
    la_uart_byte_t b;
    la_uart_init(&u, 100000u, 1000000u, 1u);
    CHECK_EQ(la_uart_edge(&u, 0u, 1000u, 1u, &b), LA_UART_NONE);
    CHECK_EQ(la_uart_edge(&u, 1u, 1015u, 2u, &b), LA_UART_NONE);
    CHECK_EQ(la_uart_until(&u, 2000u, &b), LA_UART_BYTE);
    CHECK_EQ(b.value, 0xFEu);
    /* The stop bit's middle at 1095: an edge there ends the byte first. */
    la_uart_init(&u, 100000u, 1000000u, 1u);
    CHECK_EQ(la_uart_edge(&u, 0u, 1000u, 1u, &b), LA_UART_NONE);
    CHECK_EQ(la_uart_edge(&u, 1u, 1010u, 2u, &b), LA_UART_NONE);
    CHECK_EQ(la_uart_edge(&u, 0u, 1095u, 3u, &b), LA_UART_BYTE);
    CHECK_EQ(b.value, 0xFFu);
    CHECK_EQ(b.end, 1095u);
    /* The fall at 1095 is the next start bit. */
    CHECK_EQ(la_uart_until(&u, 1200u, &b), LA_UART_FRAMING);
    CHECK_EQ(b.start, 1095u);
}

int main(void)
{
    RUN(none_fires_on_event_0_edge_on_a_selected_change);
    RUN(level_fires_on_the_first_event_at_the_level);
    RUN(bytes_decode_at_19200_and_115200_baud);
    RUN(a_pattern_matches_across_the_end_of_a_ring);
    RUN(the_ring_read_stops_at_the_event_that_fires);
    RUN(a_low_stop_bit_drops_the_byte_and_the_pattern);
    RUN(a_sender_3_percent_off_decodes);
    RUN(a_sender_6_percent_slow_does_not);
    RUN(a_pattern_that_overlaps_itself_is_found);
    RUN(a_byte_with_no_edge_after_it_ends_when_time_passes);
    RUN(a_short_low_pulse_is_no_start_bit);
    RUN(a_line_that_starts_low_waits_for_high);
    RUN(stamps_that_wrap_inside_a_byte_decode);
    RUN(the_decoder_alone_reports_framing_and_idles);
    RUN(a_sample_at_an_edge_stamp_reads_the_level_before_it);
    return test_summary("la_trig");
}
