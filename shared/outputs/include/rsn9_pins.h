/**
 * @file
 * @brief The rsn9 carrier (board 4): an RP2354B soldered on the carrier of
 *        the remote servo node, its pins and the arithmetic of its two
 *        analogue inputs.
 *
 * The catalogue and the role pins are in shared/outputs/out_board_rsn9.c;
 * these are every pin the IOmcu image built with IOMCU_BOARD=rsn9 drives or
 * reads (firmware/iomcu/src/iomcu_rsn9_hw.c).  The source is the rsn9
 * integration notes, section 10.1 (pin map and the rules F1 to F13).
 *
 *   S1 to S9          GPIO 20, 16, 18, 24, 22, 26, 28, 30, 32: PWM slices
 *                     2, 0, 1, 4, 3, 5, 6, 7, 8, channel A
 *   IN1 to IN9        one GPIO above each output
 *   I2C0 SCL, SDA     GPIO 1, 4: INA3221 0x40 to 0x42, HUSB238 0x08, the
 *                     J826 sensor module at 0x44 or above
 *   UART0 TX, RX      GPIO 2, 3 (UART aux function): the ES3C28P
 *   PORT_EN1 to 9     GPIO 5, 7, 8, 9, 10, 11, 12, 13, 14
 *   CRIT_N            GPIO 6
 *   LED_STATUS        GPIO 15, active high
 *   I2C1 SDA, SCL     GPIO 34, 39: the TPS55285 at 0x75 only
 *   RAIL_EN           GPIO 35
 *   TPS_INT_N         GPIO 36
 *   HB_MCU            GPIO 37: HEARTBEAT through 22kΩ
 *   VIN_SENSE         GPIO 42, ADC input 2
 *   RAIL_SENSE        GPIO 46, ADC input 6
 *   SW_FITTED         GPIO 47: low on a carrier with the port switches
 *   not connected     GPIO 0, 38, 40, 41, 43, 44, 45
 *
 * Pure C: the inline functions are host-tested (test_board_fix_rsn9).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RCBENCH_RSN9_PINS_H
#define RCBENCH_RSN9_PINS_H

#include <stdbool.h>
#include <stdint.h>

/** @brief I2C0 SCL: INA3221s, HUSB238, J826. */
#define RSN9_PIN_I2C0_SCL  1u
/** @brief UART0 TX to the ES3C28P (UART aux function, F11). */
#define RSN9_PIN_UART_TX   2u
/** @brief UART0 RX from the ES3C28P (UART aux function, F11). */
#define RSN9_PIN_UART_RX   3u
/** @brief I2C0 SDA. */
#define RSN9_PIN_I2C0_SDA  4u
/** @brief CRIT_N: the INA3221s' Critical pins wired together; 10kΩ
 *         pull-up to +3V3, low while one holds its alert. */
#define RSN9_PIN_CRIT_N    6u
/** @brief LED_STATUS, active high. */
#define RSN9_PIN_LED       15u
/** @brief I2C1 SDA: the TPS55285; pull-ups on the converter's own supply. */
#define RSN9_PIN_I2C1_SDA  34u
/** @brief RAIL_EN, the converter's gate input; 100kΩ pull-down (R408). */
#define RSN9_PIN_RAIL_EN   35u
/** @brief TPS_INT_N: low on a converter fault. */
#define RSN9_PIN_TPS_INT_N 36u
/** @brief HB_MCU: the display's HEARTBEAT (IO21) through 22kΩ (R213). */
#define RSN9_PIN_HEARTBEAT 37u
/** @brief I2C1 SCL. */
#define RSN9_PIN_I2C1_SCL  39u
/** @brief VIN_SENSE: VIN through 33kΩ over 4.7kΩ. */
#define RSN9_PIN_VIN_SENSE 42u
/** @brief RAIL_SENSE: RAIL through 100kΩ over 33kΩ. */
#define RSN9_PIN_RAIL_SENSE 46u
/** @brief SW_FITTED: tied to GND on a carrier with the port switches. */
#define RSN9_PIN_SW_FITTED 47u

/** @brief The ADC input of VIN_SENSE (GPIO 42). */
#define RSN9_ADC_VIN       2u
/** @brief The ADC input of RAIL_SENSE (GPIO 46). */
#define RSN9_ADC_RAIL      6u

/** @brief The ports: SERVO OUT 1 to 9. */
#define RSN9_OUT_COUNT         9u

/** @brief S1 to S9 in channel order, as an array initialiser. */
#define RSN9_OUT_PINS_INIT { 20u, 16u, 18u, 24u, 22u, 26u, 28u, 30u, 32u }

