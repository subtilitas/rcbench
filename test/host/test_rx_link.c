/*
 * The receiver bus from the byte stream to the screen's feed: S.BUS frames
 * become the characters of the IOmcu's line (events with their 1us stamps),
 * go through rx_port.c (the page, its bursts, records and blocks), through
 * a link exchange to rx_link.c and the S.BUS decoder behind rxbus.h, and
 * come out as the feed the RECEIVER screen draws.  One pass of the IOmcu is
 * 1ms; the panel's service runs every 5ms.  Timeouts are in ms at their
 * limits.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "analyser_screen.h"
#include "link_pages_rx.h"
#include "rx_link.h"
#include "rx_port.h"
#include "rxbus_sbus.h"
#include "rxu_block.h"
#include "safety_gate.h"
#include "settings.h"
#include "ui_text.h"

#define PORTS 4u

/* The wire's record flags are the module's. */
_Static_assert(RX_LINK_F_PARITY == RXU_F_PARITY, "parity");
_Static_assert(RX_LINK_F_FRAMING == RXU_F_FRAMING, "framing");
_Static_assert(RX_LINK_F_LOST == RXU_F_LOST, "lost");
_Static_assert(RX_LINK_F_CONT == RXU_F_CONT, "cont");
_Static_assert(RX_LINK_F_DROP == RXU_F_DROP, "drop");

static rx_port_t g_p;
static rx_link_t g_l;
static rxbus_sbus_t g_s;
static rxbus_t *g_bus;

static struct {
    uint8_t  pin[PORTS];
    bool     take_ok;
    int      takes;
    uint8_t  last_port, last_bus;
    rxu_ev_t ev[4096];
    unsigned n_ev, rd;
    bool     lost_next;
    uint32_t now_us;
} h;

static uint32_t now_ms;
static bool g_deaf;       /* the IOmcu answers nothing */
static bool g_safe, g_stop;
static int g_no_ack;      /* ACK writes to swallow */
static bool g_bad_page;   /* a board that refuses both pages */
static unsigned g_drop;   /* exchanges to leave unanswered, from the next */
static unsigned g_exch;   /* exchanges made */

static uint8_t hk_pin(void *c, uint8_t port)
{
    (void)c;
    return port < PORTS ? h.pin[port] : RX_PORT_NO_PIN;
}

static bool hk_take(void *c, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)c;
    (void)pin;
    ++h.takes;
    h.last_port = port;
    h.last_bus = bus;
    return h.take_ok;
}

static bool hk_give(void *c)
{
    (void)c;
    return true;
}

static void hk_listen(void *c, bool on)
{
    (void)c;
    (void)on;
}

static size_t hk_pull(void *c, rxu_ev_t *out, size_t max, bool *lost)
{
    size_t n = 0;

    (void)c;
    *lost = h.lost_next;
    h.lost_next = false;
    while (n < max && h.rd < h.n_ev && h.ev[h.rd].stamp_us <= h.now_us) {
        out[n++] = h.ev[h.rd++];
    }
    return n;
}

static uint32_t hk_now_us(void *c)
{
    (void)c;
    return h.now_us;
}

static uint32_t hk_ppm(void *c)
{
    (void)c;
    return 0u;
}

static int xchg(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    ++g_exch;
    if (g_drop > 0u) {
        --g_drop;
        return RX_LINK_NO_ANSWER;
    }
    if (g_deaf) {
        return RX_LINK_NO_ANSWER;
    }
    if (g_bad_page) {
        return (int)LINK_NACK_BAD_PAGE;
    }
    if (x->write) {
        if (x->page == LINK_PAGE_RX_CTL && x->off == LINK_RC_W_ACK
            && g_no_ack > 0) {
            --g_no_ack;
            return RX_LINK_NO_ANSWER;
        }
        return (int)rx_port_write(&g_p, x->off, x->n, x->regs, now_ms);
    }
    if (x->page == LINK_PAGE_RX_DATA) {
        rx_port_data_read(&g_p, x->off, x->n, regs);
    } else {
        rx_port_read(&g_p, x->off, x->n, regs);
    }
    return RX_LINK_ACK;
}

