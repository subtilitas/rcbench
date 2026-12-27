/**
 * @file
 * @brief The servo node's poll of the Core2350B
 *        (firmware/node/main/servo/node_srv_poll.c).
 *
 * The failures this is about: a CONTROL write that slips behind the reads
 * past the IOmcu's 200ms silence, a row read at the wrong period, STATUS not
 * read every 50ms while a fault or an ARM waits, a stalled link that comes
 * back with a burst, and the periods breaking at the ms clock's wrap.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_can.h"
#include "link_uart.h"

#include "link_dev.h"
#include "link_msg.h"
#include "link_page_ids.h"
#include "link_pages_bench.h"
#include "link_pages_outputs.h"
#include "link_pages_pass.h"
#include "link_pages_power.h"
#include "link_pages_prog.h"
#include "link_pages_status.h"
#include "link_pages_supply.h"
#include "link_version.h"
#include "node_srv_poll.h"

/** @brief The rows switched on at the start: every row but the
 *  conditional ones. */
static unsigned rows_on(void)
{
    unsigned n = 0u;
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        n += (NODE_SRV_ROWS_COND & (1u << k)) == 0u ? 1u : 0u;
    }
    return n;
}

/** @brief Take every due row at @p now_ms, in order; count them. */
static unsigned take_all(node_srv_poll_t *p, uint32_t now_ms, bool fast,
                         node_srv_row_t *first)
{
    unsigned n = 0u;
    *first = NODE_SRV_ROW_NONE;
    for (;;) {
        const node_srv_row_t r = node_srv_poll_next(p, now_ms, fast);
        if (r == NODE_SRV_ROW_NONE) {
            return n;
        }
        if (n == 0u) {
            *first = r;
        }
        node_srv_poll_taken(p, r, now_ms);
        ++n;
    }
}

TEST_CASE(the_table_reads_whole_pages_at_their_periods)
{
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_CONTROL].page, LINK_PAGE_CONTROL);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_CONTROL].count, 2u);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_STATUS].count, LINK_ST_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_POWER].page, LINK_PAGE_POWER);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_POWER].count, LINK_PW_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_SUPPLY].count, LINK_SP_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_WIN_A].count, LINK_MAX_REGS);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_WIN_B].page, LINK_PAGE_SENSE_WIN_B);
    /* The write that keeps the IOmcu's link alive comes at least 4 times
     * inside its silence window. */
    CHECK(4u * node_srv_rows[NODE_SRV_ROW_CONTROL].period_ms
          <= LINK_DEV_SILENCE_MS);
}

TEST_CASE(every_row_is_due_at_the_start_control_first)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    CHECK_EQ(take_all(&p, 12345u, false, &first), rows_on());
    CHECK_EQ(first, NODE_SRV_ROW_CONTROL);
    CHECK_EQ(node_srv_poll_next(&p, 12345u, false), NODE_SRV_ROW_NONE);
}

/** @brief Each row due at its period after @p t0 and not a ms before. */
static void periods_from(uint32_t t0)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    (void)take_all(&p, t0, false, &first);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 49u, false), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 50u, false), NODE_SRV_ROW_CONTROL);
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, t0 + 50u);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 50u, false), NODE_SRV_ROW_WIN_A);
    node_srv_poll_taken(&p, NODE_SRV_ROW_WIN_A, t0 + 50u);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 50u, false), NODE_SRV_ROW_WIN_B);
    node_srv_poll_taken(&p, NODE_SRV_ROW_WIN_B, t0 + 50u);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 99u, false), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 100u, false), NODE_SRV_ROW_CONTROL);
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, t0 + 100u);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 100u, false), NODE_SRV_ROW_POWER);
    node_srv_poll_taken(&p, NODE_SRV_ROW_POWER, t0 + 100u);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 100u, false), NODE_SRV_ROW_SUPPLY);
    /* STATUS at 500ms and not at 499ms. */
    node_srv_poll_t q;
    node_srv_poll_init(&q);
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        node_srv_poll_taken(&q, (node_srv_row_t)k, t0 + 499u);
    }
    node_srv_poll_taken(&q, NODE_SRV_ROW_STATUS, t0);
    CHECK_EQ(node_srv_poll_next(&q, t0 + 499u, false), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_next(&q, t0 + 500u, false), NODE_SRV_ROW_STATUS);
}

