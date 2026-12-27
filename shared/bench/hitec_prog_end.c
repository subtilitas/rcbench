/**
 * @file
 * @brief The end of a CONNECT nobody waits for, of the programmer for
 *        servos by Hitec: its ABORT and the port let go; which start came
 *        before an error, and what the port reads.  See hitec_prog.h.
 *
 * Hitec is a name or trademark of its owner; it is used here only to say
 * which servos this module works with.
 *
 * SPDX-License-Identifier: MIT
 */
#include "hitec_prog_int.h"
#include "link_pages_hitec.h"

bool hitec_prog_cmd_late(const hitec_prog_cmd_t *c, uint32_t errors, uint32_t offs)
{
    return c->kind == (uint8_t)HITEC_PROG_CMD_OPEN
           && (c->errors != errors || c->offs != offs);
}

hitec_prog_msg_id_t hpe_cut_by(const hitec_prog_t *p, hitec_prog_msg_id_t m)
{
    /* Up to the CONNECT's first read (have_servo): a later operation of the
     * session has its own reason. */
    return !p->have_servo && p->f.offs != p->offs && p->f.errors == p->errors
               ? HITEC_PROG_MSG_OFF_ASKED : m;
}

bool hpe_off_ends(hitec_prog_t *p)
{
    if (p->f.offs == p->offs) {
        return false;
    }
    (void)hpg_say2(p, hpe_cut_by(p, HITEC_PROG_MSG_ERROR), 0u, 0u);
    p->st = ST_IDLE;
    return true;
}

bool hitec_prog_connecting(const hitec_prog_t *p)
{
    const hitec_prog_state_t st = hitec_prog_state(p);

    return st == HITEC_PROG_OPENING || st == HITEC_PROG_ENTERING
        || (st == HITEC_PROG_READING && p->op == OP_READ && !p->have_servo);
}

void hitec_prog_give_up(hitec_prog_t *p, bool cut)
{
    hitec_prog_abort(p);
    p->letting_go = true;
    p->no_exit = cut;
}

void hpe_let_go(hitec_prog_t *p)
{
    if (!p->letting_go || p->st != ST_IDLE || p->wait != W_NONE
        || p->cmd_ready) {
        return;
    }
    p->letting_go = false;
    if (!p->owned) {
        return;                 /* the OPEN did not take the port */
    }
    if (p->no_exit || !p->ses.in_mode) {
        p->st = ST_CLOSING;
        hpg_send_bare(p, HITEC_PROG_CMD_CLOSE, p->port);
        return;
    }
    (void)hitec_session_leave(&p->ses);
    p->st = ST_SES;
    p->op = OP_LEAVE;
}

bool hitec_prog_stopped(const hitec_prog_t *p)
{
    return p->fed && p->f.rd.known && p->f.rd.held && p->f.rd.stopped;
}

bool hitec_prog_rail(const hitec_prog_t *p)
{
    return p->fed && (p->f.rd.flags & LINK_HT_F_RAIL) != 0u;
}

bool hitec_prog_joint_entry(const hitec_prog_t *p)
{
    return p->fed && p->f.rd.minor >= LINK_MINOR_HITEC_ENTRY;
}
