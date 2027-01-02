/**
 * @file
 * @brief The rcbench sensor nodes' Bluetooth LE (Low Energy) protocol: the
 * GATT (generic attribute profile) service, the packets of the power node
 * and the balance node, the control writes and the advertising.
 *
 * A node is a BLE peripheral on an ESP32-C6.  It sends finished readings;
 * the panel decodes them.  Both ends compile this module: the node encodes,
 * the panel decodes, and the host suite holds both to the layout below.
 *
 * Every packet is little-endian and starts with the same 6-byte header:
 *
 * | Byte | Field    | Meaning                                          |
 * |------|----------|--------------------------------------------------|
 * | 0    | `type`   | RCNODE_T_*                                       |
 * | 1    | `seq`    | counts the packets of one characteristic, wraps at 256 |
 * | 2-5  | `t_node` | the node's clock, µs, wraps at 2^32µs (71.6min)  |
 *
 * The service and its characteristics share the 128-bit base
 * 72636265-6E63-6800-XXXX-000000000000 ("rcbench" in ASCII in the first 7
 * bytes); XXXX is RCNODE_ID_*.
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

/** @brief The protocol version INFO carries. */
#define RCNODE_PROTO 1u

/** @brief Roles: which sensor a node carries. @{ */
#define RCNODE_ROLE_POWER   1u  /**< an INA228 on the ESC's (electronic speed controller's) XT60 power path */
#define RCNODE_ROLE_BALANCE 2u  /**< a vibration sensor and an index sensor */
#define RCNODE_ROLE_SERVO   3u  /**< the servo node's ES3C28P and its Core2350B */
#define RCNODE_ROLE_ANGLE   4u  /**< a control surface's deflection from the board's accelerometer */
/** @} */

/** @brief The 16-bit part of each UUID (universally unique identifier). @{ */
#define RCNODE_ID_SERVICE 0x0100u  /**< the node service */
#define RCNODE_ID_STREAM  0x0101u  /**< NOTIFY: windows, totals and reports */
#define RCNODE_ID_STATUS  0x0102u  /**< READ, NOTIFY: RCNODE_T_STATUS */
#define RCNODE_ID_CONTROL 0x0103u  /**< WRITE, WRITE WITHOUT RESPONSE: RCNODE_OP_* */
#define RCNODE_ID_INFO    0x0104u  /**< READ: RCNODE_T_INFO */
/** @} */

/** @brief Packet types, byte 0 of every packet. @{ */
#define RCNODE_T_PWR_WIN    0x01u  /**< STREAM, power: one 20ms window */
#define RCNODE_T_PWR_ACC    0x02u  /**< STREAM, power: the accumulators, every 500ms */
#define RCNODE_T_PWR_RUN    0x03u  /**< STREAM, power: the extremes since the RUN marker, every 500ms */
#define RCNODE_T_PWR_FRONT  0x04u  /**< STREAM, power: the INA228 board's voltage factor and current direction, after RCNODE_OP_FRONT */
#define RCNODE_T_BAL_REPORT 0x20u  /**< STREAM, balance: one report, every 250ms */
#define RCNODE_T_STATUS     0x30u  /**< STATUS, both roles */
#define RCNODE_T_INFO       0x31u  /**< INFO, both roles */
#define RCNODE_T_CONFIG     0x32u  /**< STREAM, both roles: the node's own settings, after RCNODE_OP_CONFIG */
#define RCNODE_T_ANG        0x40u  /**< STREAM, angle: one 20ms frame */
#define RCNODE_T_SRV        0x50u  /**< STREAM, servo: the node's state, every 100ms */
#define RCNODE_T_ANG_SET    0x41u  /**< STREAM, angle: its settings and the remote CALIBRATE's state, after RCNODE_OP_AXIS, _ARC, _OWNLEN or _CAL */
#define RCNODE_T_SRV_PW     0x51u  /**< STREAM, servo: the rail's page and the last ON's end, every 100ms after RCNODE_OP_SRV_PWREP */
#define RCNODE_T_SRV_WIN    0x52u  /**< STREAM, servo: every channel's last 50ms window, every 50ms (or 100ms) after RCNODE_OP_SRV_WINREP */
#define RCNODE_T_SRV_PASS   0x53u  /**< STREAM, servo: every input's frame counts, every 500ms after RCNODE_OP_SRV_WINREP */
#define RCNODE_T_SRV_TANS   0x54u  /**< STREAM, servo: the answers to one RCNODE_OP_SRV_TUN, 9 + 13n bytes (rcnode_tun.h) */
#define RCNODE_T_SRV_LIM    0x56u  /**< STREAM, servo: the rail's current limit, each port's critical limit and the critical trips, every 500ms after RCNODE_OP_SRV_TRIP */
#define RCNODE_T_SRV_PAGE   0x55u  /**< STREAM, servo: one subscribed page's registers, 14 + 2n bytes, every period of its RCNODE_OP_SRV_SUB (rcnode_sub.h) */
/** @} */

/** @brief Packet lengths in bytes, header included. @{ */
#define RCNODE_HDR_LEN        6u  /**< the header */
#define RCNODE_PWR_WIN_LEN   20u  /**< RCNODE_T_PWR_WIN */
#define RCNODE_PWR_ACC_LEN   20u  /**< RCNODE_T_PWR_ACC */
#define RCNODE_PWR_RUN_LEN   18u  /**< RCNODE_T_PWR_RUN */
#define RCNODE_PWR_FRONT_LEN 10u  /**< RCNODE_T_PWR_FRONT */
#define RCNODE_BAL_REPORT_LEN 24u  /**< needs an ATT (attribute protocol) MTU of 27 or more */
#define RCNODE_STATUS_LEN    20u  /**< RCNODE_T_STATUS */
#define RCNODE_INFO_LEN      20u  /**< RCNODE_T_INFO */
#define RCNODE_CONFIG_LEN    30u  /**< RCNODE_T_CONFIG: needs an ATT MTU of 33 or more */
#define RCNODE_CONFIG_LEN2   32u  /**< RCNODE_T_CONFIG with LENGTH in bytes 30-31, after RCNODE_OP_LENGTH: an ATT MTU of 35 or more */
#define RCNODE_ANG_LEN       20u  /**< RCNODE_T_ANG */
#define RCNODE_SRV_LEN       26u  /**< RCNODE_T_SRV: needs an ATT MTU of 29 or more */
#define RCNODE_ANG_SET_LEN   32u  /**< RCNODE_T_ANG_SET: an ATT MTU of 35 or more */
#define RCNODE_SRV_PW_LEN    24u  /**< RCNODE_T_SRV_PW: an ATT MTU of 27 or more */
#define RCNODE_SRV_WIN_LEN  124u  /**< RCNODE_T_SRV_WIN: an ATT MTU of 127 or more */
#define RCNODE_SRV_PASS_LEN  62u  /**< RCNODE_T_SRV_PASS: an ATT MTU of 65 or more */
#define RCNODE_SRV_LIM_LEN   30u  /**< RCNODE_T_SRV_LIM: an ATT MTU of 33 or more */
#define RCNODE_PKT_MAX       32u   /**< the longest packet but the servo role's long ones: RCNODE_CONFIG_LEN2; every packet up to it comes in one event of a central that cuts notifications at 40 bytes */
#define RCNODE_PKT_LONG     243u   /**< the longest packet of all: RCNODE_T_SRV_TANS with 18 answers (RCNODE_TANS_MAX in rcnode_tun.h), an ATT MTU of 246 or more */
/** @} */

/** @brief Timing the node keeps. @{ */
#define RCNODE_WIN_US       20000u  /**< a power window */
#define RCNODE_ACC_MS         500u  /**< RCNODE_T_PWR_ACC and RCNODE_T_PWR_RUN */
#define RCNODE_BAL_MS         250u  /**< RCNODE_T_BAL_REPORT */
#define RCNODE_STATUS_MS     1000u  /**< RCNODE_T_STATUS notified */
#define RCNODE_ANG_MS          20u  /**< RCNODE_T_ANG */
#define RCNODE_SRV_MS         100u  /**< RCNODE_T_SRV */
#define RCNODE_SRV_WIN_MS      50u  /**< RCNODE_T_SRV_WIN at 1 step of RCNODE_OP_SRV_WINREP */
#define RCNODE_SRV_PASS_MS    500u  /**< RCNODE_T_SRV_PASS */
#define RCNODE_SRV_LIM_MS     500u  /**< RCNODE_T_SRV_LIM */
#define RCNODE_ANG_SET_MS     200u  /**< RCNODE_T_ANG_SET while a face is gathered */
/** @} */

/** @brief Units. @{ */
#define RCNODE_V_STEP_UV     2000u  /**< voltage fields: 2mV a step, 0 to 131.07V */
#define RCNODE_PHASE_STEPS   3600u  /**< phase fields: 0.1° a step, 0 to 359.9° */
/** @} */

/** @brief The 40-bit accumulators' mask. */
#define RCNODE_ACC_MASK 0xFFFFFFFFFFull

/** @brief "No value" in a current or voltage extreme. @{ */
#define RCNODE_I_NONE INT32_MIN   /**< i_max without a current sample that is not clipped */
#define RCNODE_V_NONE UINT16_MAX  /**< v_min without a sample */
/** @} */

/** @brief Battery thresholds, mV. @{ */
#define RCNODE_BAT_LOW_MV  3500u  /**< RCNODE_ST_BAT_LOW below this */
#define RCNODE_BAT_OFF_MV  3300u  /**< the node switches itself off below this */
/** @} */

/** @brief Result of a decode. */
typedef enum {
    RCNODE_OK = 0,
    RCNODE_ERR_ARG,    /**< a NULL argument */
    RCNODE_ERR_LEN,    /**< the length is not the type's */
    RCNODE_ERR_TYPE,   /**< an unknown type or control operation */
    RCNODE_ERR_RANGE,  /**< a field outside its range */
} rcnode_err_t;

/** @brief The header every packet starts with. */
typedef struct {
    uint8_t  type;    /**< RCNODE_T_* */
    uint8_t  seq;     /**< per characteristic, wraps at 256 */
    uint32_t t_node;  /**< µs of the node's clock, wraps at 2^32µs */
} rcnode_hdr_t;

/* ---------------------------------------------------------- power node */

/** @brief RCNODE_T_PWR_WIN flags. @{ */
#define RCNODE_WF_CLIP_HIGH 0x01u  /**< a current sample at the top of the range */
#define RCNODE_WF_CLIP_LOW  0x02u  /**< a current sample at the bottom of the range */
#define RCNODE_WF_ONLINE    0x04u  /**< the INA228 is online */
#define RCNODE_WF_PACK      0x08u  /**< the window's mean voltage is 5.0V or more */
#define RCNODE_WF_RUN       0x10u  /**< a RUN marker has been taken since the node started */
#define RCNODE_WF_READ_FAIL 0x20u  /**< a sample's read failed in the window */
#define RCNODE_WF_NO_ADDR   0x40u  /**< the node cannot read its INA228 address setting: no value, without RCNODE_WF_ONLINE */
#define RCNODE_WF_NO_FRONT  0x80u  /**< the node cannot read its voltage factor and current direction: no value, without RCNODE_WF_ONLINE */
/** @} */

/** @brief The pack is present at this bus voltage and above, µV. */
#define RCNODE_PACK_UV 5000000

/**
 * @brief One 20ms window of the power node, RCNODE_T_PWR_WIN, 20 bytes.
 *
 * | Byte  | Field    |
 * |-------|----------|
 * | 0-5   | header   |
 * | 6     | flags    |
 * | 7     | n        |
 * | 8-11  | i_mean   |
 * | 12-15 | i_max    |
 * | 16-17 | v_mean   |
 * | 18-19 | v_min    |
 *
 * A clipped current sample is counted in n and flagged, and is not part of
 * i_mean or i_max.  A window without a current value (n 0, or every sample
 * clipped) carries i_mean 0 and i_max RCNODE_I_NONE; a window with n 0
 * carries v_mean 0 and v_min RCNODE_V_NONE.
 */
typedef struct {
    rcnode_hdr_t hdr;     /**< t_node is the window's end */
    uint8_t      flags;   /**< RCNODE_WF_* */
    uint8_t      n;       /**< samples read in the window, 17 or 18 at 1130µs */
    int32_t      i_mean;  /**< µA, the mean of the samples that are not clipped */
    int32_t      i_max;   /**< µA, the highest sample that is not clipped */
    uint16_t     v_mean;  /**< 2mV steps, the mean bus voltage */
    uint16_t     v_min;   /**< 2mV steps, the lowest bus voltage */
} rcnode_pwr_win_t;

/** @brief RCNODE_T_PWR_ACC flags. @{ */
#define RCNODE_AF_CHARGE_OK 0x01u  /**< CHARGE was read in this period */
#define RCNODE_AF_ENERGY_OK 0x02u  /**< ENERGY was read in this period */
#define RCNODE_AF_TEMP_OK   0x04u  /**< DIETEMP was read in this period */
#define RCNODE_AF_CHARGE_OF 0x08u  /**< DIAG_ALRT reported CHARGEOF since the last packet */
#define RCNODE_AF_ENERGY_OF 0x10u  /**< DIAG_ALRT reported ENERGYOF since the last packet */
#define RCNODE_AF_ONLINE    0x20u  /**< the INA228 is online */
/** @} */

/**
 * @brief The INA228's accumulators, RCNODE_T_PWR_ACC, 20 bytes, every 500ms.
 *
 * | Byte  | Field  |
 * |-------|--------|
 * | 0-5   | header |
 * | 6     | flags  |
 * | 7     | epoch  |
 * | 8-12  | charge |
 * | 13-17 | energy |
 * | 18-19 | temp   |
 *
 * The node never clears the accumulators.  The part clears them at its own
 * reset and at each set-up the node writes; epoch counts those set-ups, so a
 * change of epoch tells the panel the counts restarted from 0.  A register
 * not read in the period keeps its last value and has its _OK flag clear.
 */
typedef struct {
    rcnode_hdr_t hdr;     /**< t_node is the read's time */
    uint8_t      flags;   /**< RCNODE_AF_* */
    uint8_t      epoch;   /**< set-ups of the part since the node started, wraps at 256 */
    uint64_t     charge;  /**< CHARGE as read: 40 bits, two's complement */
    uint64_t     energy;  /**< ENERGY as read: 40 bits, unsigned */
    int16_t      temp;    /**< the die temperature, 0.01°C steps */
} rcnode_pwr_acc_t;

/** @brief RCNODE_T_PWR_RUN flags. @{ */
#define RCNODE_RF_CLIP      0x01u  /**< a window since the marker had a clip */
#define RCNODE_RF_READ_FAIL 0x02u  /**< a window since the marker had a failed read */
#define RCNODE_RF_EMPTY     0x04u  /**< a window since the marker had no sample */
/** @} */

/**
 * @brief The extremes since the last RUN marker, RCNODE_T_PWR_RUN, 18 bytes,
 * every 500ms.
 *
 * | Byte  | Field   |
 * |-------|---------|
 * | 0-5   | header  |
 * | 6     | tag     |
 * | 7     | flags   |
 * | 8-11  | i_max   |
 * | 12-13 | v_min   |
 * | 14-17 | windows |
 *
 * A radio gap loses no peak: the panel reads the run's highest current and
 * lowest voltage here.  Before the first RUN marker tag is 0 and the
 * extremes run from the node's start.
 */
typedef struct {
    rcnode_hdr_t hdr;      /**< t_node is the packet's time */
    uint8_t      tag;      /**< the tag of the last RUN write */
    uint8_t      flags;    /**< RCNODE_RF_* */
    int32_t      i_max;    /**< µA, the highest current; RCNODE_I_NONE without a value */
    uint16_t     v_min;    /**< 2mV steps, the lowest voltage; RCNODE_V_NONE without a value */
    uint32_t     windows;  /**< windows closed since the marker */
} rcnode_pwr_run_t;

/** @brief The INA228 board's voltage factor, 0.001 a step: the pack's
 *         voltage over the voltage at the part's VBUS pin. @{ */
