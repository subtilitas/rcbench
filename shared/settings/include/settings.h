/**
 * @file
 * @brief Device settings: a typed schema, a value per entry, and a persistence
 *        seam.
 *
 * The schema carries range, step and unit, so the settings screen is generic
 * -- it renders whatever the table says rather than hard-coding a control per
 * option.  Adding a setting is one table row, and its label and help line
 * are two entries of ui_text.def (shared/text), with every language.
 *
 * Pure C.  Persistence is a pair of function pointers, so the host tests use
 * memory and the firmware uses NVS (non-volatile storage) without the model
 * knowing the difference.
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

/** @brief The groups SETUP lists settings in. */
typedef enum {
    SET_CAT_APP = 0,     /**< theme, brightness, rotation, language,
                              time zone, dimming, plot                 */
    SET_CAT_CARD,        /**< the SD card: which logs are written, and
                              what a browser needs to write to it      */
    SET_CAT_SENSORS,     /**< what the IOmcu reads: the sensor bus, the
                              INA228, the INA3221 parts (settings_sensors.h),
                              the AS5600, the phase tap; vibration and the
                              optical tacho hold keys and show no row   */
    SET_CAT_WIRELESS,    /**< the panel's Bluetooth LE devices: the IMU
                              with the angle source, the Dial and the
                              power, balance, angle and servo nodes    */
    SET_CAT_ESC,         /**< pack, motor, telemetry, throttle output */
    SET_CAT_SUPPLY,      /**< the SUPPLY screen's limits and start    */
    SET_CAT_PDMINI,      /**< the PD mini's wiring, on SUPPLY's PD MINI
                              tab: apart from the limits, so a reset of
                              SET_CAT_SUPPLY leaves the wiring          */
    SET_CAT_SERVO,       /**< the SERVO screen's test and its limits  */
    SET_CAT_STICK,       /**< stick programming: supply and timing    */
    SET_CAT_UPDATE,      /**< the release reminder and the releases a
                              check offers, on SETUP's UPDATES          */
    SET_CAT_COUNT
} setting_cat_t;

/**
 * @brief The categories SETUP opens from its tiles, which come first.  SET_CAT_ESC
 * is edited on MOTOR & ESC > SETTINGS, SET_CAT_SUPPLY, SET_CAT_PDMINI,
 * SET_CAT_SERVO and SET_CAT_STICK on their own screens, beside what they
 * set, and
 * SET_CAT_UPDATE on the UPDATES screen a SETUP tile opens.
 */
#define SET_CAT_SETUP_COUNT SET_CAT_ESC

/** @brief How a value is kept, stepped and shown. */
typedef enum {
    SET_TYPE_INT = 0, /**< a whole number */
    SET_TYPE_FLOAT,   /**< a number with decimals (settings_decimals()) */
    SET_TYPE_BOOL,    /**< OFF or ON */
    SET_TYPE_ENUM,    /**< the place in the option list */
} setting_type_t;

/** @brief The INA3221 parts SETUP > SENSORS sets up: four, at 0x40 to
 *         0x43, three channels each, and the rows a channel has: WATCHES,
 *         SHUNT and LIMIT (settings_sensors.h). */
#define SET_INA_PARTS    4   /**< INA3221 parts, 0x40 to 0x43        */
#define SET_INA_CHANNELS 12  /**< channels, three a part              */
#define SET_INA_CH_ROWS  3   /**< a channel's rows: WATCHES, SHUNT, LIMIT */

