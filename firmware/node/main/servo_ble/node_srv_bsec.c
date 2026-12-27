/**
 * @file
 * @brief The servo node's bond on NimBLE (node_srv_bsec.h).
 *
 * The window (s_pair) is shared by the host task (GAP events, the
 * CONTROL gate) and the display task (the screen's holds and its clock):
 * s_mux guards it.  NimBLE's calls (answers, deletions, the link's end)
 * run outside the lock.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node_srv_bsec.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "host/ble_hs.h"
#include "host/ble_sm.h"
#include "host/ble_store.h"
#include "nc_ble.h"
#include "nc_nvs.h"
#include "node.h"
#include "node_srv_bond.h"

/** @brief NimBLE's NVS store (store/config); no header declares it. */
void ble_store_config_init(void);

/** @brief The clock, ms.  @return Ms since the start. */
static uint32_t node_ms(void)
{
    return (uint32_t)(node_us() / 1000u);
}

/** @brief The log's tag. */
static const char *TAG = "bond";

static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_pair */
static nbd_pair_t   s_pair;          /**< the window */
static atomic_bool  s_app;           /**< APP MODE */
static nbd_app_t    s_app_way;       /**< its way to NVS: read at the start, then the display task's */
static atomic_uint_least16_t s_cmp_conn = BLE_HS_CONN_HANDLE_NONE; /**< the comparison's link */

/**
 * @brief The link's security.
 * @param conn The connection.
 * @param out  Receives it.
 * @return true when the link stands.
 */
static bool sec_of(uint16_t conn, nbd_sec_t *out)
{
    struct ble_gap_conn_desc d;
    if (ble_gap_conn_find(conn, &d) != 0) {
        return false;
    }
    out->encrypted = d.sec_state.encrypted != 0u;
    out->authenticated = d.sec_state.authenticated != 0u;
    out->bonded = d.sec_state.bonded != 0u;
    out->key_size = (uint8_t)d.sec_state.key_size;
    return true;
}

/**
 * @brief Answer the number on the comparison's link.
 * @param a NBD_ANS_YES or NBD_ANS_NO; NBD_ANS_NONE does nothing.
 */
static void answer(nbd_ans_t a)
{
    const uint16_t conn = (uint16_t)atomic_load(&s_cmp_conn);
    if (a == NBD_ANS_NONE || conn == BLE_HS_CONN_HANDLE_NONE) {
        return;
    }
    struct ble_sm_io io;
    memset(&io, 0, sizeof io);
    io.action = BLE_SM_IOACT_NUMCMP;
    io.numcmp_accept = a == NBD_ANS_YES ? 1u : 0u;
    const int rc = ble_sm_inject_io(conn, &io);
    ESP_LOGI(TAG, "number %s, rc %d", a == NBD_ANS_YES ? "confirmed"
                                                       : "refused", rc);
    if (a == NBD_ANS_NO) {
        atomic_store(&s_cmp_conn, BLE_HS_CONN_HANDLE_NONE);
    }
}

/** @brief The security level for NimBLE from the window: pairing taken
 *         only while it is open.  Called under s_mux. */
static void set_level(void)
{
    ble_hs_cfg.sm_sec_lvl = nbd_sec_lvl(&s_pair);
}

/**
 * @brief Delete a link's keys and end it.
 * @param conn The connection.
 */
static void drop(uint16_t conn)
{
    struct ble_gap_conn_desc d;
    if (ble_gap_conn_find(conn, &d) == 0) {
        (void)ble_store_util_delete_peer(&d.peer_id_addr);
    }
    (void)ble_gap_terminate(conn, BLE_ERR_AUTH_FAIL);
}

/**
 * @brief The store is full or overflows: refuse, push nothing out.
 * @param event The store's event.
 * @param arg   Unused.
 * @return BLE_HS_ESTORE_CAP: the pairing fails.
 */
static int store_full(struct ble_store_status_event *event, void *arg)
{
    (void)event;
    (void)arg;
    taskENTER_CRITICAL(&s_mux);
    nbd_full(&s_pair, node_ms());
    set_level();
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGW(TAG, "bond store full: pairing refused");
    return BLE_HS_ESTORE_CAP;
}

void node_srv_bsec_start(void)
{
    nbd_init(&s_pair);
    ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_YESNO;
    ble_hs_cfg.sm_bonding = 1u;
    ble_hs_cfg.sm_mitm = 1u;
    ble_hs_cfg.sm_sc = 1u;
    ble_hs_cfg.sm_sc_only = 1u;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.store_status_cb = store_full;
    set_level();
    ble_store_config_init();
    const bool on = nbd_app_load(&nc_nvs, &s_app_way.note);
    atomic_store(&s_app, on);
    if (s_app_way.note != NBD_APP_KEPT) {
        ESP_LOGW(TAG, "APP MODE cannot be read: OFF until it is switched");
    }
    int n = 0;
    (void)ble_store_util_count(BLE_STORE_OBJ_TYPE_PEER_SEC, &n);
    ESP_LOGI(TAG, "%d bond(s), APP MODE %s", n, on ? "ON" : "OFF");
}