static void fresh(void)
{
    const rx_port_hw_t x = {
        .ports = PORTS, .pin = hk_pin, .take = hk_take, .give = hk_give,
        .listen = hk_listen, .pull = hk_pull, .now_us = hk_now_us,
        .err_ppm = hk_ppm,
    };

    memset(&h, 0, sizeof(h));
    h.pin[0] = 0u;
    h.pin[1] = 13u;
    h.pin[2] = 14u;
    h.pin[3] = 15u;
    h.take_ok = true;
    now_ms = 1000u;
    g_deaf = false;
    g_safe = true;
    g_stop = false;
    g_no_ack = 0;
    g_bad_page = false;
    g_drop = 0u;
    g_exch = 0u;
    CHECK(rx_port_init(&g_p, &x));
    g_bus = rxbus_sbus_init(&g_s);
    rx_link_init(&g_l, g_bus);
    rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    rx_port_step(&g_p, true, false, now_ms);
}

/* One ms of both ends: the IOmcu's pass, and every 5th the panel's. */
static void ms(unsigned n)
{
    for (unsigned i = 0; i < n; ++i) {
        ++now_ms;
        h.now_us += 1000u;
        rx_port_step(&g_p, g_safe, g_stop, now_ms);
        if (now_ms % 5u == 0u) {
            (void)rx_link_service(&g_l, now_ms, xchg, NULL);
        }
    }
}

/* An S.BUS frame whose first character arrives at @p at_us. */
static void frame(uint32_t at_us, uint16_t ch0, bool failsafe, bool lost,
                  uint8_t extra_flags)
{
    sbus_frame_t f;
    uint8_t raw[SBUS_FRAME_BYTES];

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = sbus_from_us(1500u);
    }
    f.channel[0] = sbus_from_us(ch0);
    f.failsafe = failsafe;
    f.frame_lost = lost;
    CHECK(sbus_encode(&f, raw));
    for (unsigned i = 0; i < SBUS_FRAME_BYTES; ++i) {
        rxu_ev_t *e = &h.ev[h.n_ev++];

        e->stamp_us = at_us + i * 120u;
        e->byte = raw[i];
        e->flags = (i == 5u) ? extra_flags : 0u;
    }
}

static rx_link_feed_t feed(void)
{
    rx_link_feed_t f;

    rx_link_feed(&g_l, now_ms, &f);
    return f;
}

static void open_line(unsigned port)
{
    rx_link_want(&g_l, true, (uint8_t)port, g_bus);
    ms(40u);
}

/* Frames every 14ms from now on, @p n of them. */
static void frames(unsigned n, uint16_t ch0)
{
    uint32_t at = h.now_us + 2000u;

    for (unsigned i = 0; i < n; ++i) {
        frame(at + i * 14000u, ch0, false, false, 0u);
    }
}

