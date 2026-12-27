/**
 * @file
 * @brief The RX_CTL and RX_DATA pages (shared/outputs/rx_port.c) on a fake
 *         line: the way in and back, every refusal of OPEN, the command frame's
 *         SEQ rules, the bytes into records and blocks and out through RX_DATA
 *         with the acknowledgement that releases them, a block lost to a full
 *         queue, the stops (STOP, ABORT, a lost heartbeat, a stop edge) that
 *         park the line and hold the page until CLOSE, a port that does not
 *         take its pin back, and the limits of the registers.
 *
 * The page holds no ARM and no supply: a test pins that the bench arms while
 * the page holds a port, that the held port is the only one whose PWM is
 * blocked, and that the other wire pages' masks refuse OPEN.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "link_pages_control.h"
#include "link_pages_prog.h"
#include "link_pages_rx.h"
#include "rx_port.h"
#include "safety_gate.h"

#include "rx_port_rig.h"

/* ------------------------------------------------------------------ cases */

TEST_CASE(a_page_needs_every_hook_and_a_port)
{
    rx_port_t p;
    rx_port_hw_t x = hw();

    CHECK(!rx_port_init(NULL, &x));
    CHECK(!rx_port_init(&p, NULL));
    x.ports = 0u;
    CHECK(!rx_port_init(&p, &x));
    x.ports = (uint8_t)(LINK_PG_PORTS_MAX + 1u);
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.pin = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.take = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.give = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.reformat = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.listen = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.pull = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.now_us = NULL;
    CHECK(!rx_port_init(&p, &x));
    x = hw();
    x.err_ppm = NULL;
    CHECK(!rx_port_init(&p, &x));
    /* A page that did not init holds nothing and says free. */
    CHECK_EQ(rx_port_state(&p), LINK_RX_FREE);
    CHECK_EQ(rx_port_state(NULL), LINK_RX_FREE);
    CHECK_EQ(rx_port_pin_mask(NULL), 0u);
    CHECK(!rx_port_hold(NULL));
    rx_port_other(NULL, 1u);
    rx_port_step(NULL, true, false, 0u);
}

TEST_CASE(a_free_page_reads_free_with_nothing_held)
{
    fresh();
    CHECK_EQ(reg(LINK_RC_STATE), LINK_RX_FREE);
    CHECK_EQ(reg(LINK_RC_PORT), 0xFFu);
    CHECK_EQ(reg(LINK_RC_BUS), 0xFFu);
    CHECK_EQ(reg(LINK_RC_LINE), (uint16_t)(0xFF00u | LINK_RX_LINE_PARK));
    CHECK_EQ(reg(LINK_RC_FLAGS), 0u);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 0u);
    CHECK_EQ(rx_port_pin_mask(&g_p), 0u);
    CHECK(!rx_port_hold(&g_p));
    CHECK_EQ(g_p.hw.ports, PORTS);
}

TEST_CASE(open_takes_the_pin_opens_the_line_on_the_bus_and_listens)
{
    fresh();
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 2u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(h.last_port, 2u);
    CHECK_EQ(h.last_pin, 14u);
    CHECK_EQ(h.last_bus, (uint8_t)RXU_BUS_CRSF);
    CHECK(h.listen);
    CHECK_EQ(reg(LINK_RC_STATE), LINK_RX_RUN);
    CHECK_EQ(reg(LINK_RC_SEQ), 1u);
    CHECK_EQ(reg(LINK_RC_OP), LINK_RX_OP_OPEN);
    CHECK_EQ(result(), LINK_RX_RESULT_DONE);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(reg(LINK_RC_LINE), (uint16_t)((14u << 8) | LINK_RX_LINE_LISTEN));
    CHECK_EQ(reg(LINK_RC_PORT), 2u);
    CHECK_EQ(reg(LINK_RC_BUS), (uint16_t)RXU_BUS_CRSF);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 16u);
    /* The page holds the pin: bit 2, and no other. */
    CHECK_EQ(rx_port_pin_mask(&g_p), 1u << 2);
    CHECK(rx_port_hold(&g_p));
}

TEST_CASE(every_refusal_of_open_leaves_the_page_free_and_says_why)
{
    fresh();
    /* No such port: 4 of 4. */
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, PORTS, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_TARGET);
    /* No such bus: the first past the table. */
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_COUNT), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUS);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, 0xFFFFu), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUS);
    /* A port with no pin. */
    h.pin[1] = RX_PORT_NO_PIN;
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NO_PIN);
    /* Another page holds that port: the bit of port 3. */
    rx_port_other(&g_p, 1u << 3);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 3u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_HELD);
    /* The other ports are free then. */
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    /* Or any bit of the upper nibble: every port. */
    for (unsigned b = 4; b < 8u; ++b) {
        rx_port_other(&g_p, (uint8_t)(1u << b));
        CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
        CHECK_EQ(refusal(), LINK_RX_REF_HELD);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    }
    rx_port_other(&g_p, 0u);
    /* The heartbeat not trusted. */
    rx_port_step(&g_p, false, false, now_ms + 1u);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_UNSAFE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.takes, 1);                    /* only the one that went */
    CHECK_EQ(rx_port_pin_mask(&g_p), 0u);
}

TEST_CASE(a_second_open_is_refused_busy_whatever_the_port)
{
    fresh();
    open_sbus(0u);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, RXU_BUS_IBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUSY);
    CHECK_EQ(reg(LINK_RC_PORT), 0u);
    CHECK_EQ(reg(LINK_RC_BUS), (uint16_t)RXU_BUS_SBUS);
    CHECK_EQ(h.takes, 1);
    /* In STOPPED too: CLOSE first. */
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, RXU_BUS_IBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUSY);
}

