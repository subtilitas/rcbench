/*
 * The panel's end of the frames the IOmcu decodes (rx_link.c,
 * rx_frame_link.c) against the IOmcu's page (rx_port.c, rx_frames.c,
 * rx_frame_page.c): CRSF at 150Hz to 1000Hz and SUMD with 16 and 32 channels
 * run for 10s with the panel's pass at 18ms and at 25ms, every frame counted,
 * the newest one shown, no error counted, and the CAN frames under a share
 * of the bus.  Then the errors, a stop between the two reads, a lost
 * answer, a session the panel did not see start, and the older ends: an
 * IOmcu of link 4.58 and one of 4.59 without the capability take the raw
 * path.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "crsf.h"
#include "sumd.h"

/* What the receiver sends. */
typedef struct {
    rxbus_id_t bus;
    unsigned   ch;          /* SUMD: channels */
    uint32_t   period_us;
    uint32_t   link_us;     /* CRSF: a link report this often; 0 none */
} src_t;

static src_t    g_src;
static uint32_t g_next_us, g_next_link_us;
static unsigned g_sent;
static uint8_t  g_last[SUMD_FRAME_MAX];
static size_t   g_last_n;
static uint8_t  g_flags;    /* of byte 5 of the next frame */

static void put(const uint8_t *b, size_t n, uint32_t at)
{
    const unsigned cap = (unsigned)(sizeof(h.ev) / sizeof(h.ev[0]));

    if (h.n_ev + n > cap) {
        memmove(h.ev, &h.ev[h.rd], (size_t)(h.n_ev - h.rd) * sizeof(h.ev[0]));
        h.n_ev -= h.rd;
        h.rd = 0u;
    }
    CHECK(h.n_ev + n <= cap);
    for (size_t i = 0u; i < n; ++i) {
        h.ev[h.n_ev++] = (rxu_ev_t){
            .stamp_us = at + (uint32_t)i * (g_src.bus == RXBUS_CRSF ? 24u : 87u),
            .byte = b[i], .flags = i == 5u ? g_flags : 0u
        };
    }
}

/* Channel k of frame @p f in the bus's own count. */
static uint16_t value(unsigned f, unsigned k)
{
    return (uint16_t)(300u + (f * 7u + k * 60u) % 1400u);
}

static void send_frame(uint32_t at)
{
    if (g_src.bus == RXBUS_CRSF) {
        uint16_t t[CRSF_CHANNELS];
        uint8_t p[22];

        for (unsigned k = 0u; k < CRSF_CHANNELS; ++k) {
            t[k] = value(g_sent, k);
        }
        crsf_pack_channels(t, p);
        g_last_n = crsf_encode(CRSF_TYPE_RC, p, sizeof(p), g_last,
                               sizeof(g_last));
    } else {
        sumd_frame_t f;

        memset(&f, 0, sizeof(f));
        f.n = (uint8_t)g_src.ch;
        for (unsigned k = 0u; k < g_src.ch; ++k) {
            f.value[k] = sumd_from_us((uint16_t)(1000u + value(g_sent, k) / 2u));
        }
        g_last_n = sumd_encode(&f, g_last, sizeof(g_last));
    }
    put(g_last, g_last_n, at);
    g_flags = 0u;
    ++g_sent;
}

/* Antenna 1 at -61dBm, quality 97%, SNR 9dB. */
static void send_link(uint32_t at)
{
    static const uint8_t k_p[10] = { 61u, 0u, 97u, 9u };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    put(b, crsf_encode(CRSF_TYPE_LINK_STATS, k_p, sizeof(k_p), b, sizeof(b)),
        at);
}

static void run_ms(unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        while (g_src.period_us != 0u
               && (int32_t)(g_next_us - (h.now_us + 1000u)) <= 0) {
            send_frame(g_next_us);
            g_next_us += g_src.period_us;
        }
        if (g_src.link_us != 0u
            && (int32_t)(g_next_link_us - (h.now_us + 1000u)) <= 0) {
            send_link(g_next_link_us);
            g_next_link_us += g_src.link_us;
        }
        ms(1u);
    }
}

