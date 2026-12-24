/**
 * @file
 * @brief Finding a servo's installed mechanical limit by current.
 *
 * A servo held against a mechanical stop draws stall current for as long as
 * it is commanded there.  The stop belongs to the linkage, the horn position
 * and the surface stops, not to the servo, so it differs per installation
 * and per end of travel and has to be measured in place.
 *
 * The stop has a signature.  While the surface is free, current against
 * commanded position is flat and low.  When the linkage binds, current rises
 * steeply: the servo has stopped moving the surface and is pushing.  The
 * search walks out from center in small steps, watches for the rise, stops
 * at the first one rather than pushing through it, backs off by a margin,
 * and reports that position as the endpoint.
 *
 * The search drives toward a stop by design, so it carries three
 * protections that need nothing from the panel:
 *
 *   - a hard current ceiling that aborts immediately, wherever it is hit
 *   - a stall timeout on its own threshold, so current above the working
 *     level cannot persist, across positions as well as within one
 *   - a step small enough that one step cannot cross from free to bound
 *
 * The search is a state machine fed measurements, not a loop that sleeps,
 * so it runs on the host against a modelled servo.  The panel runs it, in
 * LIMIT RUN (servo_limrun.h) and in RUDDER AUTO (servo_rudder_auto.h).
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief Where a limit search stands. */
typedef enum {
    SERVO_LIMIT_RUNNING = 0, /**< steps left, or a step being measured */
    SERVO_LIMIT_FOUND,       /**< limit_us holds the limit */
    SERVO_LIMIT_FAULT,       /**< ended without one; fault says why */
} servo_limit_state_t;

/** @brief Why a limit search stopped without a limit. */
typedef enum {
    SERVO_LIMIT_FAULT_NONE = 0, /**< running, or found */
    /** @brief Current crossed the hard ceiling.
     *
     * The search ends at once and commands the center. */
    SERVO_LIMIT_FAULT_OVERCURRENT,
    /** @brief Current stayed above the knee for longer than the stall
     *         timeout. */
    SERVO_LIMIT_FAULT_STALL,
    /** @brief The whole permitted travel was covered without binding.
     *
     * Either the surface is free over that range or the sensor does not resolve
     * the bind; reported as such rather than as a limit. */
    SERVO_LIMIT_FAULT_NO_LIMIT,
    /** @brief step_us is 0: no step can reach a stop.
     *
     * Set by servo_limit_init(), which then commands nothing but the center. */
    SERVO_LIMIT_FAULT_BAD_CONFIG,
} servo_limit_fault_t;

/** @brief The pulse widths the search commands stay within, microseconds. */
#define SERVO_LIMIT_MIN_US 500u
#define SERVO_LIMIT_MAX_US 2500u  /**< the longest pulse, us */

/**
 * @brief How many positions feed the free-running baseline.
 *
 * Three, more than one: the first position is the center, where a surface
 * with any preload draws more than it does a few degrees out, and a baseline
 * from that single reading sits high enough to hide a real knee.  Three
 * positions average that away and are over within three steps of travel.
 *
 * The second and the third are held to the lowest reading before them by
 * the same ratio and margin.  One above them is a suspicion only: a servo
 * that rests at the center with 0.03A and holds with 0.2 to 0.45A once it
 * moved reads the same there as one at a stop.  The search then measures the
 * mirrored position on the other side of the center and the suspected one
 * again, SERVO_LIMIT_CHECK_ROUNDS times.  High on this side alone every
 * time, by more than near_margin_a in the mean: a stop.  High on both sides,
 * or low once where it was high: the servo's own holding current.  It then
 * counts for every position past the center, and the search goes on.
 *
 * What it does not find: a rise of near_margin_a or less within 20us of the
 * center, which a surface loaded to one side gives too; a soft stop there,
 * whose rise the baseline takes in; stops on both sides within 20us; a
 * center already against a stop, which has no reading before it.  A surface
 * loaded to one side alone by more than near_margin_a within 20us reads as a
 * stop.
 */
#define SERVO_LIMIT_BASELINE_STEPS 3u
/** @brief The default of knee_margin_a, A. */
#define SERVO_LIMIT_KNEE_MARGIN_A  0.15f
/** @brief The default of near_margin_a, A. */
#define SERVO_LIMIT_NEAR_MARGIN_A  0.35f
/** @brief How often a check measures the other side, and the suspected
 *         position after it. */
#define SERVO_LIMIT_CHECK_ROUNDS   2u

/** @brief Where the check of a suspected position stands. */
typedef enum {
    SERVO_LIMIT_CHECK_NONE = 0,  /**< none: the search steps out */
    SERVO_LIMIT_CHECK_OVER,      /**< at the center, on the way over */
    SERVO_LIMIT_CHECK_MIRROR,    /**< at the mirrored position */
    SERVO_LIMIT_CHECK_BACK,      /**< at the last free one, on the way back */
    SERVO_LIMIT_CHECK_AGAIN,     /**< at the suspected one again */
} servo_limit_check_t;