TEST_CASE(a_line_that_gets_no_resources_gives_the_pin_back_and_ends_free)
{
    fresh();
    h.take_ok = false;
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(result(), LINK_RX_RESULT_NO_LINE);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(h.gives, 1);                    /* the port got the pin back */
    CHECK_EQ(rx_port_pin_mask(&g_p), 0u);
    CHECK(!h.listen);
    /* And again with the port not taking it back: held, NOT_BACK. */
    h.give_refused = true;
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 1u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_NOT_BACK);
    CHECK_EQ(result(), LINK_RX_RESULT_NOT_BACK);
    CHECK(rx_port_hold(&g_p));
}

TEST_CASE(close_gives_the_pin_back_and_a_free_page_refuses_it)
{
    fresh();
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NOT_OPEN);
    CHECK_EQ(h.gives, 0);
    open_sbus(3u);
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.gives, 1);
    CHECK(!h.listen);
    CHECK_EQ(result(), LINK_RX_RESULT_DONE);
    CHECK_EQ(rx_port_pin_mask(&g_p), 0u);
    CHECK_EQ(reg(LINK_RC_PORT), 0xFFu);
    CHECK(!rx_port_hold(&g_p));
    /* The port can be opened again, on another bus. */
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 3u, RXU_BUS_IBUS), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(h.takes, 2);
}

TEST_CASE(the_command_frame_and_its_sequence_number)
{
    uint16_t f[4] = { LINK_RX_OP_OPEN, 1u, 0u, RXU_BUS_SBUS };

    fresh();
    /* A SEQ that is not the last + 1. */
    f[1] = 5u;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), LINK_NACK_BAD_VALUE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    f[1] = 0u;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), LINK_NACK_BAD_VALUE);
    f[1] = 1u;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), 0u);
    CHECK_EQ(reg(LINK_RC_SEQ), 1u);
    CHECK_EQ(h.takes, 1);
    /* The same frame again: its answer was lost; nothing is done twice. */
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), 0u);
    CHECK_EQ(h.takes, 1);
    CHECK_EQ(reg(LINK_RC_SEQ), 1u);
    /* The wrap of the SEQ: 65535 then 0. */
    g_p.seq = 0xFFFFu;
    f[0] = LINK_RX_OP_STOP;
    f[1] = 0u;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), 0u);
    CHECK_EQ(reg(LINK_RC_SEQ), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    /* A command that is none, or past the list. */
    f[1] = 1u;
    f[0] = LINK_RX_OP_NONE;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), LINK_NACK_BAD_VALUE);
    f[0] = LINK_RX_OP_COUNT;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), LINK_NACK_BAD_VALUE);
    f[0] = 0xFFFFu;
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, f, now_ms), LINK_NACK_BAD_VALUE);
}

TEST_CASE(a_write_that_is_not_a_frame_or_an_acknowledgement_is_refused)
{
    const uint16_t f[5] = { LINK_RX_OP_OPEN, 1u, 0u, RXU_BUS_SBUS, 0u };

    fresh();
    CHECK_EQ(rx_port_write(&g_p, 0u, 3u, f, now_ms), LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_write(&g_p, 1u, 3u, f, now_ms), LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_write(&g_p, 0u, 5u, f, now_ms), LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_write(&g_p, 3u, 1u, f, now_ms), LINK_NACK_BAD_RANGE);
    /* The read-only registers. */
    CHECK_EQ(rx_port_write(&g_p, 5u, 1u, f, now_ms), LINK_NACK_READ_ONLY);
    CHECK_EQ(rx_port_write(&g_p, 4u, 2u, f, now_ms), LINK_NACK_READ_ONLY);
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_COUNT, 1u, f, now_ms),
             LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_write(&g_p, 0u, 0u, f, now_ms), LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_write(NULL, 0u, 4u, f, now_ms), LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_write(&g_p, 0u, 4u, NULL, now_ms), LINK_NACK_BAD_RANGE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    /* One acknowledgement is taken. */
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, f, now_ms), 0u);
}

TEST_CASE(bytes_become_records_blocks_and_the_block_the_page_shows)
{
    uint16_t regs[LINK_RD_COUNT];
    uint16_t seq1;
    uint16_t seq2;

    fresh();
    open_sbus(0u);
    /* Two bursts, 25 bytes each, 7ms apart. */
    for (unsigned b = 0; b < 2u; ++b) {
        for (unsigned i = 0; i < 25u; ++i) {
            ev_add(10000u + b * 7000u + i * 120u,
                   (uint8_t)(b ? 0x40u + i : i), 0u);
        }
    }
    /* The second burst's first byte closes the first; the second is open
     * 100us after its last byte, 480us from closing. */
    h.now_us = 10000u + 7000u + 24u * 120u + 100u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 50u);
    CHECK_EQ(reg(LINK_RC_BURSTS), 2u);
    CHECK_EQ(reg(LINK_RC_BLOCKS), 1u);
    seq1 = data(regs);
    CHECK_EQ(seq1, 1u);
    CHECK_EQ(reg(LINK_RC_FLAGS) & LINK_RC_F_READY, LINK_RC_F_READY);
    /* The block: a record of 6 + 25 bytes, then the end. */
    CHECK_EQ(blk(regs, 0u), 25u);                /* length */
    CHECK_EQ(blk(regs, 1u), 0u);                 /* flags */
    CHECK_EQ(regs[2], 10000u & 0xFFFFu);         /* the stamp */
    CHECK_EQ(blk(regs, 6u), 0u);                 /* the first byte */
    CHECK_EQ(blk(regs, 30u), 24u);               /* the last byte */
    CHECK_EQ(blk(regs, 31u), 0u);                /* the end of the block */
    h.now_us += 400u;
    rx_port_step(&g_p, true, false, ++now_ms);
    /* The second record stays open while the first block waits. */
    CHECK_EQ(reg(LINK_RC_BLOCKS), 1u);
    /* A read consumes nothing: the same block and the same SEQ again. */
    {
        uint16_t again[LINK_RD_COUNT];

        CHECK_EQ(data(again), 1u);
        CHECK(memcmp(regs, again, sizeof(regs)) == 0);
    }
    /* Part of the page: registers 3 to 5. */
    {
        uint16_t part[3];

        rx_port_data_read(&g_p, 3u, 3u, part);
        CHECK_EQ(part[0], regs[3]);
        CHECK_EQ(part[2], regs[5]);
    }
    /* The acknowledgement releases it and seals the second; the next read
     * shows it. */
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &seq1, now_ms), 0u);
    seq2 = data(regs);
    CHECK_EQ(seq2, 2u);
    CHECK_EQ(blk(regs, 6u), 0x40u);
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &seq2, now_ms), 0u);
    CHECK_EQ(data(regs), 0u);
    CHECK_EQ(reg(LINK_RC_FLAGS) & LINK_RC_F_READY, 0u);
    for (unsigned i = 1; i < LINK_RD_COUNT; ++i) {
        CHECK_EQ(regs[i], 0u);
    }
    /* The same acknowledgement again, late: counted, nothing else. */
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &seq2, now_ms), 0u);
    CHECK_EQ(reg(LINK_RC_STALE_ACKS), 1u);
}

