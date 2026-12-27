/**
 * @file panel_snode.c
 * @brief LIVE, SWEEP and RUDDER on a servo node port, on the panel; see
 *        panel_snode.h.
 *
 * Two hand-overs under one lock: the frame task's commands in a ring of
 * SNODE_Q (8) with the DISARM owed past it and the SOURCE BENCH asks; the
 * session's published state back.  The session itself is the `blec`
 * task's alone.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_control_settings.h"
#include "panel_snode.h"

#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"

#include "panel_rio.h"
#include "panel_rio_prog.h"
#include "panel_srv.h"
#include "panel_time.h"
#include "panel_touch.h"
#include "rcnode.h"
#include "servo_node_drive.h"
#include "servo_node_link.h"
#include "servo_node_runs.h"
#include "servo_node_target.h"
#include "servo_screen.h"
#include "touch_loss.h"
#include "ui_text.h"
#include "ui_screen.h"

/** @brief The console lines' tag. */
static const char *TAG = "snode";

/** @brief Commands the ring holds. */
#define SNODE_Q 8u

/** @brief One command for the node and what goes with it. */
typedef struct {
    servo_cmd_t cmd;    /**< the screen's command */
    uint8_t     port;   /**< the target's node port, 1 to 9 */
    snl_range_t range;  /**< the port's channel range, from the snapshot */
    uint32_t    loss_gen; /**< the render loop's gestures dropped, at the post */
    uint32_t    consumed; /**< the last touch event it had taken, then */
    uint32_t    seq;      /**< panel_srv_stop_seq() before it was asked */
    uint32_t    pumps;    /**< the control task's drains then (s_pumps) */
    uint32_t    at_ms;    /**< when */
} snode_item_t;

/** @brief The session as the frame task reads it. */
typedef struct {
    uint8_t  st;         /**< snl_state_t */
    uint8_t  port;       /**< its port */
    uint32_t refused;    /**< the last refused ARM's stamp */
    uint32_t refusals;   /**< refusals, counted */
    uint16_t start_seq;  /**< the last sweep start acknowledged */
    uint32_t start_ms;   /**< its curve's phase 0 */
    uint8_t  start_from; /**< servo_sweep_from_t */
    uint32_t starts;     /**< starts, counted */
    uint16_t pause_seq;  /**< the last HOLD acknowledged */
    uint32_t kept_ms;    /**< its phase */
    uint32_t helds;      /**< HOLDs, counted */
    uint32_t moved;      /**< orders refused as their target moved, counted */
    uint32_t moved_drives; /**< those that are no ARM */
    bool     other;      /**< the last was for another port than the ARMED one */
} snode_pub_t;

static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED; /**< guards the hand-overs */
static snode_item_t  s_q[SNODE_Q];  /**< the ring */
static unsigned      s_head;        /**< the next to take */
static unsigned      s_n;           /**< held */
static bool          s_taken;       /**< one was taken since s_pub was published */
static bool          s_disarm_owed; /**< a DISARM the ring had no room for */
static uint8_t       s_disarm_port; /**< its port */
static uint16_t      s_source;      /**< SOURCE BENCH owed: bit k-1 port k */
static snode_pub_t   s_pub;         /**< the session, published by `blec` */

static snl_t         s_l;           /**< the session, `blec`'s own */
static uint8_t       s_was;         /**< its state as last logged */
static uint32_t      s_moved;       /**< snode_pub_t moved, `blec`'s own */
static bool          s_other;       /**< snode_pub_t other, its own */
static uint32_t      s_moved_drives; /**< snode_pub_t moved_drives, its own */

static snode_pub_t   s_seen;        /**< the frame task's copy */
static uint32_t      s_refusals_told; /**< refusals the screen was told */
static uint32_t      s_starts_told; /**< starts the screen was told */
static uint32_t      s_helds_told;  /**< HOLDs the screen was told */
static uint32_t      s_moved_told;  /**< moved orders the band was told */
static uint32_t      s_moved_drives_told; /**< drives among them, the screen */

