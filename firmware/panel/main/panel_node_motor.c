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
#include "panel_control_settings.h"
#include "panel_node_motor.h"

#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#include "arming.h"
#include "bench_state.h"
#include "esc_stick_panel.h"
#include "link_page_ids.h"
#include "link_pages_bench.h"
#include "link_pages_control.h"
#include "link_pages_identity.h"
#include "link_pages_outputs.h"
#include "link_pages_status.h"
#include "motor_screen.h"
#include "node_motor.h"
#include "outputs_node.h"
#include "outputs.h"
#include "panel.h"
#include "panel_arm.h"
#include "panel_bench.h"
#include "panel_pair.h"
#include "panel_poll.h"
#include "panel_rio.h"
#include "settings.h"
#include "ui_text.h"
#include "link_msg.h"

/** @brief The console lines' tag. */
static const char *TAG = "nmot";

/* Frame task to the others. */
static atomic_uint s_nm_live;     /**< where the motors read now: nmot_target_t
                                       << 16 | the node's throttle outputs */
static atomic_uint s_nm_board;    /**< the node IOmcu's board, 0 not known */
static atomic_bool s_nm_pw_fresh; /**< a current rail packet */
static atomic_uint s_nm_bec;      /**< its BEC bits */

/** @brief s_nm_run: an ARM on the node is held. */
#define RUN_HELD 0x10000u

/* Control task to `blec` and the frame task. */
static atomic_uint s_nm_run;      /**< the run held: RUN_HELD | its outputs, 0 none */
static atomic_bool s_nm_entry;    /**< its first throttle is a wanted one */
static atomic_bool s_nm_drives;   /**< the run drives the node's throttle */
static atomic_uint s_nm_thr;      /**< its THROTTLE */
static atomic_bool s_nm_want;     /**< the BENCH subscription is wanted */

/* The frame task to the control task. */
static atomic_uint s_nm_offs;     /**< nmot_off_t's hits, bit 0 the last one new */

/* `blec` to the others. */
static atomic_bool s_nm_bonded;   /**< the link to the node is bonded */
static atomic_uint s_nm_refused;  /**< THROTTLEs of a run the node refused, counted */
static atomic_bool s_nm_waits;    /**< the throttle asked waits for 0 */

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
static nmot_run_t  s_nm_hold;     /**< the run, from its ARM to its end */
static atomic_uint s_nm_errors;   /**< failed runs, counted */
static atomic_uint s_nm_err;      /**< the last failure, nmot_err_t */

/**
 * @brief Where the run's motors are: a run held keeps its place, else as
 *        the outputs read now.  Any task.
 * @param mask Receives the node's outputs; NULL for none.
 * @return The target.
 */
