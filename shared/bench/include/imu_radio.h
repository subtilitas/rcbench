/**
 * @file
 * @brief The state of the panel's Bluetooth, as every client of it is told:
 *        the IMU, the Dial, the nodes and the label printer.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif

/** @brief Where the panel's Bluetooth stands (panel_ble.h's states). */
typedef enum {
    IMU_RADIO_OFF = 0,  /**< not started */
    IMU_RADIO_STARTING, /**< the start task runs */
    IMU_RADIO_NO_LINK,  /**< the C6's link failed: until a restart */
    IMU_RADIO_NO_SYNC,  /**< the host has no sync with the C6 */
    IMU_RADIO_READY,    /**< synced */
} imu_radio_t;

#ifdef __cplusplus
}
#endif
