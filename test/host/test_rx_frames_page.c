/**
 * @file
 * @brief RX_FRAME and RX_FRAW (0x4E, 0x4F, link 4.59): the newest frame of a
 *         SUMD or CRSF line decoded on the IOmcu.
 *
 * Every read and write goes through link_dev_dispatch() (rx_frame_dev.h).
 * Under test: every register for both buses; one latch over the reads of both
 * pages; the counters, their ends and their reset; what OPEN, REFORMAT, STOP
 * and CLOSE leave; LINK_RX_BUS_FRAMES refused where it is not decoded; a line
 * without the bit byte for byte as in an image without the decoder; and
 * RX_PASS beside the page.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_page_ids.h"
#include "link_pages_identity.h"
#include "link_pages_rx.h"
#include "rx_frame_dev.h"

#define FR(bus) ((uint16_t)((uint16_t)(bus) | LINK_RX_BUS_FRAMES))

static uint16_t rf[LINK_RF_COUNT];
static uint16_t rw[LINK_RFW_COUNT];

static void both_pages(void)
{
    dev_read(LINK_PAGE_RX_FRAME, 0u, LINK_RF_COUNT, rf);
    dev_read(LINK_PAGE_RX_FRAW, 0u, LINK_RFW_COUNT, rw);
}

/* Byte @p i of the frame the two pages hold. */
static unsigned raw_at(unsigned i)
{
    const uint16_t w = i < LINK_RFW_BYTES
                           ? rw[i / 2u]
                           : rf[LINK_RF_RAW_TAIL + (i - LINK_RFW_BYTES) / 2u];

    return (w >> ((i % 2u) * 8u)) & 0xFFu;
}

/* The pages as a line without a decoder leaves them. */
static void check_empty(void)
{
    both_pages();
    for (unsigned r = 0u; r < LINK_RF_COUNT; ++r) {
        CHECK_EQ(rf[r], r == LINK_RF_BUS_NCH ? 0x00FFu
                        : r == LINK_RF_AGE_MS || r == LINK_RF_LINK_AGE_MS
                            ? 0xFFFFu : 0u);
    }
    for (unsigned r = 0u; r < LINK_RFW_COUNT; ++r) {
        CHECK_EQ(rw[r], 0u);
    }
}

static void open_frames(rxbus_id_t bus)
{
    dev_fresh(true);
    CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, FR(bus)), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
}

TEST_CASE(the_numbers_are_on_the_wire)
{
    CHECK_EQ(LINK_MINOR_RX_FRAMES, 59u);
    CHECK_EQ(LINK_PAGE_RX_FRAME, 0x4Eu);
    CHECK_EQ(LINK_PAGE_RX_FRAW, 0x4Fu);
    CHECK_EQ(LINK_CAP_RX_FRAMES, 1u << 13);
    CHECK_EQ(LINK_RX_BUS_FRAMES, 0x100u);
    CHECK_EQ(LINK_RC_F_FRAMES, 4);
    CHECK_EQ(LINK_RF_COUNT, 32);
    CHECK_EQ(LINK_RFW_COUNT, 32u);
    CHECK_EQ(LINK_RF_FLAGS, 2);
    CHECK_EQ(LINK_RF_AGE_MS, 5);
    CHECK_EQ(LINK_RF_RSSI, 9);
    CHECK_EQ(LINK_RF_US, 12);
    CHECK_EQ(LINK_RF_RAW_TAIL, 28);
}

