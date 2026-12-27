/**
 * @file
 * @brief One byte, or a loss, of the receiver line given to a pass-through as
 *         rx_port.c gives it on the IOmcu: to its decoder (rx_frames.h).
 *
 * The suites of rx_pass.c call these.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RX_PASS_TAP_H
#define RX_PASS_TAP_H

#include "rx_pass.h"

__attribute__((unused)) static void rx_pass_tap(rx_pass_t *p,
                                                const rxu_ev_t *ev,
                                                uint32_t ms)
{
    (void)rx_frames_tap(p != NULL ? &p->mem : NULL, ev, ms, 0u);
}

__attribute__((unused)) static void rx_pass_tap_lost(rx_pass_t *p)
{
    rx_frames_tap_lost(p != NULL ? &p->mem : NULL);
}

#endif /* RX_PASS_TAP_H */
