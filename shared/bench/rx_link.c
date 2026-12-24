/**
 * @file
 * @brief The panel's end of RX_CTL and RX_DATA.  See rx_link.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "rx_link.h"

#include <stdatomic.h>
#include <string.h>

#include "link_pages_rx.h"

_Static_assert(RX_LINK_CTL_MAX + 2u <= RX_LINK_PASS_MAX,
               "the two frame pages have room after the commands");

/** @brief Past this many ms an unread status is due again at once. */
#define DUE(now, then, every) ((uint32_t)((now) - (then)) >= (every))

/**
 * @brief The page's state as last read.
 * @param l the module
 * @return a LINK_RX_ state; 0 before the first read
 */
static uint8_t state(const rx_link_t *l)
{
    return (uint8_t)l->regs[LINK_RC_STATE];
}

/**
 * @brief Whether the page holds a pin for the receiver.
 * @param l the module
 * @return true in RUN, STOPPED and NOT_BACK of a page read
 */
static bool holds(const rx_link_t *l)
{
    const uint8_t s = state(l);

    return l->known && (s == LINK_RX_RUN || s == LINK_RX_STOPPED
                        || s == LINK_RX_NOT_BACK);
}

/**
 * @brief Forgets what belonged to the last OPEN: the block position, the
 *        frames, the decoder.
 * @param l The module.
 */
static void forget(rx_link_t *l)
{
    l->last_seq = 0u;
    l->ack_owed = false;
    l->skip = false;
    l->cont_ok = false;
    l->link_seq = 0u;
    l->link_ms = 0u;
    memset(&l->link, 0, sizeof(l->link));
    l->have = false;
    l->frame_ms = 0u;
    l->bursts_cut = 0u;
    l->behind = false;
    rx_frame_link_reset(&l->fr);
    memset(&l->frame, 0, sizeof(l->frame));
    if (l->bus != NULL) {
        l->bus->ops->reset(l->bus);
    }
}

void rx_link_init(rx_link_t *l, rxbus_t *bus)
{
    if (l == NULL) {
        return;
    }
    memset(l, 0, sizeof(*l));
    l->bus = bus;
    if (bus != NULL) {
        l->want_bus = (uint8_t)bus->id;
    }
}

/**
 * @brief Sets the bus of the ask: the decoder and its id.  A new decoder
 *        starts the receive session afresh.
 * @param l   The module.
 * @param bus The decoder; NULL keeps the one in use.
 */
static void set_bus(rx_link_t *l, rxbus_t *bus)
{
    if (bus != NULL && bus != l->bus) {
        l->bus = bus;
        forget(l);
    }
    if (l->bus != NULL) {
        l->want_bus = (uint8_t)l->bus->id;
    }
}

/**
 * @brief An ask of the user: one token owes the page one OPEN or REFORMAT.
 *        It ends a park and drops a STOP not yet sent, which the ask
 *        follows.
 * @param l     The module.
 * @param force true to send the REFORMAT although the page runs the bus asked.
 */
static void ask_token(rx_link_t *l, bool force)
{
    l->tok = true;
    l->tok_force = force;
    l->tok_tries = 0u;
    l->parked = false;
    l->gave_up = false;
    l->stop_owed = false;
    l->refused = false;
    l->poll_now = true;
}

void rx_link_want(rx_link_t *l, bool open, uint8_t port, rxbus_t *bus)
{
    bool asked;

    if (l == NULL) {
        return;
    }
    asked = open && (!l->want_open || (uint8_t)(port & 3u) != l->want_port
                     || (bus != NULL && (uint8_t)bus->id != l->want_bus));
    set_bus(l, bus);
    l->want_open = open;
    l->want_port = (uint8_t)(port & 3u);
    if (!open) {
        l->tok = false;           /* leaving: nothing is owed */
        l->gave_up = false;
        l->refused = false;
    }
    if (asked) {
        ask_token(l, false);
    }
}

void rx_link_step(rx_link_t *l, rxbus_t *bus)
{
    if (l == NULL) {
        return;
    }
    set_bus(l, bus);
    /* The search moves a line that runs, and only one that is not parked
     * and has no token out: a step never ends a park. */
    if (l->want_open && l->known && state(l) == LINK_RX_RUN && !l->parked
        && !l->tok) {
        ask_token(l, false);
    }
}

