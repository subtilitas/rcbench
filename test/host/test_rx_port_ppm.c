/**
 * @file
 * @brief The RX_CTL page on bus 7, the PPM (pulse-position modulation) sum
 *         signal (LINK_RX_BUS_PPM, since 4.57): OPEN and REFORMAT take it, the
 *         registers that count UART faults read 0, and the line's edges, 2
 *         bytes each, reach RX_DATA as records of whole edges.
 *
 * The line is a model of the receiver line's rings read by the real edge
 * reader (protocols/rxuart/rxu_edge.c): the test writes (level, stamp)
 * entries as the DMA (direct memory access) channels do, and the page's pull
 * hook reads them with rxu_edge_take().  Under test: every request the pump
 * makes is an even number of bytes, in a step and in the last pull of a stop;
 * a frame of 16 channels (68 bytes) is a record of 56 bytes and a record of 12
 * that carries CONT, and the bytes decode by protocols/ppmin to the slots
 * sent; a ring written right round and a loss are marked on the next record,
 * which starts at the low byte of an edge whose interval is the largest; a
 * burst that goes quiet is closed by the 2400us gap; a stop keeps what the
 * ring held and takes at most twice the ring's entries, 2 bytes each, from a
 * line that keeps writing; ERR_PPM, PARITY and FRAMING read 0 on bus 7
 * whatever the hooks say; a bus past the table is still refused.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_rx.h"
#include "ppmin.h"
#include "rx_port.h"
#include "rxu_edge.h"
#include "safety_gate.h"

#include "rx_port_rig.h"

#define RING_MASK (RXU_RING_ENTRIES - 1u)
#define REQS 512u

static uint32_t m_words[RXU_RING_ENTRIES];
static uint32_t m_stamps[RXU_RING_ENTRIES];
static rxu_ring_t m_ring;
static rxu_edge_t m_edge;
static uint32_t m_head;          /* entries the line has written */
static uint32_t m_sched_us[4096]; /* entries it will write, at their stamps */
static bool m_sched_level[4096];
static unsigned m_nsched;        /* scheduled in all */
static unsigned m_wrote;         /* of them written to the ring */
static unsigned m_req[REQS];     /* the room of every pull */
static unsigned m_nreq;
static bool m_lost_once;         /* a loss the line reports on the next pull */
static bool m_endless;           /* the line writes 16 edges more at every pull */
static uint32_t m_more_us;       /* the stamp of the last of them */

static void line_fresh(void)
{
    memset(m_words, 0, sizeof(m_words));
    memset(m_stamps, 0, sizeof(m_stamps));
    rxu_ring_init(&m_ring, false, m_stamps);
    rxu_edge_init(&m_edge);
    m_head = 0u;
    m_nsched = 0u;
    m_wrote = 0u;
    m_nreq = 0u;
    m_lost_once = false;
    m_endless = false;
    m_more_us = 500000u;
}

/* The pin changes at @p stamp, to @p level.  The line writes the entry when
 * the clock reaches the stamp: the word, then the stamp, as the two DMA
 * channels do. */
static void edge_at(uint32_t stamp, bool level)
{
    CHECK(m_nsched < sizeof(m_sched_us) / sizeof(m_sched_us[0]));
    m_sched_us[m_nsched] = stamp;
    m_sched_level[m_nsched] = level;
    ++m_nsched;
}

static void line_writes(uint32_t now_us)
{
    while (m_wrote < m_nsched && m_sched_us[m_wrote] <= now_us) {
        m_words[m_head & RING_MASK] = m_sched_level[m_wrote] ? 1u : 0u;
        m_stamps[m_head & RING_MASK] = m_sched_us[m_wrote];
        ++m_head;
        ++m_wrote;
    }
}

