/**
 * @file
 * @brief The one command slot of an ESC session's model.  See prog_slot.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "prog_slot.h"

#include <stddef.h>
#include <string.h>

#include "link_pages_esc.h"
#include "link_pages_yge.h"

/** @brief The results with one number on both pages: a link_esc_result_t and a
 *         link_yge_result_t. */
enum {
    RES_NO_LINE = LINK_ESC_RESULT_NO_LINE,   /**< no resources for the line   */
    RES_SUPPLY = LINK_ESC_RESULT_SUPPLY,     /**< the supply failed           */
    RES_TIMEOUT = LINK_ESC_RESULT_TIMEOUT,   /**< BY HAND: no word in time    */
    RES_CUT = LINK_ESC_RESULT_CUT,           /**< a stop ended it             */
    RES_SESSION = LINK_ESC_RESULT_SESSION,   /**< the session ended           */
    RES_NOT_BACK = LINK_ESC_RESULT_NOT_BACK, /**< the pin did not come back   */
};

_Static_assert((int)RES_NO_LINE == (int)LINK_YGE_RESULT_NO_LINE
               && (int)RES_SUPPLY == (int)LINK_YGE_RESULT_SUPPLY
               && (int)RES_TIMEOUT == (int)LINK_YGE_RESULT_TIMEOUT
               && (int)RES_CUT == (int)LINK_YGE_RESULT_CUT
               && (int)RES_SESSION == (int)LINK_YGE_RESULT_SESSION
               && (int)RES_NOT_BACK == (int)LINK_YGE_RESULT_NOT_BACK, "the results");
_Static_assert(LINK_ESC_SUPPLY_MIN_MV == PROG_SUPPLY_MIN_MV
               && LINK_YGE_SUPPLY_MIN_MV == PROG_SUPPLY_MIN_MV, "the pages' lowest");

/* ----------------------------------------------- the pass and the commands */

void prog_gate_init(prog_gate_t *g)
{
    atomic_store(&g->pass, 0u);
}

bool prog_gate_claim(prog_gate_t *g, uint32_t id)
{
    uint32_t want = id;

    return id != 0u && atomic_compare_exchange_strong(&g->pass, &want, 0u);
}

bool prog_cmd_late(const prog_cmd_t *c, uint32_t errors, uint32_t offs)
{
    return (c->kind == (uint8_t)PROG_CMD_OPEN || c->kind == (uint8_t)PROG_CMD_ENTER)
           && (c->errors != errors || c->offs != offs);
}

bool prog_cmd_allowed(uint8_t kind, bool stopped)
{
    return !stopped || kind == (uint8_t)PROG_CMD_CLOSE
           || kind == (uint8_t)PROG_CMD_LEAVE || kind == (uint8_t)PROG_CMD_ABORT;
}

page_req_start_t prog_cmd_send(const prog_cmd_t *c, page_req_t *r, uint8_t op_leave)
{
    switch (c->kind) {
    case PROG_CMD_HAND_DONE:
        return page_req_plain(r, PAGE_REQ_OP_HAND, c->id);
    case PROG_CMD_READ:
        return page_req_plain(r, PAGE_REQ_OP_READ, c->id);
    case PROG_CMD_LEAVE:
        return page_req_plain(r, op_leave, c->id);
    case PROG_CMD_CLEAR:
        return page_req_plain(r, PAGE_REQ_OP_CLEAR, c->id);
    case PROG_CMD_CLOSE:
        return page_req_plain(r, PAGE_REQ_OP_CLOSE, c->id);
    case PROG_CMD_ABORT:
        page_req_abort(r);
        return PAGE_REQ_START_OK;
    default:
        return PAGE_REQ_START_ARG;
    }
}

/* -------------------------------------------------------------- the gates */

void prog_slot_init(prog_slot_t *s, const prog_slot_kind_t *kind)
{
    memset(s, 0, sizeof(*s));
    s->kind = kind;
    s->next_id = 1u;
}

prog_msg_t prog_slot_say(prog_slot_t *s, prog_msg_t m, uint16_t detail)
{
    s->msg = m;
    s->detail = detail;
    ++s->says;
    return m;
}

