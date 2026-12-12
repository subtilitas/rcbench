/**
 * @file
 * @brief The LA's capture session.
 *
 * See la_run.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_run.h"

#include <stdio.h>
#include <string.h>

/** @brief The CRC-32's table, 4 bits a step (reflected 0xEDB88320). */
static const uint32_t k_crc_nibble[16] = {
    0x00000000u, 0x1DB71064u, 0x3B6E20C8u, 0x26D930ACu,
    0x76DC4190u, 0x6B6B51F4u, 0x4DB26158u, 0x5005713Cu,
    0xEDB88320u, 0xF00F9344u, 0xD6D6A3E8u, 0xCB61B38Cu,
    0x9B64C2B0u, 0x86D3D2D4u, 0xA00AE278u, 0xBDBDF21Cu,
};

uint32_t la_crc32(uint32_t crc, const uint8_t *p, size_t n)
{
    crc = ~crc;
    for (size_t i = 0u; i < n; i++) {
        crc ^= p[i];
        crc = (crc >> 4) ^ k_crc_nibble[crc & 0x0Fu];
        crc = (crc >> 4) ^ k_crc_nibble[crc & 0x0Fu];
    }
    return ~crc;
}

const char *la_end_word(la_end_t e)
{
    switch (e) {
    case LA_END_FULL:    return "full";
    case LA_END_STOP:    return "stop";
    case LA_END_ARMED:   return "armed";
    case LA_END_TIMEOUT: return "timeout";
    case LA_END_PIN:     return "pin";
    default:             return "none";
    }
}

/**
 * @brief A 32-bit word stored little-endian.
 *
 * @param p  Its 4 bytes.
 * @param v  The word.
 */
static void put32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

/**
 * @brief Bytes a state takes in the edge layout.
 *
 * @param r  The session.
 * @return   4 on a board with the wide layout, else 1.
 */
static uint32_t state_bytes(const la_run_t *r)
{
    return r->board->event_bytes == LA_EVENT_BYTES_WIDE ? 4u : 1u;
}

/**
 * @brief Events or samples in the record.
 *
 * @param r  The session.
 * @return   The count.
 */
static uint32_t kept(const la_run_t *r)
{
    const uint32_t cap = r->plan.capacity;
    return r->total < cap ? r->total : cap;
}

/**
 * @brief The buffer slot of the record's oldest event.
 *
 * @param r  The session.
 * @return   The slot.
 */
static uint32_t first_slot(const la_run_t *r)
{
    const uint32_t cap = r->plan.capacity;
    return (r->plan.ring && r->total > cap) ? r->total % cap : 0u;
}

/**
 * @brief Bytes of la_run_read()'s stream.
 *
 * @param r  The session.
 * @return   The bytes.
 */
static uint32_t stream_bytes(const la_run_t *r)
{
    const uint32_t n = kept(r);
    if (r->req.mode == LA_MODE_RAW) {
        return (uint32_t)(((uint64_t)n * r->plan.sample_bits) / 8u);
    }
    return n * (4u + state_bytes(r));
}

/**
 * @brief The trigger fired.
 *
 * @param r      The session.
 * @param event  The event or sample it fired on, counted from arming.
 * @param stamp  Its stamp.
 */
static void fire(la_run_t *r, uint32_t event, uint32_t stamp)
{
    r->fired = true;
    r->trig_total = event;
    r->trig_stamp = stamp;
    r->end_total = event + (r->plan.capacity - r->plan.pre);
    r->news |= (uint8_t)LA_NEWS_TRIG;
}

/**
 * @brief Whether the record has what it needs: a full buffer, or the
 *        window after the trigger.
 *
 * @param r  The session.
 * @return   true when it has.
 */
static bool complete(const la_run_t *r)
{
    if (r->plan.ring) {
        return r->fired && r->total >= r->end_total;
    }
    return r->total >= r->plan.capacity;
}

/**
 * @brief Whether the CPU evaluates a UART trigger: the one kind a lost
 *        event can make fire on something that never happened.  A lost
 *        state hides a change; it cannot make the first edge or a level.
 *
 * @param r  The session.
 * @return   true for a UART trigger.
 */