TEST_CASE(each_row_comes_at_its_period_and_not_a_ms_before)
{
    periods_from(1000u);
}

TEST_CASE(the_periods_hold_across_the_wrap)
{
    periods_from(0xFFFFFFFFu - 60u);
    periods_from(0xFFFFFFFFu - 499u);
    periods_from(0xFFFFFFFFu);
}

TEST_CASE(fast_reads_status_every_50ms_at_once)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    (void)take_all(&p, 0u, false, &first);
    (void)take_all(&p, 50u, false, &first);
    /* STATUS read at 0; fast from 60ms on. */
    CHECK_EQ(node_srv_poll_next(&p, 60u, true), NODE_SRV_ROW_STATUS);
    node_srv_poll_taken(&p, NODE_SRV_ROW_STATUS, 60u);
    CHECK_EQ(node_srv_poll_next(&p, 99u, true), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_next(&p, 100u, true), NODE_SRV_ROW_CONTROL);
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, 100u);
    CHECK_EQ(node_srv_poll_next(&p, 109u, true), NODE_SRV_ROW_POWER);
    node_srv_poll_taken(&p, NODE_SRV_ROW_POWER, 109u);
    node_srv_poll_taken(&p, NODE_SRV_ROW_SUPPLY, 109u);
    node_srv_poll_taken(&p, NODE_SRV_ROW_WIN_A, 109u);
    node_srv_poll_taken(&p, NODE_SRV_ROW_WIN_B, 109u);
    CHECK_EQ(node_srv_poll_next(&p, 109u, true), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_next(&p, 110u, true), NODE_SRV_ROW_STATUS);
    CHECK_EQ(node_srv_poll_next(&p, 110u, false), NODE_SRV_ROW_NONE);
}

TEST_CASE(a_stalled_link_comes_back_with_one_exchange_a_row)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    (void)take_all(&p, 0u, false, &first);
    /* 1000ms without an exchange: each row once, CONTROL first. */
    CHECK_EQ(take_all(&p, 1000u, false, &first), rows_on());
    CHECK_EQ(first, NODE_SRV_ROW_CONTROL);
    CHECK_EQ(take_all(&p, 1049u, false, &first), 0u);
}

TEST_CASE(now_makes_a_row_due_at_once_and_ignores_none)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    (void)take_all(&p, 0u, false, &first);
    CHECK_EQ(node_srv_poll_next(&p, 10u, false), NODE_SRV_ROW_NONE);
    node_srv_poll_now(&p, NODE_SRV_ROW_CONTROL);
    node_srv_poll_now(&p, NODE_SRV_ROW_NONE);
    node_srv_poll_taken(&p, NODE_SRV_ROW_NONE, 10u);
    CHECK_EQ(node_srv_poll_next(&p, 10u, false), NODE_SRV_ROW_CONTROL);
}

TEST_CASE(the_screen_rows_read_whole_pages_at_their_periods)
{
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PASS].page, LINK_PAGE_PASS);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PASS].count, LINK_PA_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PASS].period_ms, 50u);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PASS_STAT].count, LINK_PT_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PASS_STAT].period_ms, 500u);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_CHANNELS].page, LINK_PAGE_CHANNELS);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_CHANNELS_HI].page, LINK_PAGE_CHANNELS_HI);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_BENCH].count, LINK_BN_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_BENCH].period_ms, 50u);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_OUTPUTS].count, LINK_OS_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_OUTPUTS_HI].page, LINK_PAGE_OUTPUTS_HI);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_CHAN_CFG].count, LINK_CC_COUNT);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_CHAN_CFG_HI].period_ms, 1000u);
    /* Every row reads within one page. */
    for (unsigned k = 0; k < (unsigned)NODE_SRV_ROWS; ++k) {
        CHECK(node_srv_rows[k].count >= 1u);
        CHECK(node_srv_rows[k].count <= LINK_MAX_REGS);
    }
}

