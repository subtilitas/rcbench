/**
 * @file
 * @brief The LA's driver on the RP2350.
 *
 * See la_cap.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_cap.h"

#include <string.h>

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pio.h"
#include "hardware/structs/iobank0.h"
#include "hardware/structs/padsbank0.h"
#include "hardware/structs/timer.h"
#include "hardware/timer.h"

#include "la_edge.pio.h"
#include "la_raw.pio.h"

/** @brief A staging ring's size is 2^RING_BITS bytes. */
#define RING_BITS 12u
_Static_assert(LA_CAP_RING_EVENTS * 4u == (1u << RING_BITS),
               "a staging ring is 2^12 bytes");

/** @brief The edge mode's staging rings: stamps at 0, states at 4KiB. */
typedef struct {
    uint32_t stamps[LA_CAP_RING_EVENTS]; /**< written by channel B */
    uint32_t states[LA_CAP_RING_EVENTS]; /**< written by channel A */
} stage_t;

/** @brief Both rings, each on a 4KiB boundary. */
static volatile stage_t s_stage __attribute__((aligned(1u << RING_BITS)));

/** @brief A capture's state machine, program and channels. */
typedef struct {
    bool open;                   /**< a program is loaded */
    bool raw;                    /**< raw mode */
    PIO pio;                     /**< its block */
    uint sm;                     /**< its state machine */
    uint off;                    /**< its program's offset */
    const pio_program_t *prog;   /**< its program */
    int dma_a;                   /**< the FIFO's channel */
    int dma_b;                   /**< edge mode: the stamp's channel */
    uint32_t words;              /**< raw mode: the words asked for */
    uint32_t bits;               /**< raw mode: bits a sample */
} cap_t;

/** @brief The capture that runs. */
static cap_t s_cap = { .dma_a = -1, .dma_b = -1 };

/**
 * @brief The program's entry for the trigger.
 *
 * @param r  The request.
 * @return   The entry's offset in the program.
 */
static uint entry_of(const la_req_t *r)
{
    const bool level = r->trig.kind == LA_TRIG_LEVEL;
    const bool high = r->trig.level != 0u;
    if (r->mode == LA_MODE_EDGE) {
        if (level) {
            return high ? la_edge_offset_high : la_edge_offset_low;
        }
        return la_edge_offset_start;
    }
    /* la_raw4 and la_raw8 have their entries at the same offsets. */
    _Static_assert(la_raw4_offset_start == la_raw8_offset_start
                   && la_raw4_offset_edge == la_raw8_offset_edge
                   && la_raw4_offset_high == la_raw8_offset_high
                   && la_raw4_offset_low == la_raw8_offset_low,
                   "raw entries");
    if (level) {
        return high ? la_raw4_offset_high : la_raw4_offset_low;
    }
    return r->trig.kind == LA_TRIG_EDGE ? la_raw4_offset_edge
                                        : la_raw4_offset_start;
}

/**
 * @brief The edge mode's two chained channels, A started; it waits for the
 *        FIFO.
 */
static void edge_dma(void)
{
    const uint a = (uint)s_cap.dma_a;
    const uint b = (uint)s_cap.dma_b;
    for (uint i = 0u; i < LA_CAP_RING_EVENTS; ++i) {
        s_stage.stamps[i] = 0u;
        s_stage.states[i] = 0u;
    }
    dma_channel_config ca = dma_channel_get_default_config(a);
    channel_config_set_transfer_data_size(&ca, DMA_SIZE_32);
    channel_config_set_read_increment(&ca, false);
    channel_config_set_write_increment(&ca, true);
    channel_config_set_ring(&ca, true, RING_BITS);
    channel_config_set_dreq(&ca, pio_get_dreq(s_cap.pio, s_cap.sm, false));
    channel_config_set_chain_to(&ca, b);
    dma_channel_configure(a, &ca, s_stage.states, &s_cap.pio->rxf[s_cap.sm],
                          1u, false);

    dma_channel_config cb = dma_channel_get_default_config(b);
    channel_config_set_transfer_data_size(&cb, DMA_SIZE_32);
    channel_config_set_read_increment(&cb, false);
    channel_config_set_write_increment(&cb, true);
    channel_config_set_ring(&cb, true, RING_BITS);
    channel_config_set_chain_to(&cb, a);
    dma_channel_configure(b, &cb, s_stage.stamps, &timer0_hw->timerawl, 1u,
                          false);
    dma_channel_start(a);
}

/**
 * @brief The raw mode's channel into the buffer, started.
 *
 * @param buf  The capture buffer.
 */
