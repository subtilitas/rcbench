/**
 * @file
 * @brief One request at a time on an ESC session's link page.  See page_req.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "page_req.h"

#include <stddef.h>
#include <string.h>

#include "link_crc.h"

/* The exchange in flight. */
enum {
    X_NONE = 0, /**< none */
    X_STATUS,  /**< read the page's registers */
    X_FRAME,   /**< a frame ahead of the command */
    X_CMD,     /**< the command */
    X_URGENT,  /**< STOP or ABORT */
    X_BLOCK,   /**< the block a fetch reads next */
    X_DATA,    /**< its registers */
};

/** @brief Registers of a write frame: one CAN frame. */
#define FRAME_REGS 4u
/** @brief Frames of a block: the choice of the block, and its registers. */
#define BLOCK_FRAMES (1u + PAGE_REQ_BLOCK_REGS / FRAME_REGS)
/** @brief Registers of a command frame, the page's first. */
#define CMD_REGS 4u

_Static_assert(PAGE_REQ_BLOCK_REGS % FRAME_REGS == 0u, "a block is whole frames");

/**
 * @brief Whether a state or an operation is in a set of page_req_kind_t.
 * @param set The set.
 * @param n   Its number.
 * @return true when a state or an operation is in a set of page_req_kind_t.
 */
static bool in_set(uint32_t set, unsigned n)
{
    return n < 32u && ((set >> n) & 1u) != 0u;
}

/* --- the status ---------------------------------------------------------- */

/**
 * @brief The read copy the registers of a page name.
 * @param r    The module.
 * @param regs The registers.
 * @return Its mark.
 */
static page_req_mark_t mark_of(const page_req_t *r, const uint16_t *regs)
{
    return (page_req_mark_t){ .reads = regs[r->kind->r_reads],
                              .crc = regs[r->kind->r_crc],
                              .amount = regs[r->kind->r_amount] };
}

/**
 * @brief Whether two marks are of the same copy.
 * @param a One.
 * @param b The other.
 * @return true when two marks are of the same copy.
 */
static bool same_copy(page_req_mark_t a, page_req_mark_t b)
{
    return a.reads == b.reads && a.crc == b.crc && a.amount == b.amount;
}

/**
 * @brief A fetch of the read copy starts: its mark is taken once, and every
 *        step of it uses that.
 * @param r The module.
 * @param m The copy.
 */
static void fetch_start(page_req_t *r, page_req_mark_t m)
{
    r->fetching = 1u;
    r->fetch_at = 0u;
    r->block_set = 0u;
    r->fetch_tries = 0u;
    r->fetch_given_up = 0u;
    r->fetch = m;
}

/**
 * @brief The request ends: its outcome, unless it is the CLOSE after a
 *        restart.
 * @param r    The module.
 * @param kind How it went.
 * @param nack A NACK's reason.
 */
static void finish(page_req_t *r, page_req_out_t kind, uint8_t nack)
{
    if (!r->internal) {
        const uint16_t *s = r->status;

        r->outcome = (page_req_outcome_t){
            .kind = kind,
            .op = r->op,
            .id = r->id,
            .nack = nack,
            .taken = r->taken != 0u,
            .error = r->errored && kind == PAGE_REQ_OUT_DROPPED,
            .state = (uint8_t)s[PAGE_REQ_R_STATE],
            .ses = (uint8_t)(s[PAGE_REQ_R_SES] & 0xFFu),
            .guard = (uint8_t)(s[PAGE_REQ_R_SES] >> 8),
            .result = (uint8_t)(s[PAGE_REQ_R_RESULT] & 0xFFu),
            .refusal = (uint8_t)(s[PAGE_REQ_R_RESULT] >> 8),
        };
        r->outcome_new = 1u;
    } else {
        r->close_timed = 1u;
        r->close_at = r->now_ms + PAGE_REQ_CLOSE_RETRY_MS;
    }
    r->active = 0u;
    r->internal = 0u;
    r->cmd_gone = 0u;
    r->verdict = 0u;
    r->doubt = 0u;
    r->limit_cut = 0u;
    r->tries = 0u;
    r->send_at = 0u;
}

/**
 * @brief The read copy a read names: fetched, kept, or none.
 * @param r    The module.
 * @param regs The registers.
 */