TEST_CASE(a_block_waits_for_its_acknowledgement_and_a_lost_one_loses_nothing)
{
    uint16_t regs[LINK_RD_COUNT];
    uint16_t s;

    fresh();
    open_sbus(0u);
    /* Three bursts of one byte each, each closed in its own pass. */
    for (unsigned b = 0; b < 3u; ++b) {
        ev_add(1000u + b * 7000u, (uint8_t)(0xA0u + b), 0u);
        h.now_us = 1000u + b * 7000u + 1000u;
        rx_port_step(&g_p, true, false, ++now_ms);
    }
    /* The first pass sealed its record into the empty queue; the next two
     * share the block that stays open while the first waits. */
    CHECK_EQ(reg(LINK_RC_BLOCKS), 1u);
    for (unsigned b = 0; b < 2u; ++b) {
        s = data(regs);
        CHECK_EQ(s, b + 1u);
        CHECK_EQ(blk(regs, 6u), 0xA0u + b);
        /* The reply to the read, or the acknowledgement, was lost: the same
         * block reads again. */
        CHECK_EQ(data(regs), s);
        CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
        if (b == 1u) {
            break;
        }
        /* The acknowledgement sealed the open block: two records. */
        CHECK_EQ(reg(LINK_RC_BLOCKS), 2u);
        (void)data(regs);
        CHECK_EQ(blk(regs, RXU_REC_HEAD + 1u + 6u), 0xA2u);
    }
    CHECK_EQ(data(regs), 0u);
    /* An acknowledgement of a block that is not the front one releases
     * nothing. */
    ev_add(100000u, 0x11u, 0u);
    h.now_us = 101000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    s = 77u;
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
    CHECK_EQ(data(regs), 3u);
    CHECK_EQ(reg(LINK_RC_STALE_ACKS), 1u);
    CHECK_EQ(blk(regs, 6u), 0x11u);
}

TEST_CASE(a_full_queue_drops_whole_records_and_counts_them)
{
    uint16_t regs[LINK_RD_COUNT];
    uint16_t s;

    fresh();
    open_sbus(0u);
    /* RXU_BLOCK_RING + 2 bursts of 56 bytes, one per pass, the panel
     * reading none.  Each fills a block; the next seals it. */
    for (unsigned b = 0; b < RXU_BLOCK_RING + 2u; ++b) {
        for (unsigned i = 0; i < 56u; ++i) {
            ev_add(10000u * (b + 1u) + i, (uint8_t)b, 0u);
        }
        h.now_us = 10000u * (b + 1u) + 56u + 1000u;
        rx_port_step(&g_p, true, false, ++now_ms);
    }
    CHECK_EQ(reg(LINK_RC_BLOCKS), RXU_BLOCK_RING);
    CHECK_EQ(reg(LINK_RC_DROPPED), 1u);
    CHECK_EQ(reg(LINK_RC_BURSTS), RXU_BLOCK_RING + 2u);
    /* The page keeps the oldest RXU_BLOCK_RING, in order. */
    for (unsigned b = 0; b < RXU_BLOCK_RING; ++b) {
        s = data(regs);
        CHECK_EQ(s, b + 1u);
        CHECK_EQ(blk(regs, 6u), b);
        CHECK_EQ(blk(regs, 1u), 0u);
        CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
    }
    /* The record the queue held back goes first, then the next record that
     * is stored, which says records were lost before it. */
    ev_add(500000u, 0x55u, 0u);
    h.now_us = 501000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    s = data(regs);
    CHECK_EQ(blk(regs, 6u), RXU_BLOCK_RING);
    CHECK_EQ(blk(regs, 1u), 0u);
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
    s = data(regs);
    CHECK_EQ(blk(regs, 6u), 0x55u);
    CHECK_EQ(blk(regs, 1u), RXU_F_DROP);
}

