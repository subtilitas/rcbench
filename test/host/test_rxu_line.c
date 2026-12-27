/**
 * @file
 * @brief The receiver line's RP2350 driver (protocols/rxuart/rp2350/rxu_line.c)
 *         against a fake of the pico-sdk calls it makes (fake_pico_rxu/): what
 *         it leaves on the pad.
 *
 * Under test: the pin is an input after the open even when an earlier use of
 * the same pin on the same PIO block (a PPM or DShot output) left the PIO's
 * output-enable latch set; the S.BUS input is inverted and pulled down, the
 * other buses pulled up; the resources are claimed at the open and given back
 * at the close.
 *
 * The PPM bus: the 5-word program loaded and started at its public label at
 * divider 1 with an IN count of 1 and Y all ones, on the open and after every
 * stop; the pad pulled up and not inverted; edges read as 2 bytes each; a
 * stalled FIFO and a lap on that bus; the stop's wait of 20us.
 *
 * Not tested here: the chip.  test_rxu_pio runs the programs.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"


#define PIN 13u

#include "fake_pico_rxu/rxu_fake_impl.h"

/* ----------------------------------------------------------------- tests */

static rxu_rings_t g_rings;
static rxu_line_t g_line;

static void fresh(void)
{
    memset(&fk, 0, sizeof(fk));
    memset(&g_pio, 0, sizeof(g_pio));
    rxu_line_init(&g_line);
}

TEST_CASE(a_pin_a_ppm_or_dshot_output_used_is_an_input_after_the_open)
{
    fresh();
    /* The earlier driver's teardown left the pad on SIO as an input and the
     * PIO's output enable set. */
    fk.oe[PIN] = true;
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS),
             RXU_LINE_OK);
    CHECK(fk.pio_func[PIN]);
    CHECK(!fk.oe[PIN]);
    CHECK(!pad_driven(PIN));
}

TEST_CASE(a_clean_pin_stays_an_input_too)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_CRSF),
             RXU_LINE_OK);
    CHECK(!pad_driven(PIN));
    rxu_line_listen(&g_line);
    CHECK(!pad_driven(PIN));
}

TEST_CASE(sbus_is_inverted_with_a_pull_down_and_the_others_have_a_pull_up)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS),
             RXU_LINE_OK);
    rxu_line_listen(&g_line);
    CHECK(fk.inover_invert[PIN]);
    CHECK(fk.pull_down[PIN] && !fk.pull_up[PIN]);
    CHECK(fk.input_en[PIN]);
    rxu_line_close(&g_line);
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_IBUS),
             RXU_LINE_OK);
    rxu_line_listen(&g_line);
    CHECK(!fk.inover_invert[PIN]);
    CHECK(fk.pull_up[PIN] && !fk.pull_down[PIN]);
}

TEST_CASE(a_park_releases_the_input_and_a_close_gives_everything_back)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS),
             RXU_LINE_OK);
    rxu_line_listen(&g_line);
    CHECK_EQ(fk.sm_claimed, 1);
    CHECK_EQ(fk.dma_claimed, 2);
    rxu_line_park(&g_line);
    CHECK(!fk.input_en[PIN]);
    CHECK(fk.pull_down[PIN]);
    rxu_line_close(&g_line);
    CHECK_EQ(fk.sm_claimed, 0);
    CHECK_EQ(fk.dma_claimed, 0);
    CHECK(!fk.pio_func[PIN]);
    CHECK(!pad_driven(PIN));
}

TEST_CASE(a_bad_pin_ring_or_bus_opens_nothing)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, NUM_BANK0_GPIOS, 0u),
             RXU_LINE_ERR_ARG);
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, 99u), RXU_LINE_ERR_BUS);
    CHECK_EQ(fk.sm_claimed, 0);
}

static uint32_t word9(uint8_t b)
{
    unsigned ones = 0u;

    for (unsigned i = 0u; i < 8u; ++i) {
        ones += (b >> i) & 1u;
    }
    return ((uint32_t)b << RXU_W_DATA_SHIFT_9) | ((ones & 1u) << RXU_W_PARITY_BIT)
           | (1u << RXU_W_STOP_BIT);
}

