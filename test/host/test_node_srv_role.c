/**
 * @file
 * @brief The servo node's Bluetooth LE path as the image links it: node_ble.c's
 *         GATT (generic attribute profile) callback on nc_stub/host/ble_hs.h,
 *         the role node_role_start() picks, its hooks (node_srv_ble.c), the
 *         bond's rules and the sink (node_srv.c, node_srv_frame.c).
 *
 * The link's security, the peripheral (nc_ble.h) and the posts to `srv` are
 * this suite's.
 *
 *
 * Under test: a STOP and an OFF written to CONTROL reach their posts; a
 * panel's write without a bond gets ATT error 0x80 and reaches nothing; each
 * answer of a hook and its ATT error; a servo op no hook takes fails with
 * 0x0E instead of succeeding; what node_ble_start() hands the peripheral
 * for the servo role and for a role without hooks; the link's end; STREAM,
 * STATUS, INFO, the name and the advertising; the role's STATUS fields, its
 * console line, `srv` and the lines of the policy's events.
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include <setjmp.h>
#include <stdarg.h>
#include <string.h>

#include "devota.h"
#include "driver/gpio.h"
#include "esp_console.h"
#include "esp_log.h"
#include "esp_system.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "host/ble_hs.h"
#include "nc_ble.h"
#include "nc_console.h"
#include "nc_nvs.h"
#include "node.h"
#include "node_srv.h"
#include "node_srv_bond.h"
#include "node_srv_bsec.h"
#include "node_srv_stallq.h"
#include "node_srv_subq.h"

#define CONN 3u /**< the link */

static uint16_t g_conn = CONN;           /**< nc_ble_conn() */
static bool     g_bond;                  /**< the link is a bond */
static const nc_ble_proto_t *g_p;        /**< what nc_ble_start() got */
static bool     g_start_ok = true;       /**< nc_ble_start()'s answer */
static int      g_runs;                  /**< nc_ble_run() */
static int      g_stops, g_powers, g_arms, g_sec_starts, g_sec_ends;  /**< calls */
static int      g_posts;                 /**< node_control_post() */
static uint8_t  g_post_op;               /**< its last op */
static int      g_link_ends;             /**< node_link_end_post() */
static int      g_devota;                /**< devota_start() */
static uint8_t  g_q[4][256];             /**< the queue's items */
static unsigned g_qn, g_qsize;           /**< its fill and an item's size */
static bool     g_qfull;                 /**< xQueueSend() refuses */
static int      g_notes;                 /**< notifications sent */
static bool     g_note_ok = true;        /**< nc_ble_notify()'s answer */
static uint16_t g_mtu = 247u;            /**< the ATT MTU */
static void   (*g_tx)(void *);           /**< the `ble_tx` task */
static jmp_buf  g_tx_out;                /**< out of its loop */
static int      g_adv, g_adv_stops, g_terms;  /**< advertising, its stops, link ends */
static char     g_own_name[RCNODE_UNAME_MAX + 1u];  /**< the stored name */
static char     g_gap_name[RCNODE_NAME_MAX];        /**< nc_ble_set_name() */
static int      g_order;                 /**< pins 1, link 2, screen 3, refusal 4 */
static bool     g_beat, g_ka;            /**< HEARTBEAT's level; the console's KEEPALIVE */
static int      g_stops_here;            /**< the node's own STOPs */
static uint8_t  g_lang;                  /**< the screen's language */
static node_srv_sum_t g_sum;             /**< the link's state */
static esp_console_cmd_t g_cmd;          /**< `srv` */
static char     g_log[512];              /**< the log since it was cleared */
static const uint8_t k_addr[6] = { 0x11u, 0x22u, 0x33u, 0x44u, 0x55u, 0x66u };

