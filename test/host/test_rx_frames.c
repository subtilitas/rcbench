/**
 * @file
 * @brief The IOmcu's one decoder of the receiver line (rx_frames.c) and its two
 *         takers: each byte is decoded once however many take the frames; a
 *         loss and a byte with an error drop the frame in progress for each
 *         taker; a taker that joins a running SUMD decoder leaves its counters
 *         going and gets the first frame whose bytes all came after it asked,
 *         neither earlier nor later than a decoder started at its ask gives it;
 *         S.BUS and PPM start fresh at every ask; a new session of the line
 *         starts the decoder afresh.
 *
 * And the pass-through (rx_pass.c) feeds the bank the same pulses in the same
 * pass whether another taker runs or not.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rx_pass_rig.h"
#include "crsf.h"
#include "rx_port.h"
#include "link_pages_rx.h"

/* What a taker was called with. */
typedef struct {
    unsigned frames;
    unsigned drops;
    uint16_t us0;       /* channel 1 of the newest frame */
    uint32_t ms;        /* the clock it came with        */
    uint32_t late;      /* and how long before it ended  */
} got_t;

static rx_frames_t g_f;
static got_t g_got[RX_FRAMES_TAKERS];

static void on_frame(void *ctx, const rxbus_frame_t *f, uint32_t now_ms,
                     uint32_t late_ms)
{
    got_t *g = (got_t *)ctx;

    ++g->frames;
    g->us0 = f->us[0];
    g->ms = now_ms;
    g->late = late_ms;
}

static void on_drop(void *ctx, uint32_t now_ms)
{
    ((got_t *)ctx)->ms = now_ms;
    ++((got_t *)ctx)->drops;
}

static void fresh_frames(void)
{
    memset(&g_got, 0, sizeof(g_got));
    rx_frames_init(&g_f);
    for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
        const rx_frames_taker_t t = { .frame = on_frame, .dropped = on_drop,
                                      .ctx = &g_got[w] };

        rx_frames_taker(&g_f, (rx_frames_who_t)w, &t);
    }
    g_us = 1000u;
    g_ms = 1u;
}

/* The decoder's own byte(), counted. */
static const rxbus_ops_t *g_real;
static rxbus_ops_t g_counted;
static unsigned g_calls;

static bool counted_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                         rxbus_frame_t *out)
{
    ++g_calls;
    return g_real->byte(b, byte, now_us, out);
}

static void count_calls(void)
{
    g_real = g_f.dec->ops;
    g_counted = *g_real;
    g_counted.byte = counted_byte;
    g_f.dec->ops = &g_counted;
    g_calls = 0u;
}

static void byte_in(uint8_t b, uint8_t flags)
{
    const rxu_ev_t ev = { .stamp_us = g_us, .byte = b, .flags = flags };

    (void)rx_frames_tap(&g_f, &ev, g_ms, 0u);
    g_us += 87u;
}

/* A SUMD frame of 8 channels at @p us; returns its length. */
static size_t sumd8(uint16_t us, uint8_t *b)
{
    uint16_t v[16];

    all_us(v, us);
    return sumd_bytes(v, 8u, false, b);
}

/* Bytes @p from up to @p to of a frame at @p us. */
static void part(uint16_t us, size_t from, size_t to)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    const size_t n = sumd8(us, b);

    for (size_t i = from; i < to && i < n; ++i) {
        byte_in(b[i], 0u);
    }
}

#define LEN8 21u  /* bytes of a SUMD frame of 8 channels */

static bool sumd_on(rx_frames_who_t who)
{
    return rx_frames_on(&g_f, who, (uint8_t)RXBUS_SUMD, 0u);
}

TEST_CASE(a_byte_is_decoded_once_with_both_takers_on)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };

    fresh_frames();
    CHECK_EQ(sumd8(1500u, b), LEN8);
    CHECK(sumd_on(RX_FRAMES_PAGE));
    CHECK(sumd_on(RX_FRAMES_PASS));
    count_calls();
    for (unsigned i = 0u; i < 4u; ++i) {
        g_ms = 10u + i;
        part((uint16_t)(1500u + i), 0u, LEN8);
    }
    CHECK_EQ(g_calls, 4u * LEN8);
    for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
        CHECK_EQ(g_got[w].frames, 4u);
        CHECK_EQ(g_got[w].drops, 0u);
        CHECK_EQ(g_got[w].us0, 1503u);
        CHECK_EQ(g_got[w].ms, 13u);
    }
}

