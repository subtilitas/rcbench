/**
 * @file panel_ang.c
 * @brief The angle node on the panel (panel_ang.h).
 *
 * The `blec` task runs it every 5ms beside the other clients: the queue's
 * values and commands and the Bluetooth state to the controller
 * (panel_ang_blec_poll()), the events the hub routes to it
 * (panel_ang_blec_event()), every action it hands out
 * (panel_ang_blec_step()), then the view is published
 * (panel_ang_blec_publish()).  The first ANGLE NODE ON starts Bluetooth
 * (panel_ble_start()), as the other clients' do.  The RUDDER LENGTH
 * (SET_RUDDER_LEN_MM) goes to the controller with SETUP's values, which
 * sends it to the node (ang_node.h).  A node that asked to be forgotten
 * (its PWR key held 10s) is unbound and the cleared bind kept in SETUP.
 *
 * SPDX-License-Identifier: MIT
 */
#include "panel_ang.h"

#include <math.h>
#include <stdatomic.h>
#include <string.h>

#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

#include "ang_node.h"
#include "imu_sensor.h"
#include "panel.h"
#include "panel_ble.h"
#include "panel_blec.h"
#include "panel_rnode.h"
#include "servo_angle.h"
#include "servo_screen.h"
#include "ui_text.h"
#include "wireless_ang.h"
#include "wireless_node.h"

/** @brief The console lines' tag. */
static const char *TAG = "ang";

/** @brief Values and commands the queue holds. */
#define ANG_Q_LEN 8
/** @brief The console's counters line while linked, every this many ms. */
#define ANG_LOG_MS 5000u

_Static_assert(PANEL_BLEC_ANG == ANG_BLE_OWNER,
               "the node's machine hands out the owner the hub added");

/** @brief What the frame task posts: SETUP's values or a command. */
typedef struct {
    bool      is_cfg; /**< cfg holds SETUP's values, else cmd */
    ang_cfg_t cfg;    /**< SETUP's values */
    ang_cmd_t cmd;    /**< SETUP's command */
} ang_msg_t;

/** @brief What the `blec` task publishes for the frame task. */
typedef struct {
    ang_view_t    v;        /**< SETUP's view */
    uint32_t      bind_seq; /**< binds that ended, counted */
    ang_reading_t r;        /**< the node's IMU model: ANGLE SOURCE NODE */
} ang_pub_t;

/** @brief The frame task's values and commands; NULL before the start. */
static QueueHandle_t s_q;
/** @brief Guards s_pub. */
static portMUX_TYPE  s_mux = portMUX_INITIALIZER_UNLOCKED;
/** @brief Written by the `blec` task under s_mux, read by the frame. */
static ang_pub_t     s_pub;
/** @brief The controller, the `blec` task's own. */
static ang_node_t    s_ctl;
/** @brief The `blec` task's publication before it goes out. */
static ang_pub_t     s_pub_next;
/** @brief The frame task's copy of s_pub. */
static ang_pub_t     s_seen;
/** @brief The link's state as last logged, the `blec` task's own. */
static ang_link_t    s_was = ANG_LINK_OFF;
/** @brief The binds the frame task kept in SETUP. */
static uint32_t      s_kept_seq;
/** @brief ARMED or an arm waiting, from the control task. */
static atomic_bool   s_live;

/**
 * @brief SETUP's values as the controller takes them.
 * @param out Receives them.
 */
static void cfg_from_settings(ang_cfg_t *out)
{
    memset(out, 0, sizeof(*out));
    out->en = settings_get_bool(SET_ANODE_EN);
    strncpy(out->addr, settings_text(SET_TEXT_ANODE_ADDR),
            sizeof(out->addr) - 1u);
    strncpy(out->name, settings_text(SET_TEXT_ANODE_NAME),
            sizeof(out->name) - 1u);
    out->bind_seq = s_kept_seq;
    /* LENGTH under 10mm is not set (servo_rudder.h): none for the node. */
    const float len = settings_get(SET_RUDDER_LEN_MM);
    const long mm = isfinite(len) ? lroundf(len) : 0L;
    out->len_mm = (uint16_t)(mm < (long)RCNODE_LEN_MIN_MM ? 0L
                             : mm > (long)RCNODE_LEN_MAX_MM
                                 ? (long)RCNODE_LEN_MAX_MM : mm);
    out->filter = imu_filter_clamp(settings_get_int(SET_NOD_FILTER));
}

/** @brief ANGLE SOURCE NODE's AXIS and SIGN to the SERVO screens. */
static void axis_to_screen(void)
{
    servo_screen_set_node_axis((uint8_t)settings_get_int(SET_NOD_AXIS),
                               settings_get_int(SET_NOD_SIGN) == 1);
}

/** @brief SETUP's values to the task; dropped while its queue is full. */
static void post_cfg(void)
{
    if (s_q == NULL) {
        return;
    }
    ang_msg_t m = { .is_cfg = true };
    cfg_from_settings(&m.cfg);
    if (xQueueSend(s_q, &m, 0) != pdTRUE) {
        ESP_LOGW(TAG, "queue full: settings not handed over");
    }
}