TEST_CASE(a_row_switched_off_is_never_due_and_comes_back_as_taken)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    (void)take_all(&p, 0u, false, &first);
    /* PASS is off at the start: never due, not even after a long gap. */
    CHECK(p.off[NODE_SRV_ROW_PASS]);
    CHECK_EQ(take_all(&p, 5000u, false, &first), rows_on());
    node_srv_poll_set(&p, NODE_SRV_ROW_PASS, true);
    CHECK_EQ(node_srv_poll_next(&p, 5000u, false), NODE_SRV_ROW_PASS);
    node_srv_poll_taken(&p, NODE_SRV_ROW_PASS, 5000u);
    CHECK_EQ(node_srv_poll_next(&p, 5049u, false), NODE_SRV_ROW_NONE);
    node_srv_poll_set(&p, NODE_SRV_ROW_PASS, false);
    CHECK_EQ(node_srv_poll_next(&p, 5050u, false), NODE_SRV_ROW_CONTROL);
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, 5050u);
    node_srv_poll_taken(&p, NODE_SRV_ROW_WIN_A, 5050u);
    node_srv_poll_taken(&p, NODE_SRV_ROW_WIN_B, 5050u);
    CHECK_EQ(node_srv_poll_next(&p, 5050u, false), NODE_SRV_ROW_NONE);
    /* Off and on again: due one period after its last take. */
    node_srv_poll_set(&p, NODE_SRV_ROW_PASS, true);
    CHECK_EQ(node_srv_poll_next(&p, 5050u, false), NODE_SRV_ROW_PASS);
    node_srv_poll_set(&p, NODE_SRV_ROW_NONE, true);
}

TEST_CASE(each_board_wants_its_own_screen_rows)
{
    const uint16_t old = (uint16_t)(LINK_MINOR_RSN9_PASS - 1u);
    const uint32_t b3 = node_srv_poll_wanted(3u, 41u, 0u, false);
    CHECK_EQ(b3, (1u << NODE_SRV_ROW_PASS) | (1u << NODE_SRV_ROW_PASS_STAT));
    const uint32_t b4 = node_srv_poll_wanted(4u, old, 0u, false);
    CHECK_EQ(b4, (1u << NODE_SRV_ROW_CHANNELS) | (1u << NODE_SRV_ROW_CHANNELS_HI));
    CHECK_EQ(node_srv_poll_wanted(4u, old, 0u, true), b4 | (1u << NODE_SRV_ROW_BENCH));
    CHECK_EQ(node_srv_poll_wanted(3u, 41u, 0u, true), b3 | (1u << NODE_SRV_ROW_BENCH));
    /* Board 4 from 4.46 serves PASS: it reads PASS as board 3 does. */
    CHECK_EQ(node_srv_poll_wanted(4u, LINK_MINOR_RSN9_PASS, 0u, false), b3);
    CHECK_EQ(node_srv_poll_wanted(4u, LINK_MINOR_RSN9_PASS, 0u, true),
             b3 | (1u << NODE_SRV_ROW_BENCH));
    CHECK(!node_srv_has_pass(4u, old, 0u));
    CHECK(node_srv_has_pass(4u, LINK_MINOR_RSN9_PASS, 0u));
    CHECK(node_srv_has_pass(3u, 41u, 0u));
    CHECK(!node_srv_has_pass(1u, LINK_PROTOCOL_MINOR, 0u));
    CHECK_EQ(node_srv_poll_wanted(1u, LINK_PROTOCOL_MINOR, 0u, false), 0u);
    CHECK_EQ(node_srv_poll_wanted(0u, 0u, 0u, true), 1u << NODE_SRV_ROW_BENCH);
    /* The rsn9 console image speaks 4.46 without PASS: a BAD_PAGE on
     * PASS or PASS_STAT takes the board back to CHANNELS. */
    const uint32_t pa = 1u << NODE_SRV_ROW_PASS;
    const uint32_t pt = 1u << NODE_SRV_ROW_PASS_STAT;
    CHECK(!node_srv_has_pass(4u, LINK_MINOR_RSN9_PASS, pa));
    CHECK(!node_srv_has_pass(4u, LINK_MINOR_RSN9_PASS, pt));
    CHECK(node_srv_has_pass(4u, LINK_MINOR_RSN9_PASS, 1u << NODE_SRV_ROW_SUPPLY));
    CHECK_EQ(node_srv_poll_wanted(4u, LINK_MINOR_RSN9_PASS, pa, false), b4);
    CHECK_EQ(node_srv_poll_wanted(4u, LINK_MINOR_RSN9_PASS, pt, true),
             b4 | (1u << NODE_SRV_ROW_BENCH));
    CHECK_EQ(node_srv_screen_rows(4u, LINK_MINOR_RSN9_PASS, pa) & NODE_SRV_ROWS_COND, b4);
    /* Every conditional row is one some board wants. */
    CHECK_EQ(b3 | b4 | node_srv_poll_wanted(0u, 0u, 0u, true), NODE_SRV_ROWS_COND);
}

