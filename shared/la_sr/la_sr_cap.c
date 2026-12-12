/**
 * @file la_sr_cap.c
 * @brief A fetched logic analyser capture as a sigrok session file. See
 *        la_sr_cap.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "la_sr_cap.h"

#include <stdio.h>
#include <string.h>

/** @brief Raw samples handed to la_sr_samples() at a time. */
#define RAW_RUN 256u

/**
 * @brief A little-endian 32-bit value.
 *
 * @param p Its first byte.
 * @return The value.
 */
static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16)
           | ((uint32_t)p[3] << 24);
}

/**
 * @brief Bits a state of layout @p f has.
 *
 * @param f The layout.
 * @return 4, 8 or 32; 0 for an unknown layout.
 */
static unsigned state_bits(la_sr_fmt_t f)
{
    switch (f) {
    case LA_SR_FMT_EDGE: return 8u;
    case LA_SR_FMT_WIDE: return 32u;
    case LA_SR_FMT_RAW4: return 4u;
    case LA_SR_FMT_RAW8: return 8u;
    case LA_SR_FMT_NONE:
    default:             return 0u;
    }
}

/**
 * @brief Bytes @p count events or samples of layout @p f take.
 *
 * @param f The layout.
 * @param count Events or samples.
 * @return The bytes, 64-bit so no count overflows.
 */
static uint64_t bytes_of(la_sr_fmt_t f, uint32_t count)
{
    switch (f) {
    case LA_SR_FMT_EDGE: return (uint64_t)count * 5u;
    case LA_SR_FMT_WIDE: return (uint64_t)count * 8u;
    case LA_SR_FMT_RAW4: return ((uint64_t)count + 1u) / 2u;
    case LA_SR_FMT_RAW8: return count;
    case LA_SR_FMT_NONE:
    default:             return 0u;
    }
}

la_sr_err_t la_sr_cap_check(const la_sr_cap_t *c, la_sr_cap_info_t *info)
{
    if (c == NULL || info == NULL) {
        return LA_SR_ARG;
    }
    memset(info, 0, sizeof *info);
    const unsigned bits = state_bits(c->fmt);
    if (bits == 0u || c->rate_hz == 0u || c->mask == 0u
        || (c->count != 0u && c->data == NULL)
        || bytes_of(c->fmt, c->count) > c->bytes) {
        return LA_SR_ARG;
    }
    for (unsigned b = 0u; b < 32u; b++) {
        if ((c->mask & (1u << b)) == 0u) {
            continue;
        }
        if (b >= bits || info->probes >= LA_SR_PROBES_MAX
            || (unsigned)c->span_base + b > 99u) {
            memset(info, 0, sizeof *info);
            return LA_SR_ARG;
        }
        info->bit[info->probes] = (uint8_t)b;
        (void)snprintf(info->name[info->probes], LA_SR_CAP_NAME, "GP%u",
                       (unsigned)c->span_base + b);
        info->probes++;
    }
    return LA_SR_OK;
}

/**
 * @brief A state's selected pins as probe levels: bit k is probe k+1.
 *
 * @param info The probes.
 * @param state The state.
 * @return The levels.
 */
static uint8_t levels(const la_sr_cap_info_t *info, uint32_t state)
{
    uint8_t v = 0u;
    for (unsigned k = 0u; k < info->probes; k++) {
        v |= (uint8_t)(((state >> info->bit[k]) & 1u) << k);
    }
    return v;
}

/**
 * @brief The state of event @p i of an edge layout.
 *
 * @param c The capture.
 * @param i The event.
 * @return The state.
 */
static uint32_t edge_state(const la_sr_cap_t *c, uint32_t i)
{
    const uint8_t *states = c->data + (size_t)c->count * 4u;
    if (c->fmt == LA_SR_FMT_WIDE) {
        return le32(states + (size_t)i * 4u);
    }
    return states[i];
}

/**
 * @brief The events as changes of the selected pins, on an unwrapped time
 *        line that starts at the first stamp.
 *
 * @param c The capture, an edge layout with at least one event.
 * @param info The probes; takes the edges, dropped and merged counts.
 * @param ed Room for c->count edges.
 * @param e Receives the capture; its tick rate is c->rate_hz.
 */
