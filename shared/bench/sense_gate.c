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
    return atomic_load(&g->seen) == atomic_load(&g->ups);
}
