/**
 * @file
 * @brief The panel's end of RX_CTL on bus 7, the PPM (pulse-position
 *         modulation) sum signal (LINK_RX_BUS_PPM, since 4.57), against the
 *         IOmcu's page (rx_port.c) behind the rig of rx_link_rig.h.
 *
 * The page here takes bus 7 whatever minor the panel was told, so a command
 * that reaches it shows as a take or a reformat.
 *
 *
 * Under test: rx_link_has_ppm() for each minor and for a build without the
 * receiver pages; bus 7 asked of an IOmcu before 4.57 sends no OPEN and no
 * REFORMAT (the page stays free, or on the bus it ran), the feed reads
 * REFUSED with the refusal BUS, and the bytes the old page holds are not fed
 * to the decoder; bus 7 asked of 4.57 opens the page on it; the edge bytes
 * of the records reach the decoder in pairs, with the same count before every
 * resync, across a continued record, a loss and a dropped record; an
 * unanswered line reads silent after the bus's timeout; a change to bus 7 and
 * back by REFORMAT; a real PPM signal through the page and the blocks to the
 * feed, and what a lost record does to it; the RECEIVER screen on bus 7 (the
 * bus list with and without the IOmcu's support, the counters and the state
 * lines, RAW DATA).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link_rig.h"

#include "instruments_spots.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "link_version.h"
#include "rxu_edge.h"
#include "../../shared/ui/receiver/analyser_screen_test.h"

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

/* A real PPM signal as edges from @p t: @p frames frames of @p n channels of
 * @p w us, a mark of 300us and a sync slot of 8000us.  The first rise comes
 * with the interval of an edge that has none before it (32767us).  Returns
 * the time after the last edge. */
static uint32_t ppm_signal(uint32_t t, unsigned frames, unsigned n, unsigned w,
                           bool first)
{
    if (first) {
        edge(t, 32767u, true);
    }
    for (unsigned f = 0u; f < frames; ++f) {
        for (unsigned i = 0u; i <= n; ++i) {
            const unsigned slot = i < n ? w : 8000u;

            edge(t + 300u, 300u, false);
            edge(t + slot, slot - 300u, true);
            t += slot;
        }
    }
    return t;
}

/* The rig with the real decoder of the PPM bus. */
static void real_fresh(void)
{
    rig_fresh(RXBUS_SBUS);
    g_bus = rxbus_set_get(&g_set, RXBUS_PPM);
    rx_link_init(&g_l, g_bus);
    rx_link_came_up(&g_l, LINK_PROTOCOL_MINOR, LINK_CAP_RECEIVER);
}

