/**
 * @file rxu_line.c
 * @brief The receiver line on one RP2350 pin; see rxu_line.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rxu_line.h"

#include <stddef.h>
#include <string.h>

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "hardware/structs/timer.h"
#include "hardware/timer.h"
#include "pico.h"

#include "rxu_line.pio.h"

/** @brief A ring's size is 2^RING_BITS bytes. */
#define RING_BITS 13u
_Static_assert(RXU_RING_ENTRIES * 4u == (1u << RING_BITS),
               "a ring is 2^13 bytes");
_Static_assert(RXU_RING_ENTRIES * 4u == 8192u, "the rings' alignment");

/**
 * @brief The PIO block of a line.
 * @param l the line
 * @return the block
 */
static PIO line_pio(const rxu_line_t *l)
{
    return (PIO)l->pio;
}

/**
 * @brief The program of a line's format.
 * @param cfg the line format
 * @return rxu_ppm for an edge bus, else the program of the character format
 */
static const pio_program_t *program_of(const rxu_cfg_t *cfg)
{
    if (cfg->edge) {
        return &rxu_ppm_program;
    }
    return cfg->even ? &rxu_rx9_program : &rxu_rx8_program;
}

/**
 * @brief The state machine at its first instruction.  An edge bus also gets Y
 *        all ones, so the first sample is pushed.
 * @param l the line
 */
static void sm_prime(const rxu_line_t *l)
{
    PIO pio = line_pio(l);

    pio_sm_exec(pio, l->sm, pio_encode_jmp(l->offset + l->entry));
    if (l->cfg.edge) {
        pio_sm_exec(pio, l->sm, pio_encode_mov_not(pio_y, pio_null));
    }
}

/**
 * @brief A channel stopped: its enable cleared before the abort, so a
 *        chained trigger cannot start it again (RP2350-E5).
 * @param ch the channel
 */