#define RCNODE_FACTOR_ONE  1000u   /**< 1.000: VBUS is the pack's voltage, the default */
#define RCNODE_FACTOR_MIN  1000u   /**< the smallest factor taken */
#define RCNODE_FACTOR_MAX 10000u   /**< the largest: 10.000 */
#define RCNODE_FACTOR_NONE    0u   /**< RCNODE_OP_FRONT: a read only; RCNODE_T_PWR_FRONT: the node cannot read its own */
/** @} */

/** @brief Flags of RCNODE_OP_FRONT and RCNODE_T_PWR_FRONT. @{ */
#define RCNODE_FF_REVERSED 0x01u  /**< the board measures a discharge as a negative current: the node turns the sign */
#define RCNODE_FF_ALL      0x01u  /**< every flag a FRONT may carry */
/** @} */

/**
 * @brief The power node's voltage factor and current direction,
 * RCNODE_T_PWR_FRONT, 10 bytes.
 *
 * | Byte | Field          |
 * |------|----------------|
 * | 0-5  | header         |
 * | 6    | flags          |
 * | 7    | 0, not read    |
 * | 8-9  | factor         |
 *
 * A node sends it only after a central wrote RCNODE_OP_FRONT on the link, at
 * once and after each change, so a central built before it never receives
 * one.  Every other packet carries values the node has corrected already: the
 * central never applies the factor or the sign.
 */
typedef struct {
    rcnode_hdr_t hdr;     /**< seq: this packet's own count, as CONFIG's */
    uint8_t      flags;   /**< RCNODE_FF_* */
    uint16_t     factor;  /**< 0.001 steps, RCNODE_FACTOR_MIN to RCNODE_FACTOR_MAX; RCNODE_FACTOR_NONE not readable */
} rcnode_pwr_front_t;

/* -------------------------------------------------------- balance node */

/**
 * @brief RCNODE_T_BAL_REPORT flags.  Bits 0 to 12 are shared/vibe's
 * VIBE_F_* bit for bit (vibe_demod.h), so the node copies the demodulator's
 * flags unchanged; bit 15 is the node's own.  @{ */
#define RCNODE_BF_VALID        0x0001u  /**< a revolution counted: the magnitudes hold */
#define RCNODE_BF_INDEX_SEEN   0x0002u  /**< an index edge arrived in the report */
#define RCNODE_BF_INDEX_STEADY 0x0004u  /**< revolutions counted and none refused or lost */
#define RCNODE_BF_INDEX_LOST   0x0008u  /**< the longest revolution passed without an edge */
#define RCNODE_BF_NO_INDEX     0x0010u  /**< no-index mode: rpm from CONTROL, phase 0 */
#define RCNODE_BF_CLIPPED      0x0020u  /**< an ADC (analogue-to-digital converter) sample at an end of its range */
#define RCNODE_BF_DC_OK        0x0040u  /**< the vibration sensor's DC level is in range */
#define RCNODE_BF_BLADE_OK     0x0080u  /**< the blade-pass is below half the sample rate: mag_blade holds */
#define RCNODE_BF_QUALITY      0x0100u  /**< quality holds: 2 revolutions or more behind it */
#define RCNODE_BF_EDGE_DROPPED 0x0200u  /**< an index edge out of order or past a full queue */
#define RCNODE_BF_RPM_RANGE    0x0400u  /**< no-index mode: the rpm written gives a revolution out of range */
#define RCNODE_BF_RESTARTED    0x0800u  /**< the mode or the blade count changed in the report */
#define RCNODE_BF_AMBIG        0x1000u  /**< no rpm written and two peaks are each other's harmonic: no frequency; the rpm is needed */
#define RCNODE_BF_COUNTS       0x8000u  /**< magnitudes in ADC counts, not mg (a piezo) */
/** @} */

/**
 * @brief One balance report, RCNODE_T_BAL_REPORT, 24 bytes, every 250ms.
 *
 * | Byte  | Field     |
 * |-------|-----------|
 * | 0-5   | header    |
 * | 6-7   | flags     |
 * | 8     | quality   |
 * | 9     | revs      |
 * | 10-11 | rpm       |
 * | 12-13 | spread_pm |
 * | 14-15 | mag_1x    |
 * | 16-17 | phase_1x  |
 * | 18-19 | mag_2x    |
 * | 20-21 | mag_blade |
 * | 22-23 | rms       |
 *
 * The magnitudes are the means over the report's revolutions.  Quality is
 * the coherence |mean vector| / mean |vector| of the 1x component.  Only the
 * 1x component carries a phase: the balance methods use the 1x phase alone,
 * and the 2x and blade-pass phases would take the packet to 28 bytes.  The
 * sensor's DC level travels as RCNODE_BF_DC_OK only.
 */
typedef struct {
    rcnode_hdr_t hdr;        /**< t_node is the report's end */
    uint16_t     flags;      /**< RCNODE_BF_* */
    uint8_t      quality;    /**< %, 0 to 100; holds with RCNODE_BF_QUALITY */
    uint8_t      revs;       /**< revolutions (no-index mode: units) counted, saturates at 255 */
    uint16_t     rpm;        /**< 1rpm steps */
    uint16_t     spread_pm;  /**< (longest - shortest period) / mean period, 0.1% steps */
    uint16_t     mag_1x;     /**< the 1x component, the imbalance: mg, or ADC counts with RCNODE_BF_COUNTS */
    uint16_t     phase_1x;   /**< 0.1° steps from the index edge, against the direction of rotation (shared/vibe's sense), 0 to 3599 */
    uint16_t     mag_2x;     /**< the 2x component, misalignment: as mag_1x */
    uint16_t     mag_blade;  /**< the blade-pass component: as mag_1x */
    uint16_t     rms;        /**< mg, the broadband rms (root mean square) after the DC is removed */
} rcnode_bal_report_t;

/* --------------------------------------------------- status and info */

/** @brief RCNODE_T_STATUS flags: bits 0 to 7 of the packet's flags field.
 *         Bits 8 to 15 are no flags, they hold rcnode_status_t.fw_rc. @{ */
#define RCNODE_ST_BAT_LOW   0x0001u  /**< the battery reads under RCNODE_BAT_LOW_MV */
#define RCNODE_ST_BAT_NONE  0x0002u  /**< no battery reading: the divider reads under 1.0V */
#define RCNODE_ST_SENSOR    0x0004u  /**< the role's sensor is online */
#define RCNODE_ST_PACK      0x0008u  /**< power: a pack is on the XT60 */
#define RCNODE_ST_STAY      0x0010u  /**< the console holds the node awake */
#define RCNODE_ST_SUBSCRIBED 0x0020u /**< STREAM notifications are on */
#define RCNODE_ST_BAT_ERR   0x0040u  /**< the battery read failed: vbat 0, the low-battery switch-off holds its count */
#define RCNODE_ST_UNBIND    0x0080u  /**< the node's PWR key was held 10s: the central forgets the node; the node ends the link 300ms after this STATUS */
#define RCNODE_ST_MASK      0x00FFu  /**< the bits that are flags */
/** @} */

/** @brief The sensor's state in RCNODE_T_STATUS. */
typedef enum {
    RCNODE_SENSOR_NONE = 0,   /**< no sensor in this role yet */
    RCNODE_SENSOR_UNPROBED,   /**< set up, not probed yet; from a power node as well while its shunt or its address setting cannot be read, or while a held I2C line stops the search */
    RCNODE_SENSOR_ABSENT,     /**< nothing answers */
    RCNODE_SENSOR_WRONG_ID,   /**< another part answers */
    RCNODE_SENSOR_REFUSED,    /**< the set-up did not read back */
    RCNODE_SENSOR_ONLINE,     /**< in use */
    RCNODE_SENSOR_OFFLINE,    /**< was online; reads fail */
    RCNODE_SENSOR_COUNT       /**< the number of states */
} rcnode_sensor_t;

/**
 * @brief The node's status, RCNODE_T_STATUS, 20 bytes, on STATUS: read, and
 * notified every 1000ms.
 *
 * | Byte  | Field   |
 * |-------|---------|
 * | 0-5   | header  |
 * | 6     | flags   |
 * | 7     | fw_rc   |
 * | 8-9   | vbat    |
 * | 10-12 | fw      |
 * | 13    | sensor  |
 * | 14-15 | errors  |
 * | 16-17 | resets  |
 * | 18-19 | dropped |
 *
 * Bytes 6 and 7 are one little-endian 16-bit flags field to a central built
 * before fw_rc, which reads single bits of 0 to 7 and leaves the others.
 */
typedef struct {
    rcnode_hdr_t hdr;      /**< seq counts STATUS packets */
    uint16_t     flags;    /**< RCNODE_ST_*, within RCNODE_ST_MASK */
    uint16_t     vbat;     /**< the cell, mV; 0 with RCNODE_ST_BAT_NONE */
    uint8_t      fw[3];    /**< firmware MAJOR, MINOR, PATCH */
    uint8_t      sensor;   /**< rcnode_sensor_t */
    uint16_t     errors;   /**< failed sensor bus transactions, wraps at 65536 */
    uint16_t     resets;   /**< the sensor found reset or lost and set up again, wraps */
    uint16_t     dropped;  /**< STREAM packets not sent: queue full or no buffer, wraps */
    uint8_t      fw_rc;    /**< firmware N of MAJOR.MINOR.PATCH-rcN; 0 for a final release and from a node built before this field */
} rcnode_status_t;

/** @brief Boards. @{ */
#define RCNODE_BOARD_C6_ZERO 1u  /**< Waveshare ESP32-C6-Zero */
#define RCNODE_BOARD_ES3C28P 2u  /**< 2.8" ESP32-S3 display board, LCDWIKI ES3C28P */
#define RCNODE_BOARD_WS185   3u  /**< Waveshare ESP32-S3-Touch-LCD-1.85, 360 x 360 round */
#define RCNODE_BOARD_C6147   4u  /**< reserved: the discontinued Waveshare
                                      ESP32-C6-Touch-LCD-1.47; nodes in use
                                      send it, no other board takes the
                                      number */
#define RCNODE_BOARD_WS169   5u  /**< Waveshare ESP32-S3-Touch-LCD-1.69 */
/** @} */

/**
 * @brief What the node is, RCNODE_T_INFO, 20 bytes, on INFO: read.
 *
 * | Byte  | Field     |
 * |-------|-----------|
 * | 0-5   | header    |
 * | 6     | proto     |
 * | 7     | role      |
 * | 8     | board     |
 * | 9     | addr_type |
 * | 10-15 | addr      |
 * | 16-19 | the role's part: power i228_addr, adcrange, shunt_uohm (2) |
 *
 * The power node's part names the INA228's set-up, so the panel turns the
 * raw accumulators into charge and energy with the same calibration: the
 * address the node found the part at, 0x40 to 0x4F, or 0 before one is
 * found; ADCRANGE (rcnode_adcrange() of the shunt: 1 for 50 to 81µΩ, 0
 * above; a node built before it sends 1 for every shunt); the shunt in
 * force.  The windows carry µA the node scaled at that range, so only
 * CHARGE, ENERGY and the clip bound need it.  A central built before the
 * rule takes ADCRANGE 0 and 1 alike.  A balance node sends 0 in those 4
 * bytes.
 */
typedef struct {
    rcnode_hdr_t hdr;         /**< seq counts INFO reads */
    uint8_t      proto;       /**< RCNODE_PROTO */
    uint8_t      role;        /**< RCNODE_ROLE_* */
    uint8_t      board;       /**< RCNODE_BOARD_* */
    uint8_t      addr_type;   /**< 0 public, 1 random */
    uint8_t      addr[6];     /**< least significant byte first */
    uint8_t      i228_addr;   /**< power: the INA228's 7-bit address, 0 none found */
    uint8_t      adcrange;    /**< power: CONFIG.ADCRANGE, 0 or 1 */
    uint16_t     shunt_uohm;  /**< power: the shunt, µΩ */
} rcnode_info_t;

/* ------------------------------------------------------------- control */

/** @brief Control operations, byte 0 of a CONTROL write. @{ */
#define RCNODE_OP_RUN    0x01u  /**< 2 bytes: op, tag 1 to 255; the run extremes restart */
#define RCNODE_OP_SLEEP  0x02u  /**< 1 byte: sleep now, wake on the 10s timer */
#define RCNODE_OP_OFF    0x03u  /**< 1 byte: off until the RESET key or a power cycle */
#define RCNODE_OP_BLADES 0x04u  /**< 2 bytes: op, count; balance only */
#define RCNODE_OP_RPM    0x05u  /**< 3 bytes: op, rpm (16 bits); balance only, 0 = index mode */
#define RCNODE_OP_LANG   0x06u  /**< 2 bytes: op, RCNODE_LANG_*; power only: the language of a display node's texts */
#define RCNODE_OP_SHUNT  0x07u  /**< 3 bytes: op, the INA228's shunt in µΩ (16 bits); power only; also the value both ends agree on */
#define RCNODE_OP_CONFIG 0x08u  /**< 1 byte: RCNODE_T_CONFIG on STREAM now and after each change on this link */
#define RCNODE_OP_NAME   0x09u  /**< 17 bytes: op, the name in 16 bytes, NUL padded (rcnode_uname_ok()) */
#define RCNODE_OP_I228   0x0Au  /**< 2 bytes: op, RCNODE_I228_AUTO or a fixed address 0x40 to 0x4F; power only */
#define RCNODE_OP_RANGE  0x0Bu  /**< 2 bytes: op, RCNODE_RANGE_*; power only: the INA228's range choice */
#define RCNODE_OP_ROLE   0x0Cu  /**< 2 bytes: op, RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE or RCNODE_ROLE_ANGLE: the node's role, kept; the node restarts in it (power, balance and angle nodes) */
#define RCNODE_OP_ZERO   0x0Du  /**< 1 byte: the node's screen reads 0 at the angle of the write; angle only; the angles on the link stay as measured */
#define RCNODE_OP_AXIS   0x0Fu  /**< 2 bytes: op, RCNODE_AXIS_X or RCNODE_AXIS_Y; angle only: NODE AXIS, kept */
#define RCNODE_OP_ARC    0x10u  /**< 2 bytes: op, ARC SCALE in ° (10, 20, 30, 45, 60 or 90, rcnode_arc_ok()); angle only, kept */
#define RCNODE_OP_OWNLEN 0x11u  /**< 3 bytes: op, the node's own LENGTH in mm (16 bits), 0 or RCNODE_LEN_MIN_MM to RCNODE_LEN_MAX_MM; angle only, kept */
#define RCNODE_OP_CAL    0x12u  /**< 3 bytes: op, RCNODE_CAL_*, the face (0 to 5) for RCNODE_CAL_FACE, else 0; angle only: the remote CALIBRATE */
#define RCNODE_OP_SRV_KA   0x13u  /**< 2 bytes: op, RCNODE_KA_* flags; servo only: the panel's keep-alive */
#define RCNODE_OP_SRV_STOP 0x14u  /**< 1 byte: STOP; servo only: latched, every output off */
#define RCNODE_OP_SRV_ARM  0x15u  /**< 3 bytes: op, the IOmcu's ARM value (16 bits, not 0); servo only: a request the node's own 2s hold confirms, or, from a bonded central while APP MODE is on, an ARM taken at once */
#define RCNODE_OP_SRV_SAFE 0x16u  /**< 1 byte: SAFE (ARM 0); servo only */
#define RCNODE_OP_SRV_PWREP 0x17u /**< 1 byte: RCNODE_T_SRV_PW on STREAM every 100ms on this link from now on; servo only */
#define RCNODE_OP_SRV_POWER 0x18u /**< 4 bytes: op, 1 ON or 0 OFF, the target (16 bits, RCNODE_SPT_RAIL or one port's bit); servo only: an ON is judged as the node's own screen's ON */
#define RCNODE_OP_SRV_WINREP 0x19u /**< 2 bytes: op, the period in steps of RCNODE_SRV_WIN_MS (0 stops, 1 or 2); servo only: RCNODE_T_SRV_WIN and RCNODE_T_SRV_PASS on this link */
#define RCNODE_OP_SRV_KAT   0x1Au /**< 4 bytes: op, RCNODE_KA_* flags, the central's ms clock (16 bits); servo only: RCNODE_OP_SRV_KA whose clock RCNODE_T_SRV_WIN echoes */
#define RCNODE_OP_SRV_SETMV 0x1Bu /**< 4 bytes: op, RCNODE_SMV_* flags, the rail's set point in mV (16 bits, RCNODE_SMV_MIN to RCNODE_SMV_MAX); servo only */
#define RCNODE_OP_SRV_SOURCE 0x1Cu /**< 4 bytes: op, RCNODE_SSRC_*, the channels (16 bits, bit k channel k, within RCNODE_SPT_PORTS, not 0); servo only */
#define RCNODE_OP_SRV_PEAKS 0x1Du /**< 2 bytes: op, RCNODE_SPK_* (not 0); servo only: the node's peaks, the IOmcu's PASS_STAT counts */
#define RCNODE_OP_SRV_CMD   0x1Eu /**< 19 bytes: op, 9 commands (16 bits each, 0 to RCNODE_CMD_MAX or RCNODE_CMD_NONE); servo only: BENCH channels' commands */
#define RCNODE_OP_SRV_TUN   0x1Fu /**< 6 + 13n bytes, n 1 to 18: op, RCNODE_KA_* flags, the central's ms clock (16 bits), tag, n, n link frames; servo only: the page tunnel, also a KEEPALIVE (rcnode_tun.h); not an rcnode_ctl_t */
#define RCNODE_OP_SRV_THR   0x20u /**< 6 bytes: op, seq, THROTTLE 0 to RCNODE_THR_MAX (16 bits), the channels it drives (16 bits, within RCNODE_SPT_PORTS, not 0); servo only: CONTROL THROTTLE, written while younger than 150ms (rcnode_sub.h) */
#define RCNODE_OP_SRV_SUB   0x21u /**< 6 bytes: op, slot 0 to 3, page, offset, count 1 to 32, period in steps of 50ms (1 to 20; 0 ends the slot); servo only: RCNODE_T_SRV_PAGE on this link (rcnode_sub.h) */
#define RCNODE_OP_SRV_STALL 0x22u /**< 6 bytes: op, the channels (16 bits, within RCNODE_SPT_PORTS; 0 ends the rule), the threshold in mA (16 bits, 1 to RCNODE_STALL_MA_MAX), the windows in a row (1 to RCNODE_STALL_WINS_MAX); servo only: the node's stall stop (rcnode_sub.h) */
#define RCNODE_OP_SRV_ACCEPT 0x23u /**< 1 byte: servo only: accepts the link and ends a latch, and arms nothing; at once on a link with RCNODE_SF_RUN_FREE, else by the 2s hold on the node's ACCEPT card */
/** @brief The ATT (attribute protocol) application error a servo node
 *         answers a CONTROL write with that needs a bonded link, or that
 *         needs APP MODE on an unbonded one (firmware/node/main/
 *         node_srv_bond.h).  Not 0x05 (insufficient authentication): on
 *         0x05 Android starts pairing by itself. */
