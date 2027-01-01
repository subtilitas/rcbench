/**
 * @file
 * @brief The automatic servo test: a servo stepped through supply voltages, its
 *        current measured at rest, moving and holding, its travel timed from
 *        the supply's current, then the voltage walked down until it no longer
 *        moves.
 *
 * The servo is a PWM (pulse-width modulation) servo on the bench's surface
 * outputs, and the supply is the one SUPPLY drives: the PD mini, or the
 * panel's model of it.  Nothing measures the horn, so every result is read
 * off the servo rail's current, at the rate its meter reports it.
 *
 * The meter.  A run reads one meter from its start to its end, the one its
 * configuration names (cfg.meter.kind):
 *
 *   PD mini   the supply's own readings (servo_test_reading()), about 10 a
 *             second.  The model stands in for it with no IOmcu.
 *   INA3221   the 50ms windows of the INA3221's CH1
 *             (servo_test_window()), 20 a second: each one's mean current
 *             and mean bus voltage are the reading, its highest and lowest
 *             1ms sample give the peak, its lowest bus voltage the step's
 *             lowest voltage.  The supply is still read for its state --
 *             answering, output, trip, set point, mode -- and none of its
 *             voltages or currents is used or logged.
 *
 * A reading is a point in time on the PD mini and 50ms long on the
 * INA3221 (cfg.meter.span_ms).  IDLE and HOLD take the windows that lie
 * wholly inside them: a window that began before the phase is in neither.
 * The window open at a command is MOVE's.  Moves are timed by the panel
 * from the windows as from the supply's readings, so a travel time on the
 * INA3221 is late by up to one window and one poll, an upper bound, and
 * TRAVEL TIME is not checked.
 *
 * Signed current.  A negative current is a reading.  The limits, the peak
 * and Stall threshold compare its magnitude, in whole mA (servo_test_over_a()),
 * and the CSV keeps the sign.  A clipped window -- a 1ms sample at an end
 * of the INA3221's range -- is a reading as well: its figures are the
 * values the part gave, a lower bound, and the report counts such windows.
 *
 * Per voltage step, in this order:
 *
 *   SET     the set point asked, and waited for until the supply reads it
 *           back (SERVO_TEST_SET_TOL_V), at most SERVO_TEST_SET_TIMEOUT_MS;
 *           the first step also waits for the output to read on;
 *   SETTLE  the TEST page's SETTLE, with the servo at its center;
 *   IDLE    SERVO_TEST_IDLE_MS at the center: the idle current, and its
 *           noise, the standard deviation of those readings.  The step's
 *           threshold is the larger of SERVO_TEST_MOVE_MIN_A and
 *           SERVO_TEST_NOISE_K times that noise;
 *   MOVE    a step command to the far end.  A move shows movement when a
 *           reading lies more than the threshold from the level before
 *           the command.  It has arrived at the first reading back within
 *           SERVO_TEST_BAND_A of that end's holding level, after a reading
 *           of the movement more than the threshold above that level; the
 *           travel time runs from the command to that reading.  A
 *           destination held harder than the servo moves, an end pushing
 *           on a stop, is never passed: there the move has arrived at the
 *           first of two readings in a row within SERVO_TEST_BAND_A of the
 *           level and of each other, after movement.  A move with
 *           movement that does not arrive in SERVO_TEST_TRAVEL_TIMEOUT_MS,
 *           plus the meter's lag (servo_test_travel_window_ms()), is late;
 *           one that shows no movement in that time is unseen: not timed
 *           and not late.  The rules are servo_move.h's, fed one reading
 *           at a time;
 *   HOLD    the longer of DWELL and SERVO_TEST_HOLD_MIN_MS at that end:
 *           the holding current there, and the holding level the next move
 *           to that end falls back to.
 *
 * A step's first two moves, from the center to the low end and on to the
 * high end, are not counted: they measure each end's holding level.  The
 * counted moves go end to end from there, for MOVEMENTS moves or TEST
 * TIME, as LENGTH BY says.  Before an end's holding level is known the
 * idle current stands in for it.
 *
 * The brown-out test follows: from SERVO_TEST_BROWNOUT_START_V (or the cap,
 * if lower) down in steps of STEP to LOWEST VOLTAGE, the floor (cfg.bo_step_v,
 * cfg.bo_floor_v), each one SET, SETTLE and IDLE as above and then
 * SERVO_TEST_BROWNOUT_MOVES moves, center to the high end and back to the
 * low end.  The k-th voltage is the start less k steps, to 0.01V
 * (servo_test_brownout_v()); a floor off that grid is the last voltage
 * itself, a step shorter than STEP.  A floor at or above the start leaves
 * one voltage, the start; a supply whose lowest set point lies above the
 * floor raises the floor to it.  A voltage shows no movement when no
 * reading of any of those moves lies more than that voltage's threshold
 * from the level before its command; the walk stops there, or at the
 * floor.
 *
 * The output encoder.  With an AS5600 on the horn shaft (cfg.enc_on) the run
 * also reads the angle, from servo_test_encoder(), and reports it beside the
 * current's figures; the current's rules above are unchanged and the angle
 * decides nothing: not the verdict, not a limit.  For each move, from its
 * command to the next:
 *
 *   moved    the angle leaves SERVO_TEST_ENC_MOVED_DEG of the angle read
 *            before the command, when that reading is younger than
 *            SERVO_TEST_ENC_STALE_MS.  The distance is taken on the
 *            circle, the shortest way round, 0 to 180 degrees;
 *   settled  after it has moved, a reading whose STILL_MS is at least
 *            SERVO_TEST_ENC_HOLD_MS and whose still time began after the
 *            command: the angle has stayed within SERVO_TEST_ENC_TOL_COUNTS
 *            counts (1.05 degrees) of an anchor for that long.  The travel
 *            time is the start of that stillness minus the command, which
 *            the IOmcu's 2ms sample interval resolves whatever the
 *            polling interval.  It includes the command's way from the
 *            panel to the pin, up to one poll interval and one PWM frame,
 *            not measured;
 *   end angle the last reading of a settled move, from the center count
 *            (cfg.enc_center); the angle error is that minus the commanded
 *            angle of the end (cfg.enc_cmd_deg).
 *
 * The circle.  The sensor's count wraps from 4095 to 0 and every angle is a
 * position on one turn, so no two angles are subtracted or averaged as
 * plain numbers.  An angle is the count less the center count taken the
 * shortest way, -180 to just under +180 degrees.  A step's end angles at
 * one end are averaged as offsets from the first of them, each offset the
 * shortest way, and the mean is put back on the circle
 * (servo_test_enc_end()); the angle error is wrapped to the same range.
 * Two readings 2 counts apart either side of the half turn from the center
 * are 0.18 degrees apart, and ends read at +179.9 and -179.9 degrees
 * average to 180, shown as -180.0.
 *
 * More than 180 degrees.  One turn is all the sensor tells apart.  A servo
 * whose ends lie more than 180 degrees apart is reported correctly while
 * each end lies within 180 degrees of the center: the two ends are never
 * subtracted from each other.  An end further than 180 degrees from the
 * center is reported 360 degrees off (+200 as -160); its angle error is
 * still right while the commanded angle names the same position, since the
 * error is wrapped.  A move is "moved" by the shortest way between its
 * start and the reading, so a move that ends within
 * SERVO_TEST_ENC_MOVED_DEG of a whole turn from its start reads unmoved,
 * and the direction of a move is not judged.  Turns are not counted: a
 * winch servo's travel of several turns is not measured.
 *
 * The magnet.  A reading is an angle only while the sensor detects its
 * magnet (STATUS MD, as5600.h); the link hands out no other
 * (sense_link_enc()).  A reading without one arrives as not valid with
 * no_magnet set: it ends the angle's validity as any invalid reading does
 * -- no angle in the CSV, a move that had not settled not counted -- and
 * the report says how often it happened.  A reading with the field too weak
 * or too strong (ML, MH) is an angle and is used; the report counts them.
 *
 * The part not answering.  A reading not valid without no_magnet is the
 * part not answering, and the first one after from a part that answers --
 * an angle, or no magnet -- ends that gap (servo_gap.h).  A gap of up to
 * SERVO_GAP_MAX_MS that starts SERVO_GAP_EVERY_MS or more after the start of
 * the one before is ridden through: its readings are none, so no angle is
 * judged in it, a move open across it that had not settled is not counted,
 * the CSV's angle gap column holds its length on the first row at or after
 * its end, and the report counts the gaps and gives the longest.  A longer
 * gap ends the run as SERVO_TEST_AB_ENC_SILENT, 1ms past SERVO_GAP_MAX_MS at
 * the latest, and a second gap sooner than that ends it as
 * SERVO_TEST_AB_ENC_GAPS; both are errors.  With the IMU as the angle
 * source (cfg.enc_imu) the same gaps end it as SERVO_TEST_AB_IMU_SILENT and
 * SERVO_TEST_AB_IMU_GAPS, whose reasons name the IMU, and with the angle
 * node (cfg.enc_node too) as SERVO_TEST_AB_NODE_SILENT and _NODE_GAPS.  A run without
 * cfg.enc_on has no gaps.  The angle source feeds no protection, which is
 * what lets a run ride through: the meter's readings, which feed the stall
 * stop, do not get the allowance.
 *
 * A move that never left the tolerance is unmoved; one that moved and was
 * not still for SERVO_TEST_ENC_HOLD_MS before the next command is late.
 * Only counted moves are reported.  A deadband cannot be derived from
 * moves that go end to end, and is reported as not measured.
 *
 * What reads the current is described to the run (servo_test_meter_t), so
 * a meter whose readings lag and repeat, as the PD mini's do, gives travel
 * times that are an upper bound: TRAVEL TIME is reported against them and
 * not checked.
 *
 * The run is aborted -- the output asked off, the servo let go -- by STOP,
 * a disarm, link loss, leaving the screen, the operator taking the servo or
 * changing how it is driven, and touch events lost (the caller's,
 * servo_test_abort()), and by the supply (here): it stops answering, trips,
 * its output goes off, no new reading arrives for SERVO_TEST_STALE_MS, a
 * set point is not read back, a step above the voltage cap in force, a
 * current above Stall threshold for SERVO_TEST_STALL_ABORT_MS, or the supply in
 * constant current for SERVO_TEST_CC_ABORT_MS.  A run on the INA3221 also
 * ends when no window arrives for SERVO_TEST_WIN_STALE_MS and when the
 * INA3221 stops being the servo rail's meter (servo_test_meter_now()): it
 * never goes on with another meter.  A run with the encoder in use ends on
 * its gaps as above.  An aborted run is reported as ABORTED
 * with its reason and what it measured so far, and nothing fed to it after
 * its end changes either.
 *
 * Stall.  A reading whose magnitude is above Stall threshold on a
 * characterisation step fails the run, and readings above it for
 * SERVO_TEST_STALL_ABORT_MS without one at or under it end the run.  On
 * the INA3221 the reading is the window's mean and the time counts from
 * the window's start, so 20 windows in a row end it.  A supply in constant
 * current holds its current limit: with Stall threshold at or above the limit no
 * reading is above Stall threshold, and the constant-current rule ends the run
 * instead, whatever Stall threshold is.  Constant current for less than
 * SERVO_TEST_CC_ABORT_MS fails nothing: the report counts those readings.
 *
 * A state machine fed readings and stepped with the time, so the host suite
 * runs it against the servo and supply models; it moves nothing itself.
 * What it wants done comes back from servo_test_step().  Its log rows and
 * report lines leave through an outbox (servo_test_peek()), so the card is
 * written by whoever owns the card.
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "servo_gap.h"
#include "servo_move.h"
#include "servo_str.h"
#include "servo_test_io.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ---------------------------------------------------------- the method */

