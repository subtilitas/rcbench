/**
 * @file
 * @brief The output bank's fed and muted channels: what the pass-through of a
 *        receiver's bus commands (rx_pass.h) takes from the bank and gives
 *        back.  A file of its own, so an image whose board has no
 *        pass-through (rsn9, 2MB flash in the package and no spare RAM text)
 *        does not link it.
 *
 * SPDX-License-Identifier: MIT
 */

#include "outputs.h"

#include <stddef.h>

void outputs_set_fed(outputs_t *o, uint16_t mask, uint32_t now_ms)
{
    if (o == NULL) {
        return;
    }
    const uint16_t left = (uint16_t)(o->fed & ~mask);
    const uint16_t joined = (uint16_t)(mask & ~o->fed);
    for (unsigned k = 0; k < 16u; ++k) {
        if ((joined & (1u << k)) != 0u) {
            /* The bench's last command is not the receiver's: it starts at
             * rest and takes the receiver's first value. */
            out_channel_t *c = &o->channel[k];
            c->command = c->rest;
            c->slew_rem = 0u;
            c->last_command_ms = now_ms;
        }
        if ((left & (1u << k)) != 0u) {
            out_channel_t *c = &o->channel[k];
            c->command = c->rest;
            c->actual = c->rest;
            c->slew_rem = 0u;
            c->last_command_ms = now_ms;
        }
    }
    o->fed = mask;
}

void outputs_set_muted(outputs_t *o, uint16_t mask)
{
    if (o != NULL) {
        o->muted = mask;
    }
}

bool outputs_feed(outputs_t *o, uint8_t ch, uint16_t command, uint32_t now_ms)
{
    if (o == NULL || ch >= 16u || (o->fed & (1u << ch)) == 0u) {
        return false;
    }
    if (command > OUT_SPAN) {
        command = OUT_SPAN;
    }
    o->channel[ch].command = command;
    o->channel[ch].last_command_ms = now_ms;
    return true;
}
