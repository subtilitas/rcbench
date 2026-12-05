/**
 * @file rpbb_pwm.c
 * @brief PWM slices, compare DMA rings and leg enable lines (rpbb_pwm.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_pwm.h"

#include "hardware/dma.h"
#include "hardware/gpio.h"
#include "hardware/pwm.h"
#include "hardware/structs/sio.h"

#include "rpbb_hwseq.h"
#include "rpbb_mod.h"
#include "rpbb_pins.h"

/** @brief Tick slice TOP: 4 PWM periods minus 1, free-running. */
#define TICK_TOP (RPBB_TICK_CLKS - 1u)
/** @brief Tick slice counter preset: first wrap after 374 cycles. */
#define TICK_PRESET (RPBB_TICK_CLKS - RPBB_PERIOD_CLKS)

_Static_assert(TICK_TOP == 1495u, "tick slice TOP");
_Static_assert(TICK_PRESET == 1122u, "tick slice preset");
_Static_assert(RPBB_PWM_SLICE_CONV1 == 0 && RPBB_PWM_SLICE_CONV2 == 1 &&
                   RPBB_PWM_SLICE_CONV2B == 5,
               "converter slices");

/** @brief Compare DMA channels: slice and ring of each. */
#define N_CC_DMA 3u
/** @brief Slice each compare DMA channel writes. */
static const unsigned k_cc_slice[N_CC_DMA] = {
    RPBB_PWM_SLICE_CONV1, RPBB_PWM_SLICE_CONV2, RPBB_PWM_SLICE_CONV2B};
/** @brief Ring (converter) each compare DMA channel reads. */
static const unsigned k_cc_ring[N_CC_DMA] = {0, 1, 1};

/** @brief Compare rings, aligned for the DMA ring wrap (32 bytes). */
static uint32_t s_ring[2][RPBB_CC_RING] __attribute__((aligned(32)));
/** @brief Compare DMA channels, k_cc_slice order. */
static int s_dma[N_CC_DMA];

/** @brief OE lines of each converter as a mask. */
static const uint32_t k_oe[2] = {
    (1u << RPBB_GPIO_OE1A) | (1u << RPBB_GPIO_OE1B),
    (1u << RPBB_GPIO_OE2A) | (1u << RPBB_GPIO_OE2B),
};

void rpbb_pwm_init(void)
{
    for (unsigned k = 0; k < 2u; ++k) {
        for (unsigned i = 0; i < RPBB_CC_RING; ++i) {
            s_ring[k][i] = 0;
        }
    }
    for (unsigned n = 0; n < N_CC_DMA; ++n) {
        const unsigned slice = k_cc_slice[n];
        const unsigned k = k_cc_ring[n];
        pwm_config c = pwm_get_default_config();
        pwm_config_set_phase_correct(&c, true);
        pwm_config_set_clkdiv_int(&c, 1);
        pwm_config_set_wrap(&c, RPBB_PWM_TOP);
        pwm_init(slice, &c, false);
        s_dma[n] = dma_claim_unused_channel(true);
        dma_channel_config d = dma_channel_get_default_config((uint)s_dma[n]);
        channel_config_set_transfer_data_size(&d, DMA_SIZE_32);
        channel_config_set_read_increment(&d, true);
        channel_config_set_write_increment(&d, false);
        channel_config_set_ring(&d, false, 5); /* 32-byte read ring */
        channel_config_set_dreq(&d, pwm_get_dreq(slice));
        /* start at word 7: after wrap 4k + 1 the next read is word 0 or 4 */
        dma_channel_configure((uint)s_dma[n], &d, &pwm_hw->slice[slice].cc,
                              &s_ring[k][RPBB_CC_RING - 1u],
                              dma_encode_endless_transfer_count(), true);
    }
    pwm_config a = pwm_get_default_config();
    pwm_config_set_phase_correct(&a, true);
    pwm_config_set_clkdiv_int(&a, 1);
    pwm_config_set_wrap(&a, RPBB_PWM_TOP);
    pwm_init(RPBB_PWM_SLICE_ADC, &a, false);
    /* The safe start left the four leg GPIO SIO outputs, low.  The slices
     * are stopped with compare 0, so each PWM output is low as well: the
     * hand-over to the PWM function keeps the pins low, and OE is high. */
    gpio_set_function(RPBB_GPIO_PWM1A, GPIO_FUNC_PWM);
    gpio_set_function(RPBB_GPIO_PWM1B, GPIO_FUNC_PWM);
    gpio_set_function(RPBB_GPIO_PWM2A, GPIO_FUNC_PWM);
    gpio_set_function(RPBB_GPIO_PWM2B, GPIO_FUNC_PWM);
    pwm_config t = pwm_get_default_config();
    pwm_config_set_clkdiv_int(&t, 1);
    pwm_config_set_wrap(&t, TICK_TOP);
    pwm_init(RPBB_PWM_SLICE_TICK, &t, false);
    pwm_set_counter(RPBB_PWM_SLICE_TICK, TICK_PRESET);
}

void rpbb_pwm_start(void)
{
    pwm_set_mask_enabled((1u << RPBB_PWM_SLICE_CONV1) |
                         (1u << RPBB_PWM_SLICE_CONV2) |
                         (1u << RPBB_PWM_SLICE_CONV2B) |
                         (1u << RPBB_PWM_SLICE_TICK) |
                         (1u << RPBB_PWM_SLICE_ADC));
}

/**
 * @brief Next word compare DMA channel @p n reads in its ring.
 * @param n channel, k_cc_slice order
 * @return 0 to 7
 */
static unsigned cc_read_idx(unsigned n)
{
    const uint32_t read = dma_channel_hw_addr((uint)s_dma[n])->read_addr;
    const uint32_t base = (uint32_t)(uintptr_t)s_ring[k_cc_ring[n]];
    return (unsigned)((read - base) / sizeof(uint32_t)) & (RPBB_CC_RING - 1u);
}

uint32_t *rpbb_pwm_fill_words(unsigned conv, bool *late)
{
    /* converter 1: channel 0; converter 2: channels 1 and 2 (slices 1, 5) */
    const unsigned n = conv == 0u ? 0u : 1u;
    const unsigned idx = cc_read_idx(n);
    const unsigned start = rpbb_cc_fill_start(idx, late);
    if (conv != 0u && cc_read_idx(2u) != idx) {
        *late = true; /* the two slices' channels are a word apart */
    }
    return &s_ring[conv][start];
}

void rpbb_pwm_legs(unsigned conv, bool on)
{
    if (on) {
        sio_hw->gpio_clr = k_oe[conv];
    } else {
        sio_hw->gpio_set = k_oe[conv];
    }
}

void rpbb_pwm_all_legs_off(void)
{
    sio_hw->gpio_set = k_oe[0] | k_oe[1];
}