/**
 * @brief One command of SETUP, with its console line.
 * @param cmd The command.
 * @param now The clock.
 */
static void run_command(const ang_cmd_t *cmd, uint32_t now)
{
    if (cmd->kind == ANG_CMD_SCAN) {
        const ang_scan_t r = ang_node_scan(&s_ctl, atomic_load(&s_live), now);
        panel_rnode_log_scan(TAG, (rnode_scan_t)r, s_ctl.refused);
    } else if (cmd->kind == ANG_CMD_BIND) {
        const bool ok = ang_node_bind(&s_ctl, cmd->arg, now);
        panel_rnode_log_bind(TAG, &s_ctl.core, cmd->arg, ok, s_ctl.cfg.addr,
                             s_ctl.cfg.name);
    } else if (cmd->kind == ANG_CMD_UNBIND) {
        char was[sizeof(s_ctl.cfg.addr)];
        memcpy(was, s_ctl.cfg.addr, sizeof(was));
        panel_rnode_log_unbind(TAG, ang_node_unbind(&s_ctl, now), was);
    } else if (cmd->kind == ANG_CMD_NAME) {
        const ncl_req_t r = ang_node_name(&s_ctl, cmd->text,
                                          atomic_load(&s_live));
        if (r != NCL_REQ_OK) {
            ESP_LOGW(TAG, "NAME refused: %s", r == NCL_REQ_ARMED ? "ARMED"
                     : r == NCL_REQ_BAD ? "value" : "no settings from the node");
        } else {
            ESP_LOGI(TAG, "NAME to the node");
        }
    } else if (cmd->kind == RNODE_CMD_SETROLE) {
        panel_rnode_role(TAG, &s_ctl.core, cmd->arg, atomic_load(&s_live));
    } else if (cmd->kind == ANG_CMD_ZERO) {
        if (ang_node_zero(&s_ctl, now)) {
            ESP_LOGI(TAG, "zero at %d %d (0.01 deg)", (int)s_ctl.zero_x,
                     (int)s_ctl.zero_y);
        } else {
            ESP_LOGW(TAG, "ZERO refused: %s",
                     (s_ctl.frame.flags & RCNODE_ANF_WARMING) != 0u
                         ? "the node warms up" : "no current angle");
        }
    } else if (cmd->kind == ANG_CMD_UNZERO) {
        ESP_LOGI(TAG, "%s", ang_node_unzero(&s_ctl) ? "zero cleared"
                                                    : "no zero to clear");
    }
}

void panel_ang_blec_poll(uint32_t now)
{
    if (s_q == NULL) {
        return;
    }
    ang_msg_t m;
    while (xQueueReceive(s_q, &m, 0) == pdTRUE) {
        if (m.is_cfg) {
            if (m.cfg.en && panel_ble_state() == PANEL_BLE_OFF) {
                ESP_LOGI(TAG, "angle node ON: starting Bluetooth LE");
                panel_ble_start();
            }
            ang_node_config(&s_ctl, &m.cfg, now);
        } else {
            run_command(&m.cmd, now);
        }
    }
    ang_node_radio(&s_ctl, panel_rnode_radio(), now);
}

void panel_ang_blec_event(const bleu_evt_t *e, uint32_t now)
{
    if (s_q != NULL) {
        ang_node_event(&s_ctl, e, now);
    }
}

bool panel_ang_blec_step(uint32_t now, bleu_act_t *out)
{
    if (s_q == NULL) {
        return false;
    }
    return ang_node_step(&s_ctl, now, atomic_load(&s_live), out);
}

/**
 * @brief The console's counters line, every 5s while linked: frames in the
 *        period, frames lost by their seq, packets that were no frame,
 *        CONTROL writes and refusals, the cell.
 * @param now The clock.
 */
static void log_counters(uint32_t now)
{
    static uint32_t at, frames, writes;
    if (now - at < ANG_LOG_MS) {
        return;
    }
    if (s_ctl.linked) {
        ESP_LOGI(TAG, "%u frames in %ums, lost %u, bad %u, unread %u, "
                      "%u writes, %u failed, cell %umV%s",
                 (unsigned)(s_ctl.frames - frames), (unsigned)(now - at),
                 (unsigned)s_ctl.lost, (unsigned)s_ctl.bad,
                 (unsigned)s_ctl.unread, (unsigned)(s_ctl.writes - writes),
                 (unsigned)s_ctl.wr_failed, (unsigned)s_ctl.bat_mv,
                 s_ctl.bat_known ? "" : " not read");
    }
    at = now;
    frames = s_ctl.frames;
    writes = s_ctl.writes;
}