prog_msg_t prog_slot_free_why(const prog_slot_t *s, const prog_seen_t *now)
{
    if (s->out_new != 0u && s->out.kind == (uint8_t)PROG_CMD_ABORT) {
        return PROG_MSG_ABORTED;
    }
    return now->phase == PAGE_REQ_READY && s->wait_id == 0u
                   && s->flow == PROG_FLOW_NONE
               ? PROG_MSG_NONE : PROG_MSG_BUSY;
}

prog_msg_t prog_slot_wire_why(const prog_slot_t *s, const prog_seen_t *now)
{
    if (now->armed) {
        return PROG_MSG_ARMED;
    }
    if (now->stopped) {
        return PROG_MSG_STOPPED;
    }
    if (now->phase == PAGE_REQ_DOWN) {
        return PROG_MSG_NO_LINK;
    }
    if (now->phase == PAGE_REQ_NO_PAGE) {
        return PROG_MSG_NO_PAGE;
    }
    return prog_slot_free_why(s, now);
}

prog_msg_t prog_slot_state_why(const prog_slot_t *s, const prog_seen_t *now,
                               uint8_t state)
{
    const prog_msg_t m = prog_slot_wire_why(s, now);

    return m == PROG_MSG_NONE && now->state != state ? PROG_MSG_NOT_READY : m;
}

bool prog_slot_supply_over(const prog_slot_t *s, uint16_t mv, uint16_t ma)
{
    return mv < PROG_SUPPLY_MIN_MV || mv > PROG_SUPPLY_MAX_MV
           || ma < PROG_SUPPLY_MIN_MA || ma > PROG_SUPPLY_MAX_MA
           || (s->limit_mv != 0u && mv > s->limit_mv)
           || (s->limit_ma != 0u && ma > s->limit_ma);
}

/* ------------------------------------------------------------ the commands */

/**
 * @brief A command made, over what the slot holds, and its pass offered.
 * @param s    The slot.
 * @param now  The page.
 * @param kind What it asks.
 * @return @p kind
 */
static uint8_t issue(prog_slot_t *s, const prog_seen_t *now, uint8_t kind)
{
    s->out = (prog_cmd_t){ .kind = kind, .id = s->next_id++,
                           .errors = s->errors, .offs = s->offs };
    if (s->next_id == 0u) {
        s->next_id = 1u;
    }
    s->wait_id = s->out.id;
    s->wait_ms = now->now_ms;
    s->out_new = 1u;
    s->aborted = 0u;
    if (s->gate != NULL) {
        atomic_store(&s->gate->pass, s->out.id);
    }
    return kind;
}

prog_msg_t prog_slot_go(prog_slot_t *s, const prog_seen_t *now, prog_msg_t why,
                        uint8_t flow, uint8_t kind)
{
    if (why != PROG_MSG_NONE) {
        return prog_slot_say(s, why, 0u);
    }
    if (flow == PROG_FLOW_CONNECT) {
        s->errors = now->errors;
        s->offs = now->offs;
        s->was_read = false;
        (void)prog_slot_say(s, PROG_MSG_NONE, 0u);
    }
    s->flow = flow;
    (void)issue(s, now, kind);
    return PROG_MSG_NONE;
}

void prog_slot_abort(prog_slot_t *s, const prog_seen_t *now)
{
    s->flow = PROG_FLOW_NONE;
    (void)issue(s, now, PROG_CMD_ABORT);
    s->wait_id = 0u;
    s->aborted = 1u;
    (void)prog_slot_say(s, PROG_MSG_ABORTED, 0u);
}

bool prog_slot_take(prog_slot_t *s, prog_cmd_t *out)
{
    if (!s->out_new) {
        return false;
    }
    *out = s->out;
    s->out_new = 0u;
    return true;
}

/* ---------------------------------------------------------------- the feed */

/**
 * @brief Whether a supply was asked off since the CONNECT, and no error came:
 *        what a start or a supply that failed is put down to.
 * @param s   The slot.
 * @param now The page.
 * @return true when a supply was asked off since the CONNECT, and no error
 *         came.
 */
static bool off_asked(const prog_slot_t *s, const prog_seen_t *now)
{
    return now->offs != s->offs && now->errors == s->errors;
}