#define RCNODE_ATT_BOND 0x80u
/** @brief A central's host reads this disconnect reason from a servo node
 *         whose link another central has: NimBLE's 0x200 and the HCI reason
 *         0x14.  It names nobody. */
#define RCNODE_DISC_TAKEN 0x214u
#define RCNODE_OP_SRV_RUN   0x24u /**< 4 bytes: op, RCNODE_RUN_*, then 16 bits: the IOmcu's ARM value (not 0) to begin, the run's number of its SRV_GRANT (not 0) to begin under it, 0 to end (RCNODE_RUN_END, _NEXT); servo only: a run's ARM. Without a grant the node's card asks, and its 2s hold grants the run's later ARMs of the same central and roles (node_srv_grant.h) */
#define RCNODE_OP_SRV_GRANT 0x26u /**< 18 bytes: op, the run's number (16 bits, not 0), the port 1 to RCNODE_SRV_CH, the ARM value (16 bits, not 0), RCNODE_GRANT_MVS set points in mV (16 bits each, RCNODE_SMV_MIN to RCNODE_SMV_MAX, the unused ones 0 and last); servo only, on a link with RCNODE_SF_RUN_FREE: the 2s hold on the panel for one run of one port; again with the same bytes while the run stands (node_srv_grant.h) */
#define RCNODE_OP_SRV_WHO   0x27u /**< 17 bytes: op, the panel's name, RCNODE_UNAME_MAX characters of 0x21 to 0x7E, 0 past the last, one or more; servo only, on a link with RCNODE_SF_RUN_FREE: the node shows it while the link stands */
#define RCNODE_OP_FRONT  0x28u  /**< 4 bytes: op, RCNODE_FF_* flags, the voltage factor in 0.001 steps (16 bits), RCNODE_FACTOR_MIN to RCNODE_FACTOR_MAX, or RCNODE_FACTOR_NONE with flags 0 to read only; power only, kept: RCNODE_T_PWR_FRONT on this link now and after each change */
#define RCNODE_OP_SRV_TRIP  0x25u /**< 4 bytes: op, the port (0 to 8, or RCNODE_TRIP_REPORT), its critical limit in mA (16 bits, 0 the default or RCNODE_TRIP_MA_MIN to RCNODE_TRIP_MA_MAX; 0 with RCNODE_TRIP_REPORT); servo only: board 4's POWER CRIT_MA of that port, the INA3221 limit whose alert cuts the rail in hardware, and RCNODE_T_SRV_LIM on this link from now on */
#define RCNODE_OP_LENGTH 0x0Eu  /**< 3 bytes: op, the panel's LENGTH in mm (16 bits), 0 or RCNODE_LEN_MIN_MM to RCNODE_LEN_MAX_MM; angle only: the node shows the trailing edge's travel with it while linked, 0 gives it its own LENGTH back, and RCNODE_T_CONFIG carries LENGTH on this link from then on */
/** @} */

/** @brief RCNODE_OP_SRV_RUN's byte 1; every other value is refused. @{ */
#define RCNODE_RUN_END     0u /**< the run is over */
#define RCNODE_RUN_BEGIN   1u /**< an ARM of the run, by the node's card */
#define RCNODE_RUN_GRANTED 2u /**< an ARM of the run RCNODE_OP_SRV_GRANT names: never a card */
#define RCNODE_RUN_NEXT    3u /**< the run is over and a port of the same row follows, under a grant of its own; only on a link with RCNODE_SF_RUN_FREE */
/** @} */

/** @brief RCNODE_OP_SRV_GRANT's set points: TEST's 4 steps, the brown-out
 *         walk's start and the configuration's own supply. */
#define RCNODE_GRANT_MVS 6u

/** @brief RCNODE_OP_SRV_KA's flags; every other bit is refused. @{ */
#define RCNODE_KA_STOP 0x01u  /**< the panel stands stopped: the node latches STOP */
#define RCNODE_KA_ALL  0x01u  /**< the defined bits */
/** @} */

/** @brief The servo node's channels, S1 to S9. */
#define RCNODE_SRV_CH 9u

/** @brief RCNODE_OP_SRV_WINREP's longest period, steps of RCNODE_SRV_WIN_MS. */
#define RCNODE_WIN_STEPS_MAX 2u

/** @brief RCNODE_OP_SRV_TRIP: the report-only channel and the range. @{ */
#define RCNODE_TRIP_REPORT  0xFFu    /**< no write: RCNODE_T_SRV_LIM on this link only */
#define RCNODE_TRIP_MA_MIN  100u     /**< the lowest critical limit, mA: POWER's LINK_PW_CRIT_MIN */
#define RCNODE_TRIP_MA_MAX  4000u    /**< the highest and the default, mA: POWER's LINK_PW_CRIT_MAX */
/** @} */

/** @brief RCNODE_OP_SRV_SETMV: the flags and the range. @{ */
#define RCNODE_SMV_HOLD 0x01u   /**< the central's 2s hold came first: a raise while the rail is on is taken */
#define RCNODE_SMV_ALL  0x01u   /**< the defined bits */
#define RCNODE_SMV_MIN   800u   /**< the lowest set point, mV (board 4's RAIL_MV) */
#define RCNODE_SMV_MAX  8400u   /**< the highest, mV */
/** @} */

/** @brief RCNODE_OP_SRV_SOURCE's values and RCNODE_T_SRV_WIN's src: the
 *         IOmcu's PASS SOURCE. @{ */
#define RCNODE_SSRC_OFF   0u  /**< the output driven low */
#define RCNODE_SSRC_PASS  1u  /**< PASS-THROUGH: the receiver's pulse */
#define RCNODE_SSRC_BENCH 2u  /**< BENCH: the bank's output */
/** @} */

/** @brief RCNODE_OP_SRV_PEAKS's bits. @{ */
#define RCNODE_SPK_PEAKS  0x01u  /**< the node's peaks (its own screen's) */
#define RCNODE_SPK_COUNTS 0x02u  /**< the IOmcu's PASS_STAT: MISSED, FRAMES, GLITCHES */
#define RCNODE_SPK_ALL    0x03u  /**< the defined bits */
/** @} */

/** @brief RCNODE_OP_SRV_CMD's values. @{ */
#define RCNODE_CMD_MAX  1000u    /**< the highest command: the channel's whole travel */
#define RCNODE_CMD_NONE 0xFFFFu  /**< no command for the channel: it is not written */
/** @} */

/** @brief RCNODE_OP_SRV_POWER's target and RCNODE_T_SRV_PW's what. @{ */
#define RCNODE_SPT_RAIL  0x8000u  /**< the servo rail: RAIL on POWER */
#define RCNODE_SPT_PORTS 0x01FFu  /**< bit k: port k (S<k+1>), 0 to 8 */
/** @} */

/** @brief RCNODE_OP_AXIS's values: the hinge along the board's X or Y.
 *  @{ */
#define RCNODE_AXIS_X 0u  /**< X */
#define RCNODE_AXIS_Y 1u  /**< Y */
/** @} */

/** @brief RCNODE_OP_CAL's commands, byte 1. @{ */
#define RCNODE_CAL_STATUS 0u  /**< RCNODE_T_ANG_SET now; changes nothing */
#define RCNODE_CAL_START  1u  /**< a new session: every face forgotten */
#define RCNODE_CAL_FACE   2u  /**< gather face byte 2 (RCNODE_FACE_*) */
#define RCNODE_CAL_SOLVE  3u  /**< solve the 6 faces; kept in NVS when accepted */
#define RCNODE_CAL_CANCEL 4u  /**< end the session; the calibration before stays */
/** @} */

/** @brief The calibration's faces, RCNODE_CAL_FACE's byte 2 and the order
 *         of RCNODE_T_ANG_SET's dg: the node frame's axis that points up.
 *  @{ */
#define RCNODE_FACE_XP 0u  /**< +X up: USB-C down */
#define RCNODE_FACE_XN 1u  /**< -X up: USB-C up */
#define RCNODE_FACE_YP 2u  /**< +Y up */
#define RCNODE_FACE_YN 3u  /**< -Y up */
#define RCNODE_FACE_ZP 4u  /**< +Z up: screen down */
#define RCNODE_FACE_ZN 5u  /**< -Z up: screen up */
#define RCNODE_FACES   6u  /**< the count */
/** @} */

/** @brief RCNODE_OP_LANG's values: the panel's language. @{ */
#define RCNODE_LANG_EN 0u  /**< English */
#define RCNODE_LANG_DE 1u  /**< German */
/** @} */

/** @brief Limits of the control values. @{ */
#define RCNODE_BLADES_MIN  1u  /**< the fewest blades */
#define RCNODE_BLADES_MAX 12u  /**< the most blades: shared/vibe's VIBE_BLADES_MAX */
#define RCNODE_RPM_MAX  60000u  /**< the highest rpm; the ADXL335 at 4.7nF passes 1,060Hz, 63,600rpm */
#define RCNODE_SHUNT_MIN_UOHM    50u  /**< the smallest shunt: 819.2A full scale at ADCRANGE 1 */
#define RCNODE_SHUNT_MAX_UOHM 10000u  /**< the largest shunt: 16.384A full scale at ADCRANGE 0 */
#define RCNODE_SHUNT_DEF_UOHM   200u  /**< the MATEK I2C-INA-BM's shunt, the power node's default */
/** @} */

/**
 * @brief The power node's INA228 range (rcnode_adcrange()).  The shunt
 *        ADC's full scales, INA228 datasheet SBOSA20 Table 7-9: ±40.96mV at
 *        ADCRANGE 1 (78.125nV a step), ±163.84mV at ADCRANGE 0 (312.5nV a
 *        step).  @{ */
#define RCNODE_FS_NARROW_NV  40960000u  /**< ADCRANGE 1's full scale, nV */
#define RCNODE_FS_WIDE_NV   163840000u  /**< ADCRANGE 0's full scale, nV */
#define RCNODE_FS_WANT_MA      500000u  /**< the full scale the node wants, mA: 500A */
#define RCNODE_FS_MAX_MA      2000000u  /**< the largest full scale taken, mA: INA228_FS_MA_LIMIT */
/** @} */

/** @brief The range choice, RCNODE_OP_RANGE and RCNODE_T_CONFIG's flags
 *         (rcnode_adcrange_for()). @{ */
#define RCNODE_RANGE_AUTO   0u  /**< rcnode_adcrange() of the shunt, the default */
#define RCNODE_RANGE_FINE   1u  /**< ADCRANGE 1, ±40.96mV */
#define RCNODE_RANGE_COARSE 2u  /**< ADCRANGE 0, ±163.84mV, where its full scale is RCNODE_FS_MAX_MA or less */
/** @} */

/** @brief The node's own name and the INA228's address setting. @{ */
#define RCNODE_UNAME_MAX  16u   /**< the longest name, characters */
#define RCNODE_I228_AUTO   0u   /**< RCNODE_OP_I228: the search of 0x40 to 0x4F */
#define RCNODE_I228_MIN 0x40u   /**< the lowest fixed address */
#define RCNODE_I228_MAX 0x4Fu   /**< the highest fixed address */
#define RCNODE_AGE_NONE 0xFFFFu /**< RCNODE_T_CONFIG's shunt_age_s: no change on the node since its start */
/** @} */

/** @brief LENGTH, the control surface's length from the hinge line to the
 *         trailing edge (RCNODE_OP_LENGTH, RCNODE_T_CONFIG). @{ */
#define RCNODE_LEN_NONE     0u  /**< no LENGTH: the node shows no travel in mm */
#define RCNODE_LEN_MIN_MM  10u  /**< the shortest surface taken */
#define RCNODE_LEN_MAX_MM 500u  /**< the longest surface taken */
/** @} */

/** @brief The longest control write, bytes: RCNODE_OP_SRV_CMD. */
#define RCNODE_CTL_MAX 19u

