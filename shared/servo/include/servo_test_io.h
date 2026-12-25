/**
 * @file
 * @brief What the automatic servo test reads and what it hands out: the
 *        supply's readings, the INA3221's windows and the encoder's readings it
 *        is fed, what it wants done, and the items of its outbox.  A caller
 *        that feeds a run or carries its files to the card, and steps none,
 *        includes this alone, as servo_screen.h does; the engine is
 *        servo_test.h.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------- what it reads */

/** @brief One reading of the supply, as SUPPLY has it (supply_state_t). */
typedef struct {
    float    v,             /**< the voltage at the output, V */
             i;             /**< the current at the output, A */
    float    set_v;         /**< the voltage set point, read back       */
    float    set_i;         /**< the current limit, read back           */
    uint8_t  mode;          /**< 0 off, 1 CV, 2 CC (supply_mode_t)      */
    bool     output;        /**< switched on                            */
    bool     online;        /**< the supply answers                     */
    bool     ok;            /**< voltage and current both arrived       */
    uint8_t  trip;          /**< nonzero: tripped (supply_trip_kind_t)  */
    uint16_t samples;       /**< readings the supply took, mod 65536    */
    uint32_t taken_ms;      /**< when the panel had it, on the run's clock */
} servo_test_reading_t;

/** @brief One 50ms window of INA3221 CH1, as the window ring carries it
 *         (sense_link_win_t).
 *
 * A clipped sample counts in the three currents at the end of the range it
 * read. */
typedef struct {
    uint16_t number;        /**< the window's, modulo 65536             */
    bool     current;       /**< it holds current samples               */
    bool     voltage;       /**< it holds bus voltage samples           */
    uint8_t  clipped;       /**< samples at an end of the range         */
    int16_t  mean_ma;       /**< the mean current, mA, signed           */
    int16_t  max_ma;        /**< the highest current, mA, signed        */
    int16_t  min_ma;        /**< the lowest current, mA, signed         */
    uint16_t mean_mv;       /**< the mean bus voltage at the load side
                                 of the shunt, mV                       */
    uint16_t min_mv;        /**< the lowest of it, mV                   */
    /** @brief The latest it can have closed, on the run's clock
     *         (sense_link_win_t.taken_ms): windows that arrive together carry
     *         times 50ms apart.
     *
     * The window began SERVO_TEST_WIN_MS before. */
    uint32_t taken_ms;
} servo_test_win_t;

/** @brief Readings of the encoder kept for matching with the supply's rows.
 *
 * The panel has one about every 40ms, so 16 span 640ms: more than
 * SERVO_TEST_ENC_STALE_MS. */
#define SERVO_TEST_ENC_HIST          16u

/** @brief A kept reading. */
typedef struct {
    uint32_t ms;            /**< when the panel had it                   */
    uint16_t raw;           /**< RAW ANGLE, 0 to 4095                    */
} servo_test_enc_sample_t;

/** @brief What a reading of the angle node says of gravity. */
typedef enum {
    SERVO_GRAV_NONE = 0, /**< no reading of the node                    */
    SERVO_GRAV_UPRIGHT,  /**< the node stands within 3° of vertical: its two
                              angles do not tell the direction          */
    SERVO_GRAV_OK,       /**< the direction is known                    */
} servo_grav_state_t;

/** @brief Gravity's direction in the angle node's frame. */
typedef struct {
    uint8_t state;       /**< servo_grav_state_t                        */
    uint8_t n;           /**< of how many independent readings g is the
                              mean; 1 for one                           */
    float   g[3];        /**< it, 1g long, the node's ZERO left out     */
} servo_grav_t;

/** @brief One reading of the output encoder, as the SENSE page has it. */
typedef struct {
    bool     valid;         /**< the part answers, detects its magnet and
                                 has an angle                           */
    uint16_t raw;           /**< RAW ANGLE, 0 to 4095                   */
    uint16_t still_ms;      /**< the angle within the tolerance for this
                                 long at the reading; from the IMU, the
                                 still time of IMU AXIS alone           */
    uint32_t taken_ms;      /**< when the panel had it, on the run's clock;
                                 for one not valid, when it was found so */
    bool     gap;           /**< readings before this one were lost: the
                                 angle between is not known, as after a
                                 reading that is not valid             */
    bool     no_magnet;     /**< not valid because the part answers and
                                 detects no magnet (STATUS MD clear)   */
    bool weak,                              /**< valid, with the field too weak (ML): the angle's noise is not specified */
         strong;                            /**< valid, with the field too strong (MH): likewise */
    bool     exact;         /**< deg holds the source's own angle, finer
                                 than raw: the IMU's (servo_angle_enc()) */
    float    deg;           /**< that angle from count 0, ° -180 to 180 */
    servo_grav_t grav;      /**< the angle node's: gravity in its frame, also
                                 in a reading with no angle about the axis
                                 read; none from another source         */
} servo_test_enc_t;

