/**
 * @file rpbb_hwseq.c
 * @brief DMA ring arithmetic of the rpbb hardware layer (rpbb_hwseq.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "rpbb_hwseq.h"

const uint8_t rpbb_adc_slots[RPBB_ADC_RING] = {
    RPBB_AIN_ISNS1, RPBB_AIN_ISNS2, RPBB_AIN_VOUT1, RPBB_AIN_VIN,
    RPBB_AIN_ISNS1, RPBB_AIN_ISNS2, RPBB_AIN_VOUT2, RPBB_AIN_NTC1,
    RPBB_AIN_ISNS1, RPBB_AIN_ISNS2, RPBB_AIN_VOUT1, RPBB_AIN_VIN,
    RPBB_AIN_ISNS1, RPBB_AIN_ISNS2, RPBB_AIN_VOUT2, RPBB_AIN_NTC2,
};

void rpbb_adcseq_init(rpbb_adcseq_t *s)
{
    s->next = 0;
    s->started = false;
    s->lost = false;
    s->late = 0;
}

bool rpbb_adcseq_take(rpbb_adcseq_t *s, unsigned write_idx,
                      const volatile uint16_t *ring, rpbb_adc_codes_t *out)
{
    out->fresh = 0;
    if (s->lost) {
        return false;
    }
    if (!s->started) {
        s->started = true;
        return true;
    }
    const unsigned waiting = (write_idx - s->next) & (RPBB_ADC_RING - 1u);
    if (waiting < RPBB_ADC_PER_TICK || waiting > RPBB_ADC_MAX_WAITING) {
        s->lost = true;
        return false;
    }
    uint16_t v[RPBB_ADC_PER_TICK];
    for (unsigned i = 0; i < RPBB_ADC_PER_TICK; ++i) {
        v[i] = ring[(s->next + i) & (RPBB_ADC_RING - 1u)];
        if (v[i] & RPBB_ADC_ERR_BIT) {
            s->lost = true;
            return false;
        }
    }
    for (unsigned i = 0; i < RPBB_ADC_PER_TICK; ++i) {
        const uint8_t ch = rpbb_adc_slots[(s->next + i) & (RPBB_ADC_RING - 1u)];
        out->code[ch] = (uint16_t)(v[i] & 0x0FFFu);
        out->fresh = (uint8_t)(out->fresh | (1u << ch));
    }
    if (waiting > RPBB_ADC_PER_TICK) {
        ++s->late;
    }
    s->next = (uint8_t)((s->next + RPBB_ADC_PER_TICK) & (RPBB_ADC_RING - 1u));
    return true;
}

unsigned rpbb_cc_fill_start(unsigned read_idx, bool *late)
{
    const unsigned r = read_idx & (RPBB_CC_RING - 1u);
    *late = (r & (RPBB_CC_HALF - 1u)) != 0u;
    return r < RPBB_CC_HALF ? RPBB_CC_HALF : 0u;
}