/** @brief The settings of a limit search. */
typedef struct {
    uint16_t center_us;      /**< where the search starts */
    int16_t  step_us;        /**< signed: direction and size of a step */
    uint16_t max_travel_us;  /**< how far from center the search may go */

    uint16_t settle_ms;      /**< wait for the servo to arrive before reading */
    uint16_t measure_ms;     /**< average over this long once settled */

    /**
     * @brief The knee.  Current must exceed the free-running baseline by both a
     *        ratio and an absolute margin before a step counts as bound.
     *
     * Either test alone misreads a common case.  A ratio alone is fooled by
     * a very low baseline, where sensor noise is a large multiple of almost
     * nothing.  An absolute margin alone is fooled by a large servo, whose
     * free current exceeds a threshold chosen for a small one.
     */
    float    knee_ratio;
    float    knee_margin_a;  /**< the absolute margin over the baseline, A */

    float    hard_limit_a;   /**< abort at once, wherever it happens */

    /**
     * @brief Working hard: above this the servo is doing real work, and it may
     *        not do so for longer than stall_ms.
     *
     * A threshold of its own, independent of the knee test.  Armed from the
     * knee, the stall protection would depend on a tuning value: a knee set
     * too high to find anything would also disarm the timer meant to catch a
     * search pushing into a stop.
     *
     * It sits between the free current of any servo on this bench and the
     * hard ceiling, so ordinary work does not trip it and a bind does.
     */
    float    stall_above_a;
    uint16_t stall_ms;       /**< how long that may persist */
    uint16_t backoff_us;     /**< how far short of the bind to programme */
    uint16_t mirror_us;      /**< how far a check may go past the center to the
                                  other side; 0 to the center alone */
    float    near_margin_a;  /**< by how much more the servo must draw on this
                                  side than on the other one for a stop within
                                  the baseline, A */
} servo_limit_cfg_t;

/**
 * @brief Defaults for a hobby servo on a control surface.
 *
 * @param cfg       Configuration to fill. Does nothing when NULL.
 * @param center_us Center pulse width, us.
 * @param positive  true to step toward longer pulse widths, false toward
 *        shorter ones; the step is 10us either way.
 */
void servo_limit_defaults(servo_limit_cfg_t *cfg, uint16_t center_us,
                          bool positive);

/** @brief The state of a limit search. */
typedef struct {
    servo_limit_cfg_t   cfg;  /**< the settings */
    servo_limit_state_t state;  /**< where the search stands */
    servo_limit_fault_t fault;  /**< why it stopped, SERVO_LIMIT_FAULT_NONE while it has not */

    uint16_t cmd_us;         /**< the current command to the servo */
    uint16_t last_free_us;   /**< the furthest position that was still free */
    uint16_t limit_us;       /**< the answer, once state is FOUND */

    float    baseline_a;     /**< free-running current, from the first steps;
                                  the other side's where one was bound */
    float    knee_a;         /**< the current measured at the bound position */

    bool     judged;         /**< the last servo_limit_step() call judged a
                                  position: the one commanded before it */

    /* The check of a position within the baseline. */
    servo_limit_check_t check;  /**< where it stands */
    uint16_t suspect_us;        /**< the suspected position, us */
    float    here_sum;       /**< its readings, A: their sum */
    float    here_min;       /**< the lowest */
    float    here_max;       /**< the highest */
    unsigned here_n;         /**< how many */
    float    there_sum;      /**< the other side's readings, A: their sum */
    float    there_max;      /**< the highest */
    unsigned there_n;        /**< how many */

    /* Internals: the settle/measure cycle at each position. */
    uint16_t settle_steps;   /**< the settle times to wait, one a step moved */
    uint32_t phase_start_ms;  /**< when the current settle/measure phase began, ms */
    bool     measuring;  /**< the phase is measuring, not settling */
    double   sum_a;  /**< sum of the current samples of the phase, A */
    uint32_t samples;  /**< samples in sum_a */
    uint32_t baseline_steps; /**< how many positions have fed the baseline */
    float    center_a;  /**< the center's average, the first in the baseline, A */
    float    low_a;  /**< the lowest average that fed the baseline, A */
    double   baseline_sum;  /**< sum of the averages that fed the baseline, A */
    uint32_t elevated_since_ms;  /**< when the current rose above stall_above_a, ms */
    bool     elevated;  /**< the current is above stall_above_a */
    bool     started;  /**< the first step was taken */
} servo_limit_t;

/**
 * @brief Start a limit search.
 *
 * @param lf  Search state to initialise. Does nothing when NULL.
 * @param cfg Configuration to copy. Does nothing when NULL.
 */
void servo_limit_init(servo_limit_t *lf, const servo_limit_cfg_t *cfg);

/**
 * @brief Advance the search with one current reading, and return the pulse
 *        width the servo should be commanded to.
 *
 * Call it at the sampling rate of the current sensor.  Calling after the
 * search has finished is safe; the returned width then holds the servo at
 * center, so a finished search leaves no surface deflected.
 *
 * @param lf        Search state.  A NULL lf gives 0.
 * @param current_a Current reading, A. At or above hard_limit_a, or NaN, aborts
 *        the search.
 * @param now_ms    Time of the reading, ms.
 * @return pulse width to command, us; 0 when lf is NULL.
 */
uint16_t servo_limit_step(servo_limit_t *lf, float current_a, uint32_t now_ms);

/**
 * @brief The search goes on at its command after a pause in which the caller
 *        held the servo elsewhere or fed it no reading: the settle and the
 *        measure of the position start anew at @p now_ms, and the stall
 *        guard's elevated stretch from before the pause is dropped, as the
 *        pause fed it no reading.  LIMIT RUN and RUDDER AUTO call it as
 *        their ramp arrives: one settle time then, however far the way was.
 *
 * @param lf     Search state; nothing when NULL or not RUNNING.
 * @param now_ms Time the servo is commanded there again, ms.
 */
void servo_limit_resume(servo_limit_t *lf, uint32_t now_ms);

/**
 * @brief How far the search has gone, 0..1, for a progress bar.
 *
 * @param lf Search state.
 * @return progress from 0.0 (center) to 1.0; 1.0 when the state is not RUNNING,
 *        0.0 when lf is NULL or max_travel_us is 0.
 */
float servo_limit_progress(const servo_limit_t *lf);