/** @brief The characterisation steps a run can carry: 4.8, 6.0, 7.4, 8.4V. */
#define SERVO_TEST_STEPS_MAX         4u
/** @brief Above this a step is an HV (high voltage) step: a standard servo's
 *         rating is 4.8 to 6.0V. */
#define SERVO_TEST_HV_ABOVE_V        6.0f

/** @brief The brown-out walk: where it starts, and the defaults of how far
 *         each step goes down (STEP) and of the lowest voltage it asks for
 *         (LOWEST VOLTAGE), which a configuration's 0 stands for.
 *
 * A supply whose lowest set point is higher stops it there. */
#define SERVO_TEST_BROWNOUT_START_V  5.0f
#define SERVO_TEST_BROWNOUT_STEP_V   0.2f  /**< the default of how far each step goes down, V */
#define SERVO_TEST_BROWNOUT_FLOOR_V  3.0f  /**< the default of the lowest voltage the walk asks for, V */
/** @brief STEP's lowest value, V: the settings' (SET_SERVO_BO_STEP). */
#define SERVO_TEST_BROWNOUT_STEP_MIN_V  0.1f
/** @brief STEP's highest value, V. */
#define SERVO_TEST_BROWNOUT_STEP_MAX_V  1.0f
/** @brief LOWEST VOLTAGE's lowest value, V: the settings'
 *         (SET_SERVO_BO_FLOOR). */
#define SERVO_TEST_BROWNOUT_FLOOR_MIN_V 2.0f
/** @brief LOWEST VOLTAGE's highest value, V. */
#define SERVO_TEST_BROWNOUT_FLOOR_MAX_V 4.8f
/** @brief The most voltages a walk holds: from START to the lowest floor in
 *         the smallest step, both ends included, (5.0 - 2.0) / 0.1 + 1. */
#define SERVO_TEST_BROWNOUT_MAX      31u
/** @brief Moves at each brown-out voltage: center to the high end, then to the
 *         low end. */
#define SERVO_TEST_BROWNOUT_MOVES    2u

/** @brief The smallest threshold.
 *
 * A step's threshold is the larger of this and SERVO_TEST_NOISE_K times its
 * idle noise.  A reading more than the threshold from the level before a
 * command is the servo moving, and more than it above an end's holding level is
 * the move not yet there.  The move rules are servo_move.h's; these are its
 * constants. */
#define SERVO_TEST_MOVE_MIN_A        SERVO_MOVE_MIN_A
#define SERVO_TEST_NOISE_K           SERVO_MOVE_NOISE_K  /**< the idle noise's multiple in the threshold */
/** @brief Back within this of the holding level, and not above it by the
 *         threshold, is the move arrived. */
#define SERVO_TEST_BAND_A            SERVO_MOVE_BAND_A

/** @brief The idle readings of a step last this long, ms. */
#define SERVO_TEST_IDLE_MS           1000u
/** @brief The shortest hold measured at an end, whatever DWELL says: at 10
 *         readings a second, six readings. */
#define SERVO_TEST_HOLD_MIN_MS       600u
/** @brief A move not arrived this long after its command is late; a meter's lag
 *         is added, since its readings show an arrival that much later. */
#define SERVO_TEST_TRAVEL_TIMEOUT_MS SERVO_MOVE_TIMEOUT_MS
/** @brief A set point counts as taken once read back within this. */
#define SERVO_TEST_SET_TOL_V         0.05f
#define SERVO_TEST_SET_TIMEOUT_MS    3000u  /**< a set point not taken in this long ends the run, ms */
/** @brief No new reading for this long ends the run: SUPPLY_LINK_STALE_MS. */
#define SERVO_TEST_STALE_MS          1500u
/** @brief Above Stall threshold for this long ends the run. */
#define SERVO_TEST_STALL_ABORT_MS    1000u
/** @brief The supply in constant current for this long ends the run. */
#define SERVO_TEST_CC_ABORT_MS       1000u
/** @brief A run on the INA3221: no window for this long ends it, 4 windows of
 *         50ms.
 *
 * The limit run (servo_limrun.h) takes the same figure. */
#define SERVO_TEST_WIN_STALE_MS      200u
/** @brief One window of the INA3221: SENSE_WINDOW_MS. */
#define SERVO_TEST_WIN_MS            50u
/** @brief A run whose idle current is below minus this says the shunt is fitted
 *         the other way round. */
#define SERVO_TEST_NEG_IDLE_A        0.020f
/** @brief The INA3221's shunt voltage at the end of its range, in microvolts:
 *         code 4095 at 40 uV. */
#define SERVO_TEST_INA3221_END_UV    163800u
/** @brief The most moves a step makes, LENGTH BY TIME included. */
#define SERVO_TEST_MOVES_MAX         1000u