static void raw_dma(void *buf)
{
    const uint a = (uint)s_cap.dma_a;
    dma_channel_config ca = dma_channel_get_default_config(a);
    channel_config_set_transfer_data_size(&ca, DMA_SIZE_32);
    channel_config_set_read_increment(&ca, false);
    channel_config_set_write_increment(&ca, true);
    channel_config_set_dreq(&ca, pio_get_dreq(s_cap.pio, s_cap.sm, false));
    dma_channel_configure(a, &ca, buf, &s_cap.pio->rxf[s_cap.sm],
                          s_cap.words, true);
}

/**
 * @brief The state machine on the plan, at the trigger's entry, not
 *        enabled.
 *
 * @param p  The plan.
 * @param r  The request.
 */
static void sm_setup(const la_plan_t *p, const la_req_t *r)
{
    pio_sm_config c;
    if (!s_cap.raw) {
        c = la_edge_program_get_default_config(s_cap.off);
    } else if (s_cap.prog == &la_raw4_program) {
        c = la_raw4_program_get_default_config(s_cap.off);
    } else {
        c = la_raw8_program_get_default_config(s_cap.off);
    }
    sm_config_set_in_pin_base(&c, p->span_base);
    sm_config_set_in_pin_count(&c, p->span_width);
    if (r->trig.kind == LA_TRIG_LEVEL) {
        sm_config_set_jmp_pin(&c, r->trig.gpio);
    }
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);
    /* Raw: right shift, a push at 32 bits; edge: `mov isr` and `push`. */
    sm_config_set_in_shift(&c, true, s_cap.raw, 32u);
    sm_config_set_clkdiv_int_frac8(&c, s_cap.raw ? p->divider : 1u, 0u);
    pio_sm_init(s_cap.pio, s_cap.sm, s_cap.off + entry_of(r), &c);
    s_cap.pio->fdebug = 1u << (PIO_FDEBUG_RXSTALL_LSB + s_cap.sm);
}

la_start_t la_cap_start(const la_plan_t *p, const la_req_t *r, void *buf,
                        la_ring_t *ring)
{
    if (p == NULL || r == NULL || ring == NULL || s_cap.open) {
        return LA_START_NO_PIO;
    }
    const bool raw = r->mode == LA_MODE_RAW;
    const pio_program_t *prog = !raw ? &la_edge_program
                                : (p->sample_bits == 4u ? &la_raw4_program
                                                        : &la_raw8_program);
    PIO pio;
    uint sm;
    uint off;
    if (!pio_claim_free_sm_and_add_program_for_gpio_range(
            prog, &pio, &sm, &off, p->span_base, p->span_width, true)) {
        return LA_START_NO_PIO;
    }
    const int a = dma_claim_unused_channel(false);
    const int b = raw ? -1 : dma_claim_unused_channel(false);
    if (a < 0 || (!raw && b < 0)) {
        if (a >= 0) {
            dma_channel_unclaim((uint)a);
        }
        if (b >= 0) {
            dma_channel_unclaim((uint)b);
        }
        pio_remove_program_and_unclaim_sm(prog, pio, sm, off);
        return LA_START_NO_DMA;
    }
    s_cap.open = true;
    s_cap.raw = raw;
    s_cap.pio = pio;
    s_cap.sm = sm;
    s_cap.off = off;
    s_cap.prog = prog;
    s_cap.dma_a = a;
    s_cap.dma_b = b;
    s_cap.bits = p->sample_bits;
    s_cap.words = raw ? (uint32_t)(((uint64_t)p->capacity * p->sample_bits)
                                   / 32u)
                      : 0u;
    sm_setup(p, r);
    if (raw) {
        raw_dma(buf);
    } else {
        edge_dma();
        ring->stamps = s_stage.stamps;
        ring->states = s_stage.states;
        ring->size = LA_CAP_RING_EVENTS;
        ring->live = false;
    }
    pio_sm_set_enabled(pio, sm, true);
    return LA_START_OK;
}

uint32_t la_cap_head(void)
{
    if (!s_cap.open) {
        return 0u;
    }
    if (s_cap.raw) {
        const uint32_t left = dma_channel_hw_addr((uint)s_cap.dma_a)
                                  ->transfer_count
                              & DMA_CH0_TRANS_COUNT_COUNT_BITS;
        const uint32_t done = s_cap.words - (left < s_cap.words
                                                 ? left : s_cap.words);
        return (uint32_t)(((uint64_t)done * 32u) / s_cap.bits);
    }
    const uint32_t w = (uint32_t)dma_channel_hw_addr((uint)s_cap.dma_b)
                           ->write_addr;
    return ((w - (uint32_t)(uintptr_t)s_stage.stamps) / 4u)
           & (LA_CAP_RING_EVENTS - 1u);
}

