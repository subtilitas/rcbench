/**
 * @file panel_node_motor.c
 * @brief MOTOR & ESC on the servo node's outputs on the panel
 *        (panel_node_motor.h).
 *
 * The hand-overs between the tasks are atomics, and the BENCH page under
 * its own lock.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_node_motor.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#include "arming.h"
#include "esc_stick_panel.h"
#include "motor_screen.h"
#include "node_motor.h"
#include "outputs_node.h"
#include "outputs.h"
#include "panel.h"
#include "panel_pair.h"
#include "panel_rio.h"
#include "settings.h"
#include "ui_text.h"

/** @brief The console lines' tag. */
static const char *TAG = "nmot";

/** @brief INA228 SOURCE's option SERVO NODE, the third of `i228_src`. */
#define I228_SRC_SERVO_NODE 2

/* Frame task to the others. */
static atomic_uint s_nm_target;   /**< nmot_target_t */
static atomic_uint s_nm_mask;     /**< the node's throttle outputs */
static atomic_uint s_nm_board;    /**< the node IOmcu's board, 0 not known */
static atomic_bool s_nm_pw_fresh; /**< a current rail packet */
static atomic_uint s_nm_bec;      /**< its BEC bits */

/* Control task to `blec`. */
static atomic_bool s_nm_drives;   /**< the run drives the node's throttle */
static atomic_uint s_nm_thr;      /**< its THROTTLE */
static atomic_bool s_nm_want;     /**< the BENCH subscription is wanted */

/* `blec` to the others. */
static atomic_bool s_nm_bonded;   /**< the link to the node is bonded */

/* `blec` to the control task, under s_mux. */
static portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards s_page */
static bool        s_nm_have;                 /**< s_nm_regs holds a page */
static uint16_t    s_nm_regs[LINK_BN_COUNT];  /**< the node's BENCH page */
static uint32_t    s_nm_page_at;              /**< arrival minus its age */
static uint32_t    s_nm_pages;                /**< pages taken, counted */
static bool        s_nm_clip_have;            /**< a clip bit of the node */
static bool        s_nm_clip;                 /**< it */
static uint32_t    s_nm_clip_at;              /**< arrival minus its age */

/* The pole count's write to the node: the frame task's, its end from
 * `rio`. */
static nmot_poles_t s_nm_poles;     /**< the write, frame task */
static atomic_int  s_nm_poles_end;  /**< 0 none, 1 acknowledged, 2 not */
static atomic_bool s_nm_poles_ok;   /**< the node took the count in force */

/* The node IOmcu's uptime, for its restarts: the frame task's, its read
 * from `rio`. */
static nmot_boot_t s_boot;          /**< the tracker, frame task */
static uint32_t    s_boot_gen;      /**< the snapshot link it is of */
static bool        s_up_busy;       /**< a read on its way */
static uint32_t    s_up_ms;         /**< when it went */
static atomic_bool s_up_end;        /**< the read ended */
static atomic_bool s_up_ok;         /**< with an uptime */
static atomic_uint s_up_val;        /**< it, ms */
static atomic_uint s_up_at;         /**< when it came, ms */

/* The throttle endpoints' write to the node: the frame task's, its end
 * from `rio`. */
static bool        s_ep_busy;       /**< a write on its way */
static bool        s_ep_any;        /**< a write went */
static uint32_t    s_ep_ms;         /**< when */
static atomic_bool s_ep_end;        /**< the write ended */
static atomic_bool s_nm_ep_ok;      /**< the snapshot holds Idle and Full */

/* The control task's own. */
static nmot_gap_t  s_nm_gap;      /**< the run's gaps */
static nmot_bond_t s_nm_bond;     /**< the run's bond */
static atomic_uint s_nm_errors;   /**< failed runs, counted */
static atomic_bool s_nm_err_bond; /**< the last failure was the bond's */

/**
 * @brief The node's BENCH page as `blec` last published it.
 * @param now   Receives the clock, read with the page: `blec` stamps it, and a
 *              stamp after an earlier clock would read as 49.7 days old;
 *              NULL for none.
 * @param regs  Receives it, LINK_BN_COUNT registers.
 * @param age   Receives its age.
 * @param pages Receives the pages taken, counted; NULL for none.
 * @return true with one.
 */