/** @brief The output encoder's constants.  The tolerance is the IOmcu's
 * SENSE_ENC_STILL_TOL, test_as5600 holds the two equal. */
#define SERVO_TEST_ENC_TOL_COUNTS    12u
/** @brief The same in degrees: 12 counts of 360 / 4096. */
#define SERVO_TEST_ENC_TOL_DEG       1.0547f
/** @brief The angle is still when its STILL_MS reaches this. */
#define SERVO_TEST_ENC_HOLD_MS       100u
/** @brief A move has moved when the angle is further than this from where it
 *         started. */
#define SERVO_TEST_ENC_MOVED_DEG     2.0f
/** @brief The angle read before a command is the move's start while younger
 *         than this. */
#define SERVO_TEST_ENC_STALE_MS      500u

/* ------------------------------------------------------ what it is told */

/** @brief Which meter a run reads. */
typedef enum {
    SERVO_TEST_METER_PDMINI = 0,    /**< the supply's own readings      */
    SERVO_TEST_METER_INA3221,       /**< CH1's 50ms windows             */
    SERVO_TEST_METER_MODEL,         /**< the panel's model of the supply */
} servo_test_meter_kind_t;

/** @brief Why a run reads the PD mini with the INA3221 on in SETUP: the
 *         condition of servo_source.h that does not hold. */
typedef enum {
    SERVO_TEST_INA_NONE = 0,    /**< not on in SETUP, or it is the meter */
    SERVO_TEST_INA_OLD,         /**< the IOmcu is older than 4.11  */
    SERVO_TEST_INA_NOT_HELD,    /**< it does not hold the set-up         */
    SERVO_TEST_INA_SILENT,      /**< the part does not answer            */
    SERVO_TEST_INA_NO_WINDOW,   /**< no fresh window with current        */
    SERVO_TEST_INA_RESET,       /**< it reset itself                     */
    SERVO_TEST_INA_SETTLING,    /**< working for less than 1s            */
    SERVO_TEST_INA_MODEL,       /**< the supply is the panel's model     */
    SERVO_TEST_INA_COUNT
} servo_test_ina_t;

/** @brief What reads the servo's current, for what its travel times are
 *         worth. */
typedef struct {
    uint8_t  kind;          /**< servo_test_meter_kind_t                */
    uint16_t span_ms;       /**< how long one reading is: 0 for a point
                                 in time, 50 for a window               */
    uint16_t shunt_dmohm;   /**< the INA3221's shunt in 0.1mOhm, as SETUP
                                 holds it; 0 for none stated            */
    uint16_t range_ma;      /**< the current at the end of its range; 0
                                 for none stated                        */
    /** @brief For the report: "PD mini", "INA3221 0x41 CH2". */
    char     name[20];
    uint16_t lag_ms;        /**< from a change of current to the first
                                 reading that shows it, typical; 0 for
                                 none stated                            */
    bool     repeats;       /**< a reading can repeat the last value for
                                 several readings                       */
    bool     upper_bound;   /**< travel times are an upper bound: TRAVEL
                                 TIME is reported, not checked          */
} servo_test_meter_t;

/** @brief The PD mini's own meter: read every 102 to 106ms, a change of
 *         current shows about 300ms later (median 0.31s over two runs,
 *         2026-10-07), and its value often repeats over several readings. */
#define SERVO_TEST_PDMINI_LAG_MS     300u

/**
 * @brief Describe the PD mini as the run meter.
 *
 * @param m Meter description to fill. NULL is ignored.
 */
void servo_test_meter_pdmini(servo_test_meter_t *m);

/**
 * @brief The panel's model of the supply: no lag of its own and no repeats, and
 *        its travel times held to what a run on the PD mini can check.
 *
 * @param m Meter description to fill. NULL is ignored.
 */
void servo_test_meter_model(servo_test_meter_t *m);

/**
 * @brief An INA3221 channel on a shunt of @p shunt_dmohm, in 0.1mOhm (1000 for
 *        0.1Ohm, which ends the range at 1.638A), named "INA3221" until the
 *        caller names the channel, read in 50ms windows: a change of current
 *        shows in the window that closes after it, up to 50ms later, and the
 *        panel times a move from the windows, so travel times are an upper
 *        bound.
 *
 * @param m           Meter description to fill. NULL is ignored.
 * @param shunt_dmohm Shunt resistance, 0.1mOhm.
 */
void servo_test_meter_ina3221(servo_test_meter_t *m, uint16_t shunt_dmohm);

/**
 * @brief Whether @p a is above @p limit_a: both in whole mA, @p a by its
 *        magnitude.  The one comparison the verdict and the report make of a
 *        current against IDLE CURRENT, HOLD CURRENT and Stall threshold.
 *
 * @param a       Current, A.
 * @param limit_a Limit, A.
 * @return true when the magnitude of a, in whole mA, is above limit_a in whole
 *        mA.
 */
bool servo_test_over_a(float a, float limit_a);

/**
 * @brief Configuration of a run: the plan, the servo, the limits and the
 *        settings the report shows.
 */
typedef struct {
    /* What runs. */
    float    steps_v[SERVO_TEST_STEPS_MAX];  /**< the supply voltage of each step, V */
    uint8_t  step_count;  /**< steps in steps_v */
    bool     brownout;  /**< a brown-out walk follows the steps */
    /** @brief The brown-out walk's LOWEST VOLTAGE, V; held to its range,
     *         0 for the default. */
    float    bo_floor_v;
    /** @brief Its STEP, V; held to its range, 0 for the default. */
    float    bo_step_v;
    float    i_limit;       /**< the current limit through the run, A   */

    /* The servo: its center and the two ends the moves go between. */
    uint16_t center_us;     /**< the servo's center, us                 */
    uint16_t end_lo_us;     /**< the low end of the moves, us           */
    uint16_t end_hi_us;     /**< the high end of the moves, us          */

    /* The TEST page. */
    uint16_t settle_ms,   /**< wait after a set point is taken, ms */
             dwell_ms;    /**< the hold at each end, ms; at least SERVO_TEST_HOLD_MIN_MS counts */
    bool     by_moves;      /**< LENGTH BY MOVES; TIME otherwise        */
    uint16_t moves;  /**< moves a step makes with by_moves */
    uint16_t time_s;  /**< seconds a step lasts without by_moves */

    /**
     * @brief The pass/fail limits; 0 is not checked, and Stall threshold always is.
     */
    float idle_max_a,                       /**< the idle current's pass limit, A       */
          hold_max_a;                       /**< the holding current's pass limit, A    */
    uint16_t travel_max_ms;             /**< the travel time's pass limit, ms */
    /** @brief The stall current's limit, A; the stall check always runs */
    float    stall_a;

    bool     report;        /**< a TXT report beside the CSV            */

    /* The output encoder: off leaves the run, the CSV and the report as
     * they are without one. */
    bool     enc_on;  /**< an angle source is in use */
    uint16_t enc_center;    /**< the count at the servo's neutral       */
    float    enc_cmd_deg[2];/**< the commanded angle of the low and the
                                 high end, the screen's degrees          */
    /** @brief The angle source's name (servo_angle_name()): "AS5600",
     *         "IMU X+"; empty names the AS5600.  The CSV's last column and
     *         the report's Angle source line. */
    char     enc_source[12];
    /** @brief The angle source is the IMU or the angle node: its silence
     *         and its gaps end the run as SERVO_TEST_AB_IMU_SILENT and
     *         _IMU_GAPS, which name it; false names the AS5600. */
    bool     enc_imu;
    /** @brief With enc_imu: the source is the angle node, whose silence
     *         and gaps end the run as SERVO_TEST_AB_NODE_SILENT and
     *         _NODE_GAPS. */
    bool     enc_node;
    /** @brief The source is switched on and gave no answer at the start:
     *         enc_on is false for the whole run, and the report says it. */
    bool     enc_silent;

    /* For the report only: the settings in force. */
    char     dut[24];  /**< the servo's name, for the report */
    char     servo_id[24];  /**< the labelled servo's id; "" for none */
    char     type[20];  /**< the servo's type, for the report */
    char     danger[40];    /**< the red tag, or empty                  */
    bool     hv;            /**< HV SERVO                               */
    uint16_t min_us,     /**< PULSE MIN, us */
             max_us,     /**< PULSE MAX, us */
             frame_hz;   /**< the frame rate of the pulses, Hz */
    int16_t  trim_us;  /**< the trim, us */
    bool     reverse;  /**< the output is reversed */
    uint8_t  travel_deg,   /**< the horn's travel, degrees */
             range_pct;    /**< the range, percent */
    bool     model;         /**< the supply is the panel's model        */
    servo_test_meter_t meter;  /**< the meter of the run */
    uint32_t meter_changes; /**< the meter's change count at the start
                                 (servo_test_meter_now())               */
    uint8_t  ina_why;       /**< servo_test_ina_t: why the INA3221 that is
                                 on in SETUP is not this run's meter    */
    char     firmware[16];  /**< the servo's firmware, for the report */
    /** @brief The `info` cell of ATESTnnn.CSV's first data row
     *         (log_info.h), "" for an empty one. */
    char     info[SERVO_RUN_INFO_MAX];
    /**
     * @brief The report's language: a table of SERVO_STR_COUNT entries, each
     *        NULL for the English, or NULL for English throughout.  The CSV is
     *        English whatever this says, so tools parse every run alike.
     */
    const char *const *text;
} servo_test_cfg_t;

