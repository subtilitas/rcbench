/**
 * @file
 * @brief Synchronising two servos that drive one control surface.
 *
 * Dual ailerons, elevator halves, a rudder on two horns: two servos on one
 * surface settle any disagreement between them through the surface.  Nothing
 * fails and nothing reports it; both servos push against each other and draw
 * extra current continuously.
 *
 * The objective is not a position.  There is no reference angle.  The total
 * current the pair draws is smallest where they stop working against each
 * other, which makes the problem a one-dimensional search per stage.
 *
 * The two errors separate:
 *
 *     a difference at center   is an offset error  -> trim one servo's center
 *     a difference at the ends is a travel error   -> scale one servo's throw
 *
 * Measured at the center and then at each end, each correction comes from
 * its own measurement.  Each end gets its own number: a linkage is not
 * symmetric about center once a horn and a pushrod are involved, the same
 * reason the limit search measures both ends.
 *
 * Current cannot show two servos that agree with each other and are both
 * wrong: a surface that is stiff nowhere and sits 5 degrees off.  That is a
 * separate measurement with the accelerometer on the surface.
 *
 * Fed measurements and returning commands, as servo_limit is: the host suite
 * runs it against a modelled pair, and a real pair needs no change here.
 * No firmware calls it.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stdint.h>

/** @brief Where a sync search stands. */
typedef enum {
    SERVO_SYNC_RUNNING = 0, /**< a stage under way */
    SERVO_SYNC_DONE,        /**< trim_us, travel_hi_us and travel_lo_us hold
                                 the answers */
    SERVO_SYNC_FAULT,       /**< ended without them; fault says why */
} servo_sync_state_t;

/** @brief Why a sync search stopped. */
typedef enum {
    SERVO_SYNC_FAULT_NONE = 0, /**< running, or done */
    /** @brief Current crossed the hard ceiling.
     *
     * The search ends at once and commands the center, B's with the trim
     * found so far. */
    SERVO_SYNC_FAULT_OVERCURRENT,
    /**
     * @brief The scan found no minimum distinguishable from the noise, or none
     *        inside its window.
     *
     * A pair that is already synchronised still produces a minimum, at zero
     * correction, because the scan moves one servo away from agreement.  So
     * this fault means the sensor cannot resolve the difference, and it is
     * reported rather than a correction derived from noise.  The first
     * round's lowest point at an end of the window says the minimum lies
     * outside it (a correction of more than window_us, or a mirrored pair);
     * that is reported the same way, not taken as the answer.
     */
    SERVO_SYNC_FAULT_NO_MINIMUM,
} servo_sync_fault_t;

/** @brief Which of the three measurements the search is on. */
typedef enum {
    SERVO_SYNC_STAGE_CENTER = 0, /**< both servos at the center: the trim */
    SERVO_SYNC_STAGE_HIGH,       /**< both at the center + the deflection */
    SERVO_SYNC_STAGE_LOW,        /**< both at the center - the deflection */
    SERVO_SYNC_STAGE_COUNT,
} servo_sync_stage_t;

/** @brief The most points one round of a scan may have. */
#define SERVO_SYNC_MAX_POINTS 9

/** @brief The settings of a sync search. */
typedef struct {
    uint16_t center_us;     /**< the surface's center, us          */
    uint16_t deflection_us; /**< how far out the ends are measured */

    int16_t  window_us;     /**< half-width of the first scan, each stage */
    uint8_t  points;        /**< samples per round, <= SERVO_SYNC_MAX_POINTS */
    uint8_t  rounds;        /**< how many times the window narrows */

    /**
     * @brief How long to wait after a move before a reading counts.
     *
     * Two parts, because the moves differ in size.  Stepping to the next scan
     * point is a few microseconds of pulse width; changing stage swings a
     * servo across its whole deflection, over 1s on a slow servo.  One fixed
     * wait is either sized for the large move and wastes two thirds of the
     * search, or sized for the small move and reads two servos still
     * travelling at the start of every stage.
     *
     * The wait is @c settle_ms plus the time the commanded move takes at
     * @c slew_us_per_ms.  That rate is an estimate of the servos under test
     * and belongs on the pessimistic side: too slow costs time, too fast
     * costs the answer.
     */
    uint16_t settle_ms;
    float    slew_us_per_ms;  /**< the assumed slew rate of the servos, us per ms */
    uint16_t measure_ms;  /**< how long a reading averages, ms */

    /**
     * @brief How far the best reading of a scan must sit below the worst before
     *        the minimum counts.
     *
     * Two servos that are already synchronised produce a flat scan, and the
     * argmin of a flat scan is wherever the noise dips.  Without this test
     * the routine returns a correction derived from noise.
     */
    float    min_depth_a;

    float    hard_limit_a;  /**< the pair current above which the search aborts at once, A */
} servo_sync_cfg_t;