/* ------------------------------------------------- ESP-IDF and NimBLE */
void test_log(const char *tag, const char *fmt, ...)
{
    const size_t n = strlen(g_log);
    va_list ap;
    (void)tag;
    va_start(ap, fmt);
    (void)vsnprintf(g_log + n, sizeof g_log - n, fmt, ap);
    va_end(ap);
}
void nc_stub_enter(portMUX_TYPE *m) { (void)m; }
void nc_stub_exit(portMUX_TYPE *m) { (void)m; }
void vTaskDelay(TickType_t ticks) { (void)ticks; }
void esp_restart(void) { }
int gpio_config(const gpio_config_t *c) { (void)c; return 0; }
int gpio_set_level(int pin, uint32_t level) { (void)pin; (void)level; return 0; }
int gpio_get_level(int pin) { (void)pin; return 1; }
int esp_console_cmd_register(const esp_console_cmd_t *cmd) { g_cmd = *cmd; return 0; }
int xTaskCreate(void (*task)(void *), const char *name, uint32_t stack,
                void *arg, unsigned prio, void *handle)
{
    (void)name; (void)stack; (void)arg; (void)prio; (void)handle;
    g_tx = task;
    return pdTRUE;
}
QueueHandle_t xQueueCreate(unsigned n, unsigned size)
{
    (void)n;
    g_qsize = size;
    g_qn = 0u;
    return (QueueHandle_t)(void *)g_q;
}
int xQueueSend(QueueHandle_t q, const void *item, TickType_t wait)
{
    (void)q; (void)wait;
    if (g_qfull || g_qn == 4u) {
        return 0;
    }
    memcpy(g_q[g_qn++], item, g_qsize);
    return pdTRUE;
}
int xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    (void)q; (void)wait;
    if (g_qn == 0u) {
        longjmp(g_tx_out, 1);
    }
    memcpy(item, g_q[0], g_qsize);
    --g_qn;
    memmove(g_q[0], g_q[1], sizeof g_q[0] * 3u);
    return pdTRUE;
}
int os_mbuf_append(struct os_mbuf *om, const void *b, uint16_t n)
{
    memcpy(om->b + om->n, b, n);
    om->n = (uint16_t)(om->n + n);
    return 0;
}
int ble_hs_mbuf_to_flat(const struct os_mbuf *om, void *b, uint16_t max,
                        uint16_t *n)
{
    CHECK(om->n <= max);
    memcpy(b, om->b, om->n);
    *n = om->n;
    return 0;
}
void ble_gatts_chr_updated(uint16_t attr) { (void)attr; }
uint16_t ble_att_mtu(uint16_t conn) { (void)conn; return g_mtu; }
int ble_gap_adv_active(void) { return g_adv; }

/* ------------------------------------------------------- the node core */
bool nc_ble_start(const nc_ble_proto_t *p) { g_p = p; return g_start_ok; }
void nc_ble_run(void) { ++g_runs; }
void nc_ble_advertise(void) { g_adv = 1; }
void nc_ble_adv_stop(void) { g_adv = 0; ++g_adv_stops; }
void nc_ble_terminate(void) { ++g_terms; }
uint16_t nc_ble_conn(void) { return g_conn; }
const uint8_t *nc_ble_addr(void) { return k_addr; }
uint8_t nc_ble_own_type(void) { return BLE_OWN_ADDR_PUBLIC; }
void nc_ble_set_name(const char *name)
{
    (void)snprintf(g_gap_name, sizeof g_gap_name, "%s", name);
}
bool nc_ble_notify(uint16_t attr, const uint8_t *b, size_t n)
{
    (void)attr; (void)b; (void)n;
    ++g_notes;
    return g_note_ok;
}
bool nc_ble_rssi(int8_t *dbm) { *dbm = -50; return true; }
void nc_console_add(const esp_console_cmd_t *cmds, size_t n) { (void)cmds; (void)n; }
bool devota_active(void) { return false; }
bool devota_start(uint8_t kind, uint8_t confirm, devota_key_fn key)
{
    (void)kind; (void)confirm; (void)key;
    ++g_devota;
    return true;
}
static ncore_read_t none_stored(void *ctx, const ncore_rec_t *r, void *buf, size_t n)
{
    (void)ctx; (void)r; (void)buf; (void)n;
    return NCORE_READ_NONE;
}
const ncore_store_t nc_nvs = { .get = none_stored };

