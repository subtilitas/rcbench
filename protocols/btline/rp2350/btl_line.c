/**
 * @file
 * @brief The telemetry line on one RP2350 pin; see btl_line.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "btl_line.h"

#include <stddef.h>
#include <string.h>

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"

#include "btline.pio.h"

/** @brief A transfer count's low 28 bits are the count; the rest is the mode. */
#define DMA_COUNT_MASK 0x0FFFFFFFu
/** @brief The operand of a SET instruction. */
#define SET_OPERAND 0x1Fu

/**
 * @brief The PIO block of a line.
 * @param l the line
 * @return the block
 */
static PIO line_pio(const btl_line_t *l)
{
    return (PIO)l->pio;
}

/**
 * @brief The pad an input with its pull-down and its buffer off.  The pull
 *        first, so a released pad does not rise.
 * @param l the line
 */
static void pad_park(const btl_line_t *l)
{
    gpio_set_pulls(l->pin, false, true);
    pio_sm_exec(line_pio(l), l->sm, pio_encode_set(pio_pindirs, 0));
    gpio_set_input_enabled(l->pin, false);
}

/**
 * @brief The state machine and both channels stopped, the pad an input, the
 *        FIFOs and the shift registers empty.
 * @param l the line
 */
static void line_stop(btl_line_t *l)
{
    const PIO pio = line_pio(l);

    /* Stopped first: a machine about to drive the pad would do so over the
     * release. */
    pio_sm_set_enabled(pio, l->sm, false);
    pad_park(l);
    dma_channel_abort((uint)l->dma_tx);
    dma_channel_abort((uint)l->dma_rx);
    pio_sm_clear_fifos(pio, l->sm);
    pio_sm_restart(pio, l->sm);
    l->running = false;
    l->taken = 0u;
}

/**
 * @brief The receive channel set up and the machine started.
 * @param l  the line, stopped
 * @param pc the program's entry
 */
static void line_start(btl_line_t *l, uint pc)
{
    const PIO pio = line_pio(l);
    dma_channel_config rc = dma_channel_get_default_config((uint)l->dma_rx);

    channel_config_set_transfer_data_size(&rc, DMA_SIZE_32);
    channel_config_set_read_increment(&rc, false);
    channel_config_set_write_increment(&rc, true);
    channel_config_set_dreq(&rc, pio_get_dreq(pio, l->sm, false));
    dma_channel_configure((uint)l->dma_rx, &rc, l->rx, &pio->rxf[l->sm],
                          BTL_RX_MAX, true);
    /* The write of 1 clears the stall flag. */
    pio->fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + l->sm);
    gpio_set_pulls(l->pin, !l->form->invert, l->form->invert);
    gpio_set_input_enabled(l->pin, true);
    pio_sm_exec(pio, l->sm, pio_encode_jmp(l->offset + pc));
    l->running = true;
    pio_sm_set_enabled(pio, l->sm, true);
}

void btl_line_init(btl_line_t *line)
{
    if (line != NULL) {
        memset(line, 0, sizeof(*line));
        line->dma_tx = -1;
        line->dma_rx = -1;
    }
}

