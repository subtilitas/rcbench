/**
 * @file
 * @brief The node core's Bluetooth LE (Low Energy) peripheral
 *        (firmware/nodecore/ble/nc_ble.c) on a stand-in of NimBLE: when it
 *        advertises, and a start NimBLE refuses, made again every 1000ms until
 *        one succeeds, the device holds it off or a link stands.
 *
 * Cases:
 * - a_start_that_is_refused_is_made_again_every_second
 * - the_data_refused_counts_as_a_refused_start
 * - no_start_is_made_again_while_it_is_held_off_or_a_link_stands
 * - a_start_that_succeeds_leaves_nothing_to_run
 * - a_stack_that_did_not_start_has_no_timer_to_set
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "devota.h"
#include "host/util/util.h"
#include "nc_ble.h"
#include "nc_link.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "services/gap/ble_svc_gap.h"
#include "services/gatt/ble_svc_gatt.h"

struct ble_hs_cfg ble_hs_cfg;

/** @brief What the stand-in was asked and what it answers. */
static struct {
    int      start_rc;   /* ble_gap_adv_start()'s answer                   */
    int      data_rc;    /* ble_gap_adv_set_data()'s                       */
    bool     active;     /* advertising runs                               */
    int      port_rc;    /* nimble_port_init()'s                           */
    unsigned starts;     /* starts asked                                   */
    unsigned blind;      /* a callout reset before its init                */
    struct ble_npl_callout *c[2];
    unsigned c_n;
    int    (*cb)(struct ble_gap_event *ev, void *arg);
} g;
/** @brief The device holds the advertising off. */
static bool g_held;

int ble_gap_adv_active(void) { return g.active; }
int ble_gap_adv_set_data(const uint8_t *b, int n) { (void)b; (void)n; return g.data_rc; }
int ble_gap_adv_rsp_set_data(const uint8_t *b, int n) { (void)b; (void)n; return 0; }
int ble_gap_wl_set(const ble_addr_t *a, uint8_t n) { (void)a; (void)n; return 0; }
int ble_gap_adv_start(uint8_t own, const ble_addr_t *direct, int32_t ms,
                      const struct ble_gap_adv_params *p,
                      int (*cb)(struct ble_gap_event *ev, void *arg), void *arg)
{
    (void)own; (void)direct; (void)ms; (void)p; (void)arg;
    ++g.starts;
    g.cb = cb;
    g.active = g.start_rc == 0;
    return g.start_rc;
}
int ble_gap_adv_stop(void) { g.active = false; return 0; }
int ble_gap_terminate(uint16_t c, uint8_t r) { (void)c; (void)r; return 0; }
int ble_gap_conn_find(uint16_t c, struct ble_gap_conn_desc *o) { (void)c; (void)o; return 1; }
int ble_gap_conn_rssi(uint16_t c, int8_t *o) { (void)c; *o = -50; return 0; }
int ble_hs_id_infer_auto(int privacy, uint8_t *out) { (void)privacy; *out = 0; return 0; }
int ble_hs_id_copy_addr(uint8_t t, uint8_t *out, int *nrpa)
{
    (void)t; (void)nrpa;
    memset(out, 0x11, 6);
    return 0;
}
int ble_hs_util_ensure_addr(int prefer_random) { (void)prefer_random; return 0; }
struct os_mbuf *ble_hs_mbuf_from_flat(const void *b, uint16_t n) { (void)b; (void)n; return NULL; }
int ble_gatts_notify_custom(uint16_t c, uint16_t a, struct os_mbuf *om) { (void)c; (void)a; (void)om; return 0; }
int ble_gatts_count_cfg(const struct ble_gatt_svc_def *s) { (void)s; return 0; }
int ble_gatts_add_svcs(const struct ble_gatt_svc_def *s) { (void)s; return 0; }
void ble_npl_callout_init(struct ble_npl_callout *c, struct ble_npl_eventq *q,
                          void (*fn)(struct ble_npl_event *ev), void *arg)
{
    (void)q; (void)arg;
    c->fn = fn;
    c->ticks = 0u;
    if (g.c_n < 2u) {
        g.c[g.c_n++] = c;
    }
}
int ble_npl_callout_reset(struct ble_npl_callout *c, uint32_t ticks)
{
    g.blind += c->fn == NULL;
    c->ticks = ticks;
    return 0;
}
uint32_t ble_npl_time_ms_to_ticks32(uint32_t ms) { return ms; }
esp_err_t nimble_port_init(void) { return g.port_rc; }
void nimble_port_run(void) { }
struct ble_npl_eventq *nimble_port_get_dflt_eventq(void) { return NULL; }
const char *esp_err_to_name(esp_err_t e) { (void)e; return ""; }
void nimble_port_freertos_init(void (*fn)(void *arg)) { (void)fn; }
void nimble_port_freertos_deinit(void) { }
void ble_svc_gap_init(void) { }
void ble_svc_gatt_init(void) { }
int ble_svc_gap_device_name_set(const char *name) { (void)name; return 0; }
void devota_connected(uint16_t conn) { (void)conn; }
void devota_disconnected(void) { }
void devota_subscribe(uint16_t attr, bool notify) { (void)attr; (void)notify; }