/** @brief Every setting's id, in schema order. */
typedef enum {
    /* --- pack, motor, telemetry, output ------------------------------- */
    SET_PACK_CELLS = 0,       /**< cells in series, 1 to 14 */
    SET_PACK_MAH,             /**< the pack's capacity, mAh */
    SET_PACK_MOHM,            /**< the whole pack's resistance, milliohm */
    SET_MOTOR_POLES,          /**< magnets: eRPM / (poles / 2) is RPM */
    SET_MOTOR_KV,             /**< rated rpm/V; 0 not known */
    SET_BAL_LIMIT,            /**< BASELINE's throttle is the limit of the
                                   trial runs (rpm_limit.h) */
    SET_OUT_MIN_US,           /**< the pulse at 0% throttle, us */
    SET_OUT_MAX_US,           /**< the pulse at 100% throttle, us */
    SET_OUT_RAMP,             /**< slew of the modelled bench, %/s */
    /* --- application --------------------------------------------------- */
    SET_THEME,                /**< the palette */
    SET_BRIGHTNESS,           /**< scales the palette, 20 to 100% */
    SET_CONTRAST,             /**< away from mid grey, 60 to 140% */
    SET_SCREEN_ROT,           /**< picture and touch turned */
    SET_LANGUAGE,             /**< English or German */
    SET_TIME_ZONE,            /**< local time for the files' dates */
    SET_DIM_AFTER,            /**< idle minutes until the backlight dims to
                                   20%; 0 never */
    SET_PLOT_PAN,             /**< one finger moves a zoomed log plot */
    SET_KNOB_EN,              /**< the MT6701 knob turns the active slider */
    SET_KNOB_SCALE,           /**< degrees for a slider's full travel */
    SET_KB_SEE,               /**< how far the text shows through the keys */
    SET_DEMO_MODE,            /**< no SIMULATION watermark; the band says
                                   SIM */
    SET_HW_STOP,              /**< a hardware stop is fitted: HWSTOP, not
                                   FAULT 10 */
    SET_LIPO_WATCH,           /**< a 4S LiPo feeds the bench at its USB-C
                                   input: its voltage is watched
                                   (pack_watch.h) */
    /* --- interfaces ---------------------------------------------------- */
    SET_INA228_EN,            /**< the INA228 in the ESC's path is fitted */
    SET_INA228_ADDR,          /**< its address, 0x40 to 0x4F, as a place in
                                   the list */
    SET_INA228_UOHM,          /**< its shunt, microohm */
    SET_INA228_FACTOR,        /**< its board's voltage factor, 1.000 to
                                   10.000 (ina228_board.h) */
    SET_INA228_DIR,           /**< its board's current direction: 0 NORMAL,
                                   1 REVERSED */
    SET_INA228_MAX_A,         /**< the highest current expected: sets its
                                   range */
    /* The one INA3221 of 0.21: in no category and on no screen, loaded
     * and saved as stored, and read once to seed SENSORS
     * (settings_sensors.h). */
    SET_INA3221_EN,           /**< it was fitted */
    SET_INA3221_ADDR,         /**< its address, as a place in the list */
    SET_INA3221_MOHM,         /**< its shunts, milliohm */
    SET_INA3221_CH,           /**< the channels read */
    SET_SENSE_SDA,            /**< the IOmcu's GPIO; -1 no sensor bus */
    SET_SENSE_SCL,            /**< derived: the GPIO after SDA */
    SET_SENSE_CLIP,           /**< warns of a reading at its range's end */
    SET_ENC_EN,               /**< the AS5600 on the servo's shaft is fitted */
    SET_ENC_CENTER,           /**< its count at the servo's neutral, 0 to
                                   4095 */
    SET_TONE_EN,              /**< the tap on one motor phase listens */
    SET_TONE_PIN,             /**< the IOmcu's GPIO */
    SET_TONE_F_MIN,           /**< the lowest tone that is a beep, Hz */
    SET_TONE_F_MAX,           /**< the highest, Hz */
    SET_TONE_SPLIT,           /**< the pitch change that splits a beep, %; 0
                                   off */
    SET_TONE_GAP,             /**< the silence that ends a beep, ms */
    SET_TONE_PERIODS,         /**< the fewest tone periods of a beep */
    SET_VIBE_EN,              /**< on no screen */
    SET_OPTICAL_EN,           /**< on no screen */
    SET_OPTICAL_PIN,          /**< on no screen; -1 not wired */
    SET_PDMINI_EN,            /**< the PD mini is fitted */
    SET_PDMINI_TX,            /**< the IOmcu's TX GPIO, to DM; -1 not wired */
    SET_PDMINI_RX,            /**< its RX GPIO, from DP; -1 not wired */
    SET_PDMINI_BAUD,          /**< the module's rate; AUTO looks for it */
    /* --- the programming port ------------------------------------------ */
    SET_HITEC_RX,             /**< how the Hitec D line is received */
    /* --- the INA3221 parts, on SETUP > SENSORS (settings_sensors.h) ----- */
    /* Part a's FITTED, then channel by channel (part a's CHn) WATCHES,
     * SHUNT and LIMIT, SET_INA_W_<a><n> for part a's CHn:
     * settings_sensors.h names them by channel number. */
    SET_INA_FIT_0, SET_INA_FIT_1, SET_INA_FIT_2, SET_INA_FIT_3,
    SET_INA_W_01, SET_INA_SH_01, SET_INA_LIM_01,
    SET_INA_W_02, SET_INA_SH_02, SET_INA_LIM_02,
    SET_INA_W_03, SET_INA_SH_03, SET_INA_LIM_03,
    SET_INA_W_11, SET_INA_SH_11, SET_INA_LIM_11,
    SET_INA_W_12, SET_INA_SH_12, SET_INA_LIM_12,
    SET_INA_W_13, SET_INA_SH_13, SET_INA_LIM_13,
    SET_INA_W_21, SET_INA_SH_21, SET_INA_LIM_21,
    SET_INA_W_22, SET_INA_SH_22, SET_INA_LIM_22,
    SET_INA_W_23, SET_INA_SH_23, SET_INA_LIM_23,
    SET_INA_W_31, SET_INA_SH_31, SET_INA_LIM_31,
    SET_INA_W_32, SET_INA_SH_32, SET_INA_LIM_32,
    SET_INA_W_33, SET_INA_SH_33, SET_INA_LIM_33,
    SET_INA_FIT_LAST = SET_INA_FIT_3, /**< the last FITTED row */
    SET_INA_CH_0     = SET_INA_W_01,       /**< channel 0's first row     */
    SET_INA_CH_LAST  = SET_INA_LIM_33, /**< the last channel's last row */
    /* --- the programmable supply --------------------------------------- */
    SET_SUPPLY_V_MAX,         /**< the highest voltage set point, V */
    SET_SUPPLY_I_MAX,         /**< the highest current limit, A */
    SET_SUPPLY_V_START,       /**< the voltage set point after a start, V */
    SET_SUPPLY_I_START,       /**< the current limit after a start, A */
    SET_SUPPLY_TRIP_I,        /**< output off above it, A; 0 no trip */
    SET_SUPPLY_TRIP_V,        /**< output off above it, V; 0 no trip */
    SET_SUPPLY_TRIP_MS,       /**< how long above it before that, ms */
    SET_SUPPLY_CONFIRM_SLIDE, /**< asks before a slider's change, output on */
    SET_SUPPLY_CONFIRM_KEYS,  /**< asks before a keypad's change, output on */
    /* --- the servo test ------------------------------------------------- */
    SET_SERVO_CURVE,          /**< the curve the test moves on */
    SET_SERVO_TEST_HZ,        /**< its cycles a second */
    SET_SERVO_TEST_RANGE,     /**< the share of the travel it covers, % */
    SET_SERVO_LEN_BY,         /**< a step's length: by time or by movements */
    SET_SERVO_LEN_S,          /**< that time, s */
    SET_SERVO_LEN_MOVES,      /**< that number of movements */
    SET_SERVO_DWELL_MS,       /**< the time held at each end, ms */
    SET_SERVO_SETTLE_MS,      /**< the wait after a supply step, ms */
    SET_SERVO_STEP_48,        /**< the test's 4.8V step */
    SET_SERVO_STEP_60,        /**< its 6.0V step */
    SET_SERVO_STEP_74,        /**< its 7.4V step */
    SET_SERVO_STEP_84,        /**< its 8.4V step */
    SET_SERVO_BROWNOUT,       /**< the brown-out walk follows the steps */
    SET_SERVO_BO_FLOOR,       /**< its last voltage, V */
    SET_SERVO_BO_STEP,        /**< the drop from one voltage to the next, V */
    SET_SERVO_IDLE_MAX,       /**< FAIL above it at rest, A; 0 not checked */
    SET_SERVO_HOLD_MAX,       /**< FAIL above it at an end, A; 0 not checked */
    SET_SERVO_TRAVEL_MAX_MS,  /**< FAIL above it end to end, ms; 0 not
                                   checked */
    SET_SERVO_STALL_A,        /**< above it a servo counts as stalled, A */
    SET_SERVO_REPORT,         /**< a text report beside each test's CSV */
    SET_SERVO_PROG_V,         /**< the supply while a servo is programmed, V */
    SET_SERVO_PROG_I,         /**< its current limit then, A */
    SET_SERVO_PROG_WAIT,      /**< from the end of programming to the first
                                   pulse, ms */
    SET_SERVO_TARGET,         /**< 0 the servo outputs, 1 to 4 a programming
                                   port */
    SET_SERVO_PORT_PWM,       /**< the port that is the target gives its
                                   pulse */
    SET_SBUS_ID,              /**< the S.BUS channel the tester drives */
    SET_SBUS_CH17,            /**< the digital channel 17; OFF at every
                                   start */
    SET_SBUS_CH18,            /**< the digital channel 18; OFF at every
                                   start */
    SET_SBUS_OUT_SCALE,       /**< the scale of pulses to S.BUS counts */
    SET_KST_EXPERT,           /**< shows DEAD BAND, BOOST, STRETCH and more */
    SET_HITEC_SERIES,         /**< the series the Hitec programmer connects
                                   to */
    SET_LIMIT_FAMILY,         /**< the programmer LIMIT RUN writes with */
    SET_RAUTO_FAMILY,         /**< the programmer RUDDER AUTO writes with */
    SET_ESCW_BY_HAND,         /**< the ESC wire: power switched by hand */
    /* --- stick programming ---------------------------------------------- */
    SET_STICK_V,              /**< the run's voltage, V; 0 from the
                                   profile's cells */
    SET_STICK_I,              /**< its current limit, A */
    SET_STICK_BEEP_MIN,       /**< the shortest beep, ms */
    SET_STICK_GAP_MIN,        /**< the shortest silence between beeps, ms */
    SET_STICK_LONG,           /**< a beep is long from here, ms */
    SET_STICK_LONG_MAX,       /**< a longer pulse is no beep, ms */
    SET_STICK_GROUP_GAP,      /**< the silence that ends a group, ms */
    SET_STICK_ENTRY,          /**< from power-on to the menu, ms */
    SET_STICK_STORE,          /**< the last choice held before power-off, ms */
    SET_STICK_OFF,            /**< the supply off between two entries, ms */
    SET_STICK_SILENCE,        /**< no beep for this long ends the run, ms */
    SET_STICK_TIMEOUT,        /**< the time for the beeps expected, ms */
    SET_STICK_THRESHOLD,      /**< the rise over idle that is a beep, mA */
    SET_STICK_HYST,           /**< silence lies this far under it, mA */
    /* --- updates --------------------------------------------------------- */
    SET_UPD_REMIND,           /**< asks for a newer release at the start */
    SET_UPD_CHANNEL,          /**< STABLE releases alone, or TESTING too */
    /* --- the SD card ----------------------------------------------------- */
    SET_LOG_AUTO,             /**< a log of each ARMED and supply run */
    SET_LOG_USER,             /**< the files of the tests an operator starts */
    SET_WEB_WRITES,           /**< what a browser needs to write to the card */
    /* --- the angle source of the servo runs ---------------------------- */
    SET_ANGLE_SOURCE,         /**< a servo_angle_src_t */
    /* --- the SERVO workbench's RUDDER task -------------------------------- */
    SET_RUDDER_LEN_MM,        /**< hinge line to trailing edge, mm; 0 not
                                   set */
    /* --- the Bluetooth IMU (SETUP > WIRELESS > IMU, imu_ctl.h) ----------- */
    SET_IMU_EN,               /**< the panel connects to the bound sensor */
    SET_IMU_AXIS,             /**< the axis whose angle the runs read */
    SET_IMU_SIGN,             /**< - reverses that angle */
    SET_IMU_RATE,             /**< the sensor's frames a second */
    SET_IMU_ALGO,             /**< 6 axes, or 9 with the magnetometer */
    SET_IMU_FILTER,           /**< low-pass, frames to 63%; 1 off */
    SET_IMU_SETTLE,           /**< RUDDER AUTO measures once still this
                                   long, s */
    SET_IMU_PREC,             /**< the angle's span in that time, degrees */
    /* --- RUDDER's AUTO end points ---------------------------------------- */
    SET_RUDDER_DEFL_LO,       /**< the deflection wanted at 1000us, degrees */
    SET_RUDDER_DEFL_HI,       /**< the deflection wanted at 2000us, degrees */
    SET_RUDDER_MARGIN,        /**< KST: pulse range past 1000us and 2000us,
                                   % */
    SET_RUDDER_TOL,           /**< measured against wanted, degrees */
    SET_RUDDER_FULL,          /**< KST: the end value of the whole travel
                                   (servo_linkage.h) */
    /* --- RUDDER's saved zero --------------------------------------------- */
    SET_RUDDER_ZERO_DEG,      /**< the angle ZERO took, degrees */
    SET_RUDDER_ZERO_KEY,      /**< 1 a zero saved on the AS5600, 0 none */
    /* --- the M5Stack Dial (SETUP > WIRELESS > DIAL, dial_ctl.h) ---------- */
    SET_DIAL_EN,              /**< the panel connects to the bound Dial */
    SET_DIAL_THR,             /**< the throttle a detent moves */
    SET_DIAL_SRV,             /**< the horn angle a detent moves */
    /* --- the power node (SETUP > WIRELESS > POWER NODE, pnode_ctl.h) ---- */
    SET_PNODE_EN,             /**< the panel connects to the bound power
                                   node */
    SET_I228_SRC,             /**< whose INA228 MOTOR & ESC reads */
    SET_PNODE_UOHM,           /**< the node's shunt, microohm */
    /* --- the balance node (SETUP > WIRELESS > BALANCE NODE, bal_ctl.h) -- */
    SET_BNODE_EN,             /**< the panel connects to the bound balance
                                   node */
    SET_BAL_TRIAL,            /**< the mass taped on for the trial runs, g */
    /* --- the QR scanner (SETUP > SENSORS > SCANNER, panel_scan.h) ------- */
    SET_SCANNER_ENABLE,       /**< a scanner is on header P3 */
    SET_SCANNER_MODE,         /**< when it reads */
    /* --- the telemetry sensor (SETUP > SENSORS > BUS SENSOR) ------------ */
    SET_BTEL_EN,              /**< a programming port polls one */
    SET_BTEL_PORT,            /**< the port, 0 to 3; 4 none chosen */
    SET_BTEL_ID,              /**< the sensor's ID, 1 to 28; 0 none chosen */
    /* --- the angle node (SETUP > WIRELESS > ANGLE NODE, ang_node.h) ---- */
    SET_ANODE_EN,             /**< the panel connects to the bound angle
                                   node */
    SET_NOD_AXIS,             /**< the hinge along X or Y */
    SET_NOD_SIGN,             /**< - reverses the angle */
    SET_NOD_FILTER,           /**< low-pass, frames to 63%; 1 off */
    SET_NOD_SETTLE,           /**< RUDDER AUTO measures once still this
                                   long, s */
    SET_NOD_PREC,             /**< the angle's span in that time, degrees */
    /* --- the servo node (SETUP > WIRELESS > SERVO NODE, srv_node.h) ---- */
    SET_SNODE_EN,             /**< the panel connects to the bound servo
                                   node */
    /* --- kept, on no screen (ui_board.h) ------------------------------- */
    SET_RBMOD_PORTS,          /**< port numbers in J1 order: 1; channels
                                   too: 2 */
    SET_RBMOD_REV,            /**< the carrier's version the port numbers
                                   are of: 1 V1, 2 V2 */
    SET_RBMOD_LEFT,           /**< the count of J1 and J2 from the left has
                                   been told: 0 not yet, 1 yes */
    /* --- the question about the rbmod carrier (board_ask.h) ------------ */
    SET_RBMOD_SAID,           /**< the answer: 0 none, 1 NO, 2 YES */
    /* --- the RECEIVER screen's bus and port (analyser_screen.h) -------- */
    SET_RX_BUS,               /**< 0 AUTO, else a bus's number + 1 */
    SET_RX_PORT,              /**< the programming port it is on, 0 to 3; 4 none chosen */
    SET_SBUS_IN_SCALE,        /**< 0 FUTABA, 1 FRSKY, 2 RADIOLINK */
    /* --- the receiver pass-through's map (rx_pass_map.h): one output a
     *     key, then one bank channel a key, between two sums of the second.
     *     A save writes them in this order ------------------------------- */
    SET_RXP_SUM,              /**< the channels' sum, written before them */
    SET_RXP_OUT0,
    SET_RXP_OUT1,
    SET_RXP_OUT2,
    SET_RXP_OUT3,
    SET_RXP_OUT4,
    SET_RXP_OUT5,
    SET_RXP_OUT6,
    SET_RXP_OUT7,
    SET_RXP_OUT8,
    SET_RXP_OUT9,
    SET_RXP_OUT10,
    SET_RXP_OUT11,
    SET_RXP_OUT12,
    SET_RXP_OUT13,
    SET_RXP_OUT14,
    SET_RXP_OUT15,
    SET_RXP_MAP0,
    SET_RXP_MAP1,
    SET_RXP_MAP2,
    SET_RXP_MAP3,
    SET_RXP_MAP4,
    SET_RXP_MAP5,
    SET_RXP_MAP6,
    SET_RXP_MAP7,
    SET_RXP_MAP8,
    SET_RXP_MAP9,
    SET_RXP_MAP10,
    SET_RXP_MAP11,
    SET_RXP_MAP12,
    SET_RXP_MAP13,
    SET_RXP_MAP14,
    SET_RXP_MAP15,
    SET_RXP_SUM_END,          /**< the channels' sum, written after them */

    SETTING_COUNT
} setting_id_t;

