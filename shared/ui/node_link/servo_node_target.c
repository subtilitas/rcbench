/**
 * @file
 * @brief The servo node's ports as SERVO's target; see servo_node_target.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_node_target.h"
#include "servo_node_target_test.h"
#include "rx_pass_map.h"

#include <stdio.h>

#include "link_pages_prog.h"
#include "out_bind.h"
#include "port_ref.h"
#include "servo_node_drive.h"
#include "servo_screen.h"
#include "settings.h"
#include "ui_text.h"
#include "wireless_srv.h"
/* After ui_text.h: ui_theme.h, which it brings in, has a UI_TEXT of its
 * own. */
#include "servo_run_int.h"

bool servo_node_target_listed(void)
{
    return settings_get_bool(SET_SNODE_EN);
}

bool servo_node_target_refusal(unsigned k, char *buf, size_t n)
{
    if (buf != NULL && n > 0u) {
        buf[0] = '\0';
    }
    port_ref_t r;
    if (!port_ref_node(k, &r)) {
        return true;
    }
    char name[32];
    (void)port_ref_compact(&r, name, sizeof(name));
    const srv_view_t *v = wireless_srv_view();
    const bool on = servo_node_target_listed();
    if (!on || v == NULL || !v->fresh || v->f.board == 0u) {
        if (buf != NULL && n > 0u) {
            snprintf(buf, n, TR(PREF_NO_NODE), name);
        }
        return true;
    }
    if (v->f.board != (uint8_t)OUTBIND_BOARD_RSN9) {
        if (buf != NULL && n > 0u) {
            snprintf(buf, n, TR(PREF_NOT_BOARD), name,
                     (unsigned)v->f.board);
        }
        return true;
    }
    return false;
}

unsigned servo_node_target(void)
{
    return port_ref_target_node(settings_get_int(SET_SERVO_TARGET));
}

order_target_t servo_order_at(int t, uint8_t board)
{
    const unsigned k = port_ref_target_node(t);
    order_target_t at = order_target((uint8_t)k,
                                     (uint8_t)(t >= 0 && t <= (int)LINK_PG_PORTS_MAX
                                                   ? t : 0));
    at.board = k != 0u ? board : 0u;
    return at;
}

order_target_t servo_order_now(uint8_t board)
{
    return servo_order_at(settings_get_int(SET_SERVO_TARGET), board);
}

order_target_t servo_order_bench(int t, const prog_link_t *prog)
{
    order_target_t now = servo_order_at(t, 0u);
    if (now.node == 0u && now.port != 0u) {
        const uint8_t pin = prog_link_pin(prog, (uint8_t)(now.port - 1u));
        now.pin = pin == PROG_LINK_NO_PIN ? (uint8_t)ORDER_PIN_UNKNOWN : pin;
    }
    return now;
}

bool servo_node_target_pick(unsigned k, bool locked)
{
    if (locked || k < 1u || k > PORT_REF_NODE_PORTS
        || settings_held(SET_SERVO_TARGET)
        || servo_node_target_refusal(k, NULL, 0u)) {
        return false;
    }
    const int want = PORT_REF_TARGET_NODE_FIRST + (int)k - 1;
    if (settings_get_int(SET_SERVO_TARGET) != want) {
        settings_set(SET_SERVO_TARGET, (float)want);
        settings_request_save();
    }
    return settings_get_int(SET_SERVO_TARGET) == want;
}

/** @brief The line both refusals write: the band and the READY card read it
 *         after the call. */
static char s_line[96];

/** @brief LIVE, SWEEP and RUDDER: they drive the node port themselves.
 *  @return true on one of the three */
static bool drives_port(void)
{
    const servo_fn_t fn = servo_screen_fn();
    return fn == SERVO_FN_LIVE || fn == SERVO_FN_SWEEP
           || fn == SERVO_FN_RUDDER;
}

const char *servo_node_target_port_refusal(void)
{
    const unsigned k = servo_node_target();
    if (k == 0u) {
        return NULL;
    }
    if (servo_node_target_refusal(k, s_line, sizeof(s_line))) {
        return s_line;
    }
    /* The node is there and on board 4: the port once it takes commands. */
    return drives_port()
               ? servo_node_drive_refusal(k, s_line, sizeof(s_line)) : NULL;
}

const char *servo_node_target_arm_refusal(void)
{
    const char *why = servo_node_target_port_refusal();
    const unsigned k = servo_node_target();
    if (why != NULL || k == 0u || drives_port()) {
        return why;
    }
    /* LIMIT RUN and RUDDER AUTO drive the port too: their own gates name
     * what the port, the stream and the rail still lack (servo_node_runs.c),
     * and their ARMs after a programmer session go to the node. */
    const servo_fn_t fn = servo_screen_fn();
    if (fn == SERVO_FN_LIMRUN || fn == SERVO_FN_RAUTO) {
        return NULL;
    }
    port_ref_t r;
    char name[32];
    (void)port_ref_node(k, &r);
    (void)port_ref_compact(&r, name, sizeof(name));
    snprintf(s_line, sizeof(s_line), TR(PREF_NOT_HERE), name);
    return s_line;
}

const char *servo_arm_refusal(void)
{
    /* A run's own values are on their way back: no ARM on them. */
    if (svs_run_giving()) {
        return ui_servo_str(SERVO_STR_START_BUSY);
    }
    const char *why = servo_node_target_arm_refusal();

    why = why != NULL ? why : rxp_servo_refusal();
    return why != NULL ? why : svs_port_refusal();
}