void rx_link_came_up(rx_link_t *l, uint16_t minor, uint16_t caps)
{
    if (l == NULL) {
        return;
    }
    l->up = true;
    l->has_page = minor >= RX_LINK_MINOR
                  && (caps & (uint16_t)LINK_CAP_RECEIVER) != 0u;
    l->has_ppm = l->has_page && minor >= LINK_MINOR_RX_PPM;
    l->has_frames = l->has_page && minor >= LINK_MINOR_RX_FRAMES
                    && (caps & (uint16_t)LINK_CAP_RX_FRAMES) != 0u;
    l->known = false;
    l->seen = false;
    l->tries = 0u;
    l->poll_now = true;
    if (l->want_open) {
        ask_token(l, false);      /* the screen's ask stands: the link is new */
    }
}

bool rx_link_has_ppm(const rx_link_t *l)
{
    return l != NULL && l->has_ppm;
}

/**
 * @brief Whether the ask is bus 7 and the IOmcu does not take it.
 * @param l The module.
 * @return true when no command may carry the bus.
 */
static bool ppm_refused(const rx_link_t *l)
{
    return l->want_bus >= LINK_RX_BUS_PPM && !l->has_ppm;
}

/**
 * @brief Whether the ask is a bus this IOmcu decodes itself.
 * @param l The module.
 * @return true when OPEN and REFORMAT carry LINK_RX_BUS_FRAMES.
 */
static bool asks_frames(const rx_link_t *l)
{
    return l->has_frames && rxbus_on_iomcu((rxbus_id_t)l->want_bus);
}

/**
 * @brief Whether the page, as last read, decodes the line's frames.
 * @param l The module.
 * @return LINK_RC_F_FRAMES.
 */
static bool gives_frames(const rx_link_t *l)
{
    return (l->regs[LINK_RC_FLAGS] & LINK_RC_F_FRAMES) != 0u;
}

void rx_link_lost(rx_link_t *l)
{
    if (l == NULL) {
        return;
    }
    l->up = false;
    l->known = false;
    l->seen = false;
    l->tok = false;
    l->parked = false;
    l->gave_up = false;
    l->stop_owed = false;
    l->open_sent = false;
    l->polled = false;
    memset(l->regs, 0, sizeof(l->regs));
    forget(l);
    rx_frame_link_lost(&l->fr);
}

void rx_link_stop(rx_link_t *l)
{
    if (l != NULL && l->up && l->has_page) {
        l->stop_owed = true;
        l->stop_tries = 0u;
        l->parked = true;         /* until the user asks again */
        l->gave_up = false;       /* the stop is the state to show */
        l->tok = false;           /* an ask before the STOP is void */
    }
}

void rx_link_resume(rx_link_t *l)
{
    if (l != NULL) {
        ask_token(l, false);
    }
}

bool rx_link_parked(const rx_link_t *l)
{
    return l != NULL && l->parked;
}

void rx_link_restart(rx_link_t *l)
{
    if (l != NULL) {
        ask_token(l, true);
    }
}

bool rx_link_held(const rx_link_t *l, uint8_t *port)
{
    if (l == NULL || !holds(l)) {
        return false;
    }
    if (port != NULL) {
        *port = (uint8_t)l->regs[LINK_RC_PORT];
    }
    return true;
}

bool rx_link_running(const rx_link_t *l, uint8_t port, uint8_t bus)
{
    return l != NULL && l->known && state(l) == LINK_RX_RUN
           && (uint8_t)l->regs[LINK_RC_PORT] == (uint8_t)(port & 3u)
           && (uint8_t)l->regs[LINK_RC_BUS] == bus;
}

/**
 * @brief The little-endian 32-bit word at @p p.
 * @param p Four bytes.
 * @return The word.
 */
static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
           | ((uint32_t)p[3] << 24);
}

