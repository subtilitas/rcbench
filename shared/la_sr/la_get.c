/**
 * @file la_get.c
 * @brief Fetching a logic analyser capture for the card. See la_get.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "la_get.h"

#include <string.h>

_Static_assert((int)LA_SR_FMT_EDGE == (int)LINK_LA_FMT_EDGE
                   && (int)LA_SR_FMT_WIDE == (int)LINK_LA_FMT_WIDE
                   && (int)LA_SR_FMT_RAW4 == (int)LINK_LA_FMT_RAW4
                   && (int)LA_SR_FMT_RAW8 == (int)LINK_LA_FMT_RAW8,
               "la_sr_fmt_t numbers the layouts as link_la_format_t");

/**
 * @brief Stop the fetch.
 *
 * @param g The fetch.
 * @param why Why.
 * @return LA_GET_FAILED.
 */
static la_get_state_t stop(la_get_t *g, la_get_end_t why)
{
    g->state = LA_GET_FAILED;
    g->end = why;
    return g->state;
}

bool la_get_begin(la_get_t *g, const la_ctl_t *ctl, uint8_t *buf,
                  uint32_t cap)
{
    if (g == NULL) {
        return false;
    }
    memset(g, 0, sizeof *g);
    if (ctl == NULL || !la_fetch_begin(&g->f, ctl, buf, cap)) {
        (void)stop(g, LA_GET_NOTHING);
        return false;
    }
    g->state = LA_GET_RUN;
    return true;
}

/**
 * @brief Begin a wait for the link.
 *
 * @param g The fetch.
 * @param now The clock.
 * @param resume The fetch ran out of tries and needs la_fetch_resume().
 * @return LA_GET_WAIT, or LA_GET_FAILED past LA_GET_RESUMES waits.
 */
static la_get_state_t wait_begin(la_get_t *g, uint32_t now, bool resume)
{
    if (g->waits >= LA_GET_RESUMES) {
        return stop(g, LA_GET_LINK);
    }
    g->waits++;
    g->wait_ms = now;
    g->resume = resume;
    g->state = LA_GET_WAIT;
    return g->state;
}

/**
 * @brief A step while the link is lost.
 *
 * @param g The fetch.
 * @param in What the bench is doing.
 * @return The state after it.
 */
static la_get_state_t wait_step(la_get_t *g, const la_get_in_t *in)
{
    if ((uint32_t)(in->now_ms - g->wait_ms) > LA_GET_WAIT_MS) {
        return stop(g, LA_GET_LINK);
    }
    if (!in->link_up) {
        return g->state;
    }
    if (g->resume && !la_fetch_resume(&g->f)) {
        return stop(g, LA_GET_FETCH);  /* not reached: it ran out of tries */
    }
    g->resume = false;
    g->state = LA_GET_RUN;
    return g->state;
}

la_get_state_t la_get_step(la_get_t *g, const la_transport_t *t,
                           const la_get_in_t *in, unsigned blocks)
{
    if (g == NULL || in == NULL) {
        return LA_GET_FAILED;
    }
    if (g->state != LA_GET_RUN && g->state != LA_GET_WAIT) {
        return g->state;
    }
    if (in->armed) {
        return stop(g, LA_GET_ARMED);
    }
    if (g->state == LA_GET_WAIT && wait_step(g, in) != LA_GET_RUN) {
        return g->state;
    }
    if (!in->link_up) {
        return wait_begin(g, in->now_ms, false);
    }
    switch (la_fetch_step(&g->f, t, blocks)) {
    case LA_FETCH_RUNNING:
        return g->state;
    case LA_FETCH_DONE:
        g->state = LA_GET_DONE;
        return g->state;
    case LA_FETCH_FAILED:
    default:
        if (g->f.resumable) {
            return wait_begin(g, in->now_ms, true);
        }
        return stop(g, LA_GET_FETCH);
    }
}

void la_get_stop(la_get_t *g)
{
    if (g != NULL && (g->state == LA_GET_RUN || g->state == LA_GET_WAIT)) {
        (void)stop(g, LA_GET_STOPPED);
    }
}

uint32_t la_get_blocks(const la_get_t *g)
{
    if (g == NULL) {
        return 0u;
    }
    const uint32_t n = (g->f.at + LINK_LD_BYTES - 1u) / LINK_LD_BYTES;
    return (n > g->f.ctl.blocks) ? g->f.ctl.blocks : n;
}

const char *la_get_why(const la_get_t *g)
{
    if (g == NULL || g->state != LA_GET_FAILED) {
        return "";
    }
    switch (g->end) {
    case LA_GET_ARMED:   return "the bench is ARMED";
    case LA_GET_LINK:    return "the link stayed lost";
    case LA_GET_FETCH:   return la_fetch_why(&g->f);
    case LA_GET_STOPPED: return "stopped";
    case LA_GET_NOTHING: return "no capture is held";
    case LA_GET_END_NONE:
    default:             return "";
    }
}

bool la_get_cap(const la_get_t *g, la_sr_cap_t *out)
{
    if (g == NULL || out == NULL || g->state != LA_GET_DONE) {
        return false;
    }
    const la_ctl_t *c = &g->f.ctl;
    if (c->format == LINK_LA_FMT_NONE || c->format >= LINK_LA_FMT_COUNT) {
        return false;
    }
    memset(out, 0, sizeof *out);
    out->fmt = (la_sr_fmt_t)c->format;
    out->span_base = c->span_base;
    out->mask = c->mask;
    out->rate_hz = c->rate_hz;
    out->count = c->count;
    out->data = g->f.buf;
    out->bytes = c->bytes;
    return true;
}

const char *la_get_end_word(link_la_end_t e)
{
    switch (e) {
    case LINK_LA_END_NONE:    return "none";
    case LINK_LA_END_FULL:    return "full";
    case LINK_LA_END_STOP:    return "stop";
    case LINK_LA_END_ARMED:   return "armed";
    case LINK_LA_END_TIMEOUT: return "timeout";
    case LINK_LA_END_PIN:     return "pin";
    default:                  return "?";
    }
}
