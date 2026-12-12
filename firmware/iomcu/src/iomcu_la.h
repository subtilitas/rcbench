/**
 * @file
 * @brief The logic analyser's pages, LA_CTL and LA_DATA (since 4.43), in the
 *        LA image (rcbench-iomcu-la) only; the normal images refuse both
 *        with BAD_PAGE.  la_page.h holds the rules, la_page_run.h the source
 *        on the session of la_hw.c.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef IOMCU_LA_H
#define IOMCU_LA_H

#include <stdint.h>

#include "la_page.h"

/** @brief The pages on la_hw_run()'s session; after la_hw_init(). */
void lap_init(void);

/**
 * @brief Reads LA_CTL.
 * @param ctx Unused.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void lap_ctl_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);

/**
 * @brief Writes LA_CTL.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @param g   The image's gate: an ARM asked on CONTROL, an update.
 * @return 0, or a link_nack_t.
 */
uint8_t lap_ctl_write(uint8_t off, uint8_t n, const uint16_t *in,
                      const la_gate_t *g);

/**
 * @brief Reads LA_DATA.
 * @param ctx Unused.
 * @param off First register.
 * @param n   Registers.
 * @param out Receives them.
 */
void lap_data_read(void *ctx, uint8_t off, uint8_t n, uint16_t *out);

/**
 * @brief Writes LA_DATA.
 * @param ctx Unused.
 * @param off First register.
 * @param n   Registers.
 * @param in  Their values.
 * @return 0, or a link_nack_t.
 */
uint8_t lap_data_write(void *ctx, uint8_t off, uint8_t n, const uint16_t *in);

#endif /* IOMCU_LA_H */
