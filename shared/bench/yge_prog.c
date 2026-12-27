/**
 * @file
 * @brief Programming for YGE ESCs as a screen runs it.  See yge_prog.h.
 *
 * The slot of its one command, ABORT in it, the flow and the messages are
 * prog_slot.c's; here is what a command carries and what else refuses it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "yge_prog.h"

#include <string.h>

#include "link_pages_yge.h"
#include "openyge_guard.h"
#include "openyge_session.h"
#include "yge_prog_int.h"

/** @brief The page's numbers. */
static const prog_slot_kind_t k_kind = {
    .op_leave = LINK_YGE_OP_LEAVE,
    .ses_cut = { OY_ABORTED, OY_ABORTED },
};

page_req_start_t yge_prog_cmd_send(const yge_prog_cmd_t *c, yge_link_t *l)
{
    switch (c->h.kind) {
    case PROG_CMD_OPEN:
        return yge_link_open(l, c->port, c->h.id);
    case PROG_CMD_ENTER:
        return yge_link_enter(l, &c->power, c->h.id);
    case PROG_CMD_WRITE:
        return yge_link_write(l, c->draft, c->n, c->reads, c->read_crc, c->h.id);
    default:
        return prog_cmd_send(&c->h, &l->req, k_kind.op_leave);
    }
}

void yge_prog_init(yge_prog_t *p)
{
    if (p != NULL) {
        memset(p, 0, sizeof(*p));
        prog_slot_init(&p->s, &k_kind);
    }
}

void yge_prog_gate_set(yge_prog_t *p, yge_prog_gate_t *g)
{
    if (p != NULL) {
        p->s.gate = g;
    }
}

prog_seen_t yge_prog_seen(const yge_prog_t *p)
{
    const yge_prog_feed_t *f = &p->f;

    return (prog_seen_t){
        .phase = f->rd.phase, .known = f->rd.known, .held = f->rd.held,
        .state = f->rd.state, .flags = f->rd.flags, .result = f->rd.result,
        .ses = f->rd.ses, .answer_id = f->answer_id, .answer = f->answer,
        .outcomes = f->outcomes, .outcome = &f->outcome, .stopped = f->stopped,
        .armed = f->armed, .errors = f->errors, .offs = f->offs,
        .now_ms = f->now_ms,
    };
}

yge_prog_cmd_t *yge_prog_go(yge_prog_t *p, prog_msg_t why, uint8_t flow, uint8_t kind)
{
    const prog_seen_t now = yge_prog_seen(p);

    if (prog_slot_go(&p->s, &now, why, flow, kind) != PROG_MSG_NONE) {
        return NULL;
    }
    memset(&p->out, 0, sizeof(p->out));
    return &p->out;
}

/**
 * @brief A command that carries nothing, unless its gate refused it.
 * @param p    The model.
 * @param why  What the gate said.
 * @param flow What it is part of.
 * @param kind What it asks.
 * @return @p why
 */
static prog_msg_t plain(yge_prog_t *p, prog_msg_t why, uint8_t flow, uint8_t kind)
{
    (void)yge_prog_go(p, why, flow, kind);
    return why;
}

/**
 * @brief The gate of an operation on an ESC that answered.
 * @param p The model.
 * @return PROG_MSG_NONE, or why not.
 */
static prog_msg_t ready_why(const yge_prog_t *p)
{
    const prog_seen_t now = yge_prog_seen(p);

    return prog_slot_state_why(&p->s, &now, PAGE_REQ_ST_READY);
}

prog_msg_t yge_prog_free_why(const yge_prog_t *p)
{
    const prog_seen_t now = yge_prog_seen(p);

    return prog_slot_free_why(&p->s, &now);
}

void yge_prog_feed(yge_prog_t *p, const yge_prog_feed_t *f)
{
    if (p == NULL || f == NULL) {
        return;
    }
    p->f = *f;
    const prog_seen_t now = yge_prog_seen(p);
    const uint8_t made = prog_slot_feed(&p->s, &now);

    if (made != (uint8_t)PROG_CMD_NONE) {
        memset(&p->out, 0, sizeof(p->out));
        if (made == (uint8_t)PROG_CMD_ENTER) {
            p->out.power = p->conn.power;
        }
    }
    yge_prog_backup_follow(p);
}

bool yge_prog_next_cmd(yge_prog_t *p, yge_prog_cmd_t *out)
{
    if (p == NULL || out == NULL || !prog_slot_take(&p->s, &p->out.h)) {
        return false;
    }
    *out = p->out;
    return true;
}