TEST_CASE(crsf_every_register)
{
    /* Antennas -60 and -70dBm, quality 98%, SNR -5dB. */
    static const uint8_t k_link[10] = { 60u, 70u, 98u, 0xFBu, 0u, 2u, 3u,
                                        55u, 97u, 9u };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };
    uint8_t l[CRSF_FRAME_MAX] = { 0u };
    const size_t n = crsf_rc(900u, b);

    open_frames(RXBUS_CRSF);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON);
    CHECK_EQ(rf[LINK_RF_BUS_NCH], RXBUS_CRSF);
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_RAW_LEN], 0u);

    CHECK_EQ(n, 26u);
    dev_say(b, n, 0u);
    dev_run(1u, false);
    dev_say(b, n, 0u);
    dev_say(l, crsf_encode(CRSF_TYPE_LINK_STATS, k_link, sizeof(k_link), l,
                           sizeof(l)), 0u);
    dev_run(1u, false);
    dev_run(7u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 2u);
    CHECK_EQ(rf[LINK_RF_FRAMES_HI], 0u);
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON | LINK_RF_F_HAVE | LINK_RF_F_LINK);
    CHECK_EQ(rf[LINK_RF_BUS_NCH], (16u << 8) | RXBUS_CRSF);
    CHECK_EQ(rf[LINK_RF_RAW_LEN], 26u);
    CHECK_EQ(rf[LINK_RF_AGE_MS], 7u);
    CHECK_EQ(rf[LINK_RF_RESYNC], 0u);
    CHECK_EQ(rf[LINK_RF_BAD], 0u);
    CHECK_EQ(rf[LINK_RF_CUT], 0u);
    CHECK_EQ((int16_t)rf[LINK_RF_RSSI], -60);
    CHECK_EQ(rf[LINK_RF_LQ_SNR], 0xFB62u);
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 7u);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(rf[LINK_RF_US + k], crsf_to_us((uint16_t)(900u + k)));
    }
    for (unsigned i = 0u; i < LINK_RF_RAW_BYTES; ++i) {
        CHECK_EQ(raw_at(i), i < n ? b[i] : 0u);
    }
    /* The report ages alone; the next one starts it again. */
    dev_run(100u, false);
    dev_say(b, n, 0u);
    dev_run(1u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0u);
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 108u);
    CHECK((rf[LINK_RF_FLAGS] & LINK_RF_F_LINK) != 0u);
    dev_say(l, crsf_encode(CRSF_TYPE_LINK_STATS, k_link, sizeof(k_link), l,
                           sizeof(l)), 0u);
    dev_run(3u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 2u);
}

TEST_CASE(sumd_with_32_channels_is_69_bytes_and_nch_32)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    const size_t n = sumd_ch(1100u, 32u, false, b);
    sumd_decoder_t d;
    sumd_frame_t f;
    bool got = false;

    CHECK_EQ(n, 69u);
    open_frames(RXBUS_SUMD);
    dev_say(b, n, 0u);
    dev_run(3u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 1u);
    CHECK_EQ(rf[LINK_RF_BUS_NCH], (32u << 8) | RXBUS_SUMD);
    CHECK_EQ(rf[LINK_RF_RAW_LEN], 69u);
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON | LINK_RF_F_HAVE);
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_RSSI], 0u);
    CHECK_EQ(rf[LINK_RF_LQ_SNR], 0u);
    for (unsigned k = 0u; k < 16u; ++k) {
        CHECK_EQ(rf[LINK_RF_US + k], 1100u + k);
    }
    /* The bytes give the panel all 32 channels. */
    sumd_decoder_reset(&d);
    for (unsigned i = 0u; i < rf[LINK_RF_RAW_LEN]; ++i) {
        CHECK_EQ(raw_at(i), b[i]);
        got = sumd_decode_byte(&d, (uint8_t)raw_at(i), i * 87u, &f);
    }
    CHECK(got);
    CHECK_EQ(f.n, 32u);
    CHECK_EQ(sumd_to_us(f.value[31]), 1131u);
}

TEST_CASE(sumd_with_8_channels_and_the_failsafe_flag)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    const size_t n = sumd_ch(1500u, 8u, true, b);

    open_frames(RXBUS_SUMD);
    dev_say(b, n, 0u);
    dev_run(1u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS],
             LINK_RF_F_ON | LINK_RF_F_HAVE | LINK_RF_F_FAILSAFE);
    CHECK_EQ(rf[LINK_RF_BUS_NCH] >> 8, 8u);
    CHECK_EQ(rf[LINK_RF_US + 7], 1507u);
    CHECK_EQ(rf[LINK_RF_US + 8], 0u);
    /* The next frame is live: the flag goes. */
    dev_run(5u, false);
    dev_say(b, sumd_ch(1500u, 8u, false, b), 0u);
    dev_run(1u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON | LINK_RF_F_HAVE);
}

/* No bus decoded here carries the flag today: the page takes it from the
 * frame, whatever decoder made it. */
TEST_CASE(a_frame_with_the_frame_lost_flag_says_so)
{
    rxbus_frame_t f;

    open_frames(RXBUS_SUMD);
    memset(&f, 0, sizeof(f));
    f.n = f.n_sent = 2u;
    f.frame_lost = true;
    g_pass.mem.taker[RX_FRAMES_PAGE].frame(&g_fp, &f, now_ms, 0u);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS],
             LINK_RF_F_ON | LINK_RF_F_HAVE | LINK_RF_F_FRAME_LOST);
}