TEST_CASE(a_lap_with_no_byte_after_it_is_reported_lost_on_that_read)
{
    static rxu_ev_t ev[64];
    bool lost = false;

    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS), RXU_LINE_OK);
    rxu_line_listen(&g_line);
    g_pio.fdebug = 0u;      /* the write of 1 clears the stall bit on a chip */
    /* The line writes every entry of the ring while nobody reads. */
    for (unsigned i = 0u; i < RXU_RING_ENTRIES; ++i) {
        rxu_fake_write(&g_rings, word9((uint8_t)i), 100u + i);
    }
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 0u);
    CHECK(lost);
    /* Reported once. */
    lost = true;
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 0u);
    CHECK(!lost);
    /* A byte after it carries no second loss. */
    rxu_fake_write(&g_rings, word9(0x42u), 99999u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 1u);
    CHECK_EQ(ev[0].byte, 0x42u);
    CHECK_EQ(ev[0].flags, 0u);
    CHECK(!lost);
}

TEST_CASE(a_lap_found_with_bytes_marks_the_first_byte_and_reports_no_extra_loss)
{
    static rxu_ev_t ev[64];
    bool lost = false;

    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS), RXU_LINE_OK);
    rxu_line_listen(&g_line);
    g_pio.fdebug = 0u;
    for (unsigned i = 0u; i < RXU_RING_ENTRIES; ++i) {
        rxu_fake_write(&g_rings, word9((uint8_t)i), 100u + i);
    }
    (void)rxu_line_take(&g_line, ev, 64u, &lost);
    /* Two bytes after the lap were written before the next read. */
    rxu_fake_write(&g_rings, word9(0x01u), 50000u);
    rxu_fake_write(&g_rings, word9(0x02u), 50120u);
    lost = false;
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 2u);
    CHECK(!lost);
}

TEST_CASE(a_stalled_fifo_gives_up_what_waits_and_reports_the_loss_once)
{
    static rxu_ev_t ev[64];
    bool lost = false;

    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS), RXU_LINE_OK);
    rxu_line_listen(&g_line);
    g_pio.fdebug = 0u;
    for (unsigned i = 0u; i < 5u; ++i) {
        rxu_fake_write(&g_rings, word9((uint8_t)i), 100u + 120u * i);
    }
    /* The state machine stalled: a character is missing among these. */
    g_pio.fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + g_line.sm);
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 0u);
    CHECK(lost);
    CHECK_EQ(g_line.overruns, 1u);
    CHECK_EQ(g_line.ring.lost_entries, 5u);
    g_pio.fdebug = 0u;
    lost = true;
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 0u);
    CHECK(!lost);
    rxu_fake_write(&g_rings, word9(0x42u), 5000u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 64u, &lost), 1u);
    CHECK_EQ(ev[0].byte, 0x42u);
    CHECK(!lost);
}

/* A listening S.BUS line and the stamps of the characters, 120us apart. */
static void listen_sbus(void)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_SBUS), RXU_LINE_OK);
    rxu_line_listen(&g_line);
    g_pio.fdebug = 0u;
}

TEST_CASE(characters_still_in_the_fifo_at_the_stop_are_read_not_lost)
{
    static rxu_ev_t ev[16];
    bool lost = false;

    listen_sbus();
    /* The state machine pushed 3 characters, the channels have moved none. */
    for (unsigned i = 0u; i < 3u; ++i) {
        rxu_fake_char(word9((uint8_t)(0x10u + i)), 1000u + 120u * i);
    }
    CHECK_EQ(fk.fifo_n, 3u);
    CHECK(rxu_line_quiesce(&g_line));
    CHECK_EQ(fk.fifo_n, 0u);
    CHECK(!fk.dma_run);                 /* the channels are aborted after */
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 3u);
    CHECK(!lost);
    CHECK_EQ(ev[0].byte, 0x10u);
    CHECK_EQ(ev[2].byte, 0x12u);
    CHECK_EQ(ev[2].stamp_us, 1240u);
}

TEST_CASE(a_word_written_without_its_stamp_is_paired_before_the_abort)
{
    static rxu_ev_t ev[16];
    bool lost = false;

    listen_sbus();
    rxu_fake_write(&g_rings, word9(0x01u), 500u);
    rxu_fake_char(word9(0x02u), 620u);
    rxu_fake_step();                    /* the word landed, its stamp has not */
    CHECK(fk.stamp_pending);
    CHECK(fk.whead != fk.head);
    CHECK(rxu_line_quiesce(&g_line));
    CHECK_EQ(fk.whead, fk.head);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 2u);
    CHECK_EQ(ev[1].byte, 0x02u);
    CHECK_EQ(ev[1].stamp_us, 620u);
    CHECK(!lost);
}