/**
 * @brief A setting's row of the schema: its key, unit, category, type,
 *        range, step, default and options.  Its label and help line are
 *        ui_text.def's (settings_label(), settings_help()).
 */
typedef struct {
    const char        *key;      /**< NVS key, 15 chars or fewer   */
    const char        *unit;     /**< shown beside the value; "" none */
    setting_cat_t      cat;             /**< the category the setting is listed in */
    setting_type_t     type;            /**< the type of the value */
    float              min;             /**< the lowest value */
    float              max;             /**< the highest value */
    float              step;            /**< the step of the value's keys and slider */
    float              def;             /**< the default value */
    const char *const *options;  /**< SET_TYPE_ENUM only */
    uint8_t            option_count;    /**< number of options in options */
    /**
     * @brief A number whose values between 0 and this are not taken: 0 is
     *        "off" and the next value up is this one.
     *
     * 0 for none.
     */
    float              off_below;
} setting_def_t;

/**
 * @brief Called after any value actually changes, so the app can act on it.
 */
typedef void (*settings_observer_fn)(setting_id_t id);

/**
 * @brief The string settings: a few short strings beside the numbers, kept by
 * the same store and saved by the same request.
 *
 * A string holds up to SETTINGS_TEXT_MAX - 1 characters.
 */