/* A frame that completes between the reads of the two pages, and between the
 * parts of one, changes nothing the panel reads until the next read from
 * register 0. */
TEST_CASE(a_frame_between_the_reads_leaves_channels_and_bytes_of_one_frame)
{
    uint8_t b[2][CRSF_FRAME_MAX];
    uint16_t us = 0u;
    size_t n;

    open_frames(RXBUS_CRSF);
    n = crsf_rc(200u, b[0]);
    CHECK_EQ(crsf_rc(1500u, b[1]), n);
    dev_say(b[0], n, 0u);
    dev_run(1u, false);
    dev_read(LINK_PAGE_RX_FRAME, 0u, LINK_RF_COUNT, rf);
    dev_say(b[1], n, 0u);
    dev_run(1u, false);
    dev_read(LINK_PAGE_RX_FRAW, 0u, LINK_RFW_COUNT, rw);
    for (unsigned i = 0u; i < n; ++i) {
        CHECK_EQ(raw_at(i), b[0][i]);
    }
    /* Any other register reads from the latch, too. */
    dev_read(LINK_PAGE_RX_FRAME, LINK_RF_US, 1u, &us);
    CHECK_EQ(us, crsf_to_us(200u));
    dev_read(LINK_PAGE_RX_FRAME, 1u, 1u, &us);
    dev_read(LINK_PAGE_RX_FRAME, LINK_RF_US, 1u, &us);
    CHECK_EQ(us, crsf_to_us(200u));
    both_pages();
    CHECK_EQ(rf[LINK_RF_US], crsf_to_us(1500u));
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 2u);
    for (unsigned i = 0u; i < n; ++i) {
        CHECK_EQ(raw_at(i), b[1][i]);
    }
}

/* The panel repeats a request whose answer is lost: the answer is the kept
 * one, and the latch stays with it. */
TEST_CASE(a_repeated_request_does_not_latch_again)
{
    uint8_t b[CRSF_FRAME_MAX] = { 0u };
    link_msg_t a;

    open_frames(RXBUS_CRSF);
    dev_say(b, crsf_rc(200u, b), 0u);
    dev_run(1u, false);
    a = dev_ask(LINK_OP_READ, LINK_PAGE_RX_FRAME, 0u, 16u, NULL, 5u);
    CHECK_EQ(a.regs[LINK_RF_FRAMES_LO], 1u);
    dev_say(b, crsf_rc(1500u, b), 0u);
    dev_run(1u, false);
    a = dev_ask(LINK_OP_READ, LINK_PAGE_RX_FRAME, 0u, 16u, NULL, 5u);
    CHECK_EQ(g_dev.repeats, 1u);
    CHECK_EQ(a.regs[LINK_RF_FRAMES_LO], 1u);
    dev_read(LINK_PAGE_RX_FRAW, 0u, 13u, rw);
    (void)crsf_rc(200u, b);
    CHECK_EQ(rw[2], (uint16_t)(b[4] | ((uint16_t)b[5] << 8)));
    a = dev_ask(LINK_OP_READ, LINK_PAGE_RX_FRAME, 0u, 16u, NULL, 6u);
    CHECK_EQ(a.regs[LINK_RF_FRAMES_LO], 2u);
}