/**
 * @brief ENC_CHANGE: the window's result, and a link without a bond
 *        loses its keys.
 * @param ev The event.
 */
static void enc_change(const struct ble_gap_event *ev)
{
    const uint16_t conn = ev->enc_change.conn_handle;
    nbd_sec_t s;
    memset(&s, 0, sizeof s);
    (void)sec_of(conn, &s);
    taskENTER_CRITICAL(&s_mux);
    const nbd_res_t r = nbd_result(&s_pair, ev->enc_change.status, &s,
                                   node_ms());
    set_level();
    taskEXIT_CRITICAL(&s_mux);
    atomic_store(&s_cmp_conn, BLE_HS_CONN_HANDLE_NONE);
    ESP_LOGI(TAG, "encryption %d: enc %u auth %u bonded %u key %u",
             ev->enc_change.status, (unsigned)s.encrypted,
             (unsigned)s.authenticated, (unsigned)s.bonded,
             (unsigned)s.key_size);
    if (r == NBD_R_DROP) {
        ESP_LOGW(TAG, "a link encrypted without a bond: keys deleted");
        drop(conn);
    }
}

/**
 * @brief PASSKEY_ACTION: only Numeric Comparison is answered; the number
 *        shows while the window is open, else it is refused at once.
 * @param ev The event.
 */
