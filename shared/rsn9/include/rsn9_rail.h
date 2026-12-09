/**
 * @file
 * @brief The rsn9 servo rail controller's view of the board: the pins and
 *        buses the IOmcu's hardware layer gives it
 *        (firmware/iomcu/src/iomcu_rsn9_hw.c).
 *
 * SPDX-License-Identifier: MIT
 */
#ifndef RSN9_RAIL_H
#define RSN9_RAIL_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/** @brief The board's pins and buses, as the firmware's hardware layer
 *         provides them.  Every member is required. */
typedef struct rsn9_hw {
    void *ctx; /**< handed to every call */
    /** @brief I2C write: 0 on success, negative on NACK or timeout; bus 0
     *         is I2C0, 1 is I2C1. */
    int  (*i2c_wr)(void *ctx, uint8_t bus, uint8_t addr, const uint8_t *buf, size_t n);
    /** @brief I2C register read: 0 on success, negative on NACK or
     *         timeout. */
    int  (*i2c_rd)(void *ctx, uint8_t bus, uint8_t addr, uint8_t reg, uint8_t *buf, size_t n);
    uint16_t (*vin_mv)(void *ctx);      /**< latest VIN from the ADC sampler, mV */
    uint16_t (*rail_mv)(void *ctx);     /**< latest RAIL, mV */
    void (*rail_en)(void *ctx, bool on);           /**< GPIO35 */
    void (*port_en)(void *ctx, uint8_t k, bool on); /**< k 0..8, PORT_EN table */
    bool (*crit_n)(void *ctx);          /**< GPIO6, true = high = no critical alert */
    bool (*tps_int_n)(void *ctx);       /**< GPIO36, true = no converter fault */
    bool (*sw_fitted)(void *ctx);       /**< GPIO47 low = switches fitted: true */
    bool (*hb_running)(void *ctx);      /**< heartbeat edges seen on GPIO37 recently */
    void (*hb_pause_req)(void *ctx, uint16_t ms); /**< F8: ask the display to pause IO21 */
    uint32_t (*now_ms)(void *ctx);      /**< the clock, ms */
} rsn9_hw_t;

#ifdef __cplusplus
}
#endif

#endif /* RSN9_RAIL_H */