TEST_CASE(a_taker_that_did_not_ask_gets_nothing_and_no_taker_decodes_nothing)
{
    const rxu_ev_t ev = { .stamp_us = 1u, .byte = 0xA8u, .flags = 0u };

    fresh_frames();
    part(1500u, 0u, LEN8);
    rx_frames_tap_lost(&g_f);
    CHECK(g_f.dec == NULL);
    CHECK_EQ(g_f.bus, 0xFFu);
    CHECK(sumd_on(RX_FRAMES_PASS));
    part(1500u, 0u, LEN8);
    byte_in(0x00u, RXU_EV_PARITY);
    CHECK_EQ(g_got[RX_FRAMES_PASS].frames, 1u);
    CHECK_EQ(g_got[RX_FRAMES_PASS].drops, 1u);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 0u);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].drops, 0u);
    /* The second asks, the first leaves, then the second. */
    CHECK(sumd_on(RX_FRAMES_PAGE));
    rx_frames_off(&g_f, RX_FRAMES_PASS);
    part(1600u, 0u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PASS].frames, 1u);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 1u);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].us0, 1600u);
    rx_frames_off(&g_f, RX_FRAMES_PAGE);
    CHECK(g_f.dec == NULL);
    part(1600u, 0u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 1u);
    (void)rx_frames_tap(NULL, &ev, 0u, 0u);
    (void)rx_frames_tap(&g_f, NULL, 0u, 0u);
    rx_frames_tap_lost(NULL);
    rx_frames_init(NULL);
}

TEST_CASE(a_loss_and_a_byte_with_an_error_drop_the_frame_once_for_each_taker)
{
    static const uint8_t k_flags[] = { RXU_EV_PARITY, RXU_EV_FRAMING,
                                       RXU_EV_LOST };

    for (unsigned c = 0u; c < 4u; ++c) {
        fresh_frames();
        CHECK(sumd_on(RX_FRAMES_PAGE));
        CHECK(sumd_on(RX_FRAMES_PASS));
        part(1500u, 0u, 10u);
        if (c < 3u) {
            byte_in(0x20u, k_flags[c]);
        } else {
            rx_frames_tap_lost(&g_f);
        }
        part(1500u, 11u, LEN8);                 /* the tail is no frame */
        for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
            CHECK_EQ(g_got[w].frames, 0u);
            CHECK_EQ(g_got[w].drops, 1u);
        }
        part(1700u, 0u, LEN8);
        for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
            CHECK_EQ(g_got[w].frames, 1u);
            CHECK_EQ(g_got[w].us0, 1700u);
        }
    }
}

TEST_CASE(a_wrong_crc_is_one_drop_for_each_taker)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };

    fresh_frames();
    CHECK(sumd_on(RX_FRAMES_PAGE));
    CHECK(sumd_on(RX_FRAMES_PASS));
    (void)sumd8(1500u, b);
    b[LEN8 - 1u] ^= 0x01u;
    for (size_t i = 0u; i < LEN8; ++i) {
        byte_in(b[i], 0u);
    }
    for (unsigned w = 0u; w < RX_FRAMES_TAKERS; ++w) {
        CHECK_EQ(g_got[w].frames, 0u);
        CHECK_EQ(g_got[w].drops, 1u);
    }
}

/* A taker that joins after @p at bytes of the running stream gets its first
 * frame with the byte at which a decoder started there gives it. */
TEST_CASE(a_taker_that_joins_gets_the_first_frame_that_began_after_its_ask)
{
    for (size_t at = 0u; at <= 2u * LEN8; ++at) {
        static rxbus_sumd_t lone;
        rxbus_t *ref;
        rxbus_stats_t st;
        rxbus_frame_t rf;
        uint8_t b[SUMD_FRAME_MAX] = { 0u };

        fresh_frames();
        ref = rxbus_sumd_init(&lone);
        CHECK(sumd_on(RX_FRAMES_PAGE));
        (void)sumd8(1500u, b);
        for (size_t i = 0u; i < 5u * LEN8; ++i) {
            bool ref_got = false;
            const unsigned was = g_got[RX_FRAMES_PASS].frames;

            if (i == at) {
                CHECK(sumd_on(RX_FRAMES_PASS));
            }
            if (i >= at) {
                ref_got = ref->ops->byte(ref, b[i % LEN8], g_us, &rf);
            }
            byte_in(b[i % LEN8], 0u);
            CHECK_EQ(g_got[RX_FRAMES_PASS].frames - was, ref_got ? 1u : 0u);
        }
        /* The counters went on: the page's taker missed nothing. */
        CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 5u);
        g_f.dec->ops->stats(g_f.dec, &st);
        CHECK_EQ(st.frames, 5u);
        CHECK_EQ(st.resyncs, 0u);
    }
}