static bool uart_trig(const la_run_t *r)
{
    return r->cpu_trig && r->trig.kind == LA_TRIG_UART;
}

/**
 * @brief One edge event into the record and the trigger.
 *
 * @param r      The session.
 * @param state  The span's state.
 * @param stamp  Its stamp.
 * @return       true when the record is complete.
 */
static bool take_event(la_run_t *r, uint32_t state, uint32_t stamp)
{
    if (complete(r)) {
        return true;
    }
    const uint32_t cap = r->plan.capacity;
    const uint32_t slot = r->plan.ring ? r->total % cap : r->total;
    put32(&r->buf[(size_t)slot * 4u], stamp);
    uint8_t *states = &r->buf[(size_t)cap * 4u];
    if (state_bytes(r) == 4u) {
        put32(&states[(size_t)slot * 4u], state);
    } else {
        states[slot] = (uint8_t)state;
    }
    const uint32_t i = r->total++;
    if (!r->fired) {
        if (!r->cpu_trig) {
            fire(r, i, stamp);
        } else if (r->trig_blind != 0u && uart_trig(r)) {
            r->trig.events++;   /* counted, not decoded: a gap lies here */
        } else if (la_trig_event(&r->trig, state, stamp)) {
            fire(r, r->trig.index, r->trig.stamp);
        }
    }
    return complete(r);
}

/**
 * @brief Whether the ring slot before @c rd still holds the last event read.
 *
 * @param r  The session.
 * @return   false when the engine has written it again: a lap.
 */
static bool last_intact(const la_run_t *r)
{
    const uint32_t s = (r->rd - 1u) & (r->ring.size - 1u);
    return r->ring.states[s] == r->last_state
           && r->ring.stamps[s] == r->last_stamp;
}

/**
 * @brief The copy goes on at the ring's newest event.
 *
 * @param r  The session.
 */
static void resync(la_run_t *r)
{
    const uint32_t m = r->ring.size - 1u;
    const uint32_t h = r->ops->head(r->ctx) & m;
    const uint32_t s = (h - 1u) & m;
    r->rd = h;
    r->last_state = r->ring.states[s];
    r->last_stamp = r->ring.stamps[s];
}

/**
 * @brief Every loss of events ends here, a lap of the copy or a state the
 *        program dropped: a UART trigger drops the byte in progress and
 *        the pattern bytes seen and decodes on from the newest state
 *        (la_trig_lost()).  Its event count is the record's, so a later
 *        trigger's index stays the record's.
 *
 * @param r  The session.
 */
static void lost(la_run_t *r)
{
    if (uart_trig(r) && !r->fired) {
        r->trig.events = r->total;
        la_trig_lost(&r->trig, r->last_state);
    }
}

/**
 * @brief A lap of the copy: counted, the copy resynchronised, the loss
 *        handled (lost()).
 *
 * @param r  The session.
 */
static void lapped(la_run_t *r)
{
    r->overflow++;
    resync(r);
    lost(r);
}

/**
 * @brief The events the engine wrote since the last drain, into the record.
 *
 * The slot before the next one to read holds the last event read.  The
 * engine writes that slot before any unread one, so a different event
 * there is a lap; it is checked before and after the copy.
 *
 * @param r  The session.
 * @return   true when the record is complete.
 */
static bool drain(la_run_t *r)
{
    if (!last_intact(r)) {
        lapped(r);
        return complete(r);
    }
    const uint32_t m = r->ring.size - 1u;
    const uint32_t n = (r->ops->head(r->ctx) - r->rd) & m;
    uint32_t state = r->last_state;
    uint32_t stamp = r->last_stamp;
    uint32_t done = 0u;
    bool full = complete(r);
    /* The trigger as it was: a copy that turns out to have lapped holds
     * events of two laps, and a UART trigger fired on them is taken back. */
    const bool undo = uart_trig(r) && !r->fired;
    const la_trig_t before = r->trig;
    while (done < n && !full) {
        const uint32_t slot = (r->rd + done) & m;
        state = r->ring.states[slot];
        stamp = r->ring.stamps[slot];
        done++;
        full = take_event(r, state, stamp);
    }
    if (!last_intact(r)) {
        if (undo && r->fired) {
            r->fired = false;
            r->news &= (uint8_t)~LA_NEWS_TRIG;
            r->trig = before;
        }
        lapped(r);
        return complete(r);
    }
    if (done > 0u) {
        r->rd = (r->rd + done) & m;
        r->last_state = state;
        r->last_stamp = stamp;
    }
    return full;
}

