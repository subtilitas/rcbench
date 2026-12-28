/**
 * @file
 * @brief The Dial's NimBLE peripheral: the dialknob GATT service, the
 *        advertising, the bound panel and the connection parameters.
 *
 * The service (protocols/dialknob, README "The service"): EVENT notify,
 * STATUS notify and read, SCREEN write without response, INFO read.  The
 * Dial advertises the service UUID with its name `DIAL-xxxx` in the scan
 * response: every 100ms to anyone while it holds no bound panel, every
 * 500ms to its bound panel only, through the controller's accept list,
 * once it holds one.  A bound panel that the store does not give
 * (dial_bond.h) stops the advertising until it is forgotten: a stranger
 * would be the next to bind.
 *
 * The bind: the first central that subscribes to EVENT is the bound panel;
 * its address goes to NVS (non-volatile storage, namespace "dial", key
 * "panel") and to the accept list.  A 10,000ms hold of the screen button
 * forgets it (dial_ble_forget()).  The panel's own address is taken as the
 * controller reports it; the panel runs no privacy, so the address does not
 * change.
 *
 * The peripheral's skeleton (the host, the address, the advertising's
 * start, the GAP events, the update's hooks) is the node core's
 * (firmware/nodecore, nc_ble.h); the bound panel's record (dial_bond.h)
 * goes through its NVS backend (nc_nvs.h).
 *
 * Connection parameters: the central's at the connect; once the panel
 * subscribes to EVENT the Dial asks for 11.25 to 15ms, latency 0,
 * supervision 1,000ms; after 10,000ms without a turn it asks for latency
 * 12, and the next turn asks for 0 again.  Whether the panel grants them is
 * not measured.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

#include "dial.h"
#include "dial_bond.h"
#include "dial_status.h"

#include "devota.h"
#include "esp_app_desc.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "host/ble_hs.h"
#include "nc_ble.h"
#include "nc_nvs.h"

/** @brief The image's role, which an update over Bluetooth LE checks: the
 *         board's own kind (dial_board.h). */
DEVOTA_ROLE(DIAL_BOARD_KIND);

/** @brief The panel's packets waiting for the face task. */
#define PANEL_QUEUE 32u

/** @brief The log's tag. */
static const char *TAG = "ble";

/** @brief The service's UUID. */
static const ble_uuid128_t s_uuid_svc =
    BLE_UUID128_INIT(DK_UUID_LE(DK_UUID_SVC));
/** @brief EVENT's UUID. */
static const ble_uuid128_t s_uuid_event =
    BLE_UUID128_INIT(DK_UUID_LE(DK_UUID_EVENT));
/** @brief STATUS's UUID. */
static const ble_uuid128_t s_uuid_status =
    BLE_UUID128_INIT(DK_UUID_LE(DK_UUID_STATUS));
/** @brief SCREEN's UUID. */
static const ble_uuid128_t s_uuid_screen =
    BLE_UUID128_INIT(DK_UUID_LE(DK_UUID_SCREEN));
/** @brief INFO's UUID. */
static const ble_uuid128_t s_uuid_info =
    BLE_UUID128_INIT(DK_UUID_LE(DK_UUID_INFO));

/** @brief The characteristics' value handles, written by NimBLE at
 *         registration. @{ */
static uint16_t s_h_event;
static uint16_t s_h_status; /**< STATUS */
static uint16_t s_h_screen; /**< SCREEN */
static uint16_t s_h_info; /**< INFO */
/** @} */

/** @brief One packet from the panel. */
typedef struct {
    uint8_t len;               /**< its length */
    uint8_t b[DK_PKT_MAX];     /**< its bytes */
} panel_pkt_t;

/** @brief The link's state, written by the host task and read by the
 *         others. @{ */
static atomic_bool s_sub_event; /**< the panel subscribed to EVENT */
static atomic_bool s_sub_status; /**< the panel subscribed to STATUS */
static atomic_uint_least32_t s_links; /**< connections since start */
static atomic_uint_least16_t s_echo; /**< the last STATE's panel ms */
static atomic_bool s_idle; /**< the link runs at DK_LATENCY_IDLE */
static atomic_uint_least32_t s_last_turn; /**< the last turn, ms */
static atomic_uint_least16_t s_last_reason; /**< the last disconnect's
                                                 reason, 0 before one */
