/**
 * @file node_board.h
 * @brief The board the node image is built for (main/Kconfig.projbuild,
 *        "Board"), in the names the node's files use: the facts and pins
 *        live in the node core's board header (firmware/nodecore,
 *        nc_board.h), this file maps them and adds what depends on the
 *        role.
 *
 * Four boards:
 *
 * - Waveshare ESP32-C6-Zero (CONFIG_RCNODE_BOARD_C6_ZERO,
 *   nc_board_c6zero.h): the power and the balance node.
 * - LCDWIKI ES3C28P (CONFIG_RCNODE_BOARD_ES3C28P, nc_board_es3c28p.h): the
 *   power node with a local display, or the servo node's board.
 * - Waveshare ESP32-S3-Touch-LCD-1.85 (CONFIG_RCNODE_BOARD_WS185,
 *   nc_board_ws185.h): the round node in its power or its angle role
 *   (node_ws185.c brings the board up).
 * - Waveshare ESP32-S3-Touch-LCD-1.69 (CONFIG_RCNODE_BOARD_WS169,
 *   nc_board_ws169.h): the 280 x 240 node in its angle or its power role
 *   (node_ws169.c brings the board up), with the 1.85's screens laid out
 *   for the rectangle (nui.h).
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include "sdkconfig.h"

#include "bleota.h"
#include "nc_board.h"
#include "rcnode.h"
#include "rcnode_tun.h"

/** @brief The board's INFO word. */
#define NODE_BOARD_ID NC_BOARD_RCNODE
/** @brief The update kind of the power role. */
#define NODE_KIND_POWER NC_BOARD_KIND_POWER
/** @brief The board never sleeps on its own. */
#define NODE_BOARD_ALWAYS_ON NC_BOARD_ALWAYS_ON

/** @brief The image: its update kind (DEVOTA_ROLE(), RCNODE_T_CONFIG's
 *         bits 4-7) and the roles it carries.  The Kconfig role is the
 *         image's default role; the C6-Zero's two images carry both the
 *         power and the balance role and differ in kind and default only;
 *         the servo role is its own image (node_roles.c). @{ */
#if CONFIG_RCNODE_ROLE_SERVO
#define NODE_IMAGE_KIND 0u  /**< no update over Bluetooth LE */
#define NODE_HAS_PWR    0   /**< no power role */
#define NODE_HAS_BAL    0   /**< no balance role */
#elif CONFIG_RCNODE_ROLE_BALANCE
#define NODE_IMAGE_KIND BLEOTA_KIND_NODE_BAL  /**< the balance image */
#define NODE_HAS_PWR    1   /**< the power role */
#define NODE_HAS_BAL    1   /**< the balance role */
#else
#define NODE_IMAGE_KIND NODE_KIND_POWER  /**< the power image of the board */
#define NODE_HAS_PWR    1   /**< the power role */
#define NODE_HAS_BAL    CONFIG_RCNODE_BOARD_C6_ZERO  /**< the balance role on the C6-Zero */
#endif
/** @brief The touch-face boards: the bench-style screens on a touch
 *         display, the latch's power logic and the angle role beside the
 *         power role. */
#define NODE_BOARD_TFACE (CONFIG_RCNODE_BOARD_WS185 \
                          || CONFIG_RCNODE_BOARD_WS169)
/** @brief The angle role: the touch-face boards' images only. */
#define NODE_HAS_ANG    NODE_BOARD_TFACE
/** @} */

/** @brief The longest packets of the image's roles, for node_ble.c's
 *         buffers. @{ */
#if CONFIG_RCNODE_ROLE_SERVO
#define NODE_PKT_MAX RCNODE_PKT_LONG  /**< STREAM: RCNODE_T_SRV_TANS */
#define NODE_CTL_MAX RCNODE_TUN_MAX   /**< CONTROL: RCNODE_OP_SRV_TUN */
#else
#define NODE_PKT_MAX RCNODE_PKT_MAX   /**< STREAM */
#define NODE_CTL_MAX RCNODE_CTL_MAX   /**< CONTROL */
#endif
/** @} */

