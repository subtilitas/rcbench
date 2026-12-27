/**
 * @file
 * @brief The ramp of a run's moves: the pulse goes to its target at the
 *        larger half of the pulse range in SERVO_RAMP_MS (1.0s), at most
 *        SERVO_RAMP_US (500us) in it, in place of one step at the servo's
 *        own speed.  LIMIT RUN (servo_limrun.h) and RUDDER
 *        AUTO (servo_rudder_auto.h) command every move through it, so one
 *        ramp serves the bench's own outputs and a servo node's port.
 *
 * Why.  An angle node clipped to the surface weighs 74g and its grip is
 * friction: a full throw at the servo's own speed can throw it off.  A
 * throw in 1.0s or more holds by estimate, not by measurement.
 *
 * The rules:
 *
 * - The rate follows the pulse range (servo_ramp_rate()): a narrow profile
 *   turns the servo as far with fewer us.  660/760/860us gives 100us in
 *   1.0s, 410/760/1110us 350us, 1000/1500/2000us and every wider range
 *   500us.
 * - A pulse goes out at most every SERVO_RAMP_TICK_MS (20ms), 10us further
 *   at 500us in 1.0s.  A later call moves the pulse by the time that
 *   passed, at most SERVO_RAMP_LATE_MS (50ms, 25us at that rate): the time
 *   past that is added to the move, so a stalled caller resumes the ramp
 *   and never jumps.
 * - The first pulse of a move goes out at once and SERVO_RAMP_STEP_US (10us)
 *   on, at every rate.  A move of 10us or less, as each position of a limit
 *   search, is that one pulse and no ramp (servo_ramp_moving() false), and
 *   the way back from a stop leaves it with its first pulse: a slower rate
 *   holds no servo against a stop for longer.
 * - A new target during a ramp starts from the pulse the ramp stands at.
 * - With the output's pulse not known the first target goes out at once: no
 *   ramp starts from a position nobody knows.  servo_ramp_at() names it.
 * - servo_ramp_drop() ends a ramp where it stands: nothing goes out after.
 *
 * Pure C, no clock of its own; its millisecond clock wraps at 2^32.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The rate at most: this far, us, in SERVO_RAMP_MS. */
#define SERVO_RAMP_US       500u
#define SERVO_RAMP_MS       1000u  /**< see SERVO_RAMP_US, ms */
/** @brief Between two pulses at least, ms. */
#define SERVO_RAMP_TICK_MS  20u
/** @brief The time one pulse may make up for at most, ms. */
#define SERVO_RAMP_LATE_MS  50u
/** @brief The first pulse of a move, and what each on time moves at the
 *         highest rate, us: 10us. */
#define SERVO_RAMP_STEP_US  (SERVO_RAMP_US * SERVO_RAMP_TICK_MS / SERVO_RAMP_MS)
/** @brief The hold after a run's last ramp, ms: the servo behind the last
 *         command, over a servo node's 100ms between two commands too. */
#define SERVO_RAMP_HOLD_MS  200u

/** @brief The ramp's state.  Zeroed: the output's pulse not known, nothing
 *         to send. */
typedef struct {
    bool     known;    /**< pos_mus is the output's pulse */
    bool     due;      /**< a pulse is still to go out */
    bool     moving;   /**< a move longer than one step is under way */
    bool     first;    /**< the pulse due is the move's first */
    uint16_t rate_us;  /**< us in SERVO_RAMP_MS; 0: SERVO_RAMP_US */
    uint16_t to_us;    /**< the target, us */
    int32_t  pos_mus;  /**< the pulse last sent, 0.001us */
    uint32_t last_ms;  /**< when it went out, ms */
} servo_ramp_t;

/**
 * @brief The rate for a pulse range: the larger of its two halves in
 *        SERVO_RAMP_MS, at most SERVO_RAMP_US.  servo_ramp_at() and
 *        servo_ramp_drop() keep it; a ramp it was not called for goes at
 *        SERVO_RAMP_US.
 * @param r         The ramp; NULL does nothing.
 * @param min_us    The range's lower end, us.
 * @param center_us Its center, us.
 * @param max_us    Its upper end, us.
 */
void servo_ramp_rate(servo_ramp_t *r, uint16_t min_us, uint16_t center_us,
                     uint16_t max_us);

/**
 * @brief The output stands at a pulse nothing here sent: the rest an ARM
 *        puts it at.  Ends a ramp under way.
 * @param r      The ramp; NULL does nothing.
 * @param us     The pulse, us.
 * @param now_ms Time, ms.
 */
void servo_ramp_at(servo_ramp_t *r, uint16_t us, uint32_t now_ms);

/**
 * @brief A new target, from the pulse the output stands at.  A target it
 *        stands at already goes out once more.
 * @param r      The ramp; NULL does nothing.
 * @param us     The target, us.
 * @param now_ms Time, ms.
 */
void servo_ramp_to(servo_ramp_t *r, uint16_t us, uint32_t now_ms);

/**
 * @brief Drop the move: nothing goes out until the next target, and the
 *        output's pulse is not known.
 * @param r The ramp; NULL does nothing.
 */
void servo_ramp_drop(servo_ramp_t *r);

/**
 * @brief The pulse to send now.
 * @param r       The ramp; NULL sends nothing.
 * @param now_ms  Time, ms.
 * @param us      Out: the pulse, us; untouched on false.
 * @param arrived Out: true when this pulse ends a move that was
 *                servo_ramp_moving(); NULL to skip.
 * @return true when a pulse goes out.
 */
bool servo_ramp_step(servo_ramp_t *r, uint32_t now_ms, uint16_t *us,
                     bool *arrived);

/**
 * @brief Whether a move longer than one step is under way: from its target
 *        until the pulse that reaches it went out.
 * @param r The ramp; NULL gives false.
 * @return true when a move longer than one step is under way.
 */
bool servo_ramp_moving(const servo_ramp_t *r);

#ifdef __cplusplus
}
#endif
