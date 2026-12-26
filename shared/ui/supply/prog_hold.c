/**
 * @file
 * @brief Which programmers hold a pin.  See prog_hold.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog_hold.h"

#include "prog5v_box.h"

bool prog_hold_bench(const prog_hold_t h[PROG_HOLD_COUNT])
{
    for (unsigned i = 0u; i < (unsigned)PROG_HOLD_COUNT; ++i) {
        if (h[i].held && i != (unsigned)PROG_HOLD_NODE) {
            return true;
        }
    }
    return false;
}

bool prog_hold_esc(const prog_hold_t h[PROG_HOLD_COUNT])
{
    bool any = false;

/// @cond X_MACRO
#define ESC_HOLDS(name, NAME, panel, kind, wait) \
    any = any || (h[PROG_HOLD_##NAME].held && (kind) == PROG_KIND_ESC);
    PROG_FAMILIES(ESC_HOLDS)
#undef ESC_HOLDS
/// @endcond
    return any;
}

uint8_t prog_hold_band(const prog_hold_t h[PROG_HOLD_COUNT])
{
    bool some = false;

    for (unsigned i = 0u; i < (unsigned)PROG_HOLD_COUNT; ++i) {
        if (!h[i].held) {
            continue;
        }
        if (h[i].port >= 0 && h[i].port < 4) {
            return (uint8_t)h[i].port;
        }
        some = true;
    }
    return some ? (uint8_t)PROG5V_HELD_SOME : (uint8_t)PROG5V_HELD_NONE;
}

uint8_t prog_hold_supply(const prog_hold_t h[PROG_HOLD_COUNT], bool some)
{
    const uint8_t port = prog_hold_bench(h) ? prog_hold_band(h)
                                            : (uint8_t)PROG5V_HELD_NONE;

    return port == (uint8_t)PROG5V_HELD_NONE && some
               ? (uint8_t)PROG5V_HELD_SOME : port;
}
