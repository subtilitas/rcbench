/**
 * @file
 * @brief The node core's Bluetooth LE peripheral (nc_ble.h): the skeleton
 *        node_ble.c and dial_ble.c each carried.
 *
 * SPDX-License-Identifier: MIT
 */
#include "nc_ble.h"

#include "nc_link.h"

#include <stdatomic.h>
#include <string.h>

#include "devota.h"
#include "esp_log.h"
#include "host/util/util.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

/** @brief The log's tag. */
static const char *TAG = "ble";
/** @brief The protocol. */
static const nc_ble_proto_t *s_p;
/** @brief The connection, NC_BLE_CONN_NONE without one. */
static atomic_uint_least16_t s_conn = NC_BLE_CONN_NONE;
/** @brief The address type in use. */
static uint8_t s_own_type;
/** @brief The address, least significant byte first. */
static uint8_t s_addr[6];

static int gap_event(struct ble_gap_event *ev, void *arg);

/** @brief A second central on its way out, NC_BLE_CONN_NONE none; host task
 *         only, as the callout. */
static uint16_t s_second = NC_BLE_CONN_NONE;
static struct ble_npl_callout s_second_again; /**< its end once more */

/** @brief End the second central's connection, and look again in
 *         NC_LINK_AGAIN_MS while it stands.  @param ev Unused. */
static void second_end(struct ble_npl_event *ev)
{
    (void)ev;
    if (s_second == NC_BLE_CONN_NONE) {
        return;
    }
    const int rc = ble_gap_terminate(s_second, NC_LINK_TAKEN);
    if (rc == BLE_HS_ENOTCONN) {
        s_second = NC_BLE_CONN_NONE;
        return;
    }
    if (rc != 0 && rc != BLE_HS_EALREADY) {
        ESP_LOGW(TAG, "the second central's end was refused, rc %d: again", rc);
    }
    (void)ble_npl_callout_reset(&s_second_again,
                                ble_npl_time_ms_to_ticks32(NC_LINK_AGAIN_MS));
}

/** @brief Starts one call makes at most, while the answer changes under it. */
#define ADV_ASKS 4u

static struct ble_npl_callout s_adv_again; /**< the advertising once more */
static atomic_bool s_callouts; /**< both callouts stand: nc_ble_start() */
static atomic_int  s_adv_rc;   /**< the last start's result, logged once */

/** @brief The advertising again after a start that failed: by the rules of any
 *         other start, so not while it is held off or a link stands.
 *         @param ev Unused. */
static void adv_again(struct ble_npl_event *ev)
{
    (void)ev;
    nc_ble_advertise();
}

/** @brief The advertising again in NC_BLE_ADV_AGAIN_MS. */
static void adv_later(void)
{
    if (atomic_load(&s_callouts)) {
        (void)ble_npl_callout_reset(
            &s_adv_again, ble_npl_time_ms_to_ticks32(NC_BLE_ADV_AGAIN_MS));
    }
}

/**
 * @brief The result of an advertising start: a failure is tried again in
 *        NC_BLE_ADV_AGAIN_MS, since no event follows it.
 * @param rc NimBLE's result
 */
static void adv_result(int rc)
{
    const int was = atomic_exchange(&s_adv_rc, rc);
    if (rc == 0 || rc == BLE_HS_EALREADY) {
        if (was != 0 && was != BLE_HS_EALREADY) {
            ESP_LOGI(TAG, "advertising started after rc %d", was);
        }
        return;
    }
    if (rc != was) {
        ESP_LOGE(TAG, "advertising did not start, rc %d: again every %ums", rc,
                 NC_BLE_ADV_AGAIN_MS);
    }
    adv_later();
}

/**
 * @brief The advertising to run now.
 * @param a Receives the protocol's set-up; the interval is the slow one while
 *          a link stands.
 * @return false when none may run: held off, stopping, or a link stands and
 *         the protocol tells no second central
 */
static bool adv_now(nc_ble_adv_t *a)
{
    const bool taken = atomic_load(&s_conn) != NC_BLE_CONN_NONE;
    memset(a, 0, sizeof *a);
    if (s_p == NULL || (taken && !s_p->tell_second) || !s_p->adv(a)) {
        return false;
    }
    if (taken) {
        a->itvl_ms = NC_BLE_ADV_TAKEN_MS;
    }
    return true;
}

/**
 * @brief Whether two set-ups are the same on air.
 * @param a The one.
 * @param b The other.
 * @return true when the bytes, the interval and who may connect are the same
 */
static bool adv_same(const nc_ble_adv_t *a, const nc_ble_adv_t *b)
{
    return a->ad_len == b->ad_len && memcmp(a->ad, b->ad, a->ad_len) == 0
           && a->rsp_len == b->rsp_len
           && memcmp(a->rsp, b->rsp, a->rsp_len) == 0
           && a->itvl_ms == b->itvl_ms && a->accept_only == b->accept_only
           && (!a->accept_only
               || (a->accept.type == b->accept.type
                   && memcmp(a->accept.val, b->accept.val,
                             sizeof a->accept.val) == 0));
}

