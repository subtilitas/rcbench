/**
 * @file
 * @brief The PLANE screen's words: positions, groups, counts, ports, cells
 *        and refusals in the language showing.  See plane_int.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_int.h"

#include <stdio.h>
#include <string.h>

#include "port_name.h"
#include "prog_choice.h"
#include "settings.h"
#include "ui_board.h"
#include "ui_wrap.h"

const char *pl_type_name(plane_type_t t)
{
    static const ui_text_id_t k_id[PLANE_TYPE_COUNT] = {
        TX_PL_T_GLIDER, TX_PL_T_AERO, TX_PL_T_MOTOR,
        TX_PL_T_DELTA, TX_PL_T_HELI, TX_PL_T_SERVOS,
    };
    return ((unsigned)t < PLANE_TYPE_COUNT) ? ui_tr(k_id[t]) : "";
}

const char *pl_type_line(plane_type_t t)
{
    static const ui_text_id_t k_id[PLANE_TYPE_COUNT] = {
        TX_PL_TL_GLIDER, TX_PL_TL_AERO, TX_PL_TL_MOTOR,
        TX_PL_TL_DELTA, TX_PL_TL_HELI, TX_PL_TL_SERVOS,
    };
    return ((unsigned)t < PLANE_TYPE_COUNT) ? ui_tr(k_id[t]) : "";
}

const char *pl_ask_name(plane_ask_t ask)
{
    static const ui_text_id_t k_id[PLANE_ASK_COUNT] = {
        [PLANE_ASK_AILERONS] = TX_PL_A_AILERONS,
        [PLANE_ASK_FLAPS] = TX_PL_A_FLAPS,
        [PLANE_ASK_AIRBRAKES] = TX_PL_A_AIRBRAKES,
        [PLANE_ASK_TAIL] = TX_PL_A_TAIL,
        [PLANE_ASK_ELEVATORS] = TX_PL_A_ELEVATORS,
        [PLANE_ASK_RUDDERS] = TX_PL_A_RUDDERS,
        [PLANE_ASK_ELEVONS] = TX_PL_A_ELEVONS,
        [PLANE_ASK_SWASH] = TX_PL_A_SWASH,
        [PLANE_ASK_TAIL_ROTOR] = TX_PL_K_TAIL_ROTOR,
        [PLANE_ASK_SERVOS] = TX_PL_A_SERVOS,
        [PLANE_ASK_OTHERS] = TX_PL_A_OTHERS,
    };
    return ((unsigned)ask < PLANE_ASK_COUNT) ? ui_tr(k_id[ask]) : "";
}

const char *pl_ask_value(plane_ask_t ask, unsigned v, char *buf, size_t n)
{
    if (ask == PLANE_ASK_TAIL && v == (unsigned)PLANE_TAIL_CROSS) {
        return TR(PL_TAIL_CROSS);
    }
    if (ask == PLANE_ASK_TAIL) {
        return (v == (unsigned)PLANE_TAIL_T) ? "T" : "V";
    }
    (void)snprintf(buf, n, "%u", v);
    return buf;
}

/** @brief A kind's name. @param k The kind. @return Its text. */
static const char *kind_name(plane_kind_t k)
{
    static const ui_text_id_t k_id[] = {
        [PLANE_KIND_AILERON] = TX_PL_K_AILERON,
        [PLANE_KIND_FLAP] = TX_PL_K_FLAP,
        [PLANE_KIND_AIRBRAKE] = TX_PL_K_AIRBRAKE,
        [PLANE_KIND_ELEVON] = TX_PL_K_ELEVON,
        [PLANE_KIND_VTAIL] = TX_PL_K_VTAIL,
        [PLANE_KIND_ELEVATOR] = TX_PL_K_ELEVATOR,
        [PLANE_KIND_SERVO] = TX_PL_K_SERVO,
        [PLANE_KIND_SWASH] = TX_PL_K_SWASH,
        [PLANE_KIND_TAIL_ROTOR] = TX_PL_K_TAIL_ROTOR,
        [PLANE_KIND_OTHER] = TX_PL_K_OTHER,
        [PLANE_KIND_RUDDER] = TX_PL_K_RUDDER,
    };
    return ui_tr(k_id[k]);
}

/** @brief Which of 2 on a side: +1 the outer, -1 the inner, 0 the only
 *         one.  @param name The position's name. @return +1, -1 or 0. */