/**
 * @brief @p raw from @p center on the circle, degrees, -180 to just under 180:
 *        360 / 4096 a count.  The difference of any two counts the shortest way
 *        round.
 *
 * @param raw    Encoder count, 0 to 4095.
 * @param center Center count, 0 to 4095.
 * @return angle, degrees, -180 up to just under 180.
 */
float servo_test_enc_deg(uint16_t raw, uint16_t center);

/**
 * @brief @p deg on the circle: -180 to just under 180.
 *
 * @param deg Angle, degrees.
 * @return angle, degrees, -180 up to just under 180.
 */
float servo_test_enc_wrap(float deg);

/** @brief What the run wants done, from servo_test_step(). */
typedef struct {
    bool     set;           /**< the set points to set_v and set_i      */
    float set_v,                            /**< the voltage to set, V                  */
          set_i;                            /**< the current limit to set, A            */
    bool     on;            /**< the output on, after the set points    */
    bool     off;           /**< the output off                         */
    bool     command;       /**< the servo to cmd_us, at once (no slew) */
    uint16_t cmd_us;                    /**< the pulse, µs */
    bool     release;       /**< the servo let go, to its center        */
    bool     disarm;        /**< the bench to SAFE: the run ended on an
                                 error (servo_test_abort_error())       */
} servo_test_do_t;

/** @brief What the caller knows each step. */
typedef struct {
    bool  armed;  /**< the bench is ARMED */
    float v_max;            /**< the voltage cap in force: SUPPLY's caps,
                                 VOLTAGE MAX and the module's input clamp */
} servo_test_in_t;

/* --------------------------------------------------- what it hands out */

/** @brief Bytes of a run's `info` cell, the terminator included: the
 *         panel's run description (LOG_INFO_MAX in log_info.h), carried on
 *         the first data row of ATESTnnn.CSV, LIMITnnn.CSV and
 *         RUDDRnnn.CSV. */
#define SERVO_RUN_INFO_MAX 208u
/** @brief The key of `info` on the last CSV row of a run cut short, and the
 *         report's reason in English after it: `end=STOP`, `end=ERROR LIMIT`.
 *         A reader takes the run's description from the first row and skips a
 *         key it does not know (log_info_parse()). */
#define SERVO_RUN_END_KEY "end="

/**
 * @brief The end word (SERVO_RUN_END_KEY) after what @p cell holds, with a `&`
 *        between them.  Left out where the cell then passes
 *        SERVO_RUN_INFO_MAX, which no reader takes: the run's one row holds
 *        its description too, and the report names the reason all the same.
 * @param cell The `info` cell so far, terminated; the end word is added.
 * @param n    Size of @p cell, bytes.
 * @param word The reason, English.
 */
void servo_run_end_word(char *cell, size_t n, const char *word);

/** @brief The longest line a log row or a report line takes, terminator
 *         included: the CSV's header with the angle source's columns is
 *         252 characters, and the first data row carries the `info` cell
 *         beside its figures. */
#define SERVO_TEST_LINE_MAX (256u + SERVO_RUN_INFO_MAX)

/** @brief What the run hands out for the caller to write. */
typedef enum {
    SERVO_TEST_OUT_NONE = 0, /**< nothing waits */
    SERVO_TEST_OUT_OPEN,    /**< a run begins: its files are opened     */
    SERVO_TEST_OUT_CSV,     /**< one line of the CSV                    */
    SERVO_TEST_OUT_TXT,     /**< one line of the report                 */
    SERVO_TEST_OUT_END,     /**< the run's files are complete           */
    SERVO_TEST_OUT_OPEN_TXT,/**< a report alone begins: a TXT, no CSV    */
} servo_test_out_t;

#ifdef __cplusplus
}
#endif