void panel_ang_blec_publish(uint32_t now)
{
    if (s_q == NULL) {
        return;
    }
    ang_node_view(&s_ctl, now, &s_pub_next.v);
    const ang_link_t link = (ang_link_t)s_pub_next.v.link;
    if (link != s_was) {
        ESP_LOGI(TAG, "link %d -> %d, error %d code 0x%X, role %u "
                      "protocol %u board %u",
                 (int)s_was, (int)link, (int)s_ctl.b.err,
                 (unsigned)s_ctl.b.err_status, (unsigned)s_ctl.info_role,
                 (unsigned)s_ctl.info_proto, (unsigned)s_ctl.info_board);
        s_was = link;
    }
    log_counters(now);
    static uint32_t unbinds;
    if (s_ctl.node_unbinds != unbinds) {
        unbinds = s_ctl.node_unbinds;
        ESP_LOGI(TAG, "the node's PWR key was held 10s: node unbound");
    }
    s_pub_next.bind_seq = s_ctl.bind_seq;
    ang_node_reading(&s_ctl, &s_pub_next.r);
    taskENTER_CRITICAL(&s_mux);
    s_pub = s_pub_next;
    taskEXIT_CRITICAL(&s_mux);
}

void panel_ang_start(void)
{
    ang_node_init(&s_ctl);
    s_q = xQueueCreate(ANG_Q_LEN, sizeof(ang_msg_t));
    if (s_q == NULL) {
        ESP_LOGE(TAG, "queue not created; angle node off");
        return;
    }
    post_cfg();
    axis_to_screen();
}

void panel_ang_settings_changed(setting_id_t id)
{
    if (id == SET_NOD_AXIS || id == SET_NOD_SIGN) {
        axis_to_screen();
        return;
    }
    if (id == SET_ANODE_EN || id == SET_RUDDER_LEN_MM
        || id == SET_NOD_FILTER) {
        post_cfg();
    }
}

void panel_ang_text_changed(setting_text_id_t id)
{
    if (id == SET_TEXT_ANODE_ADDR || id == SET_TEXT_ANODE_NAME) {
        post_cfg();
    }
}

void panel_ang_frame(bool armed)
{
    if (s_q == NULL) {
        return;
    }
    taskENTER_CRITICAL(&s_mux);
    s_seen = s_pub;
    taskEXIT_CRITICAL(&s_mux);
    /* NODE ROLE's move waits while ARMED or an arm waits. */
    wln_live(armed);
    wireless_pane_set_ang(&s_seen.v);
    /* A new zero drops RUDDER's zero and MAX taken on the node; AUTO
     * waits this much longer for the filtered angle to settle. */
    servo_screen_set_node_zero(s_seen.r.zero_gen);
    servo_node_axes_t axes;
    ang_node_axes(&s_seen.r, &axes);
    servo_screen_set_node_axes(&axes);
    servo_screen_set_node_settle(imu_filter_settle_ms(
        settings_get_int(SET_NOD_FILTER), s_seen.r.r.rate_dhz));
    /* A bind that ended is kept in SETUP, with a save asked, so the node
     * is the bound one after a restart; the node's own name with it. */
    panel_rnode_keep(&s_seen.v.rv, s_seen.bind_seq, &s_kept_seq, armed,
                     SET_TEXT_ANODE_ADDR, SET_TEXT_ANODE_NAME);
    ang_msg_t m = { .is_cfg = false };
    while (wireless_pane_take_ang(&m.cmd)) {
        if (!panel_rnode_pass(&m.cmd, armed, s_seen.v.link,
                              TX_BNODE_SCAN_ARMED, TX_BNODE_SCAN_OFF)) {
            continue;
        }
        if (xQueueSend(s_q, &m, 0) != pdTRUE) {
            ESP_LOGW(TAG, "queue full: command %d dropped", (int)m.cmd.kind);
        }
    }
}

void panel_ang_set_live(bool live)
{
    atomic_store(&s_live, live);
}

bool panel_ang_angle(bool fresh, servo_test_enc_t *out)
{
    static imu_handout_t hand;
    static ang_reading_t r;
    if (s_q == NULL || out == NULL) {
        return false;
    }
    taskENTER_CRITICAL(&s_mux);
    r = s_pub.r;
    taskEXIT_CRITICAL(&s_mux);
    if (fresh) {
        imu_handout_reset(&hand);
    }
    /* Each frame once, as the IMU's: a stale stretch the frames ended
     * before this task looked goes first, timed when it began. */
    const imu_hand_t give = imu_handout_next(&hand, &r.r, r.gaps);
    if (give == IMU_HAND_NONE) {
        return false;
    }
    servo_angle_in_t in = { 0 };
    /* Read once: the frame task may change it between two uses, and the
     * reading says which axis it is of. */
    const int axis = settings_get_int(SET_NOD_AXIS);
    if (give == IMU_HAND_GAP) {
        in.taken_ms = r.gap_at_ms;
    } else if (!ang_handout_angle(&r, (imu_axis_t)axis,
                                  settings_get_int(SET_NOD_SIGN) == 1, &in)) {
        /* When it was found so: a run times the silence from here. */
        in.taken_ms = now_ms();
    }
    in.axis = (uint8_t)(axis + 1);
    (void)servo_angle_enc(&in, out);
    return true;
}