/**
 * @brief Whether the values of a CONNECT or an ENTER are out of range: the
 *        boot wait, and for SWITCHED the voltage and the limit.
 * @param p The model.
 * @param w The power.
 * @return true when the values of a CONNECT or an ENTER are out of range.
 */
static bool power_out_of_range(const yge_prog_t *p, const yge_link_power_t *w)
{
    if (w->power >= (uint8_t)LINK_YGE_POWER_COUNT || w->boot_ms < OY_BOOT_MS_MIN
        || w->boot_ms > OY_BOOT_MS_MAX) {
        return true;
    }
    return w->power == (uint8_t)LINK_YGE_SWITCHED
           && prog_slot_supply_over(&p->s, w->mv, w->ma);
}

prog_msg_t yge_prog_connect_why(const yge_prog_t *p, const yge_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_RANGE;
    }
    const prog_seen_t now = yge_prog_seen(p);
    prog_msg_t m = prog_slot_wire_why(&p->s, &now);

    if (m == PROG_MSG_NONE && now.held) {
        m = PROG_MSG_HELD;
    }
    if (m == PROG_MSG_NONE && ((c->port >= 4u && !YGE_PROG_IS_NODE(c->port))
            || power_out_of_range(p, &c->power))) {
        m = PROG_MSG_RANGE;
    }
    return m;
}

prog_msg_t yge_prog_connect(yge_prog_t *p, const yge_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_RANGE;
    }
    const prog_msg_t m = yge_prog_connect_why(p, c);
    yge_prog_cmd_t *out = yge_prog_go(p, m, PROG_FLOW_CONNECT, PROG_CMD_OPEN);

    if (out != NULL) {
        p->conn = *c;
        out->port = c->port;
    }
    return m;
}

prog_msg_t yge_prog_hand_done(yge_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_seen_t now = yge_prog_seen(p);

    return plain(p, prog_slot_state_why(&p->s, &now, PAGE_REQ_ST_HAND_WAIT),
                 PROG_FLOW_CONNECT, PROG_CMD_HAND_DONE);
}

prog_msg_t yge_prog_again_why(const yge_prog_t *p, const yge_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_seen_t now = yge_prog_seen(p);
    const prog_msg_t m = prog_slot_state_why(&p->s, &now, PAGE_REQ_ST_OPEN);

    return m == PROG_MSG_NONE && power_out_of_range(p, &c->power) ? PROG_MSG_RANGE : m;
}

prog_msg_t yge_prog_enter_again(yge_prog_t *p, const yge_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_msg_t m = yge_prog_again_why(p, c);
    yge_prog_cmd_t *out = yge_prog_go(p, m, PROG_FLOW_CONNECT, PROG_CMD_ENTER);

    if (out != NULL) {
        p->conn = *c;
        out->power = c->power;
    }
    return m;
}

prog_msg_t yge_prog_read(yge_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    return plain(p, ready_why(p), PROG_FLOW_ONE, PROG_CMD_READ);
}

prog_msg_t yge_prog_write_gate(const yge_prog_t *p, uint16_t n,
                               uint16_t reads, uint16_t read_crc)
{
    const yge_link_image_t *im = &p->f.image;
    const uint16_t fl = p->f.rd.flags;
    const prog_msg_t m = ready_why(p);

    if (m != PROG_MSG_NONE) {
        return m;
    }
    if ((fl & LINK_YP_F_HAVE_READ) == 0u || im->gen == 0u) {
        return PROG_MSG_NOT_READ;
    }
    if ((fl & LINK_YP_F_WRITABLE) == 0u) {
        return PROG_MSG_READ_ONLY;
    }
    if (im->reads != p->f.rd.reads || im->read_crc != p->f.rd.read_crc
        || n != im->entries || reads != im->reads || read_crc != im->read_crc) {
        return PROG_MSG_STALE;
    }
    return PROG_MSG_NONE;
}

void yge_prog_write_go(yge_prog_t *p, const uint16_t *draft, uint16_t n,
                       uint16_t reads, uint16_t read_crc)
{
    yge_prog_cmd_t *c = yge_prog_go(p, PROG_MSG_NONE, PROG_FLOW_ONE, PROG_CMD_WRITE);

    c->reads = reads;
    c->read_crc = read_crc;
    c->n = n;
    memcpy(c->draft, draft, (size_t)n * sizeof(draft[0]));
}

/**
 * @brief The guard's word on a draft, as the IOmcu's guard would judge it.
 * @param p     the model
 * @param draft the draft
 * @param n     its values
 * @return PROG_MSG_NONE, or PROG_MSG_GUARD with the reason said
 */
