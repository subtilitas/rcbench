/**
 * @file rpbb_fault.h
 * @brief Fault policy of the rpbb board: which condition stops what, the
 *        latch, its release, the TPS55285 STATUS fault bits, the core 1
 *        heartbeat and the start state after a reset.
 *
 * Policy (owner decision D4, TPS55285-like):
 *
 * - Every fault latches both converters off: all four legs' OE high,
 *   PWM compare 0, DAC trip levels to the tripped code, and the MODE.OE
 *   bit of both converters cleared (rpbb_fault_take_latch()).  Only a
 *   host write of OE = 1 releases the latch (rpbb_fault_release()), and
 *   only when no cause is present any more.
 * - The one exception is braking overvoltage: VOUT_PRE above 115% of the
 *   target while the converter's current demand already sits at its
 *   lower clamp, i.e. energy pushed in from the load.  That converter
 *   alone stops switching and sets STATUS.OVP; it resumes below
 *   115% - 2.3% = 112.7% of the target, as SLVSI72A 6.3.15 describes.
 *   The other converter runs on.  Every latching cause of that
 *   converter is checked first: reverse current or a trip in the same
 *   tick latches.
 *
 * Faults, checked once per control tick (9.973us), thresholds strict:
 *
 * | Cause      | Condition                                            |
 * |------------|------------------------------------------------------|
 * | TRIP_I/V   | comparator trip line high, trip levels written, converter enabled |
 * | OVP        | VOUT_PRE > 115% of target (floor 1.0V), demand not at its lower clamp |
 * | VIN_OV     | VIN > 22.5V, always                                  |
 * | VIN_UV     | VIN < 4.4V while a converter is enabled              |
 * | SCP        | after soft start, demand at its upper clamp, VOUT_PRE < 0.8V |
 * | OTP        | stage NTC above 110.0C, always                       |
 * | NTC        | stage NTC below -30.0C (open sensor) while enabled   |
 * | REVERSE    | IL < -1.5A while enabled (FPWM 1 clamps at -1.0A)   |
 * | ADC        | the ADC sequence is lost                             |
 * | MODEL      | mailbox or register model check failed               |
 * | DAC        | 3 limit DAC read-backs in a row failed while running (rpbb_fault_raise()) |
 * | HEARTBEAT  | core 1 heartbeat unchanged for 1ms (rpbb_hb_check()) |
 *
 * The comparator outputs on the board are not latched and the MCP4728
 * starts at code 0, which holds every trip line high until the firmware
 * writes the trip levels.  A trip line therefore counts only while the
 * converter is enabled and its levels are written (trips_armed).  The
 * hardware VLIM trip is always a fault, so its level has to sit above
 * the 115% firmware threshold for the braking exception to act.
 *
 * A heartbeat or model fault means the firmware itself is in doubt (core
 * 1 stalled, a mailbox or register model check failed): its latch ends
 * only with a reset, never with a host write, also when it follows a
 * latch of another cause.
 *
 * An open NTC reads -40.0C (rpbb_scale.h); any reading below -30.0C
 * counts as open.  A converter whose NTC is open does not start, and a
 * running one latches.
 *
 * Release (host writes OE = 1) also needs: VIN 4.6V to 21.6V (UVLO and
 * the 0.9V input OVP hysteresis), both NTCs at or
 * below 90.0C (20C hysteresis), the ADC sequence and the model checks
 * good, and on the converter written: its NTC at or above -30.0C.  An
 * output above 115% of the new target does not refuse the start (owner
 * decision 2026-12-05, as a TPS55285): the soft start ramps down from
 * the measured output, and a release ends a braking stop.
 *
 * Start state: the board fits no default-OE strap, so after every reset
 * (power-on, watchdog, brown-out) both converters start off with OE 0.
 * The reset cause is kept for the console.
 *
 * Plain C11, no SDK header.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_FAULT_H
#define RPBB_FAULT_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Converters on the board. */
#define RPBB_CONVERTERS 2u