/**
 * @brief What a start cut before the page took it is put down to.
 * @param s   The slot.
 * @param now The page.
 * @return PROG_MSG_OFF_ASKED or PROG_MSG_ERROR.
 */
static prog_msg_t start_cut(const prog_slot_t *s, const prog_seen_t *now)
{
    return off_asked(s, now) ? PROG_MSG_OFF_ASKED : PROG_MSG_ERROR;
}

/**
 * @brief The flow ends with a message.
 * @param s The slot.
 * @param m The message.
 * @return PROG_CMD_NONE
 */
static uint8_t flow_ends(prog_slot_t *s, prog_msg_t m)
{
    s->flow = PROG_FLOW_NONE;
    (void)prog_slot_say(s, m, 0u);
    return PROG_CMD_NONE;
}

/**
 * @brief The step after an OPEN, an ENTER or BY HAND's word that ended well.
 * @param s   The slot.
 * @param now The page.
 * @return The command it made, or PROG_CMD_NONE.
 */
static uint8_t connect_goes_on(prog_slot_t *s, const prog_seen_t *now)
{
    const page_req_outcome_t *o = now->outcome;

    /* A stop between two steps ends the flow: no entry starts under it, nor
     * after an OFF. */
    if (now->offs != s->offs) {
        return flow_ends(s, start_cut(s, now));
    }
    if (now->stopped || now->armed) {
        return flow_ends(s, now->stopped ? PROG_MSG_STOPPED : PROG_MSG_ARMED);
    }
    if (o->op == PAGE_REQ_OP_OPEN) {
        return issue(s, now, PROG_CMD_ENTER);
    }
    if (o->state == PAGE_REQ_ST_HAND_WAIT) {
        return flow_ends(s, PROG_MSG_HAND_WAIT);
    }
    if (o->op == PAGE_REQ_OP_READ) {
        s->was_read = true;
        return flow_ends(s, PROG_MSG_READ_DONE);
    }
    return issue(s, now, PROG_CMD_READ);
}

/**
 * @brief An operation that ended, DONE, in what it was asked for.
 * @param s   The slot.
 * @param now The page.
 * @return The flow's next command, or PROG_CMD_NONE.
 */
static uint8_t ended_well(prog_slot_t *s, const prog_seen_t *now)
{
    const uint8_t op = now->outcome->op;

    if (s->flow == PROG_FLOW_CONNECT) {
        return connect_goes_on(s, now);
    }
    if (s->flow == PROG_FLOW_LEAVE) {
        return op == s->kind->op_leave ? issue(s, now, PROG_CMD_CLOSE)
                                       : flow_ends(s, PROG_MSG_LEFT);
    }
    s->flow = PROG_FLOW_NONE;
    if (op == s->kind->op_leave || op == PAGE_REQ_OP_CLOSE) {
        return flow_ends(s, PROG_MSG_LEFT);
    }
    switch (op) {
    case PAGE_REQ_OP_READ:
        return flow_ends(s, PROG_MSG_READ_DONE);
    case PAGE_REQ_OP_WRITE:
        return flow_ends(s, PROG_MSG_WRITE_DONE);
    case LINK_ESC_OP_RESTORE:
        return flow_ends(s, PROG_MSG_RESTORE_DONE);
    case PAGE_REQ_OP_CLEAR:
        return flow_ends(s, PROG_MSG_CLEARED);
    default:
        return PROG_CMD_NONE;
    }
}

/**
 * @brief What a result of the page says.
 * @param s      The slot.
 * @param now    The page.
 * @param result The result.
 * @param ses    The session's last result.
 * @return true for a result that ended well: nothing was said.
 */
static bool say_result(prog_slot_t *s, const prog_seen_t *now, uint8_t result,
                       uint8_t ses)
{
    prog_msg_t m;

    switch (result) {
    case RES_NO_LINE:
        m = PROG_MSG_NO_LINE;
        break;
    case RES_SUPPLY:
        /* An OFF names a CONNECT it ended, not an operation after it. */
        m = !s->was_read && off_asked(s, now) ? PROG_MSG_OFF_ASKED : PROG_MSG_SUPPLY;
        break;
    case RES_TIMEOUT:
        m = PROG_MSG_TIMEOUT;
        break;
    case RES_CUT:
        m = PROG_MSG_CUT;
        break;
    case RES_SESSION:
        m = PROG_MSG_SESSION;
        break;
    case RES_NOT_BACK:
        m = PROG_MSG_NOT_BACK;
        break;
    default:
        return true;
    }
    (void)prog_slot_say(s, m, m == PROG_MSG_SESSION ? ses : 0u);
    return false;
}

