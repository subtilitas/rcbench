/**
 * @file rpbb_adc.c
 * @brief On-chip ADC sequence by DMA (rpbb_adc.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_adc.h"

#include "hardware/adc.h"
#include "hardware/dma.h"
#include "hardware/pwm.h"

#include "rpbb_hwseq.h"
#include "rpbb_pins.h"
#include "rpbb_pwm.h"

/** @brief CS words of the slot table, aligned for a 64-byte DMA ring. */
static uint32_t s_cs[RPBB_ADC_RING] __attribute__((aligned(64)));
/** @brief Result ring, aligned for a 32-byte DMA ring. */
static volatile uint16_t s_ring[RPBB_ADC_RING] __attribute__((aligned(32)));
/** @brief FIFO reader DMA channel. */
static int s_rd;

_Static_assert(RPBB_GPIO_VIN_SENSE == 40 && RPBB_GPIO_NTC2 == 47 &&
                   RPBB_GPIO_TRIP_V2 == 42,
               "ADC inputs on GPIO40 to GPIO47, GPIO42 digital");

void rpbb_adc_init(void)
{
    adc_init();
    for (unsigned g = RPBB_GPIO_VIN_SENSE; g <= RPBB_GPIO_NTC2; ++g) {
        /* GPIO42 is TRIP_V2: adc_gpio_init() would turn off its input */
        if (g != RPBB_GPIO_TRIP_V2) {
            adc_gpio_init(g);
        }
    }
    /* FIFO on, DMA request at 1 entry, error flag in bit 15, 12 bits */
    adc_fifo_setup(true, true, 1, true, false);
    adc_fifo_drain();
    for (unsigned i = 0; i < RPBB_ADC_RING; ++i) {
        s_cs[i] = ADC_CS_EN_BITS | ADC_CS_START_ONCE_BITS |
                  ((uint32_t)rpbb_adc_slots[i] << ADC_CS_AINSEL_LSB);
        s_ring[i] = 0;
    }

    s_rd = dma_claim_unused_channel(true);
    dma_channel_config r = dma_channel_get_default_config((uint)s_rd);
    channel_config_set_transfer_data_size(&r, DMA_SIZE_16);
    channel_config_set_read_increment(&r, false);
    channel_config_set_write_increment(&r, true);
    channel_config_set_ring(&r, true, 5); /* 16 x 2 bytes */
    channel_config_set_dreq(&r, DREQ_ADC);
    dma_channel_configure((uint)s_rd, &r, s_ring, &adc_hw->fifo,
                          dma_encode_endless_transfer_count(), true);

    const int wr = dma_claim_unused_channel(true);
    dma_channel_config w = dma_channel_get_default_config((uint)wr);
    channel_config_set_transfer_data_size(&w, DMA_SIZE_32);
    channel_config_set_read_increment(&w, true);
    channel_config_set_write_increment(&w, false);
    channel_config_set_ring(&w, false, 6); /* 16 x 4 bytes */
    channel_config_set_dreq(&w, pwm_get_dreq(RPBB_PWM_SLICE_ADC));
    dma_channel_configure((uint)wr, &w, &adc_hw->cs, s_cs,
                          dma_encode_endless_transfer_count(), true);
}

unsigned rpbb_adc_write_index(void)
{
    const uint32_t a = dma_channel_hw_addr((uint)s_rd)->write_addr;
    return (unsigned)((a - (uint32_t)(uintptr_t)s_ring) / sizeof(uint16_t)) &
           (RPBB_ADC_RING - 1u);
}

const volatile uint16_t *rpbb_adc_ring(void)
{
    return s_ring;
}
