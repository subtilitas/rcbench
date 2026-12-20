/**
 * @file
 * @brief S.BUS out: a PIO state machine and one DMA channel.
 *
 * See out_sbus.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_sbus.h"

#include <string.h>

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "hardware/timer.h"

#include "sbus.h"
#include "sbus_tx.pio.h"

/** @brief State of one S.BUS output: its pin, state machine and channel. */
typedef struct {
    bool     used;      /**< slot is bound to a pin */
    uint8_t  pin;       /**< GPIO pin number */
    PIO      pio;       /**< PIO block */
    uint     sm;        /**< state machine index */
    uint     offset;    /**< program offset in the PIO instruction memory */
    int      dma;       /**< the channel that moves the frame's words */
    bool     sent;      /**< a frame has started since the bind */
    uint32_t sent_us;   /**< when the last frame started, in us */
    uint32_t words[SBUS_FRAME_BYTES];   /**< the frame being sent */
} sbus_out_t;

/** @brief One per pin that can be bound. */
static sbus_out_t s_out[OUT_SBUS_MAX_PINS];

/**
 * @brief Find the bound entry for a pin.
 *
 * @param pin  GPIO number.
 * @return The entry, or NULL when the pin is not bound.
 */
static sbus_out_t *find(uint8_t pin)
{
    for (unsigned i = 0; i < OUT_SBUS_MAX_PINS; ++i) {
        if (s_out[i].used && s_out[i].pin == pin) {
            return &s_out[i];
        }
    }
    return NULL;
}

/**
 * @brief Give an entry's resources back and leave the pin an input.
 *
 * Safe on an entry that holds only some of them.
 *
 * @param s  The entry.
 */
static void teardown(sbus_out_t *s)
{
    if (s->pio != NULL) {
        pio_sm_set_enabled(s->pio, s->sm, false);
    }
    if (s->dma >= 0) {
        dma_channel_abort((uint)s->dma);
        dma_channel_unclaim((uint)s->dma);
    }
    if (s->pio != NULL) {
        pio_sm_clear_fifos(s->pio, s->sm);
        pio_remove_program(s->pio, &sbus_tx_program, s->offset);
        pio_sm_unclaim(s->pio, s->sm);
    }
    const uint8_t pin = s->pin;
    memset(s, 0, sizeof(*s));
    s->dma = -1;
    /* An unbound pin drives nothing: the next configuration may want it. */
    gpio_set_function(pin, GPIO_FUNC_SIO);
    gpio_set_dir(pin, GPIO_IN);
}

bool out_sbus_bind(uint8_t pin)
{
    if (find(pin) != NULL) {
        return true;
    }
    sbus_out_t *s = NULL;
    for (unsigned i = 0; i < OUT_SBUS_MAX_PINS && s == NULL; ++i) {
        if (!s_out[i].used) {
            s = &s_out[i];
        }
    }
    if (s == NULL) {
        return false;
    }
    memset(s, 0, sizeof(*s));
    s->dma = -1;
    s->pin = pin;

    /* The SDK picks the block: a block addresses 32 pins from a base of 0 or
     * 16, fixed while it holds a program, and the pin arrives from the host. */
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(
            &sbus_tx_program, &s->pio, &s->sm, &s->offset, pin, 1, true)) {
        s->pio = NULL;
        return false;
    }
    s->dma = dma_claim_unused_channel(false);
    if (s->dma < 0) {
        teardown(s);
        return false;
    }
    sbus_tx_program_init(s->pio, s->sm, s->offset, pin, (float)SBUS_BAUD);
    /* The pad's idle level, low, is the words' stop level 0: it is in the
     * output latch before the pad is handed to the block, so the pad never
     * shows a start bit that no frame sent. */
    pio_sm_set_pins_with_mask64(s->pio, s->sm, 0u, (uint64_t)1u << pin);
    pio_sm_set_consecutive_pindirs(s->pio, s->sm, pin, 1, true);
    pio_gpio_init(s->pio, pin);
    /* Nothing reads the frame back, and a pad with its input on shows every
     * edge to a state machine that samples the pins. */
    gpio_set_input_enabled(pin, false);

    dma_channel_config c = dma_channel_get_default_config((uint)s->dma);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);
    channel_config_set_dreq(&c, pio_get_dreq(s->pio, s->sm, true));
    dma_channel_configure((uint)s->dma, &c, &s->pio->txf[s->sm], s->words,
                          SBUS_FRAME_BYTES, false);

    pio_sm_set_enabled(s->pio, s->sm, true);
    s->used = true;
    return true;
}

void out_sbus_release(uint8_t pin)
{
    sbus_out_t *s = find(pin);
    if (s != NULL) {
        teardown(s);
    }
}

bool out_sbus_busy(uint8_t pin)
{
    const sbus_out_t *s = find(pin);
    if (s == NULL) {
        return false;
    }
    /* The transfer ends when the last word is in the FIFO, up to 8 words
     * (960us) before the last stop bit leaves the pin; the time since the
     * start covers the rest, at the line's exact 120us a character. */
    return dma_channel_is_busy((uint)s->dma)
           || (s->sent && (uint32_t)(time_us_32() - s->sent_us) < SBUS_FRAME_US);
}

bool out_sbus_send(uint8_t pin, const uint8_t *frame)
{
    sbus_out_t *s = find(pin);
    if (s == NULL || frame == NULL || out_sbus_busy(pin)) {
        return false;
    }
    if (!sbus_frame_words(frame, s->words)) {
        return false;
    }
    s->sent_us = time_us_32();
    s->sent = true;
    dma_channel_set_read_addr((uint)s->dma, s->words, false);
    dma_channel_set_trans_count((uint)s->dma, SBUS_FRAME_BYTES, true);
    return true;
}