TEST_CASE(errors_are_counted_and_the_counts_stop_at_65535)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    const size_t n = sumd_ch(1500u, 8u, false, b);

    open_frames(RXBUS_SUMD);
    dev_say(b, n, RXU_EV_PARITY);
    dev_run(3u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_CUT], 1u);
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 0u);
    CHECK_EQ(rf[LINK_RF_RESYNC], n - 1u);
    h.lost_next = true;
    dev_run(3u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_CUT], 2u);
    CHECK_EQ(reg(LINK_RC_LOST), 1u);
    CHECK_EQ(reg(LINK_RC_PARITY), 1u);
    b[n - 1u] ^= 1u;
    dev_say(b, n, 0u);
    dev_run(3u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_BAD], 1u);

    /* The ends: 16 bits stop, FRAMES has 32 and wraps. */
    g_pass.mem.resyncs = 0xFFFEu;
    g_pass.mem.bad = 0xFFFEu;
    g_pass.mem.cut = 0xFFFEu;
    for (unsigned i = 0u; i < 3u; ++i) {
        dev_say(b, n, 0u);                              /* the wrong CRC */
        dev_say(b, 1u, RXU_EV_FRAMING);
        dev_run(3u, false);
        both_pages();
        CHECK_EQ(rf[LINK_RF_RESYNC], 0xFFFFu);
        CHECK_EQ(rf[LINK_RF_BAD], 0xFFFFu);
    }
    h.lost_next = true;
    dev_run(3u, false);
    /* The decoder's own counters wrap; the registers stay. */
    g_pass.mem.sumd.dec.resyncs = 0xFFFFFFFFu;
    g_pass.mem.sumd.dec.bad_crc = 0xFFFFFFFFu;
    g_pass.mem.seen.resyncs = 0xFFFFFFFFu;
    g_pass.mem.seen.bad_tail = 0xFFFFFFFFu;
    dev_say(b, n, 0u);
    dev_run(3u, false);
    CHECK(g_pass.mem.sumd.dec.resyncs < 100u);
    CHECK_EQ(g_pass.mem.sumd.dec.bad_crc, 0u);
    g_pass.mem.sumd.dec.frames = 0xFFFFFFFFu;
    both_pages();
    CHECK_EQ(rf[LINK_RF_RESYNC], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_BAD], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_CUT], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 0xFFFFu);
    CHECK_EQ(rf[LINK_RF_FRAMES_HI], 0xFFFFu);
    dev_say(b, sumd_ch(1500u, 8u, false, b), 0u);
    dev_run(1u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 0u);
    CHECK_EQ(rf[LINK_RF_FRAMES_HI], 0u);
    CHECK((rf[LINK_RF_FLAGS] & LINK_RF_F_HAVE) != 0u);
    /* The age stops, too. */
    now_ms += 0xFFFEu;
    both_pages();
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0xFFFEu);
    now_ms += 2u;
    both_pages();
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0xFFFFu);
}

/* The time the line has been read to can lie a rounded 1ms before the time the
 * newest frame and report were put at: their ages are 0 then, not 65535. */
TEST_CASE(ages_are_0_where_the_line_time_is_before_the_frame)
{
    static const uint8_t k_link[10] = { 60u, 70u, 98u };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    open_frames(RXBUS_CRSF);
    dev_say(b, crsf_rc(900u, b), 0u);
    dev_say(b, crsf_encode(CRSF_TYPE_LINK_STATS, k_link, sizeof(k_link), b,
                           sizeof(b)), 0u);
    dev_run(1u, false);
    CHECK_EQ(g_fp.link_ms, now_ms);
    CHECK_EQ(g_fp.frame_ms, now_ms);
    /* 5ms on, bytes wait, and the last one read arrived 6ms ago. */
    now_ms += 5u;
    (void)rx_frames_tap(g_fp.f, NULL, now_ms, 6u);
    both_pages();
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0u);
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 0u);
    (void)rx_frames_tap(g_fp.f, NULL, now_ms, 2u);
    both_pages();
    CHECK_EQ(rf[LINK_RF_AGE_MS], 3u);
    CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 3u);
}

/* 50 days without a frame and without a report, the clock past its wrap: both
 * ages stand at 65535. */
TEST_CASE(the_ages_stay_at_65535_over_the_clocks_wrap)
{
    static const uint8_t k_link[10] = { 60u, 70u, 98u };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };

    open_frames(RXBUS_CRSF);
    dev_say(b, crsf_rc(900u, b), 0u);
    dev_say(b, crsf_encode(CRSF_TYPE_LINK_STATS, k_link, sizeof(k_link), b,
                           sizeof(b)), 0u);
    dev_run(2u, false);
    both_pages();
    CHECK(rf[LINK_RF_AGE_MS] < 3u);
    CHECK(rf[LINK_RF_LINK_AGE_MS] < 3u);
    for (unsigned m = 0u; m < 72000u; ++m) {            /* minutes */
        now_ms += 60000u;
        rx_frame_page_line(&g_fp, &g_p, now_ms);
        if (m > 0u && (m % 64u == 0u || m > 71500u)) {
            both_pages();
            CHECK_EQ(rf[LINK_RF_AGE_MS], 0xFFFFu);
            CHECK_EQ(rf[LINK_RF_LINK_AGE_MS], 0xFFFFu);
        }
    }
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON | LINK_RF_F_HAVE | LINK_RF_F_LINK);
    /* The next frame counts from 0 again. */
    dev_say(b, crsf_rc(900u, b), 0u);
    dev_run(1u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0u);
}

