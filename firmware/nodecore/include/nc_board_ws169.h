/**
 * @file nc_board_ws169.h
 * @brief Waveshare ESP32-S3-Touch-LCD-1.69 V2.1: an ESP32-S3R8 (8MB octal
 *        PSRAM in the package) with 16MB QSPI flash, an ST7789V2 display of
 *        240 x 280 pixels with rounded corners over 4-wire SPI, a CST816
 *        touch controller, a QMI8658 6-axis IMU and a PCF85063 RTC on one
 *        I2C bus, a buzzer and a one-cell LiPo behind a power latch.  The
 *        node in its angle or its power role.
 *
 * Pins and parts from Waveshare's schematic (ESP32-S3-Touch-LCD-1.69 V2.1,
 * circuits and GPIO table), the board's documentation page
 * (docs.waveshare.com/ESP32-S3-Touch-LCD-1.69) and Waveshare's board
 * support code (bsp/esp32_s3_touch_lcd_1_69): the row offset of 20 and the
 * colour inversion.  Boards before V2 wire SYS_EN to IO35, SYS_OUT to IO36
 * and the buzzer to IO33: on them this image does not hold the power.
 *
 * Power: Key2 "PWR" switches the cell on while held (D3, Q5); IO41 high
 * holds it after release (T2); IO41 low lets the board go dark on the
 * cell.  With USB-C present the board runs from USB (D4, Q4 off) whatever
 * IO41 is.  IO40 reads Key2, low while pressed (D2, R20 10kΩ).  No pin
 * reads VBUS and none the charger's STAT.
 *
 * Charger: an ETA6098, and no pin changes its current: 350mA at most into
 * the cell, estimated from three boards.  The schematic states 2A (R25,
 * 82kΩ); the board's inductor is too small for 2A sustained.  The cell of
 * the printed case, type 702030 (380mAh), stays in the node and charges
 * over the USB-C socket.
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name, for the console. */
#define NC_BOARD_NAME "Waveshare ESP32-S3-Touch-LCD-1.69"
/** @brief rcnode INFO's board byte. */
#define NC_BOARD_RCNODE RCNODE_BOARD_WS169
/** @brief The update kind of the image, whichever role it runs:
 *         DEVOTA_ROLE() and BEGIN's kind. */
#define NC_BOARD_KIND_POWER BLEOTA_KIND_NODE_WS169
/** @brief Display and touch. @{ */
#define NC_BOARD_LCD   NC_LCD_ST7789   /**< display, drawn at 280 x 240 */
#define NC_BOARD_TOUCH NC_TOUCH_CST816 /**< touch: CST816 at 0x15 */
/** @} */
/** @brief The node runs no sleep policy: deep sleep would drop the latch
 *         and the board would go dark on the cell. */
#define NC_BOARD_ALWAYS_ON 1
/** @brief IO41 holds the board's power on (NC_PIN_HOLD). */
#define NC_BOARD_LATCH 1
/** @brief The touch controller, the IMU, the RTC and the pads SDA and SCL
 *         share one I2C bus: the node opens it once (node_ws169.c). */
#define NC_I2C_SHARED 1

/** @brief GPIO numbers. @{ */
#define NC_PIN_BOOT    0  /**< Key1 BOOT, pull-up on the board; the download
                               strap at reset */
#define NC_PIN_HOLD    41 /**< SYS_EN: high keeps the board on (T2) */
#define NC_PIN_PWR_KEY 40 /**< SYS_OUT: Key2 PWR, low while pressed */
#define NC_PIN_SDA     11 /**< ESP32_SDA: CST816 0x15, QMI8658 0x6B,
                               PCF85063 0x51, pad SDA; R2 2.2kΩ to 3V3 */
#define NC_PIN_SCL     10 /**< ESP32_SCL, pad SCL; R1 2.2kΩ to 3V3 */
#define NC_PIN_BAT     1  /**< BAT_ADC, ADC1 channel 0 */
#define NC_PIN_LCD_SCLK 6 /**< ST7789V2 clock (LCD_SCL) */
#define NC_PIN_LCD_MOSI 7 /**< ST7789V2 data in (LCD_SDA) */
#define NC_PIN_LCD_CS  5  /**< ST7789V2 chip select */
#define NC_PIN_LCD_DC  4  /**< ST7789V2 data/command */
#define NC_PIN_LCD_RST 8  /**< ST7789V2 reset, low active */
#define NC_PIN_LCD_BL  15 /**< R18 1kΩ to Q3's gate, high lights, LEDC PWM
                               dims */
