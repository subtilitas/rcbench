/**
 * @file
 * @brief The programmers' commands on the control task (the panel's own
 *         panel_kst.c, panel_hitec.c, panel_esc.c and panel_yge.c) and the port
 *         a CONNECT was pressed for.
 *
 * The link modules' starts are counted, and the node half (panel_rio_prog.c)
 * is a count of what it was handed.
 *
 *
 * Cases:
 * - a_connect_with_the_target_unchanged_goes_out_in_the_same_pass
 * - a_connect_whose_target_moved_powers_nothing_and_is_answered_moved
 * - a_bench_port_bound_to_another_pin_since_is_moved
 * - an_abort_follows_the_session_and_not_the_target
 * - a_stop_ends_a_session_whatever_the_target_is
 * - an_esc_wire_and_a_yge_open_go_to_the_port_picked
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdatomic.h>
#include <string.h>

#include "greatest.h"

#include "arming.h"
#include "control_aim.h"
#include "esc_link.h"
#include "esc_prog.h"
#include "esp_timer.h"
#include "freertos/queue.h"
#include "hitec_link.h"
#include "hitec_prog.h"
#include "kst_link.h"
#include "kst_prog.h"
#include "link_pages_kst.h"
#include "link_pages_prog.h"
#include "outputs.h"
#include "panel.h"
#include "panel_bench.h"
#include "panel_esc.h"
#include "panel_hitec.h"
#include "panel_kst.h"
#include "panel_rio_prog.h"
#include "panel_services.h"
#include "panel_supply.h"
#include "panel_yge.h"
#include "port_ref.h"
#include "servo_node_target.h"
#include "settings.h"
#include "yge_link.h"

int64_t esp_timer_get_time(void) { return 5000000; }

/* --------------------------------------------------- queues, one a family */

typedef struct {
    uint8_t  item[4][sizeof(esc_prog_cmd_t) > sizeof(kst_prog_cmd_t)
                         ? sizeof(esc_prog_cmd_t) + sizeof(yge_prog_cmd_t)
                         : sizeof(kst_prog_cmd_t) + sizeof(yge_prog_cmd_t)];
    size_t   size;
    unsigned n;
} fifo_t;

static fifo_t g_kst, g_hitec, g_esc, g_yge;

static void put(fifo_t *f, const void *item, size_t size)
{
    f->size = size;
    memcpy(f->item[f->n++], item, size);
}

BaseType_t xQueueReceive(QueueHandle_t q, void *item, TickType_t wait)
{
    fifo_t *f = (fifo_t *)(void *)q;
    (void)wait;
    if (f->n == 0u) {
        return pdFALSE;
    }
    memcpy(item, f->item[0], f->size);
    --f->n;
    memmove(f->item[0], f->item[1], f->n * sizeof f->item[0]);
    return pdTRUE;
}

/* ------------------------------------------- the bench's link modules */

static struct {
    unsigned starts, aborts;    /* on the bench */
    unsigned node, node_aborts; /* handed to the node half */
    bool     held;              /* the bench's page holds a port */
} g;

/* The names are the linker's (ld, --wrap=symbol), and it needs them external.
 * NOLINTBEGIN(bugprone-reserved-identifier,misc-use-internal-linkage) */
kst_link_start_t __wrap_kst_link_start(kst_link_t *k,
                                       const kst_link_request_t *r);
void __wrap_kst_link_abort(kst_link_t *k);
void __wrap_kst_link_readout(const kst_link_t *k, kst_link_readout_t *r);
hitec_link_start_t __wrap_hitec_link_open(hitec_link_t *l, uint8_t port,
                                          uint8_t family, uint8_t drive,
                                          uint32_t id);
hitec_link_start_t __wrap_hitec_link_close(hitec_link_t *l, uint8_t port,
                                           uint32_t id);
void __wrap_hitec_link_abort(hitec_link_t *l);
void __wrap_hitec_link_readout(const hitec_link_t *l, hitec_link_readout_t *r);
page_req_start_t __wrap_esc_link_open(esc_link_t *l, uint16_t target,
                                      uint32_t id);
page_req_start_t __wrap_yge_link_open(yge_link_t *l, uint8_t port,
                                      uint32_t id);

kst_link_start_t __wrap_kst_link_start(kst_link_t *k,
                                       const kst_link_request_t *r)
{
    (void)k;
    (void)r;
    ++g.starts;
    g.held = true;
    return KST_LINK_START_OK;
}

