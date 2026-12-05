/**
 * @file rpbb_pins.h
 * @brief GPIO (general-purpose input/output) map of the rpbb board: an
 *        RP2354B (RP2350B die, QFN-80, 48 GPIO) that runs two 4-switch
 *        buck-boost converters.
 *
 * One table, RPBB_PIN_TABLE, lists all 48 GPIO with their function.  The
 * firmware's safe start (rpbb_safe.c) walks it, the firmware build checks
 * every function name against the pico-sdk's io_bank0.h, and the host
 * suite (test/host/test_rpbb_pins.c) checks it against the RP2350 GPIO
 * function table, the PWM (pulse-width modulation) slice and channel
 * layout the modulator expects (firmware/rpbb/core/rpbb_mod.h) and the
 * safe level of every output.
 *
 * Board facts the table rests on:
 * - OE1A, OE1B, OE2A, OE2B: high = that leg's SN74AHCT1G125 buffer off;
 *   10kΩ pull-up to +3V3 each, so a leg is off while the RP2354B is in
 *   reset, in BOOTSEL or unprogrammed.  Per leg OFF = FLT OR OE, with
 *   FLT = TRIP_I OR TRIP_V OR HB_FAULT.
 * - TRIP_I1, TRIP_V1, TRIP_I2, TRIP_V2: TLV3202 push-pull outputs, high =
 *   trip, not latched.
 * - HB: a rising edge at least every 10ms keeps the 74LVC1G123 monostable's
 *   HB_OK high; without it HB_FAULT turns all four legs off and opens both
 *   output disconnects.
 * - DCON1, DCON2: high = output connected; 100kΩ pull-down; the switch also
 *   needs HB_OK.  It closes in about 4ms typical, 18ms worst case.
 * - DISCH1, DISCH2: high = output discharge through the clamp at 8.8A;
 *   100kΩ pull-down.
 * - VBUS_EN: high = USB-C VBUS switched onto the input; 100kΩ pull-down.
 * - NINT1, NINT2: open drain by firmware (driven low or released), 100kΩ
 *   pull-up on the host connector.
 * - EN1, EN2: inputs from the host connector, 100kΩ pull-down.
 * - UART0 is the console on J6: TX on GPIO32 (F2) pin 4, RX on GPIO3
 *   (F11, the UART aux function) pin 5.
 * - The host I2C (Inter-Integrated Circuit) bus: I2C0 on GPIO16/17 and
 *   I2C1 on GPIO18/19, tied pin to pin, targets 75h and 74h.
 * - The MCP4728 DAC (digital-to-analog converter, 60h) and the HUSB238
 *   USB PD (Power Delivery) sink (08h) sit on two PIO (programmable
 *   input/output) I2C buses.
 * - The ADS131M08 precision ADC (analog-to-digital converter) is on SPI1
 *   (serial peripheral interface), CLKIN 8.000MHz from CLOCK GPOUT2 on
 *   GPIO24, DRDY on GPIO25.
 * - ADC0 VIN, ADC1 VOUT1, ADC3 ISNS1, ADC4 ISNS2, ADC5 VOUT2, ADC6 NTC1,
 *   ADC7 NTC2 on GPIO40 to GPIO47, ADC_AVDD = 3.000V (REF5030).  GPIO42
 *   (ADC2) is the digital input TRIP_V2.
 * - Layout pin swap: PWM2B is on GPIO11 (slice 5 channel B) while PWM2A
 *   stays on GPIO2 (slice 1 channel A), so converter 2's legs span two
 *   slices.
 *
 * The header is plain C11 with no SDK (software development kit) include,
 * so the host suite builds it.
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RPBB_PINS_H
#define RPBB_PINS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief What a GPIO does on the board. */
typedef enum {
    RPBB_PIN_PWM = 0,  /**< PWM slice output; arg = converter, 1 or 2 */
    RPBB_PIN_OUT,      /**< SIO (single-cycle IO) output; arg = safe level */
    RPBB_PIN_IN,       /**< SIO input; arg 0 */
    RPBB_PIN_OD,       /**< SIO open drain, released at start; arg 0 */
    RPBB_PIN_PERIPH,   /**< SPI, I2C, UART or clock output block; arg 0 */
    RPBB_PIN_PIO,      /**< PIO I2C bus; arg = bus, RPBB_PIO_BUS_* */
    RPBB_PIN_ADC,      /**< ADC input; arg = ADC channel */
} rpbb_pin_role_t;

/** @brief PIO I2C bus of the MCP4728 DAC. */
#define RPBB_PIO_BUS_DAC 0
/** @brief PIO I2C bus of the HUSB238 USB PD sink. */
#define RPBB_PIO_BUS_PD 1