static void start_with(const src_t *s, uint16_t minor, uint16_t caps)
{
    rig_fresh(s->bus);
    rx_link_came_up(&g_l, minor, caps);
    g_src = *s;
    g_src.period_us = 0u;
    open_line(1u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    g_src = *s;
    g_sent = 0u;
    g_flags = 0u;
    g_next_us = h.now_us + 2000u;
    g_next_link_us = h.now_us + 2000u + 900u;
}

static void start(const src_t *s)
{
    start_with(s, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER | LINK_CAP_RX_FRAMES);
    CHECK(g_p.frames);
}

/* The feed shows the frame last sent. */
static void check_newest(const rx_link_feed_t *f)
{
    const unsigned n = g_sent - 1u;

    CHECK(f->have);
    CHECK_EQ(f->frame.n, 16u);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(f->frame.us[k], g_src.bus == RXBUS_CRSF
                                     ? crsf_to_us(value(n, k))
                                     : 1000u + value(n, k) / 2u);
    }
}

/* 10s of @p s with the panel's pass every @p pass: every frame counts, and the
 * exchanges take at most @p share tenths of a percent of the bus. */
static void stream(const src_t *s, unsigned pass, unsigned share)
{
    rx_link_feed_t f;
    uint32_t gen0, used;

    start(s);
    g_panel_ms = pass;
    gen0 = feed().gen;
    g_can = 0u;
    run_ms(10000u);
    used = g_can * 155u / 10000u;       /* 155us a frame, of 10s, in 0.1% */
    if (used > share) {
        printf("  bus %u at %u us, pass %u ms: %u.%u%%\n", (unsigned)s->bus,
               (unsigned)s->period_us, pass, used / 10u, used % 10u);
    }
    CHECK(used <= share);
    CHECK(used > 50u);
    g_src.period_us = 0u;
    run_ms(80u);
    f = feed();
    CHECK(g_sent >= 10000000u / s->period_us - 1u);
    CHECK_EQ(f.gen - gen0, g_sent);
    CHECK_EQ(f.stats.frames, g_sent);
    check_newest(&f);
    CHECK_EQ(f.frame.n_sent, s->bus == RXBUS_CRSF ? 16u : s->ch);
    CHECK_EQ(f.stats.resyncs, 0u);
    CHECK_EQ(f.stats.bad_tail, 0u);
    CHECK_EQ(f.dropped + f.lost + f.parity + f.framing + f.bursts_cut, 0u);
    CHECK_EQ(g_p.blocks.sealed, 0u);
    CHECK(!f.silent);
    /* The bytes are the last frame's once their turn has come. */
    run_ms(120u);
    f = feed();
    CHECK_EQ(f.raw_len, g_last_n);
    CHECK_EQ(memcmp(f.raw, g_last, g_last_n), 0);
}

TEST_CASE(crsf_at_150hz_to_1000hz_is_counted_whole_and_loads_the_bus_alike)
{
    static const uint32_t k_us[] = { 6667u, 4000u, 2000u, 1000u };

    for (unsigned i = 0u; i < 4u; ++i) {
        const src_t s = { RXBUS_CRSF, 0u, k_us[i], 0u };

        stream(&s, 18u, 105u);
        stream(&s, 25u, 105u);
        stream(&s, 5u, 115u);
    }
}

TEST_CASE(sumd_with_16_and_32_channels_is_counted_whole)
{
    static const src_t k16 = { RXBUS_SUMD, 16u, 10000u, 0u };
    static const src_t k32 = { RXBUS_SUMD, 32u, 10000u, 0u };

    stream(&k16, 18u, 105u);
    stream(&k16, 25u, 105u);
    stream(&k32, 18u, 120u);
    stream(&k32, 25u, 120u);
}

TEST_CASE(crsf_at_1000hz_shows_the_link_report_for_3000ms)
{
    const src_t s = { RXBUS_CRSF, 0u, 1000u, 100000u };
    rx_link_feed_t f;

    start(&s);
    g_panel_ms = 18u;
    CHECK(!feed().link_have);
    run_ms(1000u);
    f = feed();
    CHECK(f.link_have);
    CHECK_EQ(f.link.rssi_dbm, -61);
    CHECK_EQ(f.link.lq, 97u);
    CHECK_EQ(f.link.snr, 9);
    CHECK_EQ(f.stats.frames, f.gen);
    g_src.link_us = 0u;
    run_ms(2850u);
    CHECK(feed().link_have);
    run_ms(200u);
    CHECK(!feed().link_have);
    CHECK(!feed().silent);
    /* The channels stop: silent after 250ms. */
    g_src.period_us = 0u;
    run_ms(220u);
    CHECK(!feed().silent);
    run_ms(60u);
    CHECK(feed().silent);
    CHECK(feed().have);
}