static nmot_target_t place_now(uint16_t *mask)
{
    const unsigned run = atomic_load(&s_nm_run);
    const unsigned v = run != 0u ? run : atomic_load(&s_nm_live);
    if (mask != NULL) {
        *mask = (uint16_t)(v & 0xFFFFu);
    }
    return run != 0u ? NMOT_NODE : (nmot_target_t)(v >> 16);
}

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
                       atomic_load(&s_nm_run) != 0u, now)) {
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
 *        NMOT_POLES_RETRY_MS after the last write; never while a run is
 *        held.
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
    if (hold || !up || !after || atomic_load(&s_nm_run) != 0u || s_ep_busy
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
    /* As it reads now, always: a run held keeps its own (place_now()), and
     * the control task judges it against this one (nmot_run_step()). */
    atomic_store(&s_nm_live,
                 ((unsigned)nmot_target(local, known ? mask : 0u) << 16)
                     | (known ? mask : 0u));
    atomic_store(&s_nm_board, known ? snap.id[LINK_ID_HARDWARE] : 0u);
    uint16_t shown = 0u;
    const nmot_target_t target = place_now(&shown);
    static nmot_off_t off;      /* the frame task's only */
    if (v != NULL && v->fresh) {
        const nmot_off_in_t oi = {
            .offs = v->node_offs,
            .rail = (v->f.flags & RCNODE_SF_RAIL) != 0u,
            .port_on = v->f.port_on,
            .mask = shown,
            .known = known,
            .up = atomic_load(&s_nm_thr) != 0u,
        };
        const bool recent = nmot_off_step(&off, &oi, now);
        atomic_store(&s_nm_offs, (off.hits << 1) | (recent ? 1u : 0u));
    }
    atomic_store(&s_nm_pw_fresh, v != NULL && v->pw_fresh);
    atomic_store(&s_nm_bec, v != NULL ? v->pw.bec : 0u);
    motor_screen_set_node(shown, (uint8_t)target);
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

void panel_node_motor_blec(srv_thr_t *t, bool bonded,
                           const rcnode_srv_win_t *win, uint32_t now)
{
    atomic_store(&s_nm_bonded, bonded);
    srv_thr_want(t, atomic_load(&s_nm_want));
    const unsigned run = atomic_load(&s_nm_run);
    srv_thr_entry(t, atomic_load(&s_nm_entry));
    srv_thr_set(t, run != 0u && atomic_load(&s_nm_drives),
                (uint16_t)(run & 0xFFFFu), (uint16_t)atomic_load(&s_nm_thr));
    if (win != NULL) {
        srv_thr_op(t, win->op_seq, win->op, win->op_res, win->op_why);
    }
    atomic_store(&s_nm_refused, t->refusals);
    atomic_store(&s_nm_waits, srv_thr_waits(t));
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
    const nmot_target_t t = place_now(NULL);
    return t == NMOT_NODE || t == NMOT_BOTH;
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

/** @brief Control task: the run held, to the other tasks. */
static void run_publish(void)
{
    atomic_store(&s_nm_entry, s_nm_hold.held && s_nm_hold.entry);
    atomic_store(&s_nm_run, s_nm_hold.held ? RUN_HELD | s_nm_hold.mask : 0u);
}

bool panel_node_motor_arm(const motor_cmd_t *mc)
{
    const uint32_t ask = mc->ask;
    uint16_t mask = 0u;
    const nmot_target_t target = place_now(&mask);
    const nmot_route_t route = nmot_route((nmot_target_t)mc->target,
                                          mc->node_mask, target, mask);
    if (route == NMOT_ROUTE_MOVED) {
        ESP_LOGW(TAG, "ARM refused: target %u outputs 0x%03X as pressed, "
                      "%u 0x%03X now",
                 (unsigned)mc->target, (unsigned)mc->node_mask,
                 (unsigned)target, (unsigned)mask);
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
        .mask = mask,
        .pw_fresh = atomic_load(&s_nm_pw_fresh),
        .bec = (uint16_t)atomic_load(&s_nm_bec),
        .src_node = control_settings()->i228_node,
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
    const pair_why_t took = panel_pair_arm_run(&need, ask);
    if (took == PAIR_OK || took == PAIR_WAITING) {
        /* In the pass that takes it: no pass sees a run without its place. */
        nmot_run_take(&s_nm_hold, mask, mc->entry);
        run_publish();
    }
    return true;
}

void panel_node_motor_service(void)
{
    const unsigned live = atomic_load(&s_nm_live);
    uint16_t regs[LINK_BN_COUNT];
    uint32_t now = 0u;
    const unsigned offs = atomic_load(&s_nm_offs);
    nmot_run_in_t in = {
        .st = panel_pair_run_state(),
        .bonded = atomic_load(&s_nm_bonded),
        .may = !arming_stopped(&s_arm) && !panel_disarm_pending(),
        .armed = outputs_armed(&s_out),
        .target = (nmot_target_t)(live >> 16),
        .mask = (uint16_t)(live & 0xFFFFu),
        .thr = s_throttle_hundredths,
        .refusals = atomic_load(&s_nm_refused),
        .waits = atomic_load(&s_nm_waits),
        .offs = offs >> 1,
        .off_new = (offs & 1u) != 0u,
    };
    in.have = page_now(&now, regs, &in.age_ms, NULL);
    nmot_run_out_t out;
    nmot_run_step(&s_nm_hold, &in, now, &out);
    atomic_store(&s_nm_thr, out.thr);
    atomic_store(&s_nm_drives, out.drives);
    run_publish();
    atomic_store(&s_nm_want, place_now(NULL) == NMOT_NODE);
    if (out.err != NMOT_ERR_NONE) {
        ESP_LOGE(TAG, "the run on the node ends: error %d, target %u 0x%03X "
                      "now", (int)out.err, (unsigned)in.target,
                 (unsigned)in.mask);
        atomic_store(&s_nm_err, (unsigned)out.err);
        atomic_fetch_add(&s_nm_errors, 1u);
    }
    if (out.to_zero) {
        control_alert(ui_tr(nmot_zero_text(&s_nm_hold)));
    }
}

void panel_node_motor_bench(bench_state_t *b)
{
    if (b == NULL || place_now(NULL) != NMOT_NODE) {
        return;
    }
    uint16_t regs[LINK_BN_COUNT];
    uint32_t age = 0u;
    const bool have = page_now(NULL, regs, &age, NULL);
    const bool src = control_settings()->i228_node;
    nmot_bench(b, have ? regs : NULL, age, src);
    bool clipped = false;
    uint32_t clip_age = 0u;
    const bool clip = clip_now(&clipped, &clip_age);
    nmot_clip(b, src, clip, clipped, clip_age);
}

uint16_t panel_node_motor_log_ports(void)
{
    uint16_t mask = 0u;
    return place_now(&mask) == NMOT_NODE ? mask : 0u;
}

uint32_t panel_node_motor_errors(void)
{
    return (uint32_t)atomic_load(&s_nm_errors);
}

const char *panel_node_motor_alert(void)
{
    switch ((nmot_err_t)atomic_load(&s_nm_err)) {
    case NMOT_ERR_BONDED: return TR(NMOT_ERR_BOND);
    case NMOT_ERR_AWAY:   return TR(NMOT_ERR_GONE);
    case NMOT_ERR_THR:    return TR(NMOT_ERR_REFUSED);
    case NMOT_ERR_GAP:
    case NMOT_ERR_NONE:
    default:              return TR(NMOT_ERR_STALE);
    }
}