TEST_CASE(the_line_opens_on_the_port_and_bus_asked_and_is_idle_until_then)
{
    fresh();
    ms(60u);
    CHECK_EQ(feed().status, RX_LINK_S_IDLE);
    CHECK_EQ(h.takes, 0);
    open_line(2u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    CHECK_EQ(h.last_port, 2u);
    CHECK_EQ(h.last_bus, RXBUS_SBUS);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(rx_link_held(&g_l, NULL));
}

TEST_CASE(frames_come_out_with_their_channels_and_flags)
{
    rx_link_feed_t f;

    fresh();
    open_line(1u);
    frame(h.now_us + 2000u, 1234u, false, false, 0u);
    ms(40u);
    f = feed();
    CHECK(f.have);
    CHECK_EQ(f.gen, 1u);
    CHECK_EQ(f.frame.n, 16u);
    CHECK_EQ(f.frame.us[0], sbus_to_us(sbus_from_us(1234u)));
    CHECK_EQ(f.frame.us[1], sbus_to_us(sbus_from_us(1500u)));
    CHECK(!f.frame.failsafe);
    CHECK(!f.frame.frame_lost);
    CHECK(!f.silent);
    CHECK_EQ(f.raw_len, SBUS_FRAME_BYTES);
    CHECK_EQ(f.raw[0], SBUS_HEADER);
    CHECK_EQ(f.stats.frames, 1u);
    /* The page's counters come with its status, every 100ms. */
    ms(RX_LINK_STATUS_MS);
    CHECK_EQ(feed().bytes, SBUS_FRAME_BYTES);
}

TEST_CASE(failsafe_and_frame_lost_are_read_from_the_flag_byte)
{
    fresh();
    open_line(0u);
    frame(h.now_us + 2000u, 1500u, true, false, 0u);
    frame(h.now_us + 16000u, 1500u, false, true, 0u);
    ms(60u);
    CHECK_EQ(feed().gen, 2u);
    CHECK(!feed().frame.failsafe);
    CHECK(feed().frame.frame_lost);
}

TEST_CASE(the_silence_is_100ms_for_sbus_at_the_limit)
{
    rx_link_feed_t f;

    fresh();
    open_line(0u);
    frame(h.now_us + 1000u, 1500u, false, false, 0u);
    ms(30u);
    CHECK(feed().have);
    CHECK(!feed().silent);
    /* The last frame came at ms 41ish; walk to 99ms after it. */
    while ((uint32_t)(now_ms - g_l.frame_ms) < 99u) {
        ms(1u);
    }
    CHECK(!feed().silent);
    ms(1u);
    f = feed();
    CHECK(f.silent);
    CHECK_EQ(f.status, RX_LINK_S_RUN);
}

TEST_CASE(a_line_with_no_frame_since_the_open_is_silent_after_100ms)
{
    fresh();
    open_line(0u);
    CHECK_EQ((uint32_t)rxbus_silent_ms(RXBUS_SBUS), 100u);
    while ((uint32_t)(now_ms - g_l.open_ms) < 99u) {
        ms(1u);
    }
    CHECK(!feed().silent);
    ms(1u);
    CHECK(feed().silent);
    CHECK(!feed().have);
}

TEST_CASE(a_parity_error_drops_the_frame_and_the_next_one_decodes)
{
    rx_link_feed_t f;

    fresh();
    open_line(0u);
    frame(h.now_us + 1000u, 1000u, false, false, RXU_EV_PARITY);
    frame(h.now_us + 15000u, 1700u, false, false, 0u);
    ms(50u);
    ms(RX_LINK_STATUS_MS);
    f = feed();
    CHECK_EQ(f.gen, 1u);
    CHECK_EQ(f.frame.us[0], sbus_to_us(sbus_from_us(1700u)));
    CHECK_EQ(f.parity, 1u);
    CHECK_EQ(f.bursts_cut, 1u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
}

TEST_CASE(the_frame_generation_goes_on_across_a_new_session)
{
    rx_link_feed_t f, g;
    uint32_t first;

    fresh();
    open_line(0u);
    frames(2u, 1500u);
    ms(60u);
    f = feed();
    first = f.gen;
    CHECK(f.have);
    CHECK(first >= 1u);
    /* A port change closes and opens the line between two render passes. */
    rx_link_want(&g_l, true, 1u, g_bus);
    ms(60u);
    g = feed();
    CHECK(!g.have);
    CHECK_EQ(g.gen, first);
    frames(1u, 1800u);
    ms(60u);
    g = feed();
    CHECK(g.have);
    CHECK(g.gen > first);
    CHECK_EQ(g.frame.us[0], sbus_to_us(sbus_from_us(1800u)));
}

TEST_CASE(a_low_stop_bit_counts_as_framing_and_drops_the_burst)
{
    rx_link_feed_t f;

    fresh();
    open_line(0u);
    frame(h.now_us + 1000u, 1000u, false, false, RXU_EV_FRAMING);
    ms(40u);
    ms(RX_LINK_STATUS_MS);
    f = feed();
    CHECK_EQ(f.gen, 0u);
    CHECK_EQ(f.framing, 1u);
    CHECK_EQ(f.bursts_cut, 1u);
}

TEST_CASE(a_lost_byte_resyncs_the_decoder_for_the_next_frame)
{
    fresh();
    open_line(0u);
    frame(h.now_us + 1000u, 1000u, false, false, 0u);
    h.lost_next = true;
    frame(h.now_us + 15000u, 1800u, false, false, 0u);
    ms(50u);
    ms(RX_LINK_STATUS_MS);
    CHECK_EQ(feed().gen, 2u);
    CHECK(feed().lost >= 1u);
    CHECK_EQ(feed().frame.us[0], sbus_to_us(sbus_from_us(1800u)));
}

TEST_CASE(the_panel_stop_parks_the_line_and_the_screen_says_stopped)
{
    fresh();
    open_line(0u);
    frames(3u, 1500u);
    ms(20u);
    rx_link_stop(&g_l);
    ms(30u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    /* It stays held until the screen asks again. */
    ms(300u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    rx_link_want(&g_l, false, 0u, g_bus);
    ms(20u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    rx_link_want(&g_l, true, 0u, g_bus);
    ms(40u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
}

TEST_CASE(a_restart_after_a_stop_closes_and_opens_through_the_status_reads)
{
    fresh();
    open_line(0u);
    frames(3u, 1500u);
    ms(20u);
    rx_link_stop(&g_l);
    ms(30u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    ms(300u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    h.takes = 0;
    /* What the panel does for the tap, then its status reads go on. */
    rx_link_restart(&g_l);
    ms(RX_LINK_STATUS_MS * 3u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    /* One request restarts once. */
    ms(300u);
    CHECK_EQ(h.takes, 1);
}

TEST_CASE(a_restart_while_the_page_is_free_opens_at_once)
{
    fresh();
    g_deaf = false;
    rx_link_want(&g_l, true, 0u, g_bus);
    h.take_ok = false;
    ms(60u);
    CHECK_EQ(feed().status, RX_LINK_S_REFUSED);
    h.take_ok = true;
    rx_link_restart(&g_l);
    ms(RX_LINK_STATUS_MS * 3u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

TEST_CASE(a_board_without_the_receiver_page_is_polled_for_nothing)
{
    fresh();
    /* Boards 3 and 4 at protocol 4.51: the minor is there, the bit is not. */
    rx_link_came_up(&g_l, LINK_MINOR_RX, 0u);
    rx_link_want(&g_l, true, 0u, g_bus);
    g_exch = 0u;
    ms(200u);
    CHECK_EQ(g_exch, 0u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    /* A board that says it has them and refuses: one read, then none. */
    g_bad_page = true;
    rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    ms(200u);
    CHECK(g_exch <= 1u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    g_exch = 0u;
    ms(200u);
    CHECK_EQ(g_exch, 0u);
    /* A new link-up asks again. */
    g_bad_page = false;
    rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    ms(60u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

TEST_CASE(a_pass_with_three_status_reads_leaves_the_data_read_and_its_ack_for_the_next)
{
    unsigned n;

    fresh();
    open_line(0u);
    frames(2u, 1500u);
    ms(1u);
    /* Codex's repro: two status reads unanswered, a RUN status read, and a
     * block waiting: the old pass made 5 exchanges. */
    rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    g_drop = 2u;
    g_exch = 0u;
    now_ms += 20u;
    h.now_us += 20000u;
    rx_port_step(&g_p, true, false, now_ms);
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK(g_exch <= RX_LINK_PASS_MAX);
    CHECK_EQ(n, g_exch);
    CHECK_EQ(g_exch, 3u);
    /* The next pass reads the block and acknowledges it. */
    g_exch = 0u;
    now_ms += 6u;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(n, g_exch);
    CHECK(g_exch <= RX_LINK_PASS_MAX);
}

static uint32_t g_rng;

static uint32_t rnd(uint32_t n)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return n == 0u ? 0u : g_rng % n;
}

TEST_CASE(no_service_pass_makes_more_exchanges_than_the_pass_limit)
{
    for (uint32_t seed = 1u; seed <= 300u; ++seed) {
        g_rng = (seed * 2654435761u) | 1u;
        fresh();
        rx_link_want(&g_l, true, (uint8_t)rnd(4u), g_bus);
        for (unsigned k = 0u; k < 400u; ++k) {
            unsigned n;

            switch (rnd(12u)) {
            case 0u:
                g_drop = rnd(5u);          /* some exchanges unanswered */
                break;
            case 1u:
                g_deaf = rnd(2u) != 0u;
                break;
            case 2u:
                g_bad_page = rnd(4u) == 0u;
                break;
            case 3u:
                rx_link_came_up(&g_l, LINK_MINOR_RX,
                                rnd(5u) != 0u ? LINK_CAP_RECEIVER : 0u);
                break;
            case 4u:
                frame(h.now_us + 1000u, 1000u + (uint16_t)rnd(800u),
                      rnd(4u) == 0u, false, 0u);
                break;
            case 5u:
                rx_link_stop(&g_l);
                break;
            case 6u:
                rx_link_want(&g_l, rnd(3u) != 0u, (uint8_t)rnd(4u), g_bus);
                break;
            case 7u:
                rx_link_restart(&g_l);
                break;
            default:
                break;
            }
            now_ms += 1u + rnd(12u);
            h.now_us += 1000u * (1u + rnd(12u));
            rx_port_step(&g_p, true, false, now_ms);
            g_exch = 0u;
            n = rx_link_service(&g_l, now_ms, xchg, NULL);
            CHECK(g_exch <= RX_LINK_PASS_MAX);
            CHECK_EQ(n, g_exch);
        }
    }
}

TEST_CASE(a_disarm_does_not_park_the_line_but_a_stop_edge_does)
{
    fresh();
    open_line(3u);
    g_safe = true;
    ms(20u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    g_stop = true;
    ms(2u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    g_stop = false;
    ms(RX_LINK_STATUS_MS + 40u);
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
}

TEST_CASE(a_block_whose_ack_is_lost_is_not_fed_twice)
{
    fresh();
    open_line(0u);
    g_no_ack = 2;
    frame(h.now_us + 1000u, 1500u, false, false, 0u);
    ms(60u);
    CHECK_EQ(feed().gen, 1u);
    CHECK_EQ(feed().stats.frames, 1u);
    CHECK_EQ(g_p.blocks.acked >= 1u, 1);
}

TEST_CASE(a_new_port_or_bus_closes_the_line_and_opens_it_again)
{
    fresh();
    open_line(0u);
    CHECK_EQ(h.last_port, 0u);
    rx_link_want(&g_l, true, 3u, g_bus);
    ms(60u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.last_port, 3u);
    CHECK_EQ(h.takes, 2);
}

TEST_CASE(a_refused_open_is_shown_and_tried_again_after_1000ms)
{
    fresh();
    h.pin[2] = RX_PORT_NO_PIN;
    rx_link_want(&g_l, true, 2u, g_bus);
    ms(40u);
    CHECK_EQ(feed().status, RX_LINK_S_REFUSED);
    CHECK_EQ(feed().refusal, LINK_RX_REF_NO_PIN);
    h.pin[2] = 14u;
    ms(900u);
    CHECK_EQ(feed().status, RX_LINK_S_REFUSED);
    ms(300u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

TEST_CASE(an_iomcu_without_the_pages_or_without_an_answer_is_told_apart)
{
    fresh();
    rx_link_came_up(&g_l, LINK_MINOR_RX - 1u, LINK_CAP_RECEIVER);
    rx_link_want(&g_l, true, 0u, g_bus);
    ms(40u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    rx_link_came_up(&g_l, LINK_MINOR_RX, LINK_CAP_RECEIVER);
    ms(40u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    g_deaf = true;
    ms(100u);
    CHECK_EQ(feed().status, RX_LINK_S_OPENING);
    rx_link_lost(&g_l);
    CHECK_EQ(feed().status, RX_LINK_S_DOWN);
}

TEST_CASE(the_screen_is_fed_from_the_link_and_shows_the_frames)
{
    unsigned hz = 0u;

    fresh();
    open_line(0u);
    frames(120u, 1600u);
    for (unsigned i = 0; i < 1700u; ++i) {
        ms(1u);
        if (i % 33u == 0u) {
            rx_link_feed_t f = feed();

            analyser_screen_feed(&f);
        }
    }
    CHECK(feed().gen >= 118u);
    CHECK(analyser_screen_rate(&hz));
    CHECK(hz >= 68u && hz <= 74u);
}

/* ----------------------------------------------------- the screen's side */

static float g_kept[SETTING_COUNT];
static bool g_have_kept;

static bool mem_load(float *values, int count)
{
    if (!g_have_kept) {
        return false;
    }
    memcpy(values, g_kept, (size_t)count * sizeof(float));
    return true;
}

static bool mem_save(const float *values, int count)
{
    memcpy(g_kept, values, (size_t)count * sizeof(float));
    g_have_kept = true;
    return true;
}

static const settings_store_t k_mem = { mem_load, mem_save, NULL, NULL };

static const ui_screen_t *g_scr;

static void screen_fresh(void)
{
    bool open, restart;
    uint8_t port, bus;

    g_have_kept = false;
    settings_set_store(&k_mem);
    settings_init();
    g_scr = analyser_screen();
    g_scr->reset();
    g_scr->enter();
    rx_want_poll(&open, &port, &bus, &restart);
}

static void tap(int x, int y)
{
    touch_event_t e = { TOUCH_EVENT_DOWN, { 1u, (int16_t)x, (int16_t)y, 50u },
                        0u };

    g_scr->event(&e);
    e.type = TOUCH_EVENT_UP;
    g_scr->event(&e);
}

TEST_CASE(the_screen_asks_for_the_line_on_entry_and_gives_it_back_on_leaving)
{
    bool open = false, restart = false;
    uint8_t port = 9u, bus = 9u;

    screen_fresh();
    g_scr->leave();
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(!open);
    g_scr->enter();
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(open);
    CHECK_EQ(port, 0u);
    CHECK_EQ(bus, (uint8_t)RXBUS_SBUS);
}

TEST_CASE(the_port_face_opens_a_list_and_a_row_chooses_the_port)
{
    bool open = false, restart = false;
    uint8_t port = 9u, bus = 9u;

    screen_fresh();
    tap(600, 30);              /* the port face */
    tap(600, 64 + 2 * 48 + 24); /* the third row */
    CHECK_EQ(settings_get_int(SET_RX_PORT), 2);
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(open);
    CHECK_EQ(port, 2u);
    /* A tap outside an open list closes it and chooses nothing. */
    tap(600, 30);
    tap(100, 500);
    tap(600, 64 + 24);
    CHECK_EQ(settings_get_int(SET_RX_PORT), 2);
}

TEST_CASE(the_bus_face_is_locked_while_one_bus_is_decoded)
{
    screen_fresh();
    tap(390, 30);
    tap(390, 64 + 24);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 1);   /* S.BUS, unchanged */
}

TEST_CASE(a_tap_on_the_state_asks_the_line_again_after_a_stop)
{
    rx_link_feed_t f;
    bool open, restart;
    uint8_t port, bus;

    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_STOPPED;
    analyser_screen_feed(&f);
    tap(880, 40);
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(open);
    CHECK(restart);
    /* A line that listens takes no such tap. */
    f.status = RX_LINK_S_RUN;
    analyser_screen_feed(&f);
    tap(880, 40);
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(!restart);
}

TEST_CASE(the_error_counters_move_without_a_valid_frame)
{
    rx_link_feed_t f;
    rxbus_stats_t st;

    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.have = true;
    f.gen = 1u;
    f.stats.frames = 1u;
    analyser_screen_feed(&f);
    /* The generation stays: frames are rejected, bytes are dropped. */
    f.stats.resyncs = 7u;
    f.stats.bad_tail = 3u;
    analyser_screen_feed(&f);
    analyser_screen_stats(&st);
    CHECK_EQ(st.resyncs, 7u);
    CHECK_EQ(st.bad_tail, 3u);
    CHECK_EQ(st.frames, 1u);
}

TEST_CASE(every_state_line_fits_the_three_rows_of_the_state_card)
{
    const ui_text_id_t ids[] = { TX_AN_WHY_DOWN, TX_AN_WHY_NO_PAGE,
                                 TX_AN_WHY_OPENING, TX_AN_WHY_HELD,
                                 TX_AN_WHY_UNSAFE, TX_AN_WHY_NO_PIN,
                                 TX_AN_WHY_REFUSED, TX_AN_WHY_STOPPED,
                                 TX_AN_WHY_NOT_BACK, TX_AN_WHY_SILENT,
                                 TX_AN_WHY_FAILSAFE, TX_AN_WHY_LOST,
                                 TX_AN_WHY_LIVE };

    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            CHECK(analyser_screen_why_lines(ui_tr(ids[i])) <= 3);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_feed_in_every_state_leaves_the_screen_drawing)
{
    static gfx_color_t fbuf[1024 * 600];
    gfx_canvas_t cv;

    gfx_canvas_init(&cv, fbuf, 1024, 600, 1024);
    screen_fresh();
    for (unsigned st = 0; st <= RX_LINK_S_NOT_BACK; ++st) {
        rx_link_feed_t f;

        memset(&f, 0, sizeof(f));
        f.status = (uint8_t)st;
        f.refusal = LINK_RX_REF_HELD;
        analyser_screen_feed(&f);
        g_scr->render(&cv, 0);
        g_scr->render(&cv, 1);
    }
}

int main(void)
{
    RUN(the_line_opens_on_the_port_and_bus_asked_and_is_idle_until_then);
    RUN(frames_come_out_with_their_channels_and_flags);
    RUN(failsafe_and_frame_lost_are_read_from_the_flag_byte);
    RUN(the_silence_is_100ms_for_sbus_at_the_limit);
    RUN(a_line_with_no_frame_since_the_open_is_silent_after_100ms);
    RUN(a_parity_error_drops_the_frame_and_the_next_one_decodes);
    RUN(the_frame_generation_goes_on_across_a_new_session);
    RUN(a_low_stop_bit_counts_as_framing_and_drops_the_burst);
    RUN(a_lost_byte_resyncs_the_decoder_for_the_next_frame);
    RUN(the_panel_stop_parks_the_line_and_the_screen_says_stopped);
    RUN(a_restart_after_a_stop_closes_and_opens_through_the_status_reads);
    RUN(a_restart_while_the_page_is_free_opens_at_once);
    RUN(a_board_without_the_receiver_page_is_polled_for_nothing);
    RUN(a_pass_with_three_status_reads_leaves_the_data_read_and_its_ack_for_the_next);
    RUN(no_service_pass_makes_more_exchanges_than_the_pass_limit);
    RUN(a_disarm_does_not_park_the_line_but_a_stop_edge_does);
    RUN(a_block_whose_ack_is_lost_is_not_fed_twice);
    RUN(a_new_port_or_bus_closes_the_line_and_opens_it_again);
    RUN(a_refused_open_is_shown_and_tried_again_after_1000ms);
    RUN(an_iomcu_without_the_pages_or_without_an_answer_is_told_apart);
    RUN(the_screen_is_fed_from_the_link_and_shows_the_frames);
    RUN(the_screen_asks_for_the_line_on_entry_and_gives_it_back_on_leaving);
    RUN(the_port_face_opens_a_list_and_a_row_chooses_the_port);
    RUN(the_bus_face_is_locked_while_one_bus_is_decoded);
    RUN(a_tap_on_the_state_asks_the_line_again_after_a_stop);
    RUN(the_error_counters_move_without_a_valid_frame);
    RUN(every_state_line_fits_the_three_rows_of_the_state_card);
    RUN(a_feed_in_every_state_leaves_the_screen_drawing);
    return test_summary("rx_link");
}