void __wrap_kst_link_abort(kst_link_t *k)
{
    (void)k;
    ++g.aborts;
}

void __wrap_kst_link_readout(const kst_link_t *k, kst_link_readout_t *r)
{
    (void)k;
    memset(r, 0, sizeof *r);
    r->phase = KST_LINK_READY;
    r->known = true;
    r->port = g.held ? LINK_KST_PROGRAMMING : LINK_KST_PWM;
}

hitec_link_start_t __wrap_hitec_link_open(hitec_link_t *l, uint8_t port,
                                          uint8_t family, uint8_t drive,
                                          uint32_t id)
{
    (void)l;
    (void)port;
    (void)family;
    (void)drive;
    (void)id;
    ++g.starts;
    g.held = true;
    return HITEC_LINK_START_OK;
}

hitec_link_start_t __wrap_hitec_link_close(hitec_link_t *l, uint8_t port,
                                           uint32_t id)
{
    (void)l;
    (void)port;
    (void)id;
    ++g.aborts;         /* it ends the session here: counted with ABORT */
    return HITEC_LINK_START_OK;
}

void __wrap_hitec_link_abort(hitec_link_t *l)
{
    (void)l;
    ++g.aborts;
}

void __wrap_hitec_link_readout(const hitec_link_t *l, hitec_link_readout_t *r)
{
    (void)l;
    memset(r, 0, sizeof *r);
    r->phase = HITEC_LINK_READY;
    r->known = true;
    r->held = g.held;
}

page_req_start_t __wrap_esc_link_open(esc_link_t *l, uint16_t target,
                                      uint32_t id)
{
    (void)l;
    (void)target;
    (void)id;
    ++g.starts;
    return PAGE_REQ_START_OK;
}

page_req_start_t __wrap_yge_link_open(yge_link_t *l, uint8_t port, uint32_t id)
{
    (void)l;
    (void)port;
    (void)id;
    ++g.starts;
    return PAGE_REQ_START_OK;
}
/* NOLINTEND(bugprone-reserved-identifier,misc-use-internal-linkage) */

/* ---------------------------------------------------- the node half, counted */

static uint8_t g_esc_k, g_yge_k;    /* the ports picked on the two pages */

bool panel_rio_prog_kst(const kst_prog_cmd_t *c, bool busy)
{
    (void)busy;
    ++*(c->kind == KST_PROG_CMD_ABORT ? &g.node_aborts : &g.node);
    return true;
}
bool panel_rio_prog_hitec(const hitec_prog_cmd_t *c, bool busy)
{
    (void)busy;
    ++*(c->kind == HITEC_PROG_CMD_OPEN ? &g.node : &g.node_aborts);
    return true;
}
bool panel_rio_prog_esc(const esc_prog_cmd_t *c, bool busy)
{
    (void)c;
    (void)busy;
    ++g.node;
    return true;
}
bool panel_rio_prog_yge(const yge_prog_cmd_t *c, bool busy)
{
    (void)c;
    (void)busy;
    ++g.node;
    return true;
}
uint8_t panel_rio_prog_esc_k(bool yge) { return yge ? g_yge_k : g_esc_k; }
bool panel_rio_prog_esc_routes(bool yge, bool local_held)
{
    return !local_held && panel_rio_prog_esc_k(yge) != 0u;
}
bool panel_rio_prog_routes(bool local)
{
    return rio_prog_routes((uint8_t)servo_node_target(), false, local);
}
static rio_prog_pub_t g_pub;        /* what the node half published */
void panel_rio_prog_pub(rio_prog_pub_t *out) { *out = g_pub; }
void panel_rio_prog_esc_pub(rio_esc_pub_t *out)
{
    memset(out, 0, sizeof *out);
}
bool panel_rio_prog_node_armed(void) { return false; }
uint32_t panel_rio_prog_not_back(bool yge, uint8_t *k)
{
    (void)yge;
    *k = 0u;
    return 0u;
}
void panel_rio_prog_bench(uint32_t stops, bool stopped, bool armed)
{
    (void)stops;
    (void)stopped;
    (void)armed;
}
void panel_rio_prog_rx(uint8_t mode) { (void)mode; }

/* ------------------------------------------------------------- the driver */

static uint32_t g_id = 10u;

/* SERVO's target: 0 to 4 the bench's, from 5 on S1 to S9. */
static void target(int t) { control_aim(t); }

