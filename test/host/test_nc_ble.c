/**
 * @file
 * @brief The node core's Bluetooth LE (Low Energy) peripheral
 *        (firmware/nodecore/ble/nc_ble.c) on a stand-in of NimBLE: when it
 *        advertises, a start NimBLE refuses, made again every 1000ms until one
 *        succeeds, the device holds it off or a link stands; and whose events
 *        reach the protocol: the link's, never a second central's.
 *
 * Cases:
 * - a_start_that_is_refused_is_made_again_every_second
 * - the_data_refused_counts_as_a_refused_start
 * - no_start_is_made_again_while_it_is_held_off_or_a_link_stands
 * - a_start_that_succeeds_leaves_nothing_to_run
 * - a_stack_that_did_not_start_has_no_timer_to_set
 * - a_hold_off_inside_the_start_is_not_missed
 * - a_hold_off_released_as_it_is_obeyed_leaves_the_advertising_on
 * - a_set_up_that_changes_inside_the_start_is_advertised_anew
 * - a_link_that_comes_inside_the_start_is_not_advertised_over
 * - a_second_central_is_turned_away_until_it_is_gone
 * - only_the_links_events_reach_the_protocol
 * - a_link_that_is_named_is_the_one_notified_and_ended
 * - the_advertising_is_the_one_the_protocol_fills
 * - a_start_nimble_refuses_is_said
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
    unsigned stops;      /* ble_gap_adv_stop()                             */
    unsigned starts;     /* starts asked                                   */
    int      end_rc;     /* ble_gap_terminate()'s                          */
    int      gatt_rc;    /* ble_gatts_count_cfg()'s                        */
    int      addr_rc;    /* ble_hs_util_ensure_addr()'s                    */
    int      wl_rc;      /* ble_gap_wl_set()'s                             */
    uint16_t ended;      /* the connection asked to end last               */
    uint8_t  reason;     /* and its reason                                 */
    unsigned ends;       /* how often                                      */
    uint16_t told;       /* the connection notified last                   */
    struct os_mbuf om;
    bool     no_mbuf;    /* no buffer left                                 */
    struct ble_gap_adv_params p;  /* the last start's                      */
    void   (*task)(void *arg);
    unsigned blind;      /* a callout reset before its init                */
    struct ble_npl_callout *c[2];
    unsigned c_n;
    int    (*cb)(struct ble_gap_event *ev, void *arg);
} g;
/** @brief The device holds the advertising off. */
static bool g_held;
/** @brief Another task's work inside the next start, or none. */
static void (*g_in_start)(void);
/** @brief And before the next stop takes effect. */
static void (*g_in_stop)(void);

int ble_gap_adv_active(void) { return g.active; }
int ble_gap_adv_set_data(const uint8_t *b, int n) { (void)b; (void)n; return g.data_rc; }
int ble_gap_adv_rsp_set_data(const uint8_t *b, int n) { (void)b; (void)n; return 0; }
int ble_gap_wl_set(const ble_addr_t *a, uint8_t n) { (void)a; (void)n; return g.wl_rc; }
int ble_gap_adv_start(uint8_t own, const ble_addr_t *direct, int32_t ms,
                      const struct ble_gap_adv_params *p,
                      int (*cb)(struct ble_gap_event *ev, void *arg), void *arg)
{
    (void)own; (void)direct; (void)ms; (void)arg;
    g.p = *p;
    ++g.starts;
    g.cb = cb;
    if (g_in_start != NULL) {
        void (*const f)(void) = g_in_start;
        g_in_start = NULL;
        f();
    }
    g.active = g.start_rc == 0;
    return g.start_rc;
}
int ble_gap_adv_stop(void)
{
    ++g.stops;
    if (g_in_stop != NULL) {
        void (*const f)(void) = g_in_stop;
        g_in_stop = NULL;
        f();
    }
    g.active = false;
    return 0;
}
int ble_gap_terminate(uint16_t c, uint8_t r)
{
    ++g.ends;
    g.ended = c;
    g.reason = r;
    return g.end_rc;
}
int ble_gap_conn_find(uint16_t c, struct ble_gap_conn_desc *o) { memset(o, 0, sizeof *o); return c != 1u; }
int ble_gap_conn_rssi(uint16_t c, int8_t *o) { (void)c; *o = -50; return 0; }
int ble_hs_id_infer_auto(int privacy, uint8_t *out) { (void)privacy; *out = 0; return 0; }
int ble_hs_id_copy_addr(uint8_t t, uint8_t *out, int *nrpa)
{
    (void)t; (void)nrpa;
    memset(out, 0x11, 6);
    return 0;
}
int ble_hs_util_ensure_addr(int prefer_random) { (void)prefer_random; return g.addr_rc; }
struct os_mbuf *ble_hs_mbuf_from_flat(const void *b, uint16_t n) { (void)b; g.om.n = n; return g.no_mbuf ? NULL : &g.om; }
int ble_gatts_notify_custom(uint16_t c, uint16_t a, struct os_mbuf *om) { (void)a; (void)om; g.told = c; return 0; }
int ble_gatts_count_cfg(const struct ble_gatt_svc_def *s) { (void)s; return g.gatt_rc; }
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
void nimble_port_freertos_init(void (*fn)(void *arg)) { g.task = fn; }
void nimble_port_freertos_deinit(void) { }
void ble_svc_gap_init(void) { }
void ble_svc_gatt_init(void) { }
int ble_svc_gap_device_name_set(const char *name) { (void)name; return 0; }