static bool page_now(uint32_t *now, uint16_t *regs, uint32_t *age,
                     uint32_t *pages)
{
    taskENTER_CRITICAL(&s_mux);
    const bool have = s_nm_have;
    memcpy(regs, s_nm_regs, sizeof(s_nm_regs));
    const uint32_t at = s_nm_page_at;
    const uint32_t n = s_nm_pages;
    const uint32_t t = now_ms();
    taskEXIT_CRITICAL(&s_mux);
    if (now != NULL) {
        *now = t;
    }
    *age = have ? (uint32_t)(t - at) : UINT32_MAX;
    if (pages != NULL) {
        *pages = n;
    }
    return have;
}

/**
 * @brief The pole count's write ended, on `rio`.
 * @param ctx Unused.  @param req The request.  @param res Its result.
 */
static void poles_end(void *ctx, const rio_req_t *req, const rio_res_t *res)
{
    (void)ctx;
    (void)req;
    const bool ack = res->status == SRV_TUN_DONE && res->done == 1u
                     && res->reply[0].op == LINK_OP_ACK;
    atomic_store(&s_nm_poles_end, ack ? 1 : 2);
}

/**
 * @brief The uptime read ended, on `rio`.
 * @param ctx Unused.  @param req The request.  @param res Its result.
 */
static void uptime_end(void *ctx, const rio_req_t *req, const rio_res_t *res)
{
    (void)ctx;
    (void)req;
    const bool ok = res->status == SRV_TUN_DONE && res->done == 1u
                    && res->reply[0].op == LINK_OP_DATA;
    if (ok) {
        atomic_store(&s_up_val, (unsigned)res->reply[0].regs[0]
                                | ((unsigned)res->reply[0].regs[1] << 16));
        atomic_store(&s_up_at, now_ms());
    }
    atomic_store(&s_up_ok, ok);
    atomic_store(&s_up_end, true);
}

/**
 * @brief The node IOmcu's STATUS UPTIME every NMOT_BOOT_READ_MS while a
 *        run's motors are on the node, into the restart tracker; a new
 *        link starts it again.
 * @param snap The snapshot.  @param up The node's IOmcu answers for a run.
 * @param now  The clock.
 */
static void boot_sync(const rio_snap_t *snap, bool up, uint32_t now)
{
    if (snap->gen != s_boot_gen) {
        s_boot_gen = snap->gen;
        nmot_boot_init(&s_boot);
    }
    if (atomic_exchange(&s_up_end, false)) {
        s_up_busy = false;
        if (atomic_load(&s_up_ok)) {
            (void)nmot_boot_feed(&s_boot, (uint32_t)atomic_load(&s_up_val),
                                 (uint32_t)atomic_load(&s_up_at));
        }
    }
    if (!up || s_up_busy || (uint32_t)(now - s_up_ms) < NMOT_BOOT_READ_MS) {
        return;
    }
    rio_req_t req;
    memset(&req, 0, sizeof(req));
    req.n = 1u;
    req.mode = (uint8_t)RIO_SNAPSHOT;
    req.op[0].page = (uint8_t)LINK_PAGE_STATUS;
    req.op[0].offset = (uint8_t)LINK_ST_UPTIME_MS_LO;
    req.op[0].count = 2u;
    req.done = uptime_end;
    if (panel_rio_submit(&req)) {
        s_up_busy = true;
        s_up_ms = now;
    }
}

/**
 * @brief The motor's pole count to the node's IOmcu through the tunnel,
 *        on each link and IOmcu, on each change, again after a failure
 *        (nmot_poles_due()).
 * @param snap The snapshot.  @param up The node's IOmcu answers for a run.
 * @param now  The clock.
 */
static void poles_sync(const rio_snap_t *snap, bool up, uint32_t now)
{
    const int end = atomic_exchange(&s_nm_poles_end, 0);
    if (end != 0) {
        nmot_poles_done(&s_nm_poles, end == 1);
    }
    const uint16_t poles = (uint16_t)settings_get_int(SET_MOTOR_POLES);
    /* A new link, IOmcu or restart is a new one for the count. */
    const uint32_t gen = nmot_poles_gen(snap->gen, snap->id_gen, &s_boot);
    if (nmot_poles_due(&s_nm_poles, poles, gen, up,
                       atomic_load(&s_nm_drives), now)) {
        rio_req_t req;
        memset(&req, 0, sizeof(req));
        req.n = 1u;
        req.mode = (uint8_t)RIO_SNAPSHOT;   /* a failure goes again */
        req.op[0].write = true;
        req.op[0].page = (uint8_t)LINK_PAGE_CONTROL;
        req.op[0].offset = (uint8_t)LINK_CT_MOTOR_POLES;
        req.op[0].count = 1u;
        req.op[0].regs[0] = poles;
        req.done = poles_end;
        if (panel_rio_submit(&req)) {
            nmot_poles_sent(&s_nm_poles, poles, gen, now);
        }
    }
    atomic_store(&s_nm_poles_ok, nmot_poles_taken(&s_nm_poles, poles, gen)
                                 && nmot_boot_fresh(&s_boot, now_ms()));
}