/**
 * @brief The run's angle source by name.
 * @param c The run's settings.
 * @return c->enc_source, or "AS5600" while it is empty.
 */
static inline const char *servo_test_enc_source(const servo_test_cfg_t *c)
{
    return (c->enc_source[0] != '\0') ? c->enc_source : "AS5600";
}

/* ------------------------------------------------------ what it reports */

/** @brief Whether a run is idle, running or done. */
typedef enum {
    SERVO_TEST_IDLE = 0,    /**< never started                          */
    SERVO_TEST_RUNNING,     /**< phase says at which step */
    SERVO_TEST_DONE,        /**< finished or aborted                    */
} servo_test_state_t;

/** @brief The phase of a running test. */
typedef enum {
    SERVO_TEST_PH_NONE = 0, /**< no run */
    SERVO_TEST_PH_SET,      /**< the set point asked, its read-back waited
                                 for */
    SERVO_TEST_PH_SETTLE,   /**< the servo at its center, nothing measured */
    SERVO_TEST_PH_IDLE,     /**< the idle current and its noise */
    SERVO_TEST_PH_MOVE,     /**< from a step command to its arrival */
    SERVO_TEST_PH_HOLD,     /**< the holding current at an end */
} servo_test_phase_t;

/** @brief Why a run was aborted. */
typedef enum {
    SERVO_TEST_AB_NONE = 0, /**< not aborted */
    SERVO_TEST_AB_STOP,     /**< STOP */
    SERVO_TEST_AB_DISARMED, /**< the bench went SAFE */
    SERVO_TEST_AB_LINK,     /**< the link to the IOmcu lost */
    SERVO_TEST_AB_LEFT,     /**< the SERVO screen left */
    SERVO_TEST_AB_OPERATOR, /**< ended by its own control on the screen */
    SERVO_TEST_AB_SETTINGS, /**< the pulse mapping changed under it */
    SERVO_TEST_AB_TOUCH,    /**< touch events lost: one may have been STOP
                                 TEST */
    SERVO_TEST_AB_SUPPLY_LOST, /**< the supply stopped answering */
    SERVO_TEST_AB_TRIPPED,     /**< the supply tripped */
    SERVO_TEST_AB_SUPPLY_OFF,  /**< its output went off without a trip */
    SERVO_TEST_AB_STALE,       /**< no new supply reading for
                                    SERVO_TEST_STALE_MS */
    SERVO_TEST_AB_NOT_ON,      /**< the output did not read on within
                                    SERVO_TEST_SET_TIMEOUT_MS */
    SERVO_TEST_AB_SET_NOT_TAKEN, /**< a set point not read back in that time */
    SERVO_TEST_AB_CAP,           /**< a step above the voltage cap */
    SERVO_TEST_AB_STALL,        /**< above Stall threshold for
                                     SERVO_TEST_STALL_ABORT_MS */
    SERVO_TEST_AB_CC,           /**< the supply in constant current      */
    /* A run on the INA3221. */
    SERVO_TEST_AB_WIN_STALE,    /**< no window for SERVO_TEST_WIN_STALE_MS */
    SERVO_TEST_AB_INA_RESET,    /**< the part reset itself               */
    SERVO_TEST_AB_INA_SILENT,   /**< it stopped answering                */
    SERVO_TEST_AB_INA_NO_WINDOW,/**< its windows hold no current         */
    SERVO_TEST_AB_INA_SETUP,    /**< the IOmcu no longer holds its
                                     set-up, or it is off in SETUP       */
    SERVO_TEST_AB_INA_METER,    /**< it stopped being the meter, the
                                     condition not known                 */
    /* A run with the angle source in use (servo_gap.h): the AS5600's
     * codes, then the IMU's (cfg.enc_imu), servo_test_angle_abort(). */
    SERVO_TEST_AB_ENC_SILENT,   /**< the AS5600 did not answer for longer
                                     than SERVO_GAP_MAX_MS               */
    SERVO_TEST_AB_ENC_GAPS,     /**< it stopped answering again less than
                                     SERVO_GAP_EVERY_MS after the start of
                                     the last time                       */
    SERVO_TEST_AB_IMU_SILENT,   /**< the IMU gave no reading for longer
                                     than SERVO_GAP_MAX_MS               */
    SERVO_TEST_AB_IMU_GAPS,     /**< it went silent again less than
                                     SERVO_GAP_EVERY_MS after the start of
                                     the last time                       */
    /* The same two with the angle node as the source (cfg.enc_node). */
    SERVO_TEST_AB_NODE_SILENT,  /**< the angle node gave no reading for
                                     longer than SERVO_GAP_MAX_MS        */
    SERVO_TEST_AB_NODE_GAPS,    /**< it went silent again less than
                                     SERVO_GAP_EVERY_MS after the start of
                                     the last time                       */
    /* A run on a servo node port (servo_node_run.h). */
    SERVO_TEST_AB_SNODE_LOST,   /**< the servo node's link lost          */
    SERVO_TEST_AB_SNODE_LATE,   /**< its windows late twice in 10s       */
    SERVO_TEST_AB_SNODE_LEFT,   /**< it left ARMED under the run         */
    SERVO_TEST_AB_SNODE_STALL,  /**< its stall rule stopped the run      */
    SERVO_TEST_AB_SNODE_SESSION,/**< a programmer session through the
                                     page tunnel cut: no answer in 1000ms */
    SERVO_TEST_AB_SNODE_RANGE,  /**< a pulse past the node channel's
                                     CHAN_CFG range                      */
    /* The asks of LIMIT RUN and RUDDER AUTO (servo_ask.h). */
    SERVO_TEST_AB_DECLINED,     /**< the answer was to end it            */
    SERVO_TEST_AB_NO_ANSWER,    /**< none came within SERVO_ASK_MS       */
    /* While the comparison's ask waits on a servo node port. */
    SERVO_TEST_AB_SNODE_SAFE,   /**< SAFE asked of the servo node        */
    SERVO_TEST_AB_SNODE_ERROR,  /**< an error at the servo node          */
    SERVO_TEST_AB_FAULT,        /**< a fault of the IOmcu on the band    */
    SERVO_TEST_AB_SNODE_STOP,   /**< STOP pressed at the servo node      */
    /* An error of the bench that switched its outputs off, by its site, in
     * log_site_t's order (log_event.h).  The bench has acted on it already:
     * no error of the run's own (servo_test_abort_error()). */
    SERVO_TEST_AB_ERROR,        /**< `ERROR`, the site not known         */
    SERVO_TEST_AB_E_LIMIT,      /**< `ERROR LIMIT` */
    SERVO_TEST_AB_E_PROG5V,     /**< `ERROR PROG5V` */
    SERVO_TEST_AB_E_WATCHDOG,   /**< `ERROR WATCHDOG` */
    SERVO_TEST_AB_E_TOUCH,      /**< `ERROR TOUCH` */
    SERVO_TEST_AB_E_SUPPLY,     /**< `ERROR SUPPLY` */
    SERVO_TEST_AB_E_TRIP,       /**< `ERROR TRIP` */
    SERVO_TEST_AB_E_READING,    /**< `ERROR READING` */
    SERVO_TEST_AB_E_CARD,       /**< `ERROR CARD` */
    SERVO_TEST_AB_E_PROG,       /**< `ERROR PROG` */
    SERVO_TEST_AB_E_DIAL,       /**< `ERROR DIAL` */
    SERVO_TEST_AB_E_NODE,       /**< `ERROR NODE` */
    SERVO_TEST_AB_E_LINK,       /**< `ERROR LINK` */
    SERVO_TEST_AB_E_RENDER,     /**< `ERROR RENDER` */
    SERVO_TEST_AB_COUNT
} servo_test_abort_t;