TEST_CASE(a_taker_that_asks_again_loses_no_frame)
{
    fresh_frames();
    CHECK(sumd_on(RX_FRAMES_PAGE));
    part(1500u, 0u, 10u);
    CHECK(sumd_on(RX_FRAMES_PAGE));
    part(1500u, 10u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 1u);
}

TEST_CASE(a_joining_taker_waits_through_a_long_run_without_a_frame)
{
    fresh_frames();
    CHECK(sumd_on(RX_FRAMES_PAGE));
    CHECK(sumd_on(RX_FRAMES_PASS));
    g_f.since[RX_FRAMES_PASS] = 0xFFFDu;        /* 65533 bytes ago */
    for (unsigned i = 0u; i < 4u; ++i) {
        byte_in(0x00u, 0u);
    }
    CHECK_EQ(g_f.since[RX_FRAMES_PASS], 0xFFFEu);
    part(1500u, 0u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PASS].frames, 1u);
    CHECK_EQ(g_f.since[RX_FRAMES_PASS], 0xFFFFu);
}

TEST_CASE(sbus_starts_fresh_at_every_ask_in_the_scale_asked)
{
    uint16_t us[16];
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    fresh_frames();
    all_us(us, 1500u);
    (void)sbus_bytes(us, false, false, b);
    CHECK(rx_frames_on(&g_f, RX_FRAMES_PASS, (uint8_t)RXBUS_SBUS, 0u));
    CHECK_EQ(g_f.scale, 0u);
    for (unsigned i = 0u; i < 10u; ++i) {
        byte_in(b[i], 0u);
    }
    CHECK(rx_frames_on(&g_f, RX_FRAMES_PASS, (uint8_t)RXBUS_SBUS, 1u));
    CHECK_EQ(g_f.scale, 1u);
    for (unsigned i = 10u; i < SBUS_FRAME_BYTES; ++i) {
        byte_in(b[i], 0u);
    }
    CHECK_EQ(g_got[RX_FRAMES_PASS].frames, 0u);
    g_us += 5000u;
    for (unsigned i = 0u; i < SBUS_FRAME_BYTES; ++i) {
        byte_in(b[i], 0u);
    }
    CHECK_EQ(g_got[RX_FRAMES_PASS].frames, 1u);
    CHECK_EQ(g_got[RX_FRAMES_PASS].us0,
             sbus_to_us((sbus_scale_t)1, sbus_from_us(SBUS_SCALE_FUTABA, 1500u)));
}

TEST_CASE(a_bus_without_a_decoder_here_is_refused_and_changes_nothing)
{
    static const uint8_t k_bus[] = {
        (uint8_t)RXBUS_IBUS, (uint8_t)RXBUS_SRXL2,
        (uint8_t)RXBUS_EXBUS, (uint8_t)RXBUS_EXBUS_FAST, (uint8_t)RXBUS_COUNT,
        0xFFu
    };

    for (unsigned i = 0u; i < sizeof(k_bus); ++i) {
        fresh_frames();
        CHECK(!rx_frames_on(&g_f, RX_FRAMES_PASS, k_bus[i], 0u));
        CHECK(g_f.dec == NULL);
        CHECK_EQ(g_f.on, 0u);
        CHECK(sumd_on(RX_FRAMES_PAGE));
        CHECK(!rx_frames_on(&g_f, RX_FRAMES_PASS, k_bus[i], 0u));
        CHECK_EQ(g_f.bus, (uint8_t)RXBUS_SUMD);
        CHECK_EQ(g_f.on, 1u);
    }
}

/* A live pass-through is not touched by a page that asks for a decoder it does
 * not run: the ask is refused, and no value changes scale. */