/**
 * @brief The 48 GPIO: X(name, gpio, funcsel, role, arg).
 *
 * - name: the board net, also the enum name RPBB_GPIO_<name>;
 * - gpio: the GPIO number as a plain decimal literal (the firmware pastes
 *   it into the SDK's register names);
 * - funcsel: the function's name as io_bank0.h spells it after
 *   IO_BANK0_GPIOn_CTRL_FUNCSEL_VALUE_ (NULL for an ADC input);
 * - role, arg: rpbb_pin_role_t and its argument.
 *
 * Buck leg = PWM channel A, boost leg = PWM channel B (rpbb_mod.h);
 * converter 1 on slice 0, converter 2 on slice 1 channel A and slice 5
 * channel B.
 */
#define RPBB_PIN_TABLE(X)                                                  \
    X(PWM1A,       0,  PWM_A_0,        RPBB_PIN_PWM,    1)                 \
    X(PWM1B,       1,  PWM_B_0,        RPBB_PIN_PWM,    1)                 \
    X(PWM2A,       2,  PWM_A_1,        RPBB_PIN_PWM,    2)                 \
    X(UART_RX,     3,  UART0_RX,       RPBB_PIN_PERIPH, 0)                 \
    X(OE1A,        4,  SIO_4,          RPBB_PIN_OUT,    1)                 \
    X(OE1B,        5,  SIO_5,          RPBB_PIN_OUT,    1)                 \
    X(OE2A,        6,  SIO_6,          RPBB_PIN_OUT,    1)                 \
    X(OE2B,        7,  SIO_7,          RPBB_PIN_OUT,    1)                 \
    X(TRIP_I1,     8,  SIO_8,          RPBB_PIN_IN,     0)                 \
    X(TRIP_V1,     9,  SIO_9,          RPBB_PIN_IN,     0)                 \
    X(TRIP_I2,     10, SIO_10,         RPBB_PIN_IN,     0)                 \
    X(PWM2B,       11, PWM_B_5,        RPBB_PIN_PWM,    2)                 \
    X(ADC_DOUT,    12, SPI1_RX,        RPBB_PIN_PERIPH, 0)                 \
    X(ADC_CS_N,    13, SPI1_SS_N,      RPBB_PIN_PERIPH, 0)                 \
    X(ADC_SCLK,    14, SPI1_SCLK,      RPBB_PIN_PERIPH, 0)                 \
    X(ADC_DIN,     15, SPI1_TX,        RPBB_PIN_PERIPH, 0)                 \
    X(SDA0,        16, I2C0_SDA,       RPBB_PIN_PERIPH, 0)                 \
    X(SCL0,        17, I2C0_SCL,       RPBB_PIN_PERIPH, 0)                 \
    X(SDA1,        18, I2C1_SDA,       RPBB_PIN_PERIPH, 0)                 \
    X(SCL1,        19, I2C1_SCL,       RPBB_PIN_PERIPH, 0)                 \
    X(NINT1,       20, SIO_20,         RPBB_PIN_OD,     0)                 \
    X(NINT2,       21, SIO_21,         RPBB_PIN_OD,     0)                 \
    X(EN1,         22, SIO_22,         RPBB_PIN_IN,     0)                 \
    X(EN2,         23, SIO_23,         RPBB_PIN_IN,     0)                 \
    X(ADC_CLK,     24, CLOCKS_GPOUT_2, RPBB_PIN_PERIPH, 0)                 \
    X(ADC_DRDY_N,  25, SIO_25,         RPBB_PIN_IN,     0)                 \
    X(LED,         26, SIO_26,         RPBB_PIN_OUT,    0)                 \
    X(HB,          27, SIO_27,         RPBB_PIN_OUT,    0)                 \
    X(DCON1,       28, SIO_28,         RPBB_PIN_OUT,    0)                 \
    X(DISCH1,      29, SIO_29,         RPBB_PIN_OUT,    0)                 \
    X(DISCH2,      30, SIO_30,         RPBB_PIN_OUT,    0)                 \
    X(VBUS_EN,     31, SIO_31,         RPBB_PIN_OUT,    0)                 \
    X(UART_TX,     32, UART0_TX,       RPBB_PIN_PERIPH, 0)                 \
    X(DCON2,       33, SIO_33,         RPBB_PIN_OUT,    0)                 \
    X(DSDA,        34, PIO0_34,        RPBB_PIN_PIO,    RPBB_PIO_BUS_DAC)  \
    X(DSCL,        35, PIO0_35,        RPBB_PIN_PIO,    RPBB_PIO_BUS_DAC)  \
    X(PD_SDA,      36, PIO0_36,        RPBB_PIN_PIO,    RPBB_PIO_BUS_PD)   \
    X(PD_SCL,      37, PIO0_37,        RPBB_PIN_PIO,    RPBB_PIO_BUS_PD)   \
    X(CLAMP1,      38, SIO_38,         RPBB_PIN_IN,     0)                 \
    X(CLAMP2,      39, SIO_39,         RPBB_PIN_IN,     0)                 \
    X(VIN_SENSE,   40, NULL,           RPBB_PIN_ADC,    0)                 \
    X(VOUT1_SENSE, 41, NULL,           RPBB_PIN_ADC,    1)                 \
    X(TRIP_V2,     42, SIO_42,         RPBB_PIN_IN,     0)                 \
    X(ISNS1,       43, NULL,           RPBB_PIN_ADC,    3)                 \
    X(ISNS2,       44, NULL,           RPBB_PIN_ADC,    4)                 \
    X(VOUT2_SENSE, 45, NULL,           RPBB_PIN_ADC,    5)                 \
    X(NTC1,        46, NULL,           RPBB_PIN_ADC,    6)                 \
    X(NTC2,        47, NULL,           RPBB_PIN_ADC,    7)

