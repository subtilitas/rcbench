/**
 * @file
 * @brief The node core's Bluetooth LE (Low Energy) peripheral on NimBLE:
 *        the host's start and task, the address, the GAP (generic access
 *        profile) name, the advertising, the GAP events and the firmware
 *        update's hooks (firmware/devota).  A protocol (rcnode in
 *        firmware/node, dialknob in firmware/dial) registers its GATT
 *        (generic attribute profile) table, builds its advertising and
 *        takes the events it needs through nc_ble_proto_t.
 *
 * One central at a time.  Advertising runs whenever no link stands and
 * the protocol's adv() gives data: after the host's sync, after a failed
 * connect, after a disconnect, when the advertising ends, and
 * NC_BLE_ADV_AGAIN_MS after a start that failed.  Pairing and
 * bonding are the protocol's: a protocol with a security hook takes the
 * security manager's GAP events (the servo node, node_srv_bsec.c); the
 * others have no security manager.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "host/ble_hs.h"

/** @brief No connection. */
#define NC_BLE_CONN_NONE 0xFFFFu
/** @brief The longest advertising data or scan response, bytes. */
#define NC_BLE_AD_MAX 31u

/** @brief One advertising set-up, filled by the protocol's adv(). */
typedef struct {
    uint8_t ad[NC_BLE_AD_MAX];   /**< the advertising data */
    uint8_t ad_len;              /**< its bytes */
    uint8_t rsp[NC_BLE_AD_MAX];  /**< the scan response */
    uint8_t rsp_len;             /**< its bytes */
    uint16_t itvl_ms;            /**< the advertising interval, ms */
    bool accept_only;            /**< only the accept list's address connects */
    ble_addr_t accept;           /**< that address, with accept_only */
} nc_ble_adv_t;

/** @brief What a protocol gives the core. */
typedef struct {
    const struct ble_gatt_svc_def *svcs;  /**< the GATT table */
    /** @brief The address is known: set the name.  Runs in the host task. */
    void (*sync)(void);
    /** @brief Fill the advertising.  @param out The set-up, zeroed.
     *  @return false: no advertising now (held off or stopping). */
    bool (*adv)(nc_ble_adv_t *out);
    /** @brief A central connected.  @param conn Its handle.  May be NULL. */
    void (*connected)(uint16_t conn);
    /** @brief The link ended.  @param reason NimBLE's reason.  May be NULL. */
    void (*disconnected)(int reason);
    /** @brief A subscription changed.  @param conn The connection.
     *  @param attr The characteristic's value handle.  @param on Notify on.
     *  @return true when the protocol took it; false hands it to the
     *  update (devota_subscribe()). */
    bool (*subscribe)(uint16_t conn, uint16_t attr, bool on);
    /** @brief A security manager's GAP event: BLE_GAP_EVENT_ENC_CHANGE,
     *  _PASSKEY_ACTION or _REPEAT_PAIRING.  Runs in the host task.  May be
     *  NULL.  @param ev The event.  @return The value the GAP callback
     *  returns for it (BLE_GAP_REPEAT_PAIRING_* for a repeat). */
    int (*security)(struct ble_gap_event *ev);
    /** @brief Advertise on while a link stands, every NC_BLE_ADV_TAKEN_MS, so
     *  that a second central is told (nc_link.h).  Needs
     *  CONFIG_BT_NIMBLE_MAX_CONNECTIONS 2. */
    bool tell_second;
} nc_ble_proto_t;

/**
 * @brief Start NimBLE and register the protocol's GATT table beside the
 *        GAP and GATT services.  The caller then starts the update's
 *        service (devota_start()) and its own tasks, and nc_ble_run().
 * @param p the protocol, kept
 * @return true when the host took the table
 */
bool nc_ble_start(const nc_ble_proto_t *p);

/** @brief Start the host's task. */
void nc_ble_run(void);

/** @brief The interval while a link stands, ms: a second central finds the node
 *         and is told that it is taken. */
#define NC_BLE_ADV_TAKEN_MS 1000u

/** @brief A start of the advertising that failed is made again after this, ms. */
#define NC_BLE_ADV_AGAIN_MS 1000u

/** @brief Advertise, unless advertising runs, the protocol's adv() gives none,
 *         or a link stands and the protocol tells no second central.  A start
 *         NimBLE refuses is made again every NC_BLE_ADV_AGAIN_MS until one
 *         succeeds or one of these holds.  adv() is asked again once it runs,
 *         so a hold-off or a new set-up from another task is never missed: the
 *         other task changes what adv() answers first, then stops the
 *         advertising. */
void nc_ble_advertise(void);

/** @brief Stop advertising. */
void nc_ble_adv_stop(void);

/** @brief End the link, if one stands. */
void nc_ble_terminate(void);

/** @brief The link's connection.
 *  @return its handle, NC_BLE_CONN_NONE without one */
uint16_t nc_ble_conn(void);

/** @brief The address in use.
 *  @return its 6 bytes, least significant byte first */
const uint8_t *nc_ble_addr(void);

/** @brief The address type in use.
 *  @return BLE_OWN_ADDR_* */
uint8_t nc_ble_own_type(void);

/**
 * @brief Set the GAP device name.
 * @param name the name, NUL-terminated
 */
void nc_ble_set_name(const char *name);

/**
 * @brief Notify a characteristic on the link.
 * @param attr its value handle
 * @param b    the bytes
 * @param n    their count
 * @return true when the notification was queued; false without a link,
 *         without a buffer, or when the stack refused it
 */
bool nc_ble_notify(uint16_t attr, const uint8_t *b, size_t n);

/**
 * @brief The link's RSSI (received signal strength indication).
 * @param dbm receives it, dBm
 * @return false without a link or when the controller gave none
 */
bool nc_ble_rssi(int8_t *dbm);