typedef enum {
    SET_TEXT_DUT_NAME = 0,   /**< the device under test, for the report */
    SET_TEXT_LOG_AUTO_DIR,   /**< AUTO LOG FOLDER: the automatic logs'  */
    SET_TEXT_LOG_USER_DIR,   /**< USER LOG FOLDER: the tests' files     */
    SET_TEXT_IMU_ADDR,       /**< the bound sensor's BLE address and its
                                  type, "00:0C:BF:08:19:29 P"; key
                                  imu_ble                                 */
    SET_TEXT_IMU_NAME,       /**< its name from the scan, 23 characters */
    SET_TEXT_DIAL_ADDR,      /**< the bound Dial's BLE address and its
                                  type; key dial_ble                      */
    SET_TEXT_DIAL_NAME,      /**< its name from the scan, "DIAL-3A10"    */
    SET_TEXT_PNODE_ADDR,     /**< the bound power node's BLE address and
                                  its type; key pnode_ble                 */
    SET_TEXT_PNODE_NAME,     /**< its name from the scan,
                                  "rcbench-pwr-3456"                      */
    SET_TEXT_BNODE_ADDR,     /**< the bound balance node's BLE address and
                                  its type; key bnode_ble                 */
    SET_TEXT_BNODE_NAME,     /**< its name, "rcbench-bal-3A10"          */
    SET_TEXT_RUN_NOTE,       /**< RUN NOTE: the run's condition, typed
                                  beside DUT NAME, for the files' info
                                  cell (log_info.h); key srv_note        */
    SET_TEXT_SERVO_PREFIX,   /**< ID PREFIX: the part of a labelled
                                  servo's id before the "-" that NEW ID
                                  uses, SETTINGS_PREFIX_MAX characters
                                  (servo_id.h); key srv_pfx              */
    SET_TEXT_PRN_ADDR,       /**< the bound label printer's BLE address and
                                  its type; key prn_ble                   */
    SET_TEXT_PRN_NAME,       /**< its name from the scan; key prn_name   */
    SET_TEXT_PRN_DRV,        /**< the id of the printer file that drives
                                  it, "supvan-t50m-pro"; key prn_drv     */
    SET_TEXT_PRN_ROLL,       /**< the roll picked for a printer file of
                                  `roll source fixed`, "40x30", "" the
                                  file's first; key prn_roll             */
    SET_TEXT_ANODE_ADDR,     /**< the bound angle node's BLE address and
                                  its type; key nod_ble                   */
    SET_TEXT_ANODE_NAME,     /**< its name, "rcbench-ang-3A10"; key
                                  nod_name                                */
    SET_TEXT_SNODE_ADDR,     /**< the bound servo node's BLE address and
                                  its type; key snd_ble                   */
    SET_TEXT_SNODE_NAME,     /**< its name, "rcbench-srv-3A10"; key
                                  snd_name                                */
    SETTING_TEXT_COUNT
} setting_text_id_t;