/** @brief Thresholds; units in the names, comparisons strict. */
#define RPBB_OVP_PCT 115         /**< output OVP, % of target */
#define RPBB_OVP_RESUME_PM 1127  /**< braking OVP resume, per mille of target */
#define RPBB_OVP_FLOOR_MV 1000   /**< OVP threshold never under this */
#define RPBB_VIN_OV_MV 22500     /**< input OVP */
#define RPBB_VIN_OV_RELEASE_MV 21600 /**< release at or below */
#define RPBB_VIN_UV_MV 4400      /**< input UVLO, falling */
#define RPBB_VIN_START_MV 4600   /**< input UVLO, rising: release at or above */
#define RPBB_SCP_MV 800          /**< short circuit: VOUT_PRE under this */
#define RPBB_OTP_DC 1100         /**< stage temperature, 0.1C */
#define RPBB_OTP_RELEASE_DC 900  /**< release at or below, 0.1C */
#define RPBB_NTC_OPEN_DC (-300)  /**< NTC open: reading under this, 0.1C */
#define RPBB_REVERSE_MA (-1500)  /**< inductor current under this */
#define RPBB_HB_TIMEOUT_US 1000u /**< core 1 heartbeat timeout */

/** @brief TPS55285 STATUS bit 7: short circuit. */
#define RPBB_STATUS_SCP 0x80u
/** @brief TPS55285 STATUS bit 6: output current limit. */
#define RPBB_STATUS_OCP 0x40u
/** @brief TPS55285 STATUS bit 5: output overvoltage. */
#define RPBB_STATUS_OVP 0x20u
/** @brief TPS55285 STATUS bit 4: thermal shutdown. */
#define RPBB_STATUS_TSD 0x10u

/** @brief Fault causes; the first one of a latch is kept. */
typedef enum {
    RPBB_FAULT_NONE = 0,  /**< no fault */
    RPBB_FAULT_TRIP_I,    /**< current comparator trip */
    RPBB_FAULT_TRIP_V,    /**< voltage comparator trip */
    RPBB_FAULT_OVP,       /**< output overvoltage, not braking */
    RPBB_FAULT_VIN_OV,    /**< input overvoltage */
    RPBB_FAULT_VIN_UV,    /**< input undervoltage */
    RPBB_FAULT_SCP,       /**< short circuit */
    RPBB_FAULT_OTP,       /**< stage overtemperature */
    RPBB_FAULT_REVERSE,   /**< reverse inductor current */
    RPBB_FAULT_ADC,       /**< ADC sequence lost */
    RPBB_FAULT_MODEL,     /**< mailbox or register model check */
    RPBB_FAULT_HEARTBEAT, /**< core 1 heartbeat stopped */
    RPBB_FAULT_NTC,       /**< stage NTC open */
    RPBB_FAULT_DAC,       /**< limit DAC read-back failed 3 times in a row */
} rpbb_fault_cause_t;

/** @brief Cause of the last reset. */
typedef enum {
    RPBB_RESET_POWER_ON = 0, /**< power-on reset */
    RPBB_RESET_WATCHDOG,     /**< watchdog reset */
    RPBB_RESET_BROWN_OUT,    /**< brown-out reset */
    RPBB_RESET_OTHER,        /**< any other reset */
} rpbb_reset_t;

/** @brief One converter's inputs for a tick. */
typedef struct {
    bool enabled;     /**< host OE = 1 and started */
    bool trips_armed; /**< DAC trip levels written */
    bool soft_start;  /**< soft-start ramp running */
    bool at_max;      /**< current demand at its upper clamp */
    bool at_min;      /**< current demand at its lower clamp */
    bool limiting;    /**< IOUT_LIMIT clamp in force (STATUS.OCP) */
    bool trip_i;      /**< TRIP_I line high */
    bool trip_v;      /**< TRIP_V line high */
    int32_t vpre_mv;  /**< VOUT_PRE, mV */
    int32_t target_mv; /**< output voltage target, mV; while the converter
                            is off, the target it starts to */
    int32_t il_ma;    /**< inductor current, mA */
    int32_t temp_dc;  /**< stage NTC, 0.1C */
} rpbb_fault_conv_in_t;

/** @brief Board inputs for a tick. */
typedef struct {
    rpbb_fault_conv_in_t c[RPBB_CONVERTERS]; /**< per converter */
    int32_t vin_mv;   /**< VIN, mV */
    bool adc_ok;      /**< ADC sequence running */
    bool model_ok;    /**< mailbox and register model checks good */
} rpbb_fault_in_t;

/** @brief Fault state of the board. */
typedef struct {
    bool latched;                       /**< all outputs latched off */
    bool latch_event;                   /**< a latch not yet taken */
    bool reset_only;                    /**< only a reset ends the latch */
    rpbb_fault_cause_t cause;           /**< first cause of the latch */
    uint8_t cause_conv;                 /**< its converter, or 0xFF */
    bool ovp_stop[RPBB_CONVERTERS];     /**< braking OVP stop */
    uint8_t status[RPBB_CONVERTERS];    /**< STATUS fault bits not yet read */
    rpbb_fault_in_t last;               /**< inputs of the last tick */
    bool have_last;                     /**< last holds a tick */
    rpbb_reset_t reset_cause;           /**< cause of the last reset */
} rpbb_fault_t;