TEST_CASE(only_data_is_taken_and_bad_page_is_a_missing_page)
{
    CHECK_EQ(node_srv_read_verdict(LINK_OP_DATA, 0u, 31u), NODE_SRV_READ_DATA);
    CHECK_EQ(node_srv_read_verdict(LINK_OP_DATA, 0u, 0u), NODE_SRV_READ_AGAIN);
    CHECK_EQ(node_srv_read_verdict(LINK_OP_NACK, LINK_NACK_BAD_PAGE, 1u),
             NODE_SRV_READ_ABSENT);
    for (uint16_t r = 0u; r < 16u; ++r) {
        if (r != (uint16_t)LINK_NACK_BAD_PAGE) {
            CHECK_EQ(node_srv_read_verdict(LINK_OP_NACK, r, 1u), NODE_SRV_READ_AGAIN);
        }
    }
    CHECK_EQ(node_srv_read_verdict(LINK_OP_ACK, 0u, 0u), NODE_SRV_READ_AGAIN);
    /* A new IDENTITY forgets the missing pages: the next image may serve
     * them. */
    static node_srv_view_t v;
    memset(&v, 0, sizeof v);
    v.absent_rows = 1u << NODE_SRV_ROW_PASS;
    node_srv_view_forget(&v, 0u);
    CHECK_EQ(v.absent_rows, 0u);
}

TEST_CASE(a_new_identity_makes_every_row_due_again_as_switched)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    node_srv_row_t first;
    node_srv_poll_set(&p, NODE_SRV_ROW_PASS, true);
    (void)take_all(&p, 0u, false, &first);
    CHECK_EQ(node_srv_poll_next(&p, 10u, false), NODE_SRV_ROW_NONE);
    node_srv_poll_restart(&p);
    CHECK_EQ(take_all(&p, 10u, false, &first), rows_on() + 1u);
    CHECK_EQ(first, NODE_SRV_ROW_CONTROL);
    CHECK(p.off[NODE_SRV_ROW_BENCH]);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PROG].page, LINK_PAGE_PROG);
    CHECK_EQ(node_srv_rows[NODE_SRV_ROW_PROG].count, LINK_PG_REGS);
}

/* ------------------------------------------------------- the receiver */

/**
 * @brief Feed @p n wire bytes; count the frames handed out.
 * @param rx      The decoder.
 * @param b       The bytes.
 * @param n       Their count.
 * @param refused The refused-frame counter.
 * @param last    Receives the last frame handed out.
 * @return The frames.
 */
