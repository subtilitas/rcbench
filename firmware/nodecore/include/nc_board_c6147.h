/**
 * @file nc_board_c6147.h
 * @brief Waveshare ESP32-C6-Touch-LCD-1.47: an ESP32-C6FH8 (8MB flash in
 *        the package, no PSRAM) with a 172 x 320 IPS display on a JD9853
 *        over 4-wire SPI, an AXS5106L touch controller and a QMI8658A
 *        6-axis IMU on one I2C bus, a TF card socket and a one-cell LiPo
 *        charger (ETA6098).  The node in its angle or its power role.
 *
 * Pins and parts from Waveshare's schematic
 * (hardware/schematic/ESP32-C6-Touch-LCD-1.47-Schematic-20261117.pdf in
 * github.com/waveshareteam/ESP32-C6-Touch-LCD-1.47, sheet 1 circuits and
 * GPIO table) and the board support code of the same repository's ESP-IDF
 * factory example (examples/factory/components/esp_bsp): the I2C pins,
 * the QMI8658's address 0x6B, the AXS5106L's 0x63, the display's column
 * offset of 34 and the touch's mirrored x.  The schematic marks U3
 * (QMI8658) and its two capacitors "NC"; the repository's README and the
 * documentation page (docs.waveshare.com/ESP32-C6-Touch-LCD-1.47) list the
 * QMI8658A as fitted.  The documentation page names GPIO8 for the BOOT
 * key; the schematic wires Key2 BOOT to GPIO9 and GPIO8 to header pin 20.
 *
 * Power: USB-C VBUS feeds the ETA6098 charger and, through D1
 * (MBR230LSFT1G), VSYS; without VBUS the P-channel MOSFET Q1 (AO3401)
 * connects the cell (VBAT) to VSYS.  The ME6217C33 LDO makes 3.3V from
 * VSYS with its enable tied to its input: no key, no switch and no GPIO
 * switches the board off.  The node's off is deep sleep; the RST key
 * (Key1, CHIP_PU) starts it again.  LED2 (PWR, red, 3kΩ on VSYS) is lit
 * whenever the board has power; LED1 (CHG, red) is the charger's status.
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name, for the console. */
#define NC_BOARD_NAME "Waveshare ESP32-C6-Touch-LCD-1.47"
/** @brief rcnode INFO's board byte. */
#define NC_BOARD_RCNODE RCNODE_BOARD_C6147
/** @brief The update kind of the image, whichever role it runs:
 *         DEVOTA_ROLE() and BEGIN's kind. */
#define NC_BOARD_KIND_POWER BLEOTA_KIND_NODE_C6147
/** @brief Display and touch. @{ */
#define NC_BOARD_LCD   NC_LCD_JD9853    /**< display, 172 x 320 */
#define NC_BOARD_TOUCH NC_TOUCH_AXS5106 /**< touch: AXS5106L at 0x63 */
/** @} */
/** @brief The node runs no sleep policy of its own: AUTO OFF and the
 *         low-cell cutoff of the board's power (ncore_latch.h) put it into
 *         deep sleep. */
#define NC_BOARD_ALWAYS_ON 1
/** @brief No power latch: the off is deep sleep. */
#define NC_BOARD_LATCH 0
/** @brief The touch controller, the IMU and the header's SDA and SCL share
 *         one I2C bus: the node opens it once (node_c6147.c). */
#define NC_I2C_SHARED 1

/** @brief GPIO numbers. @{ */
#define NC_PIN_BOOT    9  /**< Key2 BOOT, R10 10kΩ pull-up, header pin 18;
                               the download strap at reset */
#define NC_PIN_PWR_KEY NC_PIN_BOOT /**< the latch's key (ncore_latch.h):
                               the BOOT key, low while pressed */
#define NC_PIN_SDA     18 /**< ESP_SDA: AXS5106L 0x63, QMI8658 0x6B, header
                               pin 12; R11 10kΩ to 3V3 */
#define NC_PIN_SCL     19 /**< ESP_SCL, header pin 10; R12 10kΩ to 3V3 */
#define NC_PIN_BAT     0  /**< BAT_ADC, ADC1 channel 0 */
#define NC_PIN_LCD_SCLK 1 /**< LCD_SCL, shared with the TF card's clock */
#define NC_PIN_LCD_MOSI 2 /**< LCD_SDA, shared with the TF card's data in */
#define NC_PIN_LCD_CS  14 /**< JD9853 chip select */
#define NC_PIN_LCD_DC  15 /**< JD9853 data/command; a strapping pin */
#define NC_PIN_LCD_RST 22 /**< JD9853 reset, low active */
#define NC_PIN_LCD_BL  23 /**< R14 1kΩ to T1 (SS8050), high lights the
                               backlight, LEDC PWM dims */
#define NC_PIN_TP_SDA  NC_PIN_SDA /**< the touch is on the shared bus */
#define NC_PIN_TP_SCL  NC_PIN_SCL /**< the touch is on the shared bus */
#define NC_PIN_TP_RST  20 /**< AXS5106L reset, low active */
#define NC_PIN_TP_INT  21 /**< AXS5106L interrupt, not used */
#define NC_PIN_IMU_INT1 5 /**< QMI8658 INT1, header pin 19; not used */
#define NC_PIN_IMU_INT2 6 /**< QMI8658 INT2, header pin 21; not used */
#define NC_PIN_SD_MISO 3  /**< TF card data out, header pin 15; not used */
#define NC_PIN_SD_CS   4  /**< TF card chip select, header pin 17; held
                               high so the card leaves the bus to the
                               display */