static void dma_stop(int ch)
{
    hw_clear_bits(&dma_hw->ch[(uint)ch].al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
    dma_channel_abort((uint)ch);
}

/**
 * @brief Whether a channel took a bus error since the last call; the error's
 *        bits cleared.  A channel that errs stops.
 * @param ch the channel
 * @return true when it did
 */
static bool dma_erred(int ch)
{
    const uint32_t ctrl = dma_hw->ch[(uint)ch].al1_ctrl;

    if ((ctrl & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS) == 0u) {
        return false;
    }
    /* READ_ERROR and WRITE_ERROR clear on a write of 1: the word written back,
     * through the alias that does not trigger, clears what is set and changes
     * nothing else. */
    dma_hw->ch[(uint)ch].al1_ctrl = ctrl;
    return true;
}

/**
 * @brief The state machine stopped, the pad parked, both channels stopped and
 *        the FIFOs empty.  The state machine first: it reads the pad.
 * @param l the line
 */
static void line_stop(rxu_line_t *l)
{
    PIO pio = line_pio(l);

    pio_sm_set_enabled(pio, l->sm, false);
    dma_stop(l->dma_w);
    dma_stop(l->dma_s);
    gpio_set_pulls(l->pin, false, true);
    gpio_set_inover(l->pin, GPIO_OVERRIDE_NORMAL);
    gpio_set_input_enabled(l->pin, false);
    pio_sm_clear_fifos(pio, l->sm);
    pio_sm_restart(pio, l->sm);
    sm_prime(l);
    l->listening = 0u;
}

/**
 * @brief The two chained channels, the word channel started; it waits for the
 *        FIFO.
 * @param l the line
 */
static void dma_start(rxu_line_t *l)
{
    PIO pio = line_pio(l);
    const uint a = (uint)l->dma_w;
    const uint b = (uint)l->dma_s;
    dma_channel_config ca = dma_channel_get_default_config(a);
    dma_channel_config cb = dma_channel_get_default_config(b);

    channel_config_set_transfer_data_size(&ca, DMA_SIZE_32);
    channel_config_set_read_increment(&ca, false);
    channel_config_set_write_increment(&ca, true);
    channel_config_set_ring(&ca, true, RING_BITS);
    channel_config_set_dreq(&ca, pio_get_dreq(pio, l->sm, false));
    channel_config_set_chain_to(&ca, b);
    dma_channel_configure(a, &ca, l->rings->words, &pio->rxf[l->sm], 1u, false);

    channel_config_set_transfer_data_size(&cb, DMA_SIZE_32);
    channel_config_set_read_increment(&cb, false);
    channel_config_set_write_increment(&cb, true);
    channel_config_set_ring(&cb, true, RING_BITS);
    channel_config_set_chain_to(&cb, a);
    dma_channel_configure(b, &cb, l->rings->stamps, &timer0_hw->timerawl, 1u, false);
    dma_channel_start(a);
}

void rxu_line_init(rxu_line_t *line)
{
    if (line == NULL) {
        return;
    }
    memset(line, 0, sizeof(*line));
    line->dma_w = -1;
    line->dma_s = -1;
}

rxu_line_err_t rxu_line_open(rxu_line_t *line, rxu_rings_t *rings,
                             unsigned pin, unsigned bus)
{
    const rxu_cfg_t *cfg;
    rxu_clock_t clock = { 0u, 0u, 0u, 0u };
    PIO pio;
    uint sm;
    uint offset;
    int w;
    int s;

    if (line == NULL || rings == NULL || ((uintptr_t)rings & 8191u) != 0u
        || pin >= NUM_BANK0_GPIOS) {
        return RXU_LINE_ERR_ARG;
    }
    cfg = rxu_cfg_get(bus);
    if (cfg == NULL) {
        return RXU_LINE_ERR_BUS;
    }
    rxu_line_close(line);
    if (cfg->edge) {
        /* The state machine runs at the system clock: divider 1. */
        clock.sys_hz = clock_get_hz(clk_sys);
        clock.div256 = 256u;
    } else if (!rxu_clock(clock_get_hz(clk_sys), cfg->baud, &clock)) {
        return RXU_LINE_ERR_CLOCK;
    }
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(
            program_of(cfg), &pio, &sm, &offset, pin, 1, true)) {
        return RXU_LINE_ERR_PIO;
    }
    w = dma_claim_unused_channel(false);
    s = dma_claim_unused_channel(false);
    if (w < 0 || s < 0) {
        if (w >= 0) {
            dma_channel_unclaim((uint)w);
        }
        if (s >= 0) {
            dma_channel_unclaim((uint)s);
        }
        pio_remove_program_and_unclaim_sm(program_of(cfg), pio, sm, offset);
        return RXU_LINE_ERR_DMA;
    }
    rxu_line_init(line);
    line->rings = rings;
    line->clock = clock;
    line->cfg = *cfg;
    line->pio = pio;
    line->sm = sm;
    line->offset = offset;
    line->entry = cfg->edge ? (uint8_t)rxu_ppm_offset_sample : 0u;
    line->dma_w = (int8_t)w;
    line->dma_s = (int8_t)s;
    line->pin = (uint8_t)pin;

    /* The pad is the IN and JMP pin; the program never drives it.  Both
     * shift registers shift right; the program pushes.  The edge program
     * reads the pad alone: IN count 1. */
    pio_sm_config c = cfg->edge
                          ? rxu_ppm_program_get_default_config(offset)
                      : cfg->even ? rxu_rx9_program_get_default_config(offset)
                                  : rxu_rx8_program_get_default_config(offset);
    sm_config_set_in_pin_base(&c, pin);
    sm_config_set_jmp_pin(&c, pin);
    if (cfg->edge) {
        sm_config_set_in_pin_count(&c, 1u);
    }
    sm_config_set_in_shift(&c, true, false, 32);
    sm_config_set_clkdiv_int_frac8(&c, clock.div256 >> 8,
                                   (uint8_t)(clock.div256 & 0xFFu));
    pio_sm_init(pio, sm, offset + line->entry, &c);
    if (cfg->edge) {
        pio_sm_exec(pio, sm, pio_encode_mov_not(pio_y, pio_null));
    }

    /* A released input with its pull-down, never a driven level.  The pull
     * lives in the pad block and stays through pio_gpio_init(). */
    pio_sm_exec(pio, sm, pio_encode_set(pio_pindirs, 0));
    /* The program has no SET pins, so the instruction above moves none.  A
     * pin that carried a PPM or DShot output on this PIO block keeps its
     * output enable set until it is cleared here, and pio_gpio_init() would
     * connect the pad to it. */
    pio_sm_set_consecutive_pindirs(pio, sm, pin, 1, false);
    gpio_set_pulls(pin, false, true);
    gpio_set_inover(pin, GPIO_OVERRIDE_NORMAL);
    pio_gpio_init(pio, pin);
    gpio_set_input_enabled(pin, false);
    line->open = 1u;
    return RXU_LINE_OK;
}

void rxu_line_close(rxu_line_t *line)
{
    if (line == NULL || line->open == 0u) {
        return;
    }
    PIO pio = line_pio(line);

    /* The pad first: nothing the machine does while it is taken down reaches
     * the wire. */
    gpio_set_pulls(line->pin, false, true);
    gpio_set_inover(line->pin, GPIO_OVERRIDE_NORMAL);
    gpio_init(line->pin);
    gpio_set_dir(line->pin, GPIO_IN);

    pio_sm_set_enabled(pio, line->sm, false);
    dma_stop(line->dma_w);
    dma_stop(line->dma_s);
    dma_channel_unclaim((uint)line->dma_w);
    dma_channel_unclaim((uint)line->dma_s);
    pio_sm_clear_fifos(pio, line->sm);
    pio_sm_restart(pio, line->sm);
    pio_remove_program_and_unclaim_sm(program_of(&line->cfg), pio, line->sm,
                                      line->offset);
    line->dma_w = -1;
    line->dma_s = -1;
    line->open = 0u;
    line->listening = 0u;
}

bool rxu_line_is_open(const rxu_line_t *line)
{
    return line != NULL && line->open != 0u;
}

bool rxu_line_is_listening(const rxu_line_t *line)
{
    return rxu_line_is_open(line) && line->listening != 0u;
}