/** @brief Bytes of a string setting, the terminator included. */
#define SETTINGS_TEXT_MAX 24

/** @brief The longest ID PREFIX, characters: SERVO_ID_PREFIX_MAX, so the
 *         prefix, "-" and 5 characters fill a string setting. */
#define SETTINGS_PREFIX_MAX 17

/**
 * @brief Called after a string actually changes, as settings_observer_fn is
 *        for a value: an edit, a discard, a reset and the load at start-up.
 */
typedef void (*settings_text_observer_fn)(setting_text_id_t id);

/** @brief The medium the settings are kept on. */
typedef struct {
    /** @brief Read the values.  @p count is SETTING_COUNT; true when read. */
    bool (*load)(float *values, int count);
    /**
     * @brief Write the values.  @p count is SETTING_COUNT.
     *
     * True only if every value reached the medium.  A store that cannot
     * say so cannot be believed: the model keeps the edit and the screen
     * goes on offering the write, rather than reporting a save that did
     * not happen and refusing the retry that would notice.
     */
    bool (*save)(const float *values, int count);
    /**
     * @brief Read the strings, under the same rules.  @p count is
     * SETTING_TEXT_COUNT.
     *
     * NULL in a store that keeps none, which then keeps them for the session
     * only.
     */
    bool (*load_text)(char (*texts)[SETTINGS_TEXT_MAX], int count);
    /** @brief Write the strings, under the same rules as save(). */
    bool (*save_text)(const char (*texts)[SETTINGS_TEXT_MAX], int count);
} settings_store_t;

/** @brief Reset to defaults, then load from the store if one is set. */
void settings_init(void);

/**
 * @brief From a store's load(): the medium holds the remains of a save that
 *        was cut, so settings_init() asks for a save of what it loaded.
 */
void settings_ask_rewrite(void);

/**
 * @brief Set the medium.
 * @param store  The store; NULL for none.
 */
void settings_set_store(const settings_store_t *store);
/**
 * @brief Set who is told of a changed value.
 * @param fn  Called after a value changes; NULL for none.
 */
void settings_set_observer(settings_observer_fn fn);
/**
 * @brief Set who is told of a changed string.
 * @param fn  Called after a string changes; NULL for none.
 */
void settings_set_text_observer(settings_text_observer_fn fn);

/** @brief Whether a setting is held: something in use depends on the value as
 *  it is. */
typedef bool (*settings_hold_fn)(setting_id_t id);
/**
 * @brief Who says which settings are held.
 *
 * Asked at every change, so a hold begins and ends with what it names.
 *
 * @param fn  The source; NULL for none.
 */
void settings_set_hold(settings_hold_fn fn);
/** @brief The most settings lent at one time (settings_lend()). */
#define SETTINGS_LEND_MAX 16u

/**
 * @brief Whether @p id can read @p value while it is lent: in the schema's
 *        range.  A number with decimals need not lie on the setting's
 *        step, the one its keys and its list count in: RUDDER AUTO's
 *        throws step by 0.5°, a caller's lie on 0.1°.
 * @param id    The setting.
 * @param value The value.
 * @return True when settings_lend() takes it, unless the setting is held.
 */
bool settings_lendable(setting_id_t id, float value);

/**
 * @brief Lend @p value to setting @p id: settings_get() and every reader
 *        behind it give @p value until settings_lend_end().
 *
 * The setting's own value stays as it is and is what a save writes, what a
 * backup holds and what a restart reads.  While lent the setting is held
 * (settings_held()): no edit reaches it.  The observer hears the change.
 * One borrower at a time: a servo run with a configuration of its own
 * (servo_run.h).
 *
 * @param id    The setting.
 * @param value The value, read back as it is given (settings_lendable()).
 * @return False with nothing changed for a value that is not lendable, a
 *         setting held, lent, derived or fixed by the board, or with
 *         SETTINGS_LEND_MAX lent.
 */
