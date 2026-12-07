/**
 * @file nc_touch.c
 * @brief The node core's touch controller on the caller's I2C bus
 *        (nc_touch.h): the FT5x06 map of the ES3C28P's FT6336G and the M5
 *        Dial's FT3267, the CST816 of the Guition JC3636K518C and the
 *        Waveshare 1.85, or the AXS5106L of the Waveshare C6-1.47.
 *
 * The FT5x06 and CST816 maps start the point at register 0x02 and take
 * one 5-byte read; the decoders differ in what counts as a touch
 * (ft5x06.h, cst816.h).  The AXS5106L's read starts at 0x01 and takes 6
 * bytes after a stop (axs5106.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_touch.h"

#if NC_BOARD_TOUCH != NC_TOUCH_NONE

#include <stddef.h>

#if NC_BOARD_TOUCH == NC_TOUCH_FT5X06
#include "ft5x06.h"
/** @brief The address, the first register and the read's bytes. @{ */
#define TP_ADDR FT5X06_ADDR
#define TP_REG  FT5X06_REG_STATUS  /**< the first register */
#define TP_LEN  FT5X06_READ_LEN    /**< the bytes of one read */
/** @} */
/** @brief The decoder. */
#define TP_DECODE ft5x06_decode
#elif NC_BOARD_TOUCH == NC_TOUCH_AXS5106
#include "axs5106.h"
/** @brief The address, the first register and the read's bytes. @{ */
#define TP_ADDR AXS5106_ADDR
#define TP_REG  AXS5106_REG_FIRST  /**< the first register */
#define TP_LEN  AXS5106_READ_LEN   /**< the bytes of one read */
/** @} */
/** @brief The decoder. */
#define TP_DECODE axs5106_decode
/** @brief The AXS5106L takes the register's address and the read as two
 *         transactions with a stop between, as the vendor's driver does. */
#define TP_SPLIT 1
#else
#include "cst816.h"
/** @brief The address, the first register and the read's bytes. @{ */
#define TP_ADDR CST816_ADDR
#define TP_REG  CST816_REG_FINGERS  /**< the first register */
#define TP_LEN  CST816_READ_LEN     /**< the bytes of one read */
/** @} */
/** @brief The decoder. */
#define TP_DECODE cst816_decode
#endif

/** @brief The controller on its bus; NULL until added. */
static i2c_master_dev_handle_t s_dev;
/** @brief One transaction's timeout, ms. */
static int s_timeout_ms;

nc_touch_add_t nc_touch_add(i2c_master_bus_handle_t bus, uint32_t hz,
                            int timeout_ms)
{
    const i2c_device_config_t dev = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = TP_ADDR,
        .scl_speed_hz = hz,
    };
    if (bus == NULL || i2c_master_bus_add_device(bus, &dev, &s_dev) != ESP_OK) {
        s_dev = NULL;
        return NC_TOUCH_FAILED;
    }
    s_timeout_ms = timeout_ms;
    return i2c_master_probe(bus, TP_ADDR, timeout_ms) == ESP_OK
               ? NC_TOUCH_OK : NC_TOUCH_SILENT;
}

bool nc_touch_read(uint16_t *x, uint16_t *y)
{
    const uint8_t reg = TP_REG;
    uint8_t d[TP_LEN];
#ifdef TP_SPLIT
    if (s_dev == NULL
        || i2c_master_transmit(s_dev, &reg, 1, s_timeout_ms) != ESP_OK
        || i2c_master_receive(s_dev, d, sizeof d, s_timeout_ms) != ESP_OK) {
        return false;
    }
#else
    if (s_dev == NULL
        || i2c_master_transmit_receive(s_dev, &reg, 1, d, sizeof d,
                                       s_timeout_ms) != ESP_OK) {
        return false;
    }
#endif
    return TP_DECODE(d, x, y);
}

uint8_t nc_touch_addr(void)
{
    return (uint8_t)TP_ADDR;
}

#endif /* NC_BOARD_TOUCH != NC_TOUCH_NONE */