static unsigned feed(link_uart_rx_t *rx, const uint8_t *b, size_t n,
                     uint32_t *refused, link_can_frame_t *last)
{
    unsigned frames = 0u;
    for (size_t i = 0; i < n; ++i) {
        if (link_uart_feed(rx, b[i], last, refused)) {
            ++frames;
        }
    }
    return frames;
}

/** @brief The first all-off write's ACK as the IOmcu sends it: one frame. */
static size_t first_ack(uint8_t *wire, size_t cap)
{
    link_msg_t ack;
    memset(&ack, 0, sizeof ack);
    ack.op = LINK_OP_ACK;
    ack.page = LINK_PAGE_CONTROL;
    ack.offset = 0u;
    ack.count = 2u;
    link_can_frame_t f[LINK_CAN_MAX_FRAMES];
    CHECK_EQ(link_can_encode(&ack, f, LINK_CAN_MAX_FRAMES), 1u);
    return link_uart_encode(&f[0], wire, cap);
}

TEST_CASE(the_first_answer_after_the_start_is_taken)
{
    uint8_t wire[LINK_UART_WIRE_MAX];
    const size_t n = first_ack(wire, sizeof wire);
    CHECK(n > 0u);
    link_uart_rx_t rx;
    uint32_t refused = 0u;
    link_can_frame_t f;
    node_srv_rx_start(&rx);
    CHECK_EQ(feed(&rx, wire, n, &refused, &f), 1u);
    CHECK_EQ(refused, 0u);
    CHECK_EQ(rx.counts.frames, 1u);
    link_msg_t m;
    CHECK(link_can_decode(&f, &m));
    CHECK_EQ(m.op, LINK_OP_ACK);
    /* Without the start's 0x00 the same answer is lost: the failure this
     * guards. */
    link_uart_rx_t cold;
    link_uart_rx_init(&cold);
    CHECK_EQ(feed(&cold, wire, n, &refused, &f), 0u);
}

TEST_CASE(noise_before_the_first_answer_is_dropped_and_counted)
{
    uint8_t wire[64];
    static const uint8_t noise[] = { 0x55u, 0xAAu, 0x13u, 0x37u, 0x42u };
    memcpy(wire, noise, sizeof noise);
    const size_t n = first_ack(wire + sizeof noise, sizeof wire - sizeof noise);
    link_uart_rx_t rx;
    uint32_t refused = 0u;
    link_can_frame_t f;
    node_srv_rx_start(&rx);
    /* The noise runs into the answer's bytes: one refused frame at the
     * answer's 0x00, and the next answer is taken. */
    CHECK_EQ(feed(&rx, wire, sizeof noise + n, &refused, &f), 0u);
    CHECK_EQ(refused, 1u);
    CHECK_EQ(feed(&rx, wire + sizeof noise, n, &refused, &f), 1u);
    CHECK_EQ(refused, 1u);
    /* Noise ended by its own 0x00 is one refused frame and costs no answer. */
    node_srv_rx_start(&rx);
    refused = 0u;
    static const uint8_t ended[] = { 0x55u, 0xAAu, 0x00u };
    CHECK_EQ(feed(&rx, ended, sizeof ended, &refused, &f), 0u);
    CHECK_EQ(refused, 1u);
    CHECK_EQ(feed(&rx, wire + sizeof noise, n, &refused, &f), 1u);
}

/* ------------------------------------------- board 4: POWER and F8 */

TEST_CASE(board_4_reads_thirteen_power_registers_from_4_44)
{
    CHECK_EQ(node_srv_power_count(4u, LINK_MINOR_RSN9_RAIL), LINK_PW_COUNT_RSN9);
    CHECK_EQ(node_srv_power_count(4u, LINK_MINOR_RAIL_MA - 1u), LINK_PW_COUNT_RSN9);
    CHECK_EQ(node_srv_power_count(4u, LINK_MINOR_RAIL_MA), LINK_PW_COUNT_MA);
    CHECK_EQ(node_srv_power_count(3u, LINK_MINOR_RAIL_MA), LINK_PW_COUNT);
    CHECK_EQ(node_srv_power_count(4u, LINK_MINOR_RSN9_RAIL - 1u), LINK_PW_COUNT);
    CHECK_EQ(node_srv_power_count(3u, LINK_PROTOCOL_MINOR), LINK_PW_COUNT);
}