/* -------------------------------------------- the node's other files */
uint64_t node_us(void) { return 1234u; }
void node_link_end_post(void) { ++g_link_ends; }
void node_control_post(const rcnode_ctl_t *c) { ++g_posts; g_post_op = c->op; }
void node_set_vals(nst_vals_t *out)
{
    memset(out, 0, sizeof *out);
    memcpy(out->name, g_own_name, sizeof out->name);
}
bool node_srv_bsec_bonded(uint16_t conn) { CHECK_EQ(conn, CONN); return g_bond; }
bool node_srv_bsec_allows(uint16_t conn, uint8_t op, uint8_t arg)
{
    return nbd_allows(op, arg, node_srv_bsec_bonded(conn), false);
}
bool node_srv_bsec_peer(uint16_t conn, uint8_t addr[6])
{
    (void)conn;
    memcpy(addr, k_addr, 6u);
    return true;
}
void node_srv_bsec_start(void) { ++g_sec_starts; }
void node_srv_bsec_connected(uint16_t conn) { (void)conn; }
void node_srv_bsec_link_end(void) { ++g_sec_ends; }
int node_srv_bsec_gap(struct ble_gap_event *ev) { (void)ev; return 0; }
void node_srv_hb_init(void) { g_order = g_order * 10 + 1; }
void node_srv_hb_set(bool level) { g_beat = level; }
void node_srv_link_start(void) { g_order = g_order * 10 + 2; }
void node_srv_link_sum(node_srv_sum_t *out) { *out = g_sum; }
void node_srv_link_console_ka(bool on) { g_ka = on; }
bool node_srv_link_console_ka_on(void) { return g_ka; }
void node_srv_disp_start(void) { g_order = g_order * 10 + 3; }
void node_srv_disp_refused(void) { g_order = g_order * 10 + 4; }
void node_srv_disp_lang(uint8_t lang) { g_lang = lang; }
const char *node_srv_arm_why_name(uint8_t why) { return why == 3u ? "why three" : ""; }
void node_srv_post_keepalive(bool stop) { (void)stop; }
void node_srv_post_stop(void) { ++g_stops; }
void node_srv_post_stop_here(void) { ++g_stops_here; }
void node_srv_post_safe(void) { }
void node_srv_post_pwrep(void) { }
void node_srv_post_arm(uint16_t roles, const uint8_t addr[6])
{
    (void)roles; (void)addr;
}
void node_srv_post_arm_bonded(uint16_t roles, const uint8_t addr[6])
{
    (void)roles;
    CHECK_EQ(memcmp(addr, k_addr, 6u), 0);
    ++g_arms;
}
void node_srv_post_power_ble(bool on, uint16_t what)
{
    (void)what;
    g_powers += on ? 100 : 1;
}
void node_srv_post_chan(const rcnode_ctl_t *c) { (void)c; }
void node_srv_post_accept(const uint8_t addr[6]) { (void)addr; }
void node_srv_post_accept_bonded(const uint8_t addr[6]) { (void)addr; }
void node_srv_post_tun(const rcnode_tun_t *t) { (void)t; }
void node_srv_post_thr(const rcnode_ctl_t *c) { (void)c; }
void node_srv_post_sub(const rcnode_ctl_t *c) { (void)c; }
void node_srv_post_stall(const rcnode_ctl_t *c) { (void)c; }
void node_srv_post_who(const char *name) { (void)name; }
void node_srv_post_run(const rcnode_ctl_t *c, const uint8_t addr[6])
{
    (void)c; (void)addr;
}
void node_srv_post_run_bonded(const rcnode_ctl_t *c, const uint8_t addr[6])
{
    (void)c; (void)addr;
}

/* --------------------------------------------------------------- the rig */

/** @brief A start as app_main()'s: the image's role, then Bluetooth LE. */
static void boot(void)
{
    g_conn = CONN;
    g_bond = false;
    g_p = NULL;
    g_start_ok = true;
    g_runs = g_stops = g_powers = g_arms = g_sec_starts = g_sec_ends = 0;
    g_posts = g_link_ends = g_devota = g_notes = 0;
    g_qfull = false;
    g_note_ok = true;
    g_mtu = 247u;
    CHECK(node_role_start());
    node_ble_start(node_role->role);
}

