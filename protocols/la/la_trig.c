/**
 * @file
 * @brief The LA's trigger over an edge stream.
 *
 * See la_trig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "la_trig.h"

#include <string.h>

void la_trig_init(la_trig_t *t, const la_trigdef_t *d, const la_plan_t *p)
{
    memset(t, 0, sizeof(*t));
    t->kind     = d->kind;
    t->mask     = p->mask;
    t->stamp_hz = p->stamp_hz;
    if (d->kind == LA_TRIG_LEVEL || d->kind == LA_TRIG_UART) {
        t->bit = (uint8_t)(d->gpio - p->span_base);
    }
    t->level = d->level;
    t->baud  = d->baud;
    t->len   = d->len <= LA_PATTERN_MAX ? d->len : (uint8_t)LA_PATTERN_MAX;
    memcpy(t->pattern, d->pattern, t->len);
}

/**
 * @brief Records the trigger.
 *
 * @param t      The trigger.
 * @param index  The event it fired on.
 * @param stamp  Its stamp.
 * @param end    The end stamp (UART), else @p stamp.
 * @return       always true: the trigger has fired.
 */
static bool fire(la_trig_t *t, uint32_t index, uint32_t stamp, uint32_t end)
{
    t->fired = true;
    t->index = index;
    t->stamp = stamp;
    t->end   = end;
    return true;
}

/**
 * @brief A byte the decoder gave, into the pattern.
 *
 * @param t  The trigger.
 * @param r  What the decoder gave.
 * @param b  The byte.
 * @return   true when the pattern is complete.
 */
static bool take_byte(la_trig_t *t, la_uart_res_t r, const la_uart_byte_t *b)
{
    if (r == LA_UART_FRAMING) {
        t->seen = 0u;
        return false;
    }
    if (r != LA_UART_BYTE || t->len == 0u) {
        return false;
    }
    if (t->seen == t->len) {
        memmove(&t->hist[0], &t->hist[1],
                (size_t)(t->len - 1u) * sizeof(t->hist[0]));
        t->seen--;
    }
    t->hist[t->seen++] = *b;
    if (t->seen < t->len) {
        return false;
    }
    for (uint8_t i = 0u; i < t->len; i++) {
        if (t->hist[i].value != t->pattern[i]) {
            return false;
        }
    }
    return fire(t, t->hist[0].index, t->hist[0].start, b->end);
}

bool la_trig_event(la_trig_t *t, uint32_t state, uint32_t stamp)
{
    if (t->fired) {
        return false;
    }
    const uint32_t i = t->events++;
    const uint8_t lv = (uint8_t)((state >> t->bit) & 1u);
    if (i == 0u) {
        t->first = state;
        if (t->kind == LA_TRIG_UART) {
            la_uart_init(&t->uart, t->baud, t->stamp_hz, lv);
        }
    }
    switch (t->kind) {
    case LA_TRIG_NONE:
        return fire(t, i, stamp, stamp);
    case LA_TRIG_EDGE:
        if (((state ^ t->first) & t->mask) != 0u) {
            return fire(t, i, stamp, stamp);
        }
        return false;
    case LA_TRIG_LEVEL:
        if (lv == t->level) {
            return fire(t, i, stamp, stamp);
        }
        return false;
    case LA_TRIG_UART: {
        la_uart_byte_t b;
        const la_uart_res_t r = la_uart_edge(&t->uart, lv, stamp, i, &b);
        return take_byte(t, r, &b);
    }
    default:
        return false;
    }
}

void la_trig_lost(la_trig_t *t, uint32_t state)
{
    if (t->fired || t->kind != LA_TRIG_UART || t->events == 0u) {
        return;
    }
    const la_uart_t old = t->uart;
    la_uart_init(&t->uart, t->baud, t->stamp_hz,
                 (uint8_t)((state >> t->bit) & 1u));
    t->uart.bytes    = old.bytes;
    t->uart.framing  = old.framing;
    t->uart.glitches = old.glitches;
    t->seen = 0u;
}

bool la_trig_idle(la_trig_t *t, uint32_t now)
{
    if (t->fired || t->kind != LA_TRIG_UART || t->events == 0u) {
        return false;
    }
    la_uart_byte_t b;
    const la_uart_res_t r = la_uart_until(&t->uart, now, &b);
    return take_byte(t, r, &b);
}

uint32_t la_trig_ring(la_trig_t *t, const uint32_t *stamps,
                      const uint8_t *states, uint32_t cap, uint32_t from,
                      uint32_t count)
{
    if (t->fired || cap == 0u) {
        return 0u;
    }
    count = count <= cap ? count : cap;
    uint32_t slot = from % cap;
    for (uint32_t n = 0u; n < count; n++) {
        if (la_trig_event(t, states[slot], stamps[slot])) {
            return n + 1u;
        }
        slot = slot + 1u == cap ? 0u : slot + 1u;
    }
    return count;
}