/** @brief A control write. */
typedef struct {
    uint8_t  op;      /**< RCNODE_OP_* */
    uint8_t  tag;     /**< RCNODE_OP_RUN: the tag, 1 to 255; 0 means no RUN yet and is refused */
    uint8_t  blades;  /**< RCNODE_OP_BLADES: the count */
    uint16_t rpm;     /**< RCNODE_OP_RPM: the rotation rate, 0 for index mode */
    uint8_t  lang;    /**< RCNODE_OP_LANG: RCNODE_LANG_* */
    uint16_t shunt_uohm; /**< RCNODE_OP_SHUNT: the shunt, µΩ, RCNODE_SHUNT_MIN_UOHM to RCNODE_SHUNT_MAX_UOHM */
    char     name[RCNODE_UNAME_MAX + 1u]; /**< RCNODE_OP_NAME: the name, NUL-terminated, "" for none; RCNODE_OP_SRV_WHO: the panel's, not "" */
    uint8_t  i228;    /**< RCNODE_OP_I228: RCNODE_I228_AUTO or RCNODE_I228_MIN to RCNODE_I228_MAX */
    uint8_t  range;   /**< RCNODE_OP_RANGE: RCNODE_RANGE_* */
    uint8_t  front_flags; /**< RCNODE_OP_FRONT: RCNODE_FF_*; 0 with RCNODE_FACTOR_NONE */
    uint16_t factor;  /**< RCNODE_OP_FRONT: the voltage factor, 0.001 steps, or RCNODE_FACTOR_NONE */
    uint8_t  role;    /**< RCNODE_OP_ROLE: RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE or RCNODE_ROLE_ANGLE */
    uint8_t  ka;      /**< RCNODE_OP_SRV_KA: RCNODE_KA_* */
    uint16_t arm;     /**< RCNODE_OP_SRV_ARM: the ARM value, not 0; RCNODE_OP_SRV_RUN and _GRANT: not 0, but 0 with RCNODE_RUN_END, _NEXT and _GRANTED */
    uint8_t  run_on;  /**< RCNODE_OP_SRV_RUN: RCNODE_RUN_* */
    uint16_t run;     /**< RCNODE_OP_SRV_GRANT, and RCNODE_OP_SRV_RUN with RCNODE_RUN_GRANTED: the run's number, not 0 */
    uint8_t  run_port; /**< RCNODE_OP_SRV_GRANT: 1 to RCNODE_SRV_CH */
    uint16_t run_mv[RCNODE_GRANT_MVS]; /**< RCNODE_OP_SRV_GRANT: the set points, 0 past the last */
    uint8_t  pw_on;   /**< RCNODE_OP_SRV_POWER: 1 ON, 0 OFF */
    uint16_t pw_what; /**< RCNODE_OP_SRV_POWER: RCNODE_SPT_RAIL, or exactly one bit of RCNODE_SPT_PORTS */
    uint8_t  win;     /**< RCNODE_OP_SRV_WINREP: 0 to RCNODE_WIN_STEPS_MAX */
    uint16_t ka_ms;   /**< RCNODE_OP_SRV_KAT: the central's clock, ms, low 16 bits; its flags are ka */
    uint8_t  mv_flags; /**< RCNODE_OP_SRV_SETMV: RCNODE_SMV_* */
    uint16_t mv;      /**< RCNODE_OP_SRV_SETMV: RCNODE_SMV_MIN to RCNODE_SMV_MAX */
    uint8_t  src;     /**< RCNODE_OP_SRV_SOURCE: RCNODE_SSRC_* */
    uint16_t src_mask; /**< RCNODE_OP_SRV_SOURCE: bit k channel k, within RCNODE_SPT_PORTS, not 0 */
    uint8_t  peaks;   /**< RCNODE_OP_SRV_PEAKS: RCNODE_SPK_*, not 0 */
    uint16_t cmd[RCNODE_SRV_CH]; /**< RCNODE_OP_SRV_CMD: 0 to RCNODE_CMD_MAX, or RCNODE_CMD_NONE */
    uint8_t  trip_ch; /**< RCNODE_OP_SRV_TRIP: the port, 0 to RCNODE_SRV_CH - 1, or RCNODE_TRIP_REPORT */
    uint16_t trip_ma; /**< RCNODE_OP_SRV_TRIP: 0 the default, or RCNODE_TRIP_MA_MIN to RCNODE_TRIP_MA_MAX; 0 with RCNODE_TRIP_REPORT */
    uint8_t  thr_seq; /**< RCNODE_OP_SRV_THR: the central's count, wrapping */
    uint16_t thr;     /**< RCNODE_OP_SRV_THR: 0 to RCNODE_THR_MAX */
    uint16_t thr_mask; /**< RCNODE_OP_SRV_THR: bit k channel k, within RCNODE_SPT_PORTS, not 0 */
    uint8_t  sub_slot; /**< RCNODE_OP_SRV_SUB: 0 to RCNODE_SUB_SLOTS - 1 */
    uint8_t  sub_page; /**< RCNODE_OP_SRV_SUB: the IOmcu's page */
    uint8_t  sub_off;  /**< RCNODE_OP_SRV_SUB: the first register */
    uint8_t  sub_count; /**< RCNODE_OP_SRV_SUB: 1 to RCNODE_SUB_COUNT_MAX; offset + count RCNODE_SUB_COUNT_MAX at most */
    uint8_t  sub_period; /**< RCNODE_OP_SRV_SUB: steps of RCNODE_SUB_STEP_MS, 1 to RCNODE_SUB_PERIOD_MAX; 0 ends the slot */
    uint16_t stall_mask; /**< RCNODE_OP_SRV_STALL: bit k channel k, within RCNODE_SPT_PORTS; 0 ends the rule */
    uint16_t stall_ma;   /**< RCNODE_OP_SRV_STALL: the threshold, mA, 1 to RCNODE_STALL_MA_MAX */
    uint8_t  stall_wins; /**< RCNODE_OP_SRV_STALL: windows in a row, 1 to RCNODE_STALL_WINS_MAX */
    uint16_t len_mm;  /**< RCNODE_OP_LENGTH and RCNODE_OP_OWNLEN: LENGTH, mm (rcnode_len_ok()) */
    uint8_t  axis;    /**< RCNODE_OP_AXIS: RCNODE_AXIS_* */
    uint8_t  arc_deg; /**< RCNODE_OP_ARC: ARC SCALE, ° (rcnode_arc_ok()) */
    uint8_t  cal_cmd; /**< RCNODE_OP_CAL: RCNODE_CAL_* */
    uint8_t  cal_face;/**< RCNODE_OP_CAL with RCNODE_CAL_FACE: RCNODE_FACE_*; else 0 */
} rcnode_ctl_t;

/** @brief RCNODE_T_CONFIG flags. @{ */
#define RCNODE_CF_SHUNT 0x01u  /**< the role keeps a shunt and an INA228 address: the power role */
#define RCNODE_CF_RANGE 0x02u  /**< the node keeps a range choice and takes RCNODE_OP_RANGE */
#define RCNODE_CF_RANGE_SHIFT 2u     /**< the choice, RCNODE_RANGE_*, in bits 2-3 */
#define RCNODE_CF_RANGE_MASK  0x0Cu  /**< bits 2-3 */
#define RCNODE_CF_KIND_SHIFT  4u     /**< the image's update kind (BLEOTA_KIND_*), bits 4-7; 0 from a node built before */
#define RCNODE_CF_KIND_MASK   0xF0u  /**< bits 4-7 */
/** @} */

/**
 * @brief The node's own settings, RCNODE_T_CONFIG, 30 bytes, on STREAM.
 *
 * | Byte  | Field        |
 * |-------|--------------|
 * | 0-5   | header       |
 * | 6     | flags        |
 * | 7     | i228_set     |
 * | 8-9   | shunt_uohm   |
 * | 10-11 | shunt_agreed |
 * | 12-13 | shunt_age_s  |
 * | 14-29 | name         |
 * | 30-31 | len_mm (only in the 32-byte form) |
 *
 * A node sends it only after a central wrote RCNODE_OP_CONFIG on the link,
 * at once and after each change of a value in it, so a central built
 * before it never sees one.  shunt_agreed is the shunt both ends last
 * agreed on: the value of the last SHUNT write, or the stored shunt before
 * any.  shunt_age_s is the time since the node's own SETUP changed the
 * shunt, in s, RCNODE_AGE_NONE when it did not since the node started
 * (rcnode_shunt_sync()).  The name is NUL padded; all 16 bytes may be
 * characters.  Without RCNODE_CF_SHUNT, i228_set and the three shunt fields
 * are 0.  A power node that keeps a range choice sets RCNODE_CF_RANGE and
 * the choice in flag bits 2-3 (rcnode_cfg_range()); a central built before
 * keeps these bits and reads nothing from them, and a node built before
 * sends them 0.
 *
 * LENGTH: an angle node sends the 32-byte form, RCNODE_CONFIG_LEN2, with
 * its own LENGTH setting in bytes 30-31, once the central wrote
 * RCNODE_OP_LENGTH on the link; before that, and on every other node, the
 * packet keeps its 30 bytes.  A central built before LENGTH never writes
 * it and so never receives the longer form, which its length check would
 * refuse.  A node built before LENGTH refuses the write by its operation
 * and keeps sending 30 bytes: has_len is false then.
 */
typedef struct {
    rcnode_hdr_t hdr;            /**< seq: the STREAM's */
    uint8_t      flags;          /**< RCNODE_CF_* */
    uint8_t      i228_set;       /**< RCNODE_I228_AUTO or a fixed address */
    uint16_t     shunt_uohm;     /**< the shunt in force, µΩ; 0, as shunt_agreed, when the node cannot read it */
    uint16_t     shunt_agreed;   /**< the shunt both ends last agreed on, µΩ */
    uint16_t     shunt_age_s;    /**< s since the node's own change, RCNODE_AGE_NONE none */
    char         name[RCNODE_UNAME_MAX + 1u]; /**< NUL-terminated, "" none */
    bool         has_len;        /**< the 32-byte form: len_mm holds */
    uint16_t     len_mm;         /**< angle: the node's own LENGTH, mm, RCNODE_LEN_NONE none */
} rcnode_config_t;

/* --------------------------------------------------------------- angle */

/** @brief RCNODE_T_ANG flags. @{ */
#define RCNODE_ANF_NO_YAW  0x0001u  /**< no angle about Z: gravity does not change with it (always set) */
#define RCNODE_ANF_UNCAL   0x0002u  /**< the accelerometer has no calibration: offset up to 100mg, scale up to 6% */
#define RCNODE_ANF_STEEP_X 0x0004u  /**< qx under 0.50g: the angle about X is refused */
#define RCNODE_ANF_STEEP_Y 0x0008u  /**< qy under 0.50g: the angle about Y is refused */
#define RCNODE_ANF_CLIP    0x0010u  /**< a sample of the frame at the accelerometer's full scale */
#define RCNODE_ANF_ZEROED  0x0020u  /**< the node's screen shows the angle against its own zero */
#define RCNODE_ANF_ZERO_REFUSED 0x0080u  /**< the node refused the last RCNODE_OP_ZERO after it took the write (warming up, or no frame); clear once it takes one and at each new link */
#define RCNODE_ANF_WARMING 0x0040u  /**< the node warms up: the die temperature moves more than 0.2°C/min, or it has no temperature yet; ZERO waits */
/** @} */

/** @brief RCNODE_T_ANG_SET's session state, byte 10. @{ */
#define RCNODE_ACS_IDLE    0u  /**< no remote session */
#define RCNODE_ACS_READY   1u  /**< a session, no face under way */
#define RCNODE_ACS_GATHER  2u  /**< a face is gathered: held_ms and spread_mg run */
#define RCNODE_ACS_TAKEN   3u  /**< the face named in byte 11 is taken */
#define RCNODE_ACS_SOLVED  4u  /**< the solve was accepted and is in force */
#define RCNODE_ACS_REFUSED 5u  /**< the solve was refused: result and bad say why */
/** @} */

/** @brief RCNODE_T_ANG_SET's why, byte 13: the face's last begin-again or
 *         the last refused command. @{ */
#define RCNODE_ACW_NONE        0u  /**< none */
#define RCNODE_ACW_MOVED       1u  /**< the face began again: its 40ms means spread 8mg or more (why_mg) */
#define RCNODE_ACW_NO_SAMPLES  2u  /**< the face began again: no sample for 100ms */
#define RCNODE_ACW_WARMING     3u  /**< refused or begun again: the node warms up (RCNODE_ANF_WARMING) */
#define RCNODE_ACW_BUSY        4u  /**< START refused: the node's screen or console runs CALIBRATE */
#define RCNODE_ACW_NO_SESSION  5u  /**< FACE or SOLVE refused: no session (START first) */
#define RCNODE_ACW_NO_SENSOR   6u  /**< FACE refused: the accelerometer is not online */
/** @} */

/** @brief RCNODE_T_ANG_SET's flags, byte 22. @{ */
#define RCNODE_ASF_SAVED   0x01u  /**< the last accepted solve is kept in NVS */
#define RCNODE_ASF_CAL     0x02u  /**< a calibration is in force */
#define RCNODE_ASF_SESSION 0x04u  /**< a remote session runs: the node's screen shows REMOTE CALIBRATION */
#define RCNODE_ASF_WARMING 0x08u  /**< the node warms up */
/** @} */

/** @brief RCNODE_T_ANG_SET's dg byte without a value. */
#define RCNODE_DG_NONE (-128)

/**
 * @brief The angle node's settings and the remote CALIBRATE's state,
 *        RCNODE_T_ANG_SET, 32 bytes, on STREAM.
 *
 * | Byte  | Field     |
 * |-------|-----------|
 * | 0-5   | header    |
 * | 6     | axis      |
 * | 7     | arc_deg   |
 * | 8-9   | len_mm    |
 * | 10    | state     |
 * | 11    | face      |
 * | 12    | have      |
 * | 13    | why       |
 * | 14-15 | held_ms   |
 * | 16-17 | spread_mg |
 * | 18-19 | why_mg    |
 * | 20    | result    |
 * | 21    | bad       |
 * | 22    | flags     |
 * | 23    | 0         |
 * | 24-29 | dg[6]     |
 * | 30-31 | 0         |
 *
 * A node sends it only after a central wrote RCNODE_OP_AXIS, _ARC, _OWNLEN
 * or _CAL on the link: at once, after each change of a field but held_ms
 * and spread_mg, and every RCNODE_ANG_SET_MS while a face is gathered.
 * t_node is the packet's time, µs.  face is the face under way or the
 * last one begun (RCNODE_FACE_*), 0xFF none; have holds bit k for face k
 * taken.  held_ms is how long the face under way has held still, 0 to
 * 2000; spread_mg the spread of its 40ms means so far; why_mg the spread
 * that began it again (RCNODE_ACW_MOVED).  result is the solve's
 * acc_cal_err_t (0 accepted), bad the face or the axis at fault, 0xFF
 * none.  dg[k] is face k's |g| less 1000mg, int8, held to -127 to 127:
 * as taken (uncalibrated) during the session, calibrated after an
 * accepted solve; RCNODE_DG_NONE for a face not taken.  The decoder
 * ignores bytes 23 and 30-31.
 */
typedef struct {
    rcnode_hdr_t hdr;        /**< seq: the STREAM's */
    uint8_t      axis;       /**< NODE AXIS, RCNODE_AXIS_* */
    uint8_t      arc_deg;    /**< ARC SCALE, ° */
    uint16_t     len_mm;     /**< the node's own LENGTH, mm, 0 none */
    uint8_t      state;      /**< RCNODE_ACS_* */
    uint8_t      face;       /**< RCNODE_FACE_*, 0xFF none */
    uint8_t      have;       /**< bit k: face k taken */
    uint8_t      why;        /**< RCNODE_ACW_* */
    uint16_t     held_ms;    /**< the face under way held still, ms */
    uint16_t     spread_mg;  /**< its 40ms means' spread so far, mg */
    uint16_t     why_mg;     /**< the spread that began it again, mg */
    uint8_t      result;     /**< the solve's acc_cal_err_t, 0 accepted */
    uint8_t      bad;        /**< the face or axis at fault, 0xFF none */
    uint8_t      flags;      /**< RCNODE_ASF_* */
    int8_t       dg[RCNODE_FACES]; /**< each face's |g| - 1000mg */
} rcnode_ang_set_t;

/** @brief Limits of RCNODE_T_ANG's fields. @{ */
#define RCNODE_ANG_CDEG_MIN (-18000)  /**< -180.00° */
#define RCNODE_ANG_CDEG_MAX 17999     /**< 179.99° */
#define RCNODE_ANG_N_MAX    32u       /**< the most samples in a frame: 20ms at 1000Hz is 20 */
/** @} */