static size_t line_pull(void *ctx, rxu_ev_t *out, size_t max, bool *lost)
{
    size_t n;

    (void)ctx;
    op_log('P');
    line_writes(h.now_us);
    for (unsigned i = 0u; m_endless && i < 16u; ++i) {
        m_more_us += 200u;
        m_words[m_head & RING_MASK] = (m_head & 1u) != 0u ? 1u : 0u;
        m_stamps[m_head & RING_MASK] = m_more_us;
        ++m_head;
    }
    if (m_nreq < REQS) {
        m_req[m_nreq++] = (unsigned)max;
    }
    *lost = m_lost_once;
    m_lost_once = false;
    if (*lost) {
        rxu_ring_skip(&m_ring, m_stamps, m_head & RING_MASK);
        rxu_edge_lost(&m_edge);
        (void)rxu_ring_take_lost(&m_ring);
        return 0u;
    }
    n = rxu_edge_take(&m_edge, &m_ring, m_words, m_stamps, m_head & RING_MASK,
                      out, max);
    if (rxu_ring_take_lost(&m_ring)) {
        *lost = true;
    }
    return n;
}

/* The page's blocks taken and acknowledged: every record in order. */
typedef struct {
    uint8_t  len;
    uint8_t  flags;
    uint32_t stamp;
    uint8_t  data[RXU_REC_DATA_MAX];
} rec_t;

static rec_t g_rec[64];
static unsigned g_nrec;

static void forget_records(void)
{
    g_nrec = 0u;
}

static void fresh_ppm(void)
{
    rx_port_hw_t x = hw();

    fresh();
    line_fresh();
    forget_records();
    x.pull = line_pull;
    CHECK(rx_port_init(&g_p, &x));
    rx_port_step(&g_p, true, false, now_ms);
}

static void open_ppm(unsigned port)
{
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, port, LINK_RX_BUS_PPM), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
}

/* One positive-polarity slot of @p slot us with a mark of @p mark us from
 * @p t: a rising edge at t, a falling edge at t + mark.  Returns the start of
 * the next slot. */
static uint32_t slot_at(uint32_t t, unsigned slot, unsigned mark)
{
    edge_at(t, true);
    edge_at(t + mark, false);
    return t + slot;
}

/* @p frames frames of @p n channels, channel i of width 1000 + 25 * i, a sync
 * slot of 8000us and a mark of 300us, from @p t; ends with the rising edge
 * that closes the last sync slot.  Returns that edge's stamp. */
static uint32_t frames_at(uint32_t t, unsigned frames, unsigned n)
{
    for (unsigned f = 0; f < frames; ++f) {
        for (unsigned i = 0; i < n; ++i) {
            t = slot_at(t, 1000u + 25u * i, 300u);
        }
        t = slot_at(t, 8000u, 300u);
    }
    edge_at(t, true);
    return t;
}


/* Reads and acknowledges every block waiting, adding its records to g_rec. */
static void take_records(void)
{
    uint16_t regs[LINK_RD_COUNT];

    for (unsigned guard = 0u; guard < 16u; ++guard) {
        const uint16_t sq = data(regs);
        unsigned at = 0u;

        if (sq == 0u) {
            break;
        }
        while (at + RXU_REC_HEAD < RXU_BLOCK_BYTES && blk(regs, at) != 0u) {
            rec_t *r = &g_rec[g_nrec++];

            CHECK(g_nrec <= 64u);
            r->len = (uint8_t)blk(regs, at);
            r->flags = (uint8_t)blk(regs, at + 1u);
            r->stamp = (uint32_t)blk(regs, at + 2u)
                       | ((uint32_t)blk(regs, at + 3u) << 8)
                       | ((uint32_t)blk(regs, at + 4u) << 16)
                       | ((uint32_t)blk(regs, at + 5u) << 24);
            for (unsigned i = 0u; i < r->len; ++i) {
                r->data[i] = (uint8_t)blk(regs, at + RXU_REC_HEAD + i);
            }
            at += RXU_REC_HEAD + r->len;
        }
        CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &sq, now_ms),
                 0u);
    }
}