/** @brief How a run ended. */
typedef enum {
    SERVO_TEST_PASS = 0,        /**< every limit checked was kept */
    SERVO_TEST_FAIL,            /**< a limit passed */
    SERVO_TEST_ABORTED,         /**< cut short; the abort reason says by
                                     what */
    /** @brief Nothing failed, and a counted move showed no movement: the
     *         current cannot tell that servo moving from one standing still. */
    SERVO_TEST_NOT_MEASURABLE,
} servo_test_verdict_t;

/** @brief Why a run would not start. */
typedef enum {
    SERVO_TEST_START_OK = 0,
    SERVO_TEST_START_NO_STEPS,   /**< no step and no brown-out chosen,
                                      more than SERVO_TEST_STEPS_MAX, or
                                      a NULL argument                   */
    SERVO_TEST_START_ABOVE_CAP,  /**< a step above the voltage cap or
                                      under the supply's lowest set point */
    SERVO_TEST_START_NO_SUPPLY,  /**< the supply does not answer        */
    SERVO_TEST_START_BAD_ENDS,   /**< the ends are not either side of the
                                      center                            */
} servo_test_start_t;

/** @brief A mean, kept as a sum. */
typedef struct {
    float    sum;  /**< sum of the values */
    uint32_t n;  /**< values summed */
} servo_test_mean_t;

/** @brief One voltage step's results. */
typedef struct {
    float    set_v;  /**< the supply voltage of the step, V */
    bool     brownout;  /**< the step is a brown-out step */
    bool     begun;         /**< its set point was asked                */
    bool     done;          /**< ran to its end                         */
    servo_test_mean_t v;    /**< the voltage after SETTLE               */
    float    v_min;         /**< the lowest voltage after SETTLE, while
                                 v holds a reading                      */
    servo_test_mean_t idle;             /**< the idle readings */
    float    idle_sq;       /**< the idle readings' squares, summed     */
    float    noise_a;       /**< the idle readings' standard deviation  */
    float    move_a;        /**< the threshold, once IDLE is over        */
    servo_test_mean_t move; /**< the readings while travelling          */
    servo_test_mean_t hold[2];   /**< at the low end, at the high end   */
    float    move_peak_a;   /**< the reading of the largest magnitude
                                 while travelling; on the INA3221 the 1ms
                                 sample                                 */
    float    peak_a;        /**< likewise, of every reading after SETTLE */
    uint32_t travel_max_ms; /**< the longest travel of a move that arrived */
    uint32_t travel_sum_ms; /**< and the sum of their travels          */
    uint16_t travels;       /**< moves that arrived                     */
    uint16_t moves;         /**< moves counted                          */
    uint16_t no_rise;       /**< counted moves with no movement seen:
                                 unseen, neither timed nor late          */
    uint16_t timeouts;      /**< counted moves with movement that did not
                                 arrive: late                            */
    bool     moved;         /**< movement seen in any move              */

    /* The angle, with the encoder on. */
    uint16_t enc_moves;     /**< counted moves with a start angle        */
    uint16_t enc_travels;   /**< ... that settled                        */
    uint16_t enc_unmoved;   /**< ... whose angle never moved             */
    uint16_t enc_late;      /**< ... that moved and did not settle       */
    uint32_t enc_travel_sum_ms,   /**< the sum of the settle times, ms */
             enc_travel_max_ms;   /**< the longest settle time, ms */
    /* The settled end angles at the low and the high end: the count of
     * the first, and every one's offset from it in degrees, the shortest
     * way round.  servo_test_enc_end() gives the mean. */
    uint16_t enc_end_ref[2];  /**< the count of the first settled end angle, per end */
    servo_test_mean_t enc_end_off[2];  /**< each settled end angle's offset from it, degrees, per end */
} servo_test_step_t;

/** @brief Step results the run keeps: the voltage steps and the brown-out steps. */
#define SERVO_TEST_STEP_SLOTS (SERVO_TEST_STEPS_MAX + SERVO_TEST_BROWNOUT_MAX)

/* --------------------------------------------------------- the outbox */

/** @brief Log rows waiting for the card.
 *
 * A row is a reading, 10 to 20 a second. */
#define SERVO_TEST_OUTBOX   16u

/** @brief The state of a run. */
typedef struct {
    servo_test_cfg_t   cfg;  /**< the settings */
    servo_test_state_t state;  /**< idle, running or done */
    servo_test_phase_t phase;  /**< the phase of the running step */
    servo_test_abort_t why;  /**< why it was aborted */
    servo_test_abort_t error;  /**< the error behind @c why, by its site
                                    (SERVO_TEST_AB_ERROR on), which the
                                    caller names; else NONE */
    uint32_t start_ms,   /**< when the run started, ms */
             end_ms;     /**< when it ended, ms */
    uint32_t phase_ms;      /**< when the phase began                    */
    float    v_max;         /**< the cap as last told                    */
    float    floor_v;       /**< where the brown-out walk stops           */
    float    bo_start_v;                /**< the brown-out walk's start voltage, V */
    float    bo_step_v;     /**< its step, V                             */

    servo_test_step_t steps[SERVO_TEST_STEP_SLOTS];  /**< the results of each step */
    uint8_t  step;          /**< the step running                        */
    uint8_t  step_count;    /**< steps[] in use                           */
    bool     on_seen;       /**< the output has read on                  */

    /* The servo. */
    uint16_t cmd_us;  /**< the pulse last commanded, us */
    uint8_t  end;           /**< 0 low, 1 high: where the move goes      */
    uint32_t cmd_ms;  /**< when it was commanded, ms */
    bool     counted;       /**< the move counts                          */
    servo_move_t move;      /**< the move under way, judged by servo_move */
    float    hold_ref[2];  /**< the holding current at each end, A */
    bool     hold_known[2];  /**< hold_ref holds a value for the end */
    uint32_t hold_from_ms;  /**< when the hold began, ms */
    servo_test_mean_t hold_now;  /**< the readings of the hold under way */
    uint32_t moves_from_ms;  /**< when the counted moves began, ms */
    uint16_t moves_done;  /**< moves counted in the step */
    uint8_t  placed;        /**< uncounted moves to the ends, this step   */
    uint32_t travel_now_ms; /**< the arrival to log, 0 for none          */

    /* The encoder. */
    /* The last SERVO_TEST_ENC_HIST readings, oldest overwritten, each with
     * the time it was taken: a log row takes the newest not later than
     * itself (servo_test_enc_at()). */
    servo_test_enc_sample_t enc_hist[SERVO_TEST_ENC_HIST];  /**< the last readings of the angle, a ring */
    uint8_t  enc_hist_n,      /**< readings held in enc_hist */
             enc_hist_next;   /**< the slot of enc_hist the next reading takes */
    uint32_t enc_reads;     /**< readings that reached the run           */
    uint32_t enc_no_magnet; /**< times the part reported no magnet       */
    uint32_t enc_weak;      /**< readings with the field too weak        */
    uint32_t enc_strong;    /**< ... and too strong                      */
    bool     enc_open;      /**< a move is being judged                  */
    bool     enc_counted;  /**< the move being judged counts */
    bool     enc_ok;        /**< it has a start angle                    */
    uint8_t  enc_end;  /**< the end the move goes to, 0 low, 1 high */
    uint32_t enc_cmd_ms;  /**< when the move was commanded, ms */
    uint16_t enc_start_raw; /**< the count read before the command       */
    uint16_t enc_last_raw;  /**< the last since                          */
    bool     enc_moved,      /**< the angle has moved since the command */
             enc_settled;    /**< the angle has settled since the command */
    uint32_t enc_travel_ms;  /**< the move's travel time, ms */
    uint32_t enc_travel_now_ms;     /**< the settle to log, 0 for none   */
    uint32_t enc_travel_at_ms;      /**< the reading that found it       */
    servo_gap_t enc_gap;    /**< the part not answering (servo_gap.h)    */
    uint32_t enc_gap_now_ms;        /**< a gap's length to log, 0 for none */
    uint32_t enc_gap_at_ms;         /**< the reading that ended it       */

    /* The meter's readings: the supply's, or the INA3221's windows. */
    bool     have_reading;  /**< a reading of the meter has arrived */
    uint16_t samples;  /**< readings taken */
    uint32_t first_ms,   /**< taken_ms of the first reading */
             last_ms;    /**< taken_ms of the last reading */
    uint32_t readings;      /**< new readings during the run              */
    uint32_t module_samples;  /**< the module's own sample count at the last reading */
    uint32_t skipped;       /**< readings the meter took that never
                                 reached the test: its count stepped by
                                 more than one between two samples       */
    uint32_t clipped;       /**< windows with a sample at an end of the
                                 INA3221's range                         */
    bool     stalling;  /**< the current is above Stall threshold */
    uint32_t stall_since_ms;  /**< since when, ms */
    bool     stalled;       /**< a characterisation reading over Stall threshold */
    float    stall_peak_a;  /**< the characterisation reading of the
                                 largest magnitude                       */
    float    move_peak_now; /**< the 1ms sample of the largest magnitude
                                 since the command, on the INA3221       */

    /* The supply's state, on either meter. */
    bool     sup_have;      /**< a reading of it arrived                 */
    uint16_t sup_samples;  /**< supply readings taken */
    uint32_t sup_ms;        /**< taken_ms of its last new reading        */
    uint8_t  sup_mode;      /**< its mode at that reading                */
    bool     cc_on;         /**< its last new reading was constant current */
    uint32_t cc_since_ms;  /**< since when the supply has been in constant current, ms */
    uint32_t cc_readings;   /**< new readings in constant current        */
    uint32_t cc_longest_ms; /**< the longest stretch of them             */

    /* The outbox. */
    char     box[SERVO_TEST_OUTBOX][SERVO_TEST_LINE_MAX];  /**< the log rows and report lines waiting for the card */
    uint8_t  box_kind[SERVO_TEST_OUTBOX];  /**< the kind of each entry, servo_test_out_t */
    uint8_t  box_head,   /**< the oldest entry of box */
             box_n;      /**< entries in box */
    uint32_t rows,      /**< log rows made */
             rows_lost;  /**< log rows dropped because the outbox was full */
    unsigned report_line;  /**< the next line of the report */
    bool     ended;         /**< END handed over                          */
    bool     end_row;       /**< the aborted run's last row handed over   */
    char     scratch[SERVO_TEST_LINE_MAX];  /**< the line being handed out */

    servo_test_do_t pend;  /**< the calls owed to the caller */
} servo_test_t;

