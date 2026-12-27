/**
 * @file
 * @brief The KST and HITEC screens on a servo node port (prog_node.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog_node.h"

#include <stdio.h>

#include "esc_wire_node.h"
#include "esc_wire_panel.h"
#include "hitec_panel.h"
#include "kst_panel.h"
#include "port_ref.h"
#include "prog5v_box.h"
#include "rcnode.h"
#include "rio_prog.h"
#include "settings.h"
#include "ui_text.h"
#include "srvn_screen.h"
#include "ui_board.h"
#include "yge_panel.h"

/** @brief The node half's last judgment, from the frame task. */
typedef struct {
    uint8_t why;   /**< rio_prog_why_t */
    bool    held;  /**< a session holds a node port */
} pn_t;

/** @brief The one instance. */
static pn_t s_pn = { RIO_PROG_NO_TARGET, false };

void prog_node_set(uint8_t why, bool held)
{
    s_pn.why = why;
    s_pn.held = held;
}

uint8_t prog_node_code(void)
{
    return s_pn.why;
}

unsigned prog_node_k(void)
{
    return port_ref_target_node(settings_get_int(SET_SERVO_TARGET));
}

const char *prog_node_name(char *out, size_t size)
{
    port_ref_t r;
    if (out == NULL || size == 0u) {
        return out;
    }
    out[0] = '\0';
    if (port_ref_node(prog_node_k(), &r)) {
        (void)port_ref_compact(&r, out, size);
    }
    return out;
}

/**
 * @brief The view of the node, while its frame is fresh: SERVO NODE's,
 *        which the frame task hands in whole every frame.
 * @return It; NULL without one.
 */
static const srv_view_t *view(void)
{
    const srv_view_t *v = srvn_screen_view();
    return (v != NULL && v->fresh) ? v : NULL;
}

/**
 * @brief The refusal of @p why for the port @p name into @p line, each
 *        format a literal lookup (tools/check_formats.py).
 * @param why  rio_prog_why_t.
 * @param name The port's compact name.
 * @param line Receives the line.
 * @param n    Its size.
 * @return false for a reason without its own line.
 */
static bool why_line(uint8_t why, const char *name, char *line, size_t n)
{
    switch (why) {
    case RIO_PROG_NO_TUNNEL:
        snprintf(line, n, TR(PNP_WHY_TUNNEL), name);
        return true;
    case RIO_PROG_NO_SNAP:
        snprintf(line, n, TR(PNP_WHY_SNAP), name);
        return true;
    case RIO_PROG_NO_PORT_PIN:
        snprintf(line, n, TR(PNP_WHY_NO_PORT), name);
        return true;
    case RIO_PROG_PORT_DSHOT:
        snprintf(line, n, TR(PNP_WHY_DSHOT), name);
        return true;
    case RIO_PROG_LOCAL_ARMED:
        snprintf(line, n, TR(PNP_WHY_ARMED), name);
        return true;
    case RIO_PROG_NODE_ARMED:
        snprintf(line, n, TR(PNP_WHY_NODE_ARMED), name);
        return true;
    case RIO_PROG_OFF_LATE:
        snprintf(line, n, TR(PNP_WHY_OFF_LATE), name);
        return true;
    case RIO_PROG_STOPPED:
        snprintf(line, n, TR(PNP_WHY_STOPPED), name);
        return true;
    case RIO_PROG_OTHER_HELD:
        snprintf(line, n, TR(PNP_WHY_OTHER), name);
        return true;
    default:
        return false;
    }
}

const char *prog_node_why(void)
{
    /* Static: the band and the READY card read it after the call. */
    static char line[96];
    const unsigned k = prog_node_k();
    if (k == 0u || s_pn.held) {
        return NULL;
    }
    char name[32] = "";
    (void)prog_node_name(name, sizeof(name));
    const srv_view_t *v = view();
    if (s_pn.why == RIO_PROG_NOT_BOARD) {
        snprintf(line, sizeof(line), TR(PREF_NOT_BOARD), name,
                 v != NULL ? (unsigned)v->f.board : 0u);
        return line;
    }
    if (why_line(s_pn.why, name, line, sizeof(line))) {
        return line;
    }
    if (v != NULL && v->pw_fresh && (v->pw.bec & (1u << (k - 1u))) != 0u) {
        snprintf(line, sizeof(line), TR(PNP_WHY_BEC), name);
        return line;
    }
    return NULL;
}

const char *prog_node_classic_why(void)
{
    /* Static: the band and the PORT line read it after the call. */
    static char line[96];
    if (prog_node_k() == 0u) {
        return NULL;
    }
    char name[32] = "";
    (void)prog_node_name(name, sizeof(name));
    snprintf(line, sizeof(line), TR(PNP_WHY_CLASSIC), name);
    return line;
}

int prog_node_fixed_5v(void)
{
    return prog_node_k() != 0u ? -1 : ui_board_prog_5v_pin();
}

const char *prog_node_input_why(void)
{
    return prog_node_k() != 0u ? NULL : prog5v_box_input_why();
}

bool prog_node_port_on(void)
{
    const unsigned k = prog_node_k();
    const srv_view_t *v = view();
    return k != 0u && v != NULL && (v->f.port_on & (1u << (k - 1u))) != 0u;
}

void prog_node_off_pressed(void)
{
    if (kst_prog_connecting(kst_panel_model())
        || hitec_prog_connecting(hitec_panel_model())) {
        srvn_screen_port_off(prog_node_k());
    }
    if (prog_slot_connecting(&esc_wire_panel_model()->s)) {
        srvn_screen_port_off(esc_wire_node_k(false));
    }
    if (prog_slot_connecting(&yge_panel_model()->s)) {
        srvn_screen_port_off(esc_wire_node_k(true));
    }
}

bool prog_node_ask(const char *who, uint16_t mv, char *line, size_t size,
                   uint16_t *set)
{
    return prog_node_ask_at(prog_node_k(), who, mv, line, size, set);
}

bool prog_node_ask_at(unsigned k, const char *who, uint16_t mv, char *line,
                      size_t size, uint16_t *set)
{
    const srv_view_t *v = view();
    if (set != NULL) {
        *set = 0u;
    }
    if (line != NULL && size > 0u) {
        line[0] = '\0';
    }
    if (k == 0u || k > PORT_REF_NODE_PORTS || v == NULL) {
        return false;
    }
    const uint16_t others = (uint16_t)(v->f.port_on & RCNODE_SPT_PORTS
                                       & ~(1u << (k - 1u)));
    const uint16_t set_mv = v->pw_fresh ? v->pw.set_mv : 0u;
    if (set != NULL) {
        *set = set_mv;
    }
    if (others == 0u || (mv != 0u && mv == set_mv)) {
        return false;
    }
    char ports[40];
    size_t at = 0u;
    ports[0] = '\0';
    for (unsigned i = 0u; i < PORT_REF_NODE_PORTS; ++i) {
        if ((others & (1u << i)) == 0u) {
            continue;
        }
        const int n = snprintf(&ports[at], sizeof(ports) - at, "%sS%u",
                               at == 0u ? "" : ", ", i + 1u);
        if (n < 0 || (size_t)n >= sizeof(ports) - at) {
            break;
        }
        at += (size_t)n;
    }
    if (line != NULL && size > 0u) {
        snprintf(line, size, TR(PNP_ASK), who != NULL ? who : "",
                 (unsigned)(mv / 1000u), (unsigned)(mv % 1000u / 10u), ports);
    }
    return true;
}