TEST_CASE(open_and_reformat_take_bus_7_and_the_counters_that_need_a_uart_read_0)
{
    fresh_ppm();
    open_ppm(2u);
    CHECK_EQ(h.last_bus, LINK_RX_BUS_PPM);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(reg(LINK_RC_BUS), LINK_RX_BUS_PPM);
    CHECK_EQ(reg(LINK_RC_PORT), 2u);
    CHECK_EQ(reg(LINK_RC_LINE), (uint16_t)((14u << 8) | LINK_RX_LINE_LISTEN));
    /* The hook reports 16ppm; an edge bus has no bit time. */
    CHECK_EQ(h.ppm, 16u);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 0u);
    CHECK_EQ(reg(LINK_RC_PARITY), 0u);
    CHECK_EQ(reg(LINK_RC_FRAMING), 0u);
    /* Back to S.BUS and to PPM again, the pin the page's all the way. */
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 2u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(reg(LINK_RC_BUS), (uint16_t)RXU_BUS_SBUS);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 16u);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 2u, LINK_RX_BUS_PPM), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(h.last_bus, LINK_RX_BUS_PPM);
    CHECK_EQ(reg(LINK_RC_BUS), LINK_RX_BUS_PPM);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 0u);
    CHECK_EQ(h.reforms, 2);
    CHECK_EQ(h.gives, 0);
    /* The bus after it is not one. */
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 2u, LINK_RX_BUS_PPM + 1u), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUS);
    CHECK_EQ(reg(LINK_RC_BUS), LINK_RX_BUS_PPM);
}

TEST_CASE(a_free_page_opens_on_bus_7_after_a_close_and_refuses_the_next_bus)
{
    fresh_ppm();
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, LINK_RX_BUS_PPM + 1u), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUS);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    open_ppm(1u);
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    open_ppm(3u);
    CHECK_EQ(h.takes, 2);
}

TEST_CASE(every_request_to_the_line_is_an_even_number_of_bytes)
{
    fresh_ppm();
    open_ppm(0u);
    /* More edges than one step's budget of 256 bytes: 150 edges, 300 bytes. */
    for (unsigned i = 0u; i < 150u; ++i) {
        edge_at(10000u + i * 150u, (i & 1u) == 0u);
    }
    h.now_us = 10000u + 150u * 150u + 100u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 256u);       /* 128 edges, no half edge */
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 300u);
    CHECK(m_nreq > 2u);
    for (unsigned i = 0u; i < m_nreq; ++i) {
        CHECK_EQ(m_req[i] & 1u, 0u);
        CHECK(m_req[i] >= 2u);
    }
    /* A stop's last pull, with edges still in the ring: even as well, and it
     * takes them all, 2 bytes each. */
    m_nreq = 0u;
    for (unsigned i = 0u; i < 700u; ++i) {
        edge_at(200000u + i * 150u, (i & 1u) == 0u);
    }
    h.now_us = 400000u;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 300u + 1400u);
    CHECK(m_nreq != 0u);
    for (unsigned i = 0u; i < m_nreq; ++i) {
        CHECK_EQ(m_req[i] & 1u, 0u);
    }
    CHECK_EQ(reg(LINK_RC_LOST), 0u);
}

TEST_CASE(a_frame_of_16_channels_is_a_record_of_56_bytes_and_one_of_12_with_cont)
{
    ppmin_t d;
    ppmin_frame_t f;
    unsigned shown = 0u;
    unsigned total = 0u;
    uint32_t last;

    fresh_ppm();
    open_ppm(0u);
    last = frames_at(5000u, 5u, 16u);
    /* Each frame is one burst of 34 edges (16 slots and the sync slot's mark,
     * 68 bytes): the sync slot's 7700us of low level ends it.  The edge that
     * closes the last sync slot is a burst of its own. */
    CHECK_EQ(m_nsched, 5u * 34u + 1u);
    /* The line writes entries as the clock passes their stamps; one pass a
     * ms, the panel reads the blocks every 5ms. */
    while (h.now_us < last + 3000u) {
        h.now_us += 1000u;
        rx_port_step(&g_p, true, false, ++now_ms);
        if (now_ms % 5u == 0u) {
            take_records();
        }
    }
    take_records();
    CHECK_EQ(m_head, 5u * 34u + 1u);
    CHECK_EQ(g_nrec, 11u);
    ppmin_init(&d);
    for (unsigned r = 0u; r < g_nrec; ++r) {
        const bool burst_head = r % 2u == 0u;

        CHECK_EQ(g_rec[r].len & 1u, 0u);        /* whole edges */
        CHECK_EQ(g_rec[r].len, r == 10u ? 2u : burst_head ? 56u : 12u);
        CHECK_EQ(g_rec[r].flags, burst_head ? 0u : (unsigned)RXU_F_CONT);
        total += g_rec[r].len;
        for (unsigned i = 0u; i < g_rec[r].len; i += 2u) {
            const uint16_t delta = (uint16_t)(g_rec[r].data[i]
                                    | ((g_rec[r].data[i + 1u] & 0x7Fu) << 8));
            const bool level = (g_rec[r].data[i + 1u] & RXU_EDGE_LEVEL_BIT) != 0u;

            if (ppmin_edge(&d, level, delta, &f)) {
                ++shown;
                CHECK_EQ(f.n, 16u);
                for (unsigned c = 0u; c < 16u; ++c) {
                    CHECK_EQ(f.slot_us[c], 1000u + 25u * c);
                }
                CHECK_EQ(f.mark_us, 300u);
                CHECK(!f.negative);
            }
        }
    }
    CHECK_EQ(total, 2u * m_head);
    CHECK_EQ(shown, 2u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), total);
    CHECK_EQ(reg(LINK_RC_BURSTS), 6u);
    CHECK_EQ(reg(LINK_RC_LOST), 0u);
    CHECK_EQ(reg(LINK_RC_DROPPED), 0u);
}

