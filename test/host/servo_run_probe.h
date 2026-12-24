/**
 * @file servo_run_probe.h
 * @brief What a person set, as one value to compare: every setting, and
 *        what the SERVO screen keeps beside them.  For the suites of
 *        servo_run.h, which show that a run with a configuration of its own
 *        leaves all of it as it was.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#include "settings.h"

/** @brief The person's values. */
typedef struct {
    float    set[SETTING_COUNT];   /**< every setting as it reads      */
    int      type;                 /**< the profile's type             */
    int      us[3];                /**< PULSE MIN, CENTER, MAX         */
    int      hz;                   /**< the frame rate                 */
    int      trim;                 /**< TRIM                           */
    int      flags;                /**< REVERSE, HV SERVO, the modes, the
                                        sources' axes and signs        */
    float    zero;                 /**< RUDDER's zero                  */
    int      zeroed;               /**< whether it stands              */
    int      fn;                   /**< the function shown             */
    char     id[32];               /**< the active servo               */
} run_probe_t;

/** @brief The person's values now.  @param o receives them */
void run_probe(run_probe_t *o);

/**
 * @brief The first difference between two of them, printed.
 * @param a one  @param b the other
 * @return whether they are the same
 */
bool run_probe_same(const run_probe_t *a, const run_probe_t *b);

/** @brief The bench is ARMED or an ARM is asked.  @return true then */
bool run_probe_armed(void);

/** @brief SERVO's list opened at PULSE MIN as a tap on a card opens it, and
 *         shut again.  @return whether it opened */
bool run_probe_list_opens(void);

/** @brief A start hold of SERVO runs: RUDDER AUTO, LIMIT RUN or TEST.
 *  @return true then */
bool run_probe_pressed(void);

/** @brief The profile of type @p t at @p hz in force.  @param t its place in
 *         the TYPE list  @param hz the frame rate */
void run_probe_profile(int t, uint16_t hz);

/** @brief Values no screen's default has, so a run that keeps them is seen
 *         to: 12us of trim, REVERSE and LIMIT RUN's two modes. */
void run_probe_mark(void);

/** @brief The families a LIMIT RUN that reads the family tries after the
 *         first one, for the label @p id.  @param pd receives whether a PD
 *         mini feeds the servo  @param more receives the families, 0 past
 *         the last  @return how many */
unsigned run_probe_more(const char *id, bool *pd, uint8_t more[2]);

/** @brief The hinge line the run reads the angle about.
 *  @param off_deg receives it from the node's X axis, °  @return it is set */
bool run_probe_line(float *off_deg);
/** @brief RUDDER AUTO changed an end value of the servo.  @return true then */
bool run_probe_ends_moved(void);
/** @brief The info cell of RUDDER AUTO's CSV.  @return it */
const char *run_probe_info(void);
/** @brief RUDDER has a zero for the source in force.  @return true then */
bool run_probe_zeroed(void);
/** @brief The still time RUDDER AUTO has of its angle.  @return ms */
uint16_t run_probe_still(void);
/** @brief While the first move is on its way: as if the run had its line
 *         already, so that it refuses the one the move shows. */
void run_probe_line_taken(void);

/** @brief The hinge line of the run free to be set once more.
 *  @param own whether the run's angle is its own, as in a batch */
void run_probe_line_again(bool own);

/** @brief The first move as the run holds it.  @return °, with its sign */
float run_probe_first_move(void);
/** @brief LIMIT RUN's page shows no run that ended.  @return true then */
bool run_probe_limit_idle(void);