/** @brief Bit g for each GPIO g of S1 to S9. */
#define RSN9_OUT_MASK                                                   \
    ((1ull << 16) | (1ull << 18) | (1ull << 20) | (1ull << 22)          \
     | (1ull << 24) | (1ull << 26) | (1ull << 28) | (1ull << 30)        \
     | (1ull << 32))

/**
 * @brief Bit g for each GPIO g that no page may name: every GPIO but S1 to
 *        S9 and the sensor bus I2C0 (SDA GPIO 4, SCL GPIO 1).
 *
 * It is what outbind_reserved_mask() returns for board 4, and the IOmcu
 * image reserves it at boot (IOMCU_RESERVED_PINS).  The sensor bus is in
 * the free set: the SENSE page's pins are checked against the reserved
 * set, and a mask that holds GPIO 1 or GPIO 4 refuses the stored map.
 */
#define RSN9_RESERVED_MASK                                              \
    (~(RSN9_OUT_MASK | (1ull << RSN9_PIN_I2C0_SDA)                      \
       | (1ull << RSN9_PIN_I2C0_SCL)))

/** @brief The INA3221s on I2C0, 0x40 to 0x42: ports 1 to 3, 4 to 6, 7 to
 *         9, CH1 to CH3 each. */
#define RSN9_INA_COUNT     3u
/** @brief Each port's shunt, 0.1mΩ: 20mΩ (RSN9_SHUNT_UOHM, rsn9_rail.h). */
#define RSN9_SHUNT_DMOHM   200u

/** @brief The GPIOs of the RP2354B: 0 to 47. */
#define RSN9_GPIOS         48u

/** @brief Bit g for each GPIO g that is not connected. */
#define RSN9_NC_MASK                                                    \
    ((1ull << 0) | (1ull << 38) | (1ull << 40) | (1ull << 41)           \
     | (1ull << 43) | (1ull << 44) | (1ull << 45))

/**
 * @brief Servo output @p k's GPIO.
 *
 * @param k  Channel 0 to 8 (S1 to S9).
 * @return   The GPIO; 0xFF past S9.
 */
static inline uint8_t rsn9_out_pin(unsigned k)
{
    static const uint8_t pins[RSN9_OUT_COUNT] = RSN9_OUT_PINS_INIT;
    return (k < RSN9_OUT_COUNT) ? pins[k] : (uint8_t)0xFFu;
}

/**
 * @brief Receiver input @p k's GPIO: one above its output.
 *
 * @param k  Channel 0 to 8 (IN1 to IN9).
 * @return   The GPIO; 0xFF past IN9.
 */
static inline uint8_t rsn9_in_pin(unsigned k)
{
    return (k < RSN9_OUT_COUNT) ? (uint8_t)(rsn9_out_pin(k) + 1u) : (uint8_t)0xFFu;
}

/**
 * @brief PORT_EN @p k's GPIO: GPIO 5 for port 1, GPIO 7 to 14 for ports 2
 *        to 9 (GPIO 6 is CRIT_N).
 *
 * @param k  Port 0 to 8.
 * @return   The GPIO; 0xFF past port 9.
 */
static inline uint8_t rsn9_port_en_pin(unsigned k)
{
    if (k >= RSN9_OUT_COUNT) {
        return 0xFFu;
    }
    return (k == 0u) ? 5u : (uint8_t)(6u + k);
}

/* ------------------------------------------------- the analogue inputs */

/** @brief ADC full scale, counts. */
#define RSN9_ADC_COUNTS    4096u
/** @brief ADC_AVDD, the ADC's reference, mV: the typical of
 *         (3.16, 3.31, 3.42)V (+3V3 through 33Ω). */
#define RSN9_ADC_AVDD_MV   3310u
/** @brief VIN divider: (33kΩ + 4.7kΩ) over 4.7kΩ, numerator. */
#define RSN9_VIN_DIV_NUM   37700u
/** @brief VIN divider, denominator. */
#define RSN9_VIN_DIV_DEN   4700u
/** @brief RAIL divider: (100kΩ + 33kΩ) over 33kΩ, numerator. */
#define RSN9_RAIL_DIV_NUM  133u
/** @brief RAIL divider, denominator. */
#define RSN9_RAIL_DIV_DEN  33u

/** @brief F1: the lowest VIN the rail may run from, mV. */
#define RSN9_VIN_CUT_MV    8000u
/** @brief F13: the highest RAIL before RAIL_EN goes low, mV. */
#define RSN9_RAIL_CUT_MV   9000u

/** @brief The lowest VIN_SENSE count that reads RSN9_VIN_CUT_MV or more:
 *         1235.  A count under it is VIN under 8.0V. */