/**
 * @brief Clear a run state to idle.
 *
 * @param t Run state to clear. NULL is ignored.
 */
void servo_test_init(servo_test_t *t);

/**
 * @brief Start a run at @p now_ms with the supply as @p last read it and its
 *        set points' range @p v_min to @p v_max.
 *
 * Refused, and nothing changed, for no step and no brown-out, a step outside
 * the range, a supply that does not answer, or ends not either side of the
 * center.  A run that starts hands over OPEN and the CSV header first.
 *
 * @param t      Run state to start. NULL is refused as NO_STEPS.
 * @param cfg    Configuration of the run, copied into the state. NULL is
 *               refused as NO_STEPS.
 * @param now_ms Time of the start, ms.
 * @param last   The supply as last read. NULL or offline is refused as
 *               NO_SUPPLY.
 * @param v_min  Lowest set point of the supply, V.
 * @param v_max  Highest set point of the supply, V.
 * @return SERVO_TEST_START_OK when the run started; otherwise the reason it
 *        was refused.
 */
servo_test_start_t servo_test_start(servo_test_t *t,
                                    const servo_test_cfg_t *cfg,
                                    uint32_t now_ms,
                                    const servo_test_reading_t *last,
                                    float v_min, float v_max);

/**
 * @brief A sample of the supply, with @p position_us the horn's measured
 *        pulse width or 0 for none.
 *
 * One that repeats the last reading's sample count is checked for the
 * supply's state and measures nothing.  In a run on the INA3221 no sample
 * measures: each is the supply's state alone.
 *
 * @param t           Run state.
 * @param r           The sample. NULL is ignored.
 * @param position_us Horn pulse width, us; 0 for none.
 */
void servo_test_reading(servo_test_t *t, const servo_test_reading_t *r,
                        uint16_t position_us);

/**
 * @brief A window of INA3221 CH1, each number once and in order, with
 *        @p position_us as servo_test_reading() takes it.
 *
 * The reading of a run on the INA3221, and nothing to any other run.  A
 * window without current or without voltage samples, and one that repeats
 * the last number, measures nothing and does not count as a window that
 * arrived.
 *
 * @param t           Run state.
 * @param w           The window. NULL is ignored.
 * @param position_us Horn pulse width, us; 0 for none.
 */
void servo_test_window(servo_test_t *t, const servo_test_win_t *w,
                       uint16_t position_us);

/**
 * @brief The servo rail's meter as one poll of the panel decided it
 *        (servo_source.h). */
typedef struct {
    bool     ina3221;       /**< the INA3221 is the meter                */
    uint32_t changes;       /**< how often the meter has changed, modulo
                                 2^32                                    */
    /** @brief Why the INA3221 last stopped being the meter -- one of the
     *         SERVO_TEST_AB_INA_ reasons or SERVO_TEST_AB_LINK -- and the
     *         change count that step left; SERVO_TEST_AB_NONE while it never
     *         did. */
    servo_test_abort_t dropped;
    uint32_t dropped_at;  /**< the change count that step left */
} servo_test_meter_now_t;

/**
 * @brief The meter as a poll decided it, for every answer the caller has: with
 *        each window, each supply sample and each frame.  A run on the INA3221
 *        holds the change count of its start (cfg.meter_changes).  It ends, as
 *        servo_test_abort() ends a run, at the first answer that is not the
 *        INA3221 or carries another count: the meter changed under it, whatever
 *        it is now.  The reason is @p m->dropped when that drop came after the
 *        start, and SERVO_TEST_AB_INA_METER otherwise.  Nothing for a run on
 *        another meter, which goes on with the meter it started with.
 *
 * @param t      Run state.
 * @param m      The answer of the poll. NULL is ignored.
 * @param now_ms Time of the poll, ms.
 */
void servo_test_meter_now(servo_test_t *t, const servo_test_meter_now_t *m,
                          uint32_t now_ms);

/**
 * @brief A reading of the output encoder, each one once.  Judged against the
 *        move under way; kept as the angle the CSV and the SERVO screen show.
 *
 * A reading that is not valid, or that carries gap, ends the angle's validity
 * before it.  One not valid without no_magnet opens a gap of the part not
 * answering at its taken_ms, and the next from a part that answers closes it
 * (the file's header).  Nothing is judged without cfg.enc_on.
 *
 * @param t Run state.
 * @param e Encoder reading. NULL is ignored.
 */
void servo_test_encoder(servo_test_t *t, const servo_test_enc_t *e);

/**
 * @brief The angle at @p at_ms, degrees from cfg.enc_center: the newest kept
 *        reading taken at or before @p at_ms (a signed difference, so a reading
 *        taken later than the row does not count), when it is no older than
 *        SERVO_TEST_ENC_STALE_MS.  False when there is none.
 *
 * @param t     Run state.
 * @param at_ms Time of the row, ms.
 * @param deg   Out: angle, degrees from the center count.
 * @return true when a kept reading no older than SERVO_TEST_ENC_STALE_MS was
 *        taken at or before at_ms; deg is set then.
 */
bool servo_test_enc_at(const servo_test_t *t, uint32_t at_ms, float *deg);

/**
 * @brief The mean settled end angle of step @p s at @p end (0 low, 1 high) into
 *        @p deg, degrees from cfg.enc_center in the commanded direction, -180
 *        to just under 180, and its error against cfg.enc_cmd_deg[end] into @p
 *        err, the same range; either may be NULL.
 *
 * The mean is taken on the circle, from the first end angle of the step.  False
 * when no move settled there. End angles of one end that lie 180 degrees or
 * more apart have no mean that says anything.
 *
 * @param t   Run state.
 * @param s   Step whose settled moves are averaged.
 * @param end 0 for the low end, 1 for the high end.
 * @param deg Out: mean end angle, degrees. NULL to skip.
 * @param err Out: angle error, degrees. NULL to skip.
 * @return true when a move settled at @p end; false when none did, or for a
 *        NULL argument or an end above 1.
 */