bool settings_lend(setting_id_t id, float value);

/**
 * @brief Whether @p id reads a lent value.
 * @param id The setting.
 * @return True while it does.
 */
bool settings_lent(setting_id_t id);

/** @brief Every lent setting reads its own value again; the observer hears
 *         each one that moves. */
void settings_lend_end(void);

/**
 * @brief Whether @p id is held now: settings_set(), settings_adjust(),
 *        settings_reset() and settings_reset_all() leave it, and SETUP
 *        draws its row without keys.
 *
 * The servo tester's target and the port's pulse while the servo
 * programmer holds the port (kst_panel.h); a SAFE-only setting while the
 * bench is ARMED (settings_safe_only()); a lent one (settings_lend()).
 * SET_RBMOD_REV and SET_RBMOD_PORTS, which say what a port's number means,
 * are held with SET_SERVO_TARGET.
 *
 * @param id The setting.
 * @return True while held; false for an id out of range.
 */
bool settings_held(setting_id_t id);

/**
 * @brief Who says whether the bench is ARMED now.
 * @return True while ARMED.
 */
typedef bool (*settings_armed_fn)(void);

/**
 * @brief Install who says whether the bench is ARMED, or NULL for a bench
 *        that is never ARMED.  Asked at every change, as the hold is.
 * @param fn The source; the panel's reads the router's status.
 */
void settings_set_armed(settings_armed_fn fn);

/**
 * @brief Whether @p id changes on a SAFE bench only: held while the
 *        source settings_set_armed() installed says ARMED, as the throttle
 *        endpoints on MOTOR & ESC > SETTINGS are locked while ARMED.
 *        Screen rotation, which moves every control under the finger, the
 *        PD mini's wiring, whose change switches off the supply an ARMED
 *        servo may run from, INA228 SOURCE, whose change would swap
 *        a run's readings and its dropout rule under it, and NODE SHUNT,
 *        whose change would rescale them, and the receiver map, whose change
 *        would move an output the pass-through feeds, and the S.BUS output's
 *        scale, whose change would move every servo on the line.
 * @param id The setting.
 * @return True for SET_SCREEN_ROT, SET_PDMINI_EN, SET_PDMINI_TX, SET_PDMINI_RX,
 *         SET_PDMINI_BAUD, SET_I228_SRC, SET_PNODE_UOHM, SET_SBUS_OUT_SCALE and
 *         SET_RXP_SUM to SET_RXP_SUM_END.
 */
bool settings_safe_only(setting_id_t id);

/**
 * @brief A setting's schema row.
 * @param id  The setting.
 * @return The row; NULL for an id out of range.
 */
const setting_def_t *settings_def(setting_id_t id);

/**
 * @brief Whether @p id follows another setting.
 *
 * settings_set() and settings_adjust() leave it, and SETUP draws its row
 * without keys.  Sensor SCL is derived: the GPIO after Sensor SDA.
 *
 * @param id  The setting.
 * @return true for Sensor SCL.
 */
bool settings_derived(setting_id_t id);

/**
 * @brief Hold @p id at @p value: a pin a board solders, which no setting
 *        moves.
 *
 * settings_get() then answers @p value; the stored value stays as it is,
 * is saved as it is and comes back with settings_unfix().  SETUP draws the
 * row without keys (settings_fixed()).
 *
 * @param id     The setting.
 * @param value  The value it reads as.
 * @return true when the value settings_get() answers changed.
 */
bool settings_fix(setting_id_t id, int value);

/**
 * @brief Let @p id read its own value again.
 *
 * @param id  The setting.
 * @return true when the value settings_get() answers changed.
 */
bool settings_unfix(setting_id_t id);

/**
 * @brief Whether @p id is held by settings_fix().
 *
 * @param id  The setting.
 * @return true while it is.
 */
bool settings_fixed(setting_id_t id);
/**
 * @brief A category's name in English, from ui_text.def.
 * @param cat The category.
 * @return Its name; "" for one out of range.  ui_setting_category() gives
 *         it in the language showing.
 */
const char *settings_category_name(setting_cat_t cat);
/**
 * @brief A setting's label in English, from ui_text.def.
 * @param id The setting.
 * @return Its label; "" for an id out of range.  ui_setting_label() gives
 *         it in the language showing.
 */
const char *settings_label(setting_id_t id);
/**
 * @brief A setting's help line in English, from ui_text.def.
 * @param id The setting.
 * @return Its help line, "" for none and for an id out of range.
 *         ui_setting_help() gives it in the language showing.
 */
const char *settings_help(setting_id_t id);
/**
 * @brief Which option list a setting shows, so a language's options are
 *        found by it.
 * @param id The setting.
 * @return The list's place among the UI_OPTIONS() of ui_text.def, counted
 *         from 0; -1 for a setting that is no choice and for an id out of
 *         range.
 */
int settings_option_list(setting_id_t id);

/**
 * @brief A setting's value.
 * @param id  The setting.
 * @return The value, or the one settings_fix() holds it at; 0 for an id out
 *         of range.
 */
float settings_get(setting_id_t id);
/**
 * @brief A setting's value as an int, rounded.
 * @param id  The setting.
 * @return The value; 0 for an id out of range.
 */
int   settings_get_int(setting_id_t id);
/**
 * @brief A setting's value as a bool.
 * @param id  The setting.
 * @return true when the value is not 0.
 */
bool  settings_get_bool(setting_id_t id);

/**
 * @brief Set a value, fitted to the schema.
 *
 * A number is clamped to its range and snapped to its step, and an enum or a
 * pin out of its range takes the default.  Fires the observer when the value
 * changes.  A derived setting and a held one are left as they are, and a value
 * that is no number (NAN, an infinity) sets nothing.
 *
 * @param id     The setting.
 * @param value  The value.
 */
