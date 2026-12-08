/**
 * @file
 * @brief The capture source of the logic analyser's pages on its session.
 *
 * See la_page_run.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_page_run.h"

#include <stddef.h>
#include <string.h>

_Static_assert((int)LA_END_NONE == (int)LINK_LA_END_NONE
               && (int)LA_END_FULL == (int)LINK_LA_END_FULL
               && (int)LA_END_STOP == (int)LINK_LA_END_STOP
               && (int)LA_END_ARMED == (int)LINK_LA_END_ARMED
               && (int)LA_END_TIMEOUT == (int)LINK_LA_END_TIMEOUT
               && (int)LA_END_PIN == (int)LINK_LA_END_PIN,
               "LA_CTL's END is the session's la_end_t");

/**
 * @brief Count a capture the session started since the last look.
 *
 * @param a  The adapter.
 */
static void note_gen(la_page_run_t *a)
{
    const la_run_t *r = a->run;
    if (r->state == LA_IDLE) {
        return;
    }
    if (!a->seen || r->t0 != a->t0) {
        a->seen = true;
        a->t0 = r->t0;
        ++a->gen;
        if (a->gen == 0u) {
            a->gen = 1u;   /* 0 means no capture yet */
        }
    }
}

/**
 * @brief The layout of the session's stream.
 *
 * @param s  Its figures.
 * @return   The link_la_format_t.
 */
static link_la_format_t format_of(const la_status_t *s)
{
    if (s->mode == LA_MODE_RAW) {
        return s->sample_bits == 8u ? LINK_LA_FMT_RAW8 : LINK_LA_FMT_RAW4;
    }
    return s->state_bytes == 4u ? LINK_LA_FMT_WIDE : LINK_LA_FMT_EDGE;
}

/**
 * @brief la_src_t::status.
 *
 * @param ctx  The adapter.
 * @param out  The source's state.
 */
static void src_status(void *ctx, la_src_status_t *out)
{
    la_page_run_t *a = (la_page_run_t *)ctx;
    la_status_t s;

    note_gen(a);
    la_run_status(a->run, &s);
    memset(out, 0, sizeof(*out));
    out->trig = LINK_LA_NO_TRIG;
    out->gen = a->gen;
    if (s.state == LA_IDLE) {
        out->state = LINK_LA_IDLE;
        return;
    }
    if (s.state == LA_RUNNING) {
        out->state = (s.fired || s.trig == LA_TRIG_NONE) ? LINK_LA_RUN
                                                         : LINK_LA_WAIT;
    } else {
        /* Held once its CRC covers the stream; finishing until then. */
        out->state = s.crc_ok ? LINK_LA_DONE : LINK_LA_RUN;
    }
    out->format = format_of(&s);
    out->end = (link_la_end_t)s.end;
    out->span_base = s.span_base;
    out->span_width = s.span_width;
    out->mask = s.mask;
    out->rate_hz = s.mode == LA_MODE_RAW ? s.rate_hz : s.stamp_hz;
    out->count = s.count;
    if (s.fired) {
        out->trig = s.trig_event;
    }
    out->bytes = s.bytes;
    out->crc = s.crc;
    if (s.dropped != 0u || s.overflow != 0u) {
        out->flags |= LINK_LC_F_OVERFLOW;
    }
    if (s.watched != 0u) {
        out->flags |= LINK_LC_F_WATCHED;
    }
}

/**
 * @brief la_src_t::read.
 *
 * @param ctx  The adapter.
 * @param off  The first byte.
 * @param dst  The bytes, out.
 * @param n    Bytes asked for.
 * @return     Bytes copied.
 */
/* la_src_t's member takes a non-const void *ctx; this one only reads the
 * adapter (the session it names is not const). */
// cppcheck-suppress constParameterCallback
static uint32_t src_read(void *ctx, uint32_t off, uint8_t *dst, uint32_t n)
{
    const la_page_run_t *a = (const la_page_run_t *)ctx;
    return la_run_read(a->run, off, dst, n);
}

/**
 * @brief la_src_t::arm.
 *
 * @param ctx   The adapter.
 * @param req   The request.
 * @param err   The configuration check's refusal, out.
 * @param gpio  The GPIO it names, out.
 * @return      The link_la_ref_t.
 */
static link_la_ref_t src_arm(void *ctx, const la_req_t *req, la_err_t *err,
                             uint8_t *gpio)
{
    la_page_run_t *a = (la_page_run_t *)ctx;
    la_run_t *r = a->run;

    switch (la_run_arm(r, req, NULL, 0u)) {
    case LA_ARM_OK:
        note_gen(a);
        return LINK_LA_REF_NONE;
    case LA_ARM_RUNNING:
        return LINK_LA_REF_RUNNING;
    case LA_ARM_BANK:
        return LINK_LA_REF_ARMED;
    case LA_ARM_CFG: {
        /* The session keeps no refused plan: the same check, for its
         * reason and pin. */
        la_pinstate_t s;
        la_plan_t p;
        memset(&s, 0, sizeof(s));
        r->ops->pins(r->ctx, &s);
        (void)la_cfg_check(r->board, req, &s, &p);
        *err = p.err;
        *gpio = p.gpio;
        return LINK_LA_REF_CONFIG;
    }
    case LA_ARM_ENGINE:
        return LINK_LA_REF_NO_ROOM;
    default:
        return LINK_LA_REF_RANGE;
    }
}

/**
 * @brief la_src_t::stop.
 *
 * @param ctx  The adapter.
 * @param why  LINK_LA_END_STOP; the session's own stop says STOP.
 */
/* la_src_t's member takes a non-const void *ctx; this one only reads the
 * adapter (the session it names is not const). */
// cppcheck-suppress constParameterCallback
static void src_stop(void *ctx, link_la_end_t why)
{
    const la_page_run_t *a = (const la_page_run_t *)ctx;
    (void)why;
    (void)la_run_stop(a->run);
}

/**
 * @brief la_src_t::clear.
 *
 * @param ctx  The adapter.
 */
/* la_src_t's member takes a non-const void *ctx; this one only reads the
 * adapter (the session it names is not const). */
// cppcheck-suppress constParameterCallback
static void src_clear(void *ctx)
{
    const la_page_run_t *a = (const la_page_run_t *)ctx;
    (void)la_run_clear(a->run);
}

const la_src_t *la_page_run_init(la_page_run_t *a, la_run_t *r)
{
    memset(a, 0, sizeof(*a));
    a->run = r;
    a->src.status = src_status;
    a->src.read = src_read;
    a->src.arm = src_arm;
    a->src.stop = src_stop;
    a->src.clear = src_clear;
    a->src.ctx = a;
    return &a->src;
}