TEST_CASE(a_new_pause_request_pauses_once_for_its_time)
{
    node_srv_pause_t p;
    node_srv_pause_init(&p);
    /* The first read takes the sequence only. */
    node_srv_pause_take(&p, 0x112Cu, 1000u);
    CHECK(!node_srv_pause_on(&p, 1000u));
    node_srv_pause_take(&p, 0x212Cu, 2000u);
    CHECK(node_srv_pause_on(&p, 2000u));
    CHECK(node_srv_pause_on(&p, 2299u));
    /* The same request read again does not pause again. */
    node_srv_pause_take(&p, 0x212Cu, 2100u);
    CHECK(!node_srv_pause_on(&p, 2300u));
    node_srv_pause_take(&p, 0x212Cu, 2400u);
    CHECK(!node_srv_pause_on(&p, 2400u));
}

TEST_CASE(a_pause_is_capped_at_500ms_and_zero_is_none)
{
    node_srv_pause_t p;
    node_srv_pause_init(&p);
    node_srv_pause_take(&p, 0x0000u, 0u);
    node_srv_pause_take(&p, 0x1FFFu, 100u);
    CHECK(node_srv_pause_on(&p, 599u));
    CHECK(!node_srv_pause_on(&p, 600u));
    node_srv_pause_take(&p, 0x2000u, 700u);
    CHECK(!node_srv_pause_on(&p, 700u));
}

TEST_CASE(a_pause_ends_across_the_clock_wrap)
{
    node_srv_pause_t p;
    node_srv_pause_init(&p);
    node_srv_pause_take(&p, 0x0000u, 0xFFFFFF00u);
    node_srv_pause_take(&p, 0x112Cu, 0xFFFFFF00u);
    CHECK(node_srv_pause_on(&p, 0x00000010u));
    CHECK(!node_srv_pause_on(&p, 0x0000002Cu));
}

TEST_CASE(control_is_due_at_50ms_whatever_the_other_rows_do)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    const uint32_t t0 = 0xFFFFFFE0u;   /* the wrap inside the span */
    CHECK(node_srv_poll_due(&p, NODE_SRV_ROW_CONTROL, t0, false));
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, t0);
    CHECK(!node_srv_poll_due(&p, NODE_SRV_ROW_CONTROL, t0 + 49u, false));
    CHECK(node_srv_poll_due(&p, NODE_SRV_ROW_CONTROL, t0 + 50u, false));
    /* A row switched off is never due; NONE never. */
    node_srv_poll_set(&p, NODE_SRV_ROW_CONTROL, false);
    CHECK(!node_srv_poll_due(&p, NODE_SRV_ROW_CONTROL, t0 + 500u, false));
    CHECK(!node_srv_poll_due(&p, NODE_SRV_ROW_NONE, t0, false));
    /* The same answer as the schedule's next row for CONTROL. */
    node_srv_poll_set(&p, NODE_SRV_ROW_CONTROL, true);
    CHECK_EQ(node_srv_poll_next(&p, t0 + 50u, false), NODE_SRV_ROW_CONTROL);
}