TEST_CASE(a_loss_on_the_line_is_counted_and_marks_the_next_record)
{
    uint16_t regs[LINK_RD_COUNT];

    fresh();
    open_sbus(0u);
    ev_add(1000u, 0x01u, 0u);
    h.now_us = 1100u;
    rx_port_step(&g_p, true, false, ++now_ms);
    h.lost_next = true;                     /* the FIFO stalled */
    ev_add(1200u, 0x02u, 0u);
    ev_add(1300u, 0x03u, RXU_EV_LOST);      /* a ring lap */
    h.now_us = 2000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_LOST), 2u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 3u);
    CHECK_EQ(data(regs), 1u);
    CHECK_EQ(blk(regs, 1u), 0u);                         /* record 1 */
    CHECK_EQ(blk(regs, 7u + 1u), RXU_F_LOST);            /* record 2 */
    CHECK_EQ(blk(regs, 14u + 1u), RXU_F_LOST);           /* record 3 */
}

TEST_CASE(parity_and_framing_faults_are_counts_and_nothing_stops)
{
    fresh();
    open_sbus(0u);
    for (unsigned i = 0; i < 40u; ++i) {
        ev_add(1000u + i * 120u, (uint8_t)i,
               (uint8_t)((i % 2u) ? RXU_EV_PARITY : RXU_EV_FRAMING));
    }
    h.now_us = 1000u + 40u * 120u + 1000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_PARITY), 20u);
    CHECK_EQ(reg(LINK_RC_FRAMING), 20u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(h.listen);
}

TEST_CASE(a_step_takes_256_bytes_at_most_and_the_rest_the_next_time)
{
    fresh();
    open_sbus(0u);
    for (unsigned i = 0; i < 600u; ++i) {
        ev_add(1000u + i * 24u, (uint8_t)i, 0u);
    }
    h.now_us = 1000u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 256u);
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 512u);
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 600u);
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 600u);
}

TEST_CASE(stop_and_abort_park_the_line_and_hold_the_page_until_close)
{
    const link_rx_op_t ops[2] = { LINK_RX_OP_STOP, LINK_RX_OP_ABORT };

    for (unsigned k = 0; k < 2u; ++k) {
        uint16_t regs[LINK_RD_COUNT];

        fresh();
        open_sbus(1u);
        ev_add(1000u, 0x77u, 0u);
        h.now_us = 2000u;
        run(1u);
        CHECK_EQ(cmd(ops[k], 0u, 0u), 0u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
        CHECK(!h.listen);
        CHECK_EQ(reg(LINK_RC_FLAGS) & LINK_RC_F_STOPPED, LINK_RC_F_STOPPED);
        CHECK_EQ(reg(LINK_RC_LINE) & 0xFFu, LINK_RX_LINE_PARK);
        CHECK_EQ(result(), LINK_RX_RESULT_CUT);
        /* The pin stays the page's, and the page is still held. */
        CHECK_EQ(rx_port_pin_mask(&g_p), 1u << 1);
        CHECK(rx_port_hold(&g_p));
        CHECK_EQ(h.gives, 0);
        /* A byte that arrives is not taken; what was taken can be read. */
        ev_add(3000u, 0x78u, 0u);
        run(5u);
        CHECK_EQ(reg(LINK_RC_BYTES_LO), 1u);
        CHECK_EQ(data(regs), 1u);
        /* A second stop changes nothing. */
        CHECK_EQ(cmd(ops[k], 0u, 0u), 0u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
        /* CLOSE ends it; the counts and the blocks go with it. */
        CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
        CHECK_EQ(h.gives, 1);
        CHECK_EQ(reg(LINK_RC_BYTES_LO), 0u);
        CHECK_EQ(reg(LINK_RC_FLAGS), 0u);
        CHECK_EQ(data(regs), 0u);
    }
}

TEST_CASE(the_burst_under_way_at_a_stop_is_readable_until_close)
{
    const link_rx_op_t ops[2] = { LINK_RX_OP_STOP, LINK_RX_OP_ABORT };

    for (unsigned k = 0; k < 2u; ++k) {
        uint16_t regs[LINK_RD_COUNT];

        fresh();
        open_sbus(2u);
        h.now_us = 5000u;
        /* Three bytes up to this very moment: the idle gap has not closed
         * the burst, and the pass has not pulled them. */
        ev_add(4760u, 0x0Fu, 0u);
        ev_add(4880u, 0x11u, 0u);
        ev_add(5000u, 0x22u, 0u);
        CHECK_EQ(cmd(ops[k], 0u, 0u), 0u);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
        CHECK_EQ(reg(LINK_RC_BYTES_LO), 3u);
        CHECK_EQ(data(regs), 1u);
        CHECK_EQ(blk(regs, 0), 3u);        /* the record's length */
        CHECK_EQ(blk(regs, 6), 0x0Fu);
        CHECK_EQ(blk(regs, 8), 0x22u);
        CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
        CHECK_EQ(data(regs), 0u);
    }
    /* A safety stop and a stop edge as well. */
    for (unsigned k = 0; k < 2u; ++k) {
        uint16_t regs[LINK_RD_COUNT];

        fresh();
        open_sbus(2u);
        h.now_us = 5000u;
        ev_add(4880u, 0x33u, 0u);
        ev_add(5000u, 0x44u, 0u);
        rx_port_step(&g_p, k != 0u, k != 0u, ++now_ms);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
        CHECK_EQ(data(regs), 1u);
        CHECK_EQ(blk(regs, 0), 2u);
    }
}

TEST_CASE(a_stop_quiesces_the_line_before_its_last_pull_and_before_it_parks)
{
    const link_rx_op_t ops[2] = { LINK_RX_OP_STOP, LINK_RX_OP_ABORT };

    for (unsigned k = 0; k < 2u; ++k) {
        fresh();
        open_sbus(1u);
        run(3u);
        h.n_ops = 0u;
        h.ops[0] = '\0';
        CHECK_EQ(cmd(ops[k], 0u, 0u), 0u);
        CHECK_EQ(h.ops[0], 'Q');            /* nothing is pulled before it */
        CHECK_EQ(h.ops[h.n_ops - 1u], 'L'); /* the park is the last */
        CHECK(strchr(h.ops, 'P') != NULL);  /* the last pull in between */
        CHECK_EQ(h.quiesces, 1);
    }
    /* The safety stop and the stop edge take the same way. */
    for (unsigned k = 0; k < 2u; ++k) {
        fresh();
        open_sbus(1u);
        h.n_ops = 0u;
        h.ops[0] = '\0';
        rx_port_step(&g_p, k != 0u, k != 0u, ++now_ms);
        CHECK_EQ(h.ops[0], 'Q');
        CHECK_EQ(h.ops[h.n_ops - 1u], 'L');
    }
}

TEST_CASE(an_entry_that_did_not_arrive_in_the_quiesce_time_is_counted_lost)
{
    uint16_t regs[LINK_RD_COUNT];

    fresh();
    open_sbus(0u);
    h.now_us = 5000u;
    ev_add(4880u, 0x55u, 0u);
    ev_add(5000u, 0x66u, 0u);
    h.quiesce_fails = true;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    /* What did arrive is readable; the one that did not is counted. */
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 2u);
    CHECK_EQ(reg(LINK_RC_LOST), 1u);
    CHECK_EQ(data(regs), 1u);
    CHECK_EQ(blk(regs, 0), 2u);
    CHECK_EQ(blk(regs, 6), 0x55u);
}

TEST_CASE(more_than_the_pull_budget_waiting_at_a_stop_is_all_taken)
{
    fresh();
    open_sbus(0u);
    for (unsigned i = 0u; i < 257u; ++i) {
        ev_add(1000u + i * 120u, (uint8_t)i, 0u);
    }
    h.now_us = 1000u + 257u * 120u;
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 257u);
    CHECK_EQ(h.rd, h.n_ev);
}