static int outer_of(plane_name_t name)
{
    switch (name) {
    case PLANE_NAME_AILERON_OUTER_L:
    case PLANE_NAME_AILERON_OUTER_R:
    case PLANE_NAME_FLAP_OUTER_L:
    case PLANE_NAME_FLAP_OUTER_R:
    case PLANE_NAME_ELEVON_OUTER_L:
    case PLANE_NAME_ELEVON_OUTER_R:
        return 1;
    case PLANE_NAME_AILERON_INNER_L:
    case PLANE_NAME_AILERON_INNER_R:
    case PLANE_NAME_FLAP_INNER_L:
    case PLANE_NAME_FLAP_INNER_R:
    case PLANE_NAME_ELEVON_INNER_L:
    case PLANE_NAME_ELEVON_INNER_R:
        return -1;
    default:
        return 0;
    }
}

/**
 * @brief A numbered position's number, from 1; 0 for one without.
 * @param key the position
 * @return 1 to 4, or 0
 */
static int number_of(plane_key_t key)
{
    if (key >= PLANE_K_SERVO_1 && key <= PLANE_K_SERVO_4) {
        return (int)key - (int)PLANE_K_SERVO_1 + 1;
    }
    if (key >= PLANE_K_SWASH_1 && key <= PLANE_K_SWASH_4) {
        return (int)key - (int)PLANE_K_SWASH_1 + 1;
    }
    if (key >= PLANE_K_OTHER_1 && key <= PLANE_K_OTHER_4) {
        return (int)key - (int)PLANE_K_OTHER_1 + 1;
    }
    return 0;
}

const char *pl_pos_name(const plane_t *p, plane_key_t key, char *buf,
                        size_t n)
{
    plane_pos_info_t i;
    const plane_pos_t *pos = plane_pos(p, key);
    if (pos == NULL || !plane_pos_info(p, key, &i)) {
        buf[0] = '\0';
        return buf;
    }
    if (pos->name[0] != '\0') {
        (void)snprintf(buf, n, "%s", pos->name);
        return buf;
    }
    const int no = number_of(key);
    if (no != 0) {
        (void)snprintf(buf, n, "%s %d", kind_name(i.kind), no);
        return buf;
    }
    const char *side = (i.side == PLANE_SIDE_LEFT)    ? TR(PL_LEFT)
                       : (i.side == PLANE_SIDE_RIGHT) ? TR(PL_RIGHT)
                                                      : "";
    const int out = outer_of(i.name);
    const char *which = (out > 0) ? TR(PL_OUTER) : (out < 0) ? TR(PL_INNER)
                                                             : "";
    (void)snprintf(buf, n, "%s%s%s%s%s", kind_name(i.kind),
                   (side[0] != '\0') ? " " : "", side,
                   (which[0] != '\0') ? " " : "", which);
    return buf;
}

const char *pl_pos_label(const plane_t *p, plane_key_t key, char *buf,
                         size_t n)
{
    plane_pos_info_t i;
    const plane_pos_t *pos = plane_pos(p, key);
    buf[0] = '\0';
    if (pos == NULL || !plane_pos_info(p, key, &i)) {
        return buf;
    }
    if (pos->name[0] != '\0') {
        ui_name_cut(pos->name, (i.kind == PLANE_KIND_OTHER) ? 9 : 13, buf, n);
        return buf;
    }
    const int out = outer_of(i.name);
    switch (i.kind) {
    case PLANE_KIND_AILERON:
        return (out > 0)   ? TR(PL_D_AIL_OUT)
               : (out < 0) ? TR(PL_D_AIL_IN)
                           : kind_name(i.kind);
    case PLANE_KIND_FLAP:
        return (out > 0)   ? TR(PL_D_FLAP_OUT)
               : (out < 0) ? TR(PL_D_FLAP_IN)
                           : kind_name(i.kind);
    case PLANE_KIND_ELEVON:
        return (out > 0)   ? TR(PL_D_ELEVON_OUT)
               : (out < 0) ? TR(PL_D_ELEVON_IN)
                           : kind_name(i.kind);
    case PLANE_KIND_SWASH:
        (void)snprintf(buf, n, "%s %d", TR(PL_D_SWASH), number_of(key));
        return buf;
    case PLANE_KIND_OTHER:
        (void)snprintf(buf, n, "%s %d", TR(PL_D_OTHER), number_of(key));
        return buf;
    case PLANE_KIND_SERVO:
        (void)snprintf(buf, n, "%s %d", TR(PL_K_SERVO), number_of(key));
        return buf;
    case PLANE_KIND_TAIL_ROTOR:
        return TR(PL_D_TAIL);
    default:
        return kind_name(i.kind);
    }
}

