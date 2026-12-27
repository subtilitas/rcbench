/**
 * @file
 * @brief The servo role on the ES3C28P (CONFIG_RCNODE_ROLE_SERVO): its
 *        node_role_t, its part of the console line and the console's `srv`
 *        command.
 *
 * The role starts the safety pins (node_srv_hb.c), the link to the
 * Core2350B (node_srv_link.c) and the screen (node_srv_disp.c).  Of the
 * panel's control ops it takes LANG, the screen's language.  The board is always on: no sleep, no timer
 * wake.  Its STATUS sets RCNODE_ST_SENSOR while the IOmcu of board 3
 * answers.
 *
 * Console:
 *
 *     srv              the link, the panel, the switch to ARMED, the counts
 *     srv ka on|off    a KEEPALIVE every 50ms and a link from the console,
 *                      as from a connected panel; off is a disconnect.  It
 *                      arms nothing and switches nothing on
 *     srv stop         STOP, as the panel's
 *
 * SPDX-License-Identifier: MIT
 */
#include "node.h"
#include "node_srv.h"
#include "node_srv_frame.h"
#include "node_srv_subq.h"
#include "node_srv_stallq.h"

#include <stdio.h>
#include <string.h>

#include "esp_console.h"
#include "esp_log.h"

/** @brief The band's word for the panel.  @param p The panel state.
 *  @return The word. */
static const char *panel_word(node_srv_panel_t p)
{
    switch (p) {
    case NODE_SRV_LINKED:     return "LINKED";
    case NODE_SRV_PANEL_LOST: return "PANEL LOST";
    case NODE_SRV_STOPPED:    return "STOP";
    default:                  return "STANDALONE";
    }
}

/** @brief The word for the switch to ARMED.  @param a The state.
 *  @return The word. */
static const char *arm_word(node_srv_arm_t a)
{
    switch (a) {
    case NODE_SRV_ARM_WAIT:  return "ARM WAIT";
    case NODE_SRV_ARM_WRITE: return "ARM WRITE";
    case NODE_SRV_ARMED:     return "ARMED";
    default:                 return "SAFE";
    }
}

/** @brief Start the pins and the link. */
static void srv_start(void)
{
    node_srv_hb_init();
    node_srv_link_start();
    node_srv_disp_start();
}

/** @brief The image has no write gate: HEARTBEAT and RUN's gate low, no link
 *         to the Core2350B, and the screen says it. */
static void srv_refused(void)
{
    node_srv_hb_init();
    node_srv_disp_refused();
}

/** @brief Where the panel's servo operations go. */
static const node_srv_sink_t k_sink = {
    .keepalive = node_srv_post_keepalive,
    .stop = node_srv_post_stop,
    .arm = node_srv_post_arm,
    .safe = node_srv_post_safe,
    .pwrep = node_srv_post_pwrep,
    .power = node_srv_post_power_ble,
    .chan = node_srv_post_chan,
    .accept = node_srv_post_accept,
    .tun = node_srv_post_tun,
    .thr = node_srv_post_thr,
    .sub = node_srv_post_sub,
    .stall = node_srv_post_stall,
    .who = node_srv_post_who,
    .run = node_srv_post_run,
};

/** @brief k_sink for a write on a bonded link: its ARM carries the bond. */
static const node_srv_sink_t k_sink_bonded = {
    .keepalive = node_srv_post_keepalive,
    .stop = node_srv_post_stop,
    .arm = node_srv_post_arm_bonded,
    .safe = node_srv_post_safe,
    .pwrep = node_srv_post_pwrep,
    .power = node_srv_post_power_ble,
    .chan = node_srv_post_chan,
    .accept = node_srv_post_accept_bonded,
    .tun = node_srv_post_tun,
    .thr = node_srv_post_thr,
    .sub = node_srv_post_sub,
    .stall = node_srv_post_stall,
    .who = node_srv_post_who,
    .run = node_srv_post_run_bonded,
};

bool node_srv_ble_control(const rcnode_ctl_t *c, const uint8_t addr[6],
                          bool bonded)
{
    return node_srv_frame_control(c, addr, bonded ? &k_sink_bonded : &k_sink);
}

rcnode_err_t node_srv_ble_tunnel(const uint8_t *b, size_t n)
{
    rcnode_tun_t t;
    const rcnode_err_t e = rcnode_dec_tun(b, n, &t);
    if (e == RCNODE_OK) {
        (void)node_srv_frame_tunnel(&t, &k_sink);
    }
    return e;
}

/** @brief LANG for the screen; no other control op of the power or balance
 *  roles is the servo's.  @param c The write. */
static void srv_control(const rcnode_ctl_t *c)
{
    if (c->op == RCNODE_OP_LANG) {
        node_srv_disp_lang(c->lang);
        return;
    }
    ESP_LOGW(NODE_TAG, "srv: control op 0x%02X is not the servo role's",
             (unsigned)c->op);
}

/** @brief The role's status fields.  @param s The status. */
static void srv_status(rcnode_status_t *s)
{
    node_srv_sum_t v;
    node_srv_link_sum(&v);
    if (v.linked) {
        s->flags |= RCNODE_ST_SENSOR;
    }
    s->errors = (uint16_t)v.unanswered;
    s->resets = (uint16_t)v.run_pulses;
}