TEST_CASE(a_burst_that_goes_quiet_for_2400us_is_closed_by_the_gap)
{
    fresh_ppm();
    open_ppm(0u);
    edge_at(10000u, true);
    edge_at(10300u, false);
    edge_at(11000u, true);
    h.now_us = 11000u + 2399u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BLOCKS), 0u);          /* 2399us of silence: open */
    h.now_us = 11000u + 2400u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BLOCKS), 1u);
    take_records();
    CHECK_EQ(g_nrec, 1u);
    CHECK_EQ(g_rec[0].len, 6u);
    CHECK_EQ(g_rec[0].stamp, 10000u);
    /* The first edge: the largest interval, the level high. */
    CHECK_EQ(g_rec[0].data[0], 0xFFu);
    CHECK_EQ(g_rec[0].data[1], 0xFFu);
    /* 300us falling, 700us rising. */
    CHECK_EQ(g_rec[0].data[2], 0x2Cu);
    CHECK_EQ(g_rec[0].data[3], 0x01u);
    CHECK_EQ(g_rec[0].data[4], 0xBCu);
    CHECK_EQ(g_rec[0].data[5], 0x82u);
}

TEST_CASE(a_loss_marks_the_next_record_which_starts_on_an_edge_of_largest_interval)
{
    fresh_ppm();
    open_ppm(0u);
    edge_at(10000u, true);
    edge_at(10300u, false);
    h.now_us = 10400u;
    rx_port_step(&g_p, true, false, ++now_ms);
    /* The line reports a loss: the edges the ring holds are given up and the
     * burst under way is closed. */
    m_lost_once = true;
    edge_at(10700u, true);
    edge_at(11000u, false);
    h.now_us = 11100u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_LOST), 1u);
    /* The edges after it: the first has no edge before it. */
    edge_at(15000u, true);
    edge_at(15300u, false);
    h.now_us = 15400u;
    rx_port_step(&g_p, true, false, ++now_ms);
    h.now_us = 20000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    take_records();
    CHECK_EQ(g_nrec, 2u);
    CHECK_EQ(g_rec[0].len, 4u);
    CHECK_EQ(g_rec[0].flags, 0u);
    CHECK_EQ(g_rec[1].len, 4u);
    CHECK_EQ(g_rec[1].flags & RXU_F_LOST, RXU_F_LOST);
    CHECK_EQ(g_rec[1].stamp, 15000u);
    CHECK_EQ(g_rec[1].data[0], 0xFFu);
    CHECK_EQ(g_rec[1].data[1], 0xFFu);
    CHECK_EQ(g_rec[1].data[2], 0x2Cu);
    CHECK_EQ(g_rec[1].data[3], 0x01u);
}