TEST_CASE(a_ppm_signal_through_the_page_and_the_blocks_reaches_the_screen_as_frames)
{
    rx_link_feed_t f;

    real_fresh();
    open_line(0u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    CHECK(feed().ppm);
    run_to(ppm_signal(h.now_us + 2000u, 8u, 8u, 1500u, true) + 3000u);
    ms(50u);
    f = feed();
    CHECK(f.have);
    CHECK(!f.silent);
    CHECK_EQ(f.frame.n, 8u);
    CHECK_EQ(f.frame.us[0], 1500u);
    CHECK_EQ(f.frame.us[7], 1500u);
    CHECK(!f.frame.failsafe && !f.frame.frame_lost);
    CHECK(f.stats.frames >= 3u);
    CHECK_EQ(f.stats.resyncs, 0u);
    CHECK_EQ(f.stats.bad_tail, 0u);
    CHECK_EQ(f.stats.cut, 0u);
    CHECK_EQ(f.raw_len, 21u);              /* 8 slots, sync, mark, polarity */
    /* No frame for 100ms: NO SIGNAL. */
    ms(150u);
    CHECK(feed().silent);
}

TEST_CASE(a_lost_record_cuts_the_frame_in_progress_and_the_screen_counts_it)
{
    rx_link_feed_t f;

    real_fresh();
    open_line(0u);
    {
        uint32_t t = ppm_signal(h.now_us + 2000u, 4u, 8u, 1500u, true);

        run_to(t);
        /* The line lost entries: the record after the gap has the LOST flag
         * and starts inside the next frame. */
        h.lost_next = true;
        t = ppm_signal(t, 6u, 8u, 1500u, false);
        run_to(t + 3000u);
    }
    ms(50u);
    f = feed();
    CHECK_EQ(f.lost, 1u);
    CHECK(f.stats.cut >= 1u);
    CHECK(f.stats.frames >= 3u);           /* the stream is decoded again */
    CHECK_EQ(f.frame.n, 8u);
}

/* The RECEIVER screen on a settings store with nothing kept, and a finger. */
static const ui_screen_t *g_scr;

static void screen_fresh(void)
{
    bool open, restart;
    uint8_t port, bus;

    settings_set_store(NULL);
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

/* The row of PPM, the last of the list: y of its middle. */
#define PPM_ROW_Y (64 + 24 + 48 * 6)

TEST_CASE(ppm_is_the_last_row_of_the_bus_list_and_chooses_value_8_on_an_iomcu_that_takes_it)
{
    bool open, restart;
    uint8_t port, bus;
    rx_link_feed_t f;

    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.ppm = true;
    analyser_screen_feed(&f);
    settings_cancel_save();
    tap(390, 30);
    tap(390, PPM_ROW_Y);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 8);
    CHECK(settings_save_asked());
    CHECK(rx_want_choice_poll());
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(open);
    CHECK_EQ(bus, (uint8_t)RXBUS_PPM);
    settings_set(SET_RX_BUS, 1.0f);
    settings_cancel_save();
}

TEST_CASE(an_iomcu_before_4_57_does_not_offer_ppm_and_the_tap_chooses_nothing)
{
    static gfx_color_t fa[1024 * 600], fb[1024 * 600];
    gfx_canvas_t ca, cb;
    rx_link_feed_t f;

    gfx_canvas_init(&ca, fa, 1024, 600, 1024);
    gfx_canvas_init(&cb, fb, 1024, 600, 1024);
    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.ppm = true;
    analyser_screen_feed(&f);
    tap(390, 30);
    g_scr->render(&ca, 0);
    CHECK(rx_want_choice_poll() == false);
    /* The same list on an IOmcu without bus 7: the PPM row is drawn apart. */
    screen_fresh();
    f.ppm = false;
    analyser_screen_feed(&f);
    tap(390, 30);
    g_scr->render(&cb, 0);
    CHECK(memcmp(fa, fb, sizeof(fa)) != 0);
    /* A tap on the row writes nothing, asks for no save and no line, and
     * closes the list. */
    settings_cancel_save();
    (void)rx_want_choice_poll();
    tap(390, PPM_ROW_Y);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 1);
    CHECK(!settings_save_asked());
    CHECK(!rx_want_choice_poll());
    /* The other rows still choose. */
    tap(390, 30);
    tap(390, 64 + 24 + 48 * 2);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 3);
    /* With no IOmcu answering the list does not judge: PPM can be chosen. */
    screen_fresh();
    f.status = RX_LINK_S_DOWN;
    analyser_screen_feed(&f);
    tap(390, 30);
    tap(390, PPM_ROW_Y);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 8);
    settings_set(SET_RX_BUS, 1.0f);
    settings_cancel_save();
}

TEST_CASE(the_ppm_card_names_its_counters_and_the_state_lines_name_the_failsafe_and_the_old_iomcu)
{
    static gfx_color_t fa[1024 * 600], fb[1024 * 600];
    gfx_canvas_t ca, cb;
    rx_link_feed_t f;
    rxbus_stats_t st;

    gfx_canvas_init(&ca, fa, 1024, 600, 1024);
    gfx_canvas_init(&cb, fb, 1024, 600, 1024);
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        CHECK(strstr(ui_tr(TX_AN_WHY_LIVE_PPM), "PPM") != NULL);
        screen_fresh();
        settings_set(SET_RX_BUS, 8.0f);
        memset(&f, 0, sizeof(f));
        f.status = RX_LINK_S_RUN;
        f.ppm = true;
        f.bus = (uint8_t)RXBUS_PPM;
        f.have = true;
        f.gen = 1u;
        f.frame.n = 8u;
        f.stats.frames = 40u;
        f.stats.cut = 0u;
        analyser_screen_feed(&f);
        g_scr->render(&ca, 0);
        /* The count of cut frames moves without a frame and repaints. */
        f.stats.cut = 5u;
        analyser_screen_feed(&f);
        analyser_screen_stats(&st);
        CHECK_EQ(st.cut, 5u);
        g_scr->render(&cb, 1);
        CHECK(memcmp(fa, fb, sizeof(fa)) != 0);
        /* LIVE on PPM says there is no failsafe flag; on S.BUS it does not. */
        f.bus = (uint8_t)RXBUS_SBUS;
        f.stats.cut = 0u;
        analyser_screen_feed(&f);
        g_scr->render(&ca, 0);
        CHECK(memcmp(fa, fb, sizeof(fa)) != 0);
        /* The reason an old IOmcu gives for bus 7. */
        screen_fresh();
        settings_set(SET_RX_BUS, 8.0f);
        memset(&f, 0, sizeof(f));
        f.status = RX_LINK_S_REFUSED;
        f.refusal = LINK_RX_REF_BUS;
        f.bus = (uint8_t)RXBUS_PPM;
        analyser_screen_feed(&f);
        g_scr->render(&ca, 0);
        f.refusal = LINK_RX_REF_HELD;
        analyser_screen_feed(&f);
        g_scr->render(&cb, 0);
        CHECK(memcmp(fa, fb, sizeof(fa)) != 0);
    }
    ui_text_set_language(UI_LANG_EN);
    settings_set(SET_RX_BUS, 1.0f);
}

