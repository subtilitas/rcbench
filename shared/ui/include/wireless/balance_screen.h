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
 * @brief Drops the screen's cached chrome in every framebuffer: the next frame
 *        of each repaints the whole screen.
 */
void balance_invalidate(void);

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

/**
 * @brief The keypad a tap on the blade count opens over both cards, for
 *        tests and the renderer.
 * @return The keypad, open or closed.
 */
const ui_keypad_t *balance_screen_keypad(void);

/**
 * @brief Where the blade count is drawn and tapped, in the screen's
 *        coordinates: between BLADES and the "-" key.
 * @return The value's rectangle.
 */
gfx_rect_t balance_screen_blades_rect(void);

/**
 * @brief The SIMULATED mark the BALANCE pane shows beside its readings, or NULL on
 *  the other panes: the angle and both masses are fixed values.
 *
 * @return the mark; NULL on the other panes
 */
const char *balance_screen_model_mark(void);
/**
 * @brief The words beside the mark ("Not measured."), or NULL where it is not
 *  shown.
 *
 * @return the words; NULL where they are not shown
 */
const char *balance_screen_model_note(void);

/**
 * @brief The two blades a correction at @p angle (degrees from the index mark) falls
 * between, on a rotor of @p blades blades.  Both are 1..blades and wrap, so a
 * correction past the last blade reads "between N and 1".
 *
 * @param angle the correction's angle, degrees from the index mark
 * @param blades the rotor's blade count
 * @param lo receives the lower blade
 * @param hi receives the upper blade
 */
void balance_nearest_blades(float angle, int blades, int *lo, int *hi);