static prog_msg_t guard_judge(yge_prog_t *p, const uint16_t *draft,
                              uint16_t n)
{
    oy_guard_t g;
    uint16_t bad = 0u;

    if (!yge_prog_guard_of(p, &g)) {
        return prog_slot_say(&p->s, PROG_MSG_NOT_READ, 0u);
    }
    const oy_ref_t r = oy_guard_approve(&g, draft, n, g.read_no, g.read_crc,
                                        &bad);

    if (r == OY_REF_NONE) {
        return PROG_MSG_NONE;
    }
    p->bad = bad;
    return prog_slot_say(&p->s, PROG_MSG_GUARD, (uint16_t)r);
}

prog_msg_t yge_prog_write(yge_prog_t *p, const uint16_t *draft, uint16_t n,
                          uint16_t reads, uint16_t read_crc)
{
    if (p == NULL || draft == NULL) {
        return PROG_MSG_BUSY;
    }
    const yge_link_image_t *im = &p->f.image;
    /* The draft's own base, never the copy held now: a draft of an earlier
     * read is STALE here, and the page refuses it on the same numbers. */
    prog_msg_t m = yge_prog_write_gate(p, n, reads, read_crc);

    if (m == PROG_MSG_READ_ONLY) {
        return prog_slot_say(&p->s, m, p->f.rd.ro_why);
    }
    if (m == PROG_MSG_NONE
        && memcmp(draft, im->value, (size_t)n * sizeof(draft[0])) == 0) {
        m = PROG_MSG_NO_CHANGE;
    }
    if (m == PROG_MSG_NONE
        && p->backup_state == (uint8_t)YGE_PROG_BACKUP_NONE) {
        m = PROG_MSG_NOT_READ;
    }
    if (m != PROG_MSG_NONE) {
        return prog_slot_say(&p->s, m, 0u);
    }
    m = guard_judge(p, draft, n);
    if (m != PROG_MSG_NONE) {
        return m;
    }
    (void)prog_slot_say(&p->s, PROG_MSG_NONE, 0u);
    if (p->backup_state != (uint8_t)YGE_PROG_BACKUP_HELD) {
        yge_prog_write_go(p, draft, n, reads, read_crc);
        return PROG_MSG_NONE;
    }
    /* The first write of the session: the backup to the card first. */
    p->s.flow = PROG_FLOW_BACKUP;
    memcpy(p->pend, draft, (size_t)n * sizeof(draft[0]));
    p->pend_n = n;
    p->pend_reads = reads;
    p->pend_crc = read_crc;
    p->card_ms = p->f.now_ms;
    p->card_owed = (uint8_t)(p->card_out != 0u ? 0u : 1u);
    return PROG_MSG_NONE;
}

prog_msg_t yge_prog_leave(yge_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    /* STOP latched does not hold back a CLOSE; an ARM cannot stand under a
     * hold. */
    return plain(p, yge_prog_free_why(p), PROG_FLOW_LEAVE,
                 p->f.rd.state == (uint8_t)LINK_YGE_READY ? PROG_CMD_LEAVE
                                                          : PROG_CMD_CLOSE);
}

prog_msg_t yge_prog_clear(yge_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_seen_t now = yge_prog_seen(p);

    return plain(p, prog_slot_wire_why(&p->s, &now), PROG_FLOW_ONE, PROG_CMD_CLEAR);
}

prog_msg_t yge_prog_close(yge_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    return plain(p, yge_prog_free_why(p), PROG_FLOW_ONE, PROG_CMD_CLOSE);
}

void yge_prog_abort(yge_prog_t *p)
{
    if (p != NULL) {
        const prog_seen_t now = yge_prog_seen(p);

        prog_slot_abort(&p->s, &now);
        memset(&p->out, 0, sizeof(p->out));
        p->card_owed = 0u;
    }
}

uint16_t yge_prog_bad(const yge_prog_t *p)
{
    return p != NULL ? p->bad : 0u;
}

bool yge_prog_idle(const yge_prog_t *p)
{
    if (p == NULL) {
        return false;
    }
    const prog_seen_t now = yge_prog_seen(p);

    return prog_slot_idle(&p->s, &now);
}

bool yge_prog_port_taken(const yge_link_readout_t *rd)
{
    return rd != NULL && rd->known && rd->held;
}

int yge_prog_taken_port(const yge_link_readout_t *rd)
{
    return yge_prog_port_taken(rd) && rd->port < 4u ? (int)rd->port : -1;
}

bool yge_prog_holds_port(const yge_prog_t *p)
{
    if (p == NULL) {
        return false;
    }
    const prog_seen_t now = yge_prog_seen(p);

    return prog_slot_holds_port(&p->s, &now);
}