/** @brief Core 1 heartbeat monitor, run on core 0. */
typedef struct {
    uint32_t count;   /**< last heartbeat count seen */
    uint32_t since_us; /**< time of its last change */
    bool ok;          /**< heartbeat advancing */
} rpbb_hb_t;

/**
 * @brief Start state after a reset: nothing latched, both converters off,
 *        no braking stop, STATUS bits 0.
 * @param f     fault state
 * @param cause reset cause, kept
 */
void rpbb_fault_init(rpbb_fault_t *f, rpbb_reset_t cause);

/**
 * @brief MODE.OE of a converter after a reset: 0 for every cause (no
 *        default-OE strap on the board).
 * @param cause reset cause
 * @return false
 */
bool rpbb_fault_start_oe(rpbb_reset_t cause);

/**
 * @brief Check one tick's inputs: latch faults, run the braking OVP stop
 *        and resume, collect STATUS bits.
 * @param f  fault state
 * @param in inputs
 */
void rpbb_fault_step(rpbb_fault_t *f, const rpbb_fault_in_t *in);

/**
 * @brief Latch all outputs off for a cause found outside rpbb_fault_step()
 *        (trip interrupt, heartbeat monitor).  A latch already in force
 *        keeps its first cause.
 * @param f     fault state
 * @param cause cause
 * @param conv  converter index, or 0xFF for the board
 */
void rpbb_fault_raise(rpbb_fault_t *f, rpbb_fault_cause_t cause, uint8_t conv);

/**
 * @brief Whether a converter may switch: not latched and not in a braking
 *        OVP stop.  The caller also needs the converter enabled.
 * @param f    fault state
 * @param conv converter index
 * @return true when its legs may leave OE high
 */
bool rpbb_fault_may_switch(const rpbb_fault_t *f, uint8_t conv);

/**
 * @brief Take a new latch once: the caller then clears MODE.OE of both
 *        converters, sets all four OE lines high, compares to 0 and the
 *        DAC to the tripped code.
 * @param f fault state
 * @return true once per latch
 */
bool rpbb_fault_take_latch(rpbb_fault_t *f);

/**
 * @brief A host write of MODE.OE = 1 on @p conv: release the latch when no
 *        input or temperature cause is present in the last tick's inputs;
 *        the output voltage of @p conv does not count.
 * @param f    fault state
 * @param conv converter index
 * @return true when @p conv may start (latch released or none)
 */
bool rpbb_fault_release(rpbb_fault_t *f, uint8_t conv);

/**
 * @brief Read the STATUS fault bits of @p conv and clear them; a cause
 *        still present in the last tick sets its bit again.
 * @param f    fault state
 * @param conv converter index
 * @return SCP, OCP, OVP, TSD bits as STATUS[7:4]
 */
uint8_t rpbb_fault_take_status(rpbb_fault_t *f, uint8_t conv);

/**
 * @brief The STATUS fault bits whose cause is present in the last tick's
 *        inputs, without clearing anything.
 * @param f    fault state
 * @param conv converter index
 * @return SCP, OCP, OVP, TSD bits as STATUS[7:4]; 0 before the first tick
 */
uint8_t rpbb_fault_present(const rpbb_fault_t *f, uint8_t conv);

/**
 * @brief Start the heartbeat monitor at @p now_us with count @p count.
 * @param hb     monitor
 * @param now_us time, us (wraps at 2^32)
 * @param count  heartbeat count
 */
void rpbb_hb_init(rpbb_hb_t *hb, uint32_t now_us, uint32_t count);

/**
 * @brief Check the core 1 heartbeat.  Core 0 feeds the watchdog and
 *        toggles the HB line of the external monostable (10ms) only while
 *        this returns true.
 * @param hb     monitor
 * @param now_us time, us (wraps at 2^32)
 * @param count  heartbeat count core 1 advances every tick
 * @return false once the count has not changed for 1ms or more; it stays
 *         false (a heartbeat loss is a latched fault)
 */
bool rpbb_hb_check(rpbb_hb_t *hb, uint32_t now_us, uint32_t count);

#ifdef __cplusplus
}
#endif

#endif /* RPBB_FAULT_H */