/**
 * @brief Every taken pin set back as saved, except those found driving;
 *        the hold cleared.
 *
 * @param r  The session.
 */
static void give_back(la_run_t *r)
{
    for (uint8_t i = 0u; i < r->req.pin_count && i < LA_MAX_PINS; i++) {
        const uint8_t g = r->req.pins[i];
        const uint64_t bit = 1ull << g;
        if ((r->taken & bit) != 0u && (r->lost & bit) == 0u
            && r->ops->pad_restore != NULL) {
            r->ops->pad_restore(r->ctx, g, &r->pads[i]);
        }
    }
    r->taken = 0u;
    r->ops->hold(r->ctx, 0u);
}

/**
 * @brief The engine's data since the last call, the one path every pass and
 *        the end take: a loss the engine reports first (dropped, and the
 *        UART trigger blind for this drain and the next), then the copy,
 *        then the UART trigger's idle step.
 *
 * @param r    The session, RUNNING.
 * @param now  The clock, read before the ring's head: an edge stamped 2
 *             ticks before it is in the ring when the head is read.
 * @return     true when the record is complete.
 */
static bool take_data(la_run_t *r, uint32_t now)
{
    if (r->ops->stalled != NULL && r->ops->stalled(r->ctx)) {
        r->dropped++;
        /* The gap lies in the events this drain takes or, for states
         * still in the FIFO at the head's read, in the next one's. */
        r->trig_blind = 2u;
    }
    if (r->req.mode == LA_MODE_RAW) {
        const uint32_t h = r->ops->head(r->ctx);
        r->total = h < r->plan.capacity ? h : r->plan.capacity;
        if (r->total > 0u && !r->fired) {
            fire(r, 0u, now);
        }
        return r->total >= r->plan.capacity;
    }
    bool full = drain(r);
    if (r->trig_blind != 0u) {
        r->trig_blind--;
        lost(r);
    }
    if (!full && r->cpu_trig && !r->fired && r->total > 0u
        && la_trig_idle(&r->trig, now - 2u)) {
        fire(r, r->trig.index, r->trig.stamp);
        full = complete(r);
    }
    return full;
}

/**
 * @brief The capture ends: the engine stopped, the last data taken, the
 *        engine given back, the pins given back.
 *
 * @param r    The session.
 * @param why  The end.
 */
static void finish(la_run_t *r, la_end_t why)
{
    r->ops->halt(r->ctx);
    /* The last data through the pass's own path: a loss the engine
     * reports since the last pass reaches the trigger first. */
    (void)take_data(r, r->ops->now_us(r->ctx));
    r->ops->release(r->ctx);
    give_back(r);
    r->t_end = r->ops->now_us(r->ctx);
    r->state = LA_DONE;
    r->end = why;
    r->crc = 0u;
    r->crc_off = 0u;
    r->crc_ok = false;
}

void la_run_init(la_run_t *r, const la_board_t *b, const la_ops_t *ops,
                 void *ctx, void *buf, uint32_t buf_bytes)
{
    if (r == NULL) {
        return;
    }
    memset(r, 0, sizeof(*r));
    if (b != NULL) {
        r->own = *b;
        if (buf_bytes < r->own.buf_bytes) {
            r->own.buf_bytes = buf_bytes;
        }
        r->board = &r->own;
    }
    r->ops = ops;
    r->ctx = ctx;
    r->buf = (uint8_t *)buf;
    r->buf_bytes = buf_bytes;
    r->state = LA_IDLE;
}