/** @brief Pins every board has. @{ */
#define NODE_PIN_BOOT NC_PIN_BOOT  /**< the BOOT key */
#define NODE_PIN_SDA  NC_PIN_SDA   /**< the I2C bus's data */
#define NODE_PIN_SCL  NC_PIN_SCL   /**< the I2C bus's clock */
#define NODE_PIN_BAT  NC_PIN_BAT   /**< the battery divider's ADC pin */
/** @} */

#if CONFIG_RCNODE_BOARD_ES3C28P

#if CONFIG_RCNODE_ROLE_SERVO
/** @brief The servo role drives no power-node screen (node_disp.c). */
#define NODE_BOARD_DISPLAY 0
#else
/** @brief The board drives its display and touch (node_disp.c). */
#define NODE_BOARD_DISPLAY 1
#endif

/** @brief The display (nc_board_es3c28p.h). @{ */
#define NODE_PIN_LCD_CS   NC_PIN_LCD_CS    /**< chip select */
#define NODE_PIN_LCD_DC   NC_PIN_LCD_DC    /**< data/command */
#define NODE_PIN_LCD_SCLK NC_PIN_LCD_SCLK  /**< clock */
#define NODE_PIN_LCD_MOSI NC_PIN_LCD_MOSI  /**< data out */
#define NODE_PIN_LCD_MISO NC_PIN_LCD_MISO  /**< data in, not read */
#define NODE_PIN_LCD_BL   NC_PIN_LCD_BL    /**< backlight */
/** @} */
#if !CONFIG_RCNODE_ROLE_SERVO
/** @brief The display node's LED strip. */
#define NODE_PIN_STRIP NC_PIN_STRIP
#endif

#if CONFIG_RCNODE_ROLE_SERVO
/** @brief The servo role's pins to the Core2350B on the carrier.  @{ */
#define NODE_PIN_SRV_TX  NC_PIN_SRV_TX   /**< UART TX */
#define NODE_PIN_SRV_RX  NC_PIN_SRV_RX   /**< UART RX */
#define NODE_PIN_SRV_RUN NC_PIN_SRV_RUN  /**< the Core2350B's RUN */
#define NODE_PIN_SRV_HB  NC_PIN_SRV_HB   /**< HEARTBEAT */
/** @} */
#endif

#elif CONFIG_RCNODE_BOARD_C6_ZERO

/** @brief No display. */
#define NODE_BOARD_DISPLAY 0
/** @brief The status LED (node_led.c): the WS2812 on GPIO8
 *         (nc_board_c6zero.h). @{ */
#define NODE_BOARD_LED 1
#define NODE_PIN_LED   NC_PIN_LED  /**< its data input */
#define NODE_LED_GRB   NC_LED_GRB  /**< 1: bytes green, red, blue */
/** @} */

#elif CONFIG_RCNODE_BOARD_WS185

/** @brief The board drives its round display and touch (node_rdisp.c),
 *         the TMP1075s and the LED strip, as the display node. */
#define NODE_BOARD_DISPLAY 1
/** @brief The LED strip's data: J9 pin 1 (nc_board_ws185.h). */
#define NODE_PIN_STRIP NC_PIN_STRIP

#elif CONFIG_RCNODE_BOARD_WS169

/** @brief The board drives its display and touch (node_rdisp.c), the
 *         TMP1075s and the LED strip, as the 1.85. */
#define NODE_BOARD_DISPLAY 1
/** @brief The LED strip's data: pad RX, IO44 (nc_board_ws169.h). */
#define NODE_PIN_STRIP NC_PIN_STRIP

#endif

#ifndef NODE_BOARD_LED
/** @brief No status LED the node drives: the pin tables of the ES3C28P
 *         and the Waveshare 1.85 and 1.69 name none (nc_board_*.h). */
#define NODE_BOARD_LED 0
#endif