/**
 * @brief One frame of the angle node, RCNODE_T_ANG, 20 bytes, on STREAM
 *        every 20ms.
 *
 * | Byte  | Field  |
 * |-------|--------|
 * | 0-5   | header |
 * | 6-7   | ang_x  |
 * | 8-9   | ang_y  |
 * | 10-11 | qx     |
 * | 12-13 | qy     |
 * | 14-15 | flags  |
 * | 16    | n      |
 * | 17    | temp   |
 * | 18    | warm   |
 * | 19    | 0      |
 *
 * t_node is the time of the frame's last sample.  The angles are the
 * calibrated angles of gravity about the board's X and Y axes (atan2 of
 * the frame's mean, shared/bench/hinge.h): 0.01° steps, -18000 to 17999,
 * positive a right-hand turn about the axis.  A screen zero
 * (RCNODE_OP_ZERO) does not change them.  qx and qy are gravity in the
 * plane each angle is read in, 0.0001g steps: 1g with the axis level,
 * less as it tilts.  warm is the die temperature's rate of change,
 * 0.1°C/min steps, signed, 0 while the node has no rate (a node built
 * before it sends 0).  The encoder and the decoder refuse an angle outside
 * -18000 to 17999 and a sample count of 0 or over RCNODE_ANG_N_MAX; the
 * decoder ignores byte 19.
 */
typedef struct {
    rcnode_hdr_t hdr;    /**< seq: the STREAM's */
    int16_t      ang_x;  /**< angle about X, 0.01° */
    int16_t      ang_y;  /**< angle about Y, 0.01° */
    uint16_t     qx;     /**< gravity in the Y-Z plane, 0.0001g */
    uint16_t     qy;     /**< gravity in the X-Z plane, 0.0001g */
    uint16_t     flags;  /**< RCNODE_ANF_* */
    uint8_t      n;      /**< samples in the frame, 1 to RCNODE_ANG_N_MAX */
    int8_t       temp;   /**< the accelerometer's die temperature, °C */
    int8_t       warm;   /**< its rate, 0.1°C/min; 0 none */
} rcnode_ang_t;

/* --------------------------------------------------------------- servo */

/** @brief RCNODE_T_SRV's panel field: the node's view of the panel. @{ */
#define RCNODE_SRV_STANDALONE 0u  /**< no KEEPALIVE since the start */
#define RCNODE_SRV_LINKED     1u  /**< a panel's KEEPALIVE, no latch */
#define RCNODE_SRV_LOST       2u  /**< latched: KEEPALIVE older than 300ms, or the link ended */
#define RCNODE_SRV_STOPPED    3u  /**< latched: STOP */
/** @} */

/** @brief RCNODE_T_SRV's arm field: the switch to ARMED. @{ */
#define RCNODE_SRV_SAFE      0u  /**< ARM 0 */
#define RCNODE_SRV_ARM_WAIT  1u  /**< an ARM taken; the heartbeat not yet trusted */
#define RCNODE_SRV_ARM_WRITE 2u  /**< CLEAR and the arming frame on their way */
#define RCNODE_SRV_ARMED     3u  /**< the IOmcu took the arming frame */
#define RCNODE_SRV_ARM_ASK   4u  /**< SAFE; an ARM waits for the 2s hold on the node's screen */
/** @} */

/** @brief RCNODE_T_SRV flags. @{ */
#define RCNODE_SF_BEAT       0x0001u  /**< the heartbeat wire edges */
#define RCNODE_SF_IOMCU      0x0002u  /**< the IOmcu's IDENTITY taken: board 3 or 4, protocol 4.41 or later */
#define RCNODE_SF_IOMCU_LOST 0x0004u  /**< no answer from the IOmcu for 1000ms */
#define RCNODE_SF_RAIL_BUSY  0x0008u  /**< the node's screen switches the rail on */
#define RCNODE_SF_KA_STOP    0x0010u  /**< the last KEEPALIVE carried RCNODE_KA_STOP */
#define RCNODE_SF_RAIL       0x0020u  /**< POWER's RAIL reads 1 */
#define RCNODE_SF_ACCEPTED   0x0040u  /**< this link took an ARM or an ACCEPT held on the node, or the console's source stands */
#define RCNODE_SF_ACCEPT_ASK 0x0080u  /**< the ACCEPT card waits for its 2s hold on the node's screen; arm reads SAFE */
#define RCNODE_SF_THR_AGED   0x0100u  /**< a THROTTLE aged out at 150ms and was written as 0: later ones stay unwritten until one of 0 (rcnode_sub.h) */
#define RCNODE_SF_BONDED     0x0200u  /**< the node counts the link this frame goes on as bonded: encrypted, authenticated, bonded, 16-byte key */
#define RCNODE_SF_APP_MODE   0x0400u  /**< the node's APP MODE is on: an unbonded central may send RCNODE_BOND_APP ops */
#define RCNODE_SF_HB_KNOWN   0x0800u  /**< the IOmcu's STATUS is read and the IOmcu answers: RCNODE_SF_HB_SEEN is valid */
#define RCNODE_SF_HB_SEEN    0x1000u  /**< with RCNODE_SF_HB_KNOWN: STATUS FAULTS bit 4 (LINK_FAULT_HEARTBEAT) is clear, the IOmcu sees the heartbeat line alive; clear with it set; never set without RCNODE_SF_HB_KNOWN */
#define RCNODE_SF_RUN_FREE   0x2000u  /**< the node takes RCNODE_OP_SRV_GRANT, and RCNODE_OP_SRV_ACCEPT without its card, on this link: bonded, APP MODE on, board 4 with a set point; clear, or from an older node: both ask its card */
/** @} */

/** @brief RCNODE_T_SRV flags bits 14 and 15: the OFFs of the rail and of a
 *         port pressed on the node's own screen, counted modulo 4.  An OFF
 *         a central asked and one the node makes by itself are not in it.
 *         The reader takes the first frame of a link as its start and adds
 *         the difference of two frames, modulo 4; the count never means
 *         ON.  An older node sends 0.  Four presses between two frames that
 *         arrive read as none. @{ */
#define RCNODE_SF_OFFS_MASK  0xC000u /**< the two bits */
#define RCNODE_SF_OFFS_SHIFT 14u     /**< the lower one's place */
/** @} */

/**
 * @brief Bit 14 of RCNODE_T_SRV's bytes 18-19: board 3's PD mini is off as read.
 *
 * rcnode_srv_t's sup_off.  Clear while the PD mini is on, may be on, is held
 * by a port, is being rewired or does not answer, and while its page is not
 * read or the IOmcu is lost.  Clear with board 4, which has no PD mini, and
 * from an older node: clear with board 3 is on or not known.
 */
#define RCNODE_SRV_PORT_SUP_OFF 0x4000u
/**
 * @brief Bit 15 of RCNODE_T_SRV's bytes 18-19: a page behind the frame is unread.
 *
 * rcnode_srv_t's unread.  Set until STATUS and POWER were each read since the
 * IOmcu's last IDENTITY, and again once the IOmcu is lost: RAIL, TRIPPED,
 * FITTED, PORT_ON, rail_mv or FAULTS read 0 then without being off.  A page
 * the IOmcu refuses stays unread.  An older node never sets it.
 */
#define RCNODE_SRV_PORT_UNREAD  0x8000u

/** @brief RCNODE_T_SRV events, each collected until the frame that carries
 *         it. @{ */
#define RCNODE_SEV_STOP       0x01u  /**< a STOP taken */
#define RCNODE_SEV_KA_LOST    0x02u  /**< KEEPALIVE older than 300ms */
#define RCNODE_SEV_BLE_LOST   0x04u  /**< the BLE link ended */
#define RCNODE_SEV_IOMCU_LOST 0x08u  /**< no answer from the IOmcu for 1000ms */
#define RCNODE_SEV_ARM_FAILED 0x10u  /**< a switch to ARMED given up or refused */
#define RCNODE_SEV_ARMED      0x20u  /**< the IOmcu took the arming frame */
#define RCNODE_SEV_ASK_END    0x40u  /**< an ARM's card on the node closed without the hold */
#define RCNODE_SEV_STALL      0x80u  /**< a stall stop taken (RCNODE_OP_SRV_STALL): STOP latched, every output off; the channel in RCNODE_T_SRV_WIN's op fields */
/** @} */

/**
 * @brief The servo node's state, RCNODE_T_SRV, 26 bytes, on STREAM every
 *        RCNODE_SRV_MS (100ms).
 *
 * | Byte  | Field   |
 * |-------|---------|
 * | 0-5   | header  |
 * | 6     | panel   |
 * | 7     | arm     |
 * | 8-9   | flags   |
 * | 10    | board   |
 * | 11    | minor   |
 * | 12-13 | faults  |
 * | 14-15 | tripped |
 * | 16-17 | fitted  |
 * | 18-19 | port_on |
 * | 20-21 | rail_mv |
 * | 22-23 | vin_mv  |
 * | 24    | events  |
 * | 25    | arm_why |
 *
 * The IOmcu's pages as the node last read them: board and minor from
 * IDENTITY (0 before one is taken), faults from STATUS, RAIL, TRIPPED,
 * FITTED and PORT_ON from POWER.  rail_mv and vin_mv: board 4's POWER
 * RAIL_V_MV and VIN_MV; board 3's SUPPLY V_MV and VIN_MV, the PD mini
 * that feeds its rail; 0 unread.  Bits 0 to 8 of bytes 18-19 are PORT_ON,
 * bit 14 is sup_off (RCNODE_SRV_PORT_SUP_OFF), bit 15 unread
 * (RCNODE_SRV_PORT_UNREAD); the encoder sends the others as 0 and the decoder
 * drops them.  arm_why: why the last switch to ARMED
 * failed, RCNODE_ARMWHY_*, set where the node raises RCNODE_SEV_ARM_FAILED
 * and kept until the node's next ARM attempt (an ARM or RUN request, or a
 * card's hold) or its restart; 0 when none failed.  An older node sends 0 in byte 25.
 * RCNODE_SF_HB_KNOWN and RCNODE_SF_HB_SEEN (flags bits 11 and 12) say
 * whether the IOmcu sees the heartbeat the node drives: both clear is
 * unknown (STATUS not read since the last IDENTITY, or the IOmcu lost), KNOWN
 * alone is NOT SEEN, both is SEEN.  An older node sends both clear; an
 * older decoder ignores them.  The
 * decoder refuses a panel or an arm past its last value and takes arm_why
 * as it is: a value past RCNODE_ARMWHY_MAX is a reason a newer node knows.
 */
typedef struct {
    rcnode_hdr_t hdr;     /**< seq: the STREAM's */
    uint8_t      panel;   /**< RCNODE_SRV_STANDALONE to RCNODE_SRV_STOPPED */
    uint8_t      arm;     /**< RCNODE_SRV_SAFE to RCNODE_SRV_ARM_ASK */
    uint16_t     flags;   /**< RCNODE_SF_* */
    uint8_t      board;   /**< the IOmcu's board: 3 or 4; 0 none */
    uint8_t      minor;   /**< its link protocol minor (major 4) */
    uint16_t     faults;  /**< its STATUS FAULTS */
    uint16_t     tripped; /**< POWER TRIPPED: what cut the rail */
    uint16_t     fitted;  /**< POWER FITTED: bit k, a switch on port k */
    uint16_t     port_on; /**< POWER PORT_ON: bit k, port k on; within RCNODE_SPT_PORTS */
    bool         sup_off; /**< board 3's PD mini is off as read (RCNODE_SRV_PORT_SUP_OFF); false is on or not known */
    bool         unread;  /**< STATUS or POWER is not read: a 0 here is no off (RCNODE_SRV_PORT_UNREAD) */
    uint16_t     rail_mv; /**< the rail, mV; 0 unread */
    uint16_t     vin_mv;  /**< the input, mV; 0 unread */
    uint8_t      events;  /**< RCNODE_SEV_* since the last frame */
    uint8_t      arm_why; /**< RCNODE_ARMWHY_*: why the last ARM failed; 0 none */
} rcnode_srv_t;

/** @brief RCNODE_T_SRV's arm_why: why a switch to ARMED failed.  Codes 1 to
 *         6 are the node's refusals of the ARM request; 7 and 8 end a
 *         switch the node had taken. @{ */
#define RCNODE_ARMWHY_NONE     0u /**< no ARM failed since the node started or the last request */
#define RCNODE_ARMWHY_NO_PANEL 1u /**< no BLE link, no KEEPALIVE within 300ms, or the ARM card gone before its hold */
#define RCNODE_ARMWHY_STOP     2u /**< the last KEEPALIVE carries the STOP flag, or a STOP came after the ARM */
#define RCNODE_ARMWHY_NO_IOMCU 3u /**< the IOmcu silent, lost or not taken: not board 3 or 4 at link protocol 4.41 or later */
#define RCNODE_ARMWHY_ROLES    4u /**< the roles are neither every role nor a non-empty set of THROTTLE and SURFACE */
#define RCNODE_ARMWHY_OFF_OWED 5u /**< the all-off writes have not all been answered */
#define RCNODE_ARMWHY_BUSY     6u /**< a switch to ARMED waits, or other roles are armed */
#define RCNODE_ARMWHY_WAIT     7u /**< the switch waited 300ms for a trusted line and gave up */
#define RCNODE_ARMWHY_NACK     8u /**< the IOmcu refused the arming frame, or did not take it */
#define RCNODE_ARMWHY_GRANT    9u /**< RCNODE_RUN_GRANTED without its grant: ended, never taken, used, or for another port or voltage */
#define RCNODE_ARMWHY_MAX      9u /**< the last code */
/** @} */

/** @brief RCNODE_T_SRV_PW's result: how the last ON ended, or how a
 *         refused OFF went on. @{ */
#define RCNODE_SPW_TAKEN      0u  /**< acknowledged by the IOmcu */
#define RCNODE_SPW_REFUSED    1u  /**< refused by the node: why says why */
#define RCNODE_SPW_NACK       2u  /**< refused by the IOmcu: nack is its NACK code */
#define RCNODE_SPW_NO_ANSWER  3u  /**< unanswered, or given up on its way */
#define RCNODE_SPW_TIMEOUT    4u  /**< board 3: the PD mini not at its voltage within 2500ms */
#define RCNODE_SPW_SUPPLY_OFF 5u  /**< board 3: the PD mini went off while the ON waited */
#define RCNODE_SPW_PORTS_OFF  6u  /**< a port's OFF refused: PORT_WANT 0, every port off */
#define RCNODE_SPW_ALL_OFF    7u  /**< an OFF refused with no safer write after it: the all-off writes */
/** @} */

/** @brief RCNODE_T_SRV_PW's why: the node's reason to refuse an ON. @{ */
#define RCNODE_SPY_OK           0u  /**< not refused */
#define RCNODE_SPY_NO_PANEL     1u  /**< no linked central: STANDALONE, PANEL LOST, a link without a held ARM, no KEEPALIVE for 300ms */
#define RCNODE_SPY_STOP         2u  /**< a STOP latched, or the last KEEPALIVE carried the STOP flag */
#define RCNODE_SPY_NO_IOMCU     3u  /**< the IOmcu lost or not taken */
#define RCNODE_SPY_OFF_OWED     4u  /**< the all-off writes or an OFF not yet answered */
#define RCNODE_SPY_NO_SUPPLY    5u  /**< board 3: SUPPLY not enabled or the PD mini silent */
#define RCNODE_SPY_SUPPLY_UNSET 6u  /**< board 3: SUPPLY's SET_MV or SET_MA is 0 */
#define RCNODE_SPY_ON_BUSY      7u  /**< another ON on its way: this one is not sent */
#define RCNODE_SPY_GRANT        8u  /**< another port, or a higher set point, than the standing RCNODE_OP_SRV_GRANT names */
/** @} */

/** @brief RCNODE_T_SRV_PW's state without board 4's STATE register. */
#define RCNODE_SPS_NONE 0xFFu
/** @brief RCNODE_T_SRV_PW's last STATE value: board 4's FAULT (10). */
#define RCNODE_SPS_MAX  10u

