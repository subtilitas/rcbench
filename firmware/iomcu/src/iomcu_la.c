/**
 * @file
 * @brief The logic analyser's pages, LA_CTL and LA_DATA, in the LA image:
 *        la_page.c's rules over the session la_hw.c runs (la_page_run.c).
 *
 * See iomcu_la.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "iomcu_la.h"

#include "la_hw.h"
#include "la_page_run.h"

/** @brief The pages. */
static la_page_t s_la;
/** @brief Their source on the session. */
static la_page_run_t s_src;

void lap_init(void)
{
    la_page_init(&s_la, la_page_run_init(&s_src, la_hw_run()));
}

void lap_ctl_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out)
{
    (void)ctx;
    la_page_ctl_read(&s_la, off, n, out);
}

uint8_t lap_ctl_write(uint8_t off, uint8_t n, const uint16_t *in,
                      const la_gate_t *g)
{
    return la_page_ctl_write(&s_la, off, n, in, g);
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
