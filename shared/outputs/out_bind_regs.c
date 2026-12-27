/**
 * @file
 * @brief A board as the registers of its link pages: the CATALOG page's pins,
 *        the other pads and the shape.  See out_bind.h; out_bind.c reads the
 *        same pages back.
 *
 * SPDX-License-Identifier: MIT
 */

#include "out_bind.h"

#include <stddef.h>

#include "link_pages_pins.h"

/**
 * @brief The catalogue page's code for a held pin's kind of holder.  The
 *        page has no name for a signal: a named one reads LINK_PIN_OTHER.
 *
 * @param holder  The kind.
 * @return        The code, never LINK_PIN_FREE.
 */
static uint8_t hold_code(outbind_holder_t holder)
{
    switch (holder) {
    case OUTBIND_HOLD_HEARTBEAT: return (uint8_t)LINK_PIN_HEARTBEAT;
    case OUTBIND_HOLD_CAN:       return (uint8_t)LINK_PIN_CAN;
    case OUTBIND_HOLD_FLASH:     return (uint8_t)LINK_PIN_FLASH;
    case OUTBIND_HOLD_DEBUG:     return (uint8_t)LINK_PIN_DEBUG;
    case OUTBIND_HOLD_SENSOR:    return (uint8_t)LINK_PIN_SENSOR;
    case OUTBIND_HOLD_NONE:
    case OUTBIND_HOLD_NAMED:
    case OUTBIND_HOLD_IN_USE:
        break;
    }
    return (uint8_t)LINK_PIN_OTHER;
}

void outbind_board_to_regs(const outbind_board_t *board, uint16_t *regs)
{
    if (regs == NULL) {
        return;
    }
    /* Cleared first, so a slot past the board's pins carries pad 0 and says
     * there is no pin there. */
    for (unsigned i = 0; i < LINK_CAT_COUNT; ++i) {
        regs[i] = 0u;
    }
    if (board == NULL) {
        return;
    }
    for (uint8_t i = 0; i < board->count && i < LINK_CAT_PINS; ++i) {
        /*
         * The group, not the signal.  "CAN CS" and "CAN MOSI" are both the
         * link to the panel as far as an operator choosing an output pin is
         * concerned, and the wire has four bits.
         */
        uint8_t hold = LINK_PIN_FREE;
        if (board->pins[i].reserved) {
            hold = hold_code((outbind_holder_t)board->pins[i].holder);
        }
        regs[i] = LINK_CAT_OF(board->pins[i].gpio, board->pins[i].pad, hold);
    }
}

void outbind_pads_to_regs(const outbind_board_t *board, uint16_t *regs)
{
    if (regs == NULL) {
        return;
    }
    for (unsigned i = 0; i < LINK_PAD_COUNT; ++i) {
        regs[i] = 0u;
    }
    if (board == NULL || board->pads == NULL) {
        return;
    }
    for (uint8_t i = 0; i < board->pad_count && i < LINK_PAD_SLOTS; ++i) {
        regs[i] = LINK_PAD_OF(board->pads[i].pad, board->pads[i].kind,
                              board->pads[i].decivolts);
    }
}

void outbind_shape_to_regs(const outbind_board_t *board, uint16_t *regs)
{
    if (regs == NULL) {
        return;
    }
    for (unsigned i = 0; i < LINK_SH_COUNT; ++i) {
        regs[i] = 0u;
    }
    if (board == NULL || board->shape == NULL) {
        return;             /* a board with no shape says so with zeroes */
    }
    const outbind_shape_t *sh = board->shape;
    regs[LINK_SH_WIDTH_CMM]  = sh->width_cmm;
    regs[LINK_SH_HEIGHT_CMM] = sh->height_cmm;
    regs[LINK_SH_LAYOUT]     = LINK_SH_LAYOUT_OF(sh->corner, sh->per_side);
    regs[LINK_SH_PITCH_CMM]  = sh->pitch_cmm;
    regs[LINK_SH_INSET_CMM]  = sh->inset_cmm;
}