/** @brief What the protocol and the update were told. */
static struct {
    uint16_t conn;         /* connected() with                             */
    unsigned conns;
    int      why;          /* disconnected() with                          */
    unsigned gone;         /* devota_disconnected()                        */
    uint16_t sub, ota;     /* the attribute subscribed, by taker           */
    unsigned sec;          /* security events                              */
    unsigned syncs;
} h;
void devota_connected(uint16_t conn) { (void)conn; }
void devota_disconnected(void) { ++h.gone; }
void devota_subscribe(uint16_t attr, bool notify) { (void)notify; h.ota = attr; }

/** @brief The device's advertising. */
static bool adv(nc_ble_adv_t *out)
{
    out->itvl_ms = 100u;
    return !g_held;
}

static const nc_ble_proto_t k_proto = { .adv = adv };

/** @brief node_ble_hold_adv(true) of the node task. */
static void hold(void)
{
    g_held = true;
    nc_ble_adv_stop();
}
/** @brief And its false. */
static void let_go(void)
{
    g_held = false;
    nc_ble_advertise();
}

/** @brief The bound central's last address byte, adv_bound()'s. */
static uint8_t g_bound;
/** @brief Each question is answered with another central. */
static bool g_restless;
/** @brief The Dial's advertising: to the bound central alone. */
static bool adv_bound(nc_ble_adv_t *out)
{
    out->ad_len = out->rsp_len = 1u;
    out->itvl_ms = 500u;
    out->accept_only = g_bound != 0u;
    out->accept.val[0] = g_bound;
    g_bound = (uint8_t)(g_bound + (g_restless ? 1u : 0u));
    return true;
}
static const nc_ble_proto_t k_bound = { .adv = adv_bound };
/** @brief dial_ble_forget() of another task. */
static void forget(void)
{
    g_bound = 0u;
    nc_ble_adv_stop();
}

static void on_sync(void) { ++h.syncs; }
static void on_conn(uint16_t conn) { h.conn = conn; ++h.conns; }
static void on_gone(int reason) { h.why = reason; }
/** @brief The protocol's characteristic is 7, any other the update's. */
static bool on_sub(uint16_t conn, uint16_t attr, bool on)
{
    (void)conn; (void)on;
    if (attr != 7u) {
        return false;
    }
    h.sub = attr;
    return true;
}
static int on_sec(struct ble_gap_event *ev) { (void)ev; ++h.sec; return 1; }

/** @brief A protocol with every hook, which tells a second central. */
static bool adv_full(nc_ble_adv_t *out)
{
    out->itvl_ms = 100u;
    out->accept_only = true;
    return true;
}
static const nc_ble_proto_t k_full = {
    .sync = on_sync, .adv = adv_full, .connected = on_conn,
    .disconnected = on_gone, .subscribe = on_sub, .security = on_sec,
    .tell_second = true,
};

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

