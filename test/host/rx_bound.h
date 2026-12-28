/**
 * @file
 * @brief The outputs of a pass-through test: a binding read, and the map of
 *        one output, without which PASS-THROUGH ON is refused.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RX_BOUND_H
#define RX_BOUND_H

#include <string.h>

#include "out_bind.h"
#include "outputs_screen.h"
#include "settings.h"

/**
 * @brief Reads a board with GPIO 13, bank channel 0, on SERVO PWM.
 * @param state the reading's state; anything but BIND_READ_OK is no reading
 */
static inline void rx_bound_read(bind_read_t state)
{
    bind_reading_t r;

    memset(&r, 0, sizeof(r));
    outbind_init(&r.bind);
    outbind_set_board(&r.bind, OUTBIND_BOARD_PICO_HEADER);
    for (uint8_t p = 1u; p < OUTBIND_PROTOS; ++p) {
        if (strcmp(outbind_protos()[p].name, "SERVO PWM") == 0) {
            outbind_set_proto(&r.bind, p);
        }
    }
    (void)outbind_toggle(&r.bind,
                         outbind_index_of(OUTBIND_BOARD_PICO_HEADER, 13u));
    r.state = state;
    outputs_screen_set_reading(&r);
}

/** @brief That board read, and its output on receiver channel 1. */
static inline void rx_bound_mapped(void)
{
    rx_bound_read(BIND_READ_OK);
    settings_set(SET_RXP_MAP0, 1.0f);
}

#endif /* RX_BOUND_H */