/* The page lets the decoder go when the line leaves the mode: RX_PASS takes
 * S.BUS on the raw line. */
TEST_CASE(a_raw_sbus_line_after_the_frames_mode_takes_the_pass_through)
{
    const uint16_t one = 1u;

    open_frames(RXBUS_SUMD);
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, RXBUS_SBUS), 0u);
    CHECK_EQ(dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_PASS, LINK_RP_ENABLE, 1u,
                     &one, 0u).op, LINK_OP_ACK);
}

/* The decoder numbers its reports from 1 in every session: the first one of
 * the new session has the number of the first one of the old. */
TEST_CASE(the_first_link_report_after_a_reformat_shows)
{
    static const uint8_t k_link[10] = { 60u, 70u, 98u };
    uint8_t b[CRSF_FRAME_MAX] = { 0u };
    const size_t n = crsf_encode(CRSF_TYPE_LINK_STATS, k_link, sizeof(k_link),
                                 b, sizeof(b));

    open_frames(RXBUS_CRSF);
    for (unsigned i = 0u; i < 2u; ++i) {
        both_pages();
        CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON);
        dev_say(b, n, 0u);
        dev_run(1u, false);
        both_pages();
        CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON | LINK_RF_F_LINK);
        CHECK_EQ((int16_t)rf[LINK_RF_RSSI], -60);
        CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_CRSF)), 0u);
    }
}

TEST_CASE(the_error_counts_start_at_0_after_a_reformat)
{
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    const size_t n = sumd_ch(1500u, 8u, false, b);

    open_frames(RXBUS_SUMD);
    dev_say(b, n, RXU_EV_PARITY);
    dev_run(3u, false);
    b[n - 1u] ^= 1u;
    dev_say(b, n, 0u);
    dev_run(3u, false);
    both_pages();
    CHECK(rf[LINK_RF_RESYNC] != 0u);
    CHECK_EQ(rf[LINK_RF_BAD], 1u);
    CHECK_EQ(rf[LINK_RF_CUT], 1u);
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_SUMD)), 0u);
    both_pages();
    CHECK_EQ(rf[LINK_RF_RESYNC], 0u);
    CHECK_EQ(rf[LINK_RF_BAD], 0u);
    CHECK_EQ(rf[LINK_RF_CUT], 0u);
}

TEST_CASE(open_reformat_stop_and_close)
{
    uint8_t b[CRSF_FRAME_MAX] = { 0u };
    uint8_t s[SUMD_FRAME_MAX] = { 0u };

    dev_fresh(true);
    check_empty();                                      /* free */
    CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, FR(RXBUS_CRSF)), 0u);
    CHECK_EQ(reg(LINK_RC_BUS), RXBUS_CRSF);             /* without the bit */
    CHECK_EQ(reg(LINK_RC_FLAGS), LINK_RC_F_FRAMES);
    dev_say(b, crsf_rc(1200u, b), 0u);
    dev_run(2u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 1u);
    /* A stop: the frame and the counters stay, ON goes. */
    CHECK_EQ(dev_cmd(LINK_RX_OP_STOP, 0u), 0u);
    dev_run(10u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_HAVE);
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 1u);
    CHECK_EQ(rf[LINK_RF_BUS_NCH], (16u << 8) | RXBUS_CRSF);
    CHECK_EQ(rf[LINK_RF_US], crsf_to_us(1200u));
    CHECK_EQ(raw_at(0u), b[0]);
    CHECK_EQ(reg(LINK_RC_FLAGS), LINK_RC_F_FRAMES | LINK_RC_F_STOPPED);
    /* REFORMAT to the other bus: everything starts again in that frame. */
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_SUMD)), 0u);
    dev_read(LINK_PAGE_RX_FRAW, 0u, 1u, rw);            /* the latch, too */
    CHECK_EQ(rw[0], 0u);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON);
    CHECK_EQ(rf[LINK_RF_BUS_NCH], RXBUS_SUMD);
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 0u);
    CHECK_EQ(rf[LINK_RF_US], 0u);
    CHECK_EQ(rf[LINK_RF_AGE_MS], 0xFFFFu);
    dev_say(s, sumd_ch(1300u, 6u, false, s), 0u);
    dev_run(1u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 1u);
    /* The same bus again is a new session as well. */
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_SUMD)), 0u);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 0u);
    CHECK_EQ(rf[LINK_RF_FLAGS], LINK_RF_F_ON);
    /* A stop edge parks as the command does. */
    dev_run(1u, true);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FLAGS], 0u);
    /* REFORMAT to a bus without the bit: raw blocks, empty pages. */
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, RXBUS_SUMD), 0u);
    CHECK_EQ(reg(LINK_RC_FLAGS), 0u);
    dev_say(s, sumd_ch(1300u, 6u, false, s), 0u);
    dev_run(5u, false);
    check_empty();
    CHECK_EQ(reg(LINK_RC_FLAGS), LINK_RC_F_READY);
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_CRSF)), 0u);
    CHECK_EQ(dev_cmd(LINK_RX_OP_CLOSE, 0u), 0u);
    CHECK_EQ(reg(LINK_RC_FLAGS), 0u);
    check_empty();
}