void settings_set(setting_id_t id, float value);
/**
 * @brief Step a value by @p steps increments.
 *
 * A number stops at its range's ends.  Booleans and enums cycle
 * (settings_cycles()), except the INA228 and INA3221 addresses, which stop at
 * the first and the last of their list.  Sensor SDA steps from one value
 * settings_sense_sda_valid() takes to the next and stops at the first and the
 * last.  PD mini TX and PD mini RX step over the GPIO the other holds, so a
 * step never sets them to one pin; with that GPIO at the end of the range the
 * step stays where it is.  -1, not wired, is a step for both.
 *
 * @param id     The setting.
 * @param steps  Increments, negative for down.
 */
void settings_adjust(setting_id_t id, int steps);

/**
 * @brief Whether settings_adjust() wraps @p id round from one end to the
 * other: a switch or a choice, drawn with < and > keys.
 *
 * False for a number and for the monitors' addresses, which stop at their ends
 * and are drawn with - and + keys.
 *
 * @param id  The setting.
 * @return true when it wraps; false for an id out of range.
 */
bool settings_cycles(setting_id_t id);

/**
 * @brief Whether Sensor SDA takes @p gpio: -1, the bus's pins not set, or an
 * IOmcu GPIO the sensor bus can have its SDA on with SCL on the GPIO
 * after it.  That is one I2C block's pair, link_sn_pins_pair() -- the rule
 * the IOmcu's SENSE page judges a write by -- on two pins the
 * RP2350-CAN brings out and does not reserve, outbind_reserved_mask(): the
 * mask the IOmcu reserves at boot.  0, 4, 6, 14, 16, 18, 20 and 26.
 * A pin an output, the supply or the phase tap holds is not known here;
 * the page refuses it and SETUP marks the row.
 *
 * @param gpio  An IOmcu GPIO number, or -1.
 * @return true when Sensor SDA takes it.
 */
bool settings_sense_sda_valid(int gpio);

/**
 * @brief Whether Tap pin takes @p gpio: an IOmcu GPIO the RP2350-CAN brings out
 * and does not reserve, outbind_reserved_mask(), that is no ADC pin -- the
 * TONE page refuses GP26 to GP29 of the RP2350A and GP40 to GP47 of the
 * RP2354B.  That leaves 0, 1, 2, 4, 5, 6, 7 and 13 to 22.  A pin an output,
 * the supply or the sensor bus holds is not known here; the page refuses it
 * and SETUP marks the row.
 *
 * @param gpio An IOmcu GPIO number.
 * @return true when Tap pin takes it.
 */
bool settings_tap_pin_valid(int gpio);

/**
 * @brief Whether PD mini TX and PD mini RX hold one GPIO, 0 or above.
 *
 * The steps never set that; a stored set-up can hold it.  The panel writes
 * such a wiring to the SUPPLY page disabled (supply_link.c), so the PD mini
 * stays off, and SETUP marks both rows.
 *
 * @return true when both hold the same GPIO.
 */
bool settings_pdmini_same_pin(void);

/**
 * @brief Restore one category to the schema defaults: its values and its
 * strings (settings_text_category()).
 *
 * @param cat  The category.
 */
void settings_reset(setting_cat_t cat);
/**
 * @brief Settings back to their defaults, as settings_reset() does for a
 *        category: a held row stays, an observer hears each change, and only
 *        an actual change is an edit.
 * @param ids The settings; NULL resets none.
 * @param n   How many.
 */
void settings_reset_rows(const setting_id_t *ids, int n);
/**
 * @brief Restore every value and string to the schema defaults; a held row
 * stays.
 */
void settings_reset_all(void);

/**
 * @brief The ids in a category, in schema order.
 *
 * @param cat  The category.
 * @param out  Receives the ids, up to @p max of them; may be NULL.
 * @param max  Capacity of @p out.
 * @return How many ids the category has, also past @p max.
 */
int settings_in_category(setting_cat_t cat, setting_id_t *out, int max);

/**
 * @brief The digits after the point a number of @p id is shown and typed
 *        with: as many as its step has.
 * @param id The setting.
 * @return 0 for a step of 1 or more, 1 for 0.1, 2 for 0.05, 0.02 and 0.01,
 *         3 for 0.001; 0 for an id out of range and a step of 0.
 */
int settings_decimals(setting_id_t id);

/**
 * @brief Render the value as it should appear on screen, unit excluded: a
 *        float with settings_decimals() digits after the point.
 * @param id The setting.
 * @param buf Where the text goes.
 * @param n The size of @p buf in bytes.
 * @return @p buf; "" for a NULL @p buf or an @p n of 0.
 */
const char *settings_value_text(setting_id_t id, char *buf, size_t n);
/**
 * @brief Render @p value as settings_value_text() renders the value of @p id.
 * @param id The setting.
 * @param value The value.
 * @param buf Where the text goes.
 * @param n Its size.
 * @return @p buf; "" for no buffer.
 */
const char *settings_value_text_of(setting_id_t id, float value, char *buf,
                                   size_t n);

/**
 * @brief The category a string is set in on SETUP.
 * @param id  The string.
 * @return The category, or SET_CAT_COUNT for one set elsewhere: the DUT name,
 *         on SERVO > SETTINGS.
 */
setting_cat_t settings_text_category(setting_text_id_t id);
/**
 * @brief The strings of @p cat, in id order.
 * @param cat  The category.
 * @param out  Receives the ids, up to @p max of them; may be NULL.
 * @param max  Capacity of @p out.
 * @return How many strings the category has.
 */
int settings_texts_in_category(setting_cat_t cat, setting_text_id_t *out,
                               int max);

/**
 * @brief A string setting.
 * @param id  The string.
 * @return The text; "" for an id out of range.  Never NULL.
 */
const char *settings_text(setting_text_id_t id);
/**
 * @brief A string's NVS key, 15 characters or fewer.
 * @param id  The string.
 * @return The key; NULL for an id out of range.
 */
const char *settings_text_key(setting_text_id_t id);
/**
 * @brief The most characters string @p id holds, and its keyboard takes.
 * @param id  The string.
 * @return SETTINGS_PREFIX_MAX for SET_TEXT_SERVO_PREFIX, SETTINGS_TEXT_MAX
 *         - 1 for every other string; 0 for an id out of range.
 */
