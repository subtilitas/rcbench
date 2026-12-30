/**
 * @file
 * @brief The rbmod carrier's plugs as its layout has them, written out once
 *        more for the suites that pick a row of a list: row n of a list of
 *        ports is J1-n, and the pick drives that plug's GPIO.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdint.h>

#include "link_version.h"
#include "out_bind.h"
#include "prog_choice.h"
#include "rbmod_told.h"
#include "ui_board.h"

/** @brief The GPIOs of J1-1 to J1-4, V1 then V2. */
static const uint8_t k_pick_j1[2][4] = { { 14u, 13u, 0u, 15u },
                                         { 15u, 14u, 13u, 0u } };

/** @brief The carrier of version @p rev beside this panel, told. */
static inline void pick_carrier(uint8_t rev)
{
    ui_board_set((uint16_t)OUTBIND_BOARD_RBMOD);
    prog_choice_set_far_minor(LINK_PROTOCOL_MINOR);
    outbind_rbmod_rev_set(rev);
    rbmod_told();
}

/** @brief No board, and V2 in force, as a suite starts. */
static inline void pick_done(void)
{
    outbind_rbmod_rev_set(OUTBIND_RBMOD_V2);
    rbmod_untold(BOARD_REV_NONE);
    prog_choice_set_far_minor(0u);
    ui_board_set((uint16_t)OUTBIND_BOARD_UNKNOWN);
}

/** @brief The GPIO the IOmcu drives for the link's port @p port, from 1: its
 *         own table (outbind_roles()), which no list goes through. */
static inline uint8_t pick_gpio(unsigned port)
{
    return port >= 1u && port <= 4u
               ? outbind_roles((uint16_t)OUTBIND_BOARD_RBMOD)->prog[port - 1u]
               : 0xFFu;
}