/* The programming ports' page: PORT 1 on GPIO @p pin. */
static void port_1_on(uint8_t pin)
{
    memset(&s_prog_link, 0, sizeof s_prog_link);
    s_prog_link.page = true;
    s_prog_link.known = true;
    s_prog_link.regs[LINK_PG_COUNT] = 1u;
    s_prog_link.regs[LINK_PG_REG(0u, LINK_PG_PIN)] = pin;
}

static void bench(void)
{
    settings_init();
    s_kst_q = (QueueHandle_t)(void *)&g_kst;
    s_hitec_q = (QueueHandle_t)(void *)&g_hitec;
    s_esc_q = (QueueHandle_t)(void *)&g_esc;
    s_yge_q = (QueueHandle_t)(void *)&g_yge;
    g_kst.n = g_hitec.n = g_esc.n = g_yge.n = 0u;
    g_esc_k = g_yge_k = 0u;
    outputs_init(&s_out, 0u);
    arming_init(&s_arm, 0u, 100u);
    memset(&g, 0, sizeof g);
    kst_commands();             /* the last case's session is over */
    hitec_commands();
    memset(&g, 0, sizeof g);
    memset(&s_prog_link, 0, sizeof s_prog_link);
    memset(&g_pub, 0, sizeof g_pub);
    target(1);
}

static void kst(bool connect)
{
    kst_prog_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = connect ? KST_PROG_CMD_START : KST_PROG_CMD_ABORT;
    c.req.op = LINK_KST_OP_ENTER;
    c.req.session = connect;
    c.id = ++g_id;
    c.at = servo_order_now(0u);
    kst_prog_gate_offer(&s_kst_gate, c.id);
    put(&g_kst, &c, sizeof c);
}

static void hitec(uint8_t kind)
{
    hitec_prog_cmd_t c;
    memset(&c, 0, sizeof c);
    c.kind = kind;
    c.id = ++g_id;
    c.at = servo_order_now(0u);
    atomic_store(&s_hitec_gate.pass, c.id);
    put(&g_hitec, &c, sizeof c);
}

/* The answer the KST model reads. */
static kst_prog_feed_t *kst_fed(void)
{
    static kst_prog_feed_t f;
    memset(&f, 0, sizeof f);
    kst_publish(&f);
    return &f;
}

static hitec_prog_feed_t *hitec_fed(void)
{
    static hitec_prog_feed_t f;
    memset(&f, 0, sizeof f);
    hitec_publish(&f);
    return &f;
}

/* ------------------------------------------------------------------ cases */

TEST_CASE(a_connect_with_the_target_unchanged_goes_out_in_the_same_pass)
{
    bench();
    kst(true);
    kst_commands();
    CHECK_EQ(g.starts, 1u);
    CHECK_EQ(kst_fed()->answer_id, g_id);
    CHECK_EQ(kst_fed()->answer, KST_LINK_START_OK);
    bench();
    hitec(HITEC_PROG_CMD_OPEN);
    hitec_commands();
    CHECK_EQ(g.starts, 1u);
    CHECK_EQ(hitec_fed()->answer_id, g_id);
    CHECK_EQ(hitec_fed()->answer, HITEC_LINK_START_OK);
    /* And on a servo node port. */
    bench();
    target(PORT_REF_TARGET_NODE_FIRST);
    kst(true);
    kst_commands();
    hitec(HITEC_PROG_CMD_OPEN);
    hitec_commands();
    CHECK_EQ(g.starts, 0u);
    CHECK_EQ(g.node, 2u);
}

/* PORT 1 of the bench and S1 to S9 of a node share the module's port
 * number: without the target the session would power the other servo. */
TEST_CASE(a_connect_whose_target_moved_powers_nothing_and_is_answered_moved)
{
    static const int k_way[][2] = {
        { 1, PORT_REF_TARGET_NODE_FIRST }, { PORT_REF_TARGET_NODE_FIRST, 1 },
        { 1, 2 }, { PORT_REF_TARGET_NODE_FIRST, PORT_REF_TARGET_NODE_LAST },
    };
    for (unsigned i = 0u; i < sizeof k_way / sizeof k_way[0]; ++i) {
        bench();
        target(k_way[i][0]);
        kst(true);
        target(k_way[i][1]);
        kst_commands();
        CHECK_EQ(g.starts, 0u);
        CHECK_EQ(g.node, 0u);
        CHECK_EQ(kst_fed()->answer_id, g_id);
        CHECK_EQ(kst_fed()->answer, KST_LINK_START_MOVED);
        target(k_way[i][0]);
        hitec(HITEC_PROG_CMD_OPEN);
        target(k_way[i][1]);
        hitec_commands();
        CHECK_EQ(g.starts, 0u);
        CHECK_EQ(g.node, 0u);
        CHECK_EQ(hitec_fed()->answer_id, g_id);
        CHECK_EQ(hitec_fed()->answer, HITEC_LINK_START_MOVED);
    }
}