/**
 * @brief An outcome.
 * @param s   The slot.
 * @param now The page.
 * @return The flow's next command, or PROG_CMD_NONE.
 */
static uint8_t take_outcome(prog_slot_t *s, const prog_seen_t *now)
{
    const page_req_outcome_t *o = now->outcome;
    bool well = false;

    switch (o->kind) {
    case PAGE_REQ_OUT_DONE:
        /* CLEAR moves no result: what stands there is what it cleared. */
        well = o->op == PAGE_REQ_OP_CLEAR || say_result(s, now, o->result, o->ses);
        break;
    case PAGE_REQ_OUT_REFUSED:
        (void)prog_slot_say(s, PROG_MSG_REFUSED, o->refusal);
        break;
    case PAGE_REQ_OUT_NACK:
        (void)prog_slot_say(s, PROG_MSG_NACK, o->nack);
        break;
    case PAGE_REQ_OUT_NO_ANSWER:
        (void)prog_slot_say(s, PROG_MSG_NO_ANSWER, 0u);
        break;
    case PAGE_REQ_OUT_RESTARTED:
        (void)prog_slot_say(s, PROG_MSG_RESTARTED, 0u);
        break;
    case PAGE_REQ_OUT_DROPPED:
        (void)prog_slot_say(s, o->error ? start_cut(s, now) : PROG_MSG_DROPPED, 0u);
        break;
    default:
        break;
    }
    /* What an ABORT cut is that ABORT's: a stop's word would name the wrong
     * hand. */
    if (s->aborted != 0u) {
        s->aborted = 0u;
        if (s->msg == PROG_MSG_CUT || s->msg == PROG_MSG_DROPPED
            || (s->msg == PROG_MSG_SESSION
                && (s->detail == s->kind->ses_cut[0]
                    || s->detail == s->kind->ses_cut[1]))) {
            (void)prog_slot_say(s, PROG_MSG_ABORTED, 0u);
        }
    }
    if (well) {
        return ended_well(s, now);
    }
    s->flow = PROG_FLOW_NONE;
    return PROG_CMD_NONE;
}

/**
 * @brief A stop or fault that came with no request running: a hand wait run
 *        out, a stop edge, a supply gone.  The page's result says which.
 * @param s   The slot.
 * @param now The page.
 */
static void watch_flags(prog_slot_t *s, const prog_seen_t *now)
{
    const uint16_t bits = PAGE_REQ_F_FAULT | PAGE_REQ_F_STOPPED;
    const uint16_t up = now->known ? (uint16_t)(now->flags & bits) : 0u;
    const bool rose = (up & (uint16_t)~s->flags_seen) != 0u;

    s->flags_seen = up;
    /* The STOP the link sends after a page that stopped answering is that
     * error's own: its word stays over the CUT.  Any other result, a supply
     * that failed or a pin that did not come back, speaks for itself. */
    const bool own_stop = s->msg == PROG_MSG_NO_ANSWER && now->result == (uint8_t)RES_CUT;

    if (rose && s->flow == PROG_FLOW_NONE && s->wait_id == 0u
        && now->phase == PAGE_REQ_READY && !own_stop) {
        (void)say_result(s, now, now->result, now->ses);
    }
}

/**
 * @brief What the link said to a command it did not take.
 * @param s   The slot.
 * @param now The page.
 * @return The message.
 */
static prog_msg_t answer_says(const prog_slot_t *s, const prog_seen_t *now)
{
    switch (now->answer) {
    case PAGE_REQ_START_DOWN:
        return PROG_MSG_NO_LINK;
    case PAGE_REQ_START_NO_PAGE:
        return PROG_MSG_NO_PAGE;
    case PAGE_REQ_START_ERROR:
        return start_cut(s, now);
    case PAGE_REQ_START_MOVED:
        return PROG_MSG_MOVED;
    default:
        return PROG_MSG_BUSY;
    }
}

