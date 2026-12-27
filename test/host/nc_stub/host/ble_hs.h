/**
 * @file
 * @brief A stand-in for NimBLE, as far as node_ble.c needs it: its types and
 *         error codes with NimBLE's values, one flat buffer for an os_mbuf; the
 *         suite (test_node_srv_role) defines the calls.
 *
 * SPDX-License-Identifier: MIT
 */
#pragma once
#include <stdint.h>
#define BLE_OWN_ADDR_PUBLIC 0
#define BLE_UUID_TYPE_128 128
#define BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN 0x0d
#define BLE_ATT_ERR_UNLIKELY 0x0e
#define BLE_ATT_ERR_INSUFFICIENT_RES 0x11
#define BLE_ATT_ERR_VALUE_NOT_ALLOWED 0x13
#define BLE_GATT_ACCESS_OP_READ_CHR 0
#define BLE_GATT_ACCESS_OP_WRITE_CHR 1
#define BLE_GATT_SVC_TYPE_PRIMARY 1
#define BLE_GATT_CHR_F_READ 0x0002
#define BLE_GATT_CHR_F_WRITE_NO_RSP 0x0004
#define BLE_GATT_CHR_F_WRITE 0x0008
#define BLE_GATT_CHR_F_NOTIFY 0x0010
struct ble_gap_event;
typedef struct {
    uint8_t type;
    uint8_t val[6];
} ble_addr_t;
typedef struct {
    uint8_t type;
} ble_uuid_t;
typedef struct {
    ble_uuid_t u;
    uint8_t    value[16];
} ble_uuid128_t;
struct os_mbuf {
    uint8_t  b[256];
    uint16_t n;
};
struct ble_gatt_access_ctxt {
    uint8_t         op;
    struct os_mbuf *om;
};
struct ble_gatt_chr_def {
    const ble_uuid_t *uuid;
    int (*access_cb)(uint16_t conn, uint16_t attr,
                     struct ble_gatt_access_ctxt *ctxt, void *arg);
    void     *arg;
    uint32_t  flags;
    uint16_t *val_handle;
};
struct ble_gatt_svc_def {
    uint8_t                        type;
    const ble_uuid_t              *uuid;
    const struct ble_gatt_chr_def *characteristics;
};
#define OS_MBUF_PKTLEN(om) ((om)->n)
int os_mbuf_append(struct os_mbuf *om, const void *b, uint16_t n);
int ble_hs_mbuf_to_flat(const struct os_mbuf *om, void *b, uint16_t max,
                        uint16_t *n);
void ble_gatts_chr_updated(uint16_t attr);
uint16_t ble_att_mtu(uint16_t conn);
int ble_gap_adv_active(void);