/**
 * @brief Feeds one record's bytes to the decoder.
 * @param l     The module.
 * @param flags The record's flags.
 * @param stamp The 1us timer when its first byte came.
 * @param data  Its bytes.
 * @param len   How many.
 * @param now_ms The time, ms.
 */
static void feed_record(rx_link_t *l, uint8_t flags, uint32_t stamp,
                        const uint8_t *data, unsigned len, uint32_t now_ms)
{
    const uint32_t ch_us = l->bus != NULL ? rxbus_char_us(l->bus->id) : 0u;

    if ((flags & RX_LINK_F_DROP) != 0u) {
        l->behind = true;
        l->drop_ms = now_ms;
    }
    if ((flags & RX_LINK_F_CONT) == 0u) {
        l->skip = false;
    }
    if ((flags & RX_LINK_F_CONT) != 0u && l->cont_ok
        && (flags & (RX_LINK_F_LOST | RX_LINK_F_DROP)) == 0u) {
        stamp = l->next_us;
    }
    l->next_us = stamp + (uint32_t)len * ch_us;
    l->cont_ok = true;
    if ((flags & (RX_LINK_F_LOST | RX_LINK_F_DROP)) != 0u && l->bus != NULL) {
        l->bus->ops->resync(l->bus);
    }
    if ((flags & (RX_LINK_F_PARITY | RX_LINK_F_FRAMING)) != 0u) {
        if (!l->skip) {
            ++l->bursts_cut;
        }
        l->skip = true;
        if (l->bus != NULL) {
            l->bus->ops->resync(l->bus);
        }
    }
    if (l->skip || l->bus == NULL || ppm_refused(l)) {
        return;
    }
    for (unsigned i = 0u; i < len; ++i) {
        rxbus_frame_t f;

        if (l->bus->ops->byte(l->bus, data[i], stamp + (uint32_t)i * ch_us,
                              &f)) {
            l->frame = f;
            ++l->gen;
            l->have = true;
            l->frame_ms = now_ms;
        }
    }
}

/**
 * @brief Notes when the bus's link report changes, on the panel's clock.
 * @param l      The module.
 * @param now_ms The time, ms.
 */
static void note_link(rx_link_t *l, uint32_t now_ms)
{
    rxbus_link_t r;
    uint32_t seq = 0u;

    if (l->bus == NULL || l->bus->ops->link == NULL) {
        return;
    }
    if (l->bus->ops->link(l->bus, &r, &seq) && seq != l->link_seq) {
        l->link = r;
        l->link_seq = seq;
        l->link_ms = now_ms;
    }
}

/**
 * @brief Unpacks one block of RX_DATA into records and feeds them.
 * @param l      The module.
 * @param regs   The 32 registers; register 0 is the sequence number.
 * @param now_ms The time, ms.
 */
static void take_block(rx_link_t *l, const uint16_t *regs, uint32_t now_ms)
{
    uint8_t b[LINK_RD_BYTES];
    unsigned at = 0u;

    for (size_t i = 0u; i < LINK_RD_BYTES / 2u; ++i) {
        b[2u * i] = (uint8_t)(regs[LINK_RD_DATA + i] & 0xFFu);
        b[2u * i + 1u] = (uint8_t)(regs[LINK_RD_DATA + i] >> 8);
    }
    while (at + 6u < LINK_RD_BYTES) {
        const unsigned len = b[at];

        if (len == 0u || at + 6u + len > LINK_RD_BYTES) {
            break;
        }
        feed_record(l, b[at + 1u], le32(&b[at + 2u]), &b[at + 6u], len,
                    now_ms);
        note_link(l, now_ms);
        at += 6u + len;
    }
}

/**
 * @brief One exchange, counted: the link is down after RX_LINK_RETRIES
 *        without an answer in a row.
 * @param l    The module.
 * @param x    The exchange.
 * @param regs Receives a read.
 * @param xchg The carrier.
 * @param ctx  Its context.
 * @return The carrier's result.
 */
static int exchange(rx_link_t *l, const rx_link_xfer_t *x, uint16_t *regs,
                    rx_link_xchg_fn xchg, void *ctx)
{
    const int r = xchg(ctx, x, regs);

    if (r == RX_LINK_NO_ANSWER) {
        if (++l->tries >= RX_LINK_RETRIES) {
            l->known = false;
            l->tries = RX_LINK_RETRIES;
        }
    } else {
        l->tries = 0u;
    }
    return r;
}