TEST_CASE(a_record_held_back_by_a_full_queue_is_sealed_by_an_ack_while_parked)
{
    uint16_t regs[LINK_RD_COUNT];
    uint16_t s;

    fresh();
    open_sbus(0u);
    /* RXU_BLOCK_RING + 1 bursts of 56 bytes, one per pass: RXU_BLOCK_RING
     * fill the queue, the last waits in the block being filled. */
    for (unsigned b = 0; b < RXU_BLOCK_RING + 1u; ++b) {
        for (unsigned i = 0; i < 56u; ++i) {
            ev_add(10000u * (b + 1u) + i, (uint8_t)(0x10u + b), 0u);
        }
        h.now_us = 10000u * (b + 1u) + 56u + 1000u;
        rx_port_step(&g_p, true, false, ++now_ms);
    }
    CHECK_EQ(reg(LINK_RC_BLOCKS), RXU_BLOCK_RING);
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    /* The first ack made room and sealed the last; no pass ran in STOPPED. */
    for (unsigned b = 0; b < RXU_BLOCK_RING + 1u; ++b) {
        s = data(regs);
        CHECK(s != 0u);
        CHECK_EQ(blk(regs, 0u), 56u);
        CHECK_EQ(blk(regs, 6u), 0x10u + b);
        CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
    }
    CHECK_EQ(reg(LINK_RC_DROPPED), 0u);
    CHECK_EQ(data(regs), 0u);
}

TEST_CASE(a_record_held_open_behind_a_waiting_block_is_sealed_by_an_ack_while_parked)
{
    uint16_t regs[LINK_RD_COUNT];
    uint16_t s;

    fresh();
    open_sbus(0u);
    /* Two one-byte bursts in two passes: the first sealed, the second open. */
    for (unsigned b = 0; b < 2u; ++b) {
        ev_add(10000u * (b + 1u), (uint8_t)(0x10u + b), 0u);
        h.now_us = 10000u * (b + 1u) + 1000u;
        rx_port_step(&g_p, true, false, ++now_ms);
    }
    CHECK_EQ(reg(LINK_RC_BLOCKS), 1u);
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    s = data(regs);
    CHECK_EQ(blk(regs, 6u), 0x10u);
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
    s = data(regs);
    CHECK(s != 0u);
    CHECK_EQ(blk(regs, 0u), 1u);
    CHECK_EQ(blk(regs, 6u), 0x11u);
    CHECK_EQ(rx_port_write(&g_p, (uint8_t)LINK_RC_W_ACK, 1u, &s, now_ms), 0u);
    CHECK_EQ(data(regs), 0u);
}

TEST_CASE(the_held_port_keeps_its_pin_and_function_until_close)
{
    fresh();
    /* Free: no write is refused. */
    CHECK(!rx_port_rebind_refused(&g_p, 1u, 13u, RX_PORT_NO_PIN, 1u, 1u));
    open_sbus(1u);
    /* The held port: a pin removed, moved, or its function changed. */
    CHECK(rx_port_rebind_refused(&g_p, 1u, 13u, RX_PORT_NO_PIN, 1u, 1u));
    CHECK(rx_port_rebind_refused(&g_p, 1u, 13u, 14u, 1u, 1u));
    CHECK(rx_port_rebind_refused(&g_p, 1u, 13u, 13u, 1u, 2u));
    /* The same pin and function: nothing moved. */
    CHECK(!rx_port_rebind_refused(&g_p, 1u, 13u, 13u, 1u, 1u));
    /* Another port changes as before. */
    CHECK(!rx_port_rebind_refused(&g_p, 0u, 0u, RX_PORT_NO_PIN, 1u, 1u));
    CHECK(!rx_port_rebind_refused(&g_p, 2u, 14u, 15u, 1u, 2u));
    CHECK(!rx_port_rebind_refused(&g_p, 200u, 14u, 15u, 1u, 2u));
    CHECK(!rx_port_rebind_refused(NULL, 1u, 13u, 14u, 1u, 1u));
    /* Parked or closed: the pin is the page's until CLOSE only. */
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK(rx_port_rebind_refused(&g_p, 1u, 13u, 14u, 1u, 1u));
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK(!rx_port_rebind_refused(&g_p, 1u, 13u, 14u, 1u, 1u));
}