const char *pl_group_name(plane_group_t g, char *buf, size_t n)
{
    switch (g) {
    case PLANE_G_AILERONS:  return TR(PL_G_AILERONS);
    case PLANE_G_FLAPS:     return TR(PL_G_FLAPS);
    case PLANE_G_AIRBRAKES: return TR(PL_G_AIRBRAKES);
    case PLANE_G_ELEVONS:   return TR(PL_G_ELEVONS);
    case PLANE_G_VTAIL:     return TR(PL_K_VTAIL);
    case PLANE_G_ELEVATORS: return TR(PL_G_ELEVATORS);
    case PLANE_G_RUDDERS:   return TR(PL_G_RUDDERS);
    case PLANE_G_SERVO_1:
    case PLANE_G_SERVO_2:
    case PLANE_G_SERVO_3:
    case PLANE_G_SERVO_4:
        (void)snprintf(buf, n, "%s %d", TR(PL_K_SERVO),
                       (int)g - (int)PLANE_G_SERVO_1 + 1);
        return buf;
    default:
        return "";
    }
}

const char *pl_pair_name(const plane_t *p, plane_key_t key, char *buf,
                         size_t n)
{
    plane_pos_info_t i;
    char group[24];
    buf[0] = '\0';
    if (!plane_pos_info(p, key, &i)) {
        return buf;
    }
    const int out = outer_of(i.name);
    (void)snprintf(buf, n, "%s%s%s",
                   pl_group_name(plane_group(key), group, sizeof(group)),
                   out != 0 ? " " : "",
                   (out > 0) ? TR(PL_OUTER) : (out < 0) ? TR(PL_INNER) : "");
    return buf;
}

const char *pl_port_text(const plane_t *p, unsigned port, char *buf,
                         size_t n)
{
    buf[0] = '\0';
    if (p->target != (uint8_t)PLANE_ON_NODE
        && prog_choice_gpio(port) != PORT_NAME_NO_PIN) {
        /* A board with fixed pins: the plug, or the GPIO of its wire while
         * the carrier's version is not known.  Never the link's number,
         * which runs against the plugs. */
        port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_SHORT, buf, n);
        return buf;
    }
    if (port != PLANE_PORT_NONE) {
        (void)snprintf(buf, n, "%c%u",
                       (p->target == (uint8_t)PLANE_ON_NODE) ? 'S' : 'P',
                       port);
    }
    return buf;
}

const char *pl_target_text(const plane_t *p, char *buf, size_t n)
{
    if (p->target != (uint8_t)PLANE_ON_NODE) {
        return TR(PL_BENCH);
    }
    (void)snprintf(buf, n, "%s", (p->node_name[0] != '\0') ? p->node_name
                                                           : TR(PL_NODE));
    return buf;
}

const char *pl_target_warn(const plane_t *p, char *buf, size_t n)
{
    if (p->target == (uint8_t)PLANE_ON_NODE) {
        return pl_other_node() ? TR(PL_NOT_BOUND) : NULL;
    }
    const unsigned have = pl_bench_ports();
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_list(p, keys);
    for (size_t i = 0u; i < k; ++i) {
        const unsigned port = plane_pos(p, keys[i])->port;
        if (port > have) {
            char at[16];
            port_name_bench_port(port, PORT_NAME_NO_PIN, PORT_NAME_SHORT, at,
                                 sizeof(at));
            (void)snprintf(buf, n, TR(PL_PORT_GONE), at, have);
            return buf;
        }
    }
    return NULL;
}

const char *pl_target_row(int i, char *buf, size_t n)
{
    if (i == 0) {
        return TR(PL_BENCH_ROW);
    }
    const bool bound = pl_node_bound();
    if (!bound && i == pl_pop_count() - 1) {
        return TR(PL_BIND_ROW);
    }
    const char *name = (i == 1 && bound) ? settings_text(SET_TEXT_SNODE_NAME)
                                         : plane_ctl_plane()->node_name;
    (void)snprintf(buf, n, "%s %s", TR(PL_NODE), name);
    return buf;
}

const char *pl_cell_text(plane_group_t g, plane_cell_t cell, char *buf,
                         size_t n)
{
    plane_goals_t o;
    const bool have = plane_goals(plane_ctl_plane(), g, &o);
    const bool side = g == PLANE_G_RUDDERS;
    const char *up = side ? TR(PL_LEFT) : TR(PL_UP);
    const char *down = side ? TR(PL_RIGHT) : TR(PL_DOWN);
    if (!have) {
        (void)snprintf(buf, n, "%s%s--",
                       (cell == PLANE_CELL_UP)     ? up
                       : (cell == PLANE_CELL_DOWN) ? down
                                                   : "",
                       (cell <= PLANE_CELL_DOWN) ? " " : "");
        return buf;
    }
    switch (cell) {
    case PLANE_CELL_UP:
        (void)snprintf(buf, n, "%s %.1f°", up, (double)o.throw_ddeg[0] / 10.0);
        break;
    case PLANE_CELL_DOWN:
        (void)snprintf(buf, n, "%s %.1f°", down,
                       (double)o.throw_ddeg[1] / 10.0);
        break;
    case PLANE_CELL_TOL:
        (void)snprintf(buf, n, "%.1f°", (double)o.tol_ddeg / 10.0);
        break;
    case PLANE_CELL_RESERVE:
        (void)snprintf(buf, n, "%u%%", (unsigned)o.reserve_pct);
        break;
    case PLANE_CELL_LENGTH:
    default:
        if (o.length_mm == 0u) {
            (void)snprintf(buf, n, "--");
        } else {
            (void)snprintf(buf, n, "%umm", (unsigned)o.length_mm);
        }
        break;
    }
    return buf;
}