TEST_CASE(the_bit_is_refused_where_the_frames_are_not_decoded)
{
    static const uint16_t k_no[] = {
        FR(RXBUS_SBUS), FR(RXBUS_IBUS), FR(RXBUS_SRXL2), FR(RXBUS_EXBUS),
        FR(RXBUS_EXBUS_FAST), FR(RXBUS_PPM), FR(RXBUS_COUNT), FR(0xFFu),
        0x0202u, 0x0303u, 0x8003u
    };

    for (unsigned i = 0u; i < sizeof(k_no) / sizeof(k_no[0]); ++i) {
        dev_fresh(true);
        CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, k_no[i]), LINK_RX_REF_BUS);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
        CHECK_EQ(h.takes, 0);
        CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, FR(RXBUS_SUMD)), 0u);
        CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, k_no[i]), LINK_RX_REF_BUS);
        CHECK_EQ(reg(LINK_RC_BUS), RXBUS_SUMD);
        CHECK_EQ(reg(LINK_RC_FLAGS), LINK_RC_F_FRAMES);
    }
    /* An image without the decoder refuses the bit on every bus. */
    for (uint16_t bus = 0u; bus < 8u; ++bus) {
        dev_fresh(false);
        CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, FR(bus)), LINK_RX_REF_BUS);
        CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, bus), 0u);
        CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(bus)), LINK_RX_REF_BUS);
    }
    /* Nothing asks for the page on a bus it has no decoder for. */
    dev_fresh(true);
    CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, RXBUS_EXBUS), 0u);
    g_p.frames = true;
    ++g_p.session;
    dev_run(1u, false);
    check_empty();
}

static uint32_t g_seed;

static unsigned roll(unsigned n)
{
    g_seed = g_seed * 1103515245u + 12345u;
    return (g_seed >> 16) % n;
}

/* 2s of a line opened without the bit, with random bytes, gaps, errors,
 * losses, acknowledgements and commands; every register of RX_CTL and RX_DATA
 * after every pass into @p log. */
static unsigned run_raw(bool frames, uint16_t bus, uint16_t *log, unsigned max)
{
    unsigned n = 0u;

    g_seed = 99u + bus;
    dev_fresh(frames);
    CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, bus), 0u);
    for (unsigned t = 0u; t < 2000u; ++t) {
        uint8_t b[64];
        const size_t k = 2u * roll(33u);

        for (size_t i = 0u; i < k; ++i) {
            b[i] = (uint8_t)roll(256u);
        }
        if (roll(4u) == 0u) {
            dev_say(b, k, roll(9u) == 0u ? RXU_EV_FRAMING : 0u);
        }
        h.lost_next = roll(50u) == 0u;
        if (roll(400u) == 0u) {
            CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, bus), 0u);
        }
        dev_run(1u, false);
        dev_read(LINK_PAGE_RX_CTL, 0u, LINK_RC_COUNT, &log[n]);
        n += LINK_RC_COUNT;
        dev_read(LINK_PAGE_RX_DATA, 0u, LINK_RD_COUNT, &log[n]);
        if (log[n] != 0u && roll(3u) != 0u) {
            (void)dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_CTL, LINK_RC_W_ACK, 1u,
                          &log[n], 0u);
        }
        n += LINK_RD_COUNT;
        CHECK(n <= max);
    }
    return n;
}

