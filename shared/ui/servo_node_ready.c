/**
 * @file servo_node_ready.c
 * @brief LIVE, SWEEP and RUDDER's READY rows and rail reading for a servo
 *        node target; see servo_node_ready.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_node_ready.h"

#include <stdio.h>
#include <string.h>

#include "port_ref.h"
#include "rcnode.h"
#include "servo_node_drive.h"
#include "servo_node_target.h"
#include "srvn_screen.h"
#include "ui_text.h"

/** @brief The row state servo_node_drive_check()'s reason shows, by why. */
static const ui_text_id_t k_row[] = {
    [SND_OK] = TX_COUNT,
    [SND_NO_STREAM] = TX_SND_ROW_NO_STREAM,
    [SND_NOT_READ] = TX_SND_ROW_NOT_READ,
    [SND_NO_SLOT] = TX_SND_ROW_NO_SLOT,
    [SND_THROTTLE] = TX_SND_ROW_THROTTLE,
    [SND_SOURCE] = TX_SND_ROW_SOURCE,
    [SND_RAIL_OFF] = TX_COUNT,
    [SND_PORT_OFF] = TX_COUNT,
};

/** @brief The band's whole line for the rows' reason; the rows keep it. */
static char s_why[128];

/** @brief Whether the bench is SAFE with nothing arming it. */
static bool node_safe(void)
{
    return !s.gate.armed && !s.gate.arm_asked;
}

bool node_ready_port_row(rdy_row_t *r)
{
    const unsigned k = servo_node_target();
    if (k == 0u) {
        return false;
    }
    r->label = TR(SVH_PORT);
    r->fix = true;
    port_ref_t ref;
    char name[16] = "";
    if (port_ref_node(k, &ref)) {
        (void)port_ref_compact(&ref, name, sizeof(name));
    }
    const snd_why_t why = servo_node_drive_check(k);
    if (why != SND_OK && k_row[why] != TX_COUNT) {
        r->st = (uint8_t)(why == SND_SOURCE && !node_safe() ? RDY_WARN
                                                            : RDY_BAD);
        r->why = servo_node_drive_refusal(k, s_why, sizeof(s_why));
        snprintf(r->value, sizeof(r->value), "%s", ui_tr(k_row[why]));
        return true;
    }
    snd_reading_t rd;
    if (servo_node_drive_reading(k, &rd) && rd.out_us != 0u) {
        snprintf(r->value, sizeof(r->value), TR(SND_ROW_OUT), name,
                 (unsigned)rd.out_us);
    } else {
        snprintf(r->value, sizeof(r->value), TR(SND_ROW_OUT_NONE), name);
    }
    r->st = (uint8_t)RDY_OK;
    return true;
}

bool node_ready_supply_row(rdy_row_t *r)
{
    const unsigned k = servo_node_target();
    if (k == 0u) {
        return false;
    }
    r->label = TR(SND_RAIL);
    const srv_view_t *v = srvn_screen_view();
    const snd_why_t why = servo_node_drive_check(k);
    if (!v->fresh || why == SND_NO_STREAM) {
        r->st = (uint8_t)RDY_BAD;
        r->why = servo_node_drive_refusal(k, s_why, sizeof(s_why));
        snprintf(r->value, sizeof(r->value), "--");
        return true;
    }
    const uint16_t bit = (uint16_t)(1u << (k - 1u));
    if ((v->f.flags & RCNODE_SF_RAIL) == 0u) {
        r->st = (uint8_t)RDY_BAD;
        r->why = servo_node_drive_refusal(k, s_why, sizeof(s_why));
        snprintf(r->value, sizeof(r->value), "%s", ui_on_off(0));
    } else if ((v->f.fitted & bit) != 0u && (v->f.port_on & bit) == 0u) {
        r->st = (uint8_t)RDY_BAD;
        r->why = servo_node_drive_refusal(k, s_why, sizeof(s_why));
        snprintf(r->value, sizeof(r->value), TR(SND_ROW_OFF), k);
    } else {
        r->st = (uint8_t)RDY_LIVE;
        snprintf(r->value, sizeof(r->value), "%s %u.%02uV", ui_on_off(1),
                 (unsigned)(v->f.rail_mv / 1000u),
                 (unsigned)(v->f.rail_mv % 1000u / 10u));
    }
    return true;
}

bool node_ready_port_tap(void)
{
    const unsigned k = servo_node_target();
    return k != 0u && node_safe() && servo_node_drive_source(k);
}

bool node_ready_rail(rail_t *r)
{
    const unsigned k = servo_node_target();
    if (k == 0u) {
        return false;
    }
    memset(r, 0, sizeof(*r));
    snd_reading_t rd;
    if (!servo_node_drive_reading(k, &rd)) {
        return true;
    }
    r->v_ok = rd.v_ok;
    r->i_ok = rd.i_ok;
    r->v = (float)rd.mv / 1000.0f;
    r->i = (float)rd.ma / 1000.0f;
    r->p = r->v * r->i;
    const int32_t ma = rd.ma;
    r->q_a = (ma >= 0) ? (ma + 5) / 10 : -((5 - ma) / 10);
    return true;
}
