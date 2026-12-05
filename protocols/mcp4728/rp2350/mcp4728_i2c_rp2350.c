/**
 * @file mcp4728_i2c_rp2350.c
 * @brief PIO I2C controller for the MCP4728 (mcp4728_i2c_rp2350.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "mcp4728_i2c_rp2350.h"

#include "hardware/clocks.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "hardware/structs/io_bank0.h"
#include "hardware/structs/pads_bank0.h"
#include "hardware/timer.h"

#include "mcp4728.h"
#include "mcp4728_i2c.pio.h"

/** @brief PIO cycles per bit: 4 phases of 8. */
#define CYCLES_PER_BIT 32u
/** @brief Longest wait for one byte record or STOP, bit times. */
#define WAIT_BITS 30u

/**
 * @brief The PIO block of a bus.
 * @param b bus
 * @return the block
 */
static PIO block(const mcp4728_bus_t *b)
{
    return pio_get_instance(b->pio);
}

/**
 * @brief Give @p pin to the PIO block with its output enable inverted.
 *
 * gpio_set_function() and pio_gpio_init() write the whole CTRL register
 * and clear the overrides, so the inversion set before them is lost and
 * set after them leaves a window in which pindir 1 drives the line low.
 * This does the same pad set-up as gpio_set_function() and writes the
 * function and the inverted output enable in one store.
 *
 * @param p   PIO block
 * @param pin GPIO
 */
static void hand_over(PIO p, unsigned pin)
{
    /* input enable on, output disable off, as gpio_set_function() */
    hw_write_masked(&pads_bank0_hw->io[pin], PADS_BANK0_GPIO0_IE_BITS,
                    PADS_BANK0_GPIO0_IE_BITS | PADS_BANK0_GPIO0_OD_BITS);
    io_bank0_hw->io[pin].ctrl =
        ((uint32_t)PIO_FUNCSEL_NUM(p, pin) << IO_BANK0_GPIO0_CTRL_FUNCSEL_LSB) |
        ((uint32_t)GPIO_OVERRIDE_INVERT << IO_BANK0_GPIO0_CTRL_OEOVER_LSB);
#if HAS_PADS_BANK0_ISOLATION
    hw_clear_bits(&pads_bank0_hw->io[pin], PADS_BANK0_GPIO0_ISO_BITS);
#endif
}

bool mcp4728_bus_init(mcp4728_bus_t *b, unsigned pio, unsigned sda,
                      unsigned scl, uint32_t bit_hz)
{
    b->ok = false;
    b->pio = pio;
    PIO p = pio_get_instance(pio);
#if PICO_PIO_USE_GPIO_BASE
    if (sda >= 32u || scl >= 32u) {
        if (pio_set_gpio_base(p, 16) != PICO_OK) {
            return false;
        }
    }
#endif
    const int sm = pio_claim_unused_sm(p, false);
    if (sm < 0) {
        return false;
    }
    if (!pio_can_add_program(p, &mcp4728_i2c_program)) {
        pio_sm_unclaim(p, (uint)sm);
        return false;
    }
    const uint offset = pio_add_program(p, &mcp4728_i2c_program);
    b->sm = (unsigned)sm;
    b->offset = offset;
    b->sda = sda;
    b->scl = scl;
    b->timeouts = 0;
    b->wait_us = (WAIT_BITS * 1000000u + bit_hz - 1u) / bit_hz;

    pio_sm_config c = mcp4728_i2c_program_get_default_config(offset);
    sm_config_set_out_pins(&c, sda, 1);
    sm_config_set_set_pins(&c, sda, 1);
    sm_config_set_in_pins(&c, sda);
    sm_config_set_sideset_pins(&c, scl);
    sm_config_set_out_shift(&c, false, false, 32);
    sm_config_set_in_shift(&c, false, false, 32);
    sm_config_set_clkdiv(&c, (float)clock_get_hz(clk_sys) /
                                 (float)(bit_hz * CYCLES_PER_BIT));

    /* Output value 0 and pindir 1 on both lines before the pins go to the
     * PIO; hand_over() selects the PIO and inverts the output enable in
     * one write, so each line goes from input straight to released and
     * is never driven, high or low, on the way. */
    const uint64_t mask = (1ull << sda) | (1ull << scl);
    pio_sm_set_pins_with_mask64(p, (uint)sm, 0, mask);
    pio_sm_set_pindirs_with_mask64(p, (uint)sm, mask, mask);
    gpio_disable_pulls(sda);
    gpio_disable_pulls(scl);
    hand_over(p, sda);
    hand_over(p, scl);

    pio_sm_init(p, (uint)sm, offset + mcp4728_i2c_offset_entry, &c);
    pio_sm_set_enabled(p, (uint)sm, true);
    b->ok = true;
    return true;
}