btl_line_err_t btl_line_open(btl_line_t *line, unsigned pin, unsigned form)
{
    const btl_form_t *f = btl_form(form);
    btl_clock_t clock;
    uint16_t code[BTL_PROGRAM_WORDS];
    pio_program_t prog = btline_program;
    PIO pio;
    uint sm;
    uint offset;

    if (line == NULL || f == NULL || pin >= NUM_BANK0_GPIOS
        || prog.length != BTL_PROGRAM_WORDS) {
        return BTL_LINE_ERR_ARG;
    }
    btl_line_close(line);
    if (!btl_clock(clock_get_hz(clk_sys), f, &clock)) {
        return BTL_LINE_ERR_CLOCK;
    }
    /* The program with the format's number of bits in `set x`. */
    memcpy(code, btline_program.instructions, sizeof(code));
    code[btline_offset_count] =
        (uint16_t)((code[btline_offset_count] & ~SET_OPERAND) | btl_count(f));
    prog.instructions = code;
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(
            &prog, &pio, &sm, &offset, pin, 1, true)) {
        return BTL_LINE_ERR_PIO;
    }
    const int tx = dma_claim_unused_channel(false);
    const int rx = dma_claim_unused_channel(false);

    if (tx < 0 || rx < 0) {
        if (tx >= 0) {
            dma_channel_unclaim((uint)tx);
        }
        pio_remove_program_and_unclaim_sm(&prog, pio, sm, offset);
        return BTL_LINE_ERR_DMA;
    }
    line->pio = pio;
    line->form = f;
    line->sm = sm;
    line->offset = offset;
    line->err_ppm = clock.err_ppm;
    line->dma_tx = (int8_t)tx;
    line->dma_rx = (int8_t)rx;
    line->pin = (uint8_t)pin;
    line->taken = 0u;
    line->running = false;
    line->was_drive = (uint8_t)gpio_get_drive_strength(pin);
    line->was_slew = (uint8_t)gpio_get_slew_rate(pin);

    pio_sm_config c = btline_program_get_default_config(offset);

    sm_config_set_out_pins(&c, pin, 1);
    sm_config_set_set_pins(&c, pin, 1);
    sm_config_set_in_pin_base(&c, pin);
    sm_config_set_jmp_pin(&c, pin);
    sm_config_set_out_shift(&c, true, true, 32);
    sm_config_set_in_shift(&c, true, true, btl_push_bits(f));
    sm_config_set_clkdiv_int_frac8(&c, clock.div256 >> 8,
                                   (uint8_t)(clock.div256 & 0xFFu));
    pio_sm_init(pio, sm, offset + btline_offset_listen, &c);

    /* The latch at the idle level and the direction an input before the pad
     * is the machine's.  pio_gpio_init() clears both overrides, so they
     * follow it: the pad is an input by then. */
    pio_sm_exec(pio, sm, pio_encode_set(pio_pins, 1));
    pio_sm_exec(pio, sm, pio_encode_set(pio_pindirs, 0));
    gpio_set_pulls(pin, false, true);
    gpio_set_drive_strength(pin, GPIO_DRIVE_STRENGTH_2MA);
    gpio_set_slew_rate(pin, GPIO_SLEW_RATE_SLOW);
    pio_gpio_init(pio, pin);
    gpio_set_inover(pin, f->invert ? GPIO_OVERRIDE_INVERT
                                   : GPIO_OVERRIDE_NORMAL);
    gpio_set_outover(pin, f->invert ? GPIO_OVERRIDE_INVERT
                                    : GPIO_OVERRIDE_NORMAL);
    gpio_set_input_enabled(pin, false);
    line->open = true;
    return BTL_LINE_OK;
}

void btl_line_close(btl_line_t *line)
{
    if (line == NULL || !line->open) {
        return;
    }
    line_stop(line);
    gpio_init(line->pin);
    gpio_set_dir(line->pin, GPIO_IN);
    gpio_set_drive_strength(line->pin,
                            (enum gpio_drive_strength)line->was_drive);
    gpio_set_slew_rate(line->pin, (enum gpio_slew_rate)line->was_slew);
    dma_channel_unclaim((uint)line->dma_tx);
    dma_channel_unclaim((uint)line->dma_rx);
    pio_remove_program_and_unclaim_sm(&btline_program, line_pio(line),
                                      line->sm, line->offset);
    line->dma_tx = -1;
    line->dma_rx = -1;
    line->open = false;
}

bool btl_line_send(btl_line_t *line, const uint16_t *chars, unsigned n)
{
    uint32_t words[BTL_TX_WORDS];

    if (!btl_line_is_open(line)) {
        return false;
    }
    const unsigned len = btl_stream(line->form, chars, n, words);

    if (len == 0u) {
        return false;
    }
    line_stop(line);
    memcpy(line->tx, words, len * sizeof(words[0]));
    line_start(line, btline_offset_send);

    dma_channel_config tc = dma_channel_get_default_config((uint)line->dma_tx);

    channel_config_set_transfer_data_size(&tc, DMA_SIZE_32);
    channel_config_set_read_increment(&tc, true);
    channel_config_set_write_increment(&tc, false);
    channel_config_set_dreq(&tc, pio_get_dreq(line_pio(line), line->sm, true));
    dma_channel_configure((uint)line->dma_tx, &tc,
                          &line_pio(line)->txf[line->sm], line->tx, len, true);
    return true;
}

bool btl_line_listen(btl_line_t *line)
{
    if (!btl_line_is_open(line)) {
        return false;
    }
    line_stop(line);
    line_start(line, btline_offset_listen);
    return true;
}

unsigned btl_line_take(btl_line_t *line, btl_char_t *out, unsigned max,
                       bool *lost)
{
    unsigned n = 0u;

    if (!btl_line_is_open(line) || !line->running || out == NULL) {
        return 0u;
    }
    const uint32_t left = dma_channel_hw_addr((uint)line->dma_rx)->transfer_count
                          & DMA_COUNT_MASK;
    const unsigned have = left < BTL_RX_MAX ? BTL_RX_MAX - left : 0u;
    const uint32_t stall = 1u << (PIO_FDEBUG_RXSTALL_LSB + line->sm);

    while (n < max && line->taken < have) {
        out[n++] = btl_decode(line->form, line->rx[line->taken++]);
    }
    if (lost != NULL
        && (have == BTL_RX_MAX || (line_pio(line)->fdebug & stall) != 0u)) {
        *lost = true;
    }
    return n;
}

void btl_line_park(btl_line_t *line)
{
    if (btl_line_is_open(line)) {
        line_stop(line);
    }
}

bool btl_line_is_open(const btl_line_t *line)
{
    return line != NULL && line->open;
}