TEST_CASE(without_the_bit_every_register_reads_as_in_an_image_without_it)
{
    static uint16_t a[2000u * (LINK_RC_COUNT + LINK_RD_COUNT)];
    static uint16_t b[2000u * (LINK_RC_COUNT + LINK_RD_COUNT)];
    const unsigned max = (unsigned)(sizeof(a) / sizeof(a[0]));

    for (uint16_t bus = 0u; bus < 8u; ++bus) {
        unsigned blocks = 0u;

        CHECK_EQ(run_raw(false, bus, a, max), max);
        CHECK_EQ(run_raw(true, bus, b, max), max);
        CHECK_EQ(memcmp(a, b, sizeof(a)), 0);
        for (unsigned t = 0u; t < 2000u; ++t) {
            blocks += a[t * (LINK_RC_COUNT + LINK_RD_COUNT) + LINK_RC_COUNT]
                      != 0u;
        }
        CHECK(blocks > 100u);
    }
}

/* Nobody reads for 10s at 1000 frames a second: no block is stored, nothing is
 * dropped, and every frame counts.  As raw records the same stream fills the
 * queue. */
TEST_CASE(ten_seconds_at_1000hz_with_nobody_reading_drop_nothing)
{
    uint8_t b[CRSF_FRAME_MAX] = { 0u };
    uint16_t d[LINK_RD_COUNT];

    for (unsigned mode = 0u; mode < 2u; ++mode) {
        dev_fresh(true);
        CHECK_EQ(dev_cmd(LINK_RX_OP_OPEN, mode == 0u ? RXBUS_CRSF
                                                     : FR(RXBUS_CRSF)), 0u);
        for (unsigned i = 0u; i < 10000u; ++i) {
            dev_say(b, crsf_rc((uint16_t)(200u + i % 1500u), b), 0u);
            dev_run(1u, false);
        }
        both_pages();
        if (mode == 0u) {
            CHECK(reg(LINK_RC_DROPPED) > 9000u);
            continue;
        }
        CHECK_EQ(rf[LINK_RF_FRAMES_LO], 10000u);
        CHECK_EQ(rf[LINK_RF_US], crsf_to_us((uint16_t)(200u + 9999u % 1500u)));
        CHECK_EQ(reg(LINK_RC_DROPPED), 0u);
        CHECK_EQ(reg(LINK_RC_BLOCKS), 0u);
        CHECK_EQ(reg(LINK_RC_LOST), 0u);
        CHECK_EQ(reg(LINK_RC_BYTES_LO) | ((uint32_t)reg(LINK_RC_BYTES_HI) << 16),
                 260000u);
        CHECK_EQ(reg(LINK_RC_BURSTS), 10000u);
        dev_read(LINK_PAGE_RX_DATA, 0u, LINK_RD_COUNT, d);
        for (unsigned i = 0u; i < LINK_RD_COUNT; ++i) {
            CHECK_EQ(d[i], 0u);
        }
    }
}

TEST_CASE(the_pages_take_no_write_and_no_window_past_their_end)
{
    static const uint8_t k_page[] = { LINK_PAGE_RX_FRAME, LINK_PAGE_RX_FRAW };
    const uint16_t one = 1u;
    uint16_t out[2] = { 0xDEADu, 0xDEADu };

    open_frames(RXBUS_CRSF);
    for (unsigned i = 0u; i < 2u; ++i) {
        link_msg_t a = dev_ask(LINK_OP_WRITE, k_page[i], 0u, 1u, &one, 0u);

        CHECK_EQ(a.op, LINK_OP_NACK);
        CHECK_EQ(a.regs[0], LINK_NACK_READ_ONLY);
        a = dev_ask(LINK_OP_READ, k_page[i], 31u, 2u, NULL, 0u);
        CHECK_EQ(a.op, LINK_OP_NACK);
        CHECK_EQ(a.regs[0], LINK_NACK_BAD_RANGE);
    }
    rx_frame_page_read(&g_fp, 31u, 2u, out, now_ms);
    rx_frame_page_raw_read(&g_fp, 31u, 2u, out);
    CHECK_EQ(out[0], 0xDEADu);
}

/* RX_PASS on a line whose frames are decoded here: ENABLE neither restarts the
 * decoder nor clears the page's counters, and the pass-through still waits for
 * 3 whole frames.  A REFORMAT to CRSF under it ends it, and nothing of the new
 * bus feeds an output before a new ENABLE and 3 frames. */