TEST_CASE(errors_on_the_line_are_counted_and_the_next_frame_is_shown)
{
    const src_t s = { RXBUS_CRSF, 0u, 4000u, 0u };
    rx_link_feed_t f;

    start(&s);
    run_ms(100u);
    g_flags = RXU_EV_PARITY;
    run_ms(20u);
    g_flags = RXU_EV_FRAMING;
    run_ms(20u);
    h.lost_next = true;             /* between two frames or inside one */
    run_ms(200u);
    g_src.period_us = 0u;
    run_ms(150u);
    f = feed();
    CHECK_EQ(f.parity, 1u);
    CHECK_EQ(f.framing, 1u);
    CHECK_EQ(f.lost, 1u);
    CHECK(f.gen >= g_sent - 3u && f.gen <= g_sent - 2u);
    CHECK_EQ(f.stats.frames, f.gen);
    CHECK(f.stats.resyncs > 0u);
    check_newest(&f);
    /* A wrong CRC. */
    g_last[g_last_n - 1u] ^= 1u;
    put(g_last, g_last_n, h.now_us + 1000u);
    run_ms(150u);
    CHECK_EQ(feed().stats.bad_tail, 1u);
    CHECK_EQ(feed().gen, f.gen);
}

/* The panel does not read for 200ms: nothing is lost, and the next poll counts
 * the frames of the gap. */
TEST_CASE(a_panel_that_does_not_read_for_200ms_misses_no_count)
{
    const src_t s = { RXBUS_CRSF, 0u, 1000u, 0u };

    start(&s);
    run_ms(100u);
    g_panel_ms = 1000000u;
    run_ms(200u);
    g_panel_ms = 5u;
    run_ms(40u);
    CHECK(feed().gen >= g_sent - 16u);
    CHECK_EQ(feed().dropped, 0u);
    CHECK_EQ(g_p.blocks.dropped, 0u);
}

static unsigned g_halt_at;

static bool halt_hook(void *ctx)
{
    (void)ctx;
    return g_exch >= g_halt_at;
}

/* A stop that comes in during the read of RX_FRAME: RX_FRAW is not read, and
 * the STOP is the next call's first command. */
TEST_CASE(a_stop_between_the_two_reads_ends_the_call)
{
    const src_t s = { RXBUS_CRSF, 0u, 4000u, 0u };
    unsigned n;

    start(&s);
    run_ms(300u);
    rx_link_set_halt(&g_l, halt_hook, NULL);
    g_panel_ms = 1000000u;
    run_ms(60u);
    /* Without a stop both pages are read (the status is not due: the 100ms
     * are behind only once). */
    g_halt_at = 0xFFFFFFFFu;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK(n >= 1u && n <= 3u);
    run_ms(110u);
    g_l.status_ms = now_ms;
    g_exch = 0u;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(n, 2u);
    run_ms(110u);
    g_l.status_ms = now_ms;
    g_exch = 0u;
    g_halt_at = 1u;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(n, 1u);
    CHECK_EQ(g_exch, 1u);
    rx_link_stop(&g_l);
    g_exch = 0u;
    run_ms(20u);
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(feed().have);                 /* the last frame stays */
    n = feed().gen;
    g_exch = 0u;
    run_ms(20u);
    (void)rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(feed().gen, n);
}

/* One call at its longest: a status read, two more after commands, the two
 * pages; and the cost of the data part alone. */