TEST_CASE(an_ask_that_would_restart_the_other_takers_decoder_is_refused)
{
    static const struct { uint8_t bus, scale; } k_on[] = {
        { (uint8_t)RXBUS_SBUS, 1u }, { (uint8_t)RXBUS_PPM, 0u },
        { (uint8_t)RXBUS_SUMD, 0u }, { (uint8_t)RXBUS_CRSF, 0u }
    };
    static const struct { uint8_t bus, scale; } k_ask[] = {
        { (uint8_t)RXBUS_SBUS, 0u }, { (uint8_t)RXBUS_SBUS, 1u },
        { (uint8_t)RXBUS_SBUS, 2u }, { (uint8_t)RXBUS_PPM, 0u },
        { (uint8_t)RXBUS_SUMD, 0u }, { (uint8_t)RXBUS_CRSF, 0u }
    };

    for (unsigned i = 0u; i < 4u; ++i) {
        for (unsigned a = 0u; a < 6u; ++a) {
            const bool joins = i >= 2u && k_on[i].bus == k_ask[a].bus;
            const rxbus_t *was;

            fresh_frames();
            CHECK(rx_frames_on(&g_f, RX_FRAMES_PASS, k_on[i].bus,
                               k_on[i].scale));
            was = g_f.dec;
            g_f.seen.bad_tail = 77u;            /* a fresh start clears it */
            CHECK_EQ(rx_frames_on(&g_f, RX_FRAMES_PAGE, k_ask[a].bus,
                                  k_ask[a].scale), joins);
            CHECK_EQ(g_f.seen.bad_tail, 77u);
            CHECK(g_f.dec == was);
            CHECK_EQ(g_f.bus, k_on[i].bus);
            CHECK_EQ(g_f.scale, k_on[i].scale);
            CHECK_EQ(g_f.on, joins ? 3u : 2u);
        }
    }
}

/* The other way round: ENABLE 1 is refused, whole, while the page holds a
 * decoder the pass-through cannot join. */
TEST_CASE(enable_is_refused_while_the_page_holds_a_decoder_it_cannot_join)
{
    const rx_frames_taker_t t = { .frame = on_frame, .dropped = on_drop,
                                  .ctx = &g_got[RX_FRAMES_PAGE] };
    const uint16_t map_on[2] = { 1u, 3u };      /* ENABLE, MAP 1 */

    fresh();
    rx_frames_taker(&g_p.mem, RX_FRAMES_PAGE, &t);
    CHECK(rx_frames_on(&g_p.mem, RX_FRAMES_PAGE, (uint8_t)RXBUS_SBUS, 1u));
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 2u, map_on), LINK_NACK_BAD_VALUE);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_OFF);
    CHECK_EQ(reg(LINK_RP_MAP), 0u);
    CHECK_EQ(g_p.mem.on, 1u);
    CHECK_EQ(g_p.mem.scale, 1u);
    rx_frames_off(&g_p.mem, RX_FRAMES_PAGE);
    CHECK_EQ(wr((uint8_t)LINK_RP_ENABLE, 2u, map_on), 0u);
    CHECK_EQ(rx_pass_state(&g_p), LINK_RXP_WAIT);
}

/* A false header of 5 channels, a whole frame of 2 from byte 3, 3 bytes more:
 * the wrong CRC at byte 14 makes the decoder look through its bytes and find
 * the frame, which ended 3 bytes earlier.  A taker gets it only when it asked
 * before the frame's own first byte. */
TEST_CASE(a_frame_found_again_after_a_wrong_crc_is_whole_only_from_its_first_byte)
{
    for (unsigned at = 0u; at <= 15u; ++at) {
        uint16_t v[16];
        uint8_t b[15] = { 0xA8u, 0x01u, 0x05u };

        all_us(v, 1600u);
        CHECK_EQ(sumd_bytes(v, 2u, false, &b[3]), 9u);
        b[12] = b[13] = b[14] = 0x11u;
        fresh_frames();
        CHECK(sumd_on(RX_FRAMES_PAGE));
        for (unsigned i = 0u; i < 15u; ++i) {
            if (i == at) {
                CHECK(sumd_on(RX_FRAMES_PASS));
            }
            byte_in(b[i], 0u);
        }
        CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 1u);
        CHECK_EQ(g_got[RX_FRAMES_PAGE].us0, 1600u);
        CHECK_EQ(g_got[RX_FRAMES_PASS].frames, at <= 3u ? 1u : 0u);
    }
}