/**
 * @brief Hand NimBLE a set-up and start it.
 * @param a The set-up.
 * @return NimBLE's result, 0 when it runs
 */
static int adv_start(const nc_ble_adv_t *a)
{
    struct ble_gap_adv_params p;
    memset(&p, 0, sizeof p);
    p.conn_mode = BLE_GAP_CONN_MODE_UND;
    p.disc_mode = BLE_GAP_DISC_MODE_GEN;
    p.itvl_min = BLE_GAP_ADV_ITVL_MS(a->itvl_ms);
    p.itvl_max = p.itvl_min;
    /* Accept list only: only that central connects; a scan still lists
     * the device. */
    p.filter_policy = a->accept_only ? BLE_HCI_ADV_FILT_CONN
                                     : BLE_HCI_ADV_FILT_NONE;
    if (a->accept_only && ble_gap_wl_set(&a->accept, 1) != 0) {
        ESP_LOGW(TAG, "the accept list did not take the central");
    }
    int rc = ble_gap_adv_set_data(a->ad, (int)a->ad_len);
    if (rc == 0) {
        rc = ble_gap_adv_rsp_set_data(a->rsp, (int)a->rsp_len);
    }
    if (rc == 0) {
        rc = ble_gap_adv_start(s_own_type, NULL, BLE_HS_FOREVER, &p,
                               gap_event, NULL);
    }
    return rc;
}

void nc_ble_advertise(void)
{
    /* The host task starts it as well as the device's own: a hold-off, a stop,
     * a new name or bond that another task sets between the question and the
     * start finds nothing to stop yet.  So the question comes again once it
     * runs; an answer that changed stops it, and it starts by the new one. */
    for (unsigned k = 0u; k < ADV_ASKS; ++k) {
        nc_ble_adv_t a;
        nc_ble_adv_t again;
        if (ble_gap_adv_active() || !adv_now(&a)) {
            return;
        }
        const int rc = adv_start(&a);
        adv_result(rc);
        if (rc != 0 && rc != BLE_HS_EALREADY) {
            return;                 /* made again by the timer */
        }
        if (adv_now(&again) && adv_same(&a, &again)) {
            return;
        }
        nc_ble_adv_stop();
    }
    adv_later();                    /* off meanwhile: asked again then */
}

/** @brief A security event's connection.
 *  @param ev _ENC_CHANGE, _PASSKEY_ACTION or _REPEAT_PAIRING.
 *  @return its handle */
static uint16_t sec_conn(const struct ble_gap_event *ev)
{
    return ev->type == BLE_GAP_EVENT_ENC_CHANGE ? ev->enc_change.conn_handle
           : ev->type == BLE_GAP_EVENT_PASSKEY_ACTION ? ev->passkey.conn_handle
                                                      : ev->repeat_pairing.conn_handle;
}

/**
 * @brief GAP events, in the host task.
 * @param ev  the event
 * @param arg unused
 * @return 0, or the security hook's value for its events
 */
static int gap_event(struct ble_gap_event *ev, void *arg)
{
    (void)arg;
    switch (ev->type) {
    case BLE_GAP_EVENT_CONNECT:
        if (ev->connect.status == 0
            && !nc_link_takes((uint16_t)atomic_load(&s_conn), ev->connect.conn_handle)) {
            /* The first central keeps the link; this one is told why. */
            ESP_LOGW(TAG, "a second central, handle %u: turned away, the link is taken",
                     (unsigned)ev->connect.conn_handle);
            s_second = ev->connect.conn_handle;
            second_end(NULL);
        } else if (ev->connect.status == 0) {
            atomic_store(&s_conn, ev->connect.conn_handle);
            ESP_LOGI(TAG, "connected, handle %u",
                     (unsigned)ev->connect.conn_handle);
            if (s_p->connected != NULL) {
                s_p->connected(ev->connect.conn_handle);
            }
            devota_connected(ev->connect.conn_handle);
            nc_ble_advertise();     /* only where a second one is told */
        } else {
            nc_ble_advertise();
        }
        break;
    case BLE_GAP_EVENT_DISCONNECT:
        ESP_LOGI(TAG, "disconnected, reason 0x%03X",
                 (unsigned)ev->disconnect.reason);
        if (!nc_link_is((uint16_t)atomic_load(&s_conn),
                        ev->disconnect.conn.conn_handle)) {
            if (ev->disconnect.conn.conn_handle == s_second) {
                s_second = NC_BLE_CONN_NONE;
            }
            nc_ble_advertise();     /* the one turned away: the link stands */
            break;
        }
        nc_ble_adv_stop();          /* the slow one: the link is free */
        atomic_store(&s_conn, NC_BLE_CONN_NONE);
        if (s_p->disconnected != NULL) {
            s_p->disconnected(ev->disconnect.reason);
        }
        devota_disconnected();
        nc_ble_advertise();
        break;
    case BLE_GAP_EVENT_ADV_COMPLETE:
        nc_ble_advertise();
        break;
    case BLE_GAP_EVENT_SUBSCRIBE: {
        const bool on = ev->subscribe.cur_notify != 0u;
        if (!nc_link_is((uint16_t)atomic_load(&s_conn), ev->subscribe.conn_handle)) {
            break;                  /* another central's */
        }
        if (s_p->subscribe == NULL
            || !s_p->subscribe(ev->subscribe.conn_handle,
                               ev->subscribe.attr_handle, on)) {
            devota_subscribe(ev->subscribe.attr_handle, on);
        }
        break;
    }
    case BLE_GAP_EVENT_CONN_UPDATE: {
        struct ble_gap_conn_desc d;
        if (ble_gap_conn_find(ev->conn_update.conn_handle, &d) == 0) {
            ESP_LOGI(TAG, "interval %u x 1.25ms, latency %u, timeout %u x 10ms",
                     (unsigned)d.conn_itvl, (unsigned)d.conn_latency,
                     (unsigned)d.supervision_timeout);
        }
        break;
    }
    case BLE_GAP_EVENT_MTU:
        ESP_LOGI(TAG, "MTU %u", (unsigned)ev->mtu.value);
        break;
    case BLE_GAP_EVENT_ENC_CHANGE:
    case BLE_GAP_EVENT_PASSKEY_ACTION:
    case BLE_GAP_EVENT_REPEAT_PAIRING:
        if (!nc_link_is((uint16_t)atomic_load(&s_conn), sec_conn(ev))) {
            return BLE_GAP_REPEAT_PAIRING_IGNORE;   /* another central's */
        }
        return s_p->security != NULL ? s_p->security(ev) : 0;
    default:
        break;
    }
    return 0;
}