/**
 * @brief Reads RX_CTL's status registers.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 */
static void read_status(rx_link_t *l, uint32_t now_ms, rx_link_xchg_fn xchg,
                        void *ctx)
{
    const rx_link_xfer_t x = { false, LINK_PAGE_RX_CTL, 0u, LINK_RC_COUNT,
                               { 0u } };
    uint16_t regs[LINK_RD_COUNT] = { 0u };
    const uint8_t was = state(l);
    const bool was_known = l->known;
    const bool was_seen = l->seen;
    const uint16_t was_t_ms = l->regs[LINK_RC_T_MS];

    l->status_ms = now_ms;
    l->polled = true;
    l->poll_now = false;
    {
        const int r = exchange(l, &x, regs, xchg, ctx);

        if (r == (int)LINK_NACK_BAD_PAGE) {
            /* A board that does not serve the pages. */
            l->has_page = false;
            l->known = false;
            l->tok = false;
            return;
        }
        if (r != RX_LINK_ACK) {
            return;
        }
    }
    memcpy(l->regs, regs, sizeof(l->regs));
    l->known = true;
    l->seen = true;
    if (state(l) == LINK_RX_FREE && (was != LINK_RX_FREE || !was_known)) {
        forget(l);
    }
    if (state(l) == LINK_RX_RUN && (was != LINK_RX_RUN || !was_known)) {
        l->open_ms = now_ms;
    }
    if (l->open_sent) {
        l->open_sent = false;
        /* An OPEN that started leaves the page held; a REFORMAT that started
         * leaves it running. */
        const bool started = (l->regs[LINK_RC_RESULT] >> 8) == 0u;

        l->refused = l->sent_reformat ? !(state(l) == LINK_RX_RUN && started)
                                      : state(l) == LINK_RX_FREE;
        if (l->sent_reformat && !l->refused) {
            /* The page began a new session: its queue and its block numbers
             * start again, the bus unchanged or not. */
            forget(l);
        }
        l->refused_ms = now_ms;
    }
    /* A stop is a page that is parked now and was not when it was last
     * read, or that entered the state again since (its time in the state is
     * shorter than before).  A read that follows lost exchanges of an
     * unchanged parked page is no stop.  Whoever caused it, the line stays
     * parked until the user asks: an ask made before the stop is void. */
    if (state(l) == LINK_RX_STOPPED
        && (!was_seen || was != LINK_RX_STOPPED
            || l->regs[LINK_RC_T_MS] < was_t_ms)) {
        l->parked = true;
        l->gave_up = false;
        l->tok = false;
    }
    /* A line the page gave up without a CLOSE of this end's is a stop too. */
    if (state(l) == LINK_RX_FREE && was_seen
        && (was == LINK_RX_RUN || was == LINK_RX_STOPPED) && l->want_open
        && !l->tok) {
        l->parked = true;
    }
}

/**
 * @brief Sends one command frame.
 * @param l      The module.
 * @param op     The operation.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 * @return The carrier's result.
 */