#define NC_PIN_STRIP   7  /**< header pin 22: the LED strip's data in the
                               power role */
/** @} */

/** @brief The cell through R21 200kΩ over R22 100kΩ: pin = cell / 3. */
#define NC_BAT_DIVIDER 3

/** @brief I2C addresses. @{ */
#define NC_TP_ADDR  0x63u /**< AXS5106L */
#define NC_IMU_ADDR 0x6Bu /**< QMI8658, SDO/SA0 on GND */
/** @} */

/** @brief The QMI8658's axes as the node frame's (node_ang.c), the
 *         1.85's (nc_board_ws185.h): node axis k is chip axis |v|,
 *         negated for v < 0 (1 X, 2 Y, 3 Z).  The back's silkscreen
 *         beside U3 (schematic sheet 2, USB-C J4 at the top): X to the
 *         right in the back view, Y toward J4, Z out of the back.  The
 *         node frame: X from the board's middle away from USB-C (chip
 *         -Y), Z out of the back (chip Z), Y = Z x X: to the right in the
 *         back view with J4 at the top (chip X).  A 90° turn about Z,
 *         determinant +1. @{ */
#define NC_IMU_AXIS_X (-2) /**< node X: chip -Y */
#define NC_IMU_AXIS_Y 1    /**< node Y: chip X */
#define NC_IMU_AXIS_Z 3    /**< node Z: chip Z */
/** @} */
/** @brief 1: CALIBRATE names node +Y's edge the left one.  The screen
 *         reads with USB-C at the top, where the 1.85's reads with USB-C
 *         at the bottom: seen from the screen, node +Y is the left edge
 *         here and the right edge on the 1.85.  The step that takes node
 *         +Y down reads RIGHT EDGE UP (node_aface.c, node_ang.c). */
#define NC_CAL_EDGE_SWAP 1
/** @brief The sign of both hinge angles (node_ang.c, after
 *         hinge_frame()): -1.  In its clip (rcbench_hardware
 *         hardware/mechanical/_gen_c6lcd147_case.py) the board lies screen
 *         up with node Y along the hinge and the USB-C end toward the
 *         leading edge: the trailing edge going down lowers the node's +X
 *         end, which the maths reads negative on AXIS Y.  -1 makes it
 *         positive, as on the 1.85; on AXIS X the node's -Y edge going down
 *         reads positive.  Both angles negated equal a 180° turn about Z;
 *         the calibration stays in the node frame. */
#define NC_ANG_SIGN (-1)

/** @brief The display's frame, portrait, USB-C at the top, pixels. @{ */
#define NC_LCD_W 172 /**< width */
#define NC_LCD_H 320 /**< height */
/** @} */
/** @brief The JD9853's first column of the visible 172: the controller
 *         addresses 240 columns. */
#define NC_LCD_COL0 34
/** @brief 1: the touch controller's x runs right to left in the frame
 *         (the factory example's rotation 0 mirrors x). */
#define NC_TP_MIRROR_X 1

/** @brief The display turns (nc_lcd_turn()): the ANGLE role's ORIENTATION
 *         reads it in portrait or in landscape, 320 x 172. */
#define NC_LCD_TURNS 1
/** @brief The JD9853's memory access control (MADCTL, 0x36) for each turn:
 *         MY 0x80 reverses the rows, MX 0x40 the columns, MV 0x20
 *         exchanges them.  Portrait 0x00, the factory example's rotation
 *         0.  MV with MX writes the frame's columns down the panel's rows
 *         and its rows from the panel's right column leftwards: the
 *         picture reads upright with USB-C at the left.  MV with MY: with
 *         USB-C at the right.  The directions follow the controller's
 *         address rules (the ST7789's, which the JD9853 shares); they are
 *         not measured on the board.  In landscape the controller's 240
 *         columns are the frame's rows: the 172 visible ones start at
 *         NC_LCD_COL0 from either end (34 + 172 + 34 = 240), the 320 rows
 *         at 0. @{ */
#define NC_LCD_MADCTL_NONE  0x00u /**< portrait, USB-C at the top */
#define NC_LCD_MADCTL_LEFT  0x60u /**< MV | MX: USB-C at the left */
#define NC_LCD_MADCTL_RIGHT 0xA0u /**< MV | MY: USB-C at the right */
/** @} */

/** @brief The display's commands of the deep sleep's entry: the picture
 *         off, then sleep in (the JD9853's MIPI DCS commands, as the
 *         ST7789's), and the wait after SLPIN before the SPI clock may
 *         stop, ms. @{ */
#define NC_LCD_CMD_DISPOFF 0x28
#define NC_LCD_CMD_SLPIN   0x10 /**< sleep in */
#define NC_LCD_SLPIN_MS    10   /**< the wait after SLPIN */
/** @} */
/** @brief The pins held low through deep sleep, a GPIO mask: the
 *         backlight's transistor off (GPIO23) and the AXS5106L in reset
 *         (GPIO20; Waveshare's driver has no sleep command).  The board
 *         keeps 3V3 in deep sleep: it has no latch. */
#define NC_SLEEP_HOLD_LOW \
    ((1ull << NC_PIN_LCD_BL) | (1ull << NC_PIN_TP_RST))