TEST_CASE(a_service_call_stays_within_its_exchanges)
{
    const src_t s = { RXBUS_SUMD, 32u, 10000u, 0u };
    unsigned most = 0u;
    unsigned most_can = 0u;

    start(&s);
    g_panel_ms = 1000000u;
    for (unsigned i = 0u; i < 400u; ++i) {
        unsigned n;

        run_ms(18u);
        if (i % 50u == 49u) {
            rx_link_restart(&g_l);
        }
        g_can = 0u;
        n = rx_link_service(&g_l, now_ms, xchg, NULL);
        most = n > most ? n : most;
        if (n <= 2u && !g_l.poll_now) {
            most_can = g_can > most_can ? g_can : most_can;
        }
    }
    CHECK(most <= RX_LINK_PASS_MAX);
    CHECK_EQ(most_can, 20u);            /* two pages of 32 registers */
}

/* RX_FRAME is not answered; everything else is. */
static int no_frame(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    return x->page == LINK_PAGE_RX_FRAME ? RX_LINK_NO_ANSWER : xchg(ctx, x, regs);
}

/* Another bus is another session: until its first read is answered the feed
 * holds nothing of the bus before. */
TEST_CASE(a_new_bus_shows_nothing_of_the_one_before_until_its_first_answer)
{
    const src_t s = { RXBUS_SUMD, 32u, 10000u, 0u };
    rx_link_feed_t f;

    start(&s);
    run_ms(500u);
    f = feed();
    CHECK(f.stats.frames > 40u);
    CHECK_EQ(f.raw_len, 69u);
    g_src.period_us = 0u;
    g_bus = rxbus_set_get(&g_set, RXBUS_CRSF);
    rx_link_want(&g_l, true, 1u, g_bus);
    (void)rx_link_service(&g_l, now_ms, no_frame, NULL);
    f = feed();
    CHECK_EQ(f.status, RX_LINK_S_RUN);
    CHECK_EQ(g_p.bus, RXBUS_CRSF);
    CHECK(g_p.frames);
    CHECK_EQ(f.stats.frames, 0u);
    CHECK_EQ(f.raw_len, 0u);
    CHECK(!f.have);
}

/* An open line before its first frame: no frame, and silent only after the
 * bus's time from the OPEN. */
TEST_CASE(an_open_line_has_no_frame_before_the_first_one)
{
    const src_t s = { RXBUS_CRSF, 0u, 0u, 0u };

    start(&s);
    run_ms(100u);
    CHECK(g_l.fr.polled);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    CHECK(!feed().have);
    CHECK(!feed().silent);
    CHECK_EQ(feed().gen, 0u);
    run_ms(250u);
    CHECK(!feed().have);
    CHECK(feed().silent);
}

/* A parked line is not polled: nothing on it moves. */
TEST_CASE(a_stopped_line_is_not_polled)
{
    const src_t s = { RXBUS_CRSF, 0u, 4000u, 0u };
    uint32_t polled;

    start(&s);
    run_ms(200u);
    g_src.period_us = 0u;
    rx_link_stop(&g_l);
    run_ms(20u);
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    polled = g_l.fr.poll_ms;
    run_ms(500u);
    CHECK_EQ(g_l.fr.poll_ms, polled);
    CHECK(feed().have);
}

/* A lost answer costs one poll. */
TEST_CASE(an_unanswered_read_leaves_the_last_frame_and_the_count_catches_up)
{
    const src_t s = { RXBUS_CRSF, 0u, 2000u, 0u };
    uint32_t gen;

    start(&s);
    run_ms(205u);
    gen = feed().gen;
    g_l.status_ms = now_ms;
    g_drop = 1u;
    run_ms(15u);
    CHECK_EQ(g_drop, 0u);
    CHECK_EQ(feed().gen, gen);
    CHECK(feed().have);
    run_ms(20u);
    CHECK(feed().gen >= g_sent - 10u);
}

/* RX_FRAME is answered, RX_FRAW not. */
static int no_bytes(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    return x->page == LINK_PAGE_RX_FRAW ? RX_LINK_NO_ANSWER : xchg(ctx, x, regs);
}

/* The bytes' answer is lost: the bytes held stay, the frame is new. */
TEST_CASE(an_unanswered_read_of_the_bytes_leaves_the_ones_held)
{
    const src_t s = { RXBUS_CRSF, 0u, 2000u, 0u };
    uint8_t was[RXBUS_RAW_MAX];
    unsigned n;

    start(&s);
    run_ms(200u);
    memcpy(was, feed().raw, sizeof(was));
    g_panel_ms = 1000000u;
    run_ms(150u);
    g_l.status_ms = now_ms;
    n = feed().gen;
    CHECK(rx_frame_link_due(&g_l.fr, now_ms));
    CHECK_EQ(rx_link_service(&g_l, now_ms, no_bytes, NULL), 2u);
    CHECK(feed().gen > (uint32_t)n);
    CHECK_EQ(memcmp(was, feed().raw, sizeof(was)), 0);
}

