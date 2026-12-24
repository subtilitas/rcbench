/**
 * @file node_ble.c
 * @brief The node's Bluetooth LE (Low Energy) peripheral on NimBLE: the
 *        node service of protocols/rcnode, the advertising, and the
 *        `ble_tx` task that notifies the STREAM packets the role queues.
 *
 * The peripheral's skeleton (the host, the address, the advertising's
 * start, the GAP events, the update's hooks) is the node core's
 * (firmware/nodecore, nc_ble.h); this file holds the node service, its
 * advertising data and its callbacks.
 *
 * One central at a time.  Advertising runs at a 100ms interval whenever no
 * link stands and the display node's SETUP does not hold it off
 * (node_ble_hold_adv()).  The scan response and the GAP (generic access
 * profile) name carry the node's own name when one is set (node_set.c),
 * else "rcbench-pwr-XXXX"; a central finds the node by its manufacturer
 * data either way.  The sensor roles have no pairing and no bonding: the
 * readings are measurements.  The servo role bonds with the panel (LE
 * Secure Connections, node_srv_bsec.h) and takes each CONTROL write by
 * its op and the link's bond (node_srv_bond.h); a refused write gets ATT
 * error RCNODE_ATT_BOND.  The panel asks for the connection parameters;
 * the node asks for none of its own.
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "devota.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "nc_ble.h"
#include "nc_link.h"
#if CONFIG_RCNODE_ROLE_SERVO
#include "node_srv.h"
#include "node_srv_bsec.h"
#include "node_srv_frame.h"
#endif

/** @brief The image's update kind, which an update over Bluetooth LE
 *         checks (node_board.h): kind 0 is no device's, so the servo node
 *         takes its image over USB only. */
DEVOTA_ROLE(NODE_IMAGE_KIND);

/** @brief STREAM packets waiting for `ble_tx`: 32 is 640ms of windows. */
#define TX_QUEUE_LEN 32u
/** @brief The advertising interval, ms. */
#define ADV_ITVL_MS 100u

/** @brief The longest STREAM packet the role sends: the servo role's
 *         RCNODE_T_SRV_TANS (RCNODE_PKT_LONG); RCNODE_PKT_MAX for the others. */
#if CONFIG_RCNODE_ROLE_SERVO
#define TX_ITEM_MAX RCNODE_PKT_LONG
#else
#define TX_ITEM_MAX RCNODE_PKT_MAX
#endif

/** @brief The longest CONTROL write the role takes: the servo role's
 *         RCNODE_OP_SRV_TUN; RCNODE_CTL_MAX for the others. */
#if CONFIG_RCNODE_ROLE_SERVO
#define CTL_RX_MAX RCNODE_TUN_MAX
#else
#define CTL_RX_MAX RCNODE_CTL_MAX
#endif

/** @brief One queued STREAM packet. */
typedef struct {
    uint8_t n;                   /**< its length */
    uint8_t b[TX_ITEM_MAX];      /**< its bytes */
} tx_item_t;

static ble_uuid128_t s_uuid_svc;      /**< the node service */
static ble_uuid128_t s_uuid_stream;   /**< STREAM */
static ble_uuid128_t s_uuid_status;   /**< STATUS */
static ble_uuid128_t s_uuid_control;  /**< CONTROL */
static ble_uuid128_t s_uuid_info;     /**< INFO */

static uint16_t s_h_stream;   /**< STREAM's value handle */
static uint16_t s_h_status;   /**< STATUS's value handle */

static uint8_t s_role;                          /**< RCNODE_ROLE_* */
static char    s_name[RCNODE_NAME_MAX];         /**< the advertised name */

static atomic_bool     s_stream_sub;  /**< STREAM notifications on */
static atomic_bool     s_stopping;    /**< node_ble_stop() ran: no new advertising */
static atomic_bool     s_adv_held;    /**< node_ble_hold_adv(): no advertising */
static atomic_uint     s_dropped;     /**< STREAM packets not sent */
static atomic_uint     s_stream_seq;  /**< the next STREAM seq */
static uint8_t         s_info_seq;    /**< INFO reads; host task only */