static atomic_uint_least32_t s_param_fails; /**< parameter requests the
                                                 host refused */
/** @} */
/** @brief The bound panel. @{ */
static atomic_int s_bond; /**< dial_bond_t: whose connection is taken */
static ble_addr_t s_panel; /**< the bound panel's address */
static dial_bond_way_t s_way; /**< the last bind or forget on its way to NVS,
                                   under s_way_mx */
static SemaphoreHandle_t s_way_mx; /**< binds come from the NimBLE host, forgets
                                        from the button and the console, tries
                                        from the face's task */
/** @} */
/**
 * @brief Whether the Dial is in a state of its bond.
 * @param b the state
 * @return true when the Dial is in state @p b
 */
static bool bond_is(dial_bond_t b)
{
    return atomic_load(&s_bond) == (int)b;
}
/** @brief The advertised name. */
static char s_name[DK_NAME_MAX + 1u] = "DIAL";
/** @brief The panel's packets for the face task. */
static QueueHandle_t s_rx;

/**
 * @brief The INFO value.
 * @param out DK_LEN_INFO bytes
 * @return its length, or 0
 */
static size_t info_value(uint8_t *out)
{
    dk_info_t i;
    unsigned v[3] = { 0, 0, 0 };
    memset(&i, 0, sizeof i);
    sscanf(esp_app_get_description()->version, "%u.%u.%u", &v[0], &v[1],
           &v[2]);
    i.proto = DK_PROTOCOL;
    for (unsigned k = 0; k < 3u; ++k) {
        i.fw[k] = (uint8_t)(v[k] > 255u ? 255u : v[k]);
    }
    i.flags = (uint8_t)((bond_is(DIAL_BOND_PANEL) ? DK_INFO_BOUND : 0u)
                        | (RCBENCH_DIAL_HOOKS ? DK_INFO_HOOKS : 0u));
    i.hw = DIAL_BOARD_HW;
    dk_text_copy(i.name, sizeof i.name, s_name);
    return dk_info_encode(&i, out);
}

/**
 * @brief GATT access to the service's characteristics, in the host task.
 * @param conn the connection
 * @param attr the attribute's handle
 * @param ctxt the operation
 * @param arg  unused
 * @return 0 or an ATT error
 */
static int chr_access(uint16_t conn, uint16_t attr,
                      struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)conn;
    (void)arg;
    if (ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR && attr == s_h_screen) {
        panel_pkt_t p;
        uint16_t len = 0;
        if (OS_MBUF_PKTLEN(ctxt->om) > DK_PKT_MAX
            || ble_hs_mbuf_to_flat(ctxt->om, p.b, sizeof p.b, &len) != 0) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
        p.len = (uint8_t)len;
        (void)xQueueSend(s_rx, &p, 0);  /* full: dropped, the seq skips */
        return 0;
    }
    if (ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint8_t v[DK_PKT_MAX];
        size_t n = 0;
        if (attr == s_h_info) {
            n = info_value(v);
        } else if (attr == s_h_status) {
            n = dial_status_get(v);
        } else {
            return BLE_ATT_ERR_READ_NOT_PERMITTED;
        }
        return os_mbuf_append(ctxt->om, v, (uint16_t)n) == 0
                   ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

/** @brief The service. */
static const struct ble_gatt_svc_def s_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_uuid_svc.u,
        .characteristics = (struct ble_gatt_chr_def[]){
            { .uuid = &s_uuid_event.u, .access_cb = chr_access,
              .val_handle = &s_h_event, .flags = BLE_GATT_CHR_F_NOTIFY },
            { .uuid = &s_uuid_status.u, .access_cb = chr_access,
              .val_handle = &s_h_status,
              .flags = BLE_GATT_CHR_F_NOTIFY | BLE_GATT_CHR_F_READ },
            { .uuid = &s_uuid_screen.u, .access_cb = chr_access,
              .val_handle = &s_h_screen, .flags = BLE_GATT_CHR_F_WRITE_NO_RSP },
            { .uuid = &s_uuid_info.u, .access_cb = chr_access,
              .val_handle = &s_h_info, .flags = BLE_GATT_CHR_F_READ },
            { 0 },
        },
    },
    { 0 },
};