/** @brief The access callback of characteristic @p k: 0 STREAM, 1 STATUS,
 *         2 CONTROL, 3 INFO.
 *  @return its answer */
static int access_chr(int k, uint16_t conn, uint8_t op, struct os_mbuf *om)
{
    const struct ble_gatt_chr_def *c = &g_p->svcs[0].characteristics[k];
    struct ble_gatt_access_ctxt ctxt = { .op = op, .om = om };
    return c->access_cb(conn, 0u, &ctxt, c->arg);
}

/** @brief A CONTROL write on the link.  @return 0 or the ATT error */
static int wr(const uint8_t *b, size_t n)
{
    struct os_mbuf om;
    memcpy(om.b, b, n);
    om.n = (uint16_t)n;
    return access_chr(2, CONN, BLE_GATT_ACCESS_OP_WRITE_CHR, &om);
}

/* The roles' second table: hooks that answer what the case asks. */
static node_ctl_ans_t g_ans;   /**< the write hook's answer */
static node_ctl_ans_t ans_write(uint16_t conn, const uint8_t *b, size_t n)
{
    (void)conn; (void)b; (void)n;
    return g_ans;
}
static node_ctl_ans_t ans_control(uint16_t conn, const rcnode_ctl_t *c)
{
    (void)conn; (void)c;
    return NODE_CTL_PASS;
}

static const uint8_t k_stop[1] = { RCNODE_OP_SRV_STOP };
static const uint8_t k_lang[2] = { RCNODE_OP_LANG, RCNODE_LANG_DE };

TEST_CASE(a_stop_and_an_off_reach_their_posts)
{
    const uint8_t off[5] = { RCNODE_OP_SRV_POWER, 0u, 0u, 0x01u, 0x00u };
    rcnode_ctl_t c;
    size_t n = sizeof off;

    boot();
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0);
    CHECK_EQ(g_stops, 1);
    while (n > 1u && rcnode_dec_ctl(off, n, &c) != RCNODE_OK) {
        --n;
    }
    CHECK(n > 1u);
    CHECK_EQ(wr(off, n), 0);
    CHECK_EQ(g_powers, 1);
    CHECK_EQ(g_posts, 0);
}

TEST_CASE(an_arm_needs_a_bond)
{
    uint8_t arm[4] = { RCNODE_OP_SRV_ARM, 1u, 0u, 0u };
    rcnode_ctl_t c;
    size_t n = sizeof arm;

    while (n > 1u && rcnode_dec_ctl(arm, n, &c) != RCNODE_OK) {
        --n;
    }
    CHECK(n > 1u);
    boot();
    CHECK_EQ(wr(arm, n), 0x80);
    CHECK_EQ(g_arms, 0);
    CHECK_EQ(g_posts, 0);
    g_bond = true;
    CHECK_EQ(wr(arm, n), 0);
    CHECK_EQ(g_arms, 1);
}

TEST_CASE(lang_goes_to_the_node_task_and_a_wrong_write_fails)
{
    const uint8_t run[2] = { RCNODE_OP_RUN, 1u };   /* a sensor role's */
    uint8_t big[NODE_CTL_MAX + 1u];

    boot();
    CHECK_EQ(wr(k_lang, sizeof k_lang), 0);
    CHECK_EQ(g_posts, 1);
    CHECK_EQ(g_post_op, RCNODE_OP_LANG);
    CHECK_EQ(wr(run, sizeof run), BLE_ATT_ERR_VALUE_NOT_ALLOWED);
    CHECK_EQ(wr(k_lang, 1u), BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN);
    memset(big, 0, sizeof big);
    CHECK_EQ(wr(big, sizeof big), BLE_ATT_ERR_INVALID_ATTR_VALUE_LEN);
    CHECK_EQ(g_posts, 1);
}

TEST_CASE(a_servo_op_no_hook_takes_fails)
{
    const node_role_ble_t pass = { .write = ans_write, .control = ans_control,
                                   .start = node_srv_bsec_start };
    node_role_t r;

    boot();
    r = *node_role;
    r.ble = NULL;
    node_role = &r;
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0x0E);
    CHECK_EQ(wr(k_lang, sizeof k_lang), 0);
    r.ble = &pass;
    g_ans = NODE_CTL_PASS;
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0x0E);
    CHECK_EQ(g_stops, 0);
    CHECK_EQ(g_posts, 1);
}