/**
 * @brief A refusal's line.
 *
 * @param why   The line, out; may be NULL.
 * @param n     Its size.
 * @param text  The line.
 */
static void say_why(char *why, size_t n, const char *text)
{
    if (why != NULL && n > 0u) {
        (void)snprintf(why, n, "%s", text);
    }
}

/**
 * @brief The words of a bank that is not SAFE.
 *
 * @param b  The bank.
 * @return   The words.
 */
static const char *bank_words(la_bank_t b)
{
    switch (b) {
    case LA_BANK_ARMED:   return "the bank is ARMED";
    case LA_BANK_PENDING: return "an ARM request waits";
    default:              return "an update or a trial image holds the bank";
    }
}

/**
 * @brief The words of an engine's refusal.
 *
 * @param s  The refusal.
 * @return   The words.
 */
static const char *start_words(la_start_t s)
{
    switch (s) {
    case LA_START_NO_PIO: return "no PIO block free";
    case LA_START_NO_DMA: return "no DMA channel free";
    default:              return "the pass-through capture does not run";
    }
}

/**
 * @brief The selected pins the session takes: on a board with a PIO
 *        program, every one the bench does not hold.
 *
 * @param r  The session, with its plan.
 * @return   The mask.
 */
static uint64_t pins_to_take(const la_run_t *r)
{
    if (r->board->ring_width != 0u || r->ops->pad_take == NULL
        || r->ops->pad_save == NULL) {
        return 0u;
    }
    uint64_t m = 0u;
    for (uint8_t i = 0u; i < r->req.pin_count; i++) {
        m |= 1ull << r->req.pins[i];
    }
    return m & ~r->plan.watched;
}

/**
 * @brief The capture's first data: on a running ring, event 0 is the
 *        newest state there at the arming's stamp.
 *
 * @param r  The session, with the engine started.
 */
static void begin_data(la_run_t *r)
{
    if (r->req.mode == LA_MODE_RAW) {
        return;
    }
    if (r->ring.live) {
        resync(r);
        (void)take_event(r, r->last_state, r->t0);
    } else {
        /* A cleared ring: its last slot holds 0 and 0 until a lap. */
        r->rd = 0u;
        r->last_state = 0u;
        r->last_stamp = 0u;
    }
}

la_arm_t la_run_arm(la_run_t *r, const la_req_t *q, char *why, size_t n)
{
    if (r == NULL || q == NULL || r->ops == NULL || r->board == NULL) {
        say_why(why, n, "no request");
        return LA_ARM_ARG;
    }
    if (r->state == LA_RUNNING) {
        say_why(why, n, "a capture runs");
        return LA_ARM_RUNNING;
    }
    const la_bank_t bank = r->ops->bank(r->ctx);
    if (bank != LA_BANK_SAFE) {
        say_why(why, n, bank_words(bank));
        return LA_ARM_BANK;
    }
    la_pinstate_t s;
    memset(&s, 0, sizeof(s));
    r->ops->pins(r->ctx, &s);
    la_plan_t p;
    if (la_cfg_check(r->board, q, &s, &p) != LA_OK) {
        if (why != NULL && n > 0u) {
            (void)la_cfg_text(&p, why, n);
        }
        return LA_ARM_CFG;
    }
    /* The old data goes; the count of captures stays. */
    const uint16_t gen = r->gen;
    const la_board_t b = r->own;
    const la_ops_t *ops = r->ops;
    void *ctx = r->ctx;
    uint8_t *buf = r->buf;
    const uint32_t buf_bytes = r->buf_bytes;
    la_run_init(r, &b, ops, ctx, buf, buf_bytes);
    r->gen = gen;
    r->req = *q;
    r->plan = p;
    r->taken = pins_to_take(r);
    for (uint8_t i = 0u; i < q->pin_count; i++) {
        const uint8_t g = q->pins[i];
        if ((r->taken >> g) & 1u) {
            ops->pad_save(ctx, g, &r->pads[i]);
            ops->pad_take(ctx, g, q->pull);
        }
    }
    ops->hold(ctx, r->taken);
    la_ring_t ring;
    memset(&ring, 0, sizeof(ring));
    /* The origin before the engine runs: no event is stamped before it. */
    r->t0 = ops->now_us(ctx);
    la_start_t st = ops->start(ctx, &r->plan, q, buf, &ring);
    if (st == LA_START_OK && q->mode == LA_MODE_EDGE
        && (ring.size == 0u || (ring.size & (ring.size - 1u)) != 0u
            || ring.states == NULL || ring.stamps == NULL)) {
        ops->release(ctx);
        st = LA_START_NO_RING;
    }
    if (st != LA_START_OK) {
        give_back(r);
        la_run_init(r, &b, ops, ctx, buf, buf_bytes);
        r->gen = gen;
        say_why(why, n, start_words(st));
        return LA_ARM_ENGINE;
    }
    r->ring = ring;
    r->state = LA_RUNNING;
    /* Counted where the capture starts, whoever looks or does not. */
    r->gen = gen == 0xFFFFu ? 1u : (uint16_t)(gen + 1u);
    r->cpu_trig = p.ring
                  || (q->mode == LA_MODE_EDGE && q->trig.kind == LA_TRIG_EDGE);
    if (r->cpu_trig) {
        la_trig_init(&r->trig, &q->trig, &r->plan);
    }
    begin_data(r);
    say_why(why, n, "ok");
    return LA_ARM_OK;
}