/** @brief Read the bound panel from NVS. */
static void bind_load(void)
{
    uint8_t v[DIAL_BOND_LEN];
    const dial_bond_t b = dial_bond_load(&nc_nvs, v);
    if (b == DIAL_BOND_PANEL) {
        s_panel.type = v[0];
        memcpy(s_panel.val, v + 1, 6);
    } else if (b == DIAL_BOND_UNREAD) {
        ESP_LOGE(TAG, "the bound panel cannot be read: no advertising until "
                      "it is forgotten");
    }
    atomic_store(&s_bond, (int)b);
}

/**
 * @brief Keep a panel's address in NVS, or erase it; dial_ble_poll() tries
 *        again what NVS did not take.
 * @param a the address; NULL erases
 */
static void bind_store(const ble_addr_t *a)
{
    uint8_t v[DIAL_BOND_LEN] = { 0 };
    if (a != NULL) {
        v[0] = a->type;
        memcpy(v + 1, a->val, 6);
    }
    (void)xSemaphoreTake(s_way_mx, portMAX_DELAY);
    const bool ok = dial_bond_change(&s_way, &nc_nvs, a != NULL ? v : NULL,
                                     (uint32_t)(esp_timer_get_time() / 1000));
    (void)xSemaphoreGive(s_way_mx);
    if (!ok) {
        ESP_LOGW(TAG, "NVS did not take the %s: tried again in %us",
                 a != NULL ? "bind" : "forget",
                 (unsigned)(NCORE_AGAIN_MS / 1000u));
    }
}

/**
 * @brief The advertising (nc_ble_proto_t's adv): to anyone every 100ms
 *        while unbound, every 500ms through the accept list to the bound
 *        panel otherwise.  The bytes are protocols/dialknob's
 *        (dk_adv_build(), dk_rsp_build()), held by test_dialknob_golden.
 * @param out the set-up
 * @return false while the bound panel cannot be read
 */
static bool adv_fill(nc_ble_adv_t *out)
{
    if (bond_is(DIAL_BOND_UNREAD)) {
        return false;
    }
    const bool bound = bond_is(DIAL_BOND_PANEL);
    out->ad_len = (uint8_t)dk_adv_build(out->ad, sizeof out->ad);
    out->rsp_len = (uint8_t)dk_rsp_build(s_name, out->rsp, sizeof out->rsp);
    out->itvl_ms = (uint16_t)(bound ? DK_ADV_BOUND_MS : DK_ADV_UNBOUND_MS);
    out->accept_only = bound;
    out->accept = s_panel;
    return true;
}

/**
 * @brief Ask for the connection parameters.
 * @param latency peripheral latency, events
 */
static void ask_params(uint16_t latency)
{
    const struct ble_gap_upd_params p = {
        .itvl_min = DK_ITVL_MIN,
        .itvl_max = DK_ITVL_MAX,
        .latency = latency,
        .supervision_timeout = DK_SUPERVISION,
    };
    const uint16_t conn = nc_ble_conn();
    if (conn == NC_BLE_CONN_NONE) {
        return;
    }
    const int rc = ble_gap_update_params(conn, &p);
    if (rc != 0) {
        atomic_fetch_add(&s_param_fails, 1u);
        ESP_LOGW(TAG, "the parameter request (latency %u) did not go: %d",
                 (unsigned)latency, rc);
    }
}

/**
 * @brief The panel subscribed to EVENT: bind it if none is bound, and ask
 *        for the active parameters.
 * @param conn the connection
 */