/**
 * @brief Whether a channel took a bus error since the last call; the
 *        error's bits cleared.  A channel that errs stops, and every state
 *        after it is lost.
 *
 * @param ch  The channel, or -1.
 * @return    true when it did.
 */
static bool dma_erred(int ch)
{
    if (ch < 0) {
        return false;
    }
    const uint32_t ctrl = dma_hw->ch[(uint)ch].al1_ctrl;
    if ((ctrl & DMA_CH0_CTRL_TRIG_AHB_ERROR_BITS) == 0u) {
        return false;
    }
    /* READ_ERROR and WRITE_ERROR clear on a write of 1: the word written
     * back, through the alias that does not trigger, clears what is set
     * and changes nothing else. */
    dma_hw->ch[(uint)ch].al1_ctrl = ctrl;
    return true;
}

bool la_cap_stalled(void)
{
    if (!s_cap.open) {
        return false;
    }
    /* Each source of a lost state, all read and cleared in one call. */
    bool lost = dma_erred(s_cap.dma_a);
    lost = dma_erred(s_cap.dma_b) || lost;
    const uint32_t bit = 1u << (PIO_FDEBUG_RXSTALL_LSB + s_cap.sm);
    if ((s_cap.pio->fdebug & bit) != 0u) {
        s_cap.pio->fdebug = bit;
        lost = true;
    }
    return lost;
}

/**
 * @brief A channel stopped: its enable cleared before the abort, so a
 *        chained trigger cannot start it again (RP2350-E5).
 *
 * @param ch  The channel, or -1.
 */
static void dma_stop(int ch)
{
    if (ch < 0) {
        return;
    }
    hw_clear_bits(&dma_hw->ch[(uint)ch].al1_ctrl, DMA_CH0_CTRL_TRIG_EN_BITS);
}

void la_cap_halt(void)
{
    if (!s_cap.open) {
        return;
    }
    pio_sm_set_enabled(s_cap.pio, s_cap.sm, false);
    dma_stop(s_cap.dma_a);
    dma_stop(s_cap.dma_b);
    dma_channel_abort((uint)s_cap.dma_a);
    if (s_cap.dma_b >= 0) {
        dma_channel_abort((uint)s_cap.dma_b);
    }
}

void la_cap_release(void)
{
    if (!s_cap.open) {
        return;
    }
    la_cap_halt();
    pio_sm_clear_fifos(s_cap.pio, s_cap.sm);
    pio_sm_restart(s_cap.pio, s_cap.sm);
    pio_remove_program_and_unclaim_sm(s_cap.prog, s_cap.pio, s_cap.sm,
                                      s_cap.off);
    dma_channel_unclaim((uint)s_cap.dma_a);
    if (s_cap.dma_b >= 0) {
        dma_channel_unclaim((uint)s_cap.dma_b);
    }
    s_cap.open = false;
    s_cap.dma_a = -1;
    s_cap.dma_b = -1;
}

uint32_t la_cap_now_us(void)
{
    return time_us_32();
}

void la_cap_pad_save(uint8_t gpio, la_pad_t *pad)
{
    pad->ctrl = io_bank0_hw->io[gpio].ctrl;
    pad->pad = pads_bank0_hw->io[gpio];
    pad->out = gpio_get_out_level(gpio) ? 1u : 0u;
}

void la_cap_pad_take(uint8_t gpio, la_pull_t pull)
{
    /* The output enable off first: the pad never drives on the way. */
    gpio_set_dir(gpio, GPIO_IN);
    gpio_set_function(gpio, GPIO_FUNC_SIO);
    gpio_set_pulls(gpio, pull == LA_PULL_UP, pull == LA_PULL_DOWN);
}

bool la_cap_pad_driven(uint8_t gpio)
{
    return gpio_get_function(gpio) != GPIO_FUNC_SIO || gpio_is_dir_out(gpio)
           || (io_bank0_hw->io[gpio].ctrl & IO_BANK0_GPIO0_CTRL_OEOVER_BITS)
                  != 0u;
}

void la_cap_pad_restore(uint8_t gpio, const la_pad_t *pad)
{
    gpio_put(gpio, pad->out != 0u);
    io_bank0_hw->io[gpio].ctrl = pad->ctrl;
    pads_bank0_hw->io[gpio] = pad->pad;
}

bool la_cap_pad_blind(uint8_t gpio)
{
    const uint32_t v = pads_bank0_hw->io[gpio];
    return (v & PADS_BANK0_GPIO0_IE_BITS) == 0u
           || (v & PADS_BANK0_GPIO0_ISO_BITS) != 0u;
}