static int send_cmd(rx_link_t *l, link_rx_op_t op, rx_link_xchg_fn xchg,
                    void *ctx)
{
    rx_link_xfer_t x = { true, LINK_PAGE_RX_CTL, LINK_RC_W_CMD,
                         LINK_RC_W_CMD_FRAME, { 0u } };
    uint16_t none[LINK_RD_COUNT];
    const bool opens = op == LINK_RX_OP_OPEN || op == LINK_RX_OP_REFORMAT;
    int r;

    x.regs[0] = (uint16_t)op;
    x.regs[1] = (uint16_t)(l->regs[LINK_RC_SEQ] + 1u);
    x.regs[2] = opens ? l->want_port : 0u;
    x.regs[3] = opens ? (uint16_t)(l->want_bus
                                   | (asks_frames(l) ? LINK_RX_BUS_FRAMES : 0u))
                      : 0u;
    r = exchange(l, &x, none, xchg, ctx);
    l->poll_now = true;
    l->open_sent = opens && r == RX_LINK_ACK;
    l->sent_reformat = op == LINK_RX_OP_REFORMAT;
    if (r == RX_LINK_ACK && op != LINK_RX_OP_STOP) {
        l->seen = false;           /* the page's state is no longer the one read */
    }
    if (opens) {
        /* The token is spent when the command is answered, refused or not;
         * an unanswered one goes again RX_LINK_CMD_TRIES times at most. */
        const bool again = r == RX_LINK_NO_ANSWER
                           || r == (int)LINK_NACK_BAD_VALUE;

        if (r != RX_LINK_ACK && !again) {
            l->refused = true;     /* a NACK: the page does not take it */
            l->refused_ms = l->now_ms;
        }
        if (again && ++l->tok_tries >= RX_LINK_CMD_TRIES) {
            /* No answer in RX_LINK_CMD_TRIES sends: an outcome like a
             * refusal.  The line stays as it is, nothing is retried and the
             * search stands still until the user asks. */
            l->gave_up = true;
            l->parked = true;
        }
        if (!again || l->gave_up) {
            l->tok = false;
        }
    }
    if (r == (int)LINK_NACK_BAD_VALUE) {
        l->known = false;          /* the SEQ moved: read it again */
    }
    return r;
}

/**
 * @brief The command the page needs to match the ask, or NONE.
 * @param l The module.
 * @return The operation.
 */
static link_rx_op_t wanted_op(rx_link_t *l)
{
    const uint8_t s = state(l);
    const bool right = (uint8_t)l->regs[LINK_RC_PORT] == l->want_port
                       && (uint8_t)l->regs[LINK_RC_BUS] == l->want_bus
                       && gives_frames(l) == asks_frames(l);

    if (!l->want_open) {
        return s == LINK_RX_FREE ? LINK_RX_OP_NONE : LINK_RX_OP_CLOSE;
    }
    if (!l->tok) {
        return LINK_RX_OP_NONE;       /* no ask of the user is owed */
    }
    if (ppm_refused(l)) {
        /* An IOmcu before 4.57 refuses bus 7: nothing is sent, and the feed
         * says so. */
        l->tok = false;
        return LINK_RX_OP_NONE;
    }
    if (s == LINK_RX_FREE) {
        return LINK_RX_OP_OPEN;
    }
    if (s == LINK_RX_NOT_BACK
        || (uint8_t)l->regs[LINK_RC_PORT] != l->want_port) {
        return LINK_RX_OP_CLOSE;      /* the pin goes back; the OPEN follows */
    }
    /* The port stays: the line changes bus, or starts again, with the pin
     * still the page's, so the port's PWM does not come back between. */
    if (right && s == LINK_RX_RUN && !l->tok_force) {
        l->tok = false;               /* the line already is as asked */
        return LINK_RX_OP_NONE;
    }
    return LINK_RX_OP_REFORMAT;
}

/**
 * @brief Reads the oldest block and acknowledges it.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 * @param more   Set true when a new block was taken and its
 *               acknowledgement answered: another may wait behind it.
 * @return The exchanges made: 1, or 2 with the acknowledgement.
 */
static unsigned read_block(rx_link_t *l, uint32_t now_ms, rx_link_xchg_fn xchg,
                           void *ctx, bool *more)
{
    const rx_link_xfer_t x = { false, LINK_PAGE_RX_DATA, 0u, LINK_RD_COUNT,
                               { 0u } };
    uint16_t regs[LINK_RD_COUNT] = { 0u };
    bool fresh;
    uint16_t seq;

    *more = false;
    if (exchange(l, &x, regs, xchg, ctx) != RX_LINK_ACK) {
        return 1u;
    }
    l->read_ms = now_ms;
    seq = regs[0];
    if (seq == 0u) {
        return 1u;
    }
    fresh = seq != l->last_seq;
    if (fresh) {
        take_block(l, regs, now_ms);
        l->last_seq = seq;
    }
    {
        const rx_link_xfer_t ack = { true, LINK_PAGE_RX_CTL, LINK_RC_W_ACK, 1u,
                                     { seq } };
        uint16_t none[LINK_RD_COUNT];
        const int r = exchange(l, &ack, none, xchg, ctx);

        l->ack_owed = r == RX_LINK_NO_ANSWER;
        /* The same block again is an acknowledgement that did not arrive:
         * sent again, and the drain ends with it. */
        *more = fresh && r == RX_LINK_ACK;
    }
    return 2u;
}