/**
 * @brief Restart the state machine at its entry with both lines
 *        released, after a wait ran out.
 * @param b bus
 */
static void recover(mcp4728_bus_t *b)
{
    PIO p = block(b);
    const uint sm = (uint)b->sm;
    pio_sm_set_enabled(p, sm, false);
    pio_sm_clear_fifos(p, sm);
    pio_sm_restart(p, sm);
    const uint64_t mask = (1ull << b->sda) | (1ull << b->scl);
    /* pindir 1 releases a line (the output enable is inverted) */
    pio_sm_set_pindirs_with_mask64(p, sm, mask, mask);
    pio_sm_exec(p, sm, pio_encode_jmp(b->offset + mcp4728_i2c_offset_entry));
    pio_sm_set_enabled(p, sm, true);
    ++b->timeouts;
}

/**
 * @brief Wait until the TX FIFO has room or the RX FIFO a word.
 * @param b  bus
 * @param rx true to wait for an RX word, false for TX room
 * @return false when the wait ran out
 */
static bool wait_fifo(const mcp4728_bus_t *b, bool rx)
{
    PIO p = block(b);
    const uint32_t t0 = time_us_32();
    while (rx ? pio_sm_is_rx_fifo_empty(p, b->sm)
              : pio_sm_is_tx_fifo_full(p, b->sm)) {
        if ((uint32_t)(time_us_32() - t0) > b->wait_us) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Clock one byte record and return its RX word.
 * @param b    bus
 * @param word TX word
 * @param rx   RX word out
 * @return false on a timeout (the state machine is restarted)
 */
static bool step(mcp4728_bus_t *b, uint32_t word, uint32_t *rx)
{
    if (!wait_fifo(b, false)) {
        recover(b);
        return false;
    }
    pio_sm_put(block(b), b->sm, word);
    if (!wait_fifo(b, true)) {
        recover(b);
        return false;
    }
    *rx = pio_sm_get(block(b), b->sm);
    return true;
}

/**
 * @brief Send a STOP and wait until the state machine has taken it.
 * @param b bus
 * @return false on a timeout (the state machine is restarted)
 */
static bool stop(mcp4728_bus_t *b)
{
    if (!wait_fifo(b, false)) {
        recover(b);
        return false;
    }
    pio_sm_put(block(b), b->sm, mcp4728_pio_stop());
    return true;
}

bool mcp4728_bus_write(mcp4728_bus_t *b, uint8_t addr7, const uint8_t *p,
                       size_t n)
{
    if (!b->ok) {
        return false;
    }
    uint32_t rx = 0;
    if (!step(b, mcp4728_pio_byte(true, (uint8_t)(addr7 << 1), true), &rx)) {
        return false;
    }
    bool acked = mcp4728_pio_rx_acked(rx);
    for (size_t i = 0; acked && i < n; ++i) {
        if (!step(b, mcp4728_pio_byte(false, p[i], true), &rx)) {
            return false;
        }
        acked = mcp4728_pio_rx_acked(rx);
    }
    return stop(b) && acked;
}

bool mcp4728_bus_read(mcp4728_bus_t *b, uint8_t addr7, uint8_t *p, size_t n)
{
    if (!b->ok || n == 0u) {
        return false;
    }
    uint32_t rx = 0;
    if (!step(b, mcp4728_pio_byte(true, (uint8_t)((addr7 << 1) | 1u), true),
              &rx)) {
        return false;
    }
    const bool acked = mcp4728_pio_rx_acked(rx);
    if (acked) {
        for (size_t i = 0; i < n; ++i) {
            /* release SDA for the data; acknowledge all but the last */
            const bool last = i + 1u == n;
            if (!step(b, mcp4728_pio_byte(false, 0xFFu, last), &rx)) {
                return false;
            }
            p[i] = mcp4728_pio_rx_byte(rx);
        }
    }
    return stop(b) && acked;
}