TEST_CASE(a_spent_pull_budget_is_no_idle_gap)
{
    uint16_t regs[LINK_RD_COUNT];

    fresh();
    open_sbus(0u);
    /* 300 bytes 120us apart, all waiting, and the wall clock far past the
     * 256th: the burst is one. */
    for (unsigned i = 0; i < 300u; ++i) {
        ev_add(100u + i * 120u, (uint8_t)i, 0u);
    }
    h.now_us = 50000u;
    pass(1u, true, false);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), (uint16_t)RX_PORT_PULL_MAX);
    CHECK_EQ(reg(LINK_RC_BURSTS), 1u);
    pass(1u, true, false);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 300u);
    CHECK_EQ(reg(LINK_RC_BURSTS), 1u);
    /* The records after the first continue it: none is a new burst. */
    CHECK_EQ(data(regs), 1u);
    CHECK_EQ(blk(regs, 0), RXU_REC_DATA_MAX);
    CHECK_EQ(blk(regs, 1) & RXU_F_CONT, 0u);
}

TEST_CASE(a_stop_with_the_page_free_does_nothing)
{
    fresh();
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(cmd(LINK_RX_OP_ABORT, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.parks, 0);
    CHECK_EQ(reg(LINK_RC_FLAGS), 0u);
}

TEST_CASE(a_lost_heartbeat_or_a_stop_edge_parks_the_line_at_once)
{
    fresh();
    open_sbus(0u);
    pass(1u, false, false);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(!h.listen);
    /* The heartbeat back: nothing starts again. */
    run(5u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(!h.listen);
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    /* A stop edge. */
    open_sbus(0u);
    pass(1u, true, true);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(!h.listen);
    CHECK_EQ(result(), LINK_RX_RESULT_CUT);
    /* And OPEN is refused unsafe while the heartbeat is lost. */
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    pass(1u, false, false);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_UNSAFE);
}

TEST_CASE(a_port_that_does_not_take_the_pin_back_keeps_the_page_until_it_does)
{
    fresh();
    open_sbus(2u);
    h.give_refused = true;
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_NOT_BACK);
    CHECK_EQ(result(), LINK_RX_RESULT_NOT_BACK);
    CHECK(rx_port_hold(&g_p));
    CHECK_EQ(reg(LINK_RC_FLAGS) & LINK_RC_F_STOPPED, LINK_RC_F_STOPPED);
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 0u);
    /* A step does nothing to it. */
    run(10u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_NOT_BACK);
    /* OPEN is refused: busy. */
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 2u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUSY);
    /* CLOSE tries again. */
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_NOT_BACK);
    h.give_refused = false;
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(rx_port_pin_mask(&g_p), 0u);
    CHECK_EQ(result(), LINK_RX_RESULT_DONE);
    CHECK_EQ(h.gives, 3);
}

TEST_CASE(the_registers_at_their_limits)
{
    fresh();
    open_sbus(0u);
    /* ms in the state stops at 65535. */
    run(1u);
    CHECK_EQ(reg(LINK_RC_T_MS), 1u);
    now_ms += 70000u;
    rx_port_step(&g_p, true, false, now_ms);
    CHECK_EQ(reg(LINK_RC_T_MS), 0xFFFFu);
    /* A count past 65535 stops; the bytes are a 32-bit pair. */
    g_p.blocks.sealed = 70000u;
    g_p.blocks.dropped = 65535u;
    g_p.blocks.stale_acks = 65536u;
    g_p.burst.bytes = 0x00012345u;
    g_p.burst.bursts = 0xFFFFFFFFu;
    CHECK_EQ(reg(LINK_RC_BLOCKS), 0xFFFFu);
    CHECK_EQ(reg(LINK_RC_DROPPED), 0xFFFFu);
    CHECK_EQ(reg(LINK_RC_STALE_ACKS), 0xFFFFu);
    CHECK_EQ(reg(LINK_RC_BURSTS), 0xFFFFu);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 0x2345u);
    CHECK_EQ(reg(LINK_RC_BYTES_HI), 0x0001u);
    h.ppm = 70000u;
    CHECK_EQ(reg(LINK_RC_ERR_PPM), 0xFFFFu);
    /* A read past the page leaves the output alone. */
    {
        uint16_t out[2] = { 0x1111u, 0x2222u };

        rx_port_read(&g_p, (uint8_t)(LINK_RC_COUNT - 1u), 2u, out);
        CHECK_EQ(out[0], 0x1111u);
        rx_port_read(NULL, 0u, 1u, out);
        rx_port_read(&g_p, 0u, 1u, NULL);
        rx_port_data_read(&g_p, (uint8_t)(LINK_RD_COUNT - 1u), 2u, out);
        CHECK_EQ(out[0], 0x1111u);
        rx_port_data_read(NULL, 0u, 1u, out);
        rx_port_data_read(&g_p, 0u, 1u, NULL);
    }
}