/**
 * @brief The endpoints' write ended, on `rio`: the next snapshot tells.
 * @param ctx Unused.  @param req The request.  @param res Its result.
 */
static void endpoints_end(void *ctx, const rio_req_t *req,
                          const rio_res_t *res)
{
    (void)ctx;
    (void)req;
    (void)res;
    atomic_store(&s_ep_end, true);
}

/**
 * @brief Idle and Full pulse to every throttle channel of the node while
 *        the snapshot shows one that does not hold them, again
 *        NMOT_POLES_RETRY_MS after the last write; never while the run
 *        drives.
 * @param snap The snapshot.  @param up The node's IOmcu answers for a run.
 * @param now  The clock.
 */
static void endpoints_sync(const rio_snap_t *snap, bool up, uint32_t now)
{
    if (atomic_exchange(&s_ep_end, false)) {
        s_ep_busy = false;
    }
    outputs_node_set_other(s_ep_busy);
    const uint16_t lo = (uint16_t)settings_get_int(SET_OUT_MIN_US);
    const uint16_t hi = (uint16_t)settings_get_int(SET_OUT_MAX_US);
    /* A pass from before a restart tells nothing of the pages now, and
     * its pages are no base for a write. */
    /* Nor does a pass from before a binding write of OUTPUTS ended: the
     * two writes are never built on one reading. */
    const bool after = nmot_boot_after(&s_boot, snap->from_ms)
                       && outputs_node_quiet_since(snap->from_ms);
    const bool hold = up && after && nmot_endpoints_hold(snap, lo, hi);
    atomic_store(&s_nm_ep_ok, hold);
    if (hold || !up || !after || atomic_load(&s_nm_drives) || s_ep_busy
        || (s_ep_any && (uint32_t)(now - s_ep_ms) < NMOT_POLES_RETRY_MS)) {
        return;
    }
    static rio_req_t req;   /* the frame task's only, off its stack */
    memset(&req, 0, sizeof(req));
    for (unsigned p = 0u; p < 2u; ++p) {
        rio_op_t *op = &req.op[req.n];
        if (nmot_endpoints_page(snap, p == 1u, lo, hi, op->regs)) {
            op->write = true;
            op->page = (uint8_t)(p == 1u ? LINK_PAGE_CHAN_CFG_HI
                                         : LINK_PAGE_CHAN_CFG);
            op->count = (uint8_t)LINK_CC_COUNT;
            ++req.n;
        }
    }
    if (req.n == 0u) {
        return;
    }
    req.mode = (uint8_t)RIO_SNAPSHOT;   /* a failure goes again */
    req.done = endpoints_end;
    if (panel_rio_submit(&req)) {
        s_ep_busy = true;
        s_ep_any = true;
        s_ep_ms = now;
    }
    outputs_node_set_other(s_ep_busy);
}