bool la_run_stop(la_run_t *r)
{
    if (r == NULL || r->state != LA_RUNNING) {
        return false;
    }
    finish(r, LA_END_STOP);
    return true;
}

bool la_run_clear(la_run_t *r)
{
    if (r == NULL || r->state == LA_RUNNING) {
        return false;
    }
    const la_board_t b = r->own;
    const uint16_t gen = r->gen;
    la_run_init(r, &b, r->ops, r->ctx, r->buf, r->buf_bytes);
    r->gen = gen;
    return true;
}

void la_run_note_off(la_run_t *r)
{
    if (r != NULL && r->state == LA_RUNNING && r->offs < 0xFFFFu) {
        r->offs++;
    }
}

/**
 * @brief A slice of the CRC-32 of the finished capture's stream.
 *
 * @param r  The session, DONE.
 */
static void crc_step(la_run_t *r)
{
    const uint32_t all = stream_bytes(r);
    uint32_t left = LA_RUN_CRC_SLICE;
    uint8_t chunk[64];
    while (left > 0u && r->crc_off < all) {
        uint32_t k = all - r->crc_off;
        k = k < sizeof(chunk) ? k : (uint32_t)sizeof(chunk);
        k = k < left ? k : left;
        const uint32_t got = la_run_read(r, r->crc_off, chunk, k);
        r->crc = la_crc32(r->crc, chunk, got);
        r->crc_off += got;
        left -= got;
        if (got == 0u) {
            break;
        }
    }
    if (r->crc_off >= all) {
        r->crc_ok = true;
        r->news |= (uint8_t)LA_NEWS_DONE;
    }
}

/**
 * @brief A taken pin found driving ends the capture.
 *
 * @param r  The session, RUNNING.
 * @return   true when it ended.
 */
static bool pins_lost(la_run_t *r)
{
    if (r->taken == 0u || r->ops->pad_driven == NULL) {
        return false;
    }
    for (uint8_t i = 0u; i < r->req.pin_count; i++) {
        const uint8_t g = r->req.pins[i];
        if (((r->taken >> g) & 1u) != 0u && r->ops->pad_driven(r->ctx, g)) {
            r->lost |= 1ull << g;
        }
    }
    if (r->lost == 0u) {
        return false;
    }
    finish(r, LA_END_PIN);
    return true;
}