static QueueHandle_t s_txq;                       /**< tx_item_t */
static portMUX_TYPE  s_status_mux = portMUX_INITIALIZER_UNLOCKED;  /**< guards s_status */
static uint8_t       s_status[RCNODE_STATUS_LEN]; /**< the last status, encoded */
static uint8_t       s_status_seq;                /**< STATUS packets; node task only */

/**
 * @brief The GATT (generic attribute profile) access callback of every
 *        characteristic: STATUS and INFO reads, CONTROL writes.
 *
 * @param conn The connection; none when the host reads the value itself, for
 *             the STATUS notification.
 * @param attr The attribute handle.
 * @param ctxt What is asked.
 * @param arg The characteristic's RCNODE_ID_*.
 * @return 0 or an ATT (attribute protocol) error.
 */
static int chr_access(uint16_t conn, uint16_t attr,
                      struct ble_gatt_access_ctxt *ctxt, void *arg)
{
    (void)attr;
    const bool ours = ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR
                          ? nc_link_reads(nc_ble_conn(), conn)
                          : nc_link_is(nc_ble_conn(), conn);
    if (!ours) {
        return BLE_ATT_ERR_UNLIKELY;    /* not the link's central */
    }
    const uintptr_t id = (uintptr_t)arg;
    if (id == RCNODE_ID_STATUS && ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        uint8_t b[RCNODE_STATUS_LEN];
        taskENTER_CRITICAL(&s_status_mux);
        memcpy(b, s_status, sizeof b);
        taskEXIT_CRITICAL(&s_status_mux);
        return os_mbuf_append(ctxt->om, b, sizeof b) == 0
               ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (id == RCNODE_ID_INFO && ctxt->op == BLE_GATT_ACCESS_OP_READ_CHR) {
        rcnode_info_t info;
        memset(&info, 0, sizeof info);
        info.hdr.seq    = s_info_seq;
        s_info_seq = (uint8_t)(s_info_seq + 1u);
        info.hdr.t_node = (uint32_t)node_us();
        info.proto      = RCNODE_PROTO;
        info.role       = s_role;
        info.board      = NODE_BOARD_ID;
        info.addr_type  = nc_ble_own_type() == BLE_OWN_ADDR_PUBLIC ? 0u : 1u;
        memcpy(info.addr, nc_ble_addr(), sizeof info.addr);
        node_role->info(&info);
        uint8_t b[RCNODE_INFO_LEN];
        const size_t n = rcnode_enc_info(&info, b, sizeof b);
        return os_mbuf_append(ctxt->om, b, (uint16_t)n) == 0
               ? 0 : BLE_ATT_ERR_INSUFFICIENT_RES;
    }
    if (id == RCNODE_ID_CONTROL && ctxt->op == BLE_GATT_ACCESS_OP_WRITE_CHR) {
        uint8_t b[CTL_RX_MAX];
        uint16_t n = 0u;
        if (OS_MBUF_PKTLEN(ctxt->om) > sizeof b
            || ble_hs_mbuf_to_flat(ctxt->om, b, sizeof b, &n) != 0) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
#if CONFIG_RCNODE_ROLE_SERVO
        if (n > 0u && b[0] == RCNODE_OP_SRV_TUN) {
            /* The page tunnel: its own layout, up to 240 bytes; a bonded
             * link's only. */
            if (!node_srv_bsec_allows(conn, RCNODE_OP_SRV_TUN, 0u)) {
                return RCNODE_ATT_BOND;
            }
            const rcnode_err_t te = node_srv_ble_tunnel(b, n);
            return te == RCNODE_OK ? 0
                   : te == RCNODE_ERR_LEN ? BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN
                                          : BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }
#endif
        rcnode_ctl_t c;
        const rcnode_err_t e = rcnode_dec_ctl(b, n, &c);
        if (e == RCNODE_ERR_LEN) {
            return BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN;
        }
        if (e != RCNODE_OK || !rcnode_ctl_for_role(s_role, c.op)) {
            return BLE_ATT_ERR_VALUE_NOT_ALLOWED;
        }
#if CONFIG_RCNODE_ROLE_SERVO
        /* Every write by its op and the link's bond: STOP and the OFFs from
         * any central, the panel's writes from a bond only. */
        const uint8_t opa = c.op == RCNODE_OP_SRV_POWER ? c.pw_on
                            : c.op == RCNODE_OP_SRV_SOURCE ? c.src
                            : c.op == RCNODE_OP_SRV_TRIP ? c.trip_ch : 0u;
        if (!node_srv_bsec_allows(conn, c.op, opa)) {
            return RCNODE_ATT_BOND;
        }
        /* The panel's KEEPALIVE, STOP, ARM and SAFE to `srv` at once:
         * none waits behind the node task's queue.  An ARM and an ACCEPT
         * carry the central's address to the node's card. */
        struct ble_gap_conn_desc desc;
        const bool known = node_srv_frame_wants_addr(c.op)
                           && ble_gap_conn_find(conn, &desc) == 0;
        /* The bond as the node's own link state has it, judged on this
         * write's link: an ARM, an ACCEPT and a grant of a bond may skip the
         * card in APP MODE. */
        const bool bonded = node_srv_frame_wants_bond(c.op)
                            && node_srv_bsec_bonded(conn);
        if (node_srv_ble_control(&c, known ? desc.peer_id_addr.val : NULL,
                                 bonded)) {
            return 0;
        }
#endif
        node_control_post(&c);
        return 0;
    }
    return BLE_ATT_ERR_UNLIKELY;
}

/** @brief The node service. */
static const struct ble_gatt_svc_def s_svcs[] = {
    {
        .type = BLE_GATT_SVC_TYPE_PRIMARY,
        .uuid = &s_uuid_svc.u,
        .characteristics = (struct ble_gatt_chr_def[]) {
            {
                .uuid       = &s_uuid_stream.u,
                .access_cb  = chr_access,
                .arg        = (void *)(uintptr_t)RCNODE_ID_STREAM,
                .flags      = BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &s_h_stream,
            },
            {
                .uuid       = &s_uuid_status.u,
                .access_cb  = chr_access,
                .arg        = (void *)(uintptr_t)RCNODE_ID_STATUS,
                .flags      = BLE_GATT_CHR_F_READ | BLE_GATT_CHR_F_NOTIFY,
                .val_handle = &s_h_status,
            },
            {
                .uuid      = &s_uuid_control.u,
                .access_cb = chr_access,
                .arg       = (void *)(uintptr_t)RCNODE_ID_CONTROL,
                .flags     = BLE_GATT_CHR_F_WRITE | BLE_GATT_CHR_F_WRITE_NO_RSP,
            },
            {
                .uuid      = &s_uuid_info.u,
                .access_cb = chr_access,
                .arg       = (void *)(uintptr_t)RCNODE_ID_INFO,
                .flags     = BLE_GATT_CHR_F_READ,
            },
            { 0 },
        },
    },
    { 0 },
};

/**
 * @brief A NimBLE 128-bit UUID (universally unique identifier) from an
 *        RCNODE_ID_*.
 *
 * @param u Receives the UUID.
 * @param id The id.
 */
static void make_uuid(ble_uuid128_t *u, uint16_t id)
{
    u->u.type = BLE_UUID_TYPE_128;
    rcnode_uuid(id, u->value);
}

/**
 * @brief The node's name: its own when one is set, else rcnode_name()'s.
 * @param out Receives it.
 */
static void own_name(char out[RCNODE_NAME_MAX])
{
    nst_vals_t v;
    node_set_vals(&v);
    if (v.name[0] != '\0') {
        memcpy(out, v.name, RCNODE_UNAME_MAX + 1u);
    } else {
        (void)rcnode_name(s_role, nc_ble_addr(), out);
    }
}

/**
 * @brief The advertising (nc_ble_proto_t's adv): rcnode's data and scan
 *        response at 100ms, none once node_ble_stop() ran or while SETUP
 *        holds it off.
 * @param out the set-up
 * @return false when the node does not advertise now
 */
static bool adv_fill(nc_ble_adv_t *out)
{
    if (atomic_load(&s_stopping) || atomic_load(&s_adv_held)) {
        return false;
    }
    nst_vals_t v;
    node_set_vals(&v);
    out->ad_len = (uint8_t)rcnode_adv_build(s_role, nc_ble_addr(), out->ad,
                                            sizeof out->ad);
    out->rsp_len = (uint8_t)rcnode_rsp_build_named(s_role, nc_ble_addr(),
                                                   v.name, out->rsp,
                                                   sizeof out->rsp);
    out->itvl_ms = ADV_ITVL_MS;
    return true;
}

/** @brief The address is known (nc_ble_proto_t's sync): the name. */
static void on_sync(void)
{
    const uint8_t *a = nc_ble_addr();
    own_name(s_name);
    nc_ble_set_name(s_name);
    ESP_LOGI(NODE_TAG, "ble: %s at %02X:%02X:%02X:%02X:%02X:%02X", s_name,
             a[5], a[4], a[3], a[2], a[1], a[0]);
}

/**
 * @brief The link ended (nc_ble_proto_t's disconnected): STREAM off at
 *        once; the link's CONFIG requests, the panel's LENGTH and the
 *        angle role's link state end in the `node` task, behind the
 *        writes the link sent and before the next link's
 *        (node_link_end_post(), node_linkgen_end_due()), so no write of
 *        an ended link applies after its end.
 * @param reason unused
 */
static void on_disconnect(int reason)
{
    (void)reason;
    atomic_store(&s_stream_sub, false);
#if CONFIG_RCNODE_ROLE_SERVO
    node_srv_bsec_link_end();
#endif
    node_link_end_post();
}

/**
 * @brief A subscription (nc_ble_proto_t's subscribe): STREAM's is the
 *        node's, the others the update's.
 * @param conn unused
 * @param attr the value handle
 * @param on   notify on
 * @return true for STREAM
 */
static bool on_subscribe(uint16_t conn, uint16_t attr, bool on)
{
    (void)conn;
    if (attr != s_h_stream) {
        return false;
    }
    atomic_store(&s_stream_sub, on);
    return true;
}

/** @brief The node service on the node core's peripheral. */
static const nc_ble_proto_t k_proto = {
    .svcs = s_svcs,
    .sync = on_sync,
    .adv = adv_fill,
#if CONFIG_RCNODE_ROLE_SERVO
    .connected = node_srv_bsec_connected,
#else
    .connected = NULL,
#endif
    .disconnected = on_disconnect,
    .subscribe = on_subscribe,
#if CONFIG_RCNODE_ROLE_SERVO
    .security = node_srv_bsec_gap,
    .tell_second = true,
#endif
};

/**
 * @brief `ble_tx`: notifies each queued STREAM packet.
 *
 * @param arg Unused.
 */
static void tx_task(void *arg)
{
    (void)arg;
    tx_item_t it;
    for (;;) {
        if (xQueueReceive(s_txq, &it, portMAX_DELAY) != pdTRUE) {
            continue;
        }
        const uint16_t conn = nc_ble_conn();
        if (conn == NC_BLE_CONN_NONE || !atomic_load(&s_stream_sub)) {
            continue;
        }
        /* A notification past the MTU is cut by the stack without an
         * error: one that does not fit is dropped and counted. */
        if (!rcnode_fits_mtu(ble_att_mtu(conn), it.n)) {
            atomic_fetch_add(&s_dropped, 1u);
            continue;
        }
        if (!nc_ble_notify(s_h_stream, it.b, it.n)) {
            atomic_fetch_add(&s_dropped, 1u);
        }
    }
}

/**
 * @brief The BOOT key, the update's confirming key: a hold of 1,000ms
 *        accepts (protocols/bleota).  A pull-up holds NODE_PIN_BOOT high;
 *        the key pulls it low.
 * @return true while it is pressed
 */
#if !CONFIG_RCNODE_ROLE_SERVO
static bool update_key(void)
{
    return gpio_get_level(NODE_PIN_BOOT) == 0;
}
#endif

void node_ble_start(uint8_t role)
{
    s_role = role;
    make_uuid(&s_uuid_svc, RCNODE_ID_SERVICE);
    make_uuid(&s_uuid_stream, RCNODE_ID_STREAM);
    make_uuid(&s_uuid_status, RCNODE_ID_STATUS);
    make_uuid(&s_uuid_control, RCNODE_ID_CONTROL);
    make_uuid(&s_uuid_info, RCNODE_ID_INFO);
    s_txq = xQueueCreate(TX_QUEUE_LEN, sizeof(tx_item_t));

    if (s_txq == NULL || !nc_ble_start(&k_proto)) {
        ESP_LOGE(NODE_TAG, "ble: start failed");
        return;
    }
#if CONFIG_RCNODE_ROLE_SERVO
    node_srv_bsec_start();
#endif
    const gpio_config_t key = {
        .pin_bit_mask = 1ull << NODE_PIN_BOOT,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    (void)gpio_config(&key);
#if !CONFIG_RCNODE_ROLE_SERVO
    (void)devota_start(NODE_IMAGE_KIND, BLEOTA_CONFIRM_HOLD, update_key);
#endif
    xTaskCreate(tx_task, "ble_tx", 3072, NULL, 6, NULL);
    nc_ble_run();
}

void node_ble_stream(const uint8_t *b, size_t n)
{
    if (s_txq == NULL || n > TX_ITEM_MAX || !atomic_load(&s_stream_sub)) {
        return;
    }
    tx_item_t it;
    it.n = (uint8_t)n;
    memcpy(it.b, b, n);
    if (xQueueSend(s_txq, &it, 0) != pdTRUE) {
        atomic_fetch_add(&s_dropped, 1u);
    }
}

uint8_t node_ble_stream_seq(void)
{
    return (uint8_t)atomic_fetch_add(&s_stream_seq, 1u);
}

void node_ble_status(rcnode_status_t *s)
{
    s->hdr.seq    = s_status_seq;
    s_status_seq  = (uint8_t)(s_status_seq + 1u);
    s->hdr.t_node = (uint32_t)node_us();
    uint8_t b[RCNODE_STATUS_LEN];
    (void)rcnode_enc_status(s, b, sizeof b);
    taskENTER_CRITICAL(&s_status_mux);
    memcpy(s_status, b, sizeof b);
    taskEXIT_CRITICAL(&s_status_mux);
    if (nc_ble_conn() != NC_BLE_CONN_NONE) {
        ble_gatts_chr_updated(s_h_status);
    }
    node_ble_stream(b, sizeof b);
}

bool node_ble_linked(void)
{
    return nc_ble_conn() != NC_BLE_CONN_NONE;
}

bool node_ble_advertising(void)
{
    return ble_gap_adv_active() != 0;
}

bool node_ble_subscribed(void)
{
    return atomic_load(&s_stream_sub);
}

uint16_t node_ble_dropped(void)
{
    return (uint16_t)atomic_load(&s_dropped);
}

bool node_ble_rssi(int8_t *dbm)
{
    return nc_ble_rssi(dbm);
}

const char *node_ble_name(void)
{
    return s_name;
}

const uint8_t *node_ble_addr(void)
{
    return nc_ble_addr();
}

void node_ble_hold_adv(bool on)
{
    atomic_store(&s_adv_held, on);
    if (on) {
        nc_ble_adv_stop();
        ESP_LOGI(NODE_TAG, "ble: advertising held off for SETUP");
    } else {
        nc_ble_advertise();
    }
}

void node_ble_rename(void)
{
    char name[RCNODE_NAME_MAX];
    own_name(name);
    memcpy(s_name, name, sizeof s_name);
    nc_ble_set_name(s_name);
    ESP_LOGI(NODE_TAG, "ble: named %s", s_name);
    if (nc_ble_conn() == NC_BLE_CONN_NONE && !atomic_load(&s_adv_held)) {
        nc_ble_adv_stop();
        nc_ble_advertise();
    }
}

void node_ble_drop(void)
{
    nc_ble_terminate();
}

void node_ble_stop(void)
{
    atomic_store(&s_stopping, true);
    nc_ble_adv_stop();
    nc_ble_terminate();
}