/**
 * @brief What the link said to the command out, or that it never reached the
 *        link's task.
 * @param s   The slot.
 * @param now The page.
 */
static void follow_answer(prog_slot_t *s, const prog_seen_t *now)
{
    if (s->wait_id == 0u) {
        return;
    }
    if (now->answer_id == s->wait_id) {
        s->wait_id = 0u;
        if (now->answer != (uint8_t)PAGE_REQ_START_OK) {
            (void)flow_ends(s, answer_says(s, now));
        }
    } else if ((uint32_t)(now->now_ms - s->wait_ms) >= PROG_CMD_WAIT_MS
               && (s->gate == NULL || prog_gate_claim(s->gate, s->wait_id))) {
        /* Never reached the link's task.  The pass is taken back, so it is
         * not carried out later. */
        s->wait_id = 0u;
        s->out_new = 0u;
        (void)flow_ends(s, PROG_MSG_NO_ANSWER);
    }
}

/**
 * @brief Whether a message gives way to the link's state.  WRITE_DONE and
 *        RESTORE_DONE do not: they are the only word of a finished write, and
 *        an error says what ended a flow.
 * @param m The message.
 * @return true when a message gives way to the link's state.
 */
static bool msg_is_good_word(prog_msg_t m)
{
    return m == PROG_MSG_NONE || m == PROG_MSG_READ_DONE || m == PROG_MSG_LEFT
           || m == PROG_MSG_CLEARED || m == PROG_MSG_LOADED
           || m == PROG_MSG_HAND_WAIT || m == PROG_MSG_ABORTED;
}

uint8_t prog_slot_feed(prog_slot_t *s, const prog_seen_t *now)
{
    uint8_t made = PROG_CMD_NONE;

    follow_answer(s, now);
    if (now->outcomes != s->outcomes_seen) {
        s->outcomes_seen = now->outcomes;
        if (s->wait_id == 0u) {
            made = take_outcome(s, now);
        }
    }
    watch_flags(s, now);
    /* The link's state stands in for a good word while it is gone, and goes
     * when it is back.  An error that said what ended a flow stays. */
    if ((now->phase == PAGE_REQ_DOWN || now->phase == PAGE_REQ_NO_PAGE)
        && msg_is_good_word(s->msg)) {
        (void)prog_slot_say(s, now->phase == PAGE_REQ_DOWN ? PROG_MSG_NO_LINK
                                                           : PROG_MSG_NO_PAGE, 0u);
    } else if (now->phase == PAGE_REQ_READY
               && (s->msg == PROG_MSG_NO_LINK || s->msg == PROG_MSG_NO_PAGE)) {
        (void)prog_slot_say(s, PROG_MSG_NONE, 0u);
    }
    return made;
}

/* --------------------------------------------------------- what it says */

void prog_slot_limits(prog_slot_t *s, uint16_t max_mv, uint16_t max_ma)
{
    if (s != NULL) {
        s->limit_mv = max_mv;
        s->limit_ma = max_ma;
    }
}

prog_msg_t prog_slot_message(const prog_slot_t *s, uint16_t *detail)
{
    if (s == NULL) {
        return PROG_MSG_NONE;
    }
    if (detail != NULL) {
        *detail = s->detail;
    }
    return s->msg;
}

bool prog_slot_busy(const prog_slot_t *s)
{
    return s != NULL && (s->flow != PROG_FLOW_NONE || s->wait_id != 0u);
}

bool prog_slot_connecting(const prog_slot_t *s)
{
    return s != NULL && s->flow == PROG_FLOW_CONNECT;
}

bool prog_slot_holds_port(const prog_slot_t *s, const prog_seen_t *now)
{
    return (now->known && now->held) || s->flow == PROG_FLOW_CONNECT;
}

bool prog_slot_idle(const prog_slot_t *s, const prog_seen_t *now)
{
    if (now->phase == PAGE_REQ_DOWN || now->phase == PAGE_REQ_NO_PAGE) {
        return true;
    }
    return now->phase == PAGE_REQ_READY && !prog_slot_holds_port(s, now)
           && s->wait_id == 0u;
}