TEST_CASE(each_answer_of_a_hook_has_its_att_error)
{
    const node_role_ble_t own = { .write = ans_write, .control = ans_control };
    node_role_t r;

    boot();
    r = *node_role;
    r.ble = &own;
    node_role = &r;
    g_ans = NODE_CTL_TAKEN;
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0);
    g_ans = NODE_CTL_BOND;
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0x80);
    g_ans = NODE_CTL_LEN;
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0x0D);
    g_ans = NODE_CTL_VALUE;
    CHECK_EQ(wr(k_stop, sizeof k_stop), 0x13);
}

TEST_CASE(the_peripheral_gets_the_servos_security_manager)
{
    boot();
    CHECK(g_p->connected == node_srv_bsec_connected);
    CHECK(g_p->security == node_srv_bsec_gap);
    CHECK(g_p->tell_second);
    CHECK_EQ(g_sec_starts, 1);
    CHECK_EQ(g_runs, 1);
    CHECK_EQ(g_devota, 0);                  /* over USB only */
    g_p->disconnected(0);
    CHECK_EQ(g_sec_ends, 1);
    CHECK_EQ(g_link_ends, 1);
}

TEST_CASE(a_stack_that_does_not_start_runs_nothing)
{
    CHECK(node_role_start());
    g_start_ok = false;
    g_runs = g_sec_starts = 0;
    node_ble_start(node_role->role);
    CHECK_EQ(g_sec_starts, 0);
    CHECK_EQ(g_runs, 0);
}

TEST_CASE(another_central_reads_and_writes_nothing)
{
    struct os_mbuf om = { .b = { RCNODE_OP_SRV_STOP }, .n = 1u };

    boot();
    CHECK_EQ(access_chr(2, CONN + 1u, BLE_GATT_ACCESS_OP_WRITE_CHR, &om), 0x0E);
    CHECK_EQ(access_chr(3, CONN + 1u, BLE_GATT_ACCESS_OP_READ_CHR, &om), 0x0E);
    CHECK_EQ(access_chr(0, CONN, BLE_GATT_ACCESS_OP_READ_CHR, &om), 0x0E);
    CHECK_EQ(g_stops, 0);
}

TEST_CASE(info_and_status_read_what_the_node_has)
{
    struct os_mbuf om = { .n = 0u };
    rcnode_pkt_t p;
    rcnode_status_t s;

    boot();
    CHECK_EQ(access_chr(3, CONN, BLE_GATT_ACCESS_OP_READ_CHR, &om), 0);
    CHECK_EQ(rcnode_decode(om.b, om.n, &p), RCNODE_OK);
    CHECK_EQ(p.u.info.role, RCNODE_ROLE_SERVO);
    CHECK_EQ(memcmp(p.u.info.addr, k_addr, 6u), 0);
    memset(&s, 0, sizeof s);
    s.errors = 7u;
    node_ble_status(&s);
    om.n = 0u;
    CHECK_EQ(access_chr(1, CONN, BLE_GATT_ACCESS_OP_READ_CHR, &om), 0);
    CHECK_EQ(rcnode_decode(om.b, om.n, &p), RCNODE_OK);
    CHECK_EQ(p.u.status.errors, 7u);
}

/** @brief `ble_tx` until the queue is empty. */
static void drain(void)
{
    if (setjmp(g_tx_out) == 0) {
        g_tx(NULL);
    }
}