/** @brief No fields of the servo role in INFO.  @param i The info. */
static void srv_info(rcnode_info_t *i)
{
    (void)i;
}

/**
 * @brief The role's part of the console line.
 * @param buf The buffer.
 * @param n   Its size.
 */
static void srv_line(char *buf, size_t n)
{
    node_srv_sum_t v;
    node_srv_link_sum(&v);
    snprintf(buf, n, "iomcu %s, panel %s, %s, beat %s, faults 0x%04X, "
             "answered %lu, unanswered %lu, refused %lu",
             v.iomcu_lost ? "LOST" : v.linked ? "up" : "none",
             panel_word(v.panel), arm_word(v.arm),
             v.beat ? "on" : "off",
             (unsigned)v.faults, (unsigned long)v.exchanges,
             (unsigned long)v.unanswered, (unsigned long)v.refused);
}

/** @brief Never busy: the board is always on.  @return always false. */
static bool srv_busy(void)
{
    return false;
}

/** @brief No sleep on this board; the heartbeat low all the same. */
static void srv_sleep(void)
{
    node_srv_hb_set(false);
}

/**
 * @brief No timer wake on this board.
 * @param vbus_uv Receives 0.
 * @return always false.
 */
static bool srv_wake(int32_t *vbus_uv)
{
    *vbus_uv = 0;
    return false;
}

const node_role_t node_role_srv = {
    .role    = RCNODE_ROLE_SERVO,
    .word    = "srv",
    .timer_wake = false,
    .start   = srv_start,
    .control = srv_control,
    .status  = srv_status,
    .info    = srv_info,
    .line    = srv_line,
    .busy    = srv_busy,
    .sleep   = srv_sleep,
    .wake    = srv_wake,
    .ble     = &node_srv_ble,
    .refused = srv_refused,
};

/**
 * @brief `srv`, `srv ka on|off`, `srv stop`.
 * @param argc The word count.
 * @param argv The words.
 * @return 0, or 1 for a wrong command.
 */
static int cmd_srv(int argc, char **argv)
{
    if (argc == 3 && strcmp(argv[1], "ka") == 0
        && (strcmp(argv[2], "on") == 0 || strcmp(argv[2], "off") == 0)) {
        node_srv_link_console_ka(strcmp(argv[2], "on") == 0);
    } else if (argc == 2 && strcmp(argv[1], "stop") == 0) {
        node_srv_post_stop_here();
    } else if (argc != 1) {
        printf("srv | srv ka on | srv ka off | srv stop\n");
        return 1;
    }
    node_srv_sum_t v;
    node_srv_link_sum(&v);
    char line[200];
    srv_line(line, sizeof line);
    printf("%s\n", line);
    printf("identity %u.%u board %u, console ka %s, nacks %lu, preempted %lu, "
           "run pulses %lu, edges %lu\n",
           (unsigned)v.id_major, (unsigned)v.id_minor, (unsigned)v.id_board,
           node_srv_link_console_ka_on() ? "on" : "off", (unsigned long)v.nacks,
           (unsigned long)v.preempted, (unsigned long)v.run_pulses,
           (unsigned long)v.beats);
    printf("power rail %u fitted 0x%03X on 0x%03X want 0x%03X tripped 0x%04X; "
           "supply flags 0x%04X %umV %umA\n",
           (unsigned)v.power[LINK_PW_RAIL], (unsigned)v.power[LINK_PW_FITTED],
           (unsigned)v.power[LINK_PW_PORT_ON], (unsigned)v.power[LINK_PW_PORT_WANT],
           (unsigned)v.power[LINK_PW_TRIPPED], (unsigned)v.sp_flags,
           (unsigned)v.sp_mv, (unsigned)v.sp_ma);
    return 0;
}

void node_srv_console_register(void)
{
    static const esp_console_cmd_t cmd = {
        .command = "srv",
        .help = "The servo node's link: srv | srv ka on | srv ka off | srv stop",
        .func = cmd_srv,
    };
    (void)esp_console_cmd_register(&cmd);
}

/* The policy's events as console lines (node_srv.h). */
void node_srv_log_events(uint8_t ev, uint8_t arm_why)
{
    static const struct {
        uint8_t     bit;
        const char *text;
    } k_ev[] = {
        { NODE_SRV_EV_STOP, "STOP taken: all outputs off" },
        { NODE_SRV_EV_KA_LOST, "PANEL LOST: no KEEPALIVE for 300ms, all outputs off" },
        { NODE_SRV_EV_BLE_LOST, "PANEL LOST: Bluetooth LE disconnected, all outputs off" },
        { NODE_SRV_EV_IOMCU_LOST, "IOMCU LOST: no answer for 1000ms" },
        { NODE_SRV_EV_ARMED, "ARMED" },
    };
    for (size_t k = 0; k < sizeof k_ev / sizeof k_ev[0]; ++k) {
        if ((ev & k_ev[k].bit) != 0u) {
            ESP_LOGW(NODE_TAG, "srv: %s", k_ev[k].text);
        }
    }
    if ((ev & NODE_SRV_EV_ARM_FAILED) != 0u) {
        ESP_LOGW(NODE_TAG, "srv: ARM failed: SAFE, %u %s", (unsigned)arm_why,
                 node_srv_arm_why_name(arm_why));
    }
}
