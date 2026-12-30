/**
 * @file
 * @brief Whether the monitors' settings are those of this link-up's board.
 *
 * See sense_gate.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sense_gate.h"

void sense_gate_close(sense_gate_t *g)
{
    (void)atomic_fetch_add(&g->ups, 1u);
}

void sense_gate_pins(sense_gate_t *g, bool known)
{
    if (!known) {
        atomic_store(&g->no_pins, true);
    } else if (atomic_load(&g->no_pins)) {
        sense_gate_close(g);        /* what was published had none */
        atomic_store(&g->no_pins, false);
    }
}

unsigned sense_gate_frame_begin(sense_gate_t *g)
{
    return atomic_load(&g->ups);
}

void sense_gate_frame_end(sense_gate_t *g, unsigned up)
{
    atomic_store(&g->seen, up);
}

bool sense_gate_open(sense_gate_t *g)
{
    return !atomic_load(&g->no_pins)
           && atomic_load(&g->seen) == atomic_load(&g->ups);
}