/** @brief The device's advertising. */
static bool adv(nc_ble_adv_t *out)
{
    out->itvl_ms = 100u;
    return !g_held;
}

static const nc_ble_proto_t k_proto = { .adv = adv };

/** @brief @p ms pass, a millisecond at a time: a callout that is due runs. */
static void pass(unsigned ms)
{
    while (ms-- > 0u) {
        for (unsigned i = 0u; i < g.c_n; ++i) {
            if (g.c[i]->ticks > 0u && --g.c[i]->ticks == 0u) {
                g.c[i]->fn(NULL);
            }
        }
    }
}

/** @brief The device started; NimBLE's next starts answer @p rc. */
static void start(int rc)
{
    memset(&g, 0, sizeof g);
    g_held = false;
    CHECK(nc_ble_start(&k_proto));
    g.start_rc = rc;
    ble_hs_cfg.sync_cb();
}

/** @brief A connection's event; @p on as it stands, else as it ends. */
static void link(bool on)
{
    struct ble_gap_event e;
    memset(&e, 0, sizeof e);
    e.type = on ? BLE_GAP_EVENT_CONNECT : BLE_GAP_EVENT_DISCONNECT;
    e.connect.conn_handle = 1u;
    e.disconnect.conn.conn_handle = 1u;
    g.active = false;
    (void)g.cb(&e, NULL);
}

/* Nothing calls for the advertising once a start failed: without the timer the
 * device stays invisible. */
TEST_CASE(a_start_that_is_refused_is_made_again_every_second)
{
    start(BLE_HS_ENOMEM);
    CHECK_EQ(g.starts, 1u);
    pass(NC_BLE_ADV_AGAIN_MS - 1u);
    CHECK_EQ(g.starts, 1u);
    pass(1u);
    CHECK_EQ(g.starts, 2u);
    CHECK(!g.active);
    g.start_rc = 0;
    pass(NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 3u);
    CHECK(g.active);
    pass(10u * NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 3u);
}

TEST_CASE(the_data_refused_counts_as_a_refused_start)
{
    memset(&g, 0, sizeof g);
    CHECK(nc_ble_start(&k_proto));
    g.data_rc = BLE_HS_ENOMEM;
    nc_ble_advertise();
    CHECK_EQ(g.starts, 0u);
    g.data_rc = 0;
    pass(NC_BLE_ADV_AGAIN_MS);
    CHECK(g.active);
}

TEST_CASE(no_start_is_made_again_while_it_is_held_off_or_a_link_stands)
{
    /* SETUP holds it off, or the device stops: nothing starts it. */
    start(BLE_HS_ENOMEM);
    g.start_rc = 0;
    g_held = true;
    nc_ble_adv_stop();
    pass(3u * NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 1u);
    /* A central connects while a start is owed: the link stands alone. */
    start(BLE_HS_ENOMEM);
    link(true);
    CHECK_EQ(nc_ble_conn(), 1u);
    g.start_rc = 0;
    pass(3u * NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 1u);
    CHECK(!g.active);
    /* It ends: the device is seen again, also when that start fails. */
    g.start_rc = BLE_HS_ENOMEM;
    link(false);
    CHECK_EQ(g.starts, 2u);
    g.start_rc = 0;
    pass(NC_BLE_ADV_AGAIN_MS);
    CHECK(g.active);
}

TEST_CASE(a_start_that_succeeds_leaves_nothing_to_run)
{
    start(0);
    CHECK(g.active);
    pass(3u * NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 1u);
    /* NimBLE says it runs already: no failure. */
    start(BLE_HS_EALREADY);
    pass(3u * NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 1u);
}

/* The first case to run: nothing has set the timers up. */
TEST_CASE(a_stack_that_did_not_start_has_no_timer_to_set)
{
    memset(&g, 0, sizeof g);
    g.port_rc = 1;
    CHECK(!nc_ble_start(&k_proto));
    g.start_rc = BLE_HS_ENOMEM;
    nc_ble_advertise();
    CHECK_EQ(g.starts, 1u);
    CHECK_EQ(g.blind, 0u);
}

int main(void)
{
    RUN(a_stack_that_did_not_start_has_no_timer_to_set);
    RUN(a_start_that_is_refused_is_made_again_every_second);
    RUN(the_data_refused_counts_as_a_refused_start);
    RUN(no_start_is_made_again_while_it_is_held_off_or_a_link_stands);
    RUN(a_start_that_succeeds_leaves_nothing_to_run);
    return test_summary("nc_ble");
}