void rxu_line_listen(rxu_line_t *line)
{
    if (!rxu_line_is_open(line) || line->listening != 0u) {
        return;
    }
    line_stop(line);
    for (uint32_t i = 0u; i < RXU_RING_ENTRIES; ++i) {
        line->rings->stamps[i] = 0u;
    }
    rxu_ring_init(&line->ring, line->cfg.even, line->rings->stamps);
    rxu_edge_init(&line->edge);
    gpio_set_pulls(line->pin, line->cfg.pull_up, !line->cfg.pull_up);
    gpio_set_inover(line->pin, line->cfg.invert ? GPIO_OVERRIDE_INVERT
                                                : GPIO_OVERRIDE_NORMAL);
    gpio_set_input_enabled(line->pin, true);
    (void)dma_erred(line->dma_w);
    (void)dma_erred(line->dma_s);
    {
        PIO pio = line_pio(line);

        pio->fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + line->sm);
        dma_start(line);
        pio_sm_set_enabled(pio, line->sm, true);
    }
    line->listening = 1u;
}

/**
 * @brief The entry the stamp channel writes next.
 * @param l the line
 * @return 0 to RXU_RING_ENTRIES - 1
 */
static uint32_t line_head(const rxu_line_t *l)
{
    const uint32_t w = (uint32_t)dma_channel_hw_addr((uint)l->dma_s)
                           ->write_addr;

    return ((w - (uint32_t)(uintptr_t)l->rings->stamps) / 4u)
           & (RXU_RING_ENTRIES - 1u);
}

/**
 * @brief Whether every character the state machine pushed is in both rings:
 *        its receive FIFO is empty and the word channel and the stamp channel
 *        stand on the same entry.
 * @param l the line
 * @return true when paired
 */
static bool line_paired(const rxu_line_t *l)
{
    PIO pio = line_pio(l);
    const uint32_t w = (uint32_t)dma_channel_hw_addr((uint)l->dma_w)
                           ->write_addr;
    const uint32_t wi = ((w - (uint32_t)(uintptr_t)l->rings->words) / 4u)
                        & (RXU_RING_ENTRIES - 1u);

    return pio_sm_is_rx_fifo_empty(pio, l->sm) && wi == line_head(l);
}

bool rxu_line_quiesce(rxu_line_t *line)
{
    const uint32_t limit = line->cfg.edge ? RXU_LINE_EDGE_QUIESCE_US
                                          : 2u * rxu_char_us(&line->cfg);
    bool was_paired = false;
    bool ok = false;

    if (!rxu_line_is_listening(line)) {
        return true;
    }
    /* No new character starts: the machine sees no more of the wire. */
    pio_sm_set_enabled(line_pio(line), line->sm, false);
    for (uint32_t t = 0u; t <= limit; ++t) {
        /* Twice in a row, 1us apart: a word the word channel has read from
         * the FIFO and not yet written is not seen as paired. */
        const bool paired = line_paired(line);

        if (paired && was_paired) {
            ok = true;
            break;
        }
        was_paired = paired;
        busy_wait_us_32(1u);
    }
    dma_stop(line->dma_w);
    dma_stop(line->dma_s);
    return ok;
}

void rxu_line_park(rxu_line_t *line)
{
    if (rxu_line_is_open(line)) {
        line_stop(line);
    }
}

size_t rxu_line_take(rxu_line_t *line, rxu_ev_t *out, size_t max, bool *lost)
{
    bool lo = false;

    if (lost != NULL) {
        *lost = false;
    }
    if (!rxu_line_is_listening(line) || out == NULL) {
        return 0u;
    }
    if (dma_erred(line->dma_w)) {
        ++line->dma_errors;
        lo = true;
    }
    if (dma_erred(line->dma_s)) {
        ++line->dma_errors;
        lo = true;
    }
    {
        const uint32_t bit = 1u << (PIO_FDEBUG_RXSTALL_LSB + line->sm);
        PIO pio = line_pio(line);

        if ((pio->fdebug & bit) != 0u) {
            pio->fdebug = bit;
            ++line->overruns;
            lo = true;
        }
    }
    if (lost != NULL) {
        *lost = lo;
    }
    if (lo) {
        /* A character was lost and the ring cannot say where: what is
         * waiting is given up, so no record spans the hole. */
        rxu_ring_skip(&line->ring, line->rings->stamps, line_head(line));
        rxu_edge_lost(&line->edge);
        (void)rxu_ring_take_lost(&line->ring);
        return 0u;
    }
    {
        const size_t n = line->cfg.edge
            ? rxu_edge_take(&line->edge, &line->ring, line->rings->words,
                            line->rings->stamps, line_head(line), out, max)
            : rxu_ring_take(&line->ring, line->rings->words,
                            line->rings->stamps, line_head(line), out, max);

        /* A ring written right round is reported on the read that finds it,
         * before any byte after it: the caller ends the burst under way. */
        if (rxu_ring_take_lost(&line->ring) && lost != NULL) {
            *lost = true;
        }
        return n;
    }
}

uint32_t rxu_line_now_us(void)
{
    return time_us_32();
}
