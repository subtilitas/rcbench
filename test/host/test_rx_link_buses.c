/**
 * @file
 * @brief The receiver buses other than S.BUS from the byte stream to the
 *         screen's feed: each bus's frames become the characters of the IOmcu's
 *         line (events with their 1us stamps at the bus's character time), go
 *         through rx_port.c, a link exchange, rx_link.c and the bus's decoder,
 *         and come out as the feed the RECEIVER screen draws.
 *
 * The rig is rx_link_rig.h's.  Timeouts are in ms at their limits.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "crsf.h"
#include "exbus.h"
#include "sumd.h"

/* Queues @p n bytes whose first character arrives at @p at_us, one character
 * time apart. */
static void bytes(uint32_t at_us, const uint8_t *b, size_t n, uint32_t char_us,
                  uint8_t flags_on_5)
{
    for (size_t i = 0; i < n; ++i) {
        rxu_ev_t *e = &h.ev[h.n_ev++];

        e->stamp_us = at_us + (uint32_t)i * char_us;
        e->byte = b[i];
        e->flags = (i == 5u) ? flags_on_5 : 0u;
    }
}

/* A SUMD frame of @p n channels, channel 1 at @p ch0 us, the rest 1500us. */
static void sumd_frame(uint32_t at_us, unsigned n, uint16_t ch0, bool failsafe,
                       uint8_t flags_on_5)
{
    sumd_frame_t f;
    uint8_t w[SUMD_FRAME_MAX];
    size_t len;

    memset(&f, 0, sizeof(f));
    f.n = (uint8_t)n;
    f.failsafe = failsafe;
    for (unsigned i = 0; i < n; ++i) {
        f.value[i] = sumd_from_us(1500u);
    }
    f.value[0] = sumd_from_us(ch0);
    len = sumd_encode(&f, w, sizeof(w));
    CHECK(len > 0u);
    bytes(at_us, w, len, 87u, flags_on_5);
}

/* A CRSF RC frame, channel 1 at @p ch0 us, the rest 1500us. */
static void crsf_rc(uint32_t at_us, uint16_t ch0, uint8_t flags_on_5)
{
    uint16_t t[CRSF_CHANNELS];
    uint8_t pay[CRSF_RC_PAYLOAD];
    uint8_t w[CRSF_FRAME_MAX];
    size_t n;

    for (unsigned i = 0; i < CRSF_CHANNELS; ++i) {
        t[i] = crsf_from_us(1500u);
    }
    t[0] = crsf_from_us(ch0);
    crsf_pack_channels(t, pay);
    n = crsf_encode(CRSF_TYPE_RC, pay, sizeof(pay), w, sizeof(w));
    bytes(at_us, w, n, 25u, flags_on_5);
}

/* A CRSF link statistics frame: uplink RSSI -@p rssi dBm, LQ @p lq %. */
static void crsf_link_frame(uint32_t at_us, uint8_t rssi, uint8_t lq)
{
    const uint8_t pay[CRSF_LINK_PAYLOAD] = { rssi, 0u, lq, 7u, 0u, 2u, 3u,
                                             rssi, lq, 0u };
    uint8_t w[CRSF_FRAME_MAX];
    const size_t n = crsf_encode(CRSF_TYPE_LINK_STATS, pay, sizeof(pay), w,
                                 sizeof(w));

    bytes(at_us, w, n, 25u, 0u);
}

/* An EX Bus channel packet of @p n channels, channel 1 at @p ch0 us, the rest
 * 1500us, on the line of @p id (80us or 40us a character). */
static void exbus_frame(uint32_t at_us, rxbus_id_t id, unsigned n,
                        uint16_t ch0, uint8_t flags_on_5)
{
    uint16_t c[EXBUS_CH_MAX];
    uint8_t w[EXBUS_LEN_MAX];
    size_t len;

    for (unsigned i = 0; i < n; ++i) {
        c[i] = exbus_from_us(1500u);
    }
    c[0] = exbus_from_us(ch0);
    len = exbus_encode_channels(EXBUS_KIND_NO_ANSWER, 7u, c, n, w, sizeof(w));
    CHECK(len > 0u);
    bytes(at_us, w, len, rxbus_char_us(id), flags_on_5);
}

static void open_crsf(unsigned port)
{
    rig_fresh(RXBUS_CRSF);
    open_line(port);
}

static void open_sumd(unsigned port)
{
    rig_fresh(RXBUS_SUMD);
    open_line(port);
}