TEST_CASE(the_other_pages_masks_refuse_open_as_ports_exclusive_builds_them)
{
    /* KST or HITEC holds a port, ESC_WIRE, YGE_PROG, an update: each every
     * port; the rail's refusal one port. */
    CHECK_EQ(rx_port_others(0x01u, false, false, false, 0u), RX_PORT_OTHER_SERVO);
    CHECK_EQ(rx_port_others(0u, true, false, false, 0u), RX_PORT_OTHER_ESC);
    CHECK_EQ(rx_port_others(0u, false, true, false, 0u), RX_PORT_OTHER_YGE);
    CHECK_EQ(rx_port_others(0u, false, false, true, 0u), RX_PORT_OTHER_UPDATE);
    CHECK_EQ(rx_port_others(0u, false, false, false, 0x05u), 0x05u);
    /* A rail mask never reaches the upper nibble. */
    CHECK_EQ(rx_port_others(0u, false, false, false, 0xF5u), 0x05u);
    CHECK_EQ(rx_port_others(0x0Fu, true, true, true, 0x01u),
             (uint8_t)(RX_PORT_OTHER_ALL | 0x01u));
    CHECK_EQ(rx_port_others(0u, false, false, false, 0u), 0u);
    {
        const uint8_t want[4] = { RX_PORT_OTHER_SERVO, RX_PORT_OTHER_ESC,
                                  RX_PORT_OTHER_YGE, RX_PORT_OTHER_UPDATE };

        for (unsigned k = 0; k < 4u; ++k) {
            fresh();
            rx_port_other(&g_p, want[k]);
            for (unsigned port = 0; port < PORTS; ++port) {
                CHECK_EQ(cmd(LINK_RX_OP_OPEN, port, RXU_BUS_SBUS), 0u);
                CHECK_EQ(refusal(), LINK_RX_REF_HELD);
            }
            CHECK_EQ(h.takes, 0);
        }
    }
}

TEST_CASE(the_page_holds_no_arm_and_blocks_only_its_own_port)
{
    /* The glue's pulse rule: the ports whose pulse renders while the bank
     * drives are those the PROG page has in PWM, bound, and not held by a
     * wire driver (ports_pulsing(), ports_wire()). */
    const uint8_t pwm = 0x0Fu;
    const uint8_t bound = 0x0Fu;

    fresh();
    CHECK_EQ((uint8_t)(pwm & bound & ~rx_port_pin_mask(&g_p)), 0x0Fu);
    open_sbus(1u);
    CHECK_EQ((uint8_t)(pwm & bound & ~rx_port_pin_mask(&g_p)), 0x0Du);
    /* The bank arms: the gate's ARM is not held down, and the update does
     * not hold it either.  There is no quiet mask of this page. */
    CHECK(safety_gate_arm_now(true, 0u, false));
    /* A CONTROL frame with a non-zero ARM is taken: the hold that refuses it
     * is the quiet mask, which is 0 for this page. */
    {
        const uint16_t arm = 1u;

        CHECK(!safety_gate_hold_refuses_arm(false, LINK_CT_ARM, 1u, &arm));
    }
    /* The page's stop does not wait for a disarm either: it parks on the
     * stop edge only. */
    pass(3u, true, false);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    /* Closed, the port's pulse is its own again. */
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ((uint8_t)(pwm & bound & ~rx_port_pin_mask(&g_p)), 0x0Fu);
}

TEST_CASE(a_burst_that_goes_quiet_closes_on_the_timer_and_not_on_a_byte)
{
    uint16_t regs[LINK_RD_COUNT];

    fresh();
    open_sbus(0u);
    ev_add(5000u, 0x0Fu, 0u);
    h.now_us = 5000u + 479u;                    /* 4 characters of 120us less 1 */
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(data(regs), 0u);
    h.now_us = 5000u + 480u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(data(regs), 1u);
    /* The gap is the bus's: 4 characters of 10 bits at 416666 baud. */
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(cmd(LINK_RX_OP_OPEN, 0u, RXU_BUS_CRSF), 0u);
    ev_add(9000u, 0x0Fu, 0u);
    h.now_us = 9000u + 99u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(data(regs), 0u);
    h.now_us = 9000u + 100u;
    rx_port_step(&g_p, true, false, ++now_ms);
    CHECK_EQ(data(regs), 1u);
}

TEST_CASE(reformat_changes_the_held_lines_bus_and_never_gives_the_pin_back)
{
    uint16_t regs[LINK_RD_COUNT];

    fresh();
    open_sbus(1u);
    ev_add(1000u, 0x0Fu, 0u);
    h.now_us = 2000u;
    run(1u);
    CHECK(reg(LINK_RC_BYTES_LO) != 0u);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 1u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(reg(LINK_RC_BUS), RXU_BUS_CRSF);
    CHECK_EQ(reg(LINK_RC_PORT), 1u);
    CHECK_EQ(reg(LINK_RC_OP), LINK_RX_OP_REFORMAT);
    CHECK_EQ(result(), LINK_RX_RESULT_DONE);
    CHECK_EQ(h.reforms, 1);
    CHECK_EQ(h.last_bus, RXU_BUS_CRSF);
    CHECK_EQ(h.gives, 0);                   /* the port got no pin back */
    CHECK_EQ(h.takes, 1);
    CHECK(rx_port_hold(&g_p));
    CHECK(rx_port_pin_mask(&g_p) != 0u);
    CHECK(h.listen);
    CHECK_EQ(reg(LINK_RC_BYTES_LO), 0u);    /* the counters start again */
    CHECK_EQ(data(regs), 0u);
    /* Every bus, one after the other, and back: the pin stays the page's. */
    for (unsigned b = 0u; b < RXU_BUS_COUNT; ++b) {
        CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 1u, b), 0u);
        CHECK_EQ(refusal(), LINK_RX_REF_NONE);
        CHECK_EQ(reg(LINK_RC_BUS), b);
        CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    }
    CHECK_EQ(h.gives, 0);
    CHECK_EQ(h.reforms, 1 + (int)RXU_BUS_COUNT);
}