/* Commands are carried out and their answers lost. */
static int no_command_answer(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    const int r = xchg(ctx, x, regs);

    return x->write ? RX_LINK_NO_ANSWER : r;
}

/* A REFORMAT to the same bus whose answer is lost: the page starts a new
 * session the panel does not see begin.  FRAMES goes back, and the frames of
 * the new session are counted, not the distance to the old count. */
TEST_CASE(a_count_that_goes_back_is_a_new_session)
{
    const src_t s = { RXBUS_CRSF, 0u, 4000u, 0u };
    rx_link_feed_t f;
    uint32_t gen;

    start(&s);
    run_ms(400u);
    g_stop = true;
    run_ms(20u);
    g_stop = false;
    run_ms(200u);
    CHECK_EQ(feed().status, RX_LINK_S_STOPPED);
    gen = feed().gen;
    CHECK(gen > 90u);
    h.rd = h.n_ev;                      /* a parked line takes no byte */
    rx_link_resume(&g_l);
    run_ms((5u - now_ms % 5u) % 5u + 4u);
    (void)rx_link_service(&g_l, now_ms, no_command_answer, NULL);
    CHECK_EQ(h.reforms, 1u);
    run_ms(100u);
    CHECK_EQ(h.reforms, 1u);            /* the page runs: nothing goes again */
    f = feed();
    CHECK_EQ(f.status, RX_LINK_S_RUN);
    CHECK(f.gen > gen);
    CHECK(f.gen - gen < 40u);

    /* The wrap of the count is no new session. */
    {
        rx_frame_link_t fl;
        uint16_t r[LINK_RF_COUNT] = { 0u };

        rx_frame_link_reset(&fl);
        r[LINK_RF_BUS_NCH] = RXBUS_CRSF;
        r[LINK_RF_FRAMES_LO] = 0xFFF0u;
        r[LINK_RF_FRAMES_HI] = 0x7FFFu;
        CHECK_EQ(rx_frame_link_take(&fl, r, 28u, RXBUS_CRSF, 5u), 0x7FFFFFF0u);
        r[LINK_RF_FRAMES_HI] = 0xFFFFu;
        fl.stats.frames = 0xFFFFFFE0u;
        CHECK_EQ(rx_frame_link_take(&fl, r, 28u, RXBUS_CRSF, 5u), 16u);
        r[LINK_RF_FRAMES_LO] = 4u;
        r[LINK_RF_FRAMES_HI] = 0u;
        CHECK_EQ(rx_frame_link_take(&fl, r, 28u, RXBUS_CRSF, 5u), 20u);
        r[LINK_RF_FRAMES_LO] = 3u;
        CHECK_EQ(rx_frame_link_take(&fl, r, 28u, RXBUS_CRSF, 5u), 3u);
        /* Another bus's page is left alone. */
        r[LINK_RF_FRAMES_LO] = 90u;
        CHECK_EQ(rx_frame_link_take(&fl, r, 28u, RXBUS_SUMD, 5u), 0u);
        CHECK_EQ(fl.stats.frames, 3u);
        CHECK_EQ(rx_frame_link_raw_regs(&fl, 5u), 0u);  /* no frame came */
    }
}

/* A frame that grows past 64 bytes: its end is in RAW_TAIL, which the next
 * poll reads, and until then the bytes shown are the old frame's. */