static void subscribed(uint16_t conn)
{
    struct ble_gap_conn_desc d;
    if (bond_is(DIAL_BOND_NONE) && ble_gap_conn_find(conn, &d) == 0) {
        s_panel = d.peer_id_addr;
        atomic_store(&s_bond, (int)DIAL_BOND_PANEL);
        bind_store(&s_panel);
        ESP_LOGI(TAG, "bound to %02X:%02X:%02X:%02X:%02X:%02X",
                 s_panel.val[5], s_panel.val[4], s_panel.val[3],
                 s_panel.val[2], s_panel.val[1], s_panel.val[0]);
        dial_buzz_tone(2000, 60);
    }
    atomic_store(&s_idle, false);
    ask_params(DK_LATENCY_ACTIVE);
}

/**
 * @brief A central connected (nc_ble_proto_t's connected): counted.
 * @param conn unused
 */
static void on_connect(uint16_t conn)
{
    (void)conn;
    atomic_fetch_add(&s_links, 1u);
}

/**
 * @brief The link ended (nc_ble_proto_t's disconnected): both
 *        subscriptions off, the reason kept for the console's `status`.
 * @param reason NimBLE's reason
 */
static void on_disconnect(int reason)
{
    atomic_store(&s_last_reason, (uint16_t)reason);
    atomic_store(&s_sub_event, false);
    atomic_store(&s_sub_status, false);
}

/**
 * @brief A subscription (nc_ble_proto_t's subscribe): EVENT binds the
 *        panel and asks for the active parameters; STATUS is noted; the
 *        others are the update's.
 * @param conn the connection
 * @param attr the value handle
 * @param on   notify on
 * @return true for EVENT and STATUS
 */
static bool on_subscribe(uint16_t conn, uint16_t attr, bool on)
{
    if (attr == s_h_event) {
        atomic_store(&s_sub_event, on);
        if (on) {
            subscribed(conn);
        }
        return true;
    }
    if (attr == s_h_status) {
        atomic_store(&s_sub_status, on);
        return true;
    }
    return false;
}

/** @brief The address is known (nc_ble_proto_t's sync): the name. */
static void on_sync(void)
{
    const uint8_t *a = nc_ble_addr();
    snprintf(s_name, sizeof s_name, "DIAL-%02X%02X", a[1], a[0]);
    nc_ble_set_name(s_name);
    ESP_LOGI(TAG, "%s, %s", s_name,
             bond_is(DIAL_BOND_PANEL)  ? "bound"
             : bond_is(DIAL_BOND_NONE) ? "not bound"
                                       : "bound panel not readable");
}

/** @brief The dialknob service on the node core's peripheral. */
static const nc_ble_proto_t k_proto = {
    .svcs = s_svcs,
    .sync = on_sync,
    .adv = adv_fill,
    .connected = on_connect,
    .disconnected = on_disconnect,
    .subscribe = on_subscribe,
};

void dial_ble_start(void)
{
    s_rx = xQueueCreate(PANEL_QUEUE, sizeof(panel_pkt_t));
    s_way_mx = xSemaphoreCreateMutex();
    bind_load();
    if (!nc_ble_start(&k_proto)) {
        return;
    }
    (void)devota_start(DIAL_BOARD_KIND, BLEOTA_CONFIRM_PRESS,
                       dial_input_update_key);
#if CONFIG_RCBENCH_DIAL_BOARD_K518
    /* The K518's key names the offer it was made for. */
    devota_offer_key(dial_input_offer_key);
#endif
    nc_ble_run();
}

bool dial_ble_ready(void)
{
    return nc_ble_conn() != NC_BLE_CONN_NONE && atomic_load(&s_sub_event);
}

bool dial_ble_send_event(const uint8_t *pkt, size_t len)
{
    if (!atomic_load(&s_sub_event)) {
        return false;
    }
    return nc_ble_notify(s_h_event, pkt, len);
}

void dial_ble_send_status(const uint8_t *pkt, size_t len)
{
    if (!dial_status_put(pkt, len)) {
        return;
    }
    if (atomic_load(&s_sub_status)) {
        (void)nc_ble_notify(s_h_status, pkt, len);
    }
}

bool dial_ble_take(uint8_t *buf, size_t *len)
{
    panel_pkt_t p;
    if (s_rx == NULL || xQueueReceive(s_rx, &p, 0) != pdTRUE) {
        return false;
    }
    memcpy(buf, p.b, p.len);
    *len = p.len;
    return true;
}

