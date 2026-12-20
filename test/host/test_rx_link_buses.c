/*
 * The receiver buses other than S.BUS from the byte stream to the screen's
 * feed: each bus's frames become the characters of the IOmcu's line (events
 * with their 1us stamps at the bus's character time), go through rx_port.c,
 * a link exchange, rx_link.c and the bus's decoder, and come out as the feed
 * the RECEIVER screen draws.  The rig is rx_link_rig.h's.  Timeouts are in
 * ms at their limits.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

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

TEST_CASE(the_set_hands_out_the_decoders_and_nothing_for_the_rest)
{
    rxbus_set_t set;

    rxbus_set_init(&set);
    rxbus_set_init(NULL);
    CHECK(rxbus_set_get(&set, RXBUS_SBUS) == &set.sbus.base);
    CHECK(rxbus_set_get(&set, RXBUS_SUMD) == &set.sumd.base);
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
    RUN(the_set_hands_out_the_decoders_and_nothing_for_the_rest);
    return test_summary("rx_link_buses");
}