/**
 * @brief The servo node's rail page and its last ON's end, RCNODE_T_SRV_PW,
 *        24 bytes, on STREAM every RCNODE_SRV_MS (100ms) on a link whose
 *        central wrote RCNODE_OP_SRV_PWREP.
 *
 * | Byte  | Field     |
 * |-------|-----------|
 * | 0-5   | header    |
 * | 6     | seq_end   |
 * | 7     | result    |
 * | 8     | why       |
 * | 9     | nack      |
 * | 10-11 | what      |
 * | 12-13 | want      |
 * | 14-15 | bec       |
 * | 16-17 | set_mv    |
 * | 18    | state     |
 * | 19    | reason    |
 * | 20-21 | check     |
 * | 22-23 | ka_gap_ms |
 *
 * seq_end counts the ONs that ended, the node's screen's and a central's
 * alike, and the OFFs refused; result, why, nack and what describe the
 * last of them (all 0 before the first).  what is RCNODE_SPT_RAIL or a
 * port's bit, with 0x4000 added when board 3's PD mini step ended it.
 * want and bec are POWER's PORT_WANT and BEC.  set_mv is board 4's
 * RAIL_MV, board 3's SUPPLY SET_MV.  state, reason and check are board 4's
 * STATE, REASON and CHECK; on board 3, and on board 4 before protocol
 * 4.44 (no registers 6 to 12), state is RCNODE_SPS_NONE and reason and
 * check are 0, and board 4's set_mv is 0 (unread).  Every IOmcu field is 0, and state
 * RCNODE_SPS_NONE, until the IOmcu's IDENTITY is taken.  ka_gap_ms is the
 * longest time between two KEEPALIVEs the node took in the last full
 * second, 0 without two, 65535 at most.  The decoder refuses a result,
 * a why or a state past its last value (a why past 8).
 */
typedef struct {
    rcnode_hdr_t hdr;       /**< seq: the STREAM's */
    uint8_t      seq_end;   /**< counts the ends, wraps at 256 */
    uint8_t      result;    /**< RCNODE_SPW_* of the last */
    uint8_t      why;       /**< RCNODE_SPY_* of the last */
    uint8_t      nack;      /**< the IOmcu's NACK code with RCNODE_SPW_NACK, else 0 */
    uint16_t     what;      /**< its target */
    uint16_t     want;      /**< POWER PORT_WANT */
    uint16_t     bec;       /**< POWER BEC */
    uint16_t     set_mv;    /**< the rail's set point, mV; 0 unread */
    uint8_t      state;     /**< board 4's STATE, 0 to RCNODE_SPS_MAX; RCNODE_SPS_NONE */
    uint8_t      reason;    /**< board 4's REASON */
    uint16_t     check;     /**< board 4's CHECK */
    uint16_t     ka_gap_ms; /**< the longest KEEPALIVE gap in the last second, ms */
} rcnode_srv_pw_t;

/** @brief RCNODE_T_SRV_WIN flags. @{ */
#define RCNODE_SWF_SENSE      0x01u  /**< a sense window has closed: swin, the currents and voltages hold it */
#define RCNODE_SWF_REPEAT     0x02u  /**< swin did not move since the last RCNODE_T_SRV_WIN: the same window again */
#define RCNODE_SWF_PASS       0x04u  /**< the IOmcu serves PASS: in_us, out_us, src, lost and glitch are its; else out_us is the commanded pulse while ARMED */
#define RCNODE_SWF_LAPPED     0x08u  /**< PASS FLAGS: the capture's ring lapped in its window */
#define RCNODE_SWF_SESSION    0x10u  /**< PASS FLAGS: a programming session floods the capture */
#define RCNODE_SWF_STALL      0x20u  /**< PASS FLAGS: the capture's FIFO dropped a state */
#define RCNODE_SWF_NO_CAPTURE 0x40u  /**< PASS FLAGS: the capture does not run */
#define RCNODE_SWF_IOMCU      0x80u  /**< the IOmcu's IDENTITY taken and not lost; without it every IOmcu field is 0 */
/** @} */

/** @brief RCNODE_T_SRV_WIN's op_res: how the last operation of the panel
 *         (SETMV, SOURCE, PEAKS, CMD) ended. @{ */
#define RCNODE_SOR_TAKEN     0u  /**< done: acknowledged by the IOmcu, or the node's own */
#define RCNODE_SOR_REFUSED   1u  /**< refused by the node: op_why is RCNODE_SOY_* */
#define RCNODE_SOR_NACK      2u  /**< refused by the IOmcu: op_why is its NACK code */
#define RCNODE_SOR_NO_ANSWER 3u  /**< unanswered, or given up for the all-off writes */
/** @} */

/** @brief RCNODE_T_SRV_WIN's op_why with RCNODE_SOR_REFUSED; 1 to 4 are
 *         RCNODE_SPY_*'s. @{ */
#define RCNODE_SOY_OK        0u   /**< not refused */
#define RCNODE_SOY_NO_PANEL  1u   /**< the link not accepted (no ARM held on the node), or no KEEPALIVE for 300ms */
#define RCNODE_SOY_STOP      2u   /**< a STOP latched or flagged */
#define RCNODE_SOY_NO_IOMCU  3u   /**< the IOmcu lost or not taken */
#define RCNODE_SOY_OFF_OWED  4u   /**< the all-off writes not yet answered */
#define RCNODE_SOY_ARMED     5u   /**< a SOURCE other than OFF while ARMED: the IOmcu takes SOURCE while SAFE only */
#define RCNODE_SOY_HOLD      6u   /**< a raise of the set point while the rail is on, without RCNODE_SMV_HOLD */
#define RCNODE_SOY_NO_RAIL   7u   /**< no set point to write: not board 4 at protocol 4.44 or later */
#define RCNODE_SOY_NO_PASS   8u   /**< no PASS page, or it is not read yet */
#define RCNODE_SOY_NO_BENCH  9u   /**< CMD: no channel of it is SOURCE BENCH with a PWM slot bound */
#define RCNODE_SOY_STALE     10u  /**< CMD: older than RCNODE_CMD_STALE_MS when its turn came: not written */
#define RCNODE_SOY_NOT_ARMED 11u  /**< THR: the node is not ARMED with the throttle among its roles */
#define RCNODE_SOY_NOT_THROTTLE 12u /**< THR: its channels are not exactly the outputs the node's IOmcu drives as throttles, or the bindings are not read yet */
#define RCNODE_SOY_THR_AGED  13u  /**< THR: not 0 after an age-out (RCNODE_SF_THR_AGED): not written */
#define RCNODE_SOY_NO_CRIT   14u  /**< TRIP: no CRIT_MA to write: not board 4 at protocol 4.49 or later, or POWER not read yet */
#define RCNODE_SOY_THR_FIRST 15u  /**< THR: the first after an ARM is not 0: not written until one of 0 came */
#define RCNODE_SOY_GRANT     16u  /**< SETMV: a raise to a set point the standing RCNODE_OP_SRV_GRANT does not name; SETMV and THR: its grant ended before its run did, and no other, no ARM and no card came since */
/** @} */

/** @brief A CMD older than this when the node's turn comes is not written, ms. */
#define RCNODE_CMD_STALE_MS 150u

/** @brief The clip mask's first bit in RCNODE_T_SRV_WIN's 32-bit src word. */
#define RCNODE_SRV_CLIP_SHIFT 18u

/** @brief One channel of RCNODE_T_SRV_WIN, 10 bytes. */
typedef struct {
    int16_t  mean_ma; /**< the window's mean current, mA; 0 without current samples */
    int16_t  max_ma;  /**< its highest current, mA; 0 without */
    uint16_t mean_mv; /**< its mean port voltage, mV; 0 without voltage samples */
    uint16_t out_us;  /**< the last pulse out, µs; 0 none, lost or DShot */
    uint16_t in_us;   /**< the last pulse in, µs; 0 none or lost */
} rcnode_srv_ch_t;

/**
 * @brief Every channel's last window, RCNODE_T_SRV_WIN, 124 bytes, on
 *        STREAM every RCNODE_SRV_WIN_MS times RCNODE_OP_SRV_WINREP's steps
 *        on a link whose central wrote it.
 *
 * | Byte    | Field     |
 * |---------|-----------|
 * | 0-5     | header    |
 * | 6-7     | num       |
 * | 8-9     | swin      |
 * | 10-11   | active    |
 * | 12      | state     |
 * | 13      | flags     |
 * | 14-15   | ka_ms     |
 * | 16-17   | ka_age_ms |
 * | 18-19   | lost      |
 * | 20-21   | glitch    |
 * | 22-23   | have_i    |
 * | 24-25   | have_v    |
 * | 26-29   | src in bits 0-17, clip in bits 18-26 |
 * | 30      | op_seq    |
 * | 31      | op        |
 * | 32      | op_res    |
 * | 33      | op_why    |
 * | 34-123  | ch[0..8], 10 bytes each: mean_ma, max_ma, mean_mv, out_us, in_us |
 *
 * num counts the packets the node sent on this link, modulo 65536: a
 * number missing at the central is a packet the radio lost.  swin is the
 * IOmcu's sense window (SENSE_WIN_A WINDOW).  active: bit k, channel k is
 * active by the IOmcu's rule (PASS-THROUGH, a bound OUTPUTS slot, or a
 * programming port with a function).  state is RCNODE_T_SRV's arm field.
 * ka_ms echoes the clock of the last RCNODE_OP_SRV_KAT the node took, and
 * ka_age_ms is the time from its arrival to this packet, 65535 at most;
 * both 0 before the first.  The central's round trip is its clock less
 * ka_ms, and the radio's share of it that less ka_age_ms.  lost and
 * glitch are PASS LOST and GLITCH.  have_i and have_v: bit k, channel k's
 * window holds current samples, voltage samples.  src: 2 bits a channel,
 * channel k at bits 2k and 2k+1, RCNODE_SSRC_*; 0 without PASS.  clip:
 * bit k, channel k's window holds a current sample at an end of the
 * meter's range (SENSE_WIN CLIP_HI or CLIP_LO), a sample its currents
 * leave out; a window of clipped samples only has the bit without its
 * have_i bit.  A node built before clip sends 0.  op_seq
 * counts the operations that ended (SETMV, SOURCE, PEAKS, CMD), wrapping
 * at 256; op, op_res and op_why describe the last (all 0 before the
 * first).  The encoder and the decoder refuse a state past
 * RCNODE_SRV_ARM_ASK, a mask bit past channel 8, a src value past
 * RCNODE_SSRC_BENCH or a bit past channel 8's, and an op_res past
 * RCNODE_SOR_NO_ANSWER.
 */
typedef struct {
    rcnode_hdr_t    hdr;        /**< seq: the STREAM's */
    uint16_t        num;        /**< the packet's number on this link */
    uint16_t        swin;       /**< the IOmcu's sense window */
    uint16_t        active;     /**< bit k: channel k active */
    uint8_t         state;      /**< RCNODE_SRV_SAFE to RCNODE_SRV_ARM_ASK */
    uint8_t         flags;      /**< RCNODE_SWF_* */
    uint16_t        ka_ms;      /**< the last RCNODE_OP_SRV_KAT's clock */
    uint16_t        ka_age_ms;  /**< ms from its arrival to this packet */
    uint16_t        lost;       /**< bit k: input k lost */
    uint16_t        glitch;     /**< bit k: a glitch on input k in PASS's window */
    uint16_t        have_i;     /**< bit k: current samples */
    uint16_t        have_v;     /**< bit k: voltage samples */
    uint32_t        src;        /**< RCNODE_SSRC_* of channel k at bits 2k */
    uint16_t        clip;       /**< bit k: a current sample at an end of the meter's range */
    uint8_t         op_seq;     /**< operations ended, wrapping */
    uint8_t         op;         /**< the last one's RCNODE_OP_SRV_* */
    uint8_t         op_res;     /**< RCNODE_SOR_* */
    uint8_t         op_why;     /**< RCNODE_SOY_*, or the IOmcu's NACK code */
    rcnode_srv_ch_t ch[RCNODE_SRV_CH]; /**< S1 first */
} rcnode_srv_win_t;

/** @brief One input of RCNODE_T_SRV_PASS, 6 bytes. */
typedef struct {
    uint16_t period_us; /**< the frame period, µs; 0 not known */
    uint16_t missed;    /**< frames missed since PASS_STAT's RESET, 65535 at most */
    uint16_t frames;    /**< pulses taken since it, modulo 65536 */
} rcnode_srv_in_t;

/**
 * @brief Every input's counts, RCNODE_T_SRV_PASS, 62 bytes, on STREAM every
 *        RCNODE_SRV_PASS_MS (500ms) on a link whose central wrote
 *        RCNODE_OP_SRV_WINREP, while the IOmcu serves PASS_STAT.
 *
 * | Byte   | Field    |
 * |--------|----------|
 * | 0-5    | header   |
 * | 6-7    | glitches |
 * | 8-61   | in[0..8], 6 bytes each: period_us, missed, frames |
 *
 * The IOmcu's PASS_STAT as the node last read it.  glitches counts the
 * highs not taken on all inputs since the last RESET, 65535 at most.
 */
typedef struct {
    rcnode_hdr_t    hdr;       /**< seq: the STREAM's */
    uint16_t        glitches;  /**< PASS_STAT GLITCHES */
    rcnode_srv_in_t in[RCNODE_SRV_CH]; /**< IN1 first */
} rcnode_srv_pass_t;

/** @brief RCNODE_T_SRV_LIM's flags. @{ */
#define RCNODE_SLM_LIMITS 0x01u  /**< limit_ma holds POWER CRIT_MA as last read */
#define RCNODE_SLM_RAIL   0x02u  /**< rail_ma holds board 4's RAIL_MA (protocol 4.49 or later) */
#define RCNODE_SLM_TRIP   0x04u  /**< trip holds POWER TRIPPED as last read */
#define RCNODE_SLM_ALL    0x07u  /**< the defined bits */
#define RCNODE_SLM_TRIP_ALL 0x03FFu /**< trip's defined bits: bit k port k's critical flag, bit 9 CRIT_N low */
/** @} */

/**
 * @brief The rail's current limit, each port's critical limit and the
 *        critical trips, RCNODE_T_SRV_LIM, 30 bytes, on STREAM every
 *        RCNODE_SRV_LIM_MS (500ms) on a link whose central wrote
 *        RCNODE_OP_SRV_TRIP, and once after each SRV_TRIP write.
 *
 * | Byte  | Field    |
 * |-------|----------|
 * | 0-5   | header   |
 * | 6     | flags    |
 * | 7     | 0        |
 * | 8-9   | rail_ma  |
 * | 10-11 | trip     |
 * | 12-29 | limit_ma[0..8] |
 *
 * rail_ma is the converter's output current limit (POWER RAIL_MA, board 4
 * from protocol 4.49), set by the IOmcu from the PD contract.  limit_ma[k]
 * is port k's critical limit in force (POWER CRIT_MA, board 4 from 4.49),
 * RCNODE_TRIP_MA_MIN to RCNODE_TRIP_MA_MAX.  trip is POWER TRIPPED's bits
 * 0 to 9: bit k port k's critical alert flag, bit 9 CRIT_N low, kept by
 * the IOmcu until the next RAIL 1.  A field whose flag is clear reads 0:
 * board 3, an older IOmcu, or not read yet.  The decoder refuses a flag
 * outside RCNODE_SLM_ALL, byte 7 not 0, a trip bit outside
 * RCNODE_SLM_TRIP_ALL, or a limit other than 0 outside
 * RCNODE_TRIP_MA_MIN to RCNODE_TRIP_MA_MAX.
 */
typedef struct {
    rcnode_hdr_t hdr;      /**< seq: the STREAM's */
    uint8_t      flags;    /**< RCNODE_SLM_* */
    uint16_t     rail_ma;  /**< POWER RAIL_MA, mA; 0 unread */
    uint16_t     trip;     /**< POWER TRIPPED bits 0 to 9; 0 unread */
    uint16_t     limit_ma[RCNODE_SRV_CH]; /**< POWER CRIT_MA, mA; 0 unread */
} rcnode_srv_lim_t;

/** @brief What rcnode_shunt_sync() tells the central to do. */
typedef enum {
    RCNODE_SYNC_KEEP = 0,  /**< both ends hold the agreed value */
    RCNODE_SYNC_WRITE,     /**< the panel's value is newer: SHUNT with it */
    RCNODE_SYNC_ADOPT,     /**< the node's value is newer: the panel takes it */
    RCNODE_SYNC_ACK,       /**< both hold the same new value: SHUNT with it marks it agreed */
} rcnode_sync_t;