/**
 * @brief Reads the blocks that wait, oldest first, and acknowledges each:
 *        up to RX_LINK_DRAIN_MAX blocks and within the exchanges @p room
 *        leaves.  It ends at a read that finds no block or the block
 *        already taken, at an exchange without an ACK, and when the halt
 *        hook says a stop came in.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param room   The exchanges the call has left, 2 or more.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 * @return The exchanges made, at most @p room.
 */
static unsigned read_data(rx_link_t *l, uint32_t now_ms, unsigned room,
                          rx_link_xchg_fn xchg, void *ctx)
{
    unsigned n = 0u;
    unsigned blocks = 0u;
    bool more = true;

    l->data_ms = now_ms;
    while (more && blocks < RX_LINK_DRAIN_MAX && n + 2u <= room) {
        if (blocks != 0u && l->halt != NULL && l->halt(l->halt_ctx)) {
            break;      /* a stop: the pass goes on to it */
        }
        n += read_block(l, now_ms, xchg, ctx, &more);
        ++blocks;
    }
    return n;
}

/**
 * @brief Reads the newest frame the IOmcu decoded and, when they are due, its
 *        bytes.
 * @param l      The module.
 * @param now_ms The time, ms.
 * @param xchg   The carrier.
 * @param ctx    Its context.
 * @return The exchanges made: 1 or 2.
 */
static unsigned read_frames(rx_link_t *l, uint32_t now_ms, rx_link_xchg_fn xchg,
                            void *ctx)
{
    rx_link_xfer_t x = { false, LINK_PAGE_RX_FRAME, 0u,
                         rx_frame_link_regs(&l->fr, now_ms), { 0u } };
    uint16_t regs[LINK_MAX_REGS] = { 0u };

    if (exchange(l, &x, regs, xchg, ctx) != RX_LINK_ACK) {
        return 1u;
    }
    l->read_ms = now_ms;
    l->gen += rx_frame_link_take(&l->fr, regs, x.n, l->want_bus, now_ms);
    l->have = l->fr.have;
    l->frame = l->fr.frame;
    l->frame_ms = l->fr.frame_ms;
    l->link = l->fr.link;
    l->link_ms = l->fr.link_ms;
    l->link_seq = l->fr.link_have ? 1u : 0u;
    if (l->halt != NULL && l->halt(l->halt_ctx)) {
        return 1u;          /* a stop: the pass goes on to it */
    }
    x.page = LINK_PAGE_RX_FRAW;
    x.n = rx_frame_link_raw_regs(&l->fr, now_ms);
    if (x.n == 0u) {
        return 1u;
    }
    if (exchange(l, &x, regs, xchg, ctx) == RX_LINK_ACK) {
        rx_frame_link_raw_take(&l->fr, regs);
    }
    return 2u;
}

void rx_link_set_halt(rx_link_t *l, bool (*halt)(void *ctx), void *ctx)
{
    if (l != NULL) {
        l->halt = halt;
        l->halt_ctx = ctx;
    }
}