static void follow_copy(page_req_t *r, const uint16_t *regs)
{
    const page_req_kind_t *k = r->kind;
    const page_req_mark_t m = mark_of(r, regs);
    const bool ready = regs[PAGE_REQ_R_STATE] == PAGE_REQ_ST_READY;

    if (regs[PAGE_REQ_R_STATE] == PAGE_REQ_ST_FREE
        || (regs[PAGE_REQ_R_FLAGS] & k->f_have_read) == 0u
        || m.amount < k->amount_min || m.amount > k->amount_max) {
        /* The next session's copy is its own, also with equal values. */
        r->copy_gen = 0u;
        r->fetching = 0u;
        r->fetch_given_up = 0u;
        return;
    }
    if (ready && !r->fetching
        && (r->copy_gen == 0u || !same_copy(r->copy, m))
        && (!r->fetch_given_up || !same_copy(r->fetch, m))) {
        fetch_start(r, m);
    } else if (r->fetching && !same_copy(r->fetch, m)) {
        /* Another read copy under the fetch: the blocks taken so far belong
         * to none.  From the first block again, or not at all. */
        if (ready) {
            fetch_start(r, m);
        } else {
            r->fetching = 0u;
        }
    }
}

/**
 * @brief What a read of the page says: errors counted, and the fetch owed.
 * @param r    The module.
 * @param regs The registers.
 */
static void absorb(page_req_t *r, const uint16_t *regs)
{
    const bool first = !r->known;
    const uint16_t not_back = r->kind->st_not_back;
    const uint16_t was_state = first ? (uint16_t)PAGE_REQ_ST_FREE
                                     : r->status[PAGE_REQ_R_STATE];
    const uint16_t was_flags = r->status[PAGE_REQ_R_FLAGS];
    const uint16_t state = regs[PAGE_REQ_R_STATE];

    if (!first && (regs[PAGE_REQ_R_FLAGS] & PAGE_REQ_F_FAULT) != 0u
        && (was_flags & PAGE_REQ_F_FAULT) == 0u) {
        ++r->faults;
    }
    if (state == not_back && was_state != not_back) {
        ++r->faults;
        r->not_back = 1u;
        r->not_back_place = regs[PAGE_REQ_R_PLACE];
        /* CLOSE tries again, as after a restart. */
        r->close_owed = 1u;
        r->close_timed = 1u;
        r->close_at = r->now_ms + PAGE_REQ_CLOSE_RETRY_MS;
    }
    memcpy(r->status, regs, r->kind->regs * sizeof(regs[0]));
    r->known = 1u;
    if (state == PAGE_REQ_ST_FREE) {
        r->ours = 0u;
        r->close_owed = 0u;
    }
    follow_copy(r, regs);
}

/**
 * @brief What a status says of the request.
 * @param r The module.
 */
static void judge(page_req_t *r)
{
    const uint16_t *s = r->status;

    if (r->verdict || r->doubt) {
        if (s[PAGE_REQ_R_SEQ] != r->last_seq) {
            /* Unanswered, and no sign of it: nothing ran.  Acknowledged, and
             * the page has another SEQ: it started again, or another writer. */
            finish(r, !r->doubt ? PAGE_REQ_OUT_RESTARTED
                      : r->urgent != 0u ? PAGE_REQ_OUT_DROPPED
                                        : PAGE_REQ_OUT_NO_ANSWER, 0u);
            return;
        }
        r->verdict = 0u;
        r->doubt = 0u;
        r->taken = 1u;
        r->taken_ms = r->now_ms;
        if ((s[PAGE_REQ_R_RESULT] >> 8) != 0u) {
            finish(r, PAGE_REQ_OUT_REFUSED, 0u);
            return;
        }
        if (r->op == PAGE_REQ_OP_OPEN) {
            r->ours = 1u;
        }
    } else if (s[PAGE_REQ_R_SEQ] != r->last_seq) {
        finish(r, PAGE_REQ_OUT_RESTARTED, 0u);
        return;
    }
    if (!in_set(r->kind->st_runs, s[PAGE_REQ_R_STATE])) {
        finish(r, PAGE_REQ_OUT_DONE, 0u);
    } else if (!r->limit_cut
               && (uint32_t)(r->now_ms - r->taken_ms) >= r->kind->run_max_ms) {
        r->limit_cut = 1u;
        page_req_abort(r);
    }
}

/* --- requests ------------------------------------------------------------ */

page_req_phase_t page_req_phase(const page_req_t *r)
{
    if (r == NULL || !r->up) {
        return PAGE_REQ_DOWN;
    }
    if (!r->has_page) {
        return PAGE_REQ_NO_PAGE;
    }
    if (!r->known || r->close_owed) {
        return PAGE_REQ_SYNC;
    }
    if (r->active) {
        return r->taken || r->verdict ? PAGE_REQ_RUNNING : PAGE_REQ_SENDING;
    }
    return r->fetching ? PAGE_REQ_FETCHING : PAGE_REQ_READY;
}