#define RSN9_VIN_OK_RAW                                                   \
    ((uint16_t)(((uint64_t)RSN9_VIN_CUT_MV * RSN9_ADC_COUNTS              \
                 * RSN9_VIN_DIV_DEN                                       \
                 + (uint64_t)RSN9_ADC_AVDD_MV * RSN9_VIN_DIV_NUM - 1u)    \
                / ((uint64_t)RSN9_ADC_AVDD_MV * RSN9_VIN_DIV_NUM)))

/** @brief The highest RAIL_SENSE count that reads RSN9_RAIL_CUT_MV or
 *         less: 2763.  A count above it is RAIL over 9.0V. */
#define RSN9_RAIL_MAX_RAW                                                 \
    ((uint16_t)(((uint64_t)RSN9_RAIL_CUT_MV * RSN9_ADC_COUNTS             \
                 * RSN9_RAIL_DIV_DEN)                                     \
                / ((uint64_t)RSN9_ADC_AVDD_MV * RSN9_RAIL_DIV_NUM)))

/**
 * @brief VIN from a VIN_SENSE count.
 *
 * @param raw  12-bit count.
 * @return     mV; 26543 at full scale.
 */
static inline uint16_t rsn9_vin_mv(uint16_t raw)
{
    return (uint16_t)(((uint64_t)(raw & 0x0FFFu) * RSN9_ADC_AVDD_MV
                       * RSN9_VIN_DIV_NUM)
                      / ((uint64_t)RSN9_ADC_COUNTS * RSN9_VIN_DIV_DEN));
}

/**
 * @brief RAIL from a RAIL_SENSE count.
 *
 * @param raw  12-bit count.
 * @return     mV; 13337 at full scale.
 */
static inline uint16_t rsn9_rail_mv(uint16_t raw)
{
    return (uint16_t)(((uint64_t)(raw & 0x0FFFu) * RSN9_ADC_AVDD_MV
                       * RSN9_RAIL_DIV_NUM)
                      / ((uint64_t)RSN9_ADC_COUNTS * RSN9_RAIL_DIV_DEN));
}

/** @brief The lowest ADC_AVDD a bring-up calibration takes, mV. */
#define RSN9_ADC_AVDD_MIN_MV 3160u
/** @brief The highest ADC_AVDD a bring-up calibration takes, mV. */
#define RSN9_ADC_AVDD_MAX_MV 3420u

/**
 * @brief VIN from a VIN_SENSE count at a measured ADC_AVDD.
 *
 * @param raw      12-bit count.
 * @param avdd_mv  ADC_AVDD, mV.
 * @return         mV.
 */
static inline uint16_t rsn9_vin_mv_at(uint16_t raw, uint16_t avdd_mv)
{
    return (uint16_t)(((uint64_t)(raw & 0x0FFFu) * avdd_mv * RSN9_VIN_DIV_NUM)
                      / ((uint64_t)RSN9_ADC_COUNTS * RSN9_VIN_DIV_DEN));
}

/**
 * @brief RAIL from a RAIL_SENSE count at a measured ADC_AVDD.
 *
 * @param raw      12-bit count.
 * @param avdd_mv  ADC_AVDD, mV.
 * @return         mV.
 */
static inline uint16_t rsn9_rail_mv_at(uint16_t raw, uint16_t avdd_mv)
{
    return (uint16_t)(((uint64_t)(raw & 0x0FFFu) * avdd_mv * RSN9_RAIL_DIV_NUM)
                      / ((uint64_t)RSN9_ADC_COUNTS * RSN9_RAIL_DIV_DEN));
}

/**
 * @brief The lowest VIN_SENSE count that reads 8.0V or more at a measured
 *        ADC_AVDD: RSN9_VIN_OK_RAW at RSN9_ADC_AVDD_MV.
 *
 * @param avdd_mv  ADC_AVDD, mV; 0 counts as RSN9_ADC_AVDD_MV.
 * @return         The count.
 */
static inline uint16_t rsn9_vin_ok_raw_at(uint16_t avdd_mv)
{
    const uint64_t a = (avdd_mv == 0u) ? RSN9_ADC_AVDD_MV : avdd_mv;
    return (uint16_t)(((uint64_t)RSN9_VIN_CUT_MV * RSN9_ADC_COUNTS * RSN9_VIN_DIV_DEN
                       + a * RSN9_VIN_DIV_NUM - 1u)
                      / (a * RSN9_VIN_DIV_NUM));
}

/**
 * @brief The highest RAIL_SENSE count that reads 9.0V or less at a
 *        measured ADC_AVDD: RSN9_RAIL_MAX_RAW at RSN9_ADC_AVDD_MV.
 *
 * @param avdd_mv  ADC_AVDD, mV; 0 counts as RSN9_ADC_AVDD_MV.
 * @return         The count.
 */