const char *pl_store_text(plane_st_t st)
{
    switch (st) {
    case PLANE_ST_NO_CARD: return TR(PL_E_NO_CARD);
    case PLANE_ST_MISSING: return TR(PL_E_MISSING);
    case PLANE_ST_READ:    return TR(PL_E_READ);
    case PLANE_ST_FULL:    return TR(PL_E_FULL);
    case PLANE_ST_DENIED:  return TR(PL_E_DENIED);
    case PLANE_ST_EXISTS:  return TR(PL_E_EXISTS);
    case PLANE_ST_CHANGED: return TR(PL_E_OTHER);
    case PLANE_ST_LEFT:    return TR(PL_E_LEFT);
    case PLANE_ST_UNSURE:  return TR(PL_E_UNSURE);
    case PLANE_ST_TWICE:   return TR(PL_E_TWICE);
    case PLANE_ST_DAMAGED: return TR(PL_E_DAMAGED);
    default:               return TR(PL_E_WRITE);
    }
}

/** @brief A file's fault in words. @param e The fault. @return Its text. */
static const char *fault_text(plane_file_err_t e)
{
    switch (e) {
    case PLANE_FILE_ERR_OVERSIZED: return TR(PL_F_LARGE);
    case PLANE_FILE_ERR_NOT_PLANE:
    case PLANE_FILE_ERR_VERSION:   return TR(PL_F_NOT);
    case PLANE_FILE_ERR_NEWER:     return TR(PL_F_NEWER);
    case PLANE_FILE_ERR_TRUNCATED: return TR(PL_F_CUT);
    case PLANE_FILE_ERR_CHECKSUM:  return TR(PL_F_SUM);
    case PLANE_FILE_ERR_MALFORMED: return TR(PL_F_CELLS);
    case PLANE_FILE_ERR_KEY:       return TR(PL_F_KEY);
    case PLANE_FILE_ERR_TWICE:     return TR(PL_F_TWICE);
    case PLANE_FILE_ERR_VALUE:
    case PLANE_FILE_ERR_RULE:      return TR(PL_F_VALUE);
    case PLANE_FILE_ERR_MISSING:   return TR(PL_F_MISSING);
    default:                       return TR(PL_F_READ);
    }
}

const char *pl_refused_text(plane_file_err_t e)
{
    if (e == PLANE_FILE_ERR_NEWER) {
        return TR(PL_F_UPDATE);
    }
    /* A list's entry that did not read at all has this code. */
    return (e == PLANE_FILE_ERR_ARG) ? TR(PL_F_AGAIN) : TR(PL_F_REFUSED);
}

const char *pl_file_text(plane_file_err_t e, unsigned line, char *buf,
                         size_t n)
{
    if (line != 0u) {
        (void)snprintf(buf, n, TR(PL_F_LINE), line, fault_text(e));
    } else {
        (void)snprintf(buf, n, TR(PL_F_FILE), fault_text(e));
    }
    return buf;
}

const char *pl_fault_line(plane_file_err_t e, unsigned line, char *buf,
                          size_t n)
{
    if (line == 0u) {
        return fault_text(e);
    }
    (void)snprintf(buf, n, TR(PB_F_LINE), line, fault_text(e));
    return buf;
}

const char *pl_rule_text(plane_err_t e)
{
    switch (e) {
    case PLANE_ERR_THROW:       return TR(PL_R_THROW);
    case PLANE_ERR_THROW_SMALL: return TR(PL_R_SMALL);
    case PLANE_ERR_LENGTH:      return TR(PL_R_LENGTH);
    case PLANE_ERR_NAME:        return TR(PL_R_NAME);
    default:                    return TR(PL_R_ELSE);
    }
}

const char *pl_name_text(fm_name_t e)
{
    if (e == FM_NAME_EMPTY) {
        return TR(PL_NAME_FIRST);
    }
    return (e == FM_NAME_CHAR) ? TR(PL_N_CHAR) : TR(PL_N_ELSE);
}