/* The same on CRSF: a false header of 28 bytes, a whole frame of 26 from byte
 * 3 and one byte more. */
TEST_CASE(a_crsf_frame_found_again_is_whole_only_from_its_first_byte)
{
    for (unsigned at = 0u; at <= 30u; ++at) {
        static const uint16_t t[CRSF_CHANNELS] = { 0u };
        uint8_t p[22];
        uint8_t b[30] = { 0xC8u, 28u, 0x16u };

        crsf_pack_channels(t, p);
        CHECK_EQ(crsf_encode(CRSF_TYPE_RC, p, sizeof(p), &b[3], 26u), 26u);
        b[29] = 0x11u;
        fresh_frames();
        CHECK(rx_frames_on(&g_f, RX_FRAMES_PAGE, (uint8_t)RXBUS_CRSF, 0u));
        for (unsigned i = 0u; i < 30u; ++i) {
            if (i == at) {
                CHECK(rx_frames_on(&g_f, RX_FRAMES_PASS, (uint8_t)RXBUS_CRSF,
                                   0u));
            }
            byte_in(b[i], 0u);
        }
        CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 1u);
        CHECK_EQ(g_got[RX_FRAMES_PASS].frames, at <= 3u ? 1u : 0u);
    }
}

/* REFORMAT to the same bus, or CLOSE and OPEN, with a taker that stays on: the
 * new decoder reads in the scale the taker asked for. */
/* What the page reads while no decoder runs: counters 0, no byte, no report. */
TEST_CASE(without_a_decoder_there_is_nothing_to_read)
{
    rx_frames_counts_t c;
    rxbus_link_t l;
    uint32_t seq = 7u;
    uint8_t raw[RXBUS_RAW_MAX];

    fresh_frames();
    memset(&c, 0xFF, sizeof(c));
    rx_frames_counts(&g_f, &c);
    CHECK_EQ(c.dec.frames + c.dec.resyncs + c.dec.bad_tail + c.cut, 0u);
    CHECK_EQ(rx_frames_raw(&g_f, raw, sizeof(raw)), 0u);
    CHECK(!rx_frames_link(&g_f, &l, &seq));
    CHECK_EQ(seq, 7u);
    /* SUMD has no link report. */
    CHECK(sumd_on(RX_FRAMES_PAGE));
    CHECK(!rx_frames_link(&g_f, &l, &seq));
}

TEST_CASE(a_new_session_keeps_the_scale_asked)
{
    uint16_t us[16];
    uint8_t b[SBUS_FRAME_BYTES] = { 0u };

    all_us(us, 1900u);
    (void)sbus_bytes(us, false, false, b);
    for (uint8_t sc = 0u; sc < (uint8_t)SBUS_SCALE_COUNT; ++sc) {
        fresh_frames();
        CHECK(rx_frames_on(&g_f, RX_FRAMES_PASS, (uint8_t)RXBUS_SBUS, sc));
        rx_frames_line(&g_f, 1u, (uint8_t)RXBUS_SBUS);
        CHECK_EQ(g_f.scale, sc);
        for (unsigned i = 0u; i < SBUS_FRAME_BYTES; ++i) {
            byte_in(b[i], 0u);
        }
        CHECK_EQ(g_got[RX_FRAMES_PASS].frames, 1u);
        CHECK_EQ(g_got[RX_FRAMES_PASS].us0,
                 sbus_to_us((sbus_scale_t)sc,
                            sbus_from_us(SBUS_SCALE_FUTABA, 1900u)));
    }
}