TEST_CASE(the_bytes_of_a_long_frame_wait_for_a_read_with_their_end)
{
    rx_frame_link_t fl;
    uint16_t r[LINK_RF_COUNT] = { 0u };
    uint16_t w[LINK_RFW_COUNT];

    rx_frame_link_reset(&fl);
    CHECK(rx_frame_link_due(&fl, 7u));
    CHECK_EQ(rx_frame_link_regs(&fl, 7u), 28u);
    CHECK(!rx_frame_link_due(&fl, 7u + RX_FRAME_POLL_MS - 1u));
    CHECK(rx_frame_link_due(&fl, 7u + RX_FRAME_POLL_MS));
    r[LINK_RF_BUS_NCH] = (32u << 8) | RXBUS_SUMD;
    r[LINK_RF_FLAGS] = LINK_RF_F_ON | LINK_RF_F_HAVE | LINK_RF_F_FAILSAFE
                       | LINK_RF_F_FRAME_LOST;
    r[LINK_RF_RAW_LEN] = 69u;
    for (unsigned i = 0u; i < 4u; ++i) {
        r[LINK_RF_RAW_TAIL + i] = (uint16_t)(0x4140u + i * 0x0202u);
    }
    for (unsigned i = 0u; i < LINK_RFW_COUNT; ++i) {
        w[i] = (uint16_t)(0x0100u + i * 0x0202u);
    }
    (void)rx_frame_link_take(&fl, r, 28u, RXBUS_SUMD, 7u);
    CHECK(fl.frame.failsafe && fl.frame.frame_lost);
    CHECK_EQ(fl.frame.n, 16u);
    CHECK_EQ(fl.frame.n_sent, 32u);
    CHECK_EQ(rx_frame_link_raw_regs(&fl, 7u), 0u);
    CHECK_EQ(rx_frame_link_regs(&fl, 22u), 32u);
    (void)rx_frame_link_take(&fl, r, 32u, RXBUS_SUMD, 22u);
    CHECK_EQ(rx_frame_link_raw_regs(&fl, 22u), 32u);
    rx_frame_link_raw_take(&fl, w);
    CHECK_EQ(fl.raw_len, 69u);
    for (unsigned i = 0u; i < 69u; ++i) {
        CHECK_EQ(fl.raw[i], i);
    }
    CHECK_EQ(fl.raw[69], 0u);           /* past the frame's end */
    CHECK_EQ(rx_frame_link_raw_regs(&fl, 121u), 0u);
    CHECK_EQ(rx_frame_link_raw_regs(&fl, 122u), 32u);
    /* A length no frame has is held to the array. */
    r[LINK_RF_RAW_LEN] = 200u;
    (void)rx_frame_link_take(&fl, r, 32u, RXBUS_SUMD, 222u);
    CHECK_EQ(rx_frame_link_raw_regs(&fl, 222u), 32u);
    rx_frame_link_raw_take(&fl, w);
    CHECK_EQ(fl.raw_len, RXBUS_RAW_MAX);
    /* An odd length takes the register its last byte is in. */
    r[LINK_RF_RAW_LEN] = 21u;
    (void)rx_frame_link_take(&fl, r, 28u, RXBUS_SUMD, 322u);
    CHECK_EQ(rx_frame_link_raw_regs(&fl, 322u), 11u);
}

/* The older ends: no bit 8 goes out and the bytes come through RX_DATA.  An
 * IOmcu that reads the bit as a wrong bus is the rig's with .frames false. */