int settings_text_max(setting_text_id_t id);
/**
 * @brief A string's default: what a fresh panel holds and RESET sets.
 * @param id  The string.
 * @return The default; "" for an id out of range.  Never NULL.
 */
const char *settings_text_default(setting_text_id_t id);

/**
 * @brief Whether the schema takes @p value for @p id as it is: a number in
 *        its range, on its grid within half a step, and outside an "off"
 *        gap (off_below); a switch 0 or 1; a choice one of the options
 *        offered; a pin one the row takes.  The settings file's load
 *        (settings_file.h) refuses a line whose value fails this, where
 *        settings_set() would clamp or replace it.
 * @param id    The setting.
 * @param value The value.
 * @return true when it is taken; false for an id out of range, NaN and an
 *         infinity.
 */
bool settings_takes(setting_id_t id, float value);

/**
 * @brief Whether the stored copy holds the schema's defaults only, every
 *        value within half a step and every string: a panel whose store
 *        held no setting, or one an erase left with the defaults.
 * @return true when the stored copy holds the schema's defaults only, every
 *         value within half a step and every string.
 */
bool settings_stored_defaults(void);

/**
 * @brief Set a string, cut to settings_text_max() characters; an edit like
 * any other.
 * @param id    The string.
 * @param text  The text.
 */
void settings_set_text(setting_text_id_t id, const char *text);

/**
 * @brief Erases one key from the medium.
 * @param key The key.
 * @return Whether the medium held it and it is gone now.
 */
typedef bool (*settings_forget_fn)(const char *key);

/**
 * @brief Hand each retired key to @p forget: keys an earlier build wrote
 *        and no build reads, such as `imu_addr`, the HC-05's address,
 *        whose binding is not carried over to `imu_ble`.
 *        The panel's NVS store does this at its first call.
 * @param forget Erases one key; NULL erases none.
 * @return The keys @p forget erased.
 */
int settings_forget_retired(settings_forget_fn forget);

/**
 * @brief A retired key by index.
 * @param i The index, from 0.
 * @return The key, NULL past the last.
 */
const char *settings_retired_key(int i);

#ifdef ESP_PLATFORM
/**
 * @brief NVS-backed store; pass to settings_set_store() before
 * settings_init().
 * @return The store.
 */
const settings_store_t *settings_nvs_store(void);
#endif

/**
 * @brief Whether the values in force differ from the stored copy, or the copy
 * is not known to be the medium.
 *
 * True after a refused save until a save succeeds.  An edit back to the
 * stored value leaves it false.
 *
 * @return true when there is something to write.
 */
bool settings_dirty(void);

/**
 * @brief Whether one value in force differs from the stored copy.
 * @param id The setting.
 * @return true while a save would change it; false for no setting
 */
bool settings_unsaved(setting_id_t id);

/**
 * @brief Whether one string in force differs from the stored copy.
 * @param id The string.
 * @return true while a save would change it; false for no string
 */
bool settings_text_unsaved(setting_text_id_t id);

/* ------------------------------------------------------ the stored copy */

/*
 * The values and strings the medium holds, as far as the panel knows: the
 * ones settings_init() loaded (the defaults where the store had none), or
 * the ones the last successful settings_save() wrote.  A refused save leaves
 * the copy as it was.
 */

/**
 * @brief The stored value of @p id.
 * @param id  The setting.
 * @return The value; 0 for an id out of range.
 */
float settings_stored(setting_id_t id);
/**
 * @brief The stored string of @p id.
 * @param id  The string.
 * @return The text; "" for an id out of range.  Never NULL.
 */
const char *settings_stored_text(setting_text_id_t id);
/**
 * @brief Whether the value of @p id in force differs from its stored value.
 * @param id  The setting.
 * @return true when it differs.
 */
bool settings_differs(setting_id_t id);
/**
 * @brief Whether the string of @p id differs from its stored string.
 * @param id  The string.
 * @return true when it differs.
 */
bool settings_text_differs(setting_text_id_t id);
/**
 * @brief How many values and strings differ from their stored ones.
 * @return The count.
 */
int settings_changes(void);

/**
 * @brief Put every changed value and string back to its stored one, by
 * settings_set() and settings_set_text(): the observer hears each value
 * that moves as it hears an edit by hand, in schema order.  A held value is
 * left, as settings_set() leaves it; a derived one follows its source.
 * After a refused save, when the medium can hold part of that write, it
 * also asks for a save (settings_request_save()), so a restart loads the
 * values put back.
 *
 * @return How many values and strings still differ: the held ones.
 */
int settings_discard(void);

/**
 * @brief Write the values through the store and clear the dirty flag.
 *
 * If there is no store, or the store refused, the values stay dirty, the
 * request is answered so the button offers the write again, and
 * settings_save_failed() stands until the next successful save or the next
 * edit.
 *
 * @return true if the store took them.
 */
bool settings_save(void);

/**
 * @brief Whether the last attempt failed and nothing has been written since.
 * @return true after a failed save, until a save succeeds or a value is
 *         edited.
 */
bool settings_save_failed(void);

/* ------------------------------------------------------- asking to save */

/**
 * @brief Ask for the values to be written, without writing them.
 *
 * A save is a flash write, and on the panel a flash write disables the cache
 * and stalls both cores: the task that beats the safety line does not run
 * for its duration. So the operator says when they want it kept and the
 * application says when that is survivable, which is the same split the
 * IOmcu's own store already makes.
 */
void settings_request_save(void);

/**
 * @brief Whether a save has been asked for and not yet taken.
 * @return true while one stands.
 */
bool settings_save_asked(void);

/**
 * @brief Take the save if one was asked for and @p safe says now will do.
 *
 * Call it wherever the application knows the bench is idle -- an armed bench
 * is not the moment to stop both cores.
 *
 * @param safe  true when a flash write is survivable now.
 * @return true when it wrote.
 */
bool settings_save_tick(bool safe);

/** @brief Forget a request that has not been taken. */
void settings_cancel_save(void);

#ifdef __cplusplus
}
#endif