TEST_CASE(the_line_opens_for_sumd_and_a_frame_comes_out)
{
    rx_link_feed_t f;

    open_sumd(1u);
    CHECK_EQ(h.last_bus, RXBUS_SUMD);
    CHECK_EQ(h.last_port, 1u);
    sumd_frame(h.now_us + 2000u, 8u, 1234u, false, 0u);
    ms(40u);
    f = feed();
    CHECK(f.have);
    CHECK_EQ(f.bus, RXBUS_SUMD);
    CHECK_EQ(f.frame.n, 8u);
    CHECK_EQ(f.frame.us[0], 1234u);
    CHECK_EQ(f.frame.us[7], 1500u);
    CHECK(!f.frame.failsafe);
    CHECK_EQ(f.raw_len, 3u + 16u + 2u);
    CHECK_EQ(f.raw[0], SUMD_VENDOR);
    CHECK_EQ(f.stats.frames, 1u);
    ms(RX_LINK_STATUS_MS);
    CHECK_EQ(feed().bytes, 21u);
}

TEST_CASE(a_frame_of_32_channels_shows_16_and_keeps_its_69_bytes)
{
    rx_link_feed_t f;

    open_sumd(0u);
    sumd_frame(h.now_us + 2000u, 32u, 1111u, false, 0u);
    ms(40u);
    f = feed();
    CHECK(f.have);
    CHECK_EQ(f.frame.n, 16u);
    CHECK_EQ(f.frame.us[0], 1111u);
    CHECK_EQ(f.raw_len, SUMD_FRAME_MAX);
    CHECK_EQ(f.raw[SUMD_FRAME_MAX - 1u], g_set.sumd.raw[SUMD_FRAME_MAX - 1u]);
}

TEST_CASE(status_81_reads_as_failsafe_and_the_next_live_frame_clears_it)
{
    open_sumd(0u);
    sumd_frame(h.now_us + 2000u, 8u, 1500u, true, 0u);
    sumd_frame(h.now_us + 12000u, 8u, 1500u, false, 0u);
    ms(14u);
    CHECK(feed().frame.failsafe);
    ms(30u);
    CHECK_EQ(feed().gen, 2u);
    CHECK(!feed().frame.failsafe);
}

TEST_CASE(sumd_is_silent_after_100ms_at_the_limit)
{
    open_sumd(0u);
    sumd_frame(h.now_us + 1000u, 8u, 1500u, false, 0u);
    ms(30u);
    CHECK(feed().have);
    while ((uint32_t)(now_ms - g_l.frame_ms) < 99u) {
        ms(1u);
    }
    CHECK(!feed().silent);
    ms(1u);
    CHECK(feed().silent);
    CHECK_EQ(rxbus_silent_ms(RXBUS_SUMD), 100u);
}

TEST_CASE(a_framing_error_drops_the_burst_and_the_next_frame_decodes)
{
    rx_link_feed_t f;

    open_sumd(0u);
    sumd_frame(h.now_us + 1000u, 8u, 1000u, false, RXU_EV_FRAMING);
    sumd_frame(h.now_us + 11000u, 8u, 1700u, false, 0u);
    ms(50u);
    ms(RX_LINK_STATUS_MS);
    f = feed();
    CHECK_EQ(f.gen, 1u);
    CHECK_EQ(f.frame.us[0], 1700u);
    CHECK_EQ(f.framing, 1u);
}

TEST_CASE(a_wrong_crc_reaches_the_screen_as_bad_crc_and_no_frame)
{
    rx_link_feed_t f;
    uint8_t w[21];
    sumd_frame_t e;

    open_sumd(0u);
    memset(&e, 0, sizeof(e));
    e.n = 8u;
    CHECK_EQ(sumd_encode(&e, w, sizeof(w)), sizeof(w));
    w[4] ^= 0x10u;
    bytes(h.now_us + 1000u, w, sizeof(w), 87u, 0u);
    ms(40u);
    f = feed();
    CHECK(!f.have);
    CHECK_EQ(f.stats.bad_tail, 1u);
    CHECK_EQ(f.stats.frames, 0u);
}