TEST_CASE(a_new_session_of_the_line_starts_the_decoder_afresh)
{
    rxbus_stats_t st;

    fresh_frames();
    rx_frames_line(&g_f, 1u, (uint8_t)RXBUS_SUMD);  /* no taker: noted */
    CHECK(g_f.dec == NULL);
    CHECK(sumd_on(RX_FRAMES_PAGE));
    part(1500u, 0u, LEN8);
    part(1500u, 0u, 10u);
    rx_frames_line(&g_f, 1u, (uint8_t)RXBUS_SUMD);  /* the same session */
    part(1500u, 10u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 2u);
    part(1500u, 0u, 10u);
    rx_frames_line(&g_f, 2u, (uint8_t)RXBUS_SUMD);  /* a new one */
    part(1500u, 10u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 2u);
    g_f.dec->ops->stats(g_f.dec, &st);
    CHECK_EQ(st.frames, 0u);
    part(1500u, 0u, LEN8);
    CHECK_EQ(g_got[RX_FRAMES_PAGE].frames, 3u);
    /* Another bus, and one that ends it. */
    rx_frames_line(&g_f, 3u, (uint8_t)RXBUS_PPM);
    CHECK_EQ(g_f.bus, (uint8_t)RXBUS_PPM);
    CHECK_EQ(g_f.on, 1u);
    /* SUMD asked for while PPM is decoded, by the one taker that is on: a
     * decoder of SUMD, fresh. */
    CHECK(!sumd_on(RX_FRAMES_PASS));
    CHECK(sumd_on(RX_FRAMES_PAGE));
    CHECK_EQ(g_f.bus, (uint8_t)RXBUS_SUMD);
    CHECK_EQ(g_f.since[RX_FRAMES_PAGE], 0xFFFFu);
    rx_frames_line(&g_f, 4u, 0xFFu);
    CHECK(g_f.dec == NULL);
    CHECK_EQ(g_f.on, 0u);
    CHECK_EQ(g_f.bus, 0xFFu);
}

/* The page's own count of sessions: OPEN, REFORMAT and the way back to free
 * move it, a stop and an acknowledgement do not. */
static uint8_t s_pin(void *c, uint8_t port) { (void)c; (void)port; return 5u; }
static bool s_take(void *c, uint8_t port, uint8_t pin, uint8_t bus)
{
    (void)c;
    (void)port;
    (void)pin;
    (void)bus;
    return true;
}
static bool s_give(void *c) { (void)c; return true; }
static bool s_reformat(void *c, uint8_t bus) { (void)c; (void)bus; return true; }
static void s_listen(void *c, bool on) { (void)c; (void)on; }
static size_t s_pull(void *c, rxu_ev_t *out, size_t max, bool *lost)
{
    (void)c;
    (void)out;
    (void)max;
    *lost = false;
    return 0u;
}
static uint32_t s_zero(void *c) { (void)c; return 0u; }

TEST_CASE(the_page_counts_a_session_for_each_open_reformat_and_close)
{
    static const struct { uint16_t op, bus; unsigned moved; } k[] = {
        { LINK_RX_OP_OPEN, RXBUS_SUMD, 1u },
        { LINK_RX_OP_REFORMAT, RXBUS_SUMD, 1u },
        { LINK_RX_OP_STOP, 0u, 0u },
        { LINK_RX_OP_CLOSE, 0u, 1u },
    };
    static rx_port_t p;
    const rx_port_hw_t hw = {
        .ports = 4u, .pin = s_pin, .take = s_take, .give = s_give,
        .reformat = s_reformat, .listen = s_listen, .pull = s_pull,
        .now_us = s_zero, .err_ppm = s_zero,
    };

    CHECK(rx_port_init(&p, &hw));
    rx_port_step(&p, true, false, 1u);
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        const uint16_t was = p.session;
        const uint16_t w[4] = { k[i].op, (uint16_t)(p.seq + 1u), 0u, k[i].bus };

        CHECK_EQ(rx_port_write(&p, 0u, 4u, w, 1u), 0u);
        CHECK_EQ(p.refusal, 0u);
        CHECK_EQ((uint16_t)(p.session - was), k[i].moved);
    }
}

/* ------------------------------------------------ the pass-through beside it */

static uint32_t g_seed;

static unsigned roll(unsigned n)
{
    g_seed = g_seed * 1103515245u + 12345u;
    return (g_seed >> 16) % n;
}

/* 40 runs of 400 SUMD frames with bad bytes, losses, silences, failsafes and
 * ENABLE 0 and 1 at any byte: the pass-through alone and one beside another
 * taker have the same state and drive the same pulses after every byte. */
