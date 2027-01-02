/**
 * @file
 * @brief The pulse input's capture.
 *
 * See pulse_cap.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "pulse_cap.h"

#include "hardware/clocks.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "pico/stdlib.h"

#include "pulse_cap.pio.h"
#include "pulse_in.h"

#define RING_BYTES (PULSE_IN_RING_WORDS * 4u)   /**< the ring's bytes */
#define RING_BITS  12u   /**< the ring's size is 2^RING_BITS bytes */
_Static_assert(RING_BYTES == (1u << RING_BITS), "the ring's size is 2^12");

/** @brief The ring, on a boundary of its size: the DMA wraps its write
 *         address on the lower RING_BITS bits. */
static volatile uint32_t s_ring[PULSE_IN_RING_WORDS]
    __attribute__((aligned(RING_BYTES)));

static PIO      s_pio;        /**< the PIO block                  */
static uint     s_sm;         /**< the state machine              */
static uint     s_offset;     /**< the program's offset           */
static int      s_dma = -1;   /**< the DMA channel; -1 for none   */
static uint8_t  s_pin;        /**< the capture pin, GPIO          */
static uint64_t s_start_us;   /**< the timer at the counter's 0   */

/**
 * @brief Set the state machine up, stopped, at `high` with its counter at 0.
 *
 * The hold-off goes through the transmit FIFO into the OSR (output shift
 * register) first.  Then the receive FIFO takes the transmit FIFO's 4 places
 * and is 8 words deep; the change empties both and leaves the OSR as it is.
 *
 * @param hold  The hold-off in ticks, 1 or more.
 */
static void sm_setup(uint32_t hold)
{
    pio_sm_config c = pulse_cap_program_get_default_config(s_offset);
    sm_config_set_jmp_pin(&c, s_pin);
    sm_config_set_in_shift(&c, false, false, 32u);
    sm_config_set_clkdiv_int_frac8(&c, 1u, 0u);
    pio_sm_set_consecutive_pindirs(s_pio, s_sm, s_pin, 1u, false);
    pio_sm_init(s_pio, s_sm, s_offset + pulse_cap_offset_high, &c);
    pio_sm_put(s_pio, s_sm, hold - 1u);
    pio_sm_exec(s_pio, s_sm, pio_encode_pull(false, false));
    pio_sm_exec(s_pio, s_sm, pio_encode_mov(pio_x, pio_null));
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    pio_sm_set_config(s_pio, s_sm, &c);
    s_pio->fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + s_sm);
}

/**
 * @brief Start the DMA channel: words from the receive FIFO into the ring,
 *        without an end, the write address wrapping on the ring.
 */
static void dma_start(void)
{
    const uint ch = (uint)s_dma;
    dma_channel_config c = dma_channel_get_default_config(ch);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, false);
    channel_config_set_write_increment(&c, true);
    channel_config_set_ring(&c, true, RING_BITS);
    channel_config_set_dreq(&c, pio_get_dreq(s_pio, s_sm, false));
    dma_channel_configure(ch, &c, s_ring, &s_pio->rxf[s_sm],
                          dma_encode_endless_transfer_count(), true);
}

pulse_cap_result_t pulse_cap_start(uint8_t pin, uint32_t hold_ns)
{
    pulse_cap_stop();
    const uint32_t hold = pulse_in_hold_ticks(hold_ns);
    if (hold == 0u || clock_get_hz(clk_sys) != PULSE_IN_SYS_HZ) {
        return PULSE_CAP_BAD;
    }
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(
            &pulse_cap_program, &s_pio, &s_sm, &s_offset, pin, 1u, true)) {
        return PULSE_CAP_NO_PIO;
    }
    s_dma = dma_claim_unused_channel(false);
    if (s_dma < 0) {
        pio_remove_program_and_unclaim_sm(&pulse_cap_program, s_pio, s_sm,
                                          s_offset);
        return PULSE_CAP_NO_DMA;
    }
    s_pin = pin;
    gpio_pull_up(pin);
    sm_setup(hold);
    pio_gpio_init(s_pio, pin);

    /* A cleared ring: a word in its last slot before the reader has taken
     * one shows a lap. */
    for (uint32_t i = 0u; i < PULSE_IN_RING_WORDS; ++i) {
        s_ring[i] = 0u;
    }
    dma_start();
    const uint64_t t0 = time_us_64();
    pio_sm_set_enabled(s_pio, s_sm, true);
    s_start_us = (t0 + time_us_64()) / 2u;
    return PULSE_CAP_OK;
}

void pulse_cap_stop(void)
{
    if (s_dma < 0) {
        return;
    }
    const uint ch = (uint)s_dma;
    pio_sm_set_enabled(s_pio, s_sm, false);
    /* The enable off before the abort (RP2350-E5). */
    hw_clear_bits(&dma_hw->ch[ch].al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
    dma_channel_abort(ch);
    dma_channel_unclaim(ch);
    s_dma = -1;
    pio_remove_program_and_unclaim_sm(&pulse_cap_program, s_pio, s_sm,
                                      s_offset);
    gpio_init(s_pin);
    gpio_pull_down(s_pin);
}

bool pulse_cap_running(void)
{
    return s_dma >= 0;
}

uint64_t pulse_cap_start_us(void)
{
    return s_start_us;
}

const volatile uint32_t *pulse_cap_ring(void)
{
    return s_ring;
}

uint32_t pulse_cap_wr(void)
{
    if (s_dma < 0) {
        return 0u;
    }
    const uint32_t at = dma_channel_hw_addr((uint)s_dma)->write_addr;
    return (at & (RING_BYTES - 1u)) / 4u;
}

bool pulse_cap_dropped(void)
{
    const uint32_t bit = 1u << (PIO_FDEBUG_RXSTALL_LSB + s_sm);
    if (s_dma < 0 || (s_pio->fdebug & bit) == 0u) {
        return false;
    }
    s_pio->fdebug = bit;
    return true;
}
