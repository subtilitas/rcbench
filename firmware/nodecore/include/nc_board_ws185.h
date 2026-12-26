/**
 * @file nc_board_ws185.h
 * @brief Waveshare ESP32-S3-Touch-LCD-1.85 Rev2.1: an ESP32-S3R8 (8MB
 *        octal PSRAM in the package) with 16MB QSPI flash, a round
 *        ST77916 display of 360 x 360 pixels over QSPI, a CST816 touch
 *        controller on its own I2C bus, a TCA9554 I/O expander, a QMI8658
 *        6-axis IMU, a PCF85063 RTC and a one-cell LiPo behind a power
 *        latch.  The node in its power or its angle role.
 *
 * Pins and parts from Waveshare's Rev2.1 schematic
 * (ESP32-S3-Touch-LCD-1.85_V2.1.pdf, sheet 1 circuits and GPIO table) and
 * the board's documentation page (docs.waveshare.com/ESP32-S3-Touch-LCD-1.85).
 *
 * Power: Key1 "PWR" switches the cell on while held; IO7 high holds the
 * latch (T1, Q1) after release; IO7 low lets the board go dark on the
 * cell.  With USB-C present the board runs from USB (D3, Q2 off) whatever
 * IO7 is.  IO6 reads Key1, low while pressed (D1, R1 10kΩ).
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name, for the console. */
#define NC_BOARD_NAME "Waveshare ESP32-S3-Touch-LCD-1.85"
/** @brief rcnode INFO's board byte. */
#define NC_BOARD_RCNODE RCNODE_BOARD_WS185
/** @brief The update kind of the image, whichever role it runs:
 *         DEVOTA_ROLE() and BEGIN's kind. */
#define NC_BOARD_KIND_POWER BLEOTA_KIND_NODE_WS185
/** @brief Display and touch. @{ */
#define NC_BOARD_LCD   NC_LCD_ST77916  /**< display, 360 x 360 */
#define NC_BOARD_TOUCH NC_TOUCH_CST816 /**< touch: CST816 at 0x15 */
/** @} */
/** @brief The node runs no sleep policy: deep sleep would drop the latch
 *         (IO7 is not held through it) and the board would go dark on the
 *         cell. */
#define NC_BOARD_ALWAYS_ON 1
/** @brief IO7 holds the board's power on (NC_PIN_HOLD). */
#define NC_BOARD_LATCH 1

/** @brief GPIO numbers. @{ */
#define NC_PIN_BOOT    0  /**< Key2 BOOT, R28 10kΩ pull-up; the download
                               strap at reset */
#define NC_PIN_HOLD    7  /**< BAT_Control: high keeps the board on (T1) */
#define NC_PIN_PWR_KEY 6  /**< Key_BAT: Key1 PWR, low while pressed */
#define NC_PIN_SDA     11 /**< main I2C bus: QMI8658 0x6B, PCF85063 0x51,
                               TCA9554 0x20, header J7 pin 2; R53 10kΩ */
#define NC_PIN_SCL     10 /**< main I2C bus clock, J7 pin 1; R52 10kΩ */
#define NC_PIN_BAT     8  /**< BAT_ADC, ADC1 channel 7 */
#define NC_PIN_LCD_SCLK 40 /**< ST77916 QSPI clock */
#define NC_PIN_LCD_CS  21 /**< ST77916 chip select */
#define NC_PIN_LCD_D0  46 /**< ST77916 QSPI data 0 (LCD_SDA0) */
#define NC_PIN_LCD_D1  45 /**< ST77916 QSPI data 1 */
#define NC_PIN_LCD_D2  42 /**< ST77916 QSPI data 2 */
#define NC_PIN_LCD_D3  41 /**< ST77916 QSPI data 3 */
#define NC_PIN_LCD_TE  18 /**< ST77916 tearing effect, not used */
#define NC_PIN_LCD_RST (-1) /**< the display's reset is the expander's P1 */
#define NC_PIN_LCD_BL  5  /**< BL_PWM: R15 1kΩ to Q3's gate, high lights,
                               LEDC PWM dims */
#define NC_PIN_TP_SDA  1  /**< touch I2C bus data */
#define NC_PIN_TP_SCL  3  /**< touch I2C bus clock */
#define NC_PIN_TP_INT  4  /**< CST816 interrupt, R65 10kΩ pull-up */
#define NC_PIN_STRIP   44 /**< J9 pin 1 (RXD0): the LED strip's data, as on
                               the ES3C28P */
/** @} */

/** @brief BATTERY EMPTY asks to charge over the USB-C socket. */
#define NC_USB_ANY_CELL 1
/** @brief The cell through R5 200kΩ over R11 100kΩ: pin = cell / 3. */
#define NC_BAT_DIVIDER 3

/** @brief I2C addresses. @{ */
#define NC_TP_ADDR      0x15u /**< CST816 */
#define NC_EXIO_ADDR    0x20u /**< TCA9554, A2 to A0 on GND */
#define NC_IMU_ADDR     0x6Bu /**< QMI8658, SA0 on GND */
#define NC_RTC_ADDR     0x51u /**< PCF85063 */
/** @} */
/** @brief The touch bus runs on the chip's own pull-ups. */
#define NC_TP_PULLUP 1
/** @brief The CST816's auto sleep is switched off: a poll finds it awake. */
#define NC_TP_NO_SLEEP 1
/** @brief The CST816's points are taken as the display's, unturned; that
 *         they match the glass is not measured. @{ */
#define NC_TP_W 360  /**< the glass's width as it counts */
#define NC_TP_H 360  /**< its height */
#define NC_TP_ROTATION TOUCH_ROTATION_0  /**< the turn */
/** @} */

/** @brief The QMI8658's axes as the node frame's (node_ang.c): node axis
 *         k is chip axis |v|, negated for v < 0 (1 X, 2 Y, 3 Z).  The
 *         back's silkscreen beside U10 (schematic sheet 2, USB-C J3 at
 *         the bottom): X from the board's middle away from J3, Y to the
 *         left in the back view, Z out of the back.  This board's axes are
 *         the node frame. @{ */
#define NC_IMU_AXIS_X 1 /**< node X: chip X */
#define NC_IMU_AXIS_Y 2 /**< node Y: chip Y */
#define NC_IMU_AXIS_Z 3 /**< node Z: chip Z */
/** @} */
/** @brief The sign of both hinge angles (node_ang.c, after
 *         hinge_frame()): +1, the maths' own.  Screen up, AXIS X reads
 *         positive when the node's +Y edge goes down, AXIS Y when the
 *         USB-C end goes down. */
#define NC_ANG_SIGN 1

/** @brief The expander's pins (EXIO1 to EXIO8 are P0 to P7). @{ */
#define NC_EXIO_TP_RST  0u /**< P0: CST816 reset, low active */
#define NC_EXIO_LCD_RST 1u /**< P1: ST77916 reset, low active */
#define NC_EXIO_SD_CS   2u /**< P2: microSD chip select, low active */
#define NC_EXIO_IMU_INT2 3u /**< P3: QMI8658 INT2 */
#define NC_EXIO_IMU_INT1 4u /**< P4: QMI8658 INT1 */
/** @} */

/** @brief The display's size in pixels. */
#define NC_LCD_SIZE 360
/** @brief The display's frame, pixels. @{ */
#define NC_LCD_W NC_LCD_SIZE  /**< width */
#define NC_LCD_H NC_LCD_SIZE  /**< height */
/** @} */