bool servo_test_enc_end(const servo_test_t *t, const servo_test_step_t *s,
                        unsigned end, float *deg, float *err);

/**
 * @brief One pass at @p now_ms: the timers, and what the run wants done since
 *        the last pass into @p out.
 *
 * @param t      Run state. NULL is ignored.
 * @param now_ms Time of the pass, ms.
 * @param in     What the caller knows: armed and the voltage cap. NULL keeps
 *               the cap as it was and does not disarm the run.
 * @param out    Out: what the run wants done. NULL is ignored.
 */
void servo_test_step(servo_test_t *t, uint32_t now_ms,
                     const servo_test_in_t *in, servo_test_do_t *out);

/**
 * @brief End a running run for @p why: the output is asked off and the servo
 *        let go at the next servo_test_step().
 *
 * Nothing for a run not running.
 *
 * @param t      Run state. NULL is ignored.
 * @param why    Reason the run ends, reported as ABORTED.
 * @param now_ms Time of the abort, ms.
 */
void servo_test_abort(servo_test_t *t, servo_test_abort_t why,
                      uint32_t now_ms);

/**
 * @brief Tell whether a run is under way.
 *
 * @param t Run state. NULL gives false.
 * @return true while the state is RUNNING.
 */
bool servo_test_running(const servo_test_t *t);

/**
 * @brief How long a move of @p t may take before it is late, or unseen:
 *        SERVO_TEST_TRAVEL_TIMEOUT_MS plus the meter's lag, 3300ms on the PD
 *        mini.
 *
 * @param t Run state. NULL uses no meter lag.
 * @return SERVO_TEST_TRAVEL_TIMEOUT_MS plus the meter lag_ms, ms.
 */
uint32_t servo_test_travel_window_ms(const servo_test_t *t);

/** @brief What a run failed on, in the order servo_test_fail() looks. */
typedef enum {
    SERVO_TEST_FAIL_NONE = 0,   /**< nothing failed, or no finished run   */
    SERVO_TEST_FAIL_STALL,      /**< the Stall threshold passed           */
    SERVO_TEST_FAIL_HOLD,       /**< the holding current over its limit   */
    SERVO_TEST_FAIL_IDLE,       /**< the idle current over its limit      */
    SERVO_TEST_FAIL_TRAVEL,     /**< the travel time over its limit       */
    SERVO_TEST_FAIL_LATE,       /**< a move started and did not arrive    */
    SERVO_TEST_FAIL_COUNT       /**< count of entries                     */
} servo_test_fail_t;

/**
 * @brief The first thing a finished run failed on.
 *
 * @param t Run state.
 * @return SERVO_TEST_FAIL_NONE for NULL, an aborted run and a run that failed
 *        on nothing.
 */
servo_test_fail_t servo_test_fail(const servo_test_t *t);

/**
 * @brief Counted moves that started and did not arrive, over every step but
 *        the brown-out's.
 *
 * @param t Run state. NULL gives 0.
 * @return the moves.
 */
unsigned servo_test_late_moves(const servo_test_t *t);

/**
 * @brief Verdict of a run.
 *
 * @param t Run state.
 * @return ABORTED for NULL or an aborted run; FAIL on a stall, a limit exceeded
 *        or a timed-out move; NOT_MEASURABLE when a counted move showed no
 *        movement; otherwise PASS.
 */
servo_test_verdict_t servo_test_verdict(const servo_test_t *t);

/**
 * @brief Steps planned, the brown-out counted as one, and the one running,
 *        1-based, for "step 2 of 3".
 *
 * @param t Run state. NULL gives 0.
 * @return steps planned, the brown-out walk counted as one.
 */
unsigned servo_test_steps_planned(const servo_test_t *t);

/**
 * @brief The brown-out walk's @p k-th voltage: the start less @p k steps, to
 *        0.01V, and the floor itself after the last of those above it.
 *
 * @param start_v The walk's start, V.
 * @param floor_v Its floor, V.
 * @param step_v  Its step, V; above 0.
 * @param k       0 for the start.
 * @return the voltage, V; a negative value past the floor, for a start
 *        below the floor, or for a step not above 0.
 */
float servo_test_brownout_v(float start_v, float floor_v, float step_v,
                            unsigned k);

/**
 * @brief How many voltages the brown-out walk asks for when every one shows
 *        movement.
 *
 * @param start_v The walk's start, V.
 * @param floor_v Its floor, V.
 * @param step_v  Its step, V.
 * @return the count, 0 for none; at most SERVO_TEST_BROWNOUT_MAX + 1, the
 *        count it stops counting at.
 */
unsigned servo_test_brownout_count(float start_v, float floor_v,
                                   float step_v);

/**
 * @brief The walk LOWEST VOLTAGE, STEP and a supply give: its start, floor
 *        and step, as servo_test_start() takes them from cfg.bo_floor_v and
 *        cfg.bo_step_v.
 *
 * @param floor_set LOWEST VOLTAGE, V; 0 or NaN for the default, held to
 *        its range.
 * @param step_set  STEP, V; 0 or NaN for the default, held to its range.
 * @param v_min     The supply's lowest set point, V.
 * @param v_max     The voltage cap in force, V.
 * @param start_v   Out: the start, the cap if below
 *        SERVO_TEST_BROWNOUT_START_V. NULL to skip.
 * @param floor_v   Out: the floor; the start when LOWEST VOLTAGE lies at or
 *        above it, raised to @p v_min when that lies higher. NULL to skip.
 * @param step_v    Out: the step, V. NULL to skip.
 */
void servo_test_brownout_walk(float floor_set, float step_set, float v_min,
                              float v_max, float *start_v, float *floor_v,
                              float *step_v);
/**
 * @brief Number of the step running.
 *
 * @param t Run state. NULL gives 0.
 * @return 1-based number of the step running; 0 for NULL or a run with no
 *        steps.
 */
unsigned servo_test_step_now(const servo_test_t *t);

/**
 * @brief The highest, the longest and the lowest of a run, over its
 *        characterisation steps; false when none was measured.  A current is
 *        the one of the largest magnitude, with its sign.
 *
 * @param t Run state.
 * @param a Out: idle current of largest magnitude, with its sign. NULL to skip.
 * @return true when a characterisation step measured idle current.
 */
bool servo_test_max_idle(const servo_test_t *t, float *a);
/**
 * @brief Highest holding current of a run.
 *
 * @param t Run state.
 * @param a Out: holding current of largest magnitude, with its sign. NULL to
 *        skip.
 * @return true when a characterisation step measured holding current.
 */
bool servo_test_max_hold(const servo_test_t *t, float *a);
/**
 * @brief Longest travel time of a run.
 *
 * @param t  Run state.
 * @param ms Out: longest travel time, ms. NULL to skip.
 * @return true when a counted move of a characterisation step arrived.
 */
bool servo_test_max_travel(const servo_test_t *t, uint32_t *ms);
/**
 * @brief The lowest brown-out voltage the servo moved at, and whether one below
 *        it showed none.
 *
 * @param t       Run state. NULL gives false.
 * @param moved_v Out: lowest brown-out set point at which the servo moved, V.
 *                NULL to skip.
 * @param stopped Out: true when a brown-out step that ran showed no movement.
 *                NULL to skip.
 * @return true when a brown-out step moved.
 */
bool servo_test_brownout(const servo_test_t *t, float *moved_v,
                         bool *stopped);

/**
 * @brief Whether a step's idle current reads below -SERVO_TEST_NEG_IDLE_A: the
 *        shunt is fitted the other way round.
 *
 * @param t Run state.
 * @return true when a step idle mean is below minus SERVO_TEST_NEG_IDLE_A, in
 *        whole mA.
 */
bool servo_test_negative_at_rest(const servo_test_t *t);