TEST_CASE(an_entry_that_never_arrives_ends_the_wait_in_two_character_times)
{
    static rxu_ev_t ev[16];
    bool lost = false;
    uint32_t t0;

    listen_sbus();
    t0 = fk.now_us;
    rxu_fake_write(&g_rings, word9(0x07u), 300u);
    rxu_fake_char(word9(0x08u), 420u);
    fk.stuck = true;                    /* the channels move nothing */
    CHECK(!rxu_line_quiesce(&g_line));
    /* 2 x 120us on S.BUS, and the 1us steps of the two checks. */
    CHECK(fk.now_us - t0 <= 242u);
    CHECK(!fk.dma_run);
    /* The entry written before is readable; the one in the FIFO is not. */
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 1u);
    CHECK_EQ(ev[0].byte, 0x07u);
    /* The same with a word written and no stamp. */
    listen_sbus();
    fk.stuck = false;
    rxu_fake_char(word9(0x09u), 700u);
    rxu_fake_step();
    fk.stuck = true;
    CHECK(!rxu_line_quiesce(&g_line));
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 0u);
}

TEST_CASE(no_character_starts_after_the_state_machine_is_disabled)
{
    listen_sbus();
    CHECK(fk.sm_on);
    CHECK(rxu_line_quiesce(&g_line));
    CHECK(!fk.sm_on);
    rxu_fake_char(word9(0x33u), 900u);   /* still on the wire: missed */
    CHECK_EQ(fk.fifo_n, 0u);
    CHECK_EQ(fk.shifted_away, 1u);
    /* A line that does not listen is left alone. */
    rxu_line_park(&g_line);
    CHECK(rxu_line_quiesce(&g_line));
}

/* ------------------------------------------------------------ the PPM bus */

TEST_CASE(the_ppm_bus_runs_its_5_word_program_from_its_public_label_at_divider_1)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_PPM), RXU_LINE_OK);
    CHECK(fk.program == &rxu_ppm_program);
    /* The program loaded at offset 4; the loop's first instruction is 3 on. */
    CHECK_EQ(fk.init_pc, 4u + rxu_ppm_offset_sample);
    CHECK_EQ(g_line.entry, rxu_ppm_offset_sample);
    CHECK_EQ(fk.init_in_count, 1u);
    CHECK_EQ(fk.init_div_int, 1u);
    CHECK_EQ(g_line.clock.div256, 256u);
    /* Y is all ones, so the first sample is pushed. */
    CHECK_EQ(fk.mov_not_y, 1u);
    rxu_line_listen(&g_line);
    /* The pad is not inverted and has the pull-up. */
    CHECK(!fk.inover_invert[PIN]);
    CHECK(fk.pull_up[PIN] && !fk.pull_down[PIN]);
    CHECK(fk.input_en[PIN]);
    CHECK(!pad_driven(PIN));
    CHECK_EQ(fk.mov_not_y, 2u);
    CHECK_EQ(fk.last_jmp, 4u + rxu_ppm_offset_sample);
    CHECK_EQ(fk.sm_claimed, 1);
    CHECK_EQ(fk.dma_claimed, 2);
    /* A park puts the machine back at the loop, with Y all ones again. */
    rxu_line_park(&g_line);
    CHECK_EQ(fk.mov_not_y, 3u);
    CHECK_EQ(fk.last_jmp, 4u + rxu_ppm_offset_sample);
    CHECK(!fk.input_en[PIN]);
    rxu_line_close(&g_line);
    CHECK_EQ(fk.sm_claimed, 0);
    CHECK_EQ(fk.dma_claimed, 0);
    /* A UART bus starts at its first instruction, with no Y set. */
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_IBUS), RXU_LINE_OK);
    CHECK_EQ(fk.init_pc, 4u);
    CHECK_EQ(fk.mov_not_y, 0u);
    CHECK_EQ(fk.init_in_count, 0u);
}

/* A listening PPM line. */
static void listen_ppm(void)
{
    fresh();
    CHECK_EQ(rxu_line_open(&g_line, &g_rings, PIN, RXU_BUS_PPM), RXU_LINE_OK);
    rxu_line_listen(&g_line);
    g_pio.fdebug = 0u;
}

TEST_CASE(edges_come_out_as_two_bytes_each_with_the_first_edge_at_the_largest_interval)
{
    static rxu_ev_t ev[16];
    bool lost = true;

    listen_ppm();
    rxu_fake_write(&g_rings, 1u, 5000u);        /* the level at the start */
    rxu_fake_write(&g_rings, 0u, 5300u);
    rxu_fake_write(&g_rings, 1u, 7500u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 6u);
    CHECK(!lost);
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0xFFu);
    CHECK_EQ(ev[2].byte, 0x2Cu);                /* 300us, low */
    CHECK_EQ(ev[3].byte, 0x01u);
    CHECK_EQ(ev[4].byte, 0x98u);                /* 2200us = 0x0898, high */
    CHECK_EQ(ev[5].byte, 0x88u);
    CHECK_EQ(ev[4].stamp_us, 7500u);
}