TEST_CASE(stream_goes_to_a_subscriber_and_counts_what_it_drops)
{
    const uint8_t b[NODE_PKT_MAX + 1u] = { 0u };

    boot();
    const uint16_t was = node_ble_dropped();
    node_ble_stream(b, 20u);                /* nobody subscribed */
    CHECK_EQ(g_qn, 0u);
    CHECK(!g_p->subscribe(CONN, 0xBEEFu, true));
    CHECK(g_p->subscribe(CONN, *g_p->svcs[0].characteristics[0].val_handle,
                         true));
    CHECK(node_ble_subscribed());
    node_ble_stream(b, sizeof b);           /* longer than any packet */
    CHECK_EQ(g_qn, 0u);
    node_ble_stream(b, 20u);
    drain();
    CHECK_EQ(g_notes, 1);
    CHECK_EQ(node_ble_dropped(), was);
    g_note_ok = false;
    node_ble_stream(b, 20u);
    drain();
    CHECK_EQ(node_ble_dropped(), was + 1u);
    g_mtu = 23u;                            /* past the MTU: not sent */
    g_notes = 0;
    node_ble_stream(b, 100u);
    drain();
    CHECK_EQ(g_notes, 0);
    CHECK_EQ(node_ble_dropped(), was + 2u);
    g_qfull = true;
    node_ble_stream(b, 20u);
    CHECK_EQ(node_ble_dropped(), was + 3u);
    g_qfull = false;
    node_ble_stream(b, 20u);
    g_conn = NC_BLE_CONN_NONE;
    CHECK(!node_ble_linked());
    drain();
    CHECK_EQ(g_notes, 0);
    g_p->disconnected(0);
    CHECK(!node_ble_subscribed());
    const uint8_t seq = node_ble_stream_seq();
    CHECK_EQ(node_ble_stream_seq(), (uint8_t)(seq + 1u));
}

TEST_CASE(the_name_and_the_advertising_follow_the_settings)
{
    nc_ble_adv_t adv;
    int8_t dbm = 0;

    boot();
    g_own_name[0] = '\0';
    g_p->sync();
    CHECK(strncmp(node_ble_name(), "rcbench-", 8u) == 0);
    CHECK_STR_EQ(g_gap_name, node_ble_name());
    memset(&adv, 0, sizeof adv);
    CHECK(g_p->adv(&adv));
    CHECK(adv.ad_len > 0u && adv.rsp_len > 0u);
    CHECK_EQ(adv.itvl_ms, 100u);
    memcpy(g_own_name, "wing", 5u);
    g_conn = NC_BLE_CONN_NONE;
    node_ble_rename();
    CHECK_STR_EQ(node_ble_name(), "wing");
    CHECK(node_ble_advertising());
    node_ble_hold_adv(true);                /* SETUP is open */
    CHECK(!node_ble_advertising());
    CHECK(!g_p->adv(&adv));
    node_ble_hold_adv(false);
    CHECK(node_ble_advertising());
    CHECK(node_ble_rssi(&dbm));
    CHECK_EQ(dbm, -50);
    CHECK(node_ble_addr() == k_addr);
    g_terms = 0;
    node_ble_drop();
    CHECK_EQ(g_terms, 1);
    node_ble_stop();                        /* the last case: it stays */
    CHECK_EQ(g_terms, 2);
    CHECK(!g_p->adv(&adv));
}

TEST_CASE(the_role_starts_the_pins_before_the_link)
{
    char line[200];
    rcnode_status_t s;
    rcnode_info_t i;
    int32_t uv = 5;

    boot();
    g_order = 0;
    node_role->start();
    CHECK_EQ(g_order, 123);
    g_order = 0;
    node_role->refused();                   /* the pins low, and no link */
    CHECK_EQ(g_order, 14);
    memset(&g_sum, 0, sizeof g_sum);
    memset(&s, 0, sizeof s);
    node_role->status(&s);
    CHECK_EQ(s.flags & RCNODE_ST_SENSOR, 0);
    node_role->line(line, sizeof line);
    CHECK(strstr(line, "iomcu none, panel STANDALONE, SAFE, beat off") != NULL);
    g_sum.linked = true;
    g_sum.panel = NODE_SRV_LINKED;
    g_sum.arm = NODE_SRV_ARMED;
    g_sum.beat = true;
    g_sum.unanswered = 4u;
    g_sum.run_pulses = 2u;
    node_role->status(&s);
    CHECK((s.flags & RCNODE_ST_SENSOR) != 0);
    CHECK_EQ(s.errors, 4u);
    CHECK_EQ(s.resets, 2u);
    node_role->line(line, sizeof line);
    CHECK(strstr(line, "iomcu up, panel LINKED, ARMED, beat on") != NULL);
    g_sum.iomcu_lost = true;
    g_sum.panel = NODE_SRV_PANEL_LOST;
    g_sum.arm = NODE_SRV_ARM_WAIT;
    node_role->line(line, sizeof line);
    CHECK(strstr(line, "iomcu LOST, panel PANEL LOST, ARM WAIT") != NULL);
    g_sum.panel = NODE_SRV_STOPPED;
    g_sum.arm = NODE_SRV_ARM_WRITE;
    node_role->line(line, sizeof line);
    CHECK(strstr(line, "panel STOP, ARM WRITE") != NULL);
    memset(&i, 0, sizeof i);
    node_role->info(&i);
    CHECK(!node_role->busy());
    CHECK(!node_role->wake(&uv));
    CHECK_EQ(uv, 0);
    g_beat = true;
    node_role->sleep();
    CHECK(!g_beat);                         /* the outputs go with it */
}

