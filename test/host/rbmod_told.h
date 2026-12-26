/**
 * @file
 * @brief The rbmod carrier's IOmcu as the UI tests need it: its version read
 *        from the BOARD page, so a port of J1 has its position.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "carrier_rev.h"
#include "out_bind.h"

/**
 * @brief The version in force told by the IOmcu, the bench at rest.
 */
static inline void rbmod_told(void)
{
    carrier_rev_feed((board_rev_view_t){ BOARD_REV_READY,
                                         outbind_rbmod_rev(), true }, false);
}

/**
 * @brief The version not read: @p st BOARD_REV_NONE, or BOARD_REV_OLD for an
 *        IOmcu of protocol 4.48 to 4.60, which numbers its ports as V2.
 * @param st how the page stands
 */
static inline void rbmod_untold(board_rev_state_t st)
{
    carrier_rev_feed((board_rev_view_t){
                         st, st == BOARD_REV_OLD ? OUTBIND_RBMOD_V2 : 0u, false },
                     false);
}