void dial_ble_turned(uint32_t now_ms)
{
    atomic_store(&s_last_turn, now_ms);
    if (atomic_exchange(&s_idle, false) && dial_ble_ready()) {
        ask_params(DK_LATENCY_ACTIVE);
    }
}

void dial_ble_poll(void)
{
    /* The input task stamps a turn while the face task draws: the stamp
     * first, then the clock, or a turn during the drawing reads as 49.7 days
     * without one. */
    const uint32_t turn_ms = (uint32_t)atomic_load(&s_last_turn);
    const uint32_t now_ms = (uint32_t)(esp_timer_get_time() / 1000);
    if (dial_ble_ready() && !atomic_load(&s_idle)
        && now_ms - turn_ms >= DK_IDLE_MS) {
        atomic_store(&s_idle, true);
        ask_params(DK_LATENCY_IDLE);
    }
    /* A flash write stalls the update's own: it waits for that. */
    if (!devota_active() && xSemaphoreTake(s_way_mx, 0) == pdTRUE) {
        /* The clock once more, under the mutex: a bind or forget that came
         * since the reading above is stamped later than it, and its wait
         * would read as 49.7 days gone. */
        const uint32_t try_ms = (uint32_t)(esp_timer_get_time() / 1000);
        if (dial_bond_step(&s_way, &nc_nvs, try_ms)) {
            ESP_LOGI(TAG, "%s", s_way.bind ? "bind stored" : "forget stored");
        }
        (void)xSemaphoreGive(s_way_mx);
    }
}

void dial_ble_forget(void)
{
    atomic_store(&s_bond, (int)DIAL_BOND_NONE);
    bind_store(NULL);
    if (nc_ble_conn() != NC_BLE_CONN_NONE) {
        nc_ble_terminate();  /* then the advertising */
    } else {
        nc_ble_adv_stop();
        nc_ble_advertise();
    }
}

void dial_ble_drop(void)
{
    /* Not ready from here: no EVENT goes before the disconnect event. */
    atomic_store(&s_sub_event, false);
    atomic_store(&s_sub_status, false);
    nc_ble_terminate();
}

bool dial_ble_bound(void)
{
    return bond_is(DIAL_BOND_PANEL);
}

bool dial_ble_bond_unread(void)
{
    return bond_is(DIAL_BOND_UNREAD);
}

uint16_t dial_ble_last_reason(void)
{
    return (uint16_t)atomic_load(&s_last_reason);
}

uint32_t dial_ble_param_fails(void)
{
    return (uint32_t)atomic_load(&s_param_fails);
}

uint32_t dial_ble_link_count(void)
{
    return (uint32_t)atomic_load(&s_links);
}

int8_t dial_ble_rssi(void)
{
    int8_t rssi = DK_RSSI_NONE;
    if (!nc_ble_rssi(&rssi) || rssi < DK_RSSI_MIN || rssi > DK_RSSI_MAX) {
        return DK_RSSI_NONE;
    }
    return rssi;
}

const char *dial_ble_name(void)
{
    return s_name;
}

void dial_ble_addresses(char *own, char *panel)
{
    const uint8_t *a = nc_ble_addr();
    snprintf(own, 20, "%02X:%02X:%02X:%02X:%02X:%02X", a[5], a[4], a[3], a[2],
             a[1], a[0]);
    if (!bond_is(DIAL_BOND_PANEL)) {
        panel[0] = '\0';
        return;
    }
    snprintf(panel, 20, "%02X:%02X:%02X:%02X:%02X:%02X %c", s_panel.val[5],
             s_panel.val[4], s_panel.val[3], s_panel.val[2], s_panel.val[1],
             s_panel.val[0], s_panel.type == BLE_ADDR_RANDOM ? 'R' : 'P');
}

void dial_ble_set_echo(uint16_t ms)
{
    atomic_store(&s_echo, ms);
}

uint16_t dial_ble_echo(void)
{
    return (uint16_t)atomic_load(&s_echo);
}
