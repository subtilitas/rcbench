/**
 * @file
 * @brief The schema: one row per setting, its key, unit, category, type,
 *        range, step and default.
 *
 * settings.c holds the model that reads it; settings_sensors.c the SENSORS
 * rows that stand in for some of these (settings_def()).
 *
 * SPDX-License-Identifier: MIT
 */

#include "settings_int.h"

#include "servo_linkage.h"
#include "servo_range.h"
#include "settings_opts.h"

/** @brief An enum row's options: list @p name of ui_text.def
 *  (settings_opts.h). */
#define ENUM_OPTS(name)                                                    \
    .options = settings_opts_##name,                                       \
    .option_count = (uint8_t)settings_opts_n_##name

/*
 * One row per setting.  Ranges are the physical ones: a pack cannot have zero
 * cells, a servo pulse below 800us is not a pulse, and an ESC (electronic
 * speed controller) that ramps faster than 300%/s is not ramping.
 */
const setting_def_t settings_schema[SETTING_COUNT] = {
    [SET_PACK_CELLS] = {
        "pack_cells", "S",
        SET_CAT_ESC, SET_TYPE_INT, 1, 14, 1, 6, NULL, 0 },
    [SET_PACK_MAH] = {
        "pack_mah", "mAh",
        SET_CAT_ESC, SET_TYPE_INT, 0, 30000, 100, 5000, NULL, 0 },
    [SET_PACK_MOHM] = {
        "pack_mohm", "mΩ",
        SET_CAT_ESC, SET_TYPE_FLOAT, 0, 200, 1, 18, NULL, 0 },
    [SET_MOTOR_POLES] = {
        "motor_poles", "",
        SET_CAT_ESC, SET_TYPE_INT, 2, 42, 2, 14, NULL, 0 },
    [SET_MOTOR_KV] = {
        "motor_kv", "rpm/V",
        SET_CAT_ESC, SET_TYPE_INT, 0, 10000, 10, 0, NULL, 0 },
    [SET_BAL_LIMIT] = {
        "bal_limit", "",
        SET_CAT_ESC, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_OUT_MIN_US] = {
        "out_min_us", "us",
        SET_CAT_ESC, SET_TYPE_INT, 800, 1600, 10, 1000, NULL, 0 },
    [SET_OUT_MAX_US] = {
        "out_max_us", "us",
        SET_CAT_ESC, SET_TYPE_INT, 1400, 2400, 10, 2000, NULL, 0 },
    [SET_OUT_RAMP] = {
        "out_ramp", "%/s",
        SET_CAT_ESC, SET_TYPE_INT, 5, 300, 5, 55, NULL, 0 },

    [SET_THEME] = {
        "theme", "",
        SET_CAT_APP, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(theme) },
    [SET_BRIGHTNESS] = {
        "brightness", "%",
        SET_CAT_APP, SET_TYPE_INT, 20, 100, 5, 100, NULL, 0 },
    [SET_CONTRAST] = {
        "contrast", "%",
        SET_CAT_APP, SET_TYPE_INT, 60, 140, 5, 100, NULL, 0 },
    /* The panel's scan and the glass's map turned by 180 degrees: 0
     * NORMAL, 1 turned (display.h, touch.h). */
    [SET_SCREEN_ROT] = {
        "screen_rot", "",
        SET_CAT_APP, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(screen_rot) },
    [SET_LANGUAGE] = {
        "language", "",
        SET_CAT_APP, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(language) },
    /* The zone file dates are written in: an index into wall_clock.c's
     * POSIX TZ strings, 2 Berlin (wall_zone_posix()). */
    [SET_TIME_ZONE] = {
        "time_zone", "",
        SET_CAT_APP, SET_TYPE_ENUM, 0, 0, 1, 2, ENUM_OPTS(time_zone) },
    /* Minutes without a touch on an idle bench before the backlight dims;
     * 0 never (screen_dim.h). */
    [SET_DIM_AFTER] = {
        "dim_after", "min",
        SET_CAT_APP, SET_TYPE_INT, 0, 60, 5, 0, NULL, 0 },
    [SET_PLOT_PAN] = {
        "plot_pan1", "",
        SET_CAT_APP, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_KNOB_EN] = {
        "knob_en", "",
        SET_CAT_APP, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_KNOB_SCALE] = {
        "knob_scale", "deg",
        SET_CAT_APP, SET_TYPE_INT, 90, 720, 10, 270, NULL, 0 },
    /* How much of the text shows through the text editor's keyboard,
     * ui_textkey_see_pct() of the option: OFF, 25%, 50%. */
    [SET_KB_SEE] = {
        "kb_see", "",
        SET_CAT_APP, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(kb_see) },
    /* Hides the SIMULATION watermark (ui_watermark()); the band's SIM chip
     * and every other statement that values are simulated stay. */
    [SET_DEMO_MODE] = {
        "demo_mode", "",
        SET_CAT_APP, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /* The bench has a stop button in the heartbeat line: the band names
     * LINK_FAULT_HEARTBEAT HWSTOP in place of FAULT 10 (ui_band.c).  What
     * the bench does on the bit stays as it is. */
    [SET_HW_STOP] = {
        "hw_stop", "",
        SET_CAT_APP, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /* A 4S LiPo feeds the bench at its USB-C input in place of the 15V
     * charger: the panel warns at 3.00V a cell (pack_watch.h), and the
     * input is low for PROG 5V under 6V in place of 13.5V (prog5v_box.h). */
    [SET_LIPO_WATCH] = {
        "lipo_watch", "",
        SET_CAT_APP, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },

    /*
     * The current monitors, on the IOmcu's I2C (Inter-Integrated
     * Circuit) bus and written to its SENSE page by the panel (protocol
     * 4.7).  The ranges are the page's: an INA228 shunt of 50 to 20000 uOhm
     * and a range of 1.0 to 300.0A, an INA3221 shunt of 5mOhm to 1Ohm.
     * The defaults are the modules the bench is built with: the MATEK
     * I2C-INA-BM's INA228 at 0x45 on 200 uOhm, ranged for 204.8A, and the
     * bus on GP16 and GP17; the INA3221 parts are in
     * settings_sensors.c.  The bus clock is not a setting: the
     * page takes 400kHz and nothing else.  The address keys are new ones:
     * the INA228's old key held an index into four addresses, which read
     * as one of sixteen would name another address.
     */
    [SET_INA228_EN] = {
        "ina228_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_INA228_ADDR] = {
        "ina228_adr", "",
        SET_CAT_SENSORS, SET_TYPE_ENUM, 0, 0, 1, 5, ENUM_OPTS(ina228_addr) },
    [SET_INA228_UOHM] = {
        "ina228_uohm", "uΩ",
        SET_CAT_SENSORS, SET_TYPE_INT, 50, 20000, 1, 200, NULL, 0 },
    /* What the board puts before the part (SENSE register 7); the BOARD
     * row over them names a board from these two and the shunt
     * (ina228_board.h) and is no setting. */
    [SET_INA228_FACTOR] = {
        "ina228_fact", "",
        SET_CAT_SENSORS, SET_TYPE_FLOAT, 1.0f, 10.0f, 0.001f, 1.0f, NULL, 0 },
    [SET_INA228_DIR] = {
        "ina228_dir", "",
        SET_CAT_SENSORS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(ina228_dir) },
    [SET_INA228_MAX_A] = {
        "ina228_max_a", "A",
        SET_CAT_SENSORS, SET_TYPE_FLOAT, 1.0f, 300.0f, 0.1f, 204.8f, NULL, 0 },
    /*
     * The bus's pins: IOmcu GPIO, one I2C block's SDA and SCL.
     * Sensor SDA takes the values settings_sense_sda_valid() does and no
     * other: -1, the pins not set, and the SDA pins the IOmcu's page
     * can take.  Sensor SCL is derived: the GPIO after SDA, and -1 with
     * it.  Its key is kept and saved with the value derived, so a panel
     * build that reads both keys reads a pair.
     */
    [SET_SENSE_SDA] = {
        "sns_sda", "GPIO",
        SET_CAT_SENSORS, SET_TYPE_INT, -1, 47, 1, 16, NULL, 0 },
    [SET_SENSE_SCL] = {
        "sns_scl", "GPIO",
        SET_CAT_SENSORS, SET_TYPE_INT, -1, 47, 1, 17, NULL, 0 },
    /*
     * The range warnings: the band's "reads only the limit" alerts of the
     * INA228 and the INA3221 (SENSE_LINK_EV_*_CLIPPED).  OFF drops the
     * alerts only; readings, plot markers and clipped counts stay.
     */
    [SET_SENSE_CLIP] = {
        "sns_clip", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    /*
     * The output encoder (protocol 4.9): an AS5600 magnetic angle sensor on
     * the horn shaft of the servo under test, at 0x36 on the sensor bus
     * above.  AS5600 center is the sensor's 12-bit count with the servo at
     * its neutral; angles are shown and reported from it.  The SERVO
     * screen's ENC CENTER row sets it from the live reading.
     */
    [SET_ENC_EN] = {
        "enc_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_ENC_CENTER] = {
        "enc_centre", "", /* stored key: saved settings keep loading */
        SET_CAT_SENSORS, SET_TYPE_INT, 0, 4095, 1, 0, NULL, 0 },
    /*
     * The phase tap, written to the IOmcu's TONE page (protocol
     * 4.8): one GPIO that reads an ESC's beeps off one motor phase.  The
     * ranges and defaults are the page's (LINK_TN_*): the pin GP22 (pad 29),
     * tones from 400 to 6500Hz, a new beep when the pitch moves 8%, a
     * silence of 3ms ending a beep, 3 tone periods making one.  The tap is
     * off until it is enabled here and the pin is wired.
     */
    [SET_TONE_EN] = {
        "tone_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_TONE_PIN] = {
        "tone_pin", "GPIO",
        SET_CAT_SENSORS, SET_TYPE_INT, 0, 47, 1, 22, NULL, 0 },
    [SET_TONE_F_MIN] = {
        "tone_fmin", "Hz",
        SET_CAT_SENSORS, SET_TYPE_INT, 50, 2000, 10, 400, NULL, 0 },
    [SET_TONE_F_MAX] = {
        "tone_fmax", "Hz",
        SET_CAT_SENSORS, SET_TYPE_INT, 100, 6900, 50, 6500, NULL, 0 },
    [SET_TONE_SPLIT] = {
        "tone_split", "%",
        SET_CAT_SENSORS, SET_TYPE_INT, 0, 50, 1, 8, NULL, 0 },
    [SET_TONE_GAP] = {
        "tone_gap", "ms",
        SET_CAT_SENSORS, SET_TYPE_INT, 1, 100, 1, 3, NULL, 0 },
    [SET_TONE_PERIODS] = {
        "tone_periods", "",
        SET_CAT_SENSORS, SET_TYPE_INT, 1, 64, 1, 3, NULL, 0 },
    [SET_VIBE_EN] = {
        "vibe_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_OPTICAL_EN] = {
        "optical_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_OPTICAL_PIN] = {
        "optical_pin", "GPIO",
        SET_CAT_SENSORS, SET_TYPE_INT, -1, 48, 1, -1, NULL, 0 },
    /*
     * The PD mini's UART: the module's DM is its RX and DP its TX, at 3.3V.
     * IOmcu GPIO, written to its SUPPLY page by the panel; the pins
     * are -1 until the module is wired, and the page drives nothing then.
     */
    [SET_PDMINI_EN] = {
        "pdm_en", "",
        SET_CAT_PDMINI, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_PDMINI_TX] = {
        "pdm_tx", "GPIO",
        SET_CAT_PDMINI, SET_TYPE_INT, -1, 47, 1, -1, NULL, 0 },
    [SET_PDMINI_RX] = {
        "pdm_rx", "GPIO",
        SET_CAT_PDMINI, SET_TYPE_INT, -1, 47, 1, -1, NULL, 0 },
    [SET_PDMINI_BAUD] = {
        "pdm_baud", "",
        SET_CAT_PDMINI, SET_TYPE_ENUM, 0, 0, 1, 7, ENUM_OPTS(pdmini_baud) },
    /*
     * How the IOmcu receives a Hitec D series answer on its programming
     * port (the HITEC page's register 23, link_hitec_rx_t): PULL-UP, the
     * line released with a 2.2kOhm pull-up on the signal wire, or
     * PRECHARGE, with none.  The IOmcu takes it at its next OPEN of a
     * D series line; classic servos need neither.  Set on the Hitec tab's
     * MORE list, beside the series.
     */
    [SET_HITEC_RX] = {
        "hitec_rx", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(hitec_rx) },

    /*
     * The supply's.  The ranges are a USB-PD PPS (Programmable Power Supply)
     * source's widest profile, SUPPLY_CAPS_PPS_DEFAULT; a supply that offers
     * less narrows them again where they are used.  The caps default to the
     * whole range and the trips to off, so nothing is limited until the
     * operator limits it; the start set points are a servo rail's.
     */
    [SET_SUPPLY_V_MAX] = {
        "sup_v_max", "V",
        SET_CAT_SUPPLY, SET_TYPE_FLOAT, 3.3f, 21.0f, 0.02f, 21.0f, NULL, 0 },
    [SET_SUPPLY_I_MAX] = {
        "sup_i_max", "A",
        SET_CAT_SUPPLY, SET_TYPE_FLOAT, 0.5f, 5.0f, 0.05f, 5.0f, NULL, 0 },
    [SET_SUPPLY_V_START] = {
        "sup_v_start", "V",
        SET_CAT_SUPPLY, SET_TYPE_FLOAT, 3.3f, 21.0f, 0.02f, 6.0f, NULL, 0 },
    [SET_SUPPLY_I_START] = {
        "sup_i_start", "A",
        SET_CAT_SUPPLY, SET_TYPE_FLOAT, 0.5f, 5.0f, 0.05f, 2.0f, NULL, 0 },
    [SET_SUPPLY_TRIP_I] = {
        "sup_trip_i", "A",
        SET_CAT_SUPPLY, SET_TYPE_FLOAT, 0.0f, 5.0f, 0.05f, 0.0f, NULL, 0 },
    [SET_SUPPLY_TRIP_V] = {
        "sup_trip_v", "V",
        SET_CAT_SUPPLY, SET_TYPE_FLOAT, 0.0f, 21.0f, 0.02f, 0.0f, NULL, 0 },
    [SET_SUPPLY_TRIP_MS] = {
        "sup_trip_ms", "ms",
        SET_CAT_SUPPLY, SET_TYPE_INT, 0, 5000, 10, 100, NULL, 0 },
    /* Whether a set point changed while the output is on waits for a
     * confirmation: from the slider and its steps, and from the keypad. */
    [SET_SUPPLY_CONFIRM_SLIDE] = {
        "sup_conf_sl", "",
        SET_CAT_SUPPLY, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_SUPPLY_CONFIRM_KEYS] = {
        "sup_conf_kp", "",
        SET_CAT_SUPPLY, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },

    /*
     * The servo test's.  What it moves through -- a curve, how fast, how far
     * and for how long -- the supply steps it repeats that at, and the
     * limits it judges the servo by.  A pass/fail limit of 0 is not
     * checked.  The servo's own type, pulse widths and frame rate are not
     * here: they start at STANDARD PWM and 50Hz at every restart, so a
     * servo plugged in later never meets a rate meant for another.
     */
    [SET_SERVO_CURVE] = {
        "srv_curve", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 1, ENUM_OPTS(servo_curve) },
    [SET_SERVO_TEST_HZ] = {
        "srv_test_hz", "Hz",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.05f, 5.0f, 0.05f, 0.5f, NULL, 0 },
    [SET_SERVO_TEST_RANGE] = {
        "srv_range", "%",
        SET_CAT_SERVO, SET_TYPE_INT, 10, 100, 5, 80, NULL, 0 },
    [SET_SERVO_LEN_BY] = {
        "srv_len_by", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(servo_len_by) },
    [SET_SERVO_LEN_S] = {
        "srv_len_s", "s",
        SET_CAT_SERVO, SET_TYPE_INT, 5, 3600, 5, 60, NULL, 0 },
    [SET_SERVO_LEN_MOVES] = {
        "srv_len_moves", "",
        SET_CAT_SERVO, SET_TYPE_INT, 1, 1000, 1, 20, NULL, 0 },
    [SET_SERVO_DWELL_MS] = {
        "srv_dwell_ms", "ms",
        SET_CAT_SERVO, SET_TYPE_INT, 0, 5000, 10, 200, NULL, 0 },
    [SET_SERVO_SETTLE_MS] = {
        "srv_settle_ms", "ms",
        SET_CAT_SERVO, SET_TYPE_INT, 0, 10000, 50, 500, NULL, 0 },
    [SET_SERVO_STEP_48] = {
        "srv_step48", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_SERVO_STEP_60] = {
        "srv_step60", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_SERVO_STEP_74] = {
        "srv_step74", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_SERVO_STEP_84] = {
        "srv_step84", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_SERVO_BROWNOUT] = {
        "srv_brownout", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    /* The brown-out walk's LOWEST VOLTAGE and STEP.  2.0 to 4.8V and 0.1
     * to 1.0V hold the walk to at most 31 voltages from 5.0V
     * (SERVO_TEST_BROWNOUT_MAX). */
    [SET_SERVO_BO_FLOOR] = {
        "srv_bo_floor", "V",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 2.0f, 4.8f, 0.1f, 3.0f, NULL, 0 },
    [SET_SERVO_BO_STEP] = {
        "srv_bo_step", "V",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.1f, 1.0f, 0.1f, 0.2f, NULL, 0 },
    [SET_SERVO_IDLE_MAX] = {
        "srv_idle_max", "A",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.0f, 5.0f, 0.01f, 0.0f, NULL, 0 },
    [SET_SERVO_HOLD_MAX] = {
        "srv_hold_max", "A",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.0f, 5.0f, 0.01f, 0.0f, NULL, 0 },
    [SET_SERVO_TRAVEL_MAX_MS] = {
        "srv_travel_ms", "ms",
        SET_CAT_SERVO, SET_TYPE_INT, 0, 5000, 10, 0, NULL, 0 },
    [SET_SERVO_STALL_A] = {
        "srv_stall_a", "A",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.1f, 5.0f, 0.05f, 1.5f, NULL, 0 },
    /*
     * The servo programmer's, set on its own page.  The ranges are the
     * programming port's (kst_port.h) and the model's (kst_prog.h).
     */
    [SET_SERVO_PROG_V] = {
        "srv_prog_v", "V",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 4.8f, 8.4f, 0.1f, 5.0f, NULL, 0 },
    [SET_SERVO_PROG_I] = {
        "srv_prog_i", "A",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.05f, 3.0f, 0.001f, 1.0f, NULL, 0 },
    [SET_SERVO_PROG_WAIT] = {
        "srv_prog_wait", "ms",
        SET_CAT_SERVO, SET_TYPE_INT, 0, 10000, 1, 100, NULL, 0 },
    /*
     * What the SERVO screen's tester drives: the standard servo outputs or
     * the programming port, and whether that port renders its pulse.
     */
    [SET_SERVO_TARGET] = {
        "srv_target", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(servo_target) },
    [SET_SERVO_PORT_PWM] = {
        "srv_port_pwm", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    /*
     * An S.BUS output (OUTPUTS: S.BUS, S.BUS FAST): the servo the SERVO
     * screen drives on the line, as its S.BUS channel 1 to 8 (option 0 is
     * channel 1), and the two flag channels CH17 and CH18 the frame
     * carries.  The flags are OFF at every start: the panel clears them
     * when it boots (sbus_boot()) and the IOmcu starts with both off.
     */
    [SET_SBUS_ID] = {
        "sbus_id", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(sbus_id) },
    [SET_SBUS_CH17] = {
        "sbus_ch17", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_SBUS_CH18] = {
        "sbus_ch18", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /*
     * The scale an S.BUS output turns a pulse into a count with, in
     * sbus_scale_t's order: FUTABA (1024 is 1500us), FRSKY (992 is 1500us),
     * RADIOLINK.  Sent to the IOmcu in SBUS_CTL FLAGS bits 2 to 3 (link
     * 4.56); kept across restarts, unlike the flag channels.
     */
    [SET_SBUS_OUT_SCALE] = {
        "sbus_out_scale", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(sbus_scale) },
    /*
     * KST EXPERT MODE (SERVO > SETTINGS > DUT): whether the KST and
     * Chaservo programmer shows DEAD BAND, BOOST, STRETCH, RELEASE PAIRING
     * and the LOCKED tab.  OFF by default; ON only through the row's 2s
     * hold, OFF with a tap.  Kept across restarts.
     */
    [SET_KST_EXPERT] = {
        "kst_expert", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /*
     * The series the programmer for servos by Hitec enters at its next
     * CONNECT, in hitec_family_t's order: classic (HS-5xxx, HS-7xxx) or D
     * series.  Set on its SERVO tab.
     */
    [SET_HITEC_SERIES] = {
        "hitec_series", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 1, ENUM_OPTS(hitec_series) },
    /*
     * The programmer a run writes the end points with, one value per
     * screen, in servo_limrun_family_t's order: KST/CHASERVO, HITEC D
     * SERIES or HITEC CLASSIC.  LIMIT RUN's and RUDDER AUTO's own, each
     * chosen on its READY card's SERVO row or its settings list; no other
     * screen writes either.  Kept across restarts; no SETUP list shows
     * them (SET_CAT_SERVO).
     */
    [SET_LIMIT_FAMILY] = {
        "lim_family", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(servo_family) },
    [SET_RAUTO_FAMILY] = {
        "rauto_family", "",
        SET_CAT_SERVO, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(servo_family) },
    /*
     * The ESC signal-wire session's STROM: SWITCHED (0) or BY HAND (1), as the
     * operator last chose it on the connect page.  Kept with the programmers'
     * choices, as the Hitec series is: SERVO's screen lists its rows by name,
     * so no screen shows it as a row and no DEFAULTS resets it.
     */
    [SET_ESCW_BY_HAND] = {
        "escw_by_hand", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /*
     * Stick programming's.  The supply it powers the ESC (electronic speed
     * controller) from, and how it hears the beeps.  No ESC has been
     * recorded, so every time below is a default standing in for a
     * measurement; esc_stick_timing_defaults() holds the same numbers.
     */
    [SET_STICK_V] = {
        "stk_v", "V",
        SET_CAT_STICK, SET_TYPE_FLOAT, 0.0f, 20.0f, 0.1f, 0.0f, NULL, 0 },
    [SET_STICK_I] = {
        "stk_i", "A",
        SET_CAT_STICK, SET_TYPE_FLOAT, 0.1f, 3.0f, 0.05f, 1.0f, NULL, 0 },
    [SET_STICK_BEEP_MIN] = {
        "stk_beep_min", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 20, 2000, 10, 200, NULL, 0 },
    [SET_STICK_GAP_MIN] = {
        "stk_gap_min", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 20, 2000, 10, 200, NULL, 0 },
    [SET_STICK_LONG] = {
        "stk_long", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 50, 5000, 10, 500, NULL, 0 },
    [SET_STICK_LONG_MAX] = {
        "stk_long_max", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 100, 10000, 50, 1500, NULL, 0 },
    [SET_STICK_GROUP_GAP] = {
        "stk_group_gap", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 50, 10000, 50, 700, NULL, 0 },
    [SET_STICK_ENTRY] = {
        "stk_entry", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 1000, 60000, 500, 5000, NULL, 0 },
    [SET_STICK_STORE] = {
        "stk_store", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 0, 10000, 250, 2000, NULL, 0 },
    [SET_STICK_OFF] = {
        "stk_off", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 500, 20000, 500, 3000, NULL, 0 },
    [SET_STICK_SILENCE] = {
        "stk_silence", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 1000, 60000, 1000, 10000, NULL, 0 },
    [SET_STICK_TIMEOUT] = {
        "stk_timeout", "ms",
        SET_CAT_STICK, SET_TYPE_INT, 5000, 600000, 5000, 180000, NULL, 0 },
    [SET_STICK_THRESHOLD] = {
        "stk_thresh", "mA",
        SET_CAT_STICK, SET_TYPE_INT, 10, 2000, 10, 100, NULL, 0 },
    [SET_STICK_HYST] = {
        "stk_hyst", "mA",
        SET_CAT_STICK, SET_TYPE_INT, 0, 1000, 10, 40, NULL, 0 },
    [SET_SERVO_REPORT] = {
        "srv_report", "",
        SET_CAT_SERVO, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    /*
     * Whether the panel asks GitHub for a newer release at start, on the
     * home network it keeps, and says so on OVERVIEW.  NEVER REMIND ME
     * switches it off; the UPDATES screen switches it back on.
     */
    [SET_UPD_REMIND] = {
        "upd_remind", "",
        SET_CAT_UPDATE, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    /*
     * Which releases a check reads.  STABLE: GitHub's latest release,
     * which is never a pre-release; a testing release (odd minor number) is
     * published as one.  TESTING: the newest release, testing or stable.
     * Either way only a release of the panel's line (fw_release.h: every
     * release on the ESP32-P4 panel, 0.22.x on the ESP32-S3 panel's line)
     * newer than the running build is offered.
     */
    [SET_UPD_CHANNEL] = {
        "upd_channel", "",
        SET_CAT_UPDATE, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(upd_channel) },
    /*
     * Which logs reach the card (card_tree.h).  AUTO LOGS: a log of each
     * ARMED run and each switch-on of the SUPPLY output, in BENCH/LOGS.
     * USER LOGS: the AUTOMATIC TEST's CSV and report and the LIMIT RUN's
     * report, in USER/LOGS.  Off, nothing is written and no number taken.
     */
    [SET_LOG_AUTO] = {
        "log_auto", "",
        SET_CAT_CARD, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    [SET_LOG_USER] = {
        "log_user", "",
        SET_CAT_CARD, SET_TYPE_BOOL, 0, 1, 1, 1, NULL, 0 },
    /*
     * What a browser on the Wi-Fi page needs to write to the card
     * (wa_writes_t, wa_api.h): OPEN nothing beyond reaching the page, the
     * default; ACCESS CODE this session's access code, with the code
     * switch off too; HOLD a 2s hold on WI-FI once a radio session; OFF no
     * write.  The page's guards against other sites hold in every case.
     */
    [SET_WEB_WRITES] = {
        "web_writes", "",
        SET_CAT_CARD, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(web_writes) },
    /*
     * What the servo test, the LIMIT RUN and the SERVO run log read the
     * angle from (servo_angle_src_t, servo_angle.h): the AS5600, the
     * default, the IMU's AXIS with its SIGN, or the angle node's,
     * carried in AS5600 counts.
     */
    [SET_ANGLE_SOURCE] = {
        "angle_source", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(angle_source) },
    /*
     * RUDDER's LENGTH: the control surface from its hinge line to its
     * trailing edge, which turns a deflection into mm (servo_rudder.h).
     * 0 is not set, and the task shows degrees alone; 1 to 9mm are not
     * taken.
     */
    [SET_RUDDER_LEN_MM] = {
        "rud_len_mm", "mm",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.0f, SERVO_RANGE_LENGTH_MAX_MM, 1.0f,
        0.0f, NULL, 0, SERVO_RANGE_LENGTH_MIN_MM },
    /*
     * The Bluetooth IMU (imu_ctl.h, docs/IMU.md): a WitMotion BWT901CL
     * over Bluetooth LE through the board's ESP32-C6.  ON starts Bluetooth
     * LE, connects the bound sensor and reads it.  AXIS and SIGN pick the angle the servo runs
     * and RUDDER read (imu_axis_t).  RATE (imu_rate) and ALGORITHM
     * (imu_algo, AXIS6) go to the sensor as a command with SAVE when it is
     * connected, else when it next connects; a RATE takes effect after a
     * power cycle of the sensor.  FILTER (imu_filter) is the panel's
     * low-pass on the angle, 1 to 50 frames, 1 none (imu.h).
     */
    [SET_IMU_EN] = {
        "imu_en", "",
        SET_CAT_WIRELESS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_IMU_AXIS] = {
        "imu_axis", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(imu_axis) },
    [SET_IMU_SIGN] = {
        "imu_sign", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(imu_sign) },
    [SET_IMU_RATE] = {
        "imu_rate", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 2, ENUM_OPTS(imu_rate) },
    [SET_IMU_ALGO] = {
        "imu_algo", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(imu_algo) },
    [SET_IMU_FILTER] = {
        "imu_filter", "",
        SET_CAT_WIRELESS, SET_TYPE_INT, 1, 50, 1, 1, NULL, 0 },
    /*
     * The settle rule a RUDDER AUTO measure on the IMU keeps
     * (servo_settle.h): the angle's span over the trailing SETTLING TIME
     * at most PRECISION.  The defaults, 3.0s and 0.10°, leave at most
     * 0.08° to go on a sensor that creeps with a time constant of 3.5s,
     * the slow tail the BWT901CL in 6-AXIS showed after servo steps.
     */
    [SET_IMU_SETTLE] = {
        "imu_settle_s", "s",
        SET_CAT_WIRELESS, SET_TYPE_FLOAT, 0.5f, 10.0f, 0.5f, 3.0f, NULL, 0 },
    [SET_IMU_PREC] = {
        "imu_prec", "°",
        SET_CAT_WIRELESS, SET_TYPE_FLOAT, 0.05f, 1.0f, 0.05f, 0.1f, NULL, 0 },
    /*
     * AUTO on RUDDER (servo_rudder_auto.h): the deflection each end pulse
     * is to reach, 1000us and 2000us, as a magnitude; the margin, 5us a %
     * the servo's pulse range runs past them (KST only); and how near the
     * target a measure has to be.
     */
    [SET_RUDDER_DEFL_LO] = {
        "rud_defl_lo", "°",
        SET_CAT_SERVO, SET_TYPE_FLOAT, SERVO_RANGE_THROW_MIN_DDEG / 10.0f,
        SERVO_RANGE_THROW_MAX_DDEG / 10.0f, 0.5f, 20.0f, NULL, 0 },
    [SET_RUDDER_DEFL_HI] = {
        "rud_defl_hi", "°",
        SET_CAT_SERVO, SET_TYPE_FLOAT, SERVO_RANGE_THROW_MIN_DDEG / 10.0f,
        SERVO_RANGE_THROW_MAX_DDEG / 10.0f, 0.5f, 20.0f, NULL, 0 },
    [SET_RUDDER_MARGIN] = {
        "rud_margin", "%",
        SET_CAT_SERVO, SET_TYPE_INT, 0, 50, 1, 10, NULL, 0 },
    [SET_RUDDER_TOL] = {
        "rud_tol", "°",
        SET_CAT_SERVO, SET_TYPE_FLOAT, 0.1f, 5.0f, 0.1f, 0.5f, NULL, 0 },
    /*
     * FULL TRAVEL of the linkage check (servo_linkage.h): the end value a
     * KST or Chaservo servo's two registers hold at its whole travel.  A
     * larger value read wins.
     */
    [SET_RUDDER_FULL] = {
        "rud_full", "",
        SET_CAT_SERVO, SET_TYPE_INT, 50, 255, 1,
        SERVO_LINKAGE_FULL_KST, NULL, 0 },
    /*
     * RUDDER's zero on the AS5600, kept across a restart: the angle ZERO
     * took, and 1 for a zero saved, 0 for none (servo_rudder_panel.c).
     * ZERO on the AS5600 writes both; another source sets the key to 0,
     * as does any other value a store holds.  An IMU zero is not saved:
     * its link is not authenticated.  No SETUP list shows them
     * (SET_CAT_SERVO).
     */
    [SET_RUDDER_ZERO_DEG] = {
        "rud_zero", "°",
        SET_CAT_SERVO, SET_TYPE_FLOAT, -360.0f, 360.0f, 0.01f, 0.0f, NULL, 0 },
    [SET_RUDDER_ZERO_KEY] = {
        "rud_zero_key", "",
        SET_CAT_SERVO, SET_TYPE_INT, 0, 15, 1, 0, NULL, 0 },
    /*
     * The M5Stack Dial as a wireless knob (dial_ctl.h, docs/Dial.md): ON
     * starts Bluetooth LE and connects the bound Dial.  STEP, THROTTLE and
     * STEP, SERVO are what one detent moves on MOTOR & ESC and on SERVO
     * (dial_step_tenths()); a detent moves nothing while SAFE.
     */
    [SET_DIAL_EN] = {
        "dial_en", "",
        SET_CAT_WIRELESS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_DIAL_THR] = {
        "dial_thr", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 1, ENUM_OPTS(dial_thr) },
    [SET_DIAL_SRV] = {
        "dial_srv", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 1, ENUM_OPTS(dial_srv) },
    /*
     * The power node (pnode_ctl.h, docs/Nodes.md): ON starts Bluetooth LE
     * and connects the bound node.  INA228 SOURCE says whose INA228 feeds
     * MOTOR & ESC's voltage, current and totals: WIRED the IOmcu's part,
     * NODE the power node's readings over Bluetooth LE, SERVO NODE the
     * INA228 on the servo node's IOmcu (its BENCH page, node_motor.h).
     * NODE feeds no protection; a run then ends on the node's dropouts as
     * servo_gap.h says (pnode_meter.h); SERVO NODE ends a run on the
     * servo node's gaps as node_motor.h says.  NODE SHUNT is the shunt of the INA228 board
     * on the node, in uOhm: RCNODE_SHUNT_MIN_UOHM to RCNODE_SHUNT_MAX_UOHM,
     * the MATEK I2C-INA-BM's 200 by default.  The panel writes it to the
     * node, which keeps it and ranges the part for it (ADCRANGE 1, 40.96mV
     * over the shunt); changed on a SAFE bench only.
     */
    [SET_PNODE_EN] = {
        "pnode_en", "",
        SET_CAT_WIRELESS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_I228_SRC] = {
        "i228_src", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(i228_src) },
    [SET_PNODE_UOHM] = {
        "pnode_uohm", "uΩ",
        SET_CAT_WIRELESS, SET_TYPE_INT, 50, 10000, 1, 200, NULL, 0 },
    /*
     * The balance node (bal_ctl.h, docs/Balance.md): ON starts Bluetooth LE
     * and connects the bound node.  TRIAL MASS is the mass the trial runs
     * of the two-run and four-run methods put on the rotor, in g; the
     * correction comes out in the same unit.
     */
    [SET_BNODE_EN] = {
        "bnode_en", "",
        SET_CAT_WIRELESS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_BAL_TRIAL] = {
        "bal_trial_g", "g",
        SET_CAT_WIRELESS, SET_TYPE_FLOAT, 0.01f, 20.0f, 0.01f, 0.5f, NULL, 0 },
    /*
     * The QR scanner (panel_scan.h, docs/Building.md): ON opens UART1 on
     * IO4 (TX) and IO5 (RX) of header P3 and runs the GM861 sequence
     * (gm861.h); OFF leaves both pins inputs.  READ MODE is zone 0x0000's
     * bits 1-0 (gm861_mode_t): SENSING reads when the picture changes,
     * CONTINUOUS keeps the light on and reads every 1.0s.
     */
    [SET_SCANNER_ENABLE] = {
        "scan_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_SCANNER_MODE] = {
        "scan_mode", "",
        SET_CAT_SENSORS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(scan_mode) },
    /*
     * A model's telemetry sensor on a programming port (bustel_link.h,
     * docs/LinkTelemetry.md).  ON polls it.  The port and the ID are chosen
     * from the lists of SETUP > SENSORS > BUS SENSOR.
     */
    [SET_BTEL_EN] = {
        "btel_en", "",
        SET_CAT_SENSORS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    [SET_BTEL_PORT] = {
        "btel_port", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 4, 1, 4, NULL, 0 },
    [SET_BTEL_ID] = {
        "btel_id", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 28, 1, 0, NULL, 0 },
    /*
     * The angle node (ang_node.h, docs/Nodes.md): ON starts Bluetooth LE
     * and connects the bound node, SET_TEXT_ANODE_ADDR.
     */
    [SET_ANODE_EN] = {
        "nod_en", "",
        SET_CAT_WIRELESS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /*
     * ANGLE SOURCE NODE (servo_angle.h): the node's AXIS, X or Y (it sends
     * no yaw), and its SIGN pick the angle the servo runs and RUDDER read;
     * FILTER is the panel's low-pass on the node's angles, 1 to 50 frames,
     * 1 none (imu.h).  SETTLING TIME and PRECISION are RUDDER AUTO's settle
     * rule on the node (servo_settle.h): 0.5s by default, as the node's
     * accelerometer shows no creep of a fusion filter.
     */
    [SET_NOD_AXIS] = {
        "nod_axis", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(nod_axis) },
    [SET_NOD_SIGN] = {
        "nod_sign", "",
        SET_CAT_WIRELESS, SET_TYPE_ENUM, 0, 0, 1, 0, ENUM_OPTS(imu_sign) },
    [SET_NOD_FILTER] = {
        "nod_filter", "",
        SET_CAT_WIRELESS, SET_TYPE_INT, 1, 50, 1, 1, NULL, 0 },
    [SET_NOD_SETTLE] = {
        "nod_settle_s", "s",
        SET_CAT_WIRELESS, SET_TYPE_FLOAT, 0.5f, 10.0f, 0.5f, 0.5f, NULL, 0 },
    [SET_NOD_PREC] = {
        "nod_prec", "°",
        SET_CAT_WIRELESS, SET_TYPE_FLOAT, 0.05f, 1.0f, 0.05f, 0.1f, NULL, 0 },
    /*
     * The servo node (srv_node.h, docs/Nodes.md): ON starts Bluetooth LE
     * and connects the bound node, SET_TEXT_SNODE_ADDR; the panel's
     * KEEPALIVE lets its heartbeat wire edge.
     */
    [SET_SNODE_EN] = {
        "snd_en", "",
        SET_CAT_WIRELESS, SET_TYPE_BOOL, 0, 1, 1, 0, NULL, 0 },
    /*
     * 1: SET_SERVO_TARGET and the SENSORS WATCHES rows name the rbmod
     * carrier's programming ports in J1's position order (link 4.48).  0,
     * the default and what a store or a file without the key gives: the
     * order where port 1 is GPIO 13.  ui_board_apply_pins() moves the
     * ports on the first board it records and sets 1 (2 off the carrier);
     * ui_board_order_outputs() moves the WATCHES rows at OUT n by the
     * carrier's first binding read from an IOmcu of 4.48 and sets 2.  In
     * no category: on no screen and in no category's reset.
     */
    [SET_RBMOD_PORTS] = {
        "rbmod_ports", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 2, 1, 0, NULL, 0 },
    /*
     * The version of the rbmod carrier whose J1 order SET_SERVO_TARGET, the
     * SENSORS WATCHES rows at PORT n and SET_RX_PORT are in: 1 V1, 2 V2,
     * the default and what a store or a file without the key gives.  The
     * IOmcu keeps the version itself (link_pages_board.h);
     * ui_board_rev_step() moves the numbers when it reads another one there
     * and then sets this.  In no category, and settings_reset_all() leaves
     * it: a default names no wire, and the board is the same.
     */
    [SET_RBMOD_REV] = {
        "rbmod_rev", "",
        SET_CAT_COUNT, SET_TYPE_INT, 1, 2, 1, 2, NULL, 0 },
    /*
     * Whether the panel has said that J1 and J2 count from the left
     * (carrier_rev_follow()).  1, the default: a new panel has no other count
     * to correct.  A store without the key is an older image's and gives 0
     * (settings_init()); the first carrier read then shows the notice, and
     * its 4s or a tap on it set 1.  In no category and in no settings file, and
     * settings_reset_all() leaves it: it is what this panel has said.
     */
    [SET_RBMOD_LEFT] = {
        "rbmod_left", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 1, 1, 1, NULL, 0 },
    /*
     * The answer to IS THE MODULE ON THE RBMOD CARRIER? (board_ask.h), a
     * board_ask_said_t: 0 none, 1 NO, 2 YES.  Either ends the question for
     * every IOmcu that reports board 1; YES has the carrier's image offered
     * and goes back to 0 once an IOmcu reports the carrier's board.  In no
     * category: on no list and in no category's reset, but in
     * settings_reset_all().
     */
    [SET_RBMOD_SAID] = {
        "rbmod_said", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 2, 1, 0, NULL, 0 },
    /*
     * The RECEIVER screen's bus and programming port, chosen on that screen:
     * rx_bus 0 is AUTO, n is the bus with id n - 1 (rxbus.h), up to 8, PPM; rx_port is
     * 0 to 3, the programming port the receiver is on, or 4 while none was
     * chosen: the screen then takes the first of its list.  AUTO opens S.BUS
     * until the panel can find a bus.  In no category: on no SETUP screen
     * and in no category's reset.
     */
    [SET_RX_BUS] = {
        "rx_bus", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 8, 1, 1, NULL, 0 },
    [SET_RX_PORT] = {
        "rx_port", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 4, 1, 4, NULL, 0 },
    /*
     * The S.BUS scale the RECEIVER screen reads counts with, chosen on that
     * screen: an sbus_scale_t, 0 FUTABA, 1 FRSKY, 2 RADIOLINK.  In no
     * category: on no SETUP screen and in no category's reset.
     */
    [SET_SBUS_IN_SCALE] = {
        "sbus_in_scale", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 2, 1, 0, NULL, 0 },
    /*
     * The map of the receiver pass-through (rx_pass_map.h) by its outputs:
     * rxp_out<n> is one output's entry, the GPIO in bits 9 to 14 over the
     * entry's bits 0 to 8, 0 for none; the place n means nothing.  rxp_sum
     * and rxp_sum_end are the sum of rxp_map0 to rxp_map15 in bits 0 to 15,
     * 0 for none, and in bit 16 a phase that changes with every save of the
     * map.  In no category, as rxp_map<n>.
     */
    [SET_RXP_SUM] = {
        "rxp_sum", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 131071, 1, 0, NULL, 0 },
    [SET_RXP_OUT0] = {
        "rxp_out0", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT1] = {
        "rxp_out1", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT2] = {
        "rxp_out2", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT3] = {
        "rxp_out3", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT4] = {
        "rxp_out4", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT5] = {
        "rxp_out5", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT6] = {
        "rxp_out6", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT7] = {
        "rxp_out7", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT8] = {
        "rxp_out8", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT9] = {
        "rxp_out9", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT10] = {
        "rxp_out10", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT11] = {
        "rxp_out11", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT12] = {
        "rxp_out12", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT13] = {
        "rxp_out13", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT14] = {
        "rxp_out14", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    [SET_RXP_OUT15] = {
        "rxp_out15", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 32767, 1, 0, NULL, 0 },
    /*
     * The map of the receiver pass-through (rx_pass_map.h): rxp_map<n> is
     * bank channel n + 1's entry, as the RX_PASS page's MAP register
     * (receiver channel 1 to 16 in bits 0 to 7, reverse in bit 8, 0 for the
     * bench).  The pass-through itself is never kept: it starts OFF.  In no
     * category: on no SETUP screen and in no category's reset.
     */
    [SET_RXP_MAP0] = {
        "rxp_map0", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP1] = {
        "rxp_map1", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP2] = {
        "rxp_map2", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP3] = {
        "rxp_map3", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP4] = {
        "rxp_map4", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP5] = {
        "rxp_map5", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP6] = {
        "rxp_map6", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP7] = {
        "rxp_map7", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP8] = {
        "rxp_map8", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP9] = {
        "rxp_map9", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP10] = {
        "rxp_map10", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP11] = {
        "rxp_map11", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP12] = {
        "rxp_map12", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP13] = {
        "rxp_map13", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP14] = {
        "rxp_map14", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_MAP15] = {
        "rxp_map15", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 511, 1, 0, NULL, 0 },
    [SET_RXP_SUM_END] = {
        "rxp_sum_end", "",
        SET_CAT_COUNT, SET_TYPE_INT, 0, 131071, 1, 0, NULL, 0 },
};