void panel_node_motor_frame(const srv_view_t *v)
{
    static rio_snap_t snap;     /* the frame task's only, off its stack */
    panel_rio_snapshot(&snap);
    /* After the snapshot, which `rio` stamps. */
    const uint32_t now = now_ms();
    bool known = false;
    const uint16_t mask = rio_snap_fresh(&snap, now)
                              ? nmot_node_mask(&snap, &known) : 0u;
    const bool local = atomic_load(&s_throttle_pins) != 0u
                       || motor_dshot_ports() != 0u;
    nmot_target_t target = nmot_target(local, known ? mask : 0u);
    if (atomic_load(&s_nm_drives)) {
        /* A run that drives keeps its outputs: the binding cannot change
         * while ARMED, and a snapshot gone stale is no reason to stop
         * sending its THROTTLE. */
        target = (nmot_target_t)atomic_load(&s_nm_target);
    } else {
        atomic_store(&s_nm_target, (unsigned)target);
        atomic_store(&s_nm_mask, mask);
        atomic_store(&s_nm_board, known ? snap.id[LINK_ID_HARDWARE] : 0u);
    }
    atomic_store(&s_nm_pw_fresh, v != NULL && v->pw_fresh);
    atomic_store(&s_nm_bec, v != NULL ? v->pw.bec : 0u);
    motor_screen_set_node((uint16_t)atomic_load(&s_nm_mask), (uint8_t)target);
    boot_sync(&snap, known && target == NMOT_NODE, now);
    poles_sync(&snap, known && target == NMOT_NODE, now);
    endpoints_sync(&snap, known && target == NMOT_NODE, now);
    /* ESC STICK on a node output counts its beeps from the node's INA228:
     * a page with a current reading, one per 50ms. */
    uint16_t regs[LINK_BN_COUNT];
    uint32_t age = 0u;
    uint32_t pages = 0u;
    uint32_t at_page = 0u;
    const bool have = page_now(&at_page, regs, &age, &pages);
    const bool src = settings_get_int(SET_I228_SRC) == I228_SRC_SERVO_NODE;
    const bool reading = have && src && age < NMOT_PAGE_STALE_MS
                         && nmot_ina228(regs[LINK_BN_FLAGS]);
    esc_stick_panel_set_node(target == NMOT_NODE, reading);
    static uint32_t fed;   /* the frame task's only */
    if (target == NMOT_NODE && have && pages != fed) {
        /* The window number from the page's time on the panel's clock. */
        fed = pages;
        esc_stick_panel_meter(ESC_STICK_PANEL_NODE_CH,
                              (uint16_t)((at_page - age) / ESC_STICK_PANEL_WINDOW_MS),
                              (int32_t)regs[LINK_BN_CURRENT_CA] * 10,
                              reading);
    }
}

void panel_node_motor_blec(srv_thr_t *t, bool bonded, uint32_t now)
{
    atomic_store(&s_nm_bonded, bonded);
    srv_thr_want(t, atomic_load(&s_nm_want));
    srv_thr_set(t, atomic_load(&s_nm_drives),
                (uint16_t)atomic_load(&s_nm_mask),
                (uint16_t)atomic_load(&s_nm_thr));
    uint16_t regs[LINK_BN_COUNT];
    uint32_t age = 0u;
    const bool have = srv_thr_bench(t, now, regs, &age);
    taskENTER_CRITICAL(&s_mux);
    if (have && (!s_nm_have || t->pages != s_nm_pages)) {
        memcpy(s_nm_regs, regs, sizeof(s_nm_regs));
        s_nm_page_at = now - age;
        s_nm_pages = t->pages;
    }
    s_nm_have = have;
    bool clipped = false;
    uint32_t clip_age = 0u;
    s_nm_clip_have = srv_thr_clip(t, now, &clipped, &clip_age);
    s_nm_clip = clipped;
    s_nm_clip_at = now - clip_age;
    taskEXIT_CRITICAL(&s_mux);
}

/**
 * @brief The node INA228's clip bit as `blec` last published it.
 * @param clipped Receives it.
 * @param age     Receives its age; UINT32_MAX without one.
 * @return true with one.
 */
static bool clip_now(bool *clipped, uint32_t *age)
{
    taskENTER_CRITICAL(&s_mux);
    const bool have = s_nm_clip_have;
    *clipped = s_nm_clip;
    const uint32_t at = s_nm_clip_at;
    const uint32_t now = now_ms();   /* after the stamp, as page_now() */
    taskEXIT_CRITICAL(&s_mux);
    *age = have ? (uint32_t)(now - at) : UINT32_MAX;
    return have;
}

bool panel_node_motor_pw_want(void)
{
    return atomic_load(&s_nm_target) == (unsigned)NMOT_NODE
           || atomic_load(&s_nm_target) == (unsigned)NMOT_BOTH;
}

/**
 * @brief An ARM refused: its line in the band, its stamp to the screen.
 * @param t   The line.
 * @param ask The stamp.
 */
static void arm_refuse(ui_text_id_t t, uint32_t ask)
{
    control_alert(ui_tr(t));
    arming_refuse_ask(&s_arm, ask);
}

