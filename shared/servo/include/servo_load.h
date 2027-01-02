/**
 * @file
 * @brief LOAD RUN's curves and what two of them say: the current of a slow
 *        sweep up and down, once without the load and once with it.
 *
 * The sweep is SERVO_LOAD_CYCLES triangles at SERVO_LOAD_RATE_US (125us) a
 * second.  A curve holds the meter's 50ms windows by way (rising and falling
 * pulse), by pass and by SERVO_LOAD_BIN_US (25us) of pulse.
 *
 * The evaluation (servo_load_compare()) takes the bins that every pass of
 * both runs crossed, but for the SERVO_LOAD_TURN_US after and before a turn,
 * where the servo takes up its play.  A pass is the mean of its bins' means.
 * For each way:
 *
 *     cost  = mean of the loaded passes - mean of the free passes
 *     noise = t x sqrt(sl^2 / nl + sf^2 / nf), at least SERVO_LOAD_FLOOR_MA
 *
 * with sl and sf the scatter from pass to pass, nl and nf the counts, and t
 * Student's factor for 99% at nl + nf - 2.  The noise is the runs' own: it
 * holds no drift between the two runs and no refit of a linkage.
 *
 * What the two costs show:
 *
 * | Rising   | Falling  | It is                                           |
 * | -------- | -------- | ----------------------------------------------- |
 * | in noise | in noise | SERVO_LOAD_IS_SMALL                             |
 * | more     | less     | SERVO_LOAD_IS_PULL toward shorter pulses: a load
 *                          that helps the way that costs less              |
 * | more     | in noise | the same where the two differ by more than the
 *                          noise, else SERVO_LOAD_IS_OPEN                   |
 * | more     | more     | SERVO_LOAD_IS_FRICTION, or SERVO_LOAD_IS_BOTH
 *                          where they differ by more than the noise and by
 *                          more than a quarter of the larger one           |
 * | less     | less     | SERVO_LOAD_IS_FREE_MORE: no load does this, the
 *                          free run is not one of this servo as it is now  |
 *
 * A load that pulls toward shorter pulses at one end of the range and toward
 * longer ones at the other, as a spring or a surface past upright, would
 * read as more on both ways in the mean.  So the same is asked of each third
 * of the range: the two outer ones against each other are
 * SERVO_LOAD_IS_TURNS.
 *
 * Why not (rising - falling) / 2 and (rising + falling) / 2.  The way a
 * weight helps saves at most what the free servo draws above its idle
 * current; the way it hinders costs more than in proportion.  Measured on an
 * MG90S at 5.0V, 40mm arm, mean mA rising and falling: free 10.6 and 9.5, 50g
 * 31.9 and 5.9, 100g 65.5 and 5.2.  Those halves would name 9 and 25mA of
 * friction on a hanging weight.
 *
 * What it assumes: friction costs on both ways; the servo does not draw more
 * to hold a load back on the way it helps than it draws free (so on the
 * MG90S; not measured on a servo with less friction of its own).  Friction
 * beside a pull is not told from the pull alone unless both ways cost more,
 * and no cost is split.
 *
 * A servo that stands still though its pulse moves.  Two signs, both from
 * SERVO_LOAD_STAND_MA on: SERVO_LOAD_FLAT_N windows in a row whose highest
 * 1ms sample lies within SERVO_LOAD_FLAT_PCT of their mean (a turning motor
 * shows its commutation: 120% and more in every window of 0 to 100g, 102 to
 * 103% on the plateaus at 200g); and a current that climbs for
 * SERVO_LOAD_CLIMB_N windows and falls to half within SERVO_LOAD_DROP_N: the
 * servo stood, its error grew, it broke loose.  A sign counts in a bin whose
 * mean lies SERVO_LOAD_STAND_MA over the free servo's: a servo whose current
 * has no ripple is flat all along.  A pass with a sign that counts between the
 * turns is left out; with fewer than SERVO_LOAD_PASS_MIN passes
 * of a way left the pair is SERVO_LOAD_IS_STANDS and no figure is given.
 * It is a finding, not a protection, and ends no run.
 *
 * Pure C, no clock and no heap.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The sweep's rate, us in 1.0s: that of the measurement the figures
 *         of this file come from, 120us rounded to whole steps of a pulse. */
#define SERVO_LOAD_RATE_US   125u
/** @brief Triangles of a sweep, which are its passes each way. */
#define SERVO_LOAD_CYCLES    3u
/** @brief The width of a bin, us. */
#define SERVO_LOAD_BIN_US    25u
/** @brief The sweep's range at least, us: 3 bins between the turns. */
#define SERVO_LOAD_SPAN_MIN_US 200u
/** @brief The sweep's range at most, us. */
#define SERVO_LOAD_SPAN_MAX_US 1500u
/** @brief Bins a curve holds at most: the range and a part of one at each
 *         end. */