TEST_CASE(an_older_iomcu_or_one_without_the_capability_is_asked_for_bytes)
{
    static const struct { uint16_t minor, caps; } k[] = {
        { 58u, LINK_CAP_RECEIVER },
        { 58u, LINK_CAP_RECEIVER | LINK_CAP_RX_FRAMES },
        { 59u, LINK_CAP_RECEIVER },             /* SENSE_TRACE */
    };
    static const src_t k_s[] = {
        { RXBUS_CRSF, 0u, 6667u, 0u }, { RXBUS_SUMD, 16u, 10000u, 0u }
    };

    for (unsigned i = 0u; i < 3u; ++i) {
        for (unsigned b = 0u; b < 2u; ++b) {
            rx_link_feed_t f;

            start_with(&k_s[b], k[i].minor, k[i].caps);
            CHECK(!g_p.frames);
            g_p.hw.frames = false;
            run_ms(1000u);
            g_src.period_us = 0u;
            run_ms(100u);
            f = feed();
            CHECK_EQ(f.gen, g_sent);
            check_newest(&f);
            CHECK(g_p.blocks.sealed > 0u);
            CHECK_EQ(f.refusal, 0u);
            CHECK_EQ(f.raw_len, g_last_n);
        }
    }
    /* Boards 3 and 4 report neither bit: no page. */
    rig_fresh(RXBUS_CRSF);
    rx_link_came_up(&g_l, 59u, LINK_CAP_RX_FRAMES);
    rx_link_want(&g_l, true, 1u, g_bus);
    ms(50u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
}

/* The other buses go raw on every IOmcu; and a line left running in the other
 * mode (the link came back, the IOmcu updated) is reformatted, not taken as
 * asked. */
TEST_CASE(only_sumd_and_crsf_ask_and_a_line_in_the_other_mode_is_reformatted)
{
    const src_t s = { RXBUS_CRSF, 0u, 4000u, 0u };
    unsigned reforms;

    for (unsigned id = 0u; id < (unsigned)RXBUS_COUNT; ++id) {
        rig_fresh(RXBUS_SBUS);
        rig_frames_cap();
        g_bus = rxbus_set_get(&g_set, (rxbus_id_t)id);
        if (g_bus == NULL || (unsigned)g_bus->id != id) {
            continue;                   /* no decoder on the panel */
        }
        open_line(0u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
        CHECK_EQ(g_p.bus, id);
        CHECK_EQ(g_p.frames, rxbus_on_iomcu((rxbus_id_t)id));
    }
    start_with(&s, 59u, LINK_CAP_RECEIVER);
    CHECK(!g_p.frames);
    reforms = h.reforms;
    rig_frames_cap();
    run_ms(100u);
    CHECK(g_p.frames);
    CHECK_EQ(h.reforms, reforms + 1u);
    CHECK(feed().gen > 10u);
    CHECK_EQ(h.gives, 0u);
    /* And stays: no command follows. */
    run_ms(500u);
    CHECK_EQ(h.reforms, reforms + 1u);
}

/* A link lost and back, a CLOSE: nothing of the old session is shown. */
TEST_CASE(a_lost_link_and_a_close_forget_the_frame)
{
    const src_t s = { RXBUS_CRSF, 0u, 4000u, 100000u };
    uint32_t gen;

    start(&s);
    run_ms(200u);
    CHECK(feed().have && feed().link_have);
    gen = feed().gen;
    rx_link_lost(&g_l);
    CHECK(!feed().have);
    CHECK(!feed().link_have);
    CHECK_EQ(feed().raw_len, 0u);
    CHECK_EQ(feed().stats.frames, 0u);
    CHECK_EQ(feed().gen, gen);
    rig_frames_cap();
    run_ms(300u);
    CHECK(feed().have);
    CHECK(feed().gen > gen);
    rx_link_want(&g_l, false, 1u, g_bus);
    run_ms(50u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK(!feed().have);
    CHECK_EQ(feed().stats.frames, 0u);
}

int main(void)
{
    RUN(crsf_at_150hz_to_1000hz_is_counted_whole_and_loads_the_bus_alike);
    RUN(sumd_with_16_and_32_channels_is_counted_whole);
    RUN(crsf_at_1000hz_shows_the_link_report_for_3000ms);
    RUN(errors_on_the_line_are_counted_and_the_next_frame_is_shown);
    RUN(a_panel_that_does_not_read_for_200ms_misses_no_count);
    RUN(a_stop_between_the_two_reads_ends_the_call);
    RUN(a_service_call_stays_within_its_exchanges);
    RUN(a_new_bus_shows_nothing_of_the_one_before_until_its_first_answer);
    RUN(an_open_line_has_no_frame_before_the_first_one);
    RUN(a_stopped_line_is_not_polled);
    RUN(an_unanswered_read_leaves_the_last_frame_and_the_count_catches_up);
    RUN(an_unanswered_read_of_the_bytes_leaves_the_ones_held);
    RUN(a_count_that_goes_back_is_a_new_session);
    RUN(the_bytes_of_a_long_frame_wait_for_a_read_with_their_end);
    RUN(an_older_iomcu_or_one_without_the_capability_is_asked_for_bytes);
    RUN(only_sumd_and_crsf_ask_and_a_line_in_the_other_mode_is_reformatted);
    RUN(a_lost_link_and_a_close_forget_the_frame);
    return test_summary("rx_link_frames");
}
