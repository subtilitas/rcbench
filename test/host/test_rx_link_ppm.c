/*
 * The panel's end of RX_CTL on bus 7, the PPM (pulse-position modulation) sum
 * signal (LINK_RX_BUS_PPM, since 4.57), against the IOmcu's page
 * (rx_port.c) behind the rig of rx_link_rig.h.  The page here takes bus 7
 * whatever minor the panel was told, so a command that reaches it shows as a
 * take or a reformat.
 *
 * Under test: rx_link_has_ppm() for each minor and for a build without the
 * receiver pages; bus 7 asked of an IOmcu before 4.57 sends no OPEN and no
 * REFORMAT (the page stays free, or on the bus it ran), the feed reads
 * REFUSED with the refusal BUS, and the bytes the old page holds are not fed
 * to the decoder; bus 7 asked of 4.57 opens the page on it; the edge bytes
 * of the records reach the decoder in pairs, with the same count before every
 * resync, across a continued record, a loss and a dropped record; an
 * unanswered line reads silent after the bus's timeout; a change to bus 7 and
 * back by REFORMAT.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "rxu_edge.h"

/* The decoder of bus 7: it takes bytes, and counts how many came since the
 * last resync so that a half edge shows. */
static struct {
    rxbus_t  bus;
    unsigned since;      /* bytes since the last resync or reset */
    unsigned odd;        /* resyncs and resets with a half edge before them */
    unsigned resyncs;
    unsigned total;
    unsigned fed;        /* bytes fed in all, since the test began */
} fd;

static bool fd_byte(rxbus_t *b, uint8_t byte, uint32_t now_us,
                    rxbus_frame_t *out)
{
    (void)b;
    (void)byte;
    (void)now_us;
    (void)out;
    ++fd.since;
    ++fd.total;
    ++fd.fed;
    return false;
}

static void fd_end(void)
{
    if ((fd.since & 1u) != 0u) {
        ++fd.odd;
    }
    fd.since = 0u;
}

static void fd_resync(rxbus_t *b)
{
    (void)b;
    ++fd.resyncs;
    fd_end();
}

static void fd_reset(rxbus_t *b)
{
    (void)b;
    fd_end();
}

static void fd_stats(const rxbus_t *b, rxbus_stats_t *out)
{
    (void)b;
    memset(out, 0, sizeof(*out));
}

static unsigned fd_raw(const rxbus_t *b, uint8_t *out, unsigned max)
{
    (void)b;
    (void)out;
    (void)max;
    return 0u;
}

static const rxbus_ops_t k_fd_ops = {
    .byte = fd_byte, .resync = fd_resync, .reset = fd_reset,
    .stats = fd_stats, .raw = fd_raw, .link = NULL,
};

/* The rig with the decoder of bus 7 and the IOmcu's minor @p minor. */
static void ppm_fresh(uint16_t minor)
{
    rig_fresh(RXBUS_SBUS);
    memset(&fd, 0, sizeof(fd));
    fd.bus.id = (rxbus_id_t)LINK_RX_BUS_PPM;
    fd.bus.ops = &k_fd_ops;
    g_bus = &fd.bus;
    rx_link_init(&g_l, g_bus);
    rx_link_came_up(&g_l, minor, LINK_CAP_RECEIVER);
}

/* An edge: 2 bytes, the interval low byte first, the level in bit 7 of the
 * second, both with the stamp. */
static void edge(uint32_t stamp, unsigned delta, bool level)
{
    for (unsigned i = 0u; i < 2u; ++i) {
        rxu_ev_t *e = &h.ev[h.n_ev++];

        CHECK(h.n_ev <= sizeof(h.ev) / sizeof(h.ev[0]));
        e->stamp_us = stamp;
        e->flags = 0u;
        e->byte = i == 0u ? (uint8_t)(delta & 0xFFu)
                          : (uint8_t)(((delta >> 8) & 0x7Fu)
                                      | (level ? RXU_EDGE_LEVEL_BIT : 0u));
    }
}

/* A frame of @p n channels as edges from @p t; returns the next stamp. */
static uint32_t frame_edges(uint32_t t, unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        edge(t, 1000u, true);
        edge(t + 300u, 300u, false);
        t += 1000u;
    }
    edge(t, 1000u, true);
    edge(t + 300u, 300u, false);
    return t + 8000u;
}

/* Seconds of the rig: the panel and the page run 1ms steps; the stamps follow
 * the rig's clock. */
static void run_to(uint32_t us)
{
    while (h.now_us < us) {
        ms(1u);
    }
}

