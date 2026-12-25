/**
 * @file nc_board_es3c28p.h
 * @brief LCDWIKI ES3C28P, the 2.8" ESP32-S3 display board (Hosyond sells
 *        it): the display node on 5V from the pack, or the servo node's
 *        board on 5V from its carrier; never asleep.
 *
 * The pins come from LCDWIKI's documents: the specification
 * ES3C28P_ES2N28P_Specification_V1.0.pdf, section 4.2 "ESP32-S3 pin
 * allocation"; the user manual
 * 2.8inch_IPS_ESP32-S3_ES3C28P_ES3N28P_User_Manual.pdf, sections on the
 * touch and backlight circuits; the schematic
 * 2.8inch_ESP32-S3_Display_Schematic.pdf; and the vendor's display set-up
 * ILI9341V_Init.txt (all under https://www.lcdwiki.com/res/ES3C28P/).  A
 * value marked "unconfirmed" is not in those documents in a form read for
 * this file.
 *
 * Included through nc_board.h only.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

/** @brief The board's name. */
#define NC_BOARD_NAME "LCDWIKI ES3C28P"
/** @brief rcnode INFO's board byte. */
#define NC_BOARD_RCNODE RCNODE_BOARD_ES3C28P
/** @brief The update kind of the power role: images of the C6 power node
 *         are refused (bleota_head_check(), BEGIN's kind). */
#define NC_BOARD_KIND_POWER BLEOTA_KIND_NODE_POWER_S3
/** @brief Display and touch. @{ */
#define NC_BOARD_LCD   NC_LCD_ILI9341  /**< display */
#define NC_BOARD_TOUCH NC_TOUCH_FT5X06 /**< touch: FT6336G */
/** @} */
/** @brief The board never sleeps on its own: its 5V comes from the pack. */
#define NC_BOARD_ALWAYS_ON 1
/** @brief No power latch. */
#define NC_BOARD_LATCH 0

/** @brief The BOOT key: IO0, the strapping pin the key pulls low
 *         (specification 4.2, "Button"). */
#define NC_PIN_BOOT 0

/** @brief The I2C (Inter-Integrated Circuit) bus: I2C0 on the 1.25mm 4P
 *         "I2C peripheral interface" socket, shared with the FT6336G touch
 *         controller (0x38) and the ES8311 audio codec (0x18)
 *         (specification 4.2; user manual "I2C Peripheral Interface").  The
 *         board pulls both lines up to 3.3V with 4.7kΩ (R29, R30,
 *         schematic). @{ */
#define NC_PIN_SDA 16  /**< IO16, IIC_SDA = CTP_SDA */
#define NC_PIN_SCL 15  /**< IO15, IIC_SCL = CTP_SCL */
/** @} */

/** @brief The battery's ADC (analogue-to-digital converter) pin: IO9, the
 *         cell through a divider of 2 (user manual, "Battery level
 *         detection circuit"). */
#define NC_PIN_BAT 9
/** @brief The divider's ratio. */
#define NC_BAT_DIVIDER 2

/** @brief The display: ILI9341V over 4-wire SPI, 240 x 320 IPS
 *         (specification 4.2, "LCD").  Its reset is the chip's own
 *         CHIP_PU, so the firmware resets it by command. @{ */
#define NC_PIN_LCD_CS   10  /**< IO10, low active */
#define NC_PIN_LCD_DC   46  /**< IO46, high data, low command */
#define NC_PIN_LCD_SCLK 12  /**< IO12 */
#define NC_PIN_LCD_MOSI 11  /**< IO11 */
#define NC_PIN_LCD_MISO 13  /**< IO13, not read by the firmware */
#define NC_PIN_LCD_BL   45  /**< IO45, high lights the backlight (Q4) */
/** @} */
/** @brief 1 turns the screen and the touch by 180° (node_lcd.c): which edge
 *         of the board is the top in the vendor's landscape direction 1 is
 *         unconfirmed. */
#define NC_LCD_TURN 0
/** @brief The frame in the landscape direction the firmware draws, pixels.
 *         @{ */
#define NC_LCD_W 320  /**< width */
#define NC_LCD_H 240  /**< height */
/** @} */

/** @brief The FT6336G capacitive touch controller at 0x38 on the bus above
 *         (specification 4.2, "Capacitive touch screen"; user manual
 *         figure 3.8). @{ */
#define NC_PIN_TP_RST 18  /**< IO18, low resets */
#define NC_PIN_TP_INT 17  /**< IO17, low on a touch event; not used */
#define NC_TP_ADDR  0x38u /**< the controller's address */
#define NC_PIN_TP_SDA NC_PIN_SDA /**< on the bus above */
#define NC_PIN_TP_SCL NC_PIN_SCL /**< on the bus above */
#define NC_TP_PULLUP  0          /**< the board has the bus's pull-ups */
/** @} */
/** @brief The reset (nc_touch_reset()): low this long, then this long before
 *         the first read, ms.  The FT6336G datasheet's own minimums were not
 *         read for them. @{ */
#define NC_TP_RST_LOW_MS  10   /**< low */
#define NC_TP_RST_WAIT_MS 300  /**< before the first read */
/** @} */
/** @brief The FT6336G counts on the portrait glass, 240 x 320: its points
 *         turned with the picture (shared/touch, touch_map.h). @{ */
#define NC_TP_W 240  /**< the glass's width as it counts */
#define NC_TP_H 320  /**< its height */
#if NC_LCD_TURN
#define NC_TP_ROTATION TOUCH_ROTATION_90   /**< the turn */
#else
#define NC_TP_ROTATION TOUCH_ROTATION_270  /**< the turn */
#endif
/** @} */

/** @brief The display node's LED strip: 28 WS2812B on rpn's J403, driven
 *         from IO44 (RXD0 on the P2 UART socket, through R38 100Ω) by the
 *         RMT (node_strip_rmt.c).  rpn buffers the data line: U403, a TI
 *         SN74LV1T125DBVR on +5V_DISP, takes IO44 through J401 pin 4 (10kΩ
 *         pull-down R411; input high threshold 2.0V at VCC 4.5V to 5.5V)
 *         and drives STRIP_DIN (J403 pin 2) through R410 330Ω.  From the
 *         schematic and the TI data sheet; not measured.  The servo role
 *         takes IO44 for its UART instead (NC_PIN_SRV_RX). */
#define NC_PIN_STRIP 44

/** @brief The servo role's pins to the Core2350B on the carrier: the P2
 *         UART socket and the P3 expanded-IO socket (schematic; the pin
 *         orders on a delivered board are not known).  @{ */
#define NC_PIN_SRV_TX  43  /**< TXD0 through R39 100Ω, to the Core2350B's GPIO1 (UART0 RX) */
#define NC_PIN_SRV_RX  44  /**< RXD0 through R38 100Ω, from the Core2350B's GPIO0 (UART0 TX) */
#define NC_PIN_SRV_RUN 14  /**< IO14, the gate of the MOSFET that pulls the Core2350B's RUN low */
#define NC_PIN_SRV_HB  21  /**< IO21, HEARTBEAT to the Core2350B's GPIO3 and the monostable */
/** @} */