static void edges_of(const la_sr_cap_t *c, la_sr_cap_info_t *info,
                     la_sr_edge_t *ed, la_sr_edges_t *e)
{
    uint32_t prev = le32(c->data);
    uint64_t t = prev;
    uint8_t level = levels(info, edge_state(c, 0u));
    size_t n = 0u;

    memset(e, 0, sizeof *e);
    e->tick_hz = c->rate_hz;
    e->t_start = t;
    e->level0 = level;
    for (uint32_t i = 1u; i < c->count; i++) {
        const uint32_t s = le32(c->data + (size_t)i * 4u);
        t += (uint32_t)(s - prev);
        prev = s;
        const uint8_t v = levels(info, edge_state(c, i));
        if (n != 0u && ed[n - 1u].t == t) {
            /* A second change on one stamp: the later level stands. */
            info->merged++;
            const uint8_t before = (n >= 2u) ? ed[n - 2u].level : e->level0;
            if (v == before) {
                n--;
            } else {
                ed[n - 1u].level = v;
            }
            level = v;
            continue;
        }
        if (v == level) {
            info->dropped++;
            continue;
        }
        if (t == e->t_start) {
            /* A change on the first stamp: it is the start's level. */
            info->merged++;
            e->level0 = v;
            level = v;
            continue;
        }
        ed[n].t = t;
        ed[n].level = v;
        n++;
        level = v;
    }
    e->t_end = t + 1u;
    e->edge = ed;
    e->n = n;
    info->edges = (uint32_t)n;
}

/**
 * @brief The raw samples, a run at a time, as probe levels.
 *
 * @param w The archive.
 * @param c The capture, a raw layout.
 * @param info The probes.
 * @return LA_SR_OK or la_sr_samples()'s failure.
 */
static la_sr_err_t raw_write(la_sr_t *w, const la_sr_cap_t *c,
                             const la_sr_cap_info_t *info)
{
    uint8_t run[RAW_RUN];
    uint32_t k = 0u;
    while (k < c->count) {
        size_t n = 0u;
        for (; n < RAW_RUN && k < c->count; n++, k++) {
            uint8_t v;
            if (c->fmt == LA_SR_FMT_RAW8) {
                v = c->data[k];
            } else {
                const uint8_t b = c->data[k / 2u];
                v = (uint8_t)(((k & 1u) != 0u ? (b >> 4) : b) & 0x0Fu);
            }
            run[n] = levels(info, v);
        }
        const la_sr_err_t r = la_sr_samples(w, run, n);
        if (r != LA_SR_OK) {
            return r;
        }
    }
    return LA_SR_OK;
}

la_sr_err_t la_sr_cap_write(la_sr_t *w, const la_sr_cap_t *c,
                            la_sr_edge_t *scratch, size_t scratch_n,
                            int64_t mtime, la_sr_put_fn put, void *put_ctx,
                            const la_sr_comp_t *comp, la_sr_cap_info_t *info)
{
    la_sr_cap_info_t own;
    la_sr_cap_info_t *in = (info != NULL) ? info : &own;
    if (w == NULL) {
        return LA_SR_ARG;
    }
    la_sr_err_t r = la_sr_cap_check(c, in);
    if (r != LA_SR_OK) {
        return r;
    }
    const bool edge = c->fmt == LA_SR_FMT_EDGE || c->fmt == LA_SR_FMT_WIDE;
    if (edge && c->count != 0u && (scratch == NULL || scratch_n < c->count)) {
        return LA_SR_ARG;
    }
    la_sr_edges_t e;
    uint32_t div = 1u;
    if (edge && c->count != 0u) {
        edges_of(c, in, scratch, &e);
        r = la_sr_edge_divisor(&e, LA_SR_CAP_BYTES, &div);
        if (r != LA_SR_OK) {
            return r;
        }
    }
    in->div = div;
    in->samplerate_hz = (uint64_t)c->rate_hz / div;

    const char *names[LA_SR_PROBES_MAX];
    for (unsigned k = 0u; k < in->probes; k++) {
        names[k] = in->name[k];
    }
    const la_sr_info_t meta = {
        .samplerate_hz = in->samplerate_hz,
        .probes = in->probes,
        .names = names,
        .mtime = mtime,
    };
    r = la_sr_open(w, &meta, put, put_ctx, comp);
    if (r == LA_SR_OK && c->count != 0u) {
        if (edge) {
            in->samples = la_sr_edge_samples(&e, div);
            r = la_sr_edges(w, &e, div);
        } else {
            in->samples = c->count;
            r = raw_write(w, c, in);
        }
    }
    const la_sr_err_t closed = la_sr_close(w);
    return (r != LA_SR_OK) ? r : closed;
}

const char *la_sr_fmt_name(la_sr_fmt_t f)
{
    switch (f) {
    case LA_SR_FMT_EDGE: return "edge";
    case LA_SR_FMT_WIDE: return "wide edge";
    case LA_SR_FMT_RAW4: return "raw 4-bit";
    case LA_SR_FMT_RAW8: return "raw 8-bit";
    case LA_SR_FMT_NONE:
    default:             return "none";
    }
}