TEST_CASE(reformat_of_a_stopped_page_listens_again_on_the_new_bus)
{
    fresh();
    open_sbus(2u);
    CHECK_EQ(cmd(LINK_RX_OP_STOP, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK(!h.listen);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 2u, RXU_BUS_SUMD), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK(h.listen);
    CHECK_EQ(reg(LINK_RC_FLAGS) & LINK_RC_F_STOPPED, 0u);
    CHECK_EQ(reg(LINK_RC_BUS), RXU_BUS_SUMD);
    CHECK_EQ(h.gives, 0);
}

TEST_CASE(every_refusal_of_reformat_leaves_the_page_as_it_was_and_says_why)
{
    fresh();
    /* A free page has nothing to reformat. */
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 0u, RXU_BUS_SBUS), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NOT_OPEN);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.reforms, 0);
    open_sbus(1u);
    /* Another port than the one held. */
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 2u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_TARGET);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 0xFFFFu, RXU_BUS_CRSF), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_TARGET);
    /* The first bus past the table and the largest. */
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 1u, RXU_BUS_COUNT), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUS);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 1u, 0xFFFFu), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUS);
    CHECK_EQ(reg(LINK_RC_BUS), RXU_BUS_SBUS);
    CHECK_EQ(h.reforms, 0);
    /* The heartbeat not trusted. */
    rx_port_step(&g_p, false, false, ++now_ms);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 1u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_UNSAFE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(reg(LINK_RC_BUS), RXU_BUS_SBUS);
    CHECK_EQ(h.reforms, 0);
    /* A page that did not get its pin back is busy. */
    rx_port_step(&g_p, true, false, ++now_ms);
    h.give_refused = true;
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_NOT_BACK);
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 1u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_BUSY);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_NOT_BACK);
    CHECK_EQ(h.reforms, 0);
}

TEST_CASE(a_reformat_that_gets_no_line_parks_the_page_and_keeps_the_pin)
{
    fresh();
    open_sbus(3u);
    h.reform_fails = true;
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 3u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(refusal(), LINK_RX_REF_NONE);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_STOPPED);
    CHECK_EQ(result(), LINK_RX_RESULT_NO_LINE);
    CHECK_EQ(h.gives, 0);                   /* still the page's */
    CHECK(rx_port_hold(&g_p));
    CHECK(!h.listen);
    /* A reformat that gets a line again, then CLOSE, ends free. */
    h.reform_fails = false;
    CHECK_EQ(cmd(LINK_RX_OP_REFORMAT, 3u, RXU_BUS_CRSF), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_RUN);
    CHECK_EQ(cmd(LINK_RX_OP_CLOSE, 0u, 0u), 0u);
    CHECK_EQ(rx_port_state(&g_p), LINK_RX_FREE);
    CHECK_EQ(h.gives, 1);
}

int main(void)
{
    RUN(a_page_needs_every_hook_and_a_port);
    RUN(a_free_page_reads_free_with_nothing_held);
    RUN(open_takes_the_pin_opens_the_line_on_the_bus_and_listens);
    RUN(every_refusal_of_open_leaves_the_page_free_and_says_why);
    RUN(a_second_open_is_refused_busy_whatever_the_port);
    RUN(a_line_that_gets_no_resources_gives_the_pin_back_and_ends_free);
    RUN(close_gives_the_pin_back_and_a_free_page_refuses_it);
    RUN(the_command_frame_and_its_sequence_number);
    RUN(a_write_that_is_not_a_frame_or_an_acknowledgement_is_refused);
    RUN(bytes_become_records_blocks_and_the_block_the_page_shows);
    RUN(a_block_waits_for_its_acknowledgement_and_a_lost_one_loses_nothing);
    RUN(a_full_queue_drops_whole_records_and_counts_them);
    RUN(a_loss_on_the_line_is_counted_and_marks_the_next_record);
    RUN(parity_and_framing_faults_are_counts_and_nothing_stops);
    RUN(a_step_takes_256_bytes_at_most_and_the_rest_the_next_time);
    RUN(stop_and_abort_park_the_line_and_hold_the_page_until_close);
    RUN(the_burst_under_way_at_a_stop_is_readable_until_close);
    RUN(a_stop_quiesces_the_line_before_its_last_pull_and_before_it_parks);
    RUN(an_entry_that_did_not_arrive_in_the_quiesce_time_is_counted_lost);
    RUN(more_than_the_pull_budget_waiting_at_a_stop_is_all_taken);
    RUN(a_record_held_back_by_a_full_queue_is_sealed_by_an_ack_while_parked);
    RUN(a_record_held_open_behind_a_waiting_block_is_sealed_by_an_ack_while_parked);
    RUN(the_held_port_keeps_its_pin_and_function_until_close);
    RUN(a_spent_pull_budget_is_no_idle_gap);
    RUN(a_stop_with_the_page_free_does_nothing);
    RUN(a_lost_heartbeat_or_a_stop_edge_parks_the_line_at_once);
    RUN(a_port_that_does_not_take_the_pin_back_keeps_the_page_until_it_does);
    RUN(the_registers_at_their_limits);
    RUN(the_other_pages_masks_refuse_open_as_ports_exclusive_builds_them);
    RUN(the_page_holds_no_arm_and_blocks_only_its_own_port);
    RUN(a_burst_that_goes_quiet_closes_on_the_timer_and_not_on_a_byte);
    RUN(reformat_changes_the_held_lines_bus_and_never_gives_the_pin_back);
    RUN(reformat_of_a_stopped_page_listens_again_on_the_new_bus);
    RUN(every_refusal_of_reformat_leaves_the_page_as_it_was_and_says_why);
    RUN(a_reformat_that_gets_no_line_parks_the_page_and_keeps_the_pin);
    return test_summary("rx_port");
}