page_req_start_t page_req_begin(page_req_t *r, uint8_t op, uint32_t id)
{
    if (r == NULL) {
        return PAGE_REQ_START_ARG;
    }
    const page_req_phase_t ph = page_req_phase(r);

    if (ph == PAGE_REQ_DOWN) {
        return PAGE_REQ_START_DOWN;
    }
    if (ph == PAGE_REQ_NO_PAGE) {
        return PAGE_REQ_START_NO_PAGE;
    }
    if (ph != PAGE_REQ_READY || r->pending != X_NONE || r->urgent != 0u) {
        return PAGE_REQ_START_BUSY;
    }
    r->active = 1u;
    r->op = op;
    r->id = id;
    r->errored = false;
    r->send_at = 0u;
    r->tries = 0u;
    r->cmd_gone = 0u;
    r->verdict = 0u;
    r->doubt = 0u;
    r->taken = 0u;
    r->limit_cut = 0u;
    r->out_n = 0u;
    memset(r->staged, 0, sizeof(r->staged));
    return PAGE_REQ_START_OK;
}

page_req_start_t page_req_plain(page_req_t *r, uint8_t op, uint32_t id)
{
    if (r == NULL || r->kind == NULL || in_set(r->kind->op_staged, op)) {
        return PAGE_REQ_START_ARG;
    }
    return page_req_begin(r, op, id);
}

uint16_t *page_req_block(page_req_t *r, uint8_t block)
{
    if (r->out_n < PAGE_REQ_OUT_MAX) {
        ++r->out_n;
    }
    const unsigned at = r->out_n - 1u;

    r->out_no[at] = block;
    memset(r->out[at], 0, sizeof(r->out[at]));
    return r->out[at];
}

/**
 * @brief STOP or ABORT owed: a request not gone yet is dropped.
 * @param r  The module.
 * @param op The operation.
 */
static void ask_urgent(page_req_t *r, uint8_t op)
{
    if (r == NULL || !r->up || !r->has_page) {
        return;
    }
    if (r->active && !r->cmd_gone && !r->taken) {
        finish(r, PAGE_REQ_OUT_DROPPED, 0u);
    } else if (r->active && !r->taken && !r->verdict) {
        /* Gone with no answer yet: not sent again.  A read says whether the
         * page took it, and the STOP or ABORT goes to what that shows. */
        r->doubt = 1u;
    }
    /* ABORT is the stronger one: a STOP owed does not hold it back. */
    if (r->urgent != PAGE_REQ_OP_ABORT) {
        r->urgent = op;
    }
    r->urgent_tries = 0u;
    r->urgent_read = 0u;
    r->poll_now = 1u;
}

void page_req_stop_follow(page_req_t *r, uint32_t stops)
{
    if (r != NULL && r->up && r->has_page && stops != r->stops_seen) {
        r->stops_seen = stops;
        page_req_stop(r);
    }
}

void page_req_stop(page_req_t *r)
{
    ask_urgent(r, PAGE_REQ_OP_STOP);
}

void page_req_abort(page_req_t *r)
{
    ask_urgent(r, PAGE_REQ_OP_ABORT);
}

void page_req_error(page_req_t *r)
{
    if (r != NULL && r->active && !r->taken && !r->verdict
        && (r->op == PAGE_REQ_OP_OPEN || r->op == PAGE_REQ_OP_ENTER)) {
        r->errored = true;
        page_req_abort(r);
    }
}

/* --- the exchanges ------------------------------------------------------- */

/**
 * @brief A command frame with the next SEQ, and the key with the operations
 *        that carry it.
 * @param r  The module.
 * @param op The operation.
 * @param x  Takes the frame.
 */
static void command_frame(page_req_t *r, uint8_t op, page_req_xfer_t *x)
{
    const page_req_kind_t *k = r->kind;

    x->write = true;
    x->page = k->page;
    x->off = 0u;
    x->n = CMD_REGS;
    x->regs[0] = op;
    x->regs[1] = (uint16_t)(r->status[PAGE_REQ_R_SEQ] + 1u);
    x->regs[2] = in_set(k->op_keyed, op) ? k->key : 0u;
    x->regs[3] = in_set(k->op_staged, op) ? link_regs_crc(r->staged, k->staged)
                                          : 0u;
    r->last_seq = x->regs[1];
}

