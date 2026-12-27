/**
 * @file
 * @brief The programmer for an ESC over its signal wire.  See esc_prog.h.
 *
 * The slot of its one command, ABORT in it, the flow and the messages are
 * prog_slot.c's; here is what a command carries and what else refuses it.
 *
 * SPDX-License-Identifier: MIT
 */
#include "esc_prog.h"

#include <string.h>

#include "esc_prog_int.h"
#include "ew_session.h"

/** @brief The page's numbers. */
static const prog_slot_kind_t k_kind = {
    .op_leave = LINK_ESC_OP_LEAVE,
    .ses_cut = { EW_SES_ERR_ABORTED, EW_SES_ERR_STOPPED },
};

page_req_start_t esc_prog_cmd_send(const esc_prog_cmd_t *c, esc_link_t *l)
{
    switch (c->h.kind) {
    case PROG_CMD_OPEN:
        return esc_link_open(l, c->target, c->h.id);
    case PROG_CMD_ENTER:
        return esc_link_enter(l, &c->power, c->h.id);
    case PROG_CMD_WRITE:
        return esc_link_write(l, c->draft, c->len, c->reads, c->read_crc, c->h.id);
    case PROG_CMD_RESTORE:
        return esc_link_restore(l, c->draft, c->len, c->identity, c->reads,
                                c->read_crc, c->h.id);
    default:
        return prog_cmd_send(&c->h, &l->req, k_kind.op_leave);
    }
}

void esc_prog_init(esc_prog_t *p)
{
    if (p != NULL) {
        memset(p, 0, sizeof(*p));
        prog_slot_init(&p->s, &k_kind);
    }
}

void esc_prog_gate_set(esc_prog_t *p, esc_prog_gate_t *g)
{
    if (p != NULL) {
        p->s.gate = g;
    }
}

prog_seen_t esc_prog_seen(const esc_prog_t *p)
{
    const esc_prog_feed_t *f = &p->f;

    return (prog_seen_t){
        .phase = f->rd.phase, .known = f->rd.known, .held = f->rd.held,
        .state = f->rd.state, .flags = f->rd.flags, .result = f->rd.result,
        .ses = f->rd.ses, .answer_id = f->answer_id, .answer = f->answer,
        .outcomes = f->outcomes, .outcome = &f->outcome, .stopped = f->stopped,
        .armed = f->armed, .errors = f->errors, .offs = f->offs,
        .now_ms = f->now_ms,
    };
}

esc_prog_cmd_t *esc_prog_go(esc_prog_t *p, prog_msg_t why, uint8_t flow, uint8_t kind)
{
    const prog_seen_t now = esc_prog_seen(p);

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
static prog_msg_t plain(esc_prog_t *p, prog_msg_t why, uint8_t flow, uint8_t kind)
{
    (void)esc_prog_go(p, why, flow, kind);
    return why;
}

/**
 * @brief The gate of an operation on an ESC that answered.
 * @param p The model.
 * @return PROG_MSG_NONE, or why not.
 */
static prog_msg_t ready_why(const esc_prog_t *p)
{
    const prog_seen_t now = esc_prog_seen(p);

    return prog_slot_state_why(&p->s, &now, PAGE_REQ_ST_READY);
}

prog_msg_t esc_prog_free_why(const esc_prog_t *p)
{
    const prog_seen_t now = esc_prog_seen(p);

    return prog_slot_free_why(&p->s, &now);
}

void esc_prog_feed(esc_prog_t *p, const esc_prog_feed_t *f)
{
    if (p == NULL || f == NULL) {
        return;
    }
    p->f = *f;
    const prog_seen_t now = esc_prog_seen(p);
    const uint8_t made = prog_slot_feed(&p->s, &now);

    if (made != (uint8_t)PROG_CMD_NONE) {
        memset(&p->out, 0, sizeof(p->out));
        if (made == (uint8_t)PROG_CMD_ENTER) {
            p->out.power = p->conn.power;
        }
    }
    esc_prog_backup_follow(p);
}

bool esc_prog_next_cmd(esc_prog_t *p, esc_prog_cmd_t *out)
{
    if (p == NULL || out == NULL || !prog_slot_take(&p->s, &p->out.h)) {
        return false;
    }
    *out = p->out;
    return true;
}

/**
 * @brief Whether a SWITCHED power's voltage or limit is out of range.
 * @param p The model.
 * @param w The power.
 * @return true when a SWITCHED power's voltage or limit is out of range.
 */
static bool power_out_of_range(const esc_prog_t *p, const esc_link_power_t *w)
{
    return w->power == (uint8_t)LINK_ESC_SWITCHED
           && prog_slot_supply_over(&p->s, w->mv, w->ma);
}

prog_msg_t esc_prog_connect_why(const esc_prog_t *p, const esc_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_RANGE;
    }
    const prog_seen_t now = esc_prog_seen(p);
    prog_msg_t m = prog_slot_wire_why(&p->s, &now);

    if (m == PROG_MSG_NONE && now.held) {
        m = PROG_MSG_HELD;
    }
    if (m == PROG_MSG_NONE && power_out_of_range(p, &c->power)) {
        m = PROG_MSG_RANGE;
    }
    return m;
}

