/**
 * @file
 * @brief The balance screen: sensor placement guides and the correction readout.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>

#include "ui_keypad.h"
#include "ui_screen.h"

/** @brief The panes of the BALANCE screen. */
typedef enum {
    BALANCE_PANE_MEASURE = 0, /**< BALANCE: the correction from the sensor's
                                   readings, with the rotor and blade count */
    BALANCE_PANE_RIG,         /**< TEST RIG: where the sensor goes on a test
                                   rig; a drawing and rules, no reading */
    BALANCE_PANE_AIRCRAFT,    /**< AIRCRAFT: where the sensor goes on a
                                   model; a drawing and rules, no reading */
    BALANCE_PANE_COUNT,
} balance_pane_t;

/** @brief The kinds of rotor the screen balances. */
typedef enum {
    ROTOR_PROP = 0, /**< a propeller: the correction names the blades to
                         tape; the start value */
    ROTOR_EDF,      /**< an electric ducted fan (EDF): its blade tips are
                         out of reach, so the correction is an angle on the
                         hub */
    ROTOR_COUNT
} balance_rotor_t;

/** @brief The blade count's range. @{ */
#define BALANCE_BLADES_MIN 2 /**< the fewest blades */
#define BALANCE_BLADES_MAX 12 /**< the most blades: the balance node's
                                  BLADES takes 1 to 12 (RCNODE_BLADES_MAX) */
/** @} */

/**
 * @brief Gives the screen's table.
 *
 * @return the table
 */
const ui_screen_t *balance_screen(void);

/**
 * @brief How many blades the rotor has, 2 to 12.
 *
 * @return the blades
 */
int  balance_screen_blades(void);
/**
 * @brief Propeller or ducted fan.
 *
 * @return the rotor
 */
int  balance_screen_rotor(void);

/**
 * @brief Set the blade count from another screen (MOTOR & ESC > BALANCE):
 *        the one count BALANCE shows, held to 2 to 12.
 * @param blades The count.
 * @return true when the count changed.
 */
bool balance_screen_set_blades(int blades);

/**
 * @brief Set the rotor from another screen (MOTOR & ESC > BALANCE).
 * @param rotor balance_rotor_t; another value changes nothing.
 * @return true when the rotor changed.
 */
bool balance_screen_set_rotor(int rotor);

