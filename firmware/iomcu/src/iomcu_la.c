/**
 * @file
 * @brief The logic analyser's pages, LA_CTL and LA_DATA (since 4.43), on
 *        every board.  la_page.h holds the rules; this file reads the bank
 *        and the update into them.
 *
 * The pages start without a capture source: they read LINK_LA_IDLE and
 * refuse ARM with LINK_LA_REF_NO_SOURCE until lap_source() names one.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu.h"

#include "la_page.h"

/** @brief The pages. */
static la_page_t s_la;

/**
 * @brief The bench as the pages judge it: ARMED or asked to arm, and the
 *        update.
 *
 * @param arm_now  The bank's arm this pass.
 * @return         The gate.
 */
static la_gate_t lap_gate(bool arm_now)
{
    const la_gate_t g = {
        .armed = arm_now || outputs_driving(&s_outputs)
                 || s_state.control[LINK_CT_ARM] != 0u,
        .update = update_hw_holds_arm(),
    };
    return g;
}

void lap_init(void)
{
    la_page_init(&s_la, NULL);
}

void lap_source(const la_src_t *src)
{
    la_page_source(&s_la, src);
}

void lap_service(bool arm_now)
{
    const la_gate_t g = lap_gate(arm_now);
    la_page_service(&s_la, &g);
}

void lap_ctl_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    la_page_ctl_read(&s_la, off, n, out);
}

uint8_t lap_ctl_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    /* An ARM served earlier in this batch of frames counts. */
    const la_gate_t g = lap_gate(false);
    return la_page_ctl_write(&s_la, off, n, in, &g);
}

void lap_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    la_page_data_read(&s_la, off, n, out);
}

uint8_t lap_data_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in)
{
    (void)ctx;
    return la_page_data_write(&s_la, off, n, in);
}