TEST_CASE(lang_is_the_one_op_the_role_takes_from_the_node_task)
{
    rcnode_ctl_t c;
    boot();
    memset(&c, 0, sizeof c);
    c.op = RCNODE_OP_LANG;
    c.lang = RCNODE_LANG_DE;
    node_role->control(&c);
    CHECK_EQ(g_lang, RCNODE_LANG_DE);
    c.op = RCNODE_OP_RUN;
    c.lang = RCNODE_LANG_EN;
    g_log[0] = '\0';
    node_role->control(&c);
    CHECK_EQ(g_lang, RCNODE_LANG_DE);
    CHECK(strstr(g_log, "is not the servo role's") != NULL);
}

TEST_CASE(the_console_stops_and_holds_a_keepalive)
{
    char srv[] = "srv", ka[] = "ka", on[] = "on", off[] = "off", stop[] = "stop";
    char *show[] = { srv }, *hold[] = { srv, ka, on }, *end[] = { srv, ka, off };
    char *halt[] = { srv, stop }, *wrong[] = { srv, on };

    node_srv_console_register();
    CHECK_STR_EQ(g_cmd.command, "srv");
    CHECK_EQ(g_cmd.func(1, show), 0);
    CHECK_EQ(g_cmd.func(3, hold), 0);
    CHECK(g_ka);
    CHECK_EQ(g_cmd.func(3, end), 0);
    CHECK(!g_ka);
    g_stops_here = 0;
    CHECK_EQ(g_cmd.func(2, halt), 0);
    CHECK_EQ(g_stops_here, 1);
    CHECK_EQ(g_cmd.func(2, wrong), 1);
    CHECK_EQ(g_stops_here, 1);
}

TEST_CASE(each_event_of_the_policy_has_its_line)
{
    g_log[0] = '\0';
    node_srv_log_events(0u, 0u);
    CHECK_STR_EQ(g_log, "");
    node_srv_log_events(NODE_SRV_EV_STOP | NODE_SRV_EV_ARM_FAILED, 3u);
    CHECK(strstr(g_log, "STOP taken") != NULL);
    CHECK(strstr(g_log, "ARM failed: SAFE, 3 why three") != NULL);
    CHECK(strstr(g_log, "PANEL LOST") == NULL);
}

int main(void)
{
    RUN(a_stop_and_an_off_reach_their_posts);
    RUN(an_arm_needs_a_bond);
    RUN(lang_goes_to_the_node_task_and_a_wrong_write_fails);
    RUN(a_servo_op_no_hook_takes_fails);
    RUN(each_answer_of_a_hook_has_its_att_error);
    RUN(the_peripheral_gets_the_servos_security_manager);
    RUN(a_stack_that_does_not_start_runs_nothing);
    RUN(another_central_reads_and_writes_nothing);
    RUN(info_and_status_read_what_the_node_has);
    RUN(stream_goes_to_a_subscriber_and_counts_what_it_drops);
    RUN(the_name_and_the_advertising_follow_the_settings);
    RUN(the_role_starts_the_pins_before_the_link);
    RUN(lang_is_the_one_op_the_role_takes_from_the_node_task);
    RUN(the_console_stops_and_holds_a_keepalive);
    RUN(each_event_of_the_policy_has_its_line);
    return test_summary("node_srv_role");
}