/**
 * @brief The node port a command goes to.
 *
 * An ARM goes to the one it was pressed for (servo_cmd_t at).  What stops or
 * lets go goes to the session, while it or an order for it lives, whatever
 * the target is by now.  So does a drive while the session is ARMED: one
 * pressed for another output is refused there and stops the sweep that runs
 * (moved_refused()).
 * @param sv The command.
 * @return 1 to 9; 0 for the bench alone.
 */
static unsigned port_for(const servo_cmd_t *sv)
{
    taskENTER_CRITICAL(&s_mux);
    const bool live = s_pub.st != (uint8_t)SNL_IDLE || s_n > 0u
                      || s_taken;
    const bool armed = s_pub.st == (uint8_t)SNL_ARMED;
    const uint8_t port = s_pub.port;
    taskEXIT_CRITICAL(&s_mux);
    if (sv->kind == SERVO_CMD_ARM
        || !(servo_cmd_targets(sv) ? armed : live)) {
        return sv->kind == SERVO_CMD_DISARM && sv->at.node == 0u
                   ? servo_node_target() : sv->at.node;
    }
    /* No session yet: the order's port, any for what names none. */
    return port != 0u ? port : sv->at.node != 0u ? sv->at.node : 1u;
}

bool panel_snode_route(const servo_cmd_t *sv, uint32_t loss_gen,
                       uint32_t consumed, uint32_t seq)
{
    const unsigned k = sv != NULL ? port_for(sv) : 0u;
    if (k == 0u) {
        return false;
    }
    bool refused = false;
    if (sv->kind == SERVO_CMD_SWEEP && !sv->resume) {
        const char *why = servo_node_drive_sweep_refusal(sv->sweep_mhz);
        if (why != NULL) {
            /* The refused curve still goes to the session: it stops the
             * curve running there (snl_post()). */
            ui_router_set_alert(why);
            servo_screen_sweep_refused();
            refused = true;
        }
    }
    snode_item_t it;
    memset(&it, 0, sizeof(it));
    it.cmd = *sv;
    it.port = (uint8_t)k;
    it.loss_gen = loss_gen;
    it.consumed = consumed;
    it.seq = seq;
    it.pumps = atomic_load(&s_pumps);
    it.at_ms = now_ms();
    /* The slot's range; a run's programming port and its pulses. */
    snd_chan_t ch;
    if (servo_node_runs_chan(k, &ch) == SND_OK) {
        it.range.ok = true;
        it.range.min_us = ch.min_us;
        it.range.max_us = ch.max_us;
        it.range.pport = ch.pport;
    }
    bool queued = false;
    taskENTER_CRITICAL(&s_mux);
    if (s_n < SNODE_Q) {
        s_q[(s_head + s_n) % SNODE_Q] = it;
        ++s_n;
        queued = true;
    } else if (snl_full_ring_disarms(sv, refused)) {
        /* No room for a DISARM, or for a command that stops or holds a
         * sweep: the session ends instead (SAFE to the node). */
        s_disarm_owed = true;
        s_disarm_port = (uint8_t)k;
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!queued && sv->kind == SERVO_CMD_ARM) {
        servo_screen_arm_refused(sv->ask);   /* no room: nothing asked */
    }
    if (!queued && !snl_full_ring_disarms(sv, refused)) {
        ESP_LOGW(TAG, "queue full: command %d dropped", (int)sv->kind);
    }
    /* What stops or lets go and was pressed for the bench stops the bench as
     * well: it applies to whatever is on. */
    return servo_cmd_targets(sv)
           || (sv->kind != SERVO_CMD_DISARM && sv->at.node != 0u);
}

bool panel_snode_watched(void)
{
    taskENTER_CRITICAL(&s_mux);
    const uint8_t st = s_pub.st;
    const bool owed = s_disarm_owed || s_n > 0u || s_taken;
    taskEXIT_CRITICAL(&s_mux);
    return snl_watched(st) || owed || panel_srv_test_watched();
}

bool panel_snode_armed(bool local)
{
    return snl_servo_armed(local, servo_node_target(), s_seen.st);
}