static inline uint16_t rsn9_rail_max_raw_at(uint16_t avdd_mv)
{
    const uint64_t a = (avdd_mv == 0u) ? RSN9_ADC_AVDD_MV : avdd_mv;
    return (uint16_t)(((uint64_t)RSN9_RAIL_CUT_MV * RSN9_ADC_COUNTS * RSN9_RAIL_DIV_DEN)
                      / (a * RSN9_RAIL_DIV_NUM));
}

/** @brief Why the sampler took RAIL_EN low on its own. @{ */
#define RSN9_CUT_NONE      0u /**< no cut                                  */
#define RSN9_CUT_VIN_LOW   1u /**< F1: VIN under 8.0V                      */
#define RSN9_CUT_RAIL_HIGH 2u /**< F13: RAIL over 9.0V                     */
#define RSN9_CUT_WINDOW    4u /**< a flash window: no interrupt runs in it */
/** @} */

/**
 * @brief The sampler's judgement of one VIN and RAIL pair (F1, F13).
 *
 * @param vin_raw   VIN_SENSE count.
 * @param rail_raw  RAIL_SENSE count.
 * @return          RSN9_CUT_* bits; RSN9_CUT_NONE when the rail may run.
 */
static inline uint8_t rsn9_cut_of(uint16_t vin_raw, uint16_t rail_raw)
{
    uint8_t cut = RSN9_CUT_NONE;
    if ((vin_raw & 0x0FFFu) < RSN9_VIN_OK_RAW) {
        cut |= RSN9_CUT_VIN_LOW;
    }
    if ((rail_raw & 0x0FFFu) > RSN9_RAIL_MAX_RAW) {
        cut |= RSN9_CUT_RAIL_HIGH;
    }
    return cut;
}

/**
 * @brief The sampler's judgement of one pair against counts worked out
 *        for a measured ADC_AVDD (rsn9_vin_ok_raw_at(),
 *        rsn9_rail_max_raw_at()).
 *
 * @param vin_raw   VIN_SENSE count.
 * @param rail_raw  RAIL_SENSE count.
 * @param vin_ok    The lowest VIN_SENSE count of 8.0V.
 * @param rail_max  The highest RAIL_SENSE count of 9.0V.
 * @return          RSN9_CUT_* bits; RSN9_CUT_NONE when the rail may run.
 */
static inline uint8_t rsn9_cut_at(uint16_t vin_raw, uint16_t rail_raw,
                                  uint16_t vin_ok, uint16_t rail_max)
{
    uint8_t cut = RSN9_CUT_NONE;
    if ((vin_raw & 0x0FFFu) < vin_ok) {
        cut |= RSN9_CUT_VIN_LOW;
    }
    if ((rail_raw & 0x0FFFu) > rail_max) {
        cut |= RSN9_CUT_RAIL_HIGH;
    }
    return cut;
}

/* ------------------------------------------------- the ADC's FIFO flags */

/** @brief ADC FCS bits that are read-write: THRESH (27:24), DREQ_EN (3),
 *         ERR (2), SHIFT (1), EN (0) (RP2350 datasheet, ADC FCS). */
#define RSN9_FCS_RW_MASK   0x0F00000Fu
/** @brief ADC FCS bits that are write-1-to-clear: OVER (11), UNDER (10). */
#define RSN9_FCS_WC_MASK   0x00000C00u

/**
 * @brief The word to write to ADC FCS that clears OVER and UNDER and
 *        keeps the FIFO's set-up: a plain write of the two flags alone
 *        would also write EN, DREQ_EN, ERR, SHIFT and THRESH to 0, and
 *        conversions would stop entering the FIFO.
 *
 * @param fcs  FCS as read.
 * @return     FCS's read-write fields as read, with OVER and UNDER 1.
 */
static inline uint32_t rsn9_fcs_ack(uint32_t fcs)
{
    return (fcs & RSN9_FCS_RW_MASK) | RSN9_FCS_WC_MASK;
}

/* ------------------------------------------------- the heartbeat input */

/** @brief The link counts as running while a frame arrived this recently,
 *         ms: the link's silence failsafe. */
#define RSN9_LINK_QUIET_MS 200u

/**
 * @brief F3: GPIO 37's pull-down, on while UART0 is silent and off while
 *        the display link runs.
 *
 * With the display plugged in, the pull-down against the 22kΩ in series
 * divides HEARTBEAT to 1.60V, under VIH; with it unplugged and R409 open,
 * the pull-down holds the gate's input low.
 *
 * @param heard    A frame arrived since the start.
 * @param quiet_ms Time since the last frame, ms.
 * @return         true: the pull-down on.
 */
static inline bool rsn9_hb_pull_down(bool heard, uint32_t quiet_ms)
{
    return !heard || quiet_ms >= RSN9_LINK_QUIET_MS;
}

#endif /* RCBENCH_RSN9_PINS_H */