TEST_CASE(the_pass_through_runs_beside_the_page)
{
    static const uint16_t on = 1u;
    static const uint16_t off = 0u;
    uint8_t b[SUMD_FRAME_MAX] = { 0u };
    uint8_t c[CRSF_FRAME_MAX] = { 0u };
    const size_t n = sumd_ch(1500u, 8u, false, b);
    link_msg_t a;

    open_frames(RXBUS_SUMD);
    for (unsigned i = 0u; i < 4u; ++i) {
        dev_say(b, n, 0u);
        dev_run(10u, false);
    }
    dev_say(b, 10u, 0u);                        /* half a frame, then ON */
    dev_run(1u, false);
    a = dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_PASS, LINK_RP_ENABLE, 1u, &on, 0u);
    CHECK_EQ(a.op, LINK_OP_ACK);
    ev_add(h.now_us + 1u, b[10], 0u);
    for (size_t i = 11u; i < n; ++i) {
        ev_add(h.now_us + 1u + (uint32_t)i, b[i], 0u);
    }
    dev_run(9u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 5u);
    CHECK_EQ(g_pass.frames, 0u);                /* it began before ON */
    for (unsigned i = 0u; i < 3u; ++i) {
        CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_WAIT);
        dev_say(b, n, 0u);
        dev_run(10u, false);
    }
    CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_LIVE);
    a = dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_PASS, LINK_RP_ENABLE, 1u, &off, 0u);
    CHECK_EQ(a.op, LINK_OP_ACK);
    dev_say(b, n, 0u);
    dev_run(10u, false);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 9u);
    CHECK_EQ(rf[LINK_RF_RESYNC], 0u);

    a = dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_PASS, LINK_RP_ENABLE, 1u, &on, 0u);
    CHECK_EQ(a.op, LINK_OP_ACK);
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_CRSF)), 0u);
    CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_OFF);
    CHECK((g_pass.flags & LINK_RP_F_BUS) != 0u);
    for (unsigned i = 0u; i < 5u; ++i) {
        dev_say(c, crsf_rc(900u, c), 0u);
        dev_run(10u, false);
    }
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 5u);
    CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_OFF);
    a = dev_ask(LINK_OP_WRITE, LINK_PAGE_RX_PASS, LINK_RP_ENABLE, 1u, &on, 0u);
    CHECK_EQ(a.op, LINK_OP_ACK);
    for (unsigned i = 0u; i < 3u; ++i) {
        CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_WAIT);
        dev_say(c, crsf_rc(900u, c), 0u);
        dev_run(10u, false);
    }
    CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_LIVE);
    both_pages();
    CHECK_EQ(rf[LINK_RF_FRAMES_LO], 8u);        /* the page's went on */
    CHECK_EQ(g_pass.frames, 3u);
    CHECK_EQ(dev_cmd(LINK_RX_OP_REFORMAT, FR(RXBUS_SUMD)), 0u);
    CHECK_EQ(rx_pass_state(&g_pass), LINK_RXP_OFF);
}

int main(void)
{
    RUN(the_numbers_are_on_the_wire);
    RUN(crsf_every_register);
    RUN(sumd_with_32_channels_is_69_bytes_and_nch_32);
    RUN(sumd_with_8_channels_and_the_failsafe_flag);
    RUN(a_frame_with_the_frame_lost_flag_says_so);
    RUN(a_frame_between_the_reads_leaves_channels_and_bytes_of_one_frame);
    RUN(a_repeated_request_does_not_latch_again);
    RUN(errors_are_counted_and_the_counts_stop_at_65535);
    RUN(ages_are_0_where_the_line_time_is_before_the_frame);
    RUN(the_ages_stay_at_65535_over_the_clocks_wrap);
    RUN(a_raw_sbus_line_after_the_frames_mode_takes_the_pass_through);
    RUN(the_first_link_report_after_a_reformat_shows);
    RUN(the_error_counts_start_at_0_after_a_reformat);
    RUN(open_reformat_stop_and_close);
    RUN(the_bit_is_refused_where_the_frames_are_not_decoded);
    RUN(without_the_bit_every_register_reads_as_in_an_image_without_it);
    RUN(ten_seconds_at_1000hz_with_nobody_reading_drop_nothing);
    RUN(the_pages_take_no_write_and_no_window_past_their_end);
    RUN(the_pass_through_runs_beside_the_page);
    return test_summary("rx_frames_page");
}