prog_msg_t esc_prog_connect(esc_prog_t *p, const esc_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_RANGE;
    }
    const prog_msg_t m = esc_prog_connect_why(p, c);
    esc_prog_cmd_t *out = esc_prog_go(p, m, PROG_FLOW_CONNECT, PROG_CMD_OPEN);

    if (out != NULL) {
        p->conn = *c;
        out->target = c->target;
        p->backup_state = (uint8_t)ESC_PROG_BACKUP_NONE;
    }
    return m;
}

prog_msg_t esc_prog_hand_done(esc_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_seen_t now = esc_prog_seen(p);

    return plain(p, prog_slot_state_why(&p->s, &now, PAGE_REQ_ST_HAND_WAIT),
                 PROG_FLOW_CONNECT, PROG_CMD_HAND_DONE);
}

prog_msg_t esc_prog_again_why(const esc_prog_t *p, const esc_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_seen_t now = esc_prog_seen(p);
    const prog_msg_t m = prog_slot_state_why(&p->s, &now, PAGE_REQ_ST_OPEN);

    return m == PROG_MSG_NONE && power_out_of_range(p, &c->power) ? PROG_MSG_RANGE : m;
}

prog_msg_t esc_prog_enter_again(esc_prog_t *p, const esc_prog_connect_t *c)
{
    if (p == NULL || c == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_msg_t m = esc_prog_again_why(p, c);
    esc_prog_cmd_t *out = esc_prog_go(p, m, PROG_FLOW_CONNECT, PROG_CMD_ENTER);

    if (out != NULL) {
        out->power = c->power;
    }
    return m;
}

prog_msg_t esc_prog_read(esc_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    return plain(p, ready_why(p), PROG_FLOW_ONE, PROG_CMD_READ);
}

prog_msg_t esc_prog_write(esc_prog_t *p, const uint8_t *draft, uint16_t len)
{
    if (p == NULL || draft == NULL) {
        return PROG_MSG_BUSY;
    }
    const esc_link_image_t *im = &p->f.image;
    prog_msg_t m = ready_why(p);

    if (m == PROG_MSG_NONE) {
        const uint16_t fl = p->f.rd.flags;

        if ((fl & LINK_EW_F_ERASED) != 0u) {
            m = PROG_MSG_ERASED;
        } else if ((fl & LINK_EW_F_HAVE_READ) == 0u || im->gen == 0u) {
            m = PROG_MSG_NOT_READ;
        } else if ((fl & LINK_EW_F_WRITABLE) == 0u) {
            m = PROG_MSG_READ_ONLY;
        } else if (im->reads != p->f.rd.reads
                   || im->read_crc != p->f.rd.read_crc || len != im->len) {
            m = PROG_MSG_STALE;
        } else if (memcmp(draft, im->page, len) == 0) {
            m = PROG_MSG_NO_CHANGE;
        } else if (p->backup_state != (uint8_t)ESC_PROG_BACKUP_SETTLED) {
            m = PROG_MSG_BACKUP_FIRST;
        }
    }
    esc_prog_cmd_t *c = esc_prog_go(p, m, PROG_FLOW_ONE, PROG_CMD_WRITE);

    if (c != NULL) {
        c->reads = im->reads;
        c->read_crc = im->read_crc;
        c->len = len;
        memcpy(c->draft, draft, len);
    }
    return m;
}

prog_msg_t esc_prog_leave(esc_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    /* STOP latched does not hold back a CLOSE; an ARM cannot stand under a
     * hold.  An erased AM32 refuses a LEAVE: the pin goes back and the supply
     * goes off. */
    const bool leaves = p->f.rd.state == (uint8_t)LINK_ESC_READY
                        && (p->f.rd.flags & LINK_EW_F_ERASED) == 0u;
    const prog_msg_t m = plain(p, esc_prog_free_why(p), PROG_FLOW_LEAVE,
                               leaves ? PROG_CMD_LEAVE : PROG_CMD_CLOSE);

    if (m == PROG_MSG_NONE) {
        p->backup_state = (uint8_t)ESC_PROG_BACKUP_NONE;
    }
    return m;
}

prog_msg_t esc_prog_clear(esc_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_seen_t now = esc_prog_seen(p);

    return plain(p, prog_slot_wire_why(&p->s, &now), PROG_FLOW_ONE, PROG_CMD_CLEAR);
}

prog_msg_t esc_prog_close(esc_prog_t *p)
{
    if (p == NULL) {
        return PROG_MSG_BUSY;
    }
    const prog_msg_t m = plain(p, esc_prog_free_why(p), PROG_FLOW_ONE, PROG_CMD_CLOSE);

    if (m == PROG_MSG_NONE) {
        p->backup_state = (uint8_t)ESC_PROG_BACKUP_NONE;
    }
    return m;
}

void esc_prog_abort(esc_prog_t *p)
{
    if (p != NULL) {
        const prog_seen_t now = esc_prog_seen(p);

        prog_slot_abort(&p->s, &now);
        memset(&p->out, 0, sizeof(p->out));
    }
}

void esc_prog_word_clear(esc_prog_t *p)
{
    if (p != NULL) {
        (void)prog_slot_say(&p->s, PROG_MSG_NONE, 0u);
    }
}

void esc_prog_word_on_free(esc_prog_t *p)
{
    if (p == NULL) {
        return;
    }
    switch (p->s.msg) {
    case PROG_MSG_LEFT:
    case PROG_MSG_NO_LINK:
    case PROG_MSG_NO_PAGE:
    case PROG_MSG_REFUSED:
    case PROG_MSG_NO_LINE:
    case PROG_MSG_SUPPLY:
    case PROG_MSG_TIMEOUT:
    case PROG_MSG_CUT:
    case PROG_MSG_SESSION:
    case PROG_MSG_NOT_BACK:
    case PROG_MSG_NO_ANSWER:
    case PROG_MSG_RESTARTED:
    case PROG_MSG_NACK:
    case PROG_MSG_DROPPED:
    case PROG_MSG_ERROR:
    case PROG_MSG_OFF_ASKED:
    case PROG_MSG_MOVED:
        break;
    default:
        (void)prog_slot_say(&p->s, PROG_MSG_NONE, 0u);
        break;
    }
}

bool esc_prog_idle(const esc_prog_t *p)
{
    if (p == NULL) {
        return false;
    }
    const prog_seen_t now = esc_prog_seen(p);

    return prog_slot_idle(&p->s, &now);
}

bool esc_prog_port_taken(const esc_link_readout_t *rd)
{
    return rd != NULL && rd->known && rd->held;
}

int esc_prog_taken_port(const esc_link_readout_t *rd)
{
    if (!esc_prog_port_taken(rd)
        || (rd->target & (uint16_t)LINK_EW_TARGET_PORT) == 0u) {
        return -1;
    }
    const unsigned port = rd->target & 0xFFu;

    return port < 4u ? (int)port : -1;
}

bool esc_prog_holds_port(const esc_prog_t *p)
{
    if (p == NULL) {
        return false;
    }
    const prog_seen_t now = esc_prog_seen(p);

    return prog_slot_holds_port(&p->s, &now);
}