TEST_CASE(control_then_status_go_before_a_tunnel_frame)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    const uint32_t t0 = 0xFFFFFFE0u;   /* the wrap inside the span */
    /* Both due: CONTROL first, then STATUS, then nothing. */
    CHECK_EQ(node_srv_poll_urgent(&p, t0, true), NODE_SRV_ROW_CONTROL);
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, t0);
    CHECK_EQ(node_srv_poll_urgent(&p, t0, true), NODE_SRV_ROW_STATUS);
    node_srv_poll_taken(&p, NODE_SRV_ROW_STATUS, t0);
    CHECK_EQ(node_srv_poll_urgent(&p, t0, true), NODE_SRV_ROW_NONE);
    /* While an ARM waits (fast): STATUS at 50ms, not at 49. */
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, t0 + 49u);
    CHECK_EQ(node_srv_poll_urgent(&p, t0 + 49u, true), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_urgent(&p, t0 + 50u, true), NODE_SRV_ROW_STATUS);
    /* Otherwise at its 500ms. */
    CHECK_EQ(node_srv_poll_urgent(&p, t0 + 98u, false), NODE_SRV_ROW_NONE);
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, t0 + 499u);
    CHECK_EQ(node_srv_poll_urgent(&p, t0 + 499u, false), NODE_SRV_ROW_NONE);
    CHECK_EQ(node_srv_poll_urgent(&p, t0 + 500u, false), NODE_SRV_ROW_STATUS);
    /* Switched off: never. */
    node_srv_poll_set(&p, NODE_SRV_ROW_STATUS, false);
    CHECK_EQ(node_srv_poll_urgent(&p, t0 + 500u, false), NODE_SRV_ROW_NONE);
}

/* An 18-frame batch of 20ms exchanges while an ARM waits: the task's order
 * (urgent row, else a frame) reads STATUS at least every 70ms, so a
 * fault-free STATUS comes well inside the 300ms the ARM has. */
TEST_CASE(a_batch_lets_status_through_while_an_arm_waits)
{
    node_srv_poll_t p;
    node_srv_poll_init(&p);
    uint32_t now = 1000u;
    node_srv_poll_taken(&p, NODE_SRV_ROW_CONTROL, now);
    node_srv_poll_taken(&p, NODE_SRV_ROW_STATUS, now);
    uint32_t last_status = now;
    uint32_t worst = 0u;
    unsigned frames = 0u;
    unsigned statuses = 0u;
    while (frames < 18u) {
        const node_srv_row_t r = node_srv_poll_urgent(&p, now, true);
        if (r != NODE_SRV_ROW_NONE) {
            node_srv_poll_taken(&p, r, now);
            if (r == NODE_SRV_ROW_STATUS) {
                worst = now - last_status > worst ? now - last_status : worst;
                last_status = now;
                ++statuses;
            }
            now += 1u;   /* one exchange */
            continue;
        }
        ++frames;
        now += 20u;
    }
    CHECK(statuses >= 5u);           /* 18 x 20ms = 360ms: one each 70ms */
    CHECK(worst <= 70u);
    CHECK(now - 1000u < 450u);
}

int main(void)
{
    RUN(the_table_reads_whole_pages_at_their_periods);
    RUN(every_row_is_due_at_the_start_control_first);
    RUN(each_row_comes_at_its_period_and_not_a_ms_before);
    RUN(the_periods_hold_across_the_wrap);
    RUN(fast_reads_status_every_50ms_at_once);
    RUN(a_stalled_link_comes_back_with_one_exchange_a_row);
    RUN(now_makes_a_row_due_at_once_and_ignores_none);
    RUN(the_screen_rows_read_whole_pages_at_their_periods);
    RUN(a_row_switched_off_is_never_due_and_comes_back_as_taken);
    RUN(each_board_wants_its_own_screen_rows);
    RUN(only_data_is_taken_and_bad_page_is_a_missing_page);
    RUN(a_new_identity_makes_every_row_due_again_as_switched);
    RUN(the_first_answer_after_the_start_is_taken);
    RUN(noise_before_the_first_answer_is_dropped_and_counted);
    RUN(board_4_reads_thirteen_power_registers_from_4_44);
    RUN(a_new_pause_request_pauses_once_for_its_time);
    RUN(a_pause_is_capped_at_500ms_and_zero_is_none);
    RUN(a_pause_ends_across_the_clock_wrap);
    RUN(control_is_due_at_50ms_whatever_the_other_rows_do);
    RUN(control_then_status_go_before_a_tunnel_frame);
    RUN(a_batch_lets_status_through_while_an_arm_waits);
    return test_summary("node_srv_poll");
}
