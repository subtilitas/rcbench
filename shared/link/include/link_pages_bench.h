/**
 * @file
 * @brief The BENCH page (0x20): the numbers of a motor run, read-only.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_LINK_PAGES_BENCH_H
#define RCBENCH_LINK_PAGES_BENCH_H

/**
 * @brief The first minor whose BENCH page sets flag bit 8,
 *        LINK_BN_RPM_MAX_OVER, while the peak speed is above 65,535rpm.
 *
 * An older IOmcu never sets the bit: its RPM_MAX of 65535 stands for
 * 65,535rpm or more, and the panel reads it as 65,535rpm.  An older panel
 * ignores the bit.
 */
#define LINK_MINOR_RPM_MAX_OVER 40u

/**
 * @brief The first minor whose BENCH page sets flag bit 9,
 *        LINK_BN_CURRENT_REV.
 *
 * An older IOmcu never sets the bit, and its CURRENT_CA reads 0 for any
 * current under 0.  An older panel ignores the bit and shows that 0.
 */
#define LINK_MINOR_CURRENT_REV 63u

/** @brief The current from which LINK_BN_CURRENT_REV is set, in 10mA: -0.5A
 *         and less. */
#define LINK_BN_REV_CA (-50)

/**
 * @brief The numbers, read-only.
 *
 * Fixed-point rather than floats: a register is 16 bits, and the scale is
 * part of the contract between the two firmwares.
 *
 * The peaks are tracked here rather than on the panel: the IOmcu has
 * the fast samples and the panel sees one poll in fifty of them.
 */
enum {
    LINK_BN_VOLTAGE_CV   = 0,  /**< 10mV steps, 0..655.35V                */
    LINK_BN_CURRENT_CA   = 1,  /**< 10mA steps, 0..655.35A                */
    LINK_BN_POWER_W      = 2,  /**< watts                                  */
    LINK_BN_RPM          = 3,  /**< mechanical; 65535 with LINK_BN_RPM_OK
                                    clear above that */
    LINK_BN_TEMP_ESC_DC  = 4,  /**< 0.1C, signed -- read as int16_t        */
    LINK_BN_TEMP_MOT_DC  = 5,  /**< 0.1C, signed                           */
    LINK_BN_CHARGE_MAH   = 6,  /**< accumulated by the current monitor     */
    LINK_BN_ENERGY_DWH   = 7,  /**< 0.1Wh                                  */
    LINK_BN_VOLT_MIN_CV  = 8,  /**< sag: the lowest the bus went           */
    LINK_BN_CURR_MAX_CA  = 9,  /**< the highest current, 10mA steps */
    LINK_BN_POWER_MAX_W  = 10, /**< the highest power, W */
    LINK_BN_RPM_MAX      = 11, /**< the highest; above 65535
                                    LINK_BN_RPM_MAX_OVER */
    LINK_BN_FLAGS        = 12, /**< a bitmap of link_bench_flag_t          */
    LINK_BN_COUNT        = 13,
};

/** @brief What the IOmcu says about the numbers it is sending. */
typedef enum {
    LINK_BN_VOLTAGE_OK = 1u << 0, /**< a sensor answered; else the field is 0 */
    LINK_BN_CURRENT_OK = 1u << 1,
    LINK_BN_RPM_OK     = 1u << 2,
    /**
     * @brief The ESC's own temperature.
     *
     * Its meaning changed at protocol 3.0: before that it validated both
     * temperature fields, which is why the change is a major and not an
     * added bit.  An IOmcu that sets it and leaves temp_motor at zero
     * would have told a 2.x panel that a motor it cannot measure is at 0C.
     */
    LINK_BN_TEMP_OK    = 1u << 3,
    /**
     * @brief The motor's temperature, which is a different sensor.
     *
     * Separate because the two arrive from different places and one of them
     * usually does not arrive at all: an ESC reports its own temperature over
     * extended DShot telemetry and knows nothing about the motor it is
     * driving.  One flag for both would show a motor at 0C whenever an ESC
     * reported its own.
     */
    LINK_BN_TEMP_MOT_OK = 1u << 4,
    /**
     * @brief Voltage, current and power are the INA228's (protocol 4.7), not
     * the ESC's telemetry, which the SENSE page then carries.
     */
    LINK_BN_SENSED     = 1u << 5,
    /**
     * @brief CHARGE_MAH and ENERGY_DWH are the INA228's accumulators, cleared
     * at this run's arm, with the part answering throughout (protocol 4.7).
     *
     * Clear, the two registers count nothing the panel can use, and it counts
     * its own from the current.
     */
    LINK_BN_TOTALS_OK  = 1u << 6,
    /**
     * @brief The numbers are modelled, not measured.
     *
     * Identifies simulated bench data. The panel uses its local simulator
     * when the link is down and marks the display with a watermark. The
     * current IOmcu reports available measurements and never sets this flag;
     * missing measurements have their validity bits cleared.
     */
    LINK_BN_SIMULATED  = 1u << 7,
    /**
     * @brief The peak speed is above RPM_MAX's ceiling (protocol 4.40):
     * RPM_MAX reads 65535 as a bound, not a reading.
     *
     * Clear with RPM_MAX at 65535, the peak is 65,535rpm.  An older IOmcu
     * never sets it.
     */
    LINK_BN_RPM_MAX_OVER = 1u << 8,
    /**
     * @brief The INA228's current flows backwards, -0.5A or less (protocol
     * 4.63): CURRENT_CA and POWER_W read 0, which is no reading.
     *
     * The two registers carry no sign.  CURRENT_OK stays set beside the bit:
     * the part answers, and what asks whether it does gets a yes.
     */
    LINK_BN_CURRENT_REV = 1u << 9,
} link_bench_flag_t;

#endif /* RCBENCH_LINK_PAGES_BENCH_H */