/// @cond RPBB_INTERNAL
#define RPBB_PIN_ENUM_(name, gpio, fsel, role, arg) RPBB_GPIO_##name = (gpio),
/// @endcond

/** @brief GPIO number of each board net: RPBB_GPIO_OE1A and so on. */
enum rpbb_gpio { RPBB_PIN_TABLE(RPBB_PIN_ENUM_) };

/** @brief GPIO count of the RP2350B. */
#define RPBB_GPIO_COUNT 48

/// @cond RPBB_INTERNAL
#define RPBB_BIT_(gpio) ((uint64_t)1u << (gpio))
#define RPBB_SAFE_HI_(name, gpio, fsel, role, arg)                         \
    | (((role) == RPBB_PIN_OUT && (arg) == 1) ? RPBB_BIT_(gpio) : 0u)
#define RPBB_SAFE_LO_(name, gpio, fsel, role, arg)                         \
    | ((((role) == RPBB_PIN_OUT && (arg) == 0) || (role) == RPBB_PIN_PWM)  \
           ? RPBB_BIT_(gpio) : 0u)
#define RPBB_SAFE_IN_(name, gpio, fsel, role, arg)                         \
    | (((role) == RPBB_PIN_IN || (role) == RPBB_PIN_OD)                    \
           ? RPBB_BIT_(gpio) : 0u)
/// @endcond

/**
 * @brief GPIO the safe start drives high: every output whose safe level
 *        is 1 (the four OE lines, leg off).
 */
#define RPBB_SAFE_OUT_HIGH ((uint64_t)0u RPBB_PIN_TABLE(RPBB_SAFE_HI_))

/**
 * @brief GPIO the safe start drives low: every output whose safe level is
 *        0 and the four PWM lines.
 */
#define RPBB_SAFE_OUT_LOW ((uint64_t)0u RPBB_PIN_TABLE(RPBB_SAFE_LO_))

/**
 * @brief GPIO the safe start makes SIO inputs without pulls: the inputs
 *        and the open-drain lines, released.
 */
#define RPBB_SAFE_INPUTS ((uint64_t)0u RPBB_PIN_TABLE(RPBB_SAFE_IN_))

/** @brief PWM slice of converter 1 (buck leg A, boost leg B). */
#define RPBB_PWM_SLICE_CONV1 0
/** @brief PWM slice of converter 2's buck leg (channel A, GPIO2). */
#define RPBB_PWM_SLICE_CONV2 1
/** @brief PWM slice of converter 2's boost leg (channel B, GPIO11). */
#define RPBB_PWM_SLICE_CONV2B 5
/** @brief PWM slice of the control tick (no pin: GPIO4/5 are SIO). */
#define RPBB_PWM_SLICE_TICK 2u
/** @brief PWM slice that paces the ADC (no pin: GPIO6/7 are SIO). */
#define RPBB_PWM_SLICE_ADC 3u

/** @brief Host bus target address of converter 1, on I2C0. */
#define RPBB_ADDR_CONV1 0x75
/** @brief Host bus target address of converter 2, on I2C1. */
#define RPBB_ADDR_CONV2 0x74

/** @brief UART0 baud rate of the console on J6. */
#define RPBB_CONSOLE_BAUD 115200

#ifdef __cplusplus
}
#endif

#endif /* RPBB_PINS_H */