#define SERVO_LOAD_BINS      (SERVO_LOAD_SPAN_MAX_US / SERVO_LOAD_BIN_US + 2u)
/** @brief Left out at each end of a range, us; at most a fifth of it. */
#define SERVO_LOAD_TURN_US   100u
/** @brief Bins two curves must share at least. */
#define SERVO_LOAD_BINS_MIN  3u
/** @brief Passes of a way a curve must have left at least. */
#define SERVO_LOAD_PASS_MIN  2u
/** @brief The noise is at least this, mA: the 1mA step of a window's mean. */
#define SERVO_LOAD_FLOOR_MA  1.0f
/** @brief A servo that stands draws at least this, mA, and this much more than
 *         the free one: the highest window
 *         that turned the servo with 100g read 92mA, the plateaus 699 to
 *         781mA. */
#define SERVO_LOAD_STAND_MA  100u
/** @brief A flat window: its highest sample at most this share of its mean,
 *         %. */
#define SERVO_LOAD_FLAT_PCT  110u
#define SERVO_LOAD_FLAT_N    2u   /**< flat windows in a row that stand     */
#define SERVO_LOAD_CLIMB_N   3u   /**< rises in a row before a break-loose  */
#define SERVO_LOAD_DROP_N    2u   /**< windows in which it falls to half    */
/** @brief Two voltages of this or less apart are the same supply, mV. */
#define SERVO_LOAD_SAME_MV   100u

/** @brief The two ways of a sweep, by the pulse. */
enum {
    SERVO_LOAD_RISING = 0,  /**< toward longer pulses                     */
    SERVO_LOAD_FALLING = 1  /**< toward shorter pulses                    */
};

/** @brief What a LOAD RUN is taken with. */
typedef enum {
    SERVO_LOAD_NO = 0,      /**< no LOAD RUN                              */
    SERVO_LOAD_FREE,        /**< the horn or the rod off                  */
    SERVO_LOAD_LOADED,      /**< the surface on: its ends are searched
                                 first                                    */
    SERVO_LOAD_KINDS        /**< the count                                */
} servo_load_kind_t;

/** @brief What two curves must share to be compared. */
typedef struct {
    bool     read;          /**< the servo was read: the ends and the pulses
                                 are its own; else they are 0              */
    uint16_t end[2];        /**< its two end values                       */
    uint16_t pulse_dus[3];  /**< NEUTRAL, PULSE LOWER, PULSE UPPER, 0.1us */
    uint8_t  port;          /**< the kind of port, the caller's number    */
    uint16_t frame_hz;      /**< the rate of the pulses, Hz               */
    uint16_t mv;            /**< the rail over the sweep, its mean, mV    */
} servo_load_key_t;

/** @brief A bin of a pass. */
typedef struct {
    uint32_t sum   : 23;    /**< its windows' means, mA                   */
    uint32_t sign  : 1;     /**< one of its windows was no
                                 SERVO_LOAD_MOVES                         */
    uint32_t n     : 8;     /**< its windows, 255 at most                 */
} servo_load_cell_t;

/** @brief The current of one sweep. */
typedef struct {
    bool     whole;         /**< every pass ran to its end                */
    uint16_t lo_us;         /**< the range swept, its ends, us            */
    uint16_t hi_us;         /**< see lo_us                                */
    uint16_t bin0;          /**< the number of the first bin: its lower edge
                                 is at bin0 x 25us                        */
    uint8_t  bins;          /**< how many                                 */
    servo_load_key_t key;   /**< what it was taken with                   */
    /** @brief The bins, by way and pass. */
    servo_load_cell_t cell[2][SERVO_LOAD_CYCLES][SERVO_LOAD_BINS];
} servo_load_curve_t;

/** @brief What a window's current looks like. */
typedef enum {
    SERVO_LOAD_MOVES = 0,   /**< a servo that follows its pulse           */
    SERVO_LOAD_FLAT,        /**< a plateau: one that stands               */
    SERVO_LOAD_JERK         /**< the fall after a climb: one that stood and
                                 broke loose                              */
} servo_load_sign_t;

/** @brief What tells a servo that stands, from window to window.  Zeroed: no
 *         window seen. */
typedef struct {
    bool     have;          /**< last_ma and last_bin hold                */
    uint8_t  flat;          /**< flat windows in a row                    */
    uint8_t  climb;         /**< rises in a row                           */
    uint8_t  left;          /**< windows in which a fall to half of top_ma
                                 counts                                   */
    uint16_t last_ma;       /**< the window before, mA                    */
    uint16_t top_ma;        /**< the top of the last climb, mA            */
    servo_load_cell_t *last; /**< its bin; NULL outside the range          */
} servo_load_watch_t;

