/*
 * The receiver line's RP2350 driver (protocols/rxuart/rp2350/rxu_line.c)
 * against a fake of the pico-sdk calls it makes (fake_pico_rxu/): what it
 * leaves on the pad.
 *
 * Under test: the pin is an input after the open even when an earlier use of
 * the same pin on the same PIO block (a PPM or DShot output) left the PIO's
 * output-enable latch set; the S.BUS input is inverted and pulled down, the
 * other buses pulled up; the resources are claimed at the open and given back
 * at the close.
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
    return test_summary("rxu_line");
}