/** @brief The link of connection 1, while a start runs. */
static void link_comes(void) { link(true); }

/** @brief The hold-off set, its stop already made; it is released inside the
 *         next stop, the host task's. */
static void hold_then_let_go_in_the_stop(void)
{
    hold();
    g_in_stop = let_go;
}

/** @brief The full protocol, its link on connection 1. */
static void linked(void)
{
    struct ble_gap_event e;
    memset(&g, 0, sizeof g);
    memset(&h, 0, sizeof h);
    CHECK(nc_ble_start(&k_full));
    ble_hs_cfg.sync_cb();
    memset(&e, 0, sizeof e);
    e.type = BLE_GAP_EVENT_CONNECT;
    e.connect.conn_handle = 1u;
    g.active = false;
    (void)g.cb(&e, NULL);
}

/** @brief Connection @p conn ends.  @param conn Its handle. */
static void ends(uint16_t conn)
{
    struct ble_gap_event e;
    memset(&e, 0, sizeof e);
    e.type = BLE_GAP_EVENT_DISCONNECT;
    e.disconnect.reason = 0x213;
    e.disconnect.conn.conn_handle = conn;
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

/* The host task asks, is told yes, and the node task sets SETUP's hold-off and
 * stops an advertising that does not run yet. */
TEST_CASE(a_hold_off_inside_the_start_is_not_missed)
{
    start(BLE_HS_ENOMEM);                    /* the retry's start */
    g.start_rc = 0;
    g_in_start = hold;
    pass(NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 2u);
    CHECK(!g.active);
    pass(3u * NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 2u);
    let_go();
    CHECK(g.active);
    /* The start after a link's end. */
    link(true);
    g_in_start = hold;
    link(false);
    CHECK(!g.active);
    /* And the one after the host's sync. */
    start(0);
    g.active = false;
    g_in_start = hold;
    ble_hs_cfg.sync_cb();
    CHECK(!g.active);
}

/* Told no after the start, the host task stops it, while the node task lets go
 * and finds it running: the host task asks once more. */
TEST_CASE(a_hold_off_released_as_it_is_obeyed_leaves_the_advertising_on)
{
    start(0);
    g.active = false;
    g_in_start = hold_then_let_go_in_the_stop;
    nc_ble_advertise();
    CHECK(!g_held);
    CHECK(g.active);
}

/* The Dial forgets its panel inside the start: the accept list of the old one
 * does not stay on air. */
TEST_CASE(a_set_up_that_changes_inside_the_start_is_advertised_anew)
{
    memset(&g, 0, sizeof g);
    g_restless = false;
    g_bound = 9u;
    CHECK(nc_ble_start(&k_bound));
    g_in_start = forget;
    nc_ble_advertise();
    CHECK(g.active);
    CHECK_EQ(g.starts, 2u);
    CHECK_EQ(g.p.filter_policy, BLE_HCI_ADV_FILT_NONE);
    /* One that never settles ends the call, and the timer asks again. */
    g.active = false;
    g.starts = 0u;
    g_restless = true;
    g_bound = 1u;
    nc_ble_advertise();
    CHECK_EQ(g.starts, 4u);
    CHECK(!g.active);
    g_restless = false;
    pass(NC_BLE_ADV_AGAIN_MS);
    CHECK_EQ(g.starts, 5u);
    CHECK(g.active);
}

TEST_CASE(a_link_that_comes_inside_the_start_is_not_advertised_over)
{
    start(0);
    g.active = false;
    g_in_start = link_comes;
    nc_ble_advertise();
    CHECK_EQ(nc_ble_conn(), 1u);
    CHECK(!g.active);
    link(false);
    CHECK(g.active);
}

/* The controller may be busy: the end is asked again every 100ms until the
 * connection is gone, and the link stands meanwhile. */
TEST_CASE(a_second_central_is_turned_away_until_it_is_gone)
{
    struct ble_gap_event e;
    linked();
    CHECK_EQ(h.conn, 1u);
    CHECK(g.active);                         /* so a second one finds it */
    CHECK_EQ(g.p.itvl_min, NC_BLE_ADV_TAKEN_MS * 1000u / 625u);
    memset(&e, 0, sizeof e);
    e.type = BLE_GAP_EVENT_CONNECT;
    e.connect.conn_handle = 2u;
    g.active = false;
    g.end_rc = BLE_HS_ENOMEM;
    (void)g.cb(&e, NULL);
    CHECK_EQ(g.ended, 2u);
    CHECK_EQ(g.reason, NC_LINK_TAKEN);
    CHECK_EQ(g.ends, 1u);
    CHECK_EQ(h.conns, 1u);
    g.end_rc = 0;
    pass(NC_LINK_AGAIN_MS);
    CHECK_EQ(g.ends, 2u);
    ends(2u);
    CHECK_EQ(nc_ble_conn(), 1u);
    CHECK_EQ(h.gone, 0u);
    CHECK(g.active);
    pass(3u * NC_LINK_AGAIN_MS);
    CHECK_EQ(g.ends, 2u);
    /* Gone without an event: the stack no longer knows it. */
    (void)g.cb(&e, NULL);
    g.end_rc = BLE_HS_ENOTCONN;
    pass(NC_LINK_AGAIN_MS);
    CHECK_EQ(g.ends, 4u);
    pass(3u * NC_LINK_AGAIN_MS);
    CHECK_EQ(g.ends, 4u);
    ends(1u);
    CHECK_EQ(nc_ble_conn(), NC_BLE_CONN_NONE);
    CHECK_EQ(h.why, 0x213);
    CHECK_EQ(h.gone, 1u);
}

TEST_CASE(only_the_links_events_reach_the_protocol)
{
    struct ble_gap_event e;
    linked();
    memset(&e, 0, sizeof e);
    e.type = BLE_GAP_EVENT_SUBSCRIBE;
    e.subscribe.cur_notify = 1u;
    e.subscribe.attr_handle = 7u;
    e.subscribe.conn_handle = 2u;
    (void)g.cb(&e, NULL);
    CHECK_EQ(h.sub, 0u);
    e.subscribe.conn_handle = 1u;
    (void)g.cb(&e, NULL);
    CHECK_EQ(h.sub, 7u);
    CHECK_EQ(h.ota, 0u);
    e.subscribe.attr_handle = 9u;            /* not the protocol's: the update's */
    (void)g.cb(&e, NULL);
    CHECK_EQ(h.ota, 9u);
    static const uint8_t k_sec[3] = { BLE_GAP_EVENT_ENC_CHANGE,
                                      BLE_GAP_EVENT_PASSKEY_ACTION,
                                      BLE_GAP_EVENT_REPEAT_PAIRING };
    for (unsigned i = 0u; i < 3u; ++i) {
        memset(&e, 0, sizeof e);
        e.type = k_sec[i];
        e.enc_change.conn_handle = 2u;
        e.passkey.conn_handle = 2u;
        e.repeat_pairing.conn_handle = 2u;
        CHECK_EQ(g.cb(&e, NULL), BLE_GAP_REPEAT_PAIRING_IGNORE);
        CHECK_EQ(h.sec, i);
        e.enc_change.conn_handle = 1u;
        e.passkey.conn_handle = 1u;
        e.repeat_pairing.conn_handle = 1u;
        CHECK_EQ(g.cb(&e, NULL), 1);
        CHECK_EQ(h.sec, i + 1u);
    }
    /* Named in the log alone, and one nobody asked for. */
    static const uint8_t k_log[3] = { BLE_GAP_EVENT_CONN_UPDATE,
                                      BLE_GAP_EVENT_MTU, 200u };
    for (unsigned i = 0u; i < 3u; ++i) {
        memset(&e, 0, sizeof e);
        e.type = k_log[i];
        e.conn_update.conn_handle = 1u;
        CHECK_EQ(g.cb(&e, NULL), 0);
    }
    /* The advertising ended by itself: it runs again. */
    memset(&e, 0, sizeof e);
    e.type = BLE_GAP_EVENT_ADV_COMPLETE;
    g.active = false;
    (void)g.cb(&e, NULL);
    CHECK(g.active);
    ends(1u);
    /* A connect that fails is no link. */
    memset(&e, 0, sizeof e);
    e.type = BLE_GAP_EVENT_CONNECT;
    e.connect.status = 1;
    e.connect.conn_handle = 3u;
    g.active = false;
    (void)g.cb(&e, NULL);
    CHECK_EQ(nc_ble_conn(), NC_BLE_CONN_NONE);
    CHECK(g.active);
}

TEST_CASE(a_link_that_is_named_is_the_one_notified_and_ended)
{
    const uint8_t b[2] = { 1u, 2u };
    int8_t dbm = 0;
    linked();
    CHECK(nc_ble_notify(7u, b, sizeof b));
    CHECK_EQ(g.told, 1u);
    g.no_mbuf = true;
    CHECK(!nc_ble_notify(7u, b, sizeof b));
    CHECK(nc_ble_rssi(&dbm));
    CHECK_EQ(dbm, -50);
    nc_ble_terminate();
    CHECK_EQ(g.ended, 1u);
    CHECK_EQ(g.reason, BLE_ERR_REM_USER_CONN_TERM);
    ends(1u);
    /* No link: nothing to notify, to end or to measure. */
    const unsigned n = g.ends;
    g.no_mbuf = false;
    CHECK(!nc_ble_notify(7u, b, sizeof b));
    CHECK(!nc_ble_rssi(&dbm));
    nc_ble_terminate();
    CHECK_EQ(g.ends, n);
}

TEST_CASE(the_advertising_is_the_one_the_protocol_fills)
{
    linked();
    CHECK_EQ(h.syncs, 1u);
    CHECK_EQ(nc_ble_addr()[0], 0x11u);
    CHECK_EQ(nc_ble_own_type(), 0u);
    nc_ble_set_name("n");
    ends(1u);
    CHECK_EQ(g.p.filter_policy, BLE_HCI_ADV_FILT_CONN);
    CHECK_EQ(g.p.itvl_min, 160u);            /* 100ms in steps of 0.625ms */
    /* An accept list that is refused keeps the policy: nobody else connects. */
    g.active = false;
    g.wl_rc = 1;
    nc_ble_advertise();
    CHECK_EQ(g.p.filter_policy, BLE_HCI_ADV_FILT_CONN);
    start(0);
    CHECK_EQ(g.p.filter_policy, BLE_HCI_ADV_FILT_NONE);
}

TEST_CASE(a_start_nimble_refuses_is_said)
{
    memset(&g, 0, sizeof g);
    g.gatt_rc = 1;
    CHECK(!nc_ble_start(&k_proto));
    memset(&g, 0, sizeof g);
    CHECK(nc_ble_start(&k_proto));
    nc_ble_run();
    CHECK(g.task != NULL);
    g.task(NULL);
    /* No address: nothing is advertised; the next sync has one. */
    g.addr_rc = 1;
    ble_hs_cfg.sync_cb();
    CHECK_EQ(g.starts, 0u);
    ble_hs_cfg.reset_cb(3);
    g.addr_rc = 0;
    ble_hs_cfg.sync_cb();
    CHECK_EQ(g.starts, 1u);
}

int main(void)
{
    RUN(a_stack_that_did_not_start_has_no_timer_to_set);
    RUN(a_start_that_is_refused_is_made_again_every_second);
    RUN(the_data_refused_counts_as_a_refused_start);
    RUN(no_start_is_made_again_while_it_is_held_off_or_a_link_stands);
    RUN(a_start_that_succeeds_leaves_nothing_to_run);
    RUN(a_hold_off_inside_the_start_is_not_missed);
    RUN(a_hold_off_released_as_it_is_obeyed_leaves_the_advertising_on);
    RUN(a_set_up_that_changes_inside_the_start_is_advertised_anew);
    RUN(a_link_that_comes_inside_the_start_is_not_advertised_over);
    RUN(a_second_central_is_turned_away_until_it_is_gone);
    RUN(only_the_links_events_reach_the_protocol);
    RUN(a_link_that_is_named_is_the_one_notified_and_ended);
    RUN(the_advertising_is_the_one_the_protocol_fills);
    RUN(a_start_nimble_refuses_is_said);
    return test_summary("nc_ble");
}
