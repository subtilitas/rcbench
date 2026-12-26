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

/** @brief The band's whole line for the rows' reason; the rows keep it. */
static char s_why[128];

/**
 * @brief Whether the bench is SAFE with nothing arming it.
 * @return false while the bench is ARMED or an ARM is asked for
 */
static bool node_safe(void)
{
    return !s.gate.armed && !s.gate.arm_asked;
}

node_cause_t node_ready_cause(unsigned k)
{
    if (servo_node_target_refusal(k, NULL, 0u)) {
        return NODE_CAUSE_PORT;
    }
    switch (servo_node_drive_check(k)) {
    case SND_OK:       return NODE_CAUSE_NONE;
    case SND_RAIL_OFF:
    case SND_PORT_OFF: return NODE_CAUSE_RAIL;
    default:           return NODE_CAUSE_PORT;
    }
}

/** @brief Why the port takes no commands, as ARM's row and the band have it.
 *  @param k the port  @return the text; NULL for a port that does */
static const char *port_why(unsigned k)
{
    return servo_node_target_refusal(k, s_why, sizeof(s_why))
               ? s_why : servo_node_drive_refusal(k, s_why, sizeof(s_why));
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
    char name[32] = "";
    if (port_ref_node(k, &ref)) {
        (void)port_ref_compact(&ref, name, sizeof(name));
    }
    if (node_ready_cause(k) == NODE_CAUSE_PORT) {
        const snd_why_t why = servo_node_drive_check(k);
        const char *tag = servo_node_drive_tag(why);
        const bool gone = servo_node_target_refusal(k, NULL, 0u);
        r->st = (uint8_t)(!gone && why == SND_SOURCE && !node_safe()
                              ? RDY_WARN : RDY_BAD);
        ready_set_why(r, port_why(k));
        if (!gone && tag != NULL) {
            snprintf(r->value, sizeof(r->value), "%s", tag);
        }
        r->fix = r->st != (uint8_t)RDY_BAD || ready_port_fix(r->why);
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
    r->why = port_why(k);
    const srv_view_t *v = srvn_screen_view();
    const node_cause_t cause = node_ready_cause(k);
    const bool on = v->fresh && (v->f.flags & RCNODE_SF_RAIL) != 0u;
    char volts[16];
    snprintf(volts, sizeof(volts), "%u.%02uV",
             (unsigned)(v->f.rail_mv / 1000u),
             (unsigned)(v->f.rail_mv % 1000u / 10u));
    if (cause == NODE_CAUSE_RAIL) {
        /* Its own reason: the rail off, or the port's switch. */
        r->st = (uint8_t)RDY_BAD;
        if (on) {
            snprintf(r->value, sizeof(r->value), TR(SND_ROW_OFF), k);
        } else {
            snprintf(r->value, sizeof(r->value), "%s", ui_on_off(0));
        }
    } else {
        /* PORT has the reason: the row follows it. */
        r->st = (uint8_t)RDY_IDLE;
        snprintf(r->value, sizeof(r->value), "--");
    }
    if (on) {
        ready_say_on(r, ui_on_off(1), volts);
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