TEST_CASE(a_stalled_fifo_on_the_ppm_bus_gives_up_what_waits_and_the_next_edge_has_no_edge_before)
{
    static rxu_ev_t ev[16];
    bool lost = false;

    listen_ppm();
    rxu_fake_write(&g_rings, 1u, 5000u);
    rxu_fake_write(&g_rings, 0u, 5300u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 4u);
    rxu_fake_write(&g_rings, 1u, 7500u);
    g_pio.fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + g_line.sm);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 0u);
    CHECK(lost);
    CHECK_EQ(g_line.overruns, 1u);
    CHECK_EQ(g_line.ring.lost_entries, 1u);
    g_pio.fdebug = 0u;
    rxu_fake_write(&g_rings, 0u, 7800u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 2u);
    CHECK(!lost);
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0x7Fu);
}

TEST_CASE(a_lap_on_the_ppm_bus_is_reported_and_the_edge_after_it_has_no_edge_before)
{
    static rxu_ev_t ev[16];
    bool lost = false;

    listen_ppm();
    rxu_fake_write(&g_rings, 1u, 5000u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 2u);
    for (unsigned i = 0u; i < RXU_RING_ENTRIES; ++i) {
        rxu_fake_write(&g_rings, i & 1u, 6000u + 300u * i);
    }
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 0u);
    CHECK(lost);
    CHECK_EQ(g_line.ring.laps, 1u);
    rxu_fake_write(&g_rings, 1u, 900000u);
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 2u);
    CHECK(!lost);
    CHECK_EQ(ev[0].byte, 0xFFu);
    CHECK_EQ(ev[1].byte, 0xFFu);
}

TEST_CASE(an_edge_that_never_arrives_ends_the_wait_in_20us)
{
    uint32_t t0;

    listen_ppm();
    fk.stuck = false;
    rxu_fake_char(1u, 700u);
    rxu_fake_step();
    fk.stuck = true;                    /* the channels stop moving */
    t0 = fk.now_us;
    CHECK(!rxu_line_quiesce(&g_line));
    CHECK(fk.now_us - t0 <= RXU_LINE_EDGE_QUIESCE_US + 1u);
    CHECK_EQ(RXU_LINE_EDGE_QUIESCE_US, 20u);
}

TEST_CASE(an_edge_in_the_fifo_at_the_stop_is_read_not_lost)
{
    static rxu_ev_t ev[16];
    bool lost = false;

    listen_ppm();
    fk.stuck = false;
    rxu_fake_char(1u, 700u);
    CHECK(rxu_line_quiesce(&g_line));
    CHECK_EQ(rxu_line_take(&g_line, ev, 16u, &lost), 2u);
    CHECK_EQ(ev[1].byte, 0xFFu);
    CHECK(!lost);
}

int main(void)
{
    RUN(a_pin_a_ppm_or_dshot_output_used_is_an_input_after_the_open);
    RUN(a_clean_pin_stays_an_input_too);
    RUN(sbus_is_inverted_with_a_pull_down_and_the_others_have_a_pull_up);
    RUN(a_park_releases_the_input_and_a_close_gives_everything_back);
    RUN(a_bad_pin_ring_or_bus_opens_nothing);
    RUN(a_lap_with_no_byte_after_it_is_reported_lost_on_that_read);
    RUN(a_lap_found_with_bytes_marks_the_first_byte_and_reports_no_extra_loss);
    RUN(a_stalled_fifo_gives_up_what_waits_and_reports_the_loss_once);
    RUN(characters_still_in_the_fifo_at_the_stop_are_read_not_lost);
    RUN(a_word_written_without_its_stamp_is_paired_before_the_abort);
    RUN(an_entry_that_never_arrives_ends_the_wait_in_two_character_times);
    RUN(no_character_starts_after_the_state_machine_is_disabled);
    RUN(the_ppm_bus_runs_its_5_word_program_from_its_public_label_at_divider_1);
    RUN(edges_come_out_as_two_bytes_each_with_the_first_edge_at_the_largest_interval);
    RUN(a_stalled_fifo_on_the_ppm_bus_gives_up_what_waits_and_the_next_edge_has_no_edge_before);
    RUN(a_lap_on_the_ppm_bus_is_reported_and_the_edge_after_it_has_no_edge_before);
    RUN(an_edge_that_never_arrives_ends_the_wait_in_20us);
    RUN(an_edge_in_the_fifo_at_the_stop_is_read_not_lost);
    return test_summary("rxu_line");
}