/**
 * @brief The frame that chooses a block of the data page.
 * @param r     The module.
 * @param x     Takes the frame.
 * @param block The block.
 */
static void block_choice(const page_req_t *r, page_req_xfer_t *x, uint8_t block)
{
    x->write = true;
    x->page = r->kind->page;
    x->off = (uint8_t)(CMD_REGS + r->kind->staged);
    x->n = 1u;
    x->regs[0] = block;
}

/**
 * @brief Registers as one write frame.
 * @param x     Takes the frame.
 * @param page  The page.
 * @param off   The page's register @p from[0] goes to.
 * @param from  The registers.
 * @param first The first of them the frame has.
 * @param count How many there are: the last frame has the rest.
 */
static void regs_frame(page_req_xfer_t *x, uint8_t page, unsigned off,
                       const uint16_t *from, unsigned first, unsigned count)
{
    const unsigned n = count - first < FRAME_REGS ? count - first : FRAME_REGS;

    x->write = true;
    x->page = page;
    x->off = (uint8_t)(off + first);
    x->n = (uint8_t)n;
    memcpy(x->regs, &from[first], n * sizeof(x->regs[0]));
}

/**
 * @brief The frame @c send_at of the request ahead of its command.
 * @param r The module.
 * @param x Takes it.
 * @return false when none is left: the command is next.
 */
static bool frame_at(const page_req_t *r, page_req_xfer_t *x)
{
    const page_req_kind_t *k = r->kind;
    const unsigned blocks = r->out_n * BLOCK_FRAMES;

    if (r->send_at < blocks) {
        const unsigned b = r->send_at / BLOCK_FRAMES;
        const unsigned f = r->send_at % BLOCK_FRAMES;

        if (f == 0u) {
            block_choice(r, x, r->out_no[b]);
        } else {
            regs_frame(x, k->data_page, 0u, r->out[b], (f - 1u) * FRAME_REGS,
                       PAGE_REQ_BLOCK_REGS);
        }
        return true;
    }
    const unsigned first = (r->send_at - blocks) * FRAME_REGS;

    if (!in_set(k->op_staged, r->op) || first >= k->staged) {
        return false;
    }
    regs_frame(x, k->page, CMD_REGS, r->staged, first, k->staged);
    return true;
}

/**
 * @brief The blocks of the copy itself a fetch reads, by the amount it started
 *        with.
 * @param r The module.
 * @return The blocks.
 */
static unsigned copy_blocks(const page_req_t *r)
{
    const unsigned per = r->kind->per_block;
    const unsigned n = (r->fetch.amount + per - 1u) / per;

    return n < r->kind->blocks_max ? n : r->kind->blocks_max;
}

uint8_t page_req_fetch_block(const page_req_t *r)
{
    const unsigned n = copy_blocks(r);

    return (uint8_t)(r->fetch_at < n ? r->fetch_at
                                     : r->kind->more_first + (r->fetch_at - n));
}

bool page_req_fetch_took(page_req_t *r)
{
    ++r->fetch_at;
    r->block_set = 0u;
    return r->fetch_at >= copy_blocks(r) + r->kind->more;
}

void page_req_fetch_end(page_req_t *r, bool ok)
{
    r->fetching = 0u;
    if (ok) {
        r->copy = r->fetch;
        ++r->copy_gen;
        if (r->copy_gen == 0u) {
            r->copy_gen = 1u;
        }
    } else if (++r->fetch_tries < PAGE_REQ_FETCH_TRIES) {
        r->fetching = 1u;
        r->fetch_at = 0u;
    } else {
        r->fetch_given_up = 1u;
    }
}

/**
 * @brief A read of the page's registers.
 * @param r The module.
 * @param x Takes it.
 * @return true: the read is on its way
 */
static bool status_read(page_req_t *r, page_req_xfer_t *x)
{
    x->write = false;
    x->page = r->kind->page;
    x->off = 0u;
    x->n = r->kind->regs;
    r->pending = X_STATUS;
    r->polled = 1u;
    r->status_ms = r->now_ms;
    r->poll_now = 0u;
    return true;
}