/** @brief Any packet, by type. */
typedef struct {
    rcnode_hdr_t hdr;  /**< the header; hdr.type selects the member */
    union {
        rcnode_pwr_win_t    win;     /**< RCNODE_T_PWR_WIN */
        rcnode_pwr_acc_t    acc;     /**< RCNODE_T_PWR_ACC */
        rcnode_pwr_run_t    run;     /**< RCNODE_T_PWR_RUN */
        rcnode_pwr_front_t  front;   /**< RCNODE_T_PWR_FRONT */
        rcnode_bal_report_t bal;     /**< RCNODE_T_BAL_REPORT */
        rcnode_status_t     status;  /**< RCNODE_T_STATUS */
        rcnode_info_t       info;    /**< RCNODE_T_INFO */
        rcnode_config_t     config;  /**< RCNODE_T_CONFIG */
        rcnode_ang_t        ang;     /**< RCNODE_T_ANG */
        rcnode_srv_t        srv;     /**< RCNODE_T_SRV */
        rcnode_srv_pw_t     srv_pw;  /**< RCNODE_T_SRV_PW */
        rcnode_srv_win_t    srv_win; /**< RCNODE_T_SRV_WIN */
        rcnode_srv_pass_t   srv_pass; /**< RCNODE_T_SRV_PASS */
        rcnode_srv_lim_t    srv_lim; /**< RCNODE_T_SRV_LIM */
        rcnode_ang_set_t    ang_set; /**< RCNODE_T_ANG_SET */
    } u;  /**< the decoded packet, its own hdr included */
} rcnode_pkt_t;

/* ------------------------------------------------------------- codec */

/**
 * @brief The 128-bit UUID of a service or characteristic, least significant
 * byte first as on the air and as NimBLE's BLE_UUID128_INIT takes it.
 *
 * @param id RCNODE_ID_*.
 * @param out Receives the 16 bytes.
 */
void rcnode_uuid(uint16_t id, uint8_t out[16]);

/**
 * @brief The length of a packet type.
 *
 * @param type RCNODE_T_*.
 * @return The length in bytes, 0 for an unknown type.
 */
size_t rcnode_len(uint8_t type);

/**
 * @brief Encode a power window.
 *
 * @param p The window; p->hdr.type is ignored and written as RCNODE_T_PWR_WIN.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_PWR_WIN_LEN, or 0 when @p cap is smaller or an argument NULL.
 */