/** @brief The pulse widths the search commands stay within, microseconds. */
#define SERVO_SYNC_MIN_US 500u
#define SERVO_SYNC_MAX_US 2500u  /**< the longest pulse, us */

/** @brief The state of a sync search. */
typedef struct {
    servo_sync_cfg_t   cfg;  /**< the settings */
    servo_sync_state_t state;  /**< where the search stands */
    servo_sync_fault_t fault;  /**< why it stopped, SERVO_SYNC_FAULT_NONE while it has not */

    /* The answers. All three are what the *second* servo should be commanded
     * to, given the first is at center, at +deflection and at -deflection. */
    int16_t  trim_us;       /**< signed offset applied at center */
    int16_t  travel_hi_us;  /**< B's throw when A is at +deflection */
    int16_t  travel_lo_us;  /**< B's throw when A is at -deflection */

    /** @brief What the pair draws at the best and the worst point of each
     *         stage.
     *
     * The difference is the gain from the correction. */
    float    best_a[SERVO_SYNC_STAGE_COUNT];
    float    worst_a[SERVO_SYNC_STAGE_COUNT];  /**< the pair current at the worst point of each stage, A */

    /* Internals. */
    servo_sync_stage_t stage;  /**< the stage under way */
    uint8_t  round;  /**< the round of the stage under way */
    uint8_t  point;  /**< the scan point of the round */
    int32_t  win_center_us; /**< middle of this round's scan window, us */
    int32_t  win_half_us;  /**< half-width of this round's scan window, us */
    float    scan_a[SERVO_SYNC_MAX_POINTS];  /**< the pair current at each point of the round, A */
    uint32_t phase_start_ms;  /**< when the current settle/measure phase began, ms */
    uint32_t travel_ms;     /**< extra wait for the move just commanded */
    bool     measuring;  /**< the phase is measuring, not settling */
    double   sum_a;  /**< sum of the current samples of the phase, A */
    uint32_t samples;  /**< samples in sum_a */
    bool     started;  /**< the first step was taken */
    uint16_t cmd_a_us;  /**< the pulse commanded to servo A, us */
    uint16_t cmd_b_us;  /**< the pulse commanded to servo B, us */
} servo_sync_t;

/**
 * @brief Defaults for a sync search.
 *
 * @param cfg       Configuration to fill. Does nothing when NULL.
 * @param center_us Center pulse width, us.
 */
void servo_sync_defaults(servo_sync_cfg_t *cfg, uint16_t center_us);

/**
 * @brief Start a sync search at the center stage.
 *
 * @param sy  Search state to initialise. Does nothing when NULL.
 * @param cfg Configuration to copy. Does nothing when NULL.
 */
void servo_sync_init(servo_sync_t *sy, const servo_sync_cfg_t *cfg);

/**
 * @brief Advance the search with one reading of the pair's total current.
 *
 * Total, not per servo: the quantity minimised is what the two draw
 * together, so one sensor across both outputs is enough.
 *
 * Writes the two pulse widths to command through @p cmd_a and @p cmd_b.
 *
 * @param sy      Search state.
 * @param total_a Total current of the pair, A.
 * @param now_ms  Time of the reading, ms.
 * @param cmd_a   Out: pulse width for servo A, us. NULL to skip.
 * @param cmd_b   Out: pulse width for servo B, us. NULL to skip.
 */
void servo_sync_step(servo_sync_t *sy, float total_a, uint32_t now_ms,
                     uint16_t *cmd_a, uint16_t *cmd_b);

/**
 * @brief 0..1 across all three stages.
 *
 * @param sy Search state. NULL gives 0.0.
 * @return 0.0 to 1.0; 1.0 once the search is not RUNNING.
 */
float servo_sync_progress(const servo_sync_t *sy);