TEST_CASE(each_decoder_counter_alone_reaches_the_screen_without_a_frame)
{
    rx_link_feed_t f;
    rxbus_stats_t st;

    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.bus = (uint8_t)RXBUS_PPM;
    analyser_screen_feed(&f);
    f.stats.resyncs = 2u;
    analyser_screen_feed(&f);
    analyser_screen_stats(&st);
    CHECK_EQ(st.resyncs, 2u);
    f.stats.bad_tail = 3u;                  /* BAD SLOT alone */
    analyser_screen_feed(&f);
    analyser_screen_stats(&st);
    CHECK_EQ(st.bad_tail, 3u);
    f.stats.cut = 4u;                       /* FRAMES DROPPED alone */
    analyser_screen_feed(&f);
    analyser_screen_stats(&st);
    CHECK_EQ(st.cut, 4u);
    CHECK_EQ(st.resyncs, 2u);
}

TEST_CASE(raw_data_on_ppm_names_the_bytes_as_slot_widths_not_a_frame_gap)
{
    static gfx_color_t fa[1024 * 600], fb[1024 * 600];
    gfx_canvas_t ca, cb;
    rx_link_feed_t f;

    gfx_canvas_init(&ca, fa, 1024, 600, 1024);
    gfx_canvas_init(&cb, fb, 1024, 600, 1024);
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        screen_fresh();
        memset(&f, 0, sizeof(f));
        f.status = RX_LINK_S_RUN;
        f.ppm = true;
        f.have = true;
        f.gen = 1u;
        f.frame.n = 8u;
        f.raw_len = 21u;
        f.bus = (uint8_t)RXBUS_PPM;
        analyser_screen_feed(&f);
        tap(AN_TAB_X(1), IN_TAB_Y);                       /* the RAW DATA tab */
        g_scr->render(&ca, 0);
        screen_fresh();
        f.bus = (uint8_t)RXBUS_CRSF;        /* the same bytes, a bus with a CRC */
        analyser_screen_feed(&f);
        tap(AN_TAB_X(1), IN_TAB_Y);
        g_scr->render(&cb, 0);
        /* On the left card, where RAW DATA is. */
        unsigned diff = 0u;

        for (int y = AN_CARD_Y; y < IN_CARD_B; ++y) {
            for (int x = 0; x < AN_RCARD_X - 8; ++x) {
                diff += fa[y * 1024 + x] != fb[y * 1024 + x] ? 1u : 0u;
            }
        }
        CHECK(diff > 0u);
        CHECK(strstr(ui_tr(TX_AN_PPM_FRAME), "%u") != NULL);
    }
    ui_text_set_language(UI_LANG_EN);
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
    RUN(a_ppm_signal_through_the_page_and_the_blocks_reaches_the_screen_as_frames);
    RUN(a_lost_record_cuts_the_frame_in_progress_and_the_screen_counts_it);
    RUN(ppm_is_the_last_row_of_the_bus_list_and_chooses_value_8_on_an_iomcu_that_takes_it);
    RUN(an_iomcu_before_4_57_does_not_offer_ppm_and_the_tap_chooses_nothing);
    RUN(the_ppm_card_names_its_counters_and_the_state_lines_name_the_failsafe_and_the_old_iomcu);
    RUN(each_decoder_counter_alone_reaches_the_screen_without_a_frame);
    RUN(raw_data_on_ppm_names_the_bytes_as_slot_widths_not_a_frame_gap);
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