/**
 * @brief Whether Stall threshold cannot be reached in a run of @p cfg: at or above the
 *        current limit, where the supply holds the current (@p by_limit), or at
 *        or above the end of the meter's range (@p by_range).
 *
 * Either may be NULL.  Compared in whole mA.
 *
 * @param cfg      Configuration of the run. NULL gives false.
 * @param by_limit Out: true when Stall threshold is at or above the current limit.
 *                 NULL to skip.
 * @param by_range Out: true when the meter is the INA3221 and Stall threshold is at
 *                 or above its range. NULL to skip.
 * @return true when either holds.
 */
bool servo_test_stall_unreachable(const servo_test_cfg_t *cfg,
                                  bool *by_limit, bool *by_range);

/**
 * @brief Readings that reached the run per second, the supply's own per second,
 *        and the mean interval between two readings; false before two.
 *
 * @param t            Run state. NULL gives false.
 * @param per_s        Out: readings per second that reached the run. NULL to
 *                     skip.
 * @param module_per_s Out: the supply's own samples per second. NULL to skip.
 * @param interval_ms  Out: mean interval between two readings, ms. NULL to
 *                     skip.
 * @return true when two readings span time; false before two readings or
 *        when they share a time.
 */
bool servo_test_rates(const servo_test_t *t, float *per_s,
                      float *module_per_s, uint32_t *interval_ms);

/**
 * @brief The next item for the card, without taking it: OPEN, the CSV's lines,
 *        then once the run is over the report's (if REPORT) and END.  @p text
 *        is the line, valid until the next call.  NONE while nothing waits.
 *
 * @param t    Run state. NULL gives NONE.
 * @param text Out: text of the item; empty when none.
 * @return kind of the next item: queued lines first, then the report lines,
 *        then END; NONE while nothing waits.
 */
servo_test_out_t servo_test_peek(servo_test_t *t, const char **text);

/**
 * @brief The item servo_test_peek() gave has been taken.
 *
 * @param t Run state.
 */
void servo_test_pop(servo_test_t *t);

/**
 * @brief Whether everything of the last run has been handed over.
 *
 * @param t Run state.
 * @return true for NULL, or when the run is not RUNNING, nothing is queued and
 *        END was handed over.
 */
bool servo_test_drained(const servo_test_t *t);

/* ------------------------------------------------------ words (servo_str.c) */

/**
 * @brief The entries the names below come from, for a caller with its own
 *        table.
 *
 * @param ph Phase to name.
 * @return table entry for the phase.
 */
servo_str_t servo_test_phase_str(servo_test_phase_t ph);
/**
 * @brief Table entry for an abort reason.
 *
 * @param why Abort reason to name.
 * @return table entry for the reason.
 */
servo_str_t servo_test_abort_str(servo_test_abort_t why);
/**
 * @brief Whether a run ended for @p why ended on an error of the bench: the
 *        supply or the meter failed, or a limit tripped.
 *
 * An error switches the bench to SAFE (docs/Safety.md, "Errors").  STOP, a
 * disarm, a lost link and leaving the screen are SAFE already; the operator
 * taking the servo, a settings change, touch events lost and the operator's
 * OUTPUT OFF are no error, and the bench stays ARMED at the rest.
 *
 * @param why Abort reason to judge.
 * @return true for SERVO_TEST_AB_SUPPLY_LOST, _TRIPPED, _STALE, _NOT_ON,
 *         _SET_NOT_TAKEN, _CAP, _STALL, _CC, every INA3221 reason and the
 *         angle source's six (_ENC_SILENT, _ENC_GAPS, _IMU_SILENT,
 *         _IMU_GAPS, _NODE_SILENT, _NODE_GAPS) and the servo node's
 *         eight (_SNODE_LOST, _SNODE_LATE, _SNODE_LEFT, _SNODE_STALL,
 *         _SNODE_SESSION, _SNODE_RANGE, _SNODE_ERROR, _SNODE_STOP); false for the others and for a value out of
 *         range.
 */
bool servo_test_abort_error(servo_test_abort_t why);
/**
 * @brief The reason a gap of the angle source ends a run with, named after
 *        the source.
 *
 * @param imu   The run's source is the IMU (cfg.enc_imu); false for the
 *              AS5600.
 * @param twice The gap started less than SERVO_GAP_EVERY_MS after the one
 *              before; false for a gap longer than SERVO_GAP_MAX_MS.
 * @return SERVO_TEST_AB_IMU_GAPS or _IMU_SILENT for the IMU,
 *         SERVO_TEST_AB_ENC_GAPS or _ENC_SILENT for the AS5600.
 */
servo_test_abort_t servo_test_angle_abort(bool imu, bool twice);
/**
 * @brief servo_test_angle_abort() with the angle node beside the IMU.
 *
 * @param imu   The run's source is the IMU or the angle node (cfg.enc_imu).
 * @param node  The run's source is the angle node (cfg.enc_node); read only
 *              with @p imu.
 * @param twice The gap started less than SERVO_GAP_EVERY_MS after the one
 *              before; false for a gap longer than SERVO_GAP_MAX_MS.
 * @return SERVO_TEST_AB_NODE_GAPS or _NODE_SILENT for the angle node, else
 *         servo_test_angle_abort(@p imu, @p twice).
 */
servo_test_abort_t servo_test_source_abort(bool imu, bool node, bool twice);
/**
 * @brief Table entry for a verdict.
 *
 * @param v Verdict to name.
 * @return table entry for the verdict.
 */
servo_str_t servo_test_verdict_str(servo_test_verdict_t v);

/**
 * @brief English name of a phase.
 *
 * @param ph Phase to name.
 * @return name of the phase.
 */
const char *servo_test_phase_name(servo_test_phase_t ph);
/**
 * @brief The table entry the screen, the report and the CSV name an aborted
 *        run's reason by: the error behind it where the caller named one.
 *
 * @param t Run state.
 * @return the entry.
 */
servo_str_t servo_test_why_str(const servo_test_t *t);
/**
 * @brief English name of an abort reason.
 *
 * @param why Abort reason to name.
 * @return name of the reason.
 */
const char *servo_test_abort_name(servo_test_abort_t why);
/**
 * @brief English name of a verdict.
 *
 * @param v Verdict to name.
 * @return name of the verdict.
 */
const char *servo_test_verdict_name(servo_test_verdict_t v);
/**
 * @brief English name of a start refusal.
 *
 * @param why Refusal to name.
 * @return name of the refusal.
 */
const char *servo_test_start_name(servo_test_start_t why);

/**
 * @brief The CSV's header row: the 13 columns of every run, then the meter's
 *        six -- meter, window, current max, current min, voltage min, clipped.
 *
 * @return header row of the CSV without the encoder columns.
 */
const char *servo_test_csv_header(void);
/**
 * @brief And with the encoder's three columns, angle, travel angle and angle
 *        gap, between the two groups, and the angle source's column last.
 *
 * @return header row of the CSV with the angle source's columns.
 */
const char *servo_test_csv_header_enc(void);

/**
 * @brief The word a row's meter column carries: INA3221, PDMINI or MODEL.
 *
 * @param kind Meter kind, servo_test_meter_kind_t.
 * @return word for the meter column: INA3221, PDMINI or MODEL.
 */
const char *servo_test_meter_word(uint8_t kind);

/* ------------------------------------------------- report (servo_report.c) */

/**
 * @brief The line that says Stall threshold cannot be reached in a run of @p cfg, in
 *        the language of @p cfg->text, into @p buf: against the current limit
 *        where that is the reason, else against the meter's range
 *        (servo_test_stall_unreachable()).  False, and @p buf empty, when a
 *        reading can pass Stall threshold.
 *
 * @param cfg Configuration of the run.
 * @param buf Out: the line.
 * @param n   Size of buf, bytes.
 * @return true when the note was written; false when a reading can pass STALL
 *        AT.
 */
bool servo_test_stall_note(const servo_test_cfg_t *cfg, char *buf, size_t n);

/**
 * @brief Line @p idx of the report into @p buf, in the language of @p
 *        t->cfg.text; false past the last.
 *
 * @param t   Run state.
 * @param idx Index of the line asked for.
 * @param buf Out: the line. NULL is refused.
 * @param n   Size of buf, bytes; 0 is refused.
 * @return true when line @p idx exists and was written into buf; false past
 *        the last line, or for a NULL argument or n of 0.
 */
bool servo_report_line(const servo_test_t *t, unsigned idx, char *buf,
                       size_t n);

#ifdef __cplusplus
}
#endif
