/**
 * @file
 * @brief The receiver bus from the byte stream to the screen's feed: S.BUS
 *         frames become the characters of the IOmcu's line (events with their
 *         1us stamps), go through rx_port.c (the page, its bursts, records and
 *         blocks), through a link exchange to rx_link.c and the S.BUS decoder
 *         behind rxbus.h, and come out as the feed the RECEIVER screen draws.
 *
 * One pass of the IOmcu is 1ms; the panel's service runs every 5ms.  Timeouts
 * are in ms at their limits.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "rx_link_rig.h"

#include "instruments_spots.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "rxbus_auto.h"
#include "../../shared/ui/receiver/analyser_screen_test.h"

#define fresh() rig_fresh(RXBUS_SBUS)

/* An S.BUS frame whose first character arrives at @p at_us. */
static void frame(uint32_t at_us, uint16_t ch0, bool failsafe, bool lost,
                  uint8_t extra_flags)
{
    sbus_frame_t f;
    uint8_t raw[SBUS_FRAME_BYTES];

    memset(&f, 0, sizeof(f));
    for (unsigned i = 0; i < SBUS_CHANNELS; ++i) {
        f.channel[i] = sbus_from_us(SBUS_SCALE_FUTABA, 1500u);
    }
    f.channel[0] = sbus_from_us(SBUS_SCALE_FUTABA, ch0);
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
    CHECK_EQ(f.frame.us[0], sbus_to_us(SBUS_SCALE_FUTABA, sbus_from_us(SBUS_SCALE_FUTABA, 1234u)));
    CHECK_EQ(f.frame.us[1], sbus_to_us(SBUS_SCALE_FUTABA, sbus_from_us(SBUS_SCALE_FUTABA, 1500u)));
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
    CHECK_EQ(f.frame.us[0], sbus_to_us(SBUS_SCALE_FUTABA, sbus_from_us(SBUS_SCALE_FUTABA, 1700u)));
    CHECK_EQ(f.parity, 1u);
    CHECK_EQ(f.bursts_cut, 1u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
}

TEST_CASE(the_feed_counts_the_bursts_and_bytes_the_page_received)
{
    rx_link_feed_t f;

    fresh();
    open_line(0u);
    frames(3u, 1500u);
    ms(60u);
    ms(RX_LINK_STATUS_MS);
    f = feed();
    CHECK_EQ(f.bursts, 3u);
    CHECK_EQ(f.bytes, 3u * SBUS_FRAME_BYTES);
    CHECK_EQ(f.parity + f.framing + f.lost + f.dropped, 0u);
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
    CHECK_EQ(g.frame.us[0], sbus_to_us(SBUS_SCALE_FUTABA, sbus_from_us(SBUS_SCALE_FUTABA, 1800u)));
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
    CHECK_EQ(feed().frame.us[0], sbus_to_us(SBUS_SCALE_FUTABA, sbus_from_us(SBUS_SCALE_FUTABA, 1800u)));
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

TEST_CASE(a_restart_after_a_stop_reopens_the_line_through_the_status_reads)
{
    /* A 4.54 IOmcu reformats the held line (the pin stays the page's). */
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
    h.reforms = 0u;
    h.gives = 0u;
    /* What the panel does for the tap, then its status reads go on. */
    rx_link_restart(&g_l);
    ms(RX_LINK_STATUS_MS * 3u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.takes, 0);
    CHECK_EQ(h.reforms, 1u);
    CHECK_EQ(h.gives, 0u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
    /* One request restarts once. */
    ms(300u);
    CHECK_EQ(h.reforms, 1u);
}

TEST_CASE(a_reformat_on_the_same_bus_starts_the_receive_session_again)
{
    rx_link_feed_t f;

    fresh();
    open_line(0u);
    frames(3u, 1500u);
    ms(60u);
    f = feed();
    CHECK_EQ(f.stats.frames, 3u);
    /* The panel has read block 1; the restart makes the page number its
     * blocks from 1 again. */
    rx_link_stop(&g_l);
    ms(30u);
    rx_link_restart(&g_l);
    ms(60u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.reforms, 1u);
    f = feed();
    CHECK_EQ(f.stats.frames, 0u);               /* the decoder started again */
    CHECK(!f.have);
    frames(5u, 1700u);
    ms(120u);
    f = feed();
    CHECK(f.have);
    CHECK_EQ(f.stats.frames, 5u);               /* the new block is not a duplicate */
    CHECK_EQ(f.frame.us[0], 1700u);
}

TEST_CASE(a_restart_whose_status_reads_go_unanswered_is_not_taken_for_a_new_stop)
{
    /* The user's restart of a known STOPPED line; the IOmcu answers nothing
     * for 0 to 120ms (the status reads time out and the page's state is no
     * longer known); the first read afterwards finds the same STOPPED page. */
    for (unsigned deaf = 0u; deaf <= 120u; deaf += 5u) {
        fresh();
        open_line(0u);
        frames(3u, 1500u);
        ms(20u);
        rx_link_stop(&g_l);
        ms(60u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
        rx_link_restart(&g_l);
        g_deaf = deaf != 0u;
        ms(deaf);
        g_deaf = false;
        ms(300u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
        CHECK(!rx_link_parked(&g_l));
        CHECK_EQ(feed().status, RX_LINK_S_RUN);
    }
}

TEST_CASE(a_page_that_parks_again_after_a_resume_is_a_new_stop_even_unseen)
{
    fresh();
    open_line(0u);
    ms(20u);
    g_safe = false;                         /* the page parks itself */
    ms(60u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(rx_link_parked(&g_l));
    g_safe = true;
    rx_link_restart(&g_l);
    ms(60u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(!rx_link_parked(&g_l));
    /* It parks again while the panel's reads go unanswered, and the reads
     * come back to a page that has been STOPPED for less time than before. */
    g_deaf = true;
    g_safe = false;
    ms(20u);
    g_deaf = false;
    ms(80u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(rx_link_parked(&g_l));
}

/* A scripted IOmcu: the page reads as a STOPPED line on port 0, S.BUS; the
 * commands are counted and their answers are lost. */
static unsigned g_cmds[8];

static int scripted(void *ctx, const rx_link_xfer_t *x, uint16_t *regs)
{
    (void)ctx;
    if (x->write) {
        if (x->off == LINK_RC_W_CMD && x->regs[0] < 8u) {
            ++g_cmds[x->regs[0]];
        }
        return RX_LINK_NO_ANSWER;
    }
    memset(regs, 0, LINK_RD_COUNT * sizeof(regs[0]));
    regs[LINK_RC_STATE] = LINK_RX_STOPPED;
    regs[LINK_RC_PORT] = 0u;
    regs[LINK_RC_BUS] = (uint16_t)RXBUS_SBUS;
    regs[LINK_RC_T_MS] = 500u;
    return RX_LINK_ACK;
}

TEST_CASE(a_token_sends_its_command_at_most_four_times_when_no_answer_comes)
{
    rxbus_t *b;

    fresh();
    b = g_bus;
    memset(g_cmds, 0, sizeof(g_cmds));
    rx_link_want(&g_l, true, 0u, b);
    g_l.tok = false;                          /* the screen's own token is spent */
    for (uint32_t t = 0u; t < 400u; t += 5u) {
        (void)rx_link_service(&g_l, 1000u + t, scripted, NULL);
    }
    CHECK_EQ(g_cmds[LINK_RX_OP_REFORMAT], 0u);     /* a STOPPED page, no token */
    CHECK_EQ(g_cmds[LINK_RX_OP_OPEN], 0u);
    rx_link_restart(&g_l);
    for (uint32_t t = 0u; t < 4000u; t += 5u) {
        (void)rx_link_service(&g_l, 2000u + t, scripted, NULL);
    }
    CHECK_EQ(g_cmds[LINK_RX_OP_REFORMAT], RX_LINK_CMD_TRIES);
    CHECK(!g_l.tok);
    /* The outcome is shown as a refusal is, the line is parked and nothing
     * goes again until the user asks. */
    {
        rx_link_feed_t f;

        rx_link_feed(&g_l, 6000u, &f);
        CHECK_EQ(f.status, RX_LINK_S_REFUSED);
        CHECK_EQ(f.refusal, RX_LINK_REF_NO_REPLY);
        CHECK(rx_link_parked(&g_l));
    }
    for (uint32_t t = 0u; t < 3000u; t += 5u) {
        (void)rx_link_service(&g_l, 7000u + t, scripted, NULL);
    }
    CHECK_EQ(g_cmds[LINK_RX_OP_REFORMAT], RX_LINK_CMD_TRIES);
    CHECK_EQ(g_cmds[LINK_RX_OP_CLOSE], 0u);
    /* A tap gives a fresh token. */
    rx_link_restart(&g_l);
    CHECK(!rx_link_parked(&g_l));
    for (uint32_t t = 0u; t < 4000u; t += 5u) {
        (void)rx_link_service(&g_l, 11000u + t, scripted, NULL);
    }
    CHECK_EQ(g_cmds[LINK_RX_OP_REFORMAT], 2u * RX_LINK_CMD_TRIES);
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
    rx_link_came_up(&g_l, RX_LINK_MINOR, 0u);
    rx_link_want(&g_l, true, 0u, g_bus);
    g_exch = 0u;
    ms(200u);
    CHECK_EQ(g_exch, 0u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    /* A board that says it has them and refuses: one read, then none. */
    g_bad_page = true;
    rx_link_came_up(&g_l, RX_LINK_MINOR, LINK_CAP_RECEIVER);
    ms(200u);
    CHECK(g_exch <= 1u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    g_exch = 0u;
    ms(200u);
    CHECK_EQ(g_exch, 0u);
    /* A new link-up asks again. */
    g_bad_page = false;
    rx_link_came_up(&g_l, RX_LINK_MINOR, LINK_CAP_RECEIVER);
    ms(60u);
    CHECK_EQ(feed().status, RX_LINK_S_RUN);
}

TEST_CASE(a_pass_with_three_status_reads_drains_in_the_exchanges_left)
{
    unsigned n;

    fresh();
    open_line(0u);
    frames(2u, 1500u);
    ms(1u);
    /* Codex's repro: two status reads unanswered, a RUN status read, and a
     * block waiting: the block, its acknowledgement and the read that finds
     * the queue empty fit the exchanges the pass has left. */
    rx_link_came_up(&g_l, RX_LINK_MINOR, LINK_CAP_RECEIVER);
    g_drop = 2u;
    g_exch = 0u;
    now_ms += 20u;
    h.now_us += 20000u;
    rx_port_step(&g_p, true, false, now_ms);
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK(g_exch <= RX_LINK_PASS_MAX);
    CHECK_EQ(n, g_exch);
    CHECK_EQ(g_exch, 6u);
    CHECK_EQ(g_p.blocks.count, 0u);
    /* The next pass finds nothing waiting: one read. */
    g_exch = 0u;
    now_ms += 6u;
    n = rx_link_service(&g_l, now_ms, xchg, NULL);
    CHECK_EQ(n, g_exch);
    CHECK_EQ(g_exch, 1u);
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
                rx_link_came_up(&g_l, RX_LINK_MINOR,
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
            g_data = 0u;
            n = rx_link_service(&g_l, now_ms, xchg, NULL);
            CHECK(g_exch <= RX_LINK_PASS_MAX);
            CHECK(g_exch - g_data <= RX_LINK_CTL_MAX);
            CHECK(g_data <= 2u * RX_LINK_DRAIN_MAX);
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
    rx_link_came_up(&g_l, RX_LINK_MINOR - 1u, LINK_CAP_RECEIVER);
    rx_link_want(&g_l, true, 0u, g_bus);
    ms(40u);
    CHECK_EQ(feed().status, RX_LINK_S_NO_PAGE);
    rx_link_came_up(&g_l, RX_LINK_MINOR, LINK_CAP_RECEIVER);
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

TEST_CASE(the_bus_face_lists_auto_then_the_decoded_buses_and_a_row_chooses_one)
{
    bool open, restart;
    uint8_t port, bus;
    const rxbus_id_t want[5] = { RXBUS_SBUS, RXBUS_SUMD, RXBUS_CRSF,
                                 RXBUS_EXBUS, RXBUS_EXBUS_FAST };

    screen_fresh();
    CHECK_EQ(settings_get_int(SET_RX_BUS), 1);
    /* Row 0 is AUTO, then S.BUS, SUMD, CRSF, EX125 and EX250. */
    for (int row = 1; row <= 5; ++row) {
        tap(390, 30);
        tap(390, 64 + 24 + 48 * row);
        CHECK_EQ(settings_get_int(SET_RX_BUS), (int)want[row - 1] + 1);
        CHECK(rx_want_choice_poll());     /* every pick is a choice */
        CHECK(!rx_want_choice_poll());
        rx_want_poll(&open, &port, &bus, &restart);
        CHECK(open);
        CHECK_EQ(bus, want[row - 1]);
    }
    tap(390, 30);
    tap(390, 64 + 24);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 0);
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK_EQ(bus, RXBUS_AUTO_ASK);
    /* A tap outside the list closes it and changes nothing. */
    (void)rx_want_choice_poll();
    tap(390, 30);
    tap(100, 300);
    CHECK_EQ(settings_get_int(SET_RX_BUS), 0);
    CHECK(!rx_want_choice_poll());
    /* Leaving gives the line back and keeps the choice in the ask. */
    g_scr->leave();
    rx_want_poll(&open, &port, &bus, &restart);
    CHECK(!open);
    CHECK_EQ(bus, RXBUS_AUTO_ASK);
}

TEST_CASE(the_bus_row_and_the_state_line_name_the_bus_on_trial_and_the_bus_found)
{
    static gfx_color_t fbuf[1024 * 600];
    gfx_canvas_t cv;
    rx_link_feed_t f;

    gfx_canvas_init(&cv, fbuf, 1024, 600, 1024);
    screen_fresh();
    settings_set(SET_RX_BUS, 0.0f);
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.silent = true;
    f.bus = RXBUS_EXBUS_FAST;
    f.auto_state = RXBUS_AUTO_TRYING;
    analyser_screen_feed(&f);
    g_scr->render(&cv, 0);
    CHECK_EQ(analyser_screen_why_lines("Looking for the bus: trying EX250."), 2);
    f.auto_state = RXBUS_AUTO_FOUND;
    f.silent = false;
    f.have = true;
    f.gen = 1u;
    f.frame.n = 16u;
    f.bus = RXBUS_CRSF;
    analyser_screen_feed(&f);
    g_scr->render(&cv, 1);
    CHECK(analyser_screen_have(NULL));
    /* Every state of the search draws in both buffers and leaves the screen
     * drawing; a search that is off draws as a chosen bus. */
    for (unsigned st = 0; st <= RXBUS_AUTO_FOUND; ++st) {
        f.auto_state = (uint8_t)st;
        analyser_screen_feed(&f);
        g_scr->render(&cv, 0);
        g_scr->render(&cv, 1);
    }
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

TEST_CASE(a_change_of_bus_clears_the_frame_the_bytes_and_the_counters_of_the_bus_before)
{
    rx_link_feed_t f;
    rxbus_stats_t st;
    unsigned raw_len = 0u;
    unsigned hz = 0u;

    screen_fresh();
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.bus = RXBUS_SBUS;
    f.have = true;
    f.gen = 1u;
    f.frame.n = 16u;
    f.raw_len = SBUS_FRAME_BYTES;
    f.stats.frames = 40u;
    f.stats.resyncs = 2u;
    f.now_ms = 100u;
    analyser_screen_feed(&f);
    CHECK(analyser_screen_have(&raw_len));
    CHECK_EQ(raw_len, SBUS_FRAME_BYTES);
    /* The same bus in silence keeps its last frame and its bytes. */
    f.silent = true;
    f.now_ms = 400u;
    analyser_screen_feed(&f);
    CHECK(analyser_screen_have(&raw_len));
    CHECK_EQ(raw_len, SBUS_FRAME_BYTES);
    /* SUMD with no frame yet: nothing of S.BUS stays. */
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_RUN;
    f.bus = RXBUS_SUMD;
    f.gen = 1u;
    f.silent = true;
    f.now_ms = 500u;
    analyser_screen_feed(&f);
    CHECK(!analyser_screen_have(&raw_len));
    CHECK_EQ(raw_len, 0u);
    analyser_screen_stats(&st);
    CHECK_EQ(st.frames, 0u);
    CHECK_EQ(st.resyncs, 0u);
    CHECK(!analyser_screen_rate(&hz));
    /* Its first frame is taken, and the way back to S.BUS clears it again. */
    f.have = true;
    f.silent = false;
    f.gen = 2u;
    f.frame.n = 8u;
    f.raw_len = 21u;
    f.now_ms = 600u;
    analyser_screen_feed(&f);
    CHECK(analyser_screen_have(&raw_len));
    CHECK_EQ(raw_len, 21u);
    f.bus = RXBUS_SBUS;
    f.have = false;
    f.silent = true;
    f.raw_len = 0u;
    analyser_screen_feed(&f);
    CHECK(!analyser_screen_have(&raw_len));
    CHECK_EQ(raw_len, 0u);
}

TEST_CASE(every_state_line_fits_the_three_rows_of_the_state_card)
{
    const ui_text_id_t ids[] = { TX_AN_WHY_DOWN, TX_AN_WHY_NO_PAGE,
                                 TX_AN_WHY_OPENING, TX_AN_WHY_HELD,
                                 TX_AN_WHY_UNSAFE, TX_AN_WHY_NO_PIN,
                                 TX_AN_WHY_REFUSED, TX_AN_WHY_NO_REPLY, TX_AN_WHY_STOPPED,
                                 TX_AN_WHY_NOT_BACK, TX_AN_WHY_SILENT,
                                 TX_AN_WHY_FAILSAFE, TX_AN_WHY_LOST,
                                 TX_AN_WHY_LIVE, TX_AN_WHY_LIVE_PPM,
                                 TX_AN_WHY_NO_PPM, TX_AN_WHY_SKIPPED };

    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        for (unsigned i = 0; i < sizeof(ids) / sizeof(ids[0]); ++i) {
            CHECK(analyser_screen_why_lines(ui_tr(ids[i])) <= 3);
        }
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(the_open_bus_list_draws_its_rows_with_the_choice_in_force_marked)
{
    static gfx_color_t fa[1024 * 600], fb[1024 * 600];
    gfx_canvas_t ca, cb;

    gfx_canvas_init(&ca, fa, 1024, 600, 1024);
    gfx_canvas_init(&cb, fb, 1024, 600, 1024);
    for (int lang = 0; lang < 2; ++lang) {
        ui_text_set_language(lang == 0 ? UI_LANG_EN : UI_LANG_DE);
        /* AUTO in force: row 0 is the choice. */
        screen_fresh();
        settings_set(SET_RX_BUS, (float)RXBUS_CHOICE_AUTO);
        tap(390, 30);
        g_scr->render(&ca, 0);
        /* A bus in force: its row is the choice, row 0 is not. */
        screen_fresh();
        settings_set(SET_RX_BUS, (float)((unsigned)RXBUS_CRSF + 1u));
        tap(390, 30);
        g_scr->render(&cb, 0);
        CHECK(memcmp(fa, fb, sizeof(fa)) != 0);
        /* The port list too. */
        tap(100, 300);
        tap(600, 30);
        g_scr->render(&ca, 0);
    }
    ui_text_set_language(UI_LANG_EN);
}

TEST_CASE(a_line_the_iomcu_did_not_answer_has_its_own_reason_on_the_state_line)
{
    static gfx_color_t fa[1024 * 600], fb[1024 * 600];
    gfx_canvas_t ca, cb;
    rx_link_feed_t f;

    gfx_canvas_init(&ca, fa, 1024, 600, 1024);
    gfx_canvas_init(&cb, fb, 1024, 600, 1024);
    memset(&f, 0, sizeof(f));
    f.status = RX_LINK_S_REFUSED;
    screen_fresh();
    f.refusal = LINK_RX_REF_HELD;
    analyser_screen_feed(&f);
    g_scr->render(&ca, 0);
    f.refusal = RX_LINK_REF_NO_REPLY;
    analyser_screen_feed(&f);
    g_scr->render(&cb, 0);
    CHECK(memcmp(fa, fb, sizeof(fa)) != 0);
    CHECK(analyser_screen_why_lines(ui_tr(TX_AN_WHY_NO_REPLY)) <= 3);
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

TEST_CASE(a_frame_of_any_length_and_any_bus_leaves_the_screen_drawing)
{
    static gfx_color_t fbuf[1024 * 600];
    gfx_canvas_t cv;
    uint32_t gen = 0u;

    gfx_canvas_init(&cv, fbuf, 1024, 600, 1024);
    screen_fresh();
    /* Channel counts from none to 16 and byte counts from none to the raw
     * view's 72, on the CHANNELS pane and on RAW DATA, for every bus. */
    for (unsigned pane = 0; pane < 2u; ++pane) {
        if (pane == 1u) {
            tap(AN_TAB_X(1), IN_TAB_Y);   /* the RAW DATA tab */
        }
        for (unsigned bus = 0; bus < (unsigned)RXBUS_COUNT; ++bus) {
            for (unsigned n = 0; n <= 16u; n += 4u) {
                rx_link_feed_t f;

                memset(&f, 0, sizeof(f));
                f.status = RX_LINK_S_RUN;
                f.bus = (uint8_t)bus;
                f.have = true;
                f.gen = ++gen;
                f.now_ms = 1000u + gen;
                f.frame.n = (uint8_t)n;
                f.raw_len = (uint8_t)(n * 4u + (n == 16u ? 8u : 0u));
                for (unsigned i = 0; i < n; ++i) {
                    f.frame.us[i] = (uint16_t)(900u + 100u * i);
                }
                analyser_screen_feed(&f);
                g_scr->render(&cv, 0);
                g_scr->render(&cv, 1);
            }
        }
    }
    CHECK_EQ(RXBUS_RAW_MAX, 72u);
    {
        /* RAW DATA is the pane drawn: other bytes, the same channels, change
         * the left card. */
        static gfx_color_t was[1024 * 600];
        rx_link_feed_t f;
        unsigned diff = 0u;

        memset(&f, 0, sizeof(f));
        f.status = RX_LINK_S_RUN;
        f.bus = (uint8_t)RXBUS_SBUS;
        f.have = true;
        f.frame.n = 16u;
        f.raw_len = 25u;
        f.gen = ++gen;
        f.now_ms = 1000u + gen;
        analyser_screen_feed(&f);
        g_scr->render(&cv, 0);
        memcpy(was, fbuf, sizeof(was));
        memset(f.raw, 0x5A, sizeof(f.raw));
        f.gen = ++gen;
        f.now_ms = 1000u + gen;
        analyser_screen_feed(&f);
        g_scr->render(&cv, 0);
        for (int y = AN_CARD_Y; y < IN_CARD_B; ++y) {
            for (int x = 0; x < AN_RCARD_X - 8; ++x) {
                diff += was[y * 1024 + x] != fbuf[y * 1024 + x] ? 1u : 0u;
            }
        }
        CHECK(diff > 0u);
    }
}

TEST_CASE(an_on_after_a_stop_on_the_same_port_and_bus_reopens_the_line)
{
    fresh();
    open_line(2u);
    frames(3u, 1500u);
    ms(20u);
    CHECK(rx_link_running(&g_l, 2u, (uint8_t)RXBUS_SBUS));
    CHECK(!rx_link_running(&g_l, 1u, (uint8_t)RXBUS_SBUS));
    CHECK(!rx_link_running(&g_l, 2u, (uint8_t)RXBUS_SUMD));
    rx_link_stop(&g_l);
    ms(30u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(!rx_link_running(&g_l, 2u, (uint8_t)RXBUS_SBUS));
    /* The pass-through's ON asks for the same port and bus again: the want
     * alone leaves the stopped line stopped, the restart reopens it. */
    rx_link_want(&g_l, true, 2u, g_bus);
    ms(300u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    rx_link_restart(&g_l);
    ms(RX_LINK_STATUS_MS * 3u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(rx_link_running(&g_l, 2u, (uint8_t)RXBUS_SBUS));
}

int main(void)
{
    RUN(the_line_opens_on_the_port_and_bus_asked_and_is_idle_until_then);
    RUN(an_on_after_a_stop_on_the_same_port_and_bus_reopens_the_line);
    RUN(frames_come_out_with_their_channels_and_flags);
    RUN(failsafe_and_frame_lost_are_read_from_the_flag_byte);
    RUN(the_silence_is_100ms_for_sbus_at_the_limit);
    RUN(a_line_with_no_frame_since_the_open_is_silent_after_100ms);
    RUN(a_parity_error_drops_the_frame_and_the_next_one_decodes);
    RUN(the_feed_counts_the_bursts_and_bytes_the_page_received);
    RUN(the_frame_generation_goes_on_across_a_new_session);
    RUN(a_low_stop_bit_counts_as_framing_and_drops_the_burst);
    RUN(a_lost_byte_resyncs_the_decoder_for_the_next_frame);
    RUN(the_panel_stop_parks_the_line_and_the_screen_says_stopped);
    RUN(a_restart_after_a_stop_reopens_the_line_through_the_status_reads);
    RUN(a_reformat_on_the_same_bus_starts_the_receive_session_again);
    RUN(a_restart_whose_status_reads_go_unanswered_is_not_taken_for_a_new_stop);
    RUN(a_page_that_parks_again_after_a_resume_is_a_new_stop_even_unseen);
    RUN(a_token_sends_its_command_at_most_four_times_when_no_answer_comes);
    RUN(a_restart_while_the_page_is_free_opens_at_once);
    RUN(a_board_without_the_receiver_page_is_polled_for_nothing);
    RUN(a_pass_with_three_status_reads_drains_in_the_exchanges_left);
    RUN(no_service_pass_makes_more_exchanges_than_the_pass_limit);
    RUN(a_disarm_does_not_park_the_line_but_a_stop_edge_does);
    RUN(a_block_whose_ack_is_lost_is_not_fed_twice);
    RUN(a_new_port_or_bus_closes_the_line_and_opens_it_again);
    RUN(a_refused_open_is_shown_and_tried_again_after_1000ms);
    RUN(an_iomcu_without_the_pages_or_without_an_answer_is_told_apart);
    RUN(the_screen_is_fed_from_the_link_and_shows_the_frames);
    RUN(the_screen_asks_for_the_line_on_entry_and_gives_it_back_on_leaving);
    RUN(the_port_face_opens_a_list_and_a_row_chooses_the_port);
    RUN(the_bus_face_lists_auto_then_the_decoded_buses_and_a_row_chooses_one);
    RUN(the_bus_row_and_the_state_line_name_the_bus_on_trial_and_the_bus_found);
    RUN(a_tap_on_the_state_asks_the_line_again_after_a_stop);
    RUN(the_error_counters_move_without_a_valid_frame);
    RUN(a_change_of_bus_clears_the_frame_the_bytes_and_the_counters_of_the_bus_before);
    RUN(every_state_line_fits_the_three_rows_of_the_state_card);
    RUN(the_open_bus_list_draws_its_rows_with_the_choice_in_force_marked);
    RUN(a_line_the_iomcu_did_not_answer_has_its_own_reason_on_the_state_line);
    RUN(a_feed_in_every_state_leaves_the_screen_drawing);
    RUN(a_frame_of_any_length_and_any_bus_leaves_the_screen_drawing);
    return test_summary("rx_link");
}