void la_run_pass(la_run_t *r, bool arm)
{
    if (r == NULL || r->ops == NULL) {
        return;
    }
    if (r->state == LA_DONE && !r->crc_ok) {
        crc_step(r);
        return;
    }
    if (r->state != LA_RUNNING) {
        return;
    }
    /* Arming goes first, whatever else this pass holds. */
    if (arm) {
        finish(r, LA_END_ARMED);
        return;
    }
    if (pins_lost(r)) {
        return;
    }
    /* Read before the ring's head: an edge stamped 2 ticks before now is in
     * the ring when the head is read. */
    const uint32_t now = r->ops->now_us(r->ctx);
    const bool full = take_data(r, now);
    if (full) {
        finish(r, LA_END_FULL);
    } else if (now - r->t0 >= r->req.timeout_ms * 1000u) {
        finish(r, LA_END_TIMEOUT);
    }
}

void la_run_status(const la_run_t *r, la_status_t *s)
{
    if (s == NULL) {
        return;
    }
    memset(s, 0, sizeof(*s));
    s->trig_event = LA_RUN_NO_EVENT;
    if (r == NULL) {
        return;
    }
    s->state = r->state;
    s->end = r->end;
    s->offs = r->offs;
    s->gen = r->gen;
    if (r->state == LA_IDLE) {
        return;
    }
    s->mode = r->req.mode;
    s->pin_count = r->req.pin_count;
    memcpy(s->pins, r->req.pins, sizeof(s->pins));
    s->span_base = r->plan.span_base;
    s->span_width = r->plan.span_width;
    s->sample_bits = r->plan.sample_bits;
    s->state_bytes = r->req.mode == LA_MODE_RAW ? 0u
                                                : (uint8_t)state_bytes(r);
    s->mask = r->plan.mask;
    s->watched = r->plan.watched;
    s->lost = r->lost;
    s->rate_hz = r->plan.rate_hz;
    s->stamp_hz = r->plan.stamp_hz;
    s->trig = r->req.trig.kind;
    s->count = kept(r);
    s->capacity = r->plan.capacity;
    s->pre = r->plan.pre;
    s->bytes = stream_bytes(r);
    const uint32_t gone = r->total - s->count;
    s->fired = r->fired && r->trig_total >= gone;
    if (s->fired) {
        s->trig_event = r->trig_total - gone;
        /* A stamp before the origin, which the engine does not write,
         * reads 0 rather than 4,295s. */
        const uint32_t d = r->trig_stamp - r->t0;
        s->trig_us = d > 0x7FFFFFFFu ? 0u : d;
    }
    s->dur_us = (r->state == LA_RUNNING ? r->ops->now_us(r->ctx) : r->t_end)
                - r->t0;
    s->dropped = r->dropped;
    s->overflow = r->overflow;
    s->crc_ok = r->crc_ok;
    s->crc = r->crc;
}

uint32_t la_run_read(const la_run_t *r, uint32_t off, uint8_t *dst,
                     uint32_t n)
{
    if (r == NULL || dst == NULL || r->state != LA_DONE) {
        return 0u;
    }
    const uint32_t all = stream_bytes(r);
    if (off >= all) {
        return 0u;
    }
    n = n < all - off ? n : all - off;
    if (r->req.mode == LA_MODE_RAW) {
        memcpy(dst, &r->buf[off], n);
        return n;
    }
    const uint32_t cnt = kept(r);
    const uint32_t cap = r->plan.capacity;
    const uint32_t first = first_slot(r);
    const uint32_t sb = state_bytes(r);
    const uint8_t *states = &r->buf[(size_t)cap * 4u];
    for (uint32_t k = 0u; k < n; k++) {
        const uint32_t o = off + k;
        if (o < cnt * 4u) {
            const uint32_t slot = (first + o / 4u) % cap;
            dst[k] = r->buf[slot * 4u + o % 4u];
        } else {
            const uint32_t o2 = o - cnt * 4u;
            const uint32_t slot = (first + o2 / sb) % cap;
            dst[k] = states[slot * sb + o2 % sb];
        }
    }
    return n;
}

uint8_t la_run_news(la_run_t *r)
{
    if (r == NULL) {
        return 0u;
    }
    const uint8_t n = r->news;
    r->news = 0u;
    return n;
}
