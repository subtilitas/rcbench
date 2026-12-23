/**
 * @file kst_far.h
 * @brief The KST programmer of a bench whose servo is no KST, for a suite
 *        that has the Hitec bench's rig (hitec_prog_rig.h) in its own
 *        translation unit: kst_rig.h's IOmcu port, link and control task
 *        behind the panel's KST model, and a line nothing answers on.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief The KST programmer afresh, its port in PWM, a PD mini that
 *         answers. */
void kst_far_fresh(void);

/** @brief 1ms of it. */
void kst_far_ms(void);

/** @brief Whether it holds the port. */
bool kst_far_busy(void);

/** @brief The voltage on its page: the person's, a run's in its session.
 *  @return it, mV */
uint16_t kst_far_page_mv(void);

/** @brief The operations it started since kst_far_fresh(). */
unsigned kst_far_starts(void);