void panel_snode_frame(void)
{
    rio_snap_t snap;
    panel_rio_snapshot(&snap);
    servo_node_drive_set_snap(&snap, now_ms());
    const uint16_t src = servo_node_drive_take_source();
    taskENTER_CRITICAL(&s_mux);
    s_seen = s_pub;
    s_source |= src;
    taskEXIT_CRITICAL(&s_mux);
    if (s_seen.refusals != s_refusals_told) {
        s_refusals_told = s_seen.refusals;
        servo_screen_arm_refused(s_seen.refused);
    }
    if (s_seen.starts != s_starts_told) {
        s_starts_told = s_seen.starts;
        servo_screen_sweep_started(s_seen.start_seq,
                                   now_ms() - s_seen.start_ms,
                                   (servo_sweep_from_t)s_seen.start_from, 0u);
    }
    if (s_seen.helds != s_helds_told) {
        s_helds_told = s_seen.helds;
        servo_screen_sweep_held(s_seen.pause_seq, s_seen.kept_ms);
    }
    if (s_seen.moved_drives != s_moved_drives_told) {
        s_moved_drives_told = s_seen.moved_drives;
        servo_screen_drive_refused();
    }
    if (s_seen.moved != s_moved_told) {
        s_moved_told = s_seen.moved;
        ui_router_set_alert(s_seen.other ? TR(ORDER_OTHER_PORT)
                                         : TR(ORDER_MOVED));
    }
    servo_screen_node_frame();
}

/**
 * @brief The session's state to the console when it moved.
 */
static void log_state(void)
{
    if (s_l.st == s_was) {
        return;
    }
    if (s_l.st == (uint8_t)SNL_IDLE) {
        ESP_LOGI(TAG, "S%u run ended (%u)", (unsigned)s_l.port,
                 (unsigned)s_l.end);
    } else {
        ESP_LOGI(TAG, "S%u run %s", (unsigned)s_l.port,
                 s_l.st == (uint8_t)SNL_ARMED ? "ARMED" : "ARM asked");
    }
    s_was = s_l.st;
}

/**
 * @brief The ring's next command, taken off it.  An ARM stays in it, and
 *        what follows it, until the control task has drained the touch
 *        driver's queue once since its post (arm_pump_judge()): 5ms to 10ms.
 *        `blec` task, the ring's one reader.
 * @param out   Receives the command.
 * @param judge Receives ARM_PUMP_GO, ARM_PUMP_OUT for an ARM to refuse, or
 *              ARM_PUMP_WAIT with an ARM left in the ring.
 * @return true with a command taken.
 */
static bool ring_take(snode_item_t *out, arm_pump_t *judge)
{
    *judge = ARM_PUMP_GO;
    bool off = false;
    taskENTER_CRITICAL(&s_mux);
    const bool have = s_n > 0u;
    if (have) {
        *out = s_q[s_head];
        off = s_disarm_owed;
        for (unsigned i = 1u; i < s_n; ++i) {
            off = off || s_q[(s_head + i) % SNODE_Q].cmd.kind == SERVO_CMD_DISARM;
        }
    }
    taskEXIT_CRITICAL(&s_mux);
    if (!have) {
        return false;
    }
    if (out->cmd.kind == SERVO_CMD_ARM) {
        *judge = arm_pump_judge(out->pumps, atomic_load(&s_pumps),
                                now_ms() - out->at_ms, off);
        if (*judge == ARM_PUMP_WAIT) {
            return false;
        }
    }
    taskENTER_CRITICAL(&s_mux);
    s_head = (s_head + 1u) % SNODE_Q;
    --s_n;
    s_taken = true;
    taskEXIT_CRITICAL(&s_mux);
    return true;
}

/**
 * @brief Refuse an order whose target is another one than at its press
 *        (servo_cmd_targets()), and a drive for another output than the
 *        ARMED session's: an ARM asks no card, a drive moves nothing, and
 *        while a curve runs it becomes the HOLD that stops it.
 * @param it The order; one refused comes back as the HOLD.
 * @param c  The controller: the node's board.
 * @return true when nothing of it is posted.
 */
