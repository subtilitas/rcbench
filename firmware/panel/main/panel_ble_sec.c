/**
 * @file panel_ble_sec.c
 * @brief The panel's security manager on NimBLE (panel_ble_sec.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_ble_sec.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "host/ble_hs.h"
#include "host/ble_sm.h"
#include "host/ble_store.h"

#include "flash_gate.h"
#include "panel.h"
#include "panel_pair.h"

/** @brief NimBLE's NVS store (store/config); no header declares it. */
void ble_store_config_init(void);
/** @brief NimBLE's own ble_store_config_init(), under the linker's --wrap
 *         (main/CMakeLists.txt). */
void __real_ble_store_config_init(void);
/** @brief What every call of ble_store_config_init() reaches: the host calls
 *         it once more at each sync (ble_hs_pvcy.c), which sets the store's
 *         callbacks anew. */
void __wrap_ble_store_config_init(void);

/** @brief The log's tag. */
static const char *TAG = "bond";
/** @brief A bond's key size, bytes: the full 128 bits. */
#define KEY_BYTES 16u
/** @brief Keys deleted by one panel_ble_sec_forget_others() at most:
 *         CONFIG_BT_NIMBLE_MAX_BONDS. */
#define KEYS_MAX 3

static QueueHandle_t s_q;                       /**< panel_sec_evt_t */
static StaticQueue_t s_q_mem;                   /**< its control block */
static uint8_t s_q_buf[PANEL_BLE_SEC_QUEUE * sizeof(panel_sec_evt_t)]; /**< its items */

static atomic_bool s_held;                      /**< `blec` claims the store */
static atomic_uint s_writing;                   /**< writes under way */
static ble_store_write_fn  *s_store_write;      /**< NimBLE's own write */
static ble_store_delete_fn *s_store_delete;     /**< NimBLE's own deletion */

void panel_ble_sec_hold(bool on)
{
    atomic_store(&s_held, on);
}

bool panel_ble_sec_writing(void)
{
    return atomic_load(&s_held) || atomic_load(&s_writing) != 0u;
}

bool panel_ble_sec_quiet(void)
{
    return flash_gate_open(arm_live_or_coming() || panel_pair_node_live(),
                           supplies_live_or_coming()
                               || atomic_load(&s_supply_port_on))
           && !atomic_load(&s_prog_open);
}

/**
 * @brief Whether the store may write now (flash_gate_keys()).  Called with
 *        s_writing counted, so an ARM taken after this is refused.
 * @return true when it may.
 */
static bool store_may_write(void)
{
    return flash_gate_keys(atomic_load(&s_held), panel_ble_sec_quiet());
}

/**
 * @brief The host's store_write_cb: NimBLE's own through the gate.
 * @param type BLE_STORE_OBJ_TYPE_*.  @param val The record.
 * @return NimBLE's status; BLE_HS_ESTORE_FAIL when refused.
 */
static int store_write(int type, const union ble_store_value *val)
{
    int rc = BLE_HS_ESTORE_FAIL;
    atomic_fetch_add(&s_writing, 1u);
    if (store_may_write()) {
        rc = s_store_write(type, val);
    } else {
        ESP_LOGW(TAG, "record of type %d not stored: the bench is live", type);
    }
    atomic_fetch_sub(&s_writing, 1u);
    return rc;
}

/**
 * @brief The host's store_delete_cb: NimBLE's own through the gate.
 * @param type BLE_STORE_OBJ_TYPE_*.  @param key The record's key.
 * @return NimBLE's status; BLE_HS_ESTORE_FAIL when refused.
 */
static int store_delete(int type, const union ble_store_key *key)
{
    int rc = BLE_HS_ESTORE_FAIL;
    atomic_fetch_add(&s_writing, 1u);
    if (store_may_write()) {
        rc = s_store_delete(type, key);
    } else {
        ESP_LOGW(TAG, "record of type %d not deleted: the bench is live", type);
    }
    atomic_fetch_sub(&s_writing, 1u);
    return rc;
}

void __wrap_ble_store_config_init(void)
{
    __real_ble_store_config_init();
    s_store_write = ble_hs_cfg.store_write_cb;
    s_store_delete = ble_hs_cfg.store_delete_cb;
    ble_hs_cfg.store_write_cb = store_write;
    ble_hs_cfg.store_delete_cb = store_delete;
}

/**
 * @brief A bleu address as NimBLE's.
 * @param a The bleu address.  @param out Receives NimBLE's.
 */
static void to_ble(const bleu_addr_t *a, ble_addr_t *out)
{
    out->type = a->type;
    memcpy(out->val, a->val, sizeof(out->val));
}

void panel_ble_sec_init(void)
{
    s_q = xQueueCreateStatic(PANEL_BLE_SEC_QUEUE, sizeof(panel_sec_evt_t),
                             s_q_buf, &s_q_mem);
    ble_hs_cfg.sm_io_cap = BLE_HS_IO_DISPLAY_YESNO;
    ble_hs_cfg.sm_bonding = 1u;
    ble_hs_cfg.sm_mitm = 1u;
    ble_hs_cfg.sm_sc = 1u;
    ble_hs_cfg.sm_sc_only = 1u;
    ble_hs_cfg.sm_sec_lvl = 0u;
    ble_hs_cfg.sm_our_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    ble_hs_cfg.sm_their_key_dist = BLE_SM_PAIR_KEY_DIST_ENC | BLE_SM_PAIR_KEY_DIST_ID;
    /* A full store pushes the oldest bond out: the panel keeps one. */
    ble_hs_cfg.store_status_cb = ble_store_util_status_rr;
    ble_store_config_init();
}