/** @brief What two curves say. */
typedef enum {
    SERVO_LOAD_IS_NOTHING = 0, /**< no two whole curves                   */
    SERVO_LOAD_IS_OTHER,    /**< servo_load_same() names what differs     */
    SERVO_LOAD_IS_NARROW,   /**< fewer than SERVO_LOAD_BINS_MIN shared    */
    SERVO_LOAD_IS_STANDS,   /**< the servo stands still or jerks: no
                                 figure                                   */
    SERVO_LOAD_IS_FREE_MORE, /**< both ways cost less than free: a new free
                                 run                                      */
    SERVO_LOAD_IS_SMALL,    /**< too small to see: both within the noise  */
    SERVO_LOAD_IS_OPEN,     /**< one way costs more; by what is open      */
    SERVO_LOAD_IS_PULL,     /**< a load that pulls one way; friction beside
                                 it is not excluded                       */
    SERVO_LOAD_IS_FRICTION, /**< both ways cost more, by about the same   */
    SERVO_LOAD_IS_BOTH,     /**< both cost more, one clearly more: friction
                                 and a pull, not split                    */
    SERVO_LOAD_IS_TURNS,    /**< a pull that turns round within the range */
    SERVO_LOAD_IS_COUNT     /**< the count                                */
} servo_load_is_t;

/** @brief What differs between two curves. */
typedef enum {
    SERVO_LOAD_SAME = 0,    /**< nothing                                  */
    SERVO_LOAD_DIFF_ENDS,   /**< the end values, or only one was read     */
    SERVO_LOAD_DIFF_PULSES, /**< the servo's pulses                       */
    SERVO_LOAD_DIFF_PORT,   /**< the port, or the rate of the pulses      */
    SERVO_LOAD_DIFF_SUPPLY  /**< the voltage                              */
} servo_load_diff_t;

/** @brief The evaluation of a loaded curve against a free one.  The figures
 *         hold from SERVO_LOAD_IS_FREE_MORE on. */
typedef struct {
    servo_load_is_t is;     /**< what it says                             */
    servo_load_diff_t diff; /**< with OTHER: what differs                 */
    int8_t   pull;          /**< PULL and BOTH: -1 toward shorter pulses, 1
                                 toward longer ones; else 0               */
    uint16_t from_us;       /**< the pulses compared, us                  */
    uint16_t to_us;         /**< see from_us                              */
    float    free_ma[2];    /**< by way: the mean of the free passes, mA  */
    float    load_ma[2];    /**< of the loaded ones, mA                   */
    float    cost_ma[2];    /**< loaded less free, mA                     */
    float    noise_ma[2];   /**< the noise of cost_ma, +/-mA              */
    uint8_t  stood[2][2];   /**< passes left out as the servo stood in them:
                                 [0] of the free, [1] of the loaded curve,
                                 by way                                   */
} servo_load_result_t;

/**
 * @brief An empty curve for a sweep of a range.
 * @param c  Receives it; its key is zeroed.
 * @param lo The range's lower end, us.
 * @param hi Its upper end, us.
 * @return false, and the curve without a bin, for a range under
 *         SERVO_LOAD_SPAN_MIN_US or over SERVO_LOAD_SPAN_MAX_US.
 */
bool servo_load_begin(servo_load_curve_t *c, uint16_t lo, uint16_t hi);

/**
 * @brief A window of the sweep.
 * @param c       The curve.
 * @param w       The watch, zeroed at the start of each pass.
 * @param way     SERVO_LOAD_RISING or SERVO_LOAD_FALLING.
 * @param pass    The pass of that way, from 0.
 * @param us      The pulse in the middle of the window, us.
 * @param mean_ma Its mean current, mA, without a sign.
 * @param peak_ma Its highest 1ms sample, mA, without a sign.
 * @return what it looks like
 */
servo_load_sign_t servo_load_window(servo_load_curve_t *c, servo_load_watch_t *w,
                                    unsigned way, unsigned pass, uint16_t us,
                                    uint16_t mean_ma, uint16_t peak_ma);

/**
 * @brief What keeps two curves from being compared.
 * @param a One key.
 * @param b The other.
 * @return the first difference; SERVO_LOAD_SAME for none
 */
servo_load_diff_t servo_load_same(const servo_load_key_t *a,
                                  const servo_load_key_t *b);

/**
 * @brief The evaluation (the file's head).
 * @param loaded The curve with the load.
 * @param bare   The curve without it.
 * @param out    Receives it.
 */
void servo_load_compare(const servo_load_curve_t *loaded,
                        const servo_load_curve_t *bare,
                        servo_load_result_t *out);

/**
 * @brief The finding as the CSV has it, "friction".
 * @param is The finding.
 * @return the word, English; "" past the last one
 */
const char *servo_load_word(servo_load_is_t is);

#ifdef __cplusplus
}
#endif