#define NC_PIN_TP_SDA  NC_PIN_SDA /**< the touch is on the shared bus */
#define NC_PIN_TP_SCL  NC_PIN_SCL /**< the touch is on the shared bus */
#define NC_PIN_TP_RST  13 /**< CST816 reset, low active */
#define NC_PIN_TP_INT  14 /**< CST816 interrupt, not used */
#define NC_PIN_IMU_INT1 38 /**< QMI8658 INT1, not used */
#define NC_PIN_RTC_INT 39 /**< PCF85063 INT, not used */
#define NC_PIN_BUZZER  42 /**< R14 1kΩ to Q6: high drives the buzzer; held
                               low, the node makes no sound */
#define NC_PIN_STRIP   44 /**< pad RX: the LED strip's data, as on the 1.85
                               and the ES3C28P */
/** @} */

/** @brief The last line of BATTERY EMPTY: 1 shows DIAL_N_CHARGE_USB, 0
 *         shows DIAL_N_CELL_NOT_USB. */
#define NC_USB_ANY_CELL 0
/** @brief The cell through R3 200kΩ over R7 100kΩ: pin = cell / 3. */
#define NC_BAT_DIVIDER 3
/** @brief The ADC's attenuation on BAT_ADC: 6dB.  A cell of 4.2V puts 1.4V
 *         on the pin, inside its range of 0 to 1600mV; 12dB would carry 5
 *         times the error. */
#define NC_BAT_ATTEN ADC_ATTEN_DB_6

/** @brief I2C addresses. @{ */
#define NC_TP_ADDR  0x15u /**< CST816 */
#define NC_IMU_ADDR 0x6Bu /**< QMI8658, SDO/SA0 on GND */
#define NC_RTC_ADDR 0x51u /**< PCF85063 */
/** @} */

/** @brief The QMI8658's axes as the node frame's (node_ang.c), the 1.85's
 *         (nc_board_ws185.h): node axis k is chip axis |v|, negated for
 *         v < 0 (1 X, 2 Y, 3 Z).  The back's silkscreen beside U7, seen
 *         with USB-C at the bottom: X to the right, Y away from USB-C, Z
 *         out of the back.  The node frame: X from the board's middle away
 *         from USB-C (chip Y), Z out of the back (chip Z), Y = Z x X: to
 *         the left in the back view, the right edge seen from the screen
 *         (chip -X).  A 90° turn about Z, determinant +1. @{ */
#define NC_IMU_AXIS_X 2    /**< node X: chip Y */
#define NC_IMU_AXIS_Y (-1) /**< node Y: chip -X */
#define NC_IMU_AXIS_Z 3    /**< node Z: chip Z */
/** @} */
/** @brief The sign of both hinge angles (node_ang.c, after
 *         hinge_frame()): +1, as on the 1.85, whose mount the clip repeats:
 *         the loop at the right edge seen from the screen with USB-C at the
 *         bottom, the hinge along node X. */
#define NC_ANG_SIGN 1

/** @brief The display's frame, pixels: landscape, USB-C at the bottom, as
 *         the board lies in its case and its clip. @{ */
#define NC_LCD_W 280 /**< width */
#define NC_LCD_H 240 /**< height */
/** @} */
/** @brief The controller's 320 rows over the glass's 280: the first visible
 *         one is 20.  In landscape the rows are the frame's columns. */
#define NC_LCD_COL0 20
/** @brief The ST7789V2's memory access control (MADCTL, 0x36): MV 0x20
 *         exchanges rows and columns, MX 0x40 reverses the columns.  The
 *         frame's columns run down the glass's rows, its rows from the
 *         glass's right column leftwards: the picture stands upright with
 *         USB-C, the portrait picture's left edge, at the bottom.  Read off
 *         Waveshare's pictures of the board, not measured. */
#define NC_LCD_MADCTL 0x60u
/** @brief The CST816 counts on the portrait glass, 240 x 280: its points
 *         turned with the picture (shared/touch, touch_map.h). @{ */
#define NC_TP_W 240  /**< the glass's width as it counts */
#define NC_TP_H 280  /**< its height */
#define NC_TP_ROTATION TOUCH_ROTATION_270  /**< the turn */
/** @} */
/** @brief The CST816's reset (nc_touch_reset()): low this long, then this
 *         long before the first read, ms. @{ */
#define NC_TP_RST_LOW_MS  10  /**< low */
#define NC_TP_RST_WAIT_MS 50  /**< before the first read */
/** @} */
/** @brief The CST816's auto sleep is switched off: a poll finds it awake. */
#define NC_TP_NO_SLEEP 1
