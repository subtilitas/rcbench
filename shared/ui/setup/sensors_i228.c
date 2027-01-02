/**
 * @file
 * @brief SETUP > SENSORS > INA228's Board row.  See sensors_i228.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "sensors_i228.h"

#include <math.h>
#include <stdio.h>

#include "settings.h"
#include "settings_screen.h"
#include "ui_screen.h"
#include "ui_text.h"

/** @brief SET_INA228_FACTOR's steps in 1. */
#define MILLI 1000.0f

const char *sensors_i228_board_word(ina228_board_t board)
{
    switch (board) {
    case INA228_BOARD_MATEK: return TR(I228_BOARD_MATEK);
    case INA228_BOARD_XT90:  return TR(I228_BOARD_XT90);
    default:                 return TR(I228_BOARD_OWN);
    }
}

ina228_board_t sensors_i228_board(void)
{
    const ina228_front_t front = {
        .factor_milli = (uint16_t)lrintf(settings_get(SET_INA228_FACTOR)
                                         * MILLI),
        .reversed = settings_get_int(SET_INA228_DIR) != 0,
    };
    return ina228_board_of((uint32_t)settings_get_int(SET_INA228_UOHM), &front);
}

/**
 * @brief The row's value: the board in force.
 * @param out The text.
 * @param n   Its size.
 */
static void board_value(char *out, size_t n)
{
    (void)snprintf(out, n, "%s", sensors_i228_board_word(sensors_i228_board()));
}

/** @brief The list's rows.  @return INA228_BOARD_COUNT. */
static int board_choices(void)
{
    return (int)INA228_BOARD_COUNT;
}

/** @brief A row of the list.  @param i The row.  @return Its word. */
static const char *board_choice(int i)
{
    return sensors_i228_board_word((ina228_board_t)i);
}

/** @brief The row of the list in force.  @return Its number. */
static int board_chosen(void)
{
    return (int)sensors_i228_board();
}

/**
 * @brief A row of the list tapped: a board's three values are set.  OWN
 *        VALUES sets none; while a board's stand the band says what does.
 * @param i The row.
 */
static void board_pick(int i)
{
    const ina228_board_values_t *v = ina228_board_values((ina228_board_t)i);
    if (v == NULL) {
        if (sensors_i228_board() != INA228_BOARD_OWN) {
            ui_router_set_notice(TR(I228_BOARD_OWN_HINT));
        }
        return;
    }
    settings_set(SET_INA228_UOHM, (float)v->shunt_uohm);
    settings_set(SET_INA228_FACTOR, (float)v->front.factor_milli / MILLI);
    settings_set(SET_INA228_DIR, v->front.reversed ? 1.0f : 0.0f);
    settings_screen_invalidate();
}

const ui_setlist_custom_t sensors_i228_board_row = {
    .label = TX_I228_BOARD,
    .help = TX_I228_BOARD_HELP,
    .value_text = board_value,
    .choices = board_choices,
    .choice = board_choice,
    .chosen = board_chosen,
    .pick = board_pick,
};