unsigned rx_link_service(rx_link_t *l, uint32_t now_ms, rx_link_xchg_fn xchg,
                         void *ctx)
{
    unsigned n = 0u;
    unsigned ctl = 0u;

    if (l == NULL || xchg == NULL) {
        return 0u;
    }
    l->now_ms = now_ms;
    if (l->behind && DUE(now_ms, l->drop_ms, RX_LINK_BEHIND_MS)) {
        l->behind = false;
    }
    if (!l->up || !l->has_page) {
        return 0u;
    }
    if (l->refused && DUE(now_ms, l->refused_ms, RX_LINK_REFUSED_MS)) {
        l->refused = false;
        if (l->want_open && !l->parked) {
            ask_token(l, true);   /* the ask stands and nothing stopped it */
        }
    }
    /* Status reads and commands: at most RX_LINK_CTL_MAX a call; the
     * blocks of RX_DATA have the rest of RX_LINK_PASS_MAX. */
    while (n < RX_LINK_PASS_MAX && l->up && l->has_page) {
        const uint32_t every = !l->known || !holds(l)
                                   ? RX_LINK_IDLE_MS : RX_LINK_STATUS_MS;

        if (!l->known || l->poll_now
            || !l->polled || DUE(now_ms, l->status_ms, every)) {
            if (ctl >= RX_LINK_CTL_MAX
                || (l->polled && l->tries >= RX_LINK_RETRIES
                    && !DUE(now_ms, l->status_ms, RX_LINK_POLL_MS))) {
                break;
            }
            read_status(l, now_ms, xchg, ctx);
            ++n;
            ++ctl;
            continue;
        }
        if (l->stop_owed) {
            if (state(l) != LINK_RX_RUN) {
                l->stop_owed = false;     /* the page does not run */
            } else if (l->stop_tries >= RX_LINK_URGENT_TRIES) {
                l->stop_owed = false;     /* the STOP never got through */
                l->parked = false;
            } else if (ctl >= RX_LINK_CTL_MAX) {
                break;
            } else {
                const int r = send_cmd(l, LINK_RX_OP_STOP, xchg, ctx);

                ++n;
                ++ctl;
                if (r == (int)LINK_NACK_BAD_VALUE) {
                    ++l->stop_tries;
                } else if (r == RX_LINK_ACK) {
                    l->stop_owed = false;
                }
            }
            continue;
        }
        {
            const link_rx_op_t op = wanted_op(l);

            if (op != LINK_RX_OP_NONE) {
                if (ctl >= RX_LINK_CTL_MAX) {
                    break;
                }
                (void)send_cmd(l, op, xchg, ctx);
                ++n;
                ++ctl;
                continue;
            }
        }
        if (state(l) == LINK_RX_RUN && gives_frames(l)) {
            if (!rx_frame_link_due(&l->fr, now_ms)) {
                break;
            }
            n += read_frames(l, now_ms, xchg, ctx);
            continue;
        }
        /* A read and its acknowledgement go together: two slots a block. */
        if (state(l) == LINK_RX_RUN && n + 2u <= RX_LINK_PASS_MAX
            && DUE(now_ms, l->data_ms, RX_LINK_POLL_MS)) {
            n += read_data(l, now_ms, RX_LINK_PASS_MAX - n, xchg, ctx);
            continue;
        }
        break;
    }
    return n;
}