size_t rcnode_enc_pwr_win(const rcnode_pwr_win_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode the accumulators; charge and energy are cut to 40 bits.
 *
 * @param p The accumulators.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_PWR_ACC_LEN, or 0 when @p cap is smaller or an argument NULL.
 */
size_t rcnode_enc_pwr_acc(const rcnode_pwr_acc_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode the run extremes.
 *
 * @param p The extremes.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_PWR_RUN_LEN, or 0 when @p cap is smaller or an argument NULL.
 */
size_t rcnode_enc_pwr_run(const rcnode_pwr_run_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode a balance report.  The phase is written modulo
 * RCNODE_PHASE_STEPS, so 3600 goes out as 0.
 *
 * @param p The report.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_BAL_REPORT_LEN, or 0 when @p cap is smaller, an argument
 * NULL or the quality over 100.
 */
size_t rcnode_enc_bal_report(const rcnode_bal_report_t *p, uint8_t *out,
                             size_t cap);

/**
 * @brief Encode a status.
 *
 * @param p The status.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_STATUS_LEN, or 0 when @p cap is smaller or an argument NULL.
 */
size_t rcnode_enc_status(const rcnode_status_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode the info.
 *
 * @param p The info.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_INFO_LEN, or 0 when @p cap is smaller or an argument NULL.
 */
size_t rcnode_enc_info(const rcnode_info_t *p, uint8_t *out, size_t cap);

/**
 * @brief Decode any packet.
 *
 * The length must be the type's exactly; a config takes RCNODE_CONFIG_LEN
 * or RCNODE_CONFIG_LEN2.  A balance report's phase of 3600 or more, or a
 * quality over 100, a status's sensor state past the last, an info's role
 * or protocol of 0, a config's name that rcnode_uname_ok() refuses, its
 * address that rcnode_i228_ok() refuses or its LENGTH that rcnode_len_ok()
 * refuses, a voltage factor other than RCNODE_FACTOR_NONE that
 * rcnode_factor_ok() refuses, are refused as RCNODE_ERR_RANGE.  Flag bits
 * that are not defined are kept and not refused.
 *
 * @param b The bytes.
 * @param n Their count.
 * @param out Receives the packet; on an error it is left as it was.
 * @return RCNODE_OK or the reason.
 */
rcnode_err_t rcnode_decode(const uint8_t *b, size_t n, rcnode_pkt_t *out);

/**
 * @brief Encode a control write.
 *
 * @param c The write.
 * @param out The buffer, RCNODE_CTL_MAX bytes or more.
 * @param cap The buffer's size.
 * @return The bytes written, 0 for an unknown operation, a value out of
 * range, a small buffer or a NULL argument.
 */
size_t rcnode_enc_ctl(const rcnode_ctl_t *c, uint8_t *out, size_t cap);

/**
 * @brief Decode a control write.
 *
 * @param b The bytes.
 * @param n Their count.
 * @param out Receives the write; on an error it is left as it was.
 * @return RCNODE_OK; RCNODE_ERR_TYPE for an unknown operation,
 * RCNODE_ERR_LEN for another length than the operation's,
 * RCNODE_ERR_RANGE for a RUN tag of 0 (the tag before any RUN), a blade
 * count, an rpm or a shunt out of range, a language other than
 * RCNODE_LANG_EN and RCNODE_LANG_DE, a name rcnode_uname_ok() refuses, an
 * INA228 address rcnode_i228_ok() refuses, a range choice
 * rcnode_range_ok() refuses, a FRONT whose factor is neither
 * RCNODE_FACTOR_NONE nor one rcnode_factor_ok() takes, whose flags are
 * outside RCNODE_FF_ALL or not 0 with RCNODE_FACTOR_NONE, a LENGTH
 * rcnode_len_ok() refuses, a
 * KEEPALIVE flag outside RCNODE_KA_ALL, an ARM value of 0, or a
 * SRV_POWER whose ON byte is not 0 or 1 or whose target is not
 * RCNODE_SPT_RAIL or exactly one bit of RCNODE_SPT_PORTS, a SRV_WINREP
 * past RCNODE_WIN_STEPS_MAX, a SRV_KAT flag outside RCNODE_KA_ALL, a
 * SRV_SETMV flag outside RCNODE_SMV_ALL or a set point outside
 * RCNODE_SMV_MIN to RCNODE_SMV_MAX, a SRV_SOURCE past RCNODE_SSRC_BENCH or
 * with a mask of 0 or past channel 8, a SRV_PEAKS of 0 or outside
 * RCNODE_SPK_ALL, a SRV_CMD command over RCNODE_CMD_MAX but
 * RCNODE_CMD_NONE, or a SRV_TRIP whose port is past 8 and not
 * RCNODE_TRIP_REPORT, whose limit is not 0 and outside RCNODE_TRIP_MA_MIN
 * to RCNODE_TRIP_MA_MAX, or whose limit is not 0 with RCNODE_TRIP_REPORT.
 */
rcnode_err_t rcnode_dec_ctl(const uint8_t *b, size_t n, rcnode_ctl_t *out);

/**
 * @brief Whether a role takes a control operation.
 *
 * @param role RCNODE_ROLE_*.
 * @param op RCNODE_OP_*.
 * @return true for RUN, SLEEP, OFF, CONFIG, NAME and ROLE on the power
 * and balance roles, LANG, SHUNT, I228, RANGE and FRONT on the power role,
 * BLADES and RPM on the balance role, RUN, OFF, CONFIG, NAME, ROLE, ZERO and
 * LENGTH on the angle role, and LANG, SRV_KA, SRV_STOP, SRV_ARM,
 * SRV_SAFE, SRV_PWREP, SRV_POWER, SRV_WINREP, SRV_KAT, SRV_SETMV,
 * SRV_SOURCE, SRV_PEAKS, SRV_CMD and SRV_TRIP on the servo role.
 */
bool rcnode_ctl_for_role(uint8_t role, uint8_t op);

/** @brief Who may send a servo node's CONTROL op, by the link's bond
 *         (firmware/node/main/servo_ble/node_srv_bond.h).  Both ends judge by it:
 *         the node what it takes, the panel what it sends unbonded. */
typedef enum {
    RCNODE_BOND_ALWAYS = 0, /**< every central: reads, keep-alives, STOP and the writes that only switch off */
    RCNODE_BOND_APP,        /**< a bonded central; an unbonded one while the node's APP MODE is on */
    RCNODE_BOND_PANEL,      /**< a bonded central only */
    RCNODE_BOND_NONE,       /**< nobody: not a servo op */
} rcnode_bond_t;

/**
 * @brief The class of a servo node's CONTROL op.
 *
 * | Class | Ops |
 * | --- | --- |
 * | RCNODE_BOND_ALWAYS | SRV_KA, SRV_KAT, SRV_STOP, SRV_SAFE, SRV_POWER OFF, SRV_SOURCE OFF, SRV_PWREP, SRV_WINREP, SRV_TRIP report, LANG |
 * | RCNODE_BOND_APP | SRV_ARM, SRV_POWER ON, SRV_SETMV, SRV_TRIP, SRV_PEAKS |
 * | RCNODE_BOND_PANEL | SRV_ACCEPT, SRV_SOURCE PASS or BENCH, SRV_CMD, SRV_TUN, SRV_THR, SRV_SUB, SRV_STALL, SRV_RUN, SRV_GRANT, SRV_WHO |
 *
 * @param op  The op, RCNODE_OP_*.
 * @param arg SRV_POWER's on byte (1 ON), SRV_SOURCE's RCNODE_SSRC_*,
 *            SRV_TRIP's channel (RCNODE_TRIP_REPORT: report only);
 *            ignored for every other op.
 * @return Its class; RCNODE_BOND_NONE for an op the servo role does not take.
 */
rcnode_bond_t rcnode_srv_bond_class(uint8_t op, uint8_t arg);

/* ------------------------------------------------- the node's settings */

/**
 * @brief Whether a name is one a node keeps: 0 to RCNODE_UNAME_MAX (16)
 * characters of A to Z, 0 to 9, space, "-", "_" and ".", the characters of
 * the panel's name keyboard (ui_textkey.h), and no space at either end.
 * "" is no name.
 *
 * @param s The name, NUL-terminated; NULL is refused.
 * @return true when the node keeps it.
 */
bool rcnode_uname_ok(const char *s);

/**
 * @brief Whether a LENGTH is one a node takes.
 *
 * @param mm The LENGTH, mm.
 * @return true for RCNODE_LEN_NONE (0) and RCNODE_LEN_MIN_MM (10) to
 *         RCNODE_LEN_MAX_MM (500).
 */
bool rcnode_len_ok(uint16_t mm);

/**
 * @brief Whether an INA228 address setting is one a node keeps.
 *
 * @param a The setting.
 * @return true for RCNODE_I228_AUTO and RCNODE_I228_MIN to RCNODE_I228_MAX.
 */
bool rcnode_i228_ok(uint8_t a);

/**
 * @brief The ADCRANGE a power node runs its INA228 at for a shunt: 1
 *        (±40.96mV) while that range's full scale over the shunt reaches
 *        RCNODE_FS_WANT_MA (500A), else 0 (±163.84mV, 4 times the full
 *        scale at 4 times the step).  40.96mV / 500A is 81.92µΩ: 50 to
 *        81µΩ run at ADCRANGE 1 (819.2A to 505.6A), 82 to 10,000µΩ at
 *        ADCRANGE 0 (1,998.0A to 16.384A).  The panel reads the range from
 *        INFO and needs no copy of this rule.
 *
 * @param shunt_uohm The shunt, µΩ; 0 gives 1.
 * @return 0 or 1.
 */
uint8_t rcnode_adcrange(uint32_t shunt_uohm);

/**
 * @brief The full scale of an ADCRANGE over a shunt, mA, rounded down:
 *        the current at which a sample clips.
 *
 * @param adcrange   0 or 1; another value gives 0.
 * @param shunt_uohm The shunt, µΩ; 0 gives 0.
 * @return The full scale, mA: 1,310,720 at ADCRANGE 0 on 125µΩ.
 */
uint32_t rcnode_fs_ma(uint8_t adcrange, uint32_t shunt_uohm);

/**
 * @brief Whether a range choice is one a node keeps.
 *
 * @param choice The choice.
 * @return true for RCNODE_RANGE_AUTO, RCNODE_RANGE_FINE and
 *         RCNODE_RANGE_COARSE.
 */
bool rcnode_range_ok(uint8_t choice);

/**
 * @brief The ADCRANGE a power node runs at for a range choice and a shunt:
 *        AUTO is rcnode_adcrange(); FINE is 1; COARSE is 0 where that full
 *        scale is RCNODE_FS_MAX_MA (2000A) or less, that is from 82µΩ, and
 *        1 below (3276.8A on 50µΩ passes the INA228 driver's limit).  A
 *        choice rcnode_range_ok() refuses reads as AUTO.
 *
 * @param choice     RCNODE_RANGE_*.
 * @param shunt_uohm The shunt, µΩ.
 * @return 0 or 1.
 */
uint8_t rcnode_adcrange_for(uint8_t choice, uint32_t shunt_uohm);

/**
 * @brief Encode RCNODE_T_ANG.
 *
 * @param p The frame; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_ANG_LEN, or 0 for a NULL argument, a short buffer, an
 *         angle outside -18000 to 17999 or a sample count outside 1 to
 *         RCNODE_ANG_N_MAX.
 */
size_t rcnode_enc_ang(const rcnode_ang_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode RCNODE_T_ANG_SET.
 *
 * @param p The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_ANG_SET_LEN, or 0 for a NULL argument, a short buffer,
 *         an axis other than RCNODE_AXIS_*, an ARC SCALE rcnode_arc_ok()
 *         refuses, a LENGTH rcnode_len_ok() refuses, a state past
 *         RCNODE_ACS_REFUSED, a face past 5 but 0xFF, or held_ms over 2000.
 */
size_t rcnode_enc_ang_set(const rcnode_ang_set_t *p, uint8_t *out,
                          size_t cap);

/**
 * @brief Whether an ARC SCALE is one of the node's choices.
 *
 * @param deg The scale, °.
 * @return true for 10, 20, 30, 45, 60 and 90.
 */
bool rcnode_arc_ok(uint8_t deg);

/**
 * @brief An angle field in degrees.
 *
 * @param cdeg The field, 0.01° steps.
 * @return cdeg / 100.
 */
float rcnode_ang_deg(int16_t cdeg);

/**
 * @brief A quality field in g.
 *
 * @param steps The field, 0.0001g steps.
 * @return steps / 10000.
 */
float rcnode_ang_g(uint16_t steps);

/**
 * @brief Encode RCNODE_T_SRV.
 *
 * @param p The frame; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_SRV_LEN, or 0 for a NULL argument, a short buffer, or a
 *         panel or arm field past its last value.
 */
size_t rcnode_enc_srv(const rcnode_srv_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode RCNODE_T_SRV_PW.
 *
 * @param p The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_SRV_PW_LEN, or 0 for a NULL argument, a short buffer, or a
 *         result, why or state past its last value.
 */
size_t rcnode_enc_srv_pw(const rcnode_srv_pw_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode RCNODE_T_SRV_WIN.
 *
 * @param p The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_SRV_WIN_LEN, or 0 for a NULL argument, a short buffer, or
 *         a field the layout's text refuses.
 */
size_t rcnode_enc_srv_win(const rcnode_srv_win_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode RCNODE_T_SRV_PASS.
 *
 * @param p The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_SRV_PASS_LEN, or 0 for a NULL argument or a short buffer.
 */
size_t rcnode_enc_srv_pass(const rcnode_srv_pass_t *p, uint8_t *out, size_t cap);

/**
 * @brief Encode RCNODE_T_SRV_LIM.
 *
 * @param p The packet; hdr.type is ignored.
 * @param out The destination.
 * @param cap Its size.
 * @return RCNODE_SRV_LIM_LEN, or 0 for a NULL argument, a short buffer or
 *         a field the decoder refuses.
 */
size_t rcnode_enc_srv_lim(const rcnode_srv_lim_t *p, uint8_t *out, size_t cap);

/**
 * @brief Whether @p ma is a critical limit SRV_TRIP and RCNODE_T_SRV_LIM
 *        carry: 0, or RCNODE_TRIP_MA_MIN to RCNODE_TRIP_MA_MAX.
 *
 * @param ma The limit, mA.
 * @return true when @p ma is a critical limit SRV_TRIP and RCNODE_T_SRV_LIM
 *         carry.
 */
bool rcnode_trip_ma_ok(uint16_t ma);

/**
 * @brief Channel @p k's source in RCNODE_T_SRV_WIN's src.
 *
 * @param src The field.
 * @param k   The channel, 0 to 8.
 * @return RCNODE_SSRC_*; RCNODE_SSRC_OFF past channel 8.
 */
uint8_t rcnode_srv_src(uint32_t src, unsigned k);

/**
 * @brief The update kind of the image a node runs, from RCNODE_T_CONFIG's
 *        flag bits 4-7: the panel picks the node's update image by it and
 *        by INFO's board byte, so a node whose role changed still gets the
 *        image its update check takes.
 *
 * @param c The settings; NULL gives 0.
 * @return BLEOTA_KIND_* 1 to 15, 0 from a node built before.
 */
uint8_t rcnode_cfg_kind(const rcnode_config_t *c);

/**
 * @brief A CONFIG's range choice.
 *
 * @param c The CONFIG.
 * @return RCNODE_RANGE_* from flag bits 2-3; RCNODE_RANGE_AUTO without
 *         RCNODE_CF_RANGE or for a value rcnode_range_ok() refuses.
 */
uint8_t rcnode_cfg_range(const rcnode_config_t *c);

/**
 * @brief Whether a voltage factor is one a node takes.
 *
 * @param factor The factor, 0.001 steps.
 * @return true for RCNODE_FACTOR_MIN to RCNODE_FACTOR_MAX.
 */
bool rcnode_factor_ok(uint16_t factor);

/**
 * @brief Encode the power node's voltage factor and current direction.
 *
 * @param p The values; p->hdr.type is ignored.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_PWR_FRONT_LEN; 0 for a small buffer, a NULL argument or a
 * factor that is neither RCNODE_FACTOR_NONE nor one rcnode_factor_ok() takes.
 */
size_t rcnode_enc_pwr_front(const rcnode_pwr_front_t *p, uint8_t *out,
                            size_t cap);

/**
 * @brief Encode the node's settings.
 *
 * @param p The settings; p->hdr.type is ignored.
 * @param out The buffer.
 * @param cap The buffer's size.
 * @return RCNODE_CONFIG_LEN, or RCNODE_CONFIG_LEN2 with p->has_len; 0 for a
 * small buffer, a NULL argument, a name rcnode_uname_ok() refuses, an
 * address rcnode_i228_ok() refuses or, with p->has_len, a LENGTH
 * rcnode_len_ok() refuses.
 */
size_t rcnode_enc_config(const rcnode_config_t *p, uint8_t *out, size_t cap);

/**
 * @brief The last change of the shunt wins: what the central does with the
 * panel's setting and the node's RCNODE_T_CONFIG.
 *
 * A side changed the shunt when its value differs from the agreed one.
 * Only the panel changed: WRITE.  Only the node changed: ADOPT.  Both
 * hold the same value: ACK when it is not the agreed one yet, else KEEP.
 * Both changed to different values: the younger change wins, by the ages
 * at the moment of the decision.  An age that is not known (the node's
 * RCNODE_AGE_NONE, the panel's UINT32_MAX: a change from before its own
 * start) is older than any known one.  Equal ages and two unknown ages go
 * to the node: its value is the one its part measures with.  A known
 * panel age saturates at 65,534s, where the node's shunt_age_s does, so
 * two changes older than 18.2h count as equal.
 *
 * @param panel        The panel's setting, µΩ.
 * @param node         The node's shunt in force, µΩ.
 * @param agreed       The node's shunt_agreed, µΩ.
 * @param node_age_s   The node's shunt_age_s.
 * @param panel_age_ms The time since the panel's setting changed, ms;
 *                     UINT32_MAX for not known.
 * @return The action.
 */
rcnode_sync_t rcnode_shunt_sync(uint16_t panel, uint16_t node,
                                uint16_t agreed, uint16_t node_age_s,
                                uint32_t panel_age_ms);

/* --------------------------------------------------------- arithmetic */

/**
 * @brief Packets lost between two sequence numbers.
 *
 * @param prev The last sequence number taken.
 * @param now The sequence number just taken.
 * @return 0 for consecutive numbers, up to 255 across the wrap.
 */
uint8_t rcnode_seq_lost(uint8_t prev, uint8_t now);

/**
 * @brief The signed time from @p earlier to @p later on the node's clock,
 * across the wrap at 2^32µs.
 *
 * @param later The later t_node.
 * @param earlier The earlier t_node.
 * @return µs; correct while the two are less than 2^31µs (35.8min) apart.
 */
int32_t rcnode_t_diff(uint32_t later, uint32_t earlier);

/**
 * @brief A 40-bit two's complement value, sign-extended.
 *
 * @param raw The value in bits 39-0; higher bits are ignored.
 * @return -2^39 to 2^39 - 1.
 */
int64_t rcnode_sext40(uint64_t raw);

/**
 * @brief ENERGY's increase from @p prev to @p now, across the 40-bit wrap.
 *
 * @param prev The earlier ENERGY.
 * @param now The later ENERGY.
 * @return The steps counted, 0 to 2^40 - 1.
 */
uint64_t rcnode_energy_delta(uint64_t prev, uint64_t now);

/**
 * @brief CHARGE's change from @p prev to @p now, across the 40-bit wrap.
 *
 * @param prev The earlier CHARGE.
 * @param now The later CHARGE.
 * @return The signed steps, -2^39 to 2^39 - 1.
 */
int64_t rcnode_charge_delta(uint64_t prev, uint64_t now);

/**
 * @brief Whether the accumulators restarted from @p prev to @p now: the
 * panel's rule before it takes a difference.
 *
 * A restart is a change of epoch, or a fall in ENERGY under the same epoch.
 * ENERGY only rises while the part counts (it integrates the magnitude of
 * the power), and 2^40 steps of 20mJ, 22GJ, are no wrap a bench reaches, so
 * a fall is a reset the node had not seen when it read the registers.
 * CHARGE is not used: it falls whenever the current flows back into the
 * pack.  Without RCNODE_AF_ENERGY_OK in both packets there is nothing to
 * compare and the answer is false.
 *
 * @param prev The earlier accumulator packet.
 * @param now The later one.
 * @return true when the counts restarted: the panel takes @p now as a new
 * start, not as a difference.
 */
bool rcnode_acc_restarted(const rcnode_pwr_acc_t *prev,
                          const rcnode_pwr_acc_t *now);

/**
 * @brief Whether a notification of @p len bytes fits a link's ATT
 * (attribute protocol) MTU (maximum transmission unit): the MTU less the
 * 3-byte header.  A longer one is cut by the stack without an error.
 *
 * @param mtu The link's ATT MTU; 0 for no link.
 * @param len The packet's length.
 * @return true when it fits.
 */
bool rcnode_fits_mtu(uint16_t mtu, size_t len);

/**
 * @brief A bus voltage in 2mV steps, rounded, clamped to 0 and 65535.
 *
 * @param uv The voltage, µV.
 * @return The field value.
 */
uint16_t rcnode_v_field(int32_t uv);

/* ---------------------------------------------- power window reducer */

/** @brief One sample of the power node: a current and a bus voltage. */
typedef struct {
    bool    ok;      /**< both reads succeeded */
    int8_t  clip;    /**< the current: -1 at the bottom, 1 at the top, 0 a value */
    int32_t i_ua;    /**< µA, when clip is 0 */
    int32_t v_uv;    /**< µV */
} rcnode_sample_t;

/** @brief The window being filled. */
typedef struct {
    uint64_t idx;     /**< the window's number: t / RCNODE_WIN_US */
    bool     open;    /**< a sample has been taken */
    uint8_t  flags;   /**< RCNODE_WF_* gathered */
    uint8_t  n;       /**< samples read */
    uint8_t  ni;      /**< current samples that are not clipped */
    int64_t  i_sum;   /**< µA */
    int32_t  i_max;   /**< µA */
    uint64_t v_sum;   /**< 2mV steps */
    uint16_t v_min;   /**< 2mV steps */
} rcnode_win_t;

/**
 * @brief An empty reducer.
 *
 * @param w The reducer.
 */
void rcnode_win_init(rcnode_win_t *w);

/**
 * @brief Take one sample.  A sample in a later window closes the window
 * being filled first; windows without a sample between them are not sent.
 *
 * @param w The reducer.
 * @param t_us The sample's time, µs on a 64-bit clock that does not wrap.
 * @param s The sample.
 * @param keep_flags RCNODE_WF_ONLINE and RCNODE_WF_RUN as they stand now,
 * written into the window that closes; other bits are ignored.
 * @param out Receives the closed window, with t_node its end cut to 32 bits
 * and seq 0 (the sender numbers it).
 * @return true when a window closed into @p out.
 */
bool rcnode_win_add(rcnode_win_t *w, uint64_t t_us, const rcnode_sample_t *s,
                    uint8_t keep_flags, rcnode_pwr_win_t *out);

/** @brief The extremes since the RUN marker. */
typedef struct {
    uint8_t  tag;      /**< the last RUN tag */
    uint8_t  flags;    /**< RCNODE_RF_* */
    int32_t  i_max;    /**< µA */
    uint16_t v_min;    /**< 2mV steps */
    uint32_t windows;  /**< windows taken */
} rcnode_run_t;

/**
 * @brief Restart the extremes under a new tag.
 *
 * @param r The extremes.
 * @param tag The RUN write's tag.
 */
void rcnode_run_mark(rcnode_run_t *r, uint8_t tag);

/**
 * @brief Take a closed window into the extremes.
 *
 * @param r The extremes.
 * @param w The window.
 */
void rcnode_run_take(rcnode_run_t *r, const rcnode_pwr_win_t *w);

/**
 * @brief One sampler step's part of the extremes: the window that closed in
 * the step first, then a RUN marker taken in the step.  A window closed
 * with the marker is a window from before it and never enters the new run.
 *
 * @param r The extremes.
 * @param closed The window that closed in the step, NULL for none.
 * @param tag The RUN tag taken in the step, 1 to 255; 0 or less for none.
 */
void rcnode_run_step(rcnode_run_t *r, const rcnode_pwr_win_t *closed, int tag);

/* ------------------------------------------------------- advertising */

/** @brief The company identifier in the manufacturer data: 0xFFFF, the
 *  value the Bluetooth SIG leaves for tests and for no registered company. */
#define RCNODE_COMPANY 0xFFFFu
/** @brief A name: "rcbench-pwr-XXXX" + NUL. */
#define RCNODE_NAME_MAX 17u
/** @brief Advertising data the node sends, bytes: flags, the 128-bit service
 *  UUID, manufacturer data. */
#define RCNODE_ADV_LEN  29u
/** @brief The scan response: the complete name, rcnode_name()'s or the
 *  node's own of RCNODE_UNAME_MAX (16) characters at most. */
#define RCNODE_RSP_LEN  18u

/**
 * @brief The node's name: "rcbench-pwr-" or "rcbench-bal-" and the two
 * bytes of the address printed last, addr[1] and addr[0], in upper-case
 * hex ("7C:DF:A1:12:34:56" gives "rcbench-pwr-3456").
 *
 * @param role RCNODE_ROLE_*.
 * @param addr The address, least significant byte first.
 * @param out Receives the name, RCNODE_NAME_MAX bytes.
 * @return true; false for an unknown role or a NULL argument.
 */
bool rcnode_name(uint8_t role, const uint8_t addr[6], char out[RCNODE_NAME_MAX]);

/**
 * @brief The advertising data: flags 0x06, the service's 128-bit UUID in a
 * complete list, and the manufacturer data RCNODE_COMPANY, 'r', 'c',
 * RCNODE_PROTO, role.
 *
 * The UUID travels in the advertising itself, as the M5Stack Dial's does: a
 * central that scans with duplicate filtering lists the node from its first
 * report, whether or not a scan response merges.
 *
 * @param role RCNODE_ROLE_*.
 * @param addr The address, least significant byte first.
 * @param out Receives RCNODE_ADV_LEN bytes.
 * @param cap The buffer's size.
 * @return RCNODE_ADV_LEN, 0 for an unknown role, a small buffer or a NULL argument.
 */
size_t rcnode_adv_build(uint8_t role, const uint8_t addr[6], uint8_t *out,
                        size_t cap);

/**
 * @brief The scan response: the complete name (rcnode_name()).
 *
 * @param role RCNODE_ROLE_*.
 * @param addr The address, least significant byte first.
 * @param out Receives RCNODE_RSP_LEN bytes.
 * @param cap The buffer's size.
 * @return RCNODE_RSP_LEN, 0 for an unknown role, a small buffer or a NULL
 * argument.
 */
size_t rcnode_rsp_build(uint8_t role, const uint8_t addr[6], uint8_t *out,
                        size_t cap);

/**
 * @brief The scan response with the node's own name: the complete name is
 * @p uname when rcnode_uname_ok() takes it and it is not "", else
 * rcnode_name()'s.  A central built before the node's own name lists the
 * node by the manufacturer data and shows the name as it comes.
 *
 * @param role RCNODE_ROLE_*.
 * @param addr The address, least significant byte first.
 * @param uname The node's own name, NULL or "" for none.
 * @param out Receives 2 bytes and the name's length, RCNODE_RSP_LEN at most.
 * @param cap The buffer's size, RCNODE_RSP_LEN or more.
 * @return The bytes written, 0 for an unknown role, a small buffer or a
 * NULL argument.
 */
size_t rcnode_rsp_build_named(uint8_t role, const uint8_t addr[6],
                              const char *uname, uint8_t *out, size_t cap);

/**
 * @brief The role a node's name names: "rcbench-pwr-", "rcbench-bal-",
 * "rcbench-srv-" or "rcbench-ang-" at its start.
 *
 * @param name The name, NUL-terminated; NULL names none.
 * @return RCNODE_ROLE_*, 0 for another name.
 */
uint8_t rcnode_name_role(const char *name);

/**
 * @brief The role a report's advertising or scan response names: the
 * manufacturer data first, else a name "rcbench-pwr-", "rcbench-bal-",
 * "rcbench-srv-" or "rcbench-ang-", else the service UUID with no role (0
 * returned with true).
 *
 * @param ad The AD (advertising data) bytes.
 * @param len Their count.
 * @param role Receives RCNODE_ROLE_*, or 0 when only the service UUID tells.
 * @return true when the report is an rcbench node's; false otherwise, and
 * for a structure whose length runs past the end.
 */
bool rcnode_adv_match(const uint8_t *ad, size_t len, uint8_t *role);

/**
 * @brief The role a report's manufacturer data names, without the name's
 * or the service UUID's fallback of rcnode_adv_match(): a scan lists a node
 * by it, never by a name alone.
 *
 * @param ad The AD (advertising data) bytes.
 * @param len Their count.
 * @return RCNODE_ROLE_POWER, RCNODE_ROLE_BALANCE, RCNODE_ROLE_SERVO or
 * RCNODE_ROLE_ANGLE; 0 without the rcnode manufacturer data, for a
 * structure whose length runs past the end, or for NULL.
 */
uint8_t rcnode_adv_maker_role(const uint8_t *ad, size_t len);

#ifdef __cplusplus
}
#endif