TEST_CASE(a_bench_port_bound_to_another_pin_since_is_moved)
{
    bench();
    port_1_on(4u);
    kst(true);
    ((kst_prog_cmd_t *)(void *)g_kst.item[0])->at.pin = 4u;
    kst_commands();
    CHECK_EQ(g.starts, 1u);         /* bound as at the press */
    bench();
    port_1_on(7u);
    kst(true);
    ((kst_prog_cmd_t *)(void *)g_kst.item[0])->at.pin = 4u;
    kst_commands();
    CHECK_EQ(g.starts, 0u);
    CHECK_EQ(kst_fed()->answer, KST_LINK_START_MOVED);
}

TEST_CASE(an_abort_follows_the_session_and_not_the_target)
{
    bench();
    kst(true);
    kst_commands();
    target(PORT_REF_TARGET_NODE_FIRST);
    kst(false);
    kst_commands();
    CHECK_EQ(g.aborts, 1u);
    CHECK_EQ(g.node_aborts, 0u);
    /* The port given back: the next one is the node's. */
    g.held = false;
    kst(false);
    kst_commands();
    CHECK_EQ(g.aborts, 1u);
    CHECK_EQ(g.node_aborts, 1u);

    bench();
    hitec(HITEC_PROG_CMD_OPEN);
    hitec_commands();
    target(PORT_REF_TARGET_NODE_FIRST);
    hitec(HITEC_PROG_CMD_CLOSE);
    hitec_commands();
    hitec(HITEC_PROG_CMD_ABORT);
    hitec_commands();
    CHECK_EQ(g.aborts, 2u);
    CHECK_EQ(g.node_aborts, 0u);
    /* The port given back: the next one is the node's. */
    g.held = false;
    hitec(HITEC_PROG_CMD_ABORT);
    hitec_commands();
    CHECK_EQ(g.aborts, 2u);
    CHECK_EQ(g.node_aborts, 1u);
}

/* A CONNECT and a STOP in one pass: the module's abort drops it. */
TEST_CASE(a_stop_ends_a_session_whatever_the_target_is)
{
    for (int to = 0; to <= PORT_REF_TARGET_NODE_LAST; ++to) {
        bench();
        kst(true);
        hitec(HITEC_PROG_CMD_OPEN);
        target(to);
        arming_stop(&s_arm);
        kst_commands();
        hitec_commands();
        CHECK_EQ(g.aborts, 2u);
        CHECK_EQ(g.starts, to == 1 ? 2u : 0u);
    }
}

/* CONNECT of the ESC wire's page pressed for the bench, or for S@p k. */
static void esc_open(unsigned k)
{
    esc_prog_cmd_t e;
    memset(&e, 0, sizeof e);
    e.h.kind = PROG_CMD_OPEN;
    e.h.id = ++g_id;
    e.target = k == 0u ? 0u : (uint16_t)(ESC_PROG_TARGET_NODE | k);
    atomic_store(&s_esc_gate.pass, e.h.id);
    put(&g_esc, &e, sizeof e);
    esc_commands();
}

/* The same on YGE's page. */
static void yge_open(unsigned k)
{
    yge_prog_cmd_t y;
    memset(&y, 0, sizeof y);
    y.h.kind = PROG_CMD_OPEN;
    y.h.id = ++g_id;
    y.port = k == 0u ? 0u : (uint8_t)(YGE_PROG_PORT_NODE + k);
    atomic_store(&s_yge_gate.pass, y.h.id);
    put(&g_yge, &y, sizeof y);
    yge_commands();
}