static void passkey(const struct ble_gap_event *ev)
{
    const uint16_t conn = ev->passkey.conn_handle;
    struct ble_sm_io io;
    memset(&io, 0, sizeof io);
    io.action = ev->passkey.params.action;
    if (ev->passkey.params.action != BLE_SM_IOACT_NUMCMP) {
        /* DisplayYesNo against another capability: no comparison, no
         * bond.  The pairing fails on the missing answer's timeout. */
        ESP_LOGW(TAG, "passkey action %u not taken",
                 (unsigned)ev->passkey.params.action);
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    const nbd_ans_t a = nbd_number(&s_pair, ev->passkey.params.numcmp,
                                   node_ms());
    taskEXIT_CRITICAL(&s_mux);
    atomic_store(&s_cmp_conn, conn);
    answer(a);
}

int node_srv_bsec_gap(struct ble_gap_event *ev)
{
    switch (ev->type) {
    case BLE_GAP_EVENT_ENC_CHANGE:
        enc_change(ev);
        return 0;
    case BLE_GAP_EVENT_PASSKEY_ACTION:
        passkey(ev);
        return 0;
    case BLE_GAP_EVENT_REPEAT_PAIRING: {
        taskENTER_CRITICAL(&s_mux);
        const bool retry = nbd_repeat(&s_pair);
        taskEXIT_CRITICAL(&s_mux);
        if (!retry) {
            return BLE_GAP_REPEAT_PAIRING_IGNORE;
        }
        struct ble_gap_conn_desc d;
        if (ble_gap_conn_find(ev->repeat_pairing.conn_handle, &d) == 0) {
            (void)ble_store_util_delete_peer(&d.peer_id_addr);
        }
        return BLE_GAP_REPEAT_PAIRING_RETRY;
    }
    default:
        return 0;
    }
}

void node_srv_bsec_connected(uint16_t conn)
{
    struct ble_gap_conn_desc d;
    if (ble_gap_conn_find(conn, &d) != 0) {
        return;
    }
    struct ble_store_key_sec key;
    struct ble_store_value_sec val;
    memset(&key, 0, sizeof key);
    key.peer_addr = d.peer_id_addr;
    const bool stored = ble_store_read_peer_sec(&key, &val) == 0;
    const uint8_t *a = d.peer_id_addr.val;
    if (!nbd_should_secure(stored, d.sec_state.encrypted != 0u)) {
        ESP_LOGI(TAG, "%02X:%02X:%02X:%02X:%02X:%02X: %s, no security request",
                 a[5], a[4], a[3], a[2], a[1], a[0],
                 stored ? "already encrypted" : "no stored bond");
        return;
    }
    const int rc = ble_gap_security_initiate(conn);
    ESP_LOGI(TAG, "%02X:%02X:%02X:%02X:%02X:%02X: stored bond, security request rc %d",
             a[5], a[4], a[3], a[2], a[1], a[0], rc);
}

bool node_srv_bsec_bonded(uint16_t conn)
{
    nbd_sec_t s;
    return sec_of(conn, &s) && nbd_bonded(&s);
}

bool node_srv_bsec_peer(uint16_t conn, uint8_t addr[6])
{
    struct ble_gap_conn_desc d;
    if (ble_gap_conn_find(conn, &d) != 0) {
        return false;
    }
    memcpy(addr, d.peer_id_addr.val, sizeof d.peer_id_addr.val);
    return true;
}

bool node_srv_bsec_allows(uint16_t conn, uint8_t op, uint8_t arg)
{
    return nbd_allows(op, arg, node_srv_bsec_bonded(conn),
                      atomic_load(&s_app));
}

void node_srv_bsec_link_end(void)
{
    taskENTER_CRITICAL(&s_mux);
    nbd_link_end(&s_pair, node_ms());
    set_level();
    taskEXIT_CRITICAL(&s_mux);
    atomic_store(&s_cmp_conn, BLE_HS_CONN_HANDLE_NONE);
}

void node_srv_bsec_step(uint32_t now_ms, bool quiet)
{
    taskENTER_CRITICAL(&s_mux);
    const nbd_ans_t a = nbd_step(&s_pair, now_ms);
    set_level();
    taskEXIT_CRITICAL(&s_mux);
    answer(a);
    if (nbd_app_step(&s_app_way, &nc_nvs, atomic_load(&s_app), quiet,
                     now_ms)) {
        ESP_LOGI(TAG, "APP MODE stored");
    }
}

void node_srv_bsec_view(node_bond_view_t *out, uint32_t now_ms)
{
    memset(out, 0, sizeof *out);
    taskENTER_CRITICAL(&s_mux);
    out->st = s_pair.st;
    out->num = s_pair.num;
    out->secs = nbd_secs_left(&s_pair, now_ms);
    taskEXIT_CRITICAL(&s_mux);
    int n = 0;
    (void)ble_store_util_count(BLE_STORE_OBJ_TYPE_PEER_SEC, &n);
    out->bonds = (uint8_t)(n < 0 ? 0 : (n > 255 ? 255 : n));
    const uint16_t conn = nc_ble_conn();
    out->link = conn == BLE_HS_CONN_HANDLE_NONE ? NODE_BOND_LINK_NONE
                : node_srv_bsec_bonded(conn) ? NODE_BOND_LINK_BONDED
                                             : NODE_BOND_LINK_OPEN;
    out->app_mode = atomic_load(&s_app);
    out->app_note = s_app_way.note;
}

void node_srv_bsec_flags(bool *bonded, bool *app_mode)
{
    const uint16_t conn = nc_ble_conn();
    *bonded = conn != BLE_HS_CONN_HANDLE_NONE && node_srv_bsec_bonded(conn);
    *app_mode = atomic_load(&s_app);
}

void node_srv_bsec_pair(uint32_t now_ms)
{
    taskENTER_CRITICAL(&s_mux);
    const bool ok = nbd_open(&s_pair, now_ms);
    set_level();
    taskEXIT_CRITICAL(&s_mux);
    ESP_LOGI(TAG, "pairing window %s", ok ? "open for 30s" : "busy");
}

void node_srv_bsec_confirm(uint32_t now_ms)
{
    taskENTER_CRITICAL(&s_mux);
    const nbd_ans_t a = nbd_confirm(&s_pair, now_ms);
    taskEXIT_CRITICAL(&s_mux);
    answer(a);
}

void node_srv_bsec_refuse(uint32_t now_ms)
{
    taskENTER_CRITICAL(&s_mux);
    const nbd_ans_t a = nbd_refuse(&s_pair, now_ms);
    set_level();
    taskEXIT_CRITICAL(&s_mux);
    answer(a);
}

void node_srv_bsec_forget(void)
{
    const uint16_t conn = nc_ble_conn();
    const int rc = ble_store_clear();
    ESP_LOGW(TAG, "every bond deleted, rc %d", rc);
    if (conn != BLE_HS_CONN_HANDLE_NONE) {
        (void)ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
    }
}

void node_srv_bsec_app_toggle(uint32_t now_ms)
{
    const bool on = !atomic_load(&s_app);
    atomic_store(&s_app, on);
    if (!nbd_app_switch(&s_app_way, &nc_nvs, on, now_ms)) {
        ESP_LOGW(TAG, "APP MODE not stored: written again in %us",
                 (unsigned)(NBD_APP_AGAIN_MS / 1000u));
    }
    ESP_LOGI(TAG, "APP MODE %s", on ? "ON" : "OFF");
}