TEST_CASE(has_ppm_is_the_receiver_pages_and_minor_57)
{
    rx_link_t l;

    rx_link_init(&l, NULL);
    CHECK(!rx_link_has_ppm(&l));
    CHECK(!rx_link_has_ppm(NULL));
    rx_link_came_up(&l, LINK_MINOR_RX_PPM - 1u, LINK_CAP_RECEIVER);
    CHECK(!rx_link_has_ppm(&l));
    rx_link_came_up(&l, LINK_MINOR_RX_PPM, LINK_CAP_RECEIVER);
    CHECK(rx_link_has_ppm(&l));
    rx_link_came_up(&l, LINK_MINOR_RX_PPM + 1u, LINK_CAP_RECEIVER);
    CHECK(rx_link_has_ppm(&l));
    /* The pages are a capability too: a board without them takes no bus. */
    rx_link_came_up(&l, LINK_MINOR_RX_PPM, 0u);
    CHECK(!rx_link_has_ppm(&l));
    rx_link_came_up(&l, LINK_MINOR_RX_REFORMAT, LINK_CAP_RECEIVER);
    CHECK(!rx_link_has_ppm(&l));
    rx_link_came_up(&l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    CHECK(rx_link_has_ppm(&l));
    /* A new link-up with an older IOmcu takes it back. */
    rx_link_came_up(&l, LINK_MINOR_RX_PPM - 1u, LINK_CAP_RECEIVER);
    CHECK(!rx_link_has_ppm(&l));
}

TEST_CASE(bus_7_is_not_sent_to_an_iomcu_before_4_57)
{
    ppm_fresh(LINK_MINOR_SBUS_SCALE);
    CHECK(!rx_link_has_ppm(&g_l));
    open_line(1u);
    ms(2000u);
    /* No OPEN went: the page never took the pin, and the answer is the
     * panel's own. */
    CHECK_EQ(h.takes, 0);
    CHECK_EQ(h.reforms, 0);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(feed().status, RX_LINK_S_REFUSED);
    CHECK_EQ(feed().refusal, (uint8_t)LINK_RX_REF_BUS);
    CHECK_EQ(feed().bus, (uint8_t)LINK_RX_BUS_PPM);
    CHECK(feed().silent);
    /* The user leaves: nothing was held, nothing to close. */
    rx_link_want(&g_l, false, 1u, g_bus);
    ms(100u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(feed().status, RX_LINK_S_IDLE);
}

TEST_CASE(a_line_on_another_bus_is_not_reformatted_to_bus_7_by_an_old_panel_link)
{
    ppm_fresh(LINK_MINOR_SBUS_SCALE);
    /* The page runs S.BUS, opened by an earlier ask. */
    {
        rxbus_t *sbus = rxbus_set_get(&g_set, RXBUS_SBUS);

        rx_link_want(&g_l, true, 0u, sbus);
        ms(60u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
        CHECK_EQ(h.last_bus, (uint8_t)RXBUS_SBUS);
    }
    h.n_ev = 0u;
    h.rd = 0u;
    /* The user asks for bus 7 and the IOmcu is too old: no REFORMAT, and the
     * S.BUS bytes the page still reads reach no decoder. */
    rx_link_want(&g_l, true, 0u, g_bus);
    rx_link_resume(&g_l);
    for (unsigned i = 0u; i < 40u; ++i) {
        rxu_ev_t *e = &h.ev[h.n_ev++];

        e->stamp_us = h.now_us + 10u + i * 120u;
        e->byte = (uint8_t)i;
        e->flags = 0u;
    }
    ms(200u);
    CHECK_EQ(h.reforms, 0);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(g_p.bus, (uint8_t)RXBUS_SBUS);
    CHECK_EQ(feed().bytes, 40u);        /* the page did read them */
    CHECK_EQ(fd.fed, 0u);
    CHECK_EQ(feed().status, RX_LINK_S_REFUSED);
    CHECK_EQ(feed().refusal, (uint8_t)LINK_RX_REF_BUS);
}

TEST_CASE(bus_7_asked_of_4_57_opens_the_page_on_it)
{
    ppm_fresh(LINK_MINOR_RX_PPM);
    CHECK(rx_link_has_ppm(&g_l));
    open_line(2u);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(h.last_bus, (uint8_t)LINK_RX_BUS_PPM);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    CHECK_EQ(feed().open_bus, (uint8_t)LINK_RX_BUS_PPM);
    CHECK(rx_link_running(&g_l, 2u, (uint8_t)LINK_RX_BUS_PPM));
}

TEST_CASE(a_newer_minor_takes_bus_7_as_well)
{
    ppm_fresh(LINK_MINOR_RX_PPM + 3u);
    open_line(0u);
    CHECK_EQ(h.last_bus, (uint8_t)LINK_RX_BUS_PPM);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

TEST_CASE(edge_records_reach_the_decoder_in_whole_edges)
{
    ppm_fresh(LINK_PROTOCOL_MINOR);
    open_line(0u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    /* 3 frames of 16 channels, 68 bytes each: a record of 56 and a record of
     * 12 that continues it. */
    {
        uint32_t t = h.now_us + 1000u;

        for (unsigned f = 0u; f < 3u; ++f) {
            t = frame_edges(t, 16u);
        }
        run_to(t + 5000u);
    }
    ms(100u);
    CHECK_EQ(fd.fed, 3u * 68u);
    CHECK_EQ(fd.fed & 1u, 0u);
    CHECK_EQ(fd.odd, 0u);
    CHECK_EQ(fd.since & 1u, 0u);
    CHECK_EQ(feed().bytes, 3u * 68u);
    CHECK_EQ(feed().parity, 0u);
    CHECK_EQ(feed().framing, 0u);
    CHECK_EQ(feed().lost, 0u);
    CHECK_EQ(feed().dropped, 0u);
}

TEST_CASE(a_loss_and_a_dropped_record_leave_the_decoder_a_pair_boundary)
{
    ppm_fresh(LINK_PROTOCOL_MINOR);
    open_line(0u);
    {
        uint32_t t = h.now_us + 1000u;

        t = frame_edges(t, 8u);
        run_to(t);
        /* The line lost entries: the next record carries LOST and the page's
         * counter says so; the decoder is told to resync. */
        h.lost_next = true;
        t = frame_edges(t, 8u);
        run_to(t + 4000u);
    }
    ms(100u);
    CHECK_EQ(feed().lost, 1u);
    CHECK(fd.resyncs >= 1u);
    CHECK_EQ(fd.odd, 0u);
    CHECK_EQ(fd.fed & 1u, 0u);
}

TEST_CASE(an_unanswered_edge_line_reads_silent_after_100ms)
{
    ppm_fresh(LINK_PROTOCOL_MINOR);
    open_line(0u);
    CHECK_EQ(rxbus_silent_ms((rxbus_id_t)LINK_RX_BUS_PPM), 100u);
    ms(150u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    CHECK(feed().silent);
}

TEST_CASE(the_page_changes_between_bus_7_and_a_uart_bus_by_reformat)
{
    ppm_fresh(LINK_PROTOCOL_MINOR);
    open_line(1u);
    CHECK_EQ(h.last_bus, (uint8_t)LINK_RX_BUS_PPM);
    rx_link_want(&g_l, true, 1u, rxbus_set_get(&g_set, RXBUS_SBUS));
    ms(80u);
    CHECK_EQ(h.reforms, 1);
    CHECK_EQ(h.last_bus, (uint8_t)RXBUS_SBUS);
    CHECK_EQ(feed().open_bus, (uint8_t)RXBUS_SBUS);
    rx_link_want(&g_l, true, 1u, &fd.bus);
    ms(80u);
    CHECK_EQ(h.reforms, 2);
    CHECK_EQ(h.last_bus, (uint8_t)LINK_RX_BUS_PPM);
    CHECK_EQ(feed().open_bus, (uint8_t)LINK_RX_BUS_PPM);
    CHECK_EQ(h.gives, 0);                  /* the pin stayed the page's */
}

TEST_CASE(a_link_with_no_decoder_reads_the_page_and_feeds_nothing)
{
    ppm_fresh(LINK_PROTOCOL_MINOR);
    rx_link_init(&g_l, NULL);
    rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
    rx_link_want(&g_l, true, 0u, NULL);
    ms(40u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    edge(h.now_us + 10u, 1000u, true);
    edge(h.now_us + 310u, 300u, false);
    run_to(h.now_us + 5000u);
    ms(150u);
    CHECK_EQ(feed().bytes, 4u);
    CHECK(!feed().have);
    CHECK_EQ(fd.fed, 0u);
}

int main(void)
{
    RUN(has_ppm_is_the_receiver_pages_and_minor_57);
    RUN(bus_7_is_not_sent_to_an_iomcu_before_4_57);
    RUN(a_line_on_another_bus_is_not_reformatted_to_bus_7_by_an_old_panel_link);
    RUN(bus_7_asked_of_4_57_opens_the_page_on_it);
    RUN(a_newer_minor_takes_bus_7_as_well);
    RUN(edge_records_reach_the_decoder_in_whole_edges);
    RUN(a_loss_and_a_dropped_record_leave_the_decoder_a_pair_boundary);
    RUN(an_unanswered_edge_line_reads_silent_after_100ms);
    RUN(the_page_changes_between_bus_7_and_a_uart_bus_by_reformat);
    RUN(a_link_with_no_decoder_reads_the_page_and_feeds_nothing);
    return test_summary("rx_link_ppm");
}