bool panel_node_motor_arm(const motor_cmd_t *mc)
{
    const uint32_t ask = mc->ask;
    const nmot_target_t target = (nmot_target_t)atomic_load(&s_nm_target);
    const nmot_route_t route =
        nmot_route((nmot_target_t)mc->target, mc->node_mask, target,
                   (uint16_t)atomic_load(&s_nm_mask));
    if (route == NMOT_ROUTE_MOVED) {
        ESP_LOGW(TAG, "ARM refused: target %u outputs 0x%03X as pressed, "
                      "%u 0x%03X now",
                 (unsigned)mc->target, (unsigned)mc->node_mask,
                 (unsigned)target, (unsigned)atomic_load(&s_nm_mask));
        arm_refuse(TX_NMOT_MOVED, ask);
        return true;
    }
    if (route != NMOT_ROUTE_NODE) {
        return false;
    }
    nmot_in_t in = {
        .target = target,
        .bonded = atomic_load(&s_nm_bonded),
        .board = (uint16_t)atomic_load(&s_nm_board),
        .poles = atomic_load(&s_nm_poles_ok),
        .endpoints = atomic_load(&s_nm_ep_ok),
        .mask = (uint16_t)atomic_load(&s_nm_mask),
        .pw_fresh = atomic_load(&s_nm_pw_fresh),
        .bec = (uint16_t)atomic_load(&s_nm_bec),
        .src_node = settings_get_int(SET_I228_SRC) == I228_SRC_SERVO_NODE,
    };
    uint16_t regs[LINK_BN_COUNT];
    in.have_page = page_now(NULL, regs, &in.page_age_ms, NULL);
    in.page_flags = in.have_page ? regs[LINK_BN_FLAGS] : 0u;
    bool clipped = false;
    in.have_clip = clip_now(&clipped, &in.clip_age_ms);
    const nmot_why_t why = nmot_ready(&in);
    if (why != NMOT_OK) {
        ESP_LOGW(TAG, "ARM refused: reason %d", (int)why);
        arm_refuse(nmot_why_text(why), ask);
        return true;
    }
    pair_need_t need;
    nmot_need(&need);
    (void)panel_pair_arm_run(&need, ask);
    return true;
}

void panel_node_motor_service(void)
{
    const bool node = atomic_load(&s_nm_target) == (unsigned)NMOT_NODE;
    atomic_store(&s_nm_want, node);
    const bool bonded = atomic_load(&s_nm_bonded);
    const bool armed = node && panel_pair_run_armed();
    /* The throttle goes on a bonded link only; its end there is an error
     * (nmot_bond_step()). */
    const bool drives = armed && bonded && outputs_armed(&s_out)
                        && !arming_stopped(&s_arm)
                        && !panel_disarm_pending();
    atomic_store(&s_nm_thr, drives ? s_throttle_hundredths : 0u);
    atomic_store(&s_nm_drives, drives);
    uint16_t regs[LINK_BN_COUNT];
    uint32_t age = 0u;
    uint32_t now = 0u;
    const bool have = page_now(&now, regs, &age, NULL);
    if (nmot_bond_step(&s_nm_bond, armed, bonded)) {
        ESP_LOGE(TAG, "the bond to the node ended: the run ends");
        atomic_store(&s_nm_err_bond, true);
        atomic_fetch_add(&s_nm_errors, 1u);
    }
    if (nmot_gap_step(&s_nm_gap, drives, have, age, now)) {
        ESP_LOGW(TAG, "the node's BENCH page stopped: the run ends");
        atomic_store(&s_nm_err_bond, false);
        atomic_fetch_add(&s_nm_errors, 1u);
    }
}

void panel_node_motor_bench(bench_state_t *b)
{
    if (b == NULL || atomic_load(&s_nm_target) != (unsigned)NMOT_NODE) {
        return;
    }
    uint16_t regs[LINK_BN_COUNT];
    uint32_t age = 0u;
    const bool have = page_now(NULL, regs, &age, NULL);
    const bool src = settings_get_int(SET_I228_SRC) == I228_SRC_SERVO_NODE;
    nmot_bench(b, have ? regs : NULL, age, src);
    bool clipped = false;
    uint32_t clip_age = 0u;
    const bool clip = clip_now(&clipped, &clip_age);
    nmot_clip(b, src, clip, clipped, clip_age);
}

uint16_t panel_node_motor_log_ports(void)
{
    return (atomic_load(&s_nm_target) == (unsigned)NMOT_NODE)
               ? (uint16_t)atomic_load(&s_nm_mask) : 0u;
}

uint32_t panel_node_motor_errors(void)
{
    return (uint32_t)atomic_load(&s_nm_errors);
}

const char *panel_node_motor_alert(void)
{
    return atomic_load(&s_nm_err_bond) ? TR(NMOT_ERR_BOND) : TR(NMOT_ERR_STALE);
}