TEST_CASE(an_esc_wire_and_a_yge_open_go_to_the_port_picked)
{
    for (unsigned asked = 0u; asked < 3u; ++asked) {
        for (unsigned now = 0u; now < 3u; ++now) {
            bench();
            g_esc_k = (uint8_t)now;
            g_yge_k = (uint8_t)now;
            esc_open(asked);
            const uint32_t e_id = g_id;
            yge_open(asked);
            const uint32_t y_id = g_id;
            CHECK_EQ(g.starts, asked == now && now == 0u ? 2u : 0u);
            CHECK_EQ(g.node, asked == now && now != 0u ? 2u : 0u);
            static esc_prog_feed_t ef;
            static yge_prog_feed_t yf;
            memset(&ef, 0, sizeof ef);
            memset(&yf, 0, sizeof yf);
            esc_publish(&ef);
            yge_publish(&yf);
            if (asked != now) {
                CHECK_EQ(ef.answer_id, e_id);
                CHECK_EQ(ef.answer, PAGE_REQ_START_MOVED);
                CHECK_EQ(yf.answer_id, y_id);
                CHECK_EQ(yf.answer, PAGE_REQ_START_MOVED);
            } else {
                CHECK(ef.answer_id != e_id
                      || ef.answer != PAGE_REQ_START_MOVED);
                CHECK(yf.answer_id != y_id
                      || yf.answer != PAGE_REQ_START_MOVED);
            }
        }
    }
}

/* An error since the press and another port as well: the error is named. */
TEST_CASE(an_error_is_named_before_a_moved_port)
{
    static esc_prog_feed_t ef;
    static yge_prog_feed_t yf;
    bench();
    kst(true);
    target(2);
    atomic_store(&s_errors_found, 1u);
    kst_commands();
    CHECK_EQ(kst_fed()->answer_id, g_id);
    CHECK_EQ(kst_fed()->answer, KST_LINK_START_ERROR);
    target(1);
    hitec(HITEC_PROG_CMD_OPEN);
    target(2);
    hitec_commands();
    CHECK_EQ(hitec_fed()->answer_id, g_id);
    CHECK_EQ(hitec_fed()->answer, HITEC_LINK_START_ERROR);
    g_esc_k = g_yge_k = 2u;
    esc_open(0u);
    g_esc_k = 0u;                   /* the bench's page again, for the feed */
    memset(&ef, 0, sizeof ef);
    esc_publish(&ef);
    CHECK_EQ(ef.answer_id, g_id);
    CHECK_EQ(ef.answer, PAGE_REQ_START_ERROR);
    yge_open(0u);
    g_yge_k = 0u;
    memset(&yf, 0, sizeof yf);
    yge_publish(&yf);
    CHECK_EQ(yf.answer_id, g_id);
    CHECK_EQ(yf.answer, PAGE_REQ_START_ERROR);
    CHECK_EQ(g.starts, 0u);
    CHECK_EQ(g.node, 0u);
    /* One for a node port goes to the node half, which names it. */
    esc_open(1u);
    yge_open(1u);
    CHECK_EQ(g.node, 2u);
    atomic_store(&s_errors_found, 0u);
}

/* The node half answered a CONNECT with the target back on the bench: the
 * model reads that answer, and not one older than the bench's own. */
TEST_CASE(the_nodes_answer_reaches_the_model_on_a_bench_target)
{
    bench();
    kst(true);
    kst_commands();
    hitec(HITEC_PROG_CMD_OPEN);
    hitec_commands();
    g_pub.kst_answer_id = g_pub.ht_answer_id = g_id + 1u;
    g_pub.kst_answer = (uint8_t)KST_LINK_START_MOVED;
    g_pub.ht_answer = (uint8_t)HITEC_LINK_START_MOVED;
    CHECK_EQ(kst_fed()->answer_id, g_id + 1u);
    CHECK_EQ(kst_fed()->answer, KST_LINK_START_MOVED);
    CHECK_EQ(hitec_fed()->answer_id, g_id + 1u);
    CHECK_EQ(hitec_fed()->answer, HITEC_LINK_START_MOVED);
    g_pub.kst_answer_id = g_pub.ht_answer_id = g_id - 2u;
    CHECK_EQ(kst_fed()->answer, KST_LINK_START_OK);
    CHECK_EQ(hitec_fed()->answer, HITEC_LINK_START_OK);
    g_id += 2u;
}

int main(void)
{
    RUN(a_connect_with_the_target_unchanged_goes_out_in_the_same_pass);
    RUN(a_connect_whose_target_moved_powers_nothing_and_is_answered_moved);
    RUN(a_bench_port_bound_to_another_pin_since_is_moved);
    RUN(an_abort_follows_the_session_and_not_the_target);
    RUN(a_stop_ends_a_session_whatever_the_target_is);
    RUN(an_esc_wire_and_a_yge_open_go_to_the_port_picked);
    RUN(an_error_is_named_before_a_moved_port);
    RUN(the_nodes_answer_reaches_the_model_on_a_bench_target);
    return test_summary("panel_prog_order");
}