TEST_CASE(a_ring_written_right_round_is_a_loss_and_the_next_edge_has_no_edge_before)
{
    fresh_ppm();
    open_ppm(0u);
    edge_at(1000u, true);
    h.now_us = 1100u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 2u);
    /* 2049 entries with no read: the ring is written right round. */
    for (unsigned i = 0u; i < RXU_RING_ENTRIES + 1u; ++i) {
        edge_at(2000u + i * 120u, (i & 1u) == 0u);
    }
    h.now_us = 2000u + (RXU_RING_ENTRIES + 1u) * 120u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_LOST), 1u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 2u);        /* nothing of the lap read */
    edge_at(h.now_us + 500u, true);
    h.now_us += 600u;
    rx_port_step(&g_p, true, false, ++now_ms);
    h.now_us += 3000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    take_records();
    CHECK(g_nrec >= 2u);
    CHECK_EQ(g_rec[g_nrec - 1u].flags & RXU_F_LOST, RXU_F_LOST);
    CHECK_EQ(g_rec[g_nrec - 1u].len, 2u);
    CHECK_EQ(g_rec[g_nrec - 1u].data[0], 0xFFu);
    CHECK_EQ(g_rec[g_nrec - 1u].data[1], 0xFFu);
}

TEST_CASE(a_stop_keeps_the_edges_the_ring_held_readable_until_close)
{
    fresh_ppm();
    open_ppm(1u);
    for (unsigned i = 0u; i < 30u; ++i) {
        edge_at(5000u + i * 200u, (i & 1u) == 0u);
    }
    h.now_us = 20000u;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 60u);
    CHECK_EQ(reg(LINK_RC_FLAGS) & LINK_RC_F_READY, LINK_RC_F_READY);
    take_records();
    {
        unsigned total = 0u;

        for (unsigned r = 0u; r < g_nrec; ++r) {
            CHECK_EQ(g_rec[r].len & 1u, 0u);
            total += g_rec[r].len;
        }
        CHECK_EQ(total, 60u);
    }
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
}

TEST_CASE(a_stop_takes_at_most_twice_the_ring_in_edges_from_a_line_that_keeps_writing)
{
    fresh_ppm();
    open_ppm(0u);
    for (unsigned i = 0u; i < 20u; ++i) {
        edge_at(5000u + i * 200u, (i & 1u) == 0u);
    }
    h.now_us = 20000u;
    m_endless = true;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    /* The cap is twice the ring's 2048 entries, and an entry is 2 bytes. */
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 2u * 2u * RXU_RING_ENTRIES);
    CHECK_EQ(reg(LINK_RC_LOST), 0u);
    for (unsigned i = 0u; i < m_nreq; ++i) {
        CHECK_EQ(m_req[i], RX_PORT_PULL_CHUNK);
    }
}

TEST_CASE(a_heartbeat_not_trusted_parks_a_line_on_bus_7_at_once)
{
    fresh_ppm();
    open_ppm(0u);
    edge_at(5000u, true);
    edge_at(5300u, false);
    h.now_us = 6000u;
    rx_port_step(&g_p, false, false, ++now_ms);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 4u);
    CHECK(!h.listen);
    /* Not trusted: no REFORMAT to bus 7 either. */
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 0u, LINK_RX_BUS_PPM), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_UNSAFE);
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 0u, LINK_RX_BUS_PPM), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(h.listen);
}

int main(void)
{
    RUN(open_and_reformat_take_bus_7_and_the_counters_that_need_a_uart_read_0);
    RUN(a_free_page_opens_on_bus_7_after_a_close_and_refuses_the_next_bus);
    RUN(every_request_to_the_line_is_an_even_number_of_bytes);
    RUN(a_frame_of_16_channels_is_a_record_of_56_bytes_and_one_of_12_with_cont);
    RUN(a_burst_that_goes_quiet_for_2400us_is_closed_by_the_gap);
    RUN(a_loss_marks_the_next_record_which_starts_on_an_edge_of_largest_interval);
    RUN(a_ring_written_right_round_is_a_loss_and_the_next_edge_has_no_edge_before);
    RUN(a_stop_keeps_the_edges_the_ring_held_readable_until_close);
    RUN(a_stop_takes_at_most_twice_the_ring_in_edges_from_a_line_that_keeps_writing);
    RUN(a_heartbeat_not_trusted_parks_a_line_on_bus_7_at_once);
    return test_summary("rx_port_ppm");
}
