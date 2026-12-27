/**
 * @file
 * @brief The window a link read or write may name, as the panel's transport
 *         applies it (link_host.c, start()): 1 to 32 registers that end at
 *         register 31 or before, for the CAN identifier has 5 bits for the
 *         register.
 *
 * A rig that carries a module's exchanges without link_host.c asks this first
 * and answers nothing when it is false, as the control task's exchange does.
 *
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef LINK_WINDOW_H
#define LINK_WINDOW_H

#include <stdbool.h>

#include "link_msg.h"

static inline bool link_window_ok(unsigned off, unsigned n)
{
    return n != 0u && off + n <= (unsigned)LINK_MAX_REGS;
}

#endif /* LINK_WINDOW_H */
