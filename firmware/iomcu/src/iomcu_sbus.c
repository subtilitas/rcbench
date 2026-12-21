/**
 * @file
 * @brief The SBUS_CTL page; see iomcu.h for the other files.
 *
 * The page holds the two digital channels and the scale of the S.BUS frames and reports the
 * renderer's frame counts.  The output itself is an OUTPUTS slot with the
 * S.BUS driver (shared/outputs/out_render.c, protocols/sbus/rp2350): this
 * file starts, stops and arms nothing.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"

#if IOMCU_SBUS

void sbus_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    sbus_page_read(&s_sbus_page, outputs_hw_sbus_frames(),
                   outputs_hw_sbus_not_sent(), off, n, out);
}

uint8_t sbus_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    const uint8_t nack = sbus_page_write(&s_sbus_page, off, n, in, bank_armed(&s_state));
    if (nack == 0u) {
        /* From the next frame on: the renderer builds each frame afresh. */
        outputs_hw_sbus_flags(sbus_page_flag_byte(&s_sbus_page));
        outputs_hw_sbus_scale(sbus_page_scale(&s_sbus_page));
        /* And the sweep and the hold command the servo SERVO names. */
        servo_target_apply();
    }
    return nack;
}

#endif