/**
 * @brief Queue an event for `blec`; a full queue drops it with a line.
 * @param e The event.
 */
static void post(const panel_sec_evt_t *e)
{
    if (s_q != NULL && xQueueSend(s_q, e, 0) != pdTRUE) {
        ESP_LOGW(TAG, "event queue full: kind %u dropped", (unsigned)e->kind);
    }
}

int panel_ble_sec_gap(void *arg)
{
    const struct ble_gap_event *ev = (const struct ble_gap_event *)arg;
    panel_sec_evt_t e;
    memset(&e, 0, sizeof(e));
    switch (ev->type) {
    case BLE_GAP_EVENT_ENC_CHANGE: {
        struct ble_gap_conn_desc d;
        e.kind = PANEL_SEC_ENC;
        e.conn = ev->enc_change.conn_handle;
        e.status = ev->enc_change.status;
        if (ble_gap_conn_find(e.conn, &d) == 0) {
            e.bond = d.sec_state.encrypted && d.sec_state.authenticated
                     && d.sec_state.bonded && d.sec_state.key_size == KEY_BYTES;
        }
        ESP_LOGI(TAG, "encryption of handle %u: status %d, bond %u",
                 (unsigned)e.conn, e.status, (unsigned)e.bond);
        post(&e);
        return 0;
    }
    case BLE_GAP_EVENT_PASSKEY_ACTION:
        if (ev->passkey.params.action != BLE_SM_IOACT_NUMCMP) {
            ESP_LOGW(TAG, "passkey action %u not taken",
                     (unsigned)ev->passkey.params.action);
            return 0;
        }
        e.kind = PANEL_SEC_NUM;
        e.conn = ev->passkey.conn_handle;
        e.num = ev->passkey.params.numcmp;
        post(&e);
        return 0;
    case BLE_GAP_EVENT_REPEAT_PAIRING: {
        /* The panel pairs only on PAIR NODE, which deleted the old key. */
        struct ble_gap_conn_desc d;
        /* RETRY with the key still stored would ask again without end. */
        return ble_gap_conn_find(ev->repeat_pairing.conn_handle, &d) == 0
                       && ble_store_util_delete_peer(&d.peer_id_addr) == 0
                   ? BLE_GAP_REPEAT_PAIRING_RETRY
                   : BLE_GAP_REPEAT_PAIRING_IGNORE;
    }
    default:
        return 0;
    }
}

bool panel_ble_sec_get(panel_sec_evt_t *out)
{
    return s_q != NULL && xQueueReceive(s_q, out, 0) == pdTRUE;
}

bool panel_ble_sec_has_key(const bleu_addr_t *a)
{
    union ble_store_key key;
    union ble_store_value value;
    memset(&key, 0, sizeof(key));
    to_ble(a, &key.sec.peer_addr);
    return ble_store_read_peer_sec(&key.sec, &value.sec) == 0;
}

int panel_ble_sec_start(uint16_t conn)
{
    const int rc = ble_gap_security_initiate(conn);
    ESP_LOGI(TAG, "security on handle %u: rc %d", (unsigned)conn, rc);
    return rc;
}

int panel_ble_sec_answer(uint16_t conn, bool yes)
{
    struct ble_sm_io io;
    memset(&io, 0, sizeof(io));
    io.action = BLE_SM_IOACT_NUMCMP;
    io.numcmp_accept = yes ? 1u : 0u;
    const int rc = ble_sm_inject_io(conn, &io);
    ESP_LOGI(TAG, "number %s on handle %u: rc %d", yes ? "confirmed" : "refused",
             (unsigned)conn, rc);
    return rc;
}

void panel_ble_sec_forget(const bleu_addr_t *a)
{
    ble_addr_t peer;
    to_ble(a, &peer);
    const int rc = ble_store_util_delete_peer(&peer);
    ESP_LOGI(TAG, "keys of %02X:%02X:%02X:%02X:%02X:%02X deleted: rc %d",
             peer.val[5], peer.val[4], peer.val[3], peer.val[2], peer.val[1],
             peer.val[0], rc);
}

void panel_ble_sec_forget_others(const bleu_addr_t *keep)
{
    ble_addr_t peers[KEYS_MAX];
    int n = 0;
    if (ble_store_util_bonded_peers(peers, &n, KEYS_MAX) != 0) {
        return;
    }
    ble_addr_t k;
    to_ble(keep, &k);
    for (int i = 0; i < n && i < KEYS_MAX; ++i) {
        if (ble_addr_cmp(&peers[i], &k) != 0) {
            (void)ble_store_util_delete_peer(&peers[i]);
            ESP_LOGI(TAG, "an older bond deleted");
        }
    }
}
