/**
 * @file
 * @brief A stand-in for NimBLE, as far as node_ble.c and nc_ble.c need it: its
 *         types, events and error codes with NimBLE's values, one flat buffer
 *         for an os_mbuf, a callout; the suites (test_node_srv_role,
 *         test_nc_ble) define the calls.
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
#define BLE_HS_FOREVER INT32_MAX
#define BLE_HS_EALREADY 2
#define BLE_HS_ENOMEM 6
#define BLE_HS_ENOTCONN 7
#define BLE_ERR_REM_USER_CONN_TERM 0x13
#define BLE_HCI_ADV_FILT_NONE 0
#define BLE_HCI_ADV_FILT_CONN 2
#define BLE_GAP_CONN_MODE_UND 2
#define BLE_GAP_DISC_MODE_GEN 2
#define BLE_GAP_ADV_ITVL_MS(t) ((uint16_t)((t) * 1000 / 625))
#define BLE_GAP_EVENT_CONNECT 0
#define BLE_GAP_EVENT_DISCONNECT 1
#define BLE_GAP_EVENT_CONN_UPDATE 3
#define BLE_GAP_EVENT_ADV_COMPLETE 9
#define BLE_GAP_EVENT_ENC_CHANGE 10
#define BLE_GAP_EVENT_PASSKEY_ACTION 11
#define BLE_GAP_EVENT_SUBSCRIBE 14
#define BLE_GAP_EVENT_MTU 15
#define BLE_GAP_EVENT_REPEAT_PAIRING 17
#define BLE_GAP_REPEAT_PAIRING_IGNORE 2
struct ble_gap_conn_desc {
    uint16_t conn_handle;
    uint16_t conn_itvl;
    uint16_t conn_latency;
    uint16_t supervision_timeout;
};
struct ble_gap_event {
    uint8_t type;
    struct { int status; uint16_t conn_handle; } connect;
    struct { int reason; struct ble_gap_conn_desc conn; } disconnect;
    struct { uint16_t conn_handle; } conn_update;
    struct { uint16_t value; } mtu;
    struct { uint16_t conn_handle; } enc_change;
    struct { uint16_t conn_handle; } passkey;
    struct { uint16_t conn_handle; } repeat_pairing;
    struct {
        uint16_t conn_handle;
        uint16_t attr_handle;
        uint8_t  cur_notify;
    } subscribe;
};
struct ble_gap_adv_params {
    uint8_t  conn_mode;
    uint8_t  disc_mode;
    uint16_t itvl_min;
    uint16_t itvl_max;
    uint8_t  filter_policy;
};
struct ble_npl_event;
struct ble_npl_eventq;
struct ble_npl_callout {
    void   (*fn)(struct ble_npl_event *ev);
    uint32_t ticks;  /* 0: at rest */
};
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
int ble_gap_adv_set_data(const uint8_t *b, int n);
int ble_gap_adv_rsp_set_data(const uint8_t *b, int n);
int ble_gap_wl_set(const ble_addr_t *a, uint8_t n);
int ble_gap_adv_start(uint8_t own, const ble_addr_t *direct, int32_t ms,
                      const struct ble_gap_adv_params *p,
                      int (*cb)(struct ble_gap_event *ev, void *arg), void *arg);
int ble_gap_adv_stop(void);
int ble_gap_terminate(uint16_t conn, uint8_t reason);
int ble_gap_conn_find(uint16_t conn, struct ble_gap_conn_desc *out);
int ble_gap_conn_rssi(uint16_t conn, int8_t *out);
int ble_hs_id_infer_auto(int privacy, uint8_t *out);
int ble_hs_id_copy_addr(uint8_t type, uint8_t *out, int *nrpa);
struct os_mbuf *ble_hs_mbuf_from_flat(const void *b, uint16_t n);
int ble_gatts_notify_custom(uint16_t conn, uint16_t attr, struct os_mbuf *om);
int ble_gatts_count_cfg(const struct ble_gatt_svc_def *svcs);
int ble_gatts_add_svcs(const struct ble_gatt_svc_def *svcs);
void ble_npl_callout_init(struct ble_npl_callout *c, struct ble_npl_eventq *q,
                          void (*fn)(struct ble_npl_event *ev), void *arg);
int ble_npl_callout_reset(struct ble_npl_callout *c, uint32_t ticks);
uint32_t ble_npl_time_ms_to_ticks32(uint32_t ms);
struct ble_hs_cfg {
    void (*sync_cb)(void);
    void (*reset_cb)(int reason);
};
extern struct ble_hs_cfg ble_hs_cfg;