void rx_link_feed(const rx_link_t *l, uint32_t now_ms, rx_link_feed_t *out)
{
    const uint8_t s = l != NULL ? state(l) : 0u;
    /* The page reads STOPPED, or the line is parked and nothing is held. */
    const bool stopped = l != NULL
        && ((l->known && holds(l) && s == LINK_RX_STOPPED)
            || (rx_link_parked(l) && l->want_open
                && (!l->known || !holds(l))));

    if (out == NULL) {
        return;
    }
    memset(out, 0, sizeof(*out));
    if (l == NULL) {
        return;
    }
    out->now_ms = now_ms;
    out->port = l->want_port;
    out->bus = l->want_bus;
    out->open_bus = (l->known && holds(l)) ? (uint8_t)l->regs[LINK_RC_BUS]
                                           : 0xFFu;
    out->refusal = (uint8_t)(l->regs[LINK_RC_RESULT] >> 8);
    out->result = (uint8_t)(l->regs[LINK_RC_RESULT] & 0xFFu);
    if (!l->up) {
        out->status = RX_LINK_S_DOWN;
    } else if (!l->has_page) {
        out->status = RX_LINK_S_NO_PAGE;
    } else if (l->gave_up && l->want_open) {
        out->status = RX_LINK_S_REFUSED;
        out->refusal = RX_LINK_REF_NO_REPLY;
    } else if (l->want_open && ppm_refused(l)) {
        out->status = RX_LINK_S_REFUSED;
        out->refusal = (uint8_t)LINK_RX_REF_BUS;
    } else if (stopped) {
        out->status = RX_LINK_S_STOPPED;
    } else if (!l->known || !holds(l)) {
        out->status = l->refused && l->want_open ? RX_LINK_S_REFUSED
                    : l->want_open               ? RX_LINK_S_OPENING
                                                 : RX_LINK_S_IDLE;
    } else if (s == LINK_RX_RUN) {
        out->status = RX_LINK_S_RUN;
    } else {
        out->status = RX_LINK_S_NOT_BACK;
    }
    if (out->status == RX_LINK_S_RUN) {
        const uint32_t since = l->have ? l->frame_ms : l->open_ms;
        const uint32_t limit = l->bus != NULL ? rxbus_silent_ms(l->bus->id)
                                              : 100u;

        out->silent = (uint32_t)(now_ms - since) >= limit;
    } else {
        out->silent = true;
    }
    out->ppm = l->has_ppm;
    out->have = l->have;
    out->gen = l->gen;
    out->read_ms = l->read_ms;
    out->behind = l->behind && !l->has_frames
                  && rxbus_on_iomcu((rxbus_id_t)l->want_bus);
    out->frame = l->frame;
    if (gives_frames(l)) {
        out->stats = l->fr.stats;
        out->raw_len = l->fr.raw_len;
        memcpy(out->raw, l->fr.raw, sizeof(out->raw));
    } else if (l->bus != NULL) {
        l->bus->ops->stats(l->bus, &out->stats);
        out->raw_len = (uint8_t)l->bus->ops->raw(l->bus, out->raw,
                                                 sizeof(out->raw));
    }
    if (l->bus != NULL) {
        out->link_have = l->link_seq != 0u
                         && (uint32_t)(now_ms - l->link_ms)
                                <= RX_LINK_REPORT_FRESH_MS;
        out->link = l->link;
    }
    out->bytes = (uint32_t)l->regs[LINK_RC_BYTES_LO]
                 | ((uint32_t)l->regs[LINK_RC_BYTES_HI] << 16);
    out->parity = l->regs[LINK_RC_PARITY];
    out->framing = l->regs[LINK_RC_FRAMING];
    out->lost = l->regs[LINK_RC_LOST];
    out->dropped = l->regs[LINK_RC_DROPPED];
    out->bursts = l->regs[LINK_RC_BURSTS];
    out->bursts_cut = l->bursts_cut;
}

/* --- from the screen to the task ----------------------------------------- */

/** @brief The ask: open flag in bit 16, bus in bits 15 to 8, port in 7 to 0. */
static atomic_uint s_want;
/** @brief Counts the screen's restarts. */
static atomic_uint s_restarts;
/** @brief The restarts the control task has taken. */
static unsigned s_restarts_seen;
/** @brief Counts the user's choices in the faces. */
static atomic_uint s_choices;
/** @brief The choices the control task has taken. */
static unsigned s_choices_seen;

void rx_want_post(bool open, uint8_t port, uint8_t bus)
{
    atomic_store(&s_want, (open ? 0x10000u : 0u) | ((unsigned)bus << 8)
                              | (unsigned)(port & 3u));
}

void rx_want_restart(void)
{
    atomic_fetch_add(&s_restarts, 1u);
}

void rx_want_choose(void)
{
    atomic_fetch_add(&s_choices, 1u);
}

bool rx_want_choice_poll(void)
{
    const unsigned c = atomic_load(&s_choices);
    const bool fresh = c != s_choices_seen;

    s_choices_seen = c;
    return fresh;
}

void rx_want_poll(bool *open, uint8_t *port, uint8_t *bus, bool *restart)
{
    const unsigned w = atomic_load(&s_want);
    const unsigned r = atomic_load(&s_restarts);

    if (open != NULL) {
        *open = (w & 0x10000u) != 0u;
    }
    if (port != NULL) {
        *port = (uint8_t)(w & 0xFFu);
    }
    if (bus != NULL) {
        *bus = (uint8_t)((w >> 8) & 0xFFu);
    }
    if (restart != NULL) {
        *restart = r != s_restarts_seen;
    }
    s_restarts_seen = r;
}