static bool moved_refused(snode_item_t *it, const srv_node_t *c)
{
    const order_target_t to = servo_order_at(
        control_servo_target(),
        c->have_frame ? c->frame.board : (uint8_t)0u);
    const bool arm = it->cmd.kind == SERVO_CMD_ARM;
    const bool armed = s_l.st == (uint8_t)SNL_ARMED;
    const bool moved = order_target_moved(&it->cmd.at, &to);
    const bool other = !arm && armed && it->cmd.at.node != s_l.port;
    if (!servo_cmd_targets(&it->cmd) || !(moved || other)) {
        return false;
    }
    s_other = other && !moved;
    ++s_moved;
    ESP_LOGW(TAG, "command %d for S%u refused: the target moved",
             (int)it->cmd.kind, (unsigned)it->port);
    if (arm) {
        snl_refuse(&s_l, it->cmd.ask);
        return true;
    }
    ++s_moved_drives;
    it->cmd.kind = SERVO_CMD_HOLD;
    return s_l.drv != (uint8_t)SNL_DRV_SWEEP;
}

void panel_snode_blec(srv_node_t *c, uint32_t now)
{
    arm_pump_t judge;
    snode_item_t it;
    while (ring_take(&it, &judge)) {
        /* An ARM asked before a stop, an error, a dropped gesture or a loss
         * notice the render loop had not taken is refused here as the
         * control task refuses a local one: no card, the screen told. */
        const bool stale = it.cmd.kind == SERVO_CMD_ARM
                           && it.seq != panel_srv_stop_seq();
        if (judge == ARM_PUMP_OUT || stale
            || !snl_touch_ok(&it.cmd, it.loss_gen, atomic_load(&s_loss_gen),
                             atomic_load(&s_pump_notice), it.consumed)) {
            ESP_LOGW(TAG, "ARM refused: %s",
                     judge == ARM_PUMP_OUT ? "a DISARM behind it, or no drain "
                                             "of the touch queue"
                     : stale ? "a stop or an error came after it"
                             : "a touch loss");
            snl_refuse(&s_l, it.cmd.ask);
            continue;
        }
        if (moved_refused(&it, c)) {
            continue;
        }
        snl_set_range(&s_l, &it.range);
        snl_post(&s_l, &it.cmd, it.port, c, now);
    }
    bool disarm = false;
    uint8_t port = 0u;
    uint16_t src = 0u;
    taskENTER_CRITICAL(&s_mux);
    /* Behind an ARM that waits: the next poll refuses that first. */
    if (judge != ARM_PUMP_WAIT) {
        disarm = s_disarm_owed;
        port = s_disarm_port;
        s_disarm_owed = false;
    }
    src = s_source;
    s_source = 0u;
    taskEXIT_CRITICAL(&s_mux);
    if (disarm) {
        const servo_cmd_t off = { .kind = SERVO_CMD_DISARM };
        snl_post(&s_l, &off, port, c, now);
    }
    if (src != 0u && !srv_node_source(c, src, RCNODE_SSRC_BENCH)) {
        ESP_LOGW(TAG, "SOURCE BENCH 0x%03X not taken", (unsigned)src);
    }
    uint32_t seq = 0u;
    const uint8_t pst = panel_rio_prog_pulse_state(&seq);
    snl_pulse_state(&s_l, seq, pst);
    snl_step(&s_l, c, now);
    rio_pulse_ask_t ask;
    snl_pulse(&s_l, &ask);
    panel_rio_prog_pulse(&ask);
    log_state();
    const snode_pub_t p = {
        .st = s_l.st, .port = s_l.port, .refused = s_l.refused,
        .refusals = s_l.refusals, .start_seq = s_l.start_seq,
        .start_ms = s_l.start_ms, .start_from = s_l.start_from,
        .starts = s_l.starts, .pause_seq = s_l.pause_seq,
        .kept_ms = s_l.kept_ms, .helds = s_l.helds,
        .moved = s_moved, .moved_drives = s_moved_drives,
        .other = s_other,
    };
    taskENTER_CRITICAL(&s_mux);
    s_pub = p;
    s_taken = false;
    taskEXIT_CRITICAL(&s_mux);
}