TEST_CASE(the_pass_through_is_the_same_with_another_taker_on)
{
    static rx_pass_t pp;
    static outputs_t oo;
    static got_t other;
    const rx_frames_taker_t t = { .frame = on_frame, .dropped = on_drop,
                                  .ctx = &other };
    unsigned live = 0u;
    unsigned bad = 0u;

    for (unsigned run = 0u; run < 40u; ++run) {
        g_seed = 77u + run;
        fresh();
        g_bus = (uint8_t)RXBUS_SUMD;
        outputs_init(&oo, g_ms);
        rx_pass_init(&pp, &oo);
        rx_frames_taker(&pp.mem, RX_FRAMES_PAGE, &t);
        CHECK(rx_frames_on(&pp.mem, RX_FRAMES_PAGE, (uint8_t)RXBUS_SUMD, 0u));
        map_1_to_4();
        memcpy(pp.map, g_p.map, sizeof(pp.map));
        outputs_arm_roles(&oo, OUT_ROLE_BIT(OUT_ROLE_SURFACE), g_ms);
        for (unsigned fr = 0u; fr < 400u; ++fr) {
            uint16_t us[16];
            uint8_t b[SUMD_FRAME_MAX] = { 0u };
            size_t n;

            all_us(us, (uint16_t)(1000u + roll(1001u)));
            n = sumd_bytes(us, 8u, roll(40u) == 0u, b);
            for (size_t i = 0u; i < n; ++i) {
                const rxu_ev_t ev = {
                    .stamp_us = g_us, .byte = b[i],
                    .flags = (uint8_t)(roll(900u) == 0u ? RXU_EV_FRAMING
                                                        : 0u)
                };

                if (roll(1200u) == 0u) {
                    const uint16_t en = (uint16_t)(g_p.enabled ? 0u : 1u);
                    const rx_pass_ctx_t c = { .armed = false, .line_run = true,
                                              .bus = g_bus };

                    CHECK_EQ(rx_pass_write(&g_p, (uint8_t)LINK_RP_ENABLE, 1u,
                                           &en, &c, g_ms), 0u);
                    CHECK_EQ(rx_pass_write(&pp, (uint8_t)LINK_RP_ENABLE, 1u,
                                           &en, &c, g_ms), 0u);
                }
                if (roll(2000u) == 0u) {
                    rx_frames_tap_lost(&g_p.mem);
                    rx_frames_tap_lost(&pp.mem);
                }
                (void)rx_frames_tap(&g_p.mem, &ev, g_ms, 0u);
                (void)rx_frames_tap(&pp.mem, &ev, g_ms, 0u);
                g_us += 87u;
                bad += g_p.state != pp.state || g_p.frames != pp.frames
                       || rx_pass_pulsing(&g_p) != rx_pass_pulsing(&pp)
                       || g_o.channel[0].command != oo.channel[0].command;
                live += g_p.state == (uint8_t)LINK_RXP_LIVE;
            }
            for (unsigned i = roll(30u) == 0u ? 120u : 10u; i > 0u; --i) {
                ++g_ms;
                g_us += 1000u;
                rx_pass_step(&g_p, true, g_ms);
                rx_pass_step(&pp, true, g_ms);
                outputs_step(&g_o, g_ms);
                outputs_step(&oo, g_ms);
                bad += g_p.state != pp.state;
            }
        }
    }
    CHECK_EQ(bad, 0u);
    CHECK(live > 10000u);
}

int main(void)
{
    RUN(a_byte_is_decoded_once_with_both_takers_on);
    RUN(a_taker_that_did_not_ask_gets_nothing_and_no_taker_decodes_nothing);
    RUN(a_loss_and_a_byte_with_an_error_drop_the_frame_once_for_each_taker);
    RUN(a_wrong_crc_is_one_drop_for_each_taker);
    RUN(a_taker_that_joins_gets_the_first_frame_that_began_after_its_ask);
    RUN(a_taker_that_asks_again_loses_no_frame);
    RUN(a_joining_taker_waits_through_a_long_run_without_a_frame);
    RUN(sbus_starts_fresh_at_every_ask_in_the_scale_asked);
    RUN(a_bus_without_a_decoder_here_is_refused_and_changes_nothing);
    RUN(an_ask_that_would_restart_the_other_takers_decoder_is_refused);
    RUN(enable_is_refused_while_the_page_holds_a_decoder_it_cannot_join);
    RUN(a_frame_found_again_after_a_wrong_crc_is_whole_only_from_its_first_byte);
    RUN(a_crsf_frame_found_again_is_whole_only_from_its_first_byte);
    RUN(without_a_decoder_there_is_nothing_to_read);
    RUN(a_new_session_keeps_the_scale_asked);
    RUN(a_new_session_of_the_line_starts_the_decoder_afresh);
    RUN(the_page_counts_a_session_for_each_open_reformat_and_close);
    RUN(the_pass_through_is_the_same_with_another_taker_on);
    return test_summary("rx_frames");
}