bool page_req_next(page_req_t *r, uint32_t now_ms, page_req_xfer_t *x)
{
    if (r == NULL || x == NULL || !r->up || !r->has_page
        || r->pending != X_NONE) {
        return false;
    }
    r->now_ms = now_ms;
    memset(x, 0, sizeof(*x));

    if (r->poll_now || !r->known) {
        return status_read(r, x);
    }
    const bool free_page = r->status[PAGE_REQ_R_STATE] == PAGE_REQ_ST_FREE;

    /* What a stop asks first. */
    if (r->urgent != 0u) {
        /* A request under way may have taken a pin the last read did not
         * show; and a free page counts only from a read answered since the
         * ask. */
        if (!free_page || r->active) {
            command_frame(r, r->urgent, x);
            r->pending = X_URGENT;
            return true;
        }
        if (!r->urgent_read) {
            return status_read(r, x);
        }
        r->urgent = 0u;
    }
    /* The pin nobody here knows of, after a panel restart. */
    if (r->close_owed && !r->active
        && (!r->close_timed || (int32_t)(now_ms - r->close_at) >= 0)) {
        r->active = 1u;
        r->internal = 1u;
        r->op = PAGE_REQ_OP_CLOSE;
        r->out_n = 0u;
        r->send_at = 0u;
        r->tries = 0u;
        r->cmd_gone = 0u;
        r->taken = 0u;
    }
    if (r->active && !r->verdict && !r->taken && !r->doubt) {
        if (frame_at(r, x)) {
            r->pending = X_FRAME;
            return true;
        }
        /* Sent again it is the same frame, as no read comes between: the
         * page takes it once. */
        command_frame(r, r->op, x);
        r->cmd_gone = 1u;
        r->pending = X_CMD;
        return true;
    }
    if (r->fetching && !r->active) {
        if (!r->block_set) {
            block_choice(r, x, page_req_fetch_block(r));
            r->pending = X_BLOCK;
        } else {
            x->page = r->kind->data_page;
            x->n = PAGE_REQ_BLOCK_REGS;
            r->pending = X_DATA;
        }
        return true;
    }
    const uint32_t every = r->active ? PAGE_REQ_POLL_MS
                           : free_page ? PAGE_REQ_IDLE_MS : PAGE_REQ_HELD_MS;

    if (r->polled && (uint32_t)(now_ms - r->status_ms) < every) {
        return false;
    }
    return status_read(r, x);
}

/**
 * @brief A read of the page that failed: PAGE_REQ_STATUS_FAILS in a row end a
 *        request, and over a hold that is an error and the STOP goes.
 * @param r      The module.
 * @param result How it failed.
 */
static void status_failed(page_req_t *r, int result)
{
    if (!r->active || ++r->status_fails < PAGE_REQ_STATUS_FAILS) {
        return;
    }
    /* Other pages may still answer, so no link loss ends this.  Over a hold
     * it is an error: no session runs on unwatched. */
    const bool held = r->status[PAGE_REQ_R_STATE] != PAGE_REQ_ST_FREE;
    const bool silent = held || result == PAGE_REQ_NO_ANSWER;

    r->status_fails = 0u;
    finish(r, silent ? PAGE_REQ_OUT_NO_ANSWER : PAGE_REQ_OUT_NACK,
           silent ? 0u : (uint8_t)result);
    if (held) {
        ++r->faults;
        page_req_stop(r);
    }
}

/**
 * @brief How a frame ahead of the command or the command went.
 * @param r      The module.
 * @param cmd    It was the command.
 * @param result How it went.
 */
static void request_done(page_req_t *r, bool cmd, int result)
{
    if (result == PAGE_REQ_ACK) {
        r->tries = 0u;
        if (cmd) {
            r->verdict = 1u;
            r->poll_now = 1u;
        } else {
            ++r->send_at;
        }
    } else if (result != PAGE_REQ_NO_ANSWER) {
        finish(r, PAGE_REQ_OUT_NACK, (uint8_t)result);
        if (cmd) {
            r->poll_now = 1u;
        }
    } else if (++r->tries >= PAGE_REQ_RETRIES) {
        if (cmd) {
            r->doubt = 1u;
            r->poll_now = 1u;
        } else {
            finish(r, PAGE_REQ_OUT_NO_ANSWER, 0u);
        }
    }
}

/**
 * @brief How a STOP or ABORT went.
 * @param r      The module.
 * @param result How it went.
 */