TEST_CASE(a_change_of_bus_closes_the_line_and_opens_it_for_the_new_one)
{
    rxbus_t *sb;

    open_sumd(2u);
    sumd_frame(h.now_us + 1000u, 8u, 1500u, false, 0u);
    ms(30u);
    CHECK(feed().have);
    sb = rxbus_set_get(&g_set, RXBUS_SBUS);
    CHECK(sb != NULL);
    rx_link_want(&g_l, true, 2u, sb);
    ms(60u);
    CHECK_EQ(h.last_bus, RXBUS_SBUS);
    CHECK(!feed().have);
    CHECK_EQ(feed().bus, RXBUS_SBUS);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

TEST_CASE(the_line_opens_for_crsf_and_rc_frames_and_link_statistics_come_out)
{
    rx_link_feed_t f;

    open_crsf(2u);
    CHECK_EQ(h.last_bus, RXBUS_CRSF);
    CHECK_EQ(h.last_port, 2u);
    crsf_rc(h.now_us + 2000u, 1234u, 0u);
    crsf_link_frame(h.now_us + 4000u, 55u, 98u);
    crsf_rc(h.now_us + 6000u, 1600u, 0u);
    ms(40u);
    f = feed();
    CHECK(f.have);
    CHECK_EQ(f.bus, RXBUS_CRSF);
    CHECK_EQ(f.gen, 2u);
    CHECK_EQ(f.frame.n, 16u);
    CHECK(f.frame.us[0] >= 1599u && f.frame.us[0] <= 1601u);
    CHECK(!f.frame.failsafe && !f.frame.frame_lost);
    CHECK_EQ(f.raw_len, 26u);
    CHECK_EQ(f.raw[0], CRSF_SYNC);
    CHECK_EQ(f.stats.frames, 2u);
    CHECK(f.link_have);
    CHECK_EQ(f.link.rssi_dbm, -55);
    CHECK_EQ(f.link.lq, 98u);
    CHECK_EQ(f.link.snr, 7);
}

TEST_CASE(crsf_is_silent_after_250ms_at_the_limit_and_the_link_report_stays)
{
    open_crsf(0u);
    crsf_link_frame(h.now_us + 500u, 70u, 90u);
    crsf_rc(h.now_us + 1000u, 1500u, 0u);
    ms(30u);
    CHECK(feed().have);
    CHECK_EQ(rxbus_silent_ms(RXBUS_CRSF), 250u);
    while ((uint32_t)(now_ms - g_l.frame_ms) < 249u) {
        ms(1u);
    }
    CHECK(!feed().silent);
    ms(1u);
    CHECK(feed().silent);
    /* No failsafe flag exists: a silent receiver is NO SIGNAL, and the
     * last report is still the last one received. */
    CHECK(!feed().frame.failsafe);
    CHECK(feed().link_have);
}

TEST_CASE(crsf_link_values_expire_3000ms_after_the_report_when_the_stream_stops)
{
    rx_link_feed_t f;
    uint32_t seen;

    open_crsf(0u);
    crsf_rc(h.now_us + 1000u, 1500u, 0u);
    crsf_link_frame(h.now_us + 3000u, 66u, 91u);
    ms(40u);
    f = feed();
    CHECK(f.link_have);
    CHECK_EQ(f.link.rssi_dbm, -66);
    seen = g_l.link_ms;
    CHECK(seen != 0u);
    /* The stream has stopped: no byte comes, and the clock runs on. */
    while ((uint32_t)(now_ms - seen) < RX_LINK_REPORT_FRESH_MS) {
        ms(1u);
    }
    CHECK_EQ(now_ms - seen, RX_LINK_REPORT_FRESH_MS);
    CHECK(feed().link_have);
    ms(1u);
    CHECK(!feed().link_have);
    CHECK(feed().silent);
    /* A new report brings the values back; a new session takes them away. */
    crsf_link_frame(h.now_us + 1000u, 50u, 80u);
    ms(30u);
    f = feed();
    CHECK(f.link_have);
    CHECK_EQ(f.link.rssi_dbm, -50);
    CHECK_EQ(f.link.lq, 80u);
    rx_link_want(&g_l, true, 1u, g_bus);
    ms(60u);
    CHECK(!feed().link_have);
}

TEST_CASE(a_crsf_report_that_is_not_repeated_expires_though_frames_keep_coming)
{
    open_crsf(0u);
    crsf_link_frame(h.now_us + 500u, 70u, 90u);
    for (unsigned i = 0; i < 20u; ++i) {
        crsf_rc(h.now_us + 1000u + i * 200000u, 1500u, 0u);
    }
    ms(40u);
    CHECK(feed().link_have);
    ms(2900u);
    CHECK(feed().have);
    CHECK(!feed().silent);
    CHECK(feed().link_have);
    ms(200u);
    CHECK(!feed().silent);
    CHECK(!feed().link_have);
}

TEST_CASE(a_crsf_frame_after_a_framing_error_decodes_and_a_bad_crc_is_counted)
{
    rx_link_feed_t f;
    uint8_t w[26];
    const uint16_t t[CRSF_CHANNELS] = { 0 };
    uint8_t pay[CRSF_RC_PAYLOAD];

    open_crsf(0u);
    crsf_rc(h.now_us + 1000u, 1000u, RXU_EV_FRAMING);
    crsf_rc(h.now_us + 3000u, 1700u, 0u);
    crsf_pack_channels(t, pay);
    CHECK_EQ(crsf_encode(CRSF_TYPE_RC, pay, sizeof(pay), w, sizeof(w)), 26u);
    w[7] ^= 0x08u;
    bytes(h.now_us + 6000u, w, sizeof(w), 25u, 0u);
    ms(50u);
    ms(RX_LINK_STATUS_MS);
    f = feed();
    CHECK_EQ(f.gen, 1u);
    CHECK(f.frame.us[0] >= 1699u && f.frame.us[0] <= 1701u);
    CHECK_EQ(f.framing, 1u);
    CHECK_EQ(f.stats.bad_tail, 1u);
}

TEST_CASE(the_line_opens_for_exbus_at_both_rates_and_a_channel_packet_comes_out)
{
    const rxbus_id_t ids[2] = { RXBUS_EXBUS, RXBUS_EXBUS_FAST };

    for (unsigned k = 0; k < 2u; ++k) {
        rx_link_feed_t f;

        rig_fresh(ids[k]);
        open_line(3u);
        CHECK_EQ(h.last_bus, ids[k]);
        CHECK_EQ(h.last_port, 3u);
        exbus_frame(h.now_us + 2000u, ids[k], 16u, 1234u, 0u);
        ms(40u);
        f = feed();
        CHECK(f.have);
        CHECK_EQ(f.bus, ids[k]);
        CHECK_EQ(f.frame.n, 16u);
        CHECK_EQ(f.frame.us[0], 1234u);
        CHECK_EQ(f.frame.us[15], 1500u);
        CHECK(!f.frame.failsafe);
        CHECK_EQ(f.raw_len, 40u);
        CHECK_EQ(f.raw[0], EXBUS_HEAD_CHANNELS);
        CHECK_EQ(f.stats.frames, 1u);
    }
}

TEST_CASE(exbus_is_silent_after_200ms_at_the_limit)
{
    rig_fresh(RXBUS_EXBUS_FAST);
    open_line(0u);
    exbus_frame(h.now_us + 1000u, RXBUS_EXBUS_FAST, 8u, 1500u, 0u);
    ms(30u);
    CHECK(feed().have);
    CHECK_EQ(rxbus_silent_ms(RXBUS_EXBUS_FAST), 200u);
    while ((uint32_t)(now_ms - g_l.frame_ms) < 199u) {
        ms(1u);
    }
    CHECK(!feed().silent);
    ms(1u);
    CHECK(feed().silent);
    CHECK(!feed().frame.failsafe);
}

TEST_CASE(the_set_hands_out_the_decoders_and_nothing_for_the_rest)
{
    rxbus_set_t set;

    rxbus_set_init(&set);
    rxbus_set_init(NULL);
    CHECK(rxbus_set_get(&set, RXBUS_SBUS) == &set.sbus.base);
    CHECK(rxbus_set_get(&set, RXBUS_SUMD) == &set.sumd.base);
    CHECK(rxbus_set_get(&set, RXBUS_CRSF) == &set.crsf.base);
    CHECK(rxbus_set_get(&set, RXBUS_EXBUS) == &set.exbus.base);
    CHECK(rxbus_set_get(&set, RXBUS_EXBUS_FAST) == &set.exbus_fast.base);
    CHECK(rxbus_set_get(&set, RXBUS_IBUS) == NULL);
    CHECK(rxbus_set_get(&set, (rxbus_id_t)RXBUS_COUNT) == NULL);
    CHECK(rxbus_set_get(NULL, RXBUS_SBUS) == NULL);
    for (unsigned i = 0; i < (unsigned)RXBUS_COUNT; ++i) {
        const rxbus_t *b = rxbus_set_get(&set, (rxbus_id_t)i);

        CHECK_EQ(b != NULL, rxbus_decoded((rxbus_id_t)i));
        if (b != NULL) {
            CHECK_EQ(b->id, (rxbus_id_t)i);
        }
    }
}

int main(void)
{
    RUN(the_line_opens_for_sumd_and_a_frame_comes_out);
    RUN(a_frame_of_32_channels_shows_16_and_keeps_its_69_bytes);
    RUN(status_81_reads_as_failsafe_and_the_next_live_frame_clears_it);
    RUN(sumd_is_silent_after_100ms_at_the_limit);
    RUN(a_framing_error_drops_the_burst_and_the_next_frame_decodes);
    RUN(a_wrong_crc_reaches_the_screen_as_bad_crc_and_no_frame);
    RUN(a_change_of_bus_closes_the_line_and_opens_it_for_the_new_one);
    RUN(the_line_opens_for_crsf_and_rc_frames_and_link_statistics_come_out);
    RUN(crsf_is_silent_after_250ms_at_the_limit_and_the_link_report_stays);
    RUN(crsf_link_values_expire_3000ms_after_the_report_when_the_stream_stops);
    RUN(a_crsf_report_that_is_not_repeated_expires_though_frames_keep_coming);
    RUN(a_crsf_frame_after_a_framing_error_decodes_and_a_bad_crc_is_counted);
    RUN(the_line_opens_for_exbus_at_both_rates_and_a_channel_packet_comes_out);
    RUN(exbus_is_silent_after_200ms_at_the_limit);
    RUN(the_set_hands_out_the_decoders_and_nothing_for_the_rest);
    return test_summary("rx_link_buses");
}