/** @brief The host and the controller are in sync: the address, the
 *         protocol's name, the advertising. */
static void on_sync(void)
{
    int rc = ble_hs_util_ensure_addr(0);
    if (rc == 0) {
        rc = ble_hs_id_infer_auto(0, &s_own_type);
    }
    if (rc == 0) {
        rc = ble_hs_id_copy_addr(s_own_type, s_addr, NULL);
    }
    if (rc != 0) {
        ESP_LOGE(TAG, "no address, rc %d", rc);
        return;
    }
    if (s_p->sync != NULL) {
        s_p->sync();
    }
    nc_ble_advertise();
}

/**
 * @brief The host reset itself; it syncs again by itself.
 * @param reason NimBLE's reason
 */
static void on_reset(int reason)
{
    ESP_LOGW(TAG, "host reset, reason %d", reason);
    s_second = NC_BLE_CONN_NONE;
}

/**
 * @brief NimBLE's host task.
 * @param arg unused
 */
static void host_task(void *arg)
{
    (void)arg;
    nimble_port_run();
    nimble_port_freertos_deinit();
}

bool nc_ble_start(const nc_ble_proto_t *p)
{
    s_p = p;
    const esp_err_t e = nimble_port_init();
    if (e != ESP_OK) {
        ESP_LOGE(TAG, "NimBLE did not start, %s", esp_err_to_name(e));
        return false;
    }
    ble_npl_callout_init(&s_second_again, nimble_port_get_dflt_eventq(),
                         second_end, NULL);
    ble_npl_callout_init(&s_adv_again, nimble_port_get_dflt_eventq(),
                         adv_again, NULL);
    atomic_store(&s_callouts, true);
    ble_hs_cfg.sync_cb = on_sync;
    ble_hs_cfg.reset_cb = on_reset;
    ble_svc_gap_init();
    ble_svc_gatt_init();
    int rc = ble_gatts_count_cfg(p->svcs);
    if (rc == 0) {
        rc = ble_gatts_add_svcs(p->svcs);
    }
    if (rc != 0) {
        ESP_LOGE(TAG, "the GATT service was refused, rc %d", rc);
        return false;
    }
    return true;
}

void nc_ble_run(void)
{
    nimble_port_freertos_init(host_task);
}

void nc_ble_adv_stop(void)
{
    (void)ble_gap_adv_stop();
}

void nc_ble_terminate(void)
{
    const uint16_t conn = (uint16_t)atomic_load(&s_conn);
    if (conn != NC_BLE_CONN_NONE) {
        (void)ble_gap_terminate(conn, BLE_ERR_REM_USER_CONN_TERM);
    }
}

uint16_t nc_ble_conn(void)
{
    return (uint16_t)atomic_load(&s_conn);
}

const uint8_t *nc_ble_addr(void)
{
    return s_addr;
}

uint8_t nc_ble_own_type(void)
{
    return s_own_type;
}

void nc_ble_set_name(const char *name)
{
    (void)ble_svc_gap_device_name_set(name);
}

bool nc_ble_notify(uint16_t attr, const uint8_t *b, size_t n)
{
    const uint16_t conn = (uint16_t)atomic_load(&s_conn);
    if (conn == NC_BLE_CONN_NONE) {
        return false;
    }
    struct os_mbuf *om = ble_hs_mbuf_from_flat(b, (uint16_t)n);
    return om != NULL && ble_gatts_notify_custom(conn, attr, om) == 0;
}

bool nc_ble_rssi(int8_t *dbm)
{
    const uint16_t conn = (uint16_t)atomic_load(&s_conn);
    return conn != NC_BLE_CONN_NONE && ble_gap_conn_rssi(conn, dbm) == 0;
}