static void urgent_done(page_req_t *r, int result)
{
    if (result == PAGE_REQ_ACK) {
        r->urgent = 0u;
        r->poll_now = 1u;
        if (r->active && r->doubt) {
            /* No read was answered since the command went, so this frame
             * carried the command's SEQ, and the page takes a SEQ once: it
             * never saw the command. */
            finish(r, PAGE_REQ_OUT_DROPPED, 0u);
        } else if (r->active) {
            /* The page's SEQ is this one's now: a request running goes on
             * under it. */
            r->verdict = 0u;
            if (!r->taken) {
                r->taken = 1u;
                r->taken_ms = r->now_ms;
            }
        }
    } else if (result != PAGE_REQ_NO_ANSWER) {
        /* Another writer moved the SEQ: read it, and again. */
        r->poll_now = 1u;
        if (++r->urgent_tries >= PAGE_REQ_URGENT_TRIES) {
            r->urgent = 0u;
        }
    }
}

/**
 * @brief How an exchange of a fetch went: a refusal, or PAGE_REQ_RETRIES
 *        without an answer, ends the fetch.
 * @param r      The module.
 * @param ok     It was answered.
 * @param result How it went.
 */
static void fetch_done(page_req_t *r, bool ok, int result)
{
    if (ok) {
        r->tries = 0u;
    } else if (result != PAGE_REQ_NO_ANSWER || ++r->tries >= PAGE_REQ_RETRIES) {
        r->fetching = 0u;
        r->tries = 0u;
    }
}

bool page_req_done(page_req_t *r, int result, const uint16_t *regs)
{
    if (r == NULL) {
        return false;
    }
    const uint8_t was = r->pending;
    const bool read = result == PAGE_REQ_ACK && regs != NULL;

    r->pending = X_NONE;
    switch (was) {
    case X_STATUS:
        if (read) {
            r->status_fails = 0u;
            r->urgent_read = 1u;
            absorb(r, regs);
            if (r->active && (r->verdict || r->doubt || r->taken)) {
                judge(r);
            }
        } else {
            status_failed(r, result);
        }
        break;
    case X_FRAME:
    case X_CMD:
        request_done(r, was == X_CMD, result);
        break;
    case X_URGENT:
        urgent_done(r, result);
        break;
    case X_BLOCK:
        r->block_set = result == PAGE_REQ_ACK ? 1u : r->block_set;
        fetch_done(r, result == PAGE_REQ_ACK, result);
        break;
    case X_DATA:
        fetch_done(r, read, result);
        return read;
    default:
        break;
    }
    return false;
}

/* --- set-up and copies --------------------------------------------------- */

void page_req_init(page_req_t *r, const page_req_kind_t *kind)
{
    memset(r, 0, sizeof(*r));
    r->kind = kind;
    r->close_owed = 1u;
}

void page_req_lost(page_req_t *r)
{
    if (r->active) {
        finish(r, PAGE_REQ_OUT_NO_ANSWER, 0u);
    }
    r->up = 0u;
    r->has_page = 0u;
    r->minor = 0u;
    r->known = 0u;
    r->polled = 0u;
    r->poll_now = 0u;
    r->pending = X_NONE;
    r->ours = 0u;
    /* A stop owed stays: the first read after the link came up decides it. */
    r->urgent_read = 0u;
    r->fetching = 0u;
    r->fetch_given_up = 0u;
    r->close_timed = 0u;
    /* A session held over the gap is another's as far as this end knows. */
    r->copy_gen = 0u;
}

void page_req_came_up(page_req_t *r, uint16_t minor)
{
    if (r == NULL) {
        return;
    }
    r->up = 1u;
    r->minor = minor;
    r->has_page = r->kind != NULL && minor >= r->kind->minor ? 1u : 0u;
    if (!r->has_page) {
        r->urgent = 0u;
    }
    r->known = 0u;
    r->polled = 0u;
    r->poll_now = 0u;
    r->pending = X_NONE;
}

bool page_req_has_page(const page_req_t *r)
{
    return r != NULL && r->up && r->has_page;
}

bool page_req_holds(const page_req_t *r)
{
    return r != NULL && r->known && r->status[PAGE_REQ_R_STATE] != PAGE_REQ_ST_FREE;
}

bool page_req_outcome(page_req_t *r, page_req_outcome_t *out)
{
    if (r == NULL || out == NULL || !r->outcome_new) {
        return false;
    }
    *out = r->outcome;
    r->outcome_new = 0u;
    return true;
}

uint32_t page_req_faults(const page_req_t *r)
{
    return r != NULL ? r->faults : 0u;
}

bool page_req_not_back(page_req_t *r, uint16_t *place)
{
    if (r == NULL || place == NULL || !r->not_back) {
        return false;
    }
    *place = r->not_back_place;
    r->not_back = 0u;
    return true;
}
