/**
 * @file
 * @brief The band's supply chip: what it knows of each output and its text.
 *
 * SPDX-License-Identifier: MIT
 */
#include "band_supply.h"

#include <stdio.h>
#include <string.h>

/**
 * @brief Take a reading into the voltage shown: to its nearest 100mV when it
 *        is BAND_SUPPLY_HYST_MV or more from that, or none is shown.
 * @param out the output
 * @param mv  the reading, mV
 */
static void follow_mv(band_supply_t *out, uint16_t mv)
{
    const uint16_t gap = (mv > out->mv) ? (uint16_t)(mv - out->mv)
                                        : (uint16_t)(out->mv - mv);
    if (!out->has_mv || gap >= BAND_SUPPLY_HYST_MV) {
        out->mv = (uint16_t)(((uint32_t)mv + 50u) / 100u * 100u);
    }
    out->has_mv = true;
}

/**
 * @brief Whether the output is off as read, into off_read: off_known for
 *        settle_ms without a break.
 * @param t      the tracker
 * @param in     the facts
 * @param now_ms the time, ms
 */
static void off_step(band_supply_track_t *t, const band_supply_in_t *in,
                     uint32_t now_ms)
{
    if (in->off_known && !t->settling) {
        t->known_ms = now_ms;
    }
    t->settling     = in->off_known;
    t->out.off_read = in->off_known
                      && (uint32_t)(now_ms - t->known_ms) >= in->settle_ms;
}

void band_supply_step(band_supply_track_t *t, const band_supply_in_t *in,
                      uint32_t now_ms)
{
    if (t == NULL || in == NULL) {
        return;
    }
    if (!in->fitted) {
        const band_supply_track_t was = *t;
        memset(t, 0, sizeof(*t));
        t->settling = was.settling;
        t->known_ms = was.known_ms;
        off_step(t, in, now_ms);
        return;
    }
    if (!t->fitted) {
        t->fitted   = true;
        t->settling = false;    /* known anew of a supply that came */
    }
    if (!in->fresh) {
        if (t->seen && (uint32_t)(now_ms - t->read_ms) < in->grace_ms) {
            return;
        }
        t->seen = false;
        t->settling = t->out.off_read = false;
        if (t->out.state != (uint8_t)BAND_SUPPLY_OFF || in->due) {
            t->out.state  = (uint8_t)BAND_SUPPLY_UNKNOWN;
            t->out.has_mv = false;
        }
        return;
    }
    t->seen    = true;
    t->read_ms = now_ms;
    if (in->port && !t->port) {
        /* The count of a session's start.  Reads may show the output on
         * once more after an OFF: the count stays, so the off read after
         * them is no power cycle. */
        t->offs = in->offs;
    }
    t->port = in->port;
    if (in->on) {
        t->on_ms = now_ms;
        t->settling = t->out.off_read = false;
        t->out.state   = (uint8_t)BAND_SUPPLY_ON;
        t->out.nominal = in->nominal;
        if (in->has_mv) {
            follow_mv(&t->out, in->mv);
        } else {
            t->out.has_mv = false;
        }
        return;
    }
    /* Off as read.  In a port's power cycle an output that was on is on
     * again within the cycle; one the panel switched off is not. */
    if (t->out.state == (uint8_t)BAND_SUPPLY_ON && in->port
        && in->offs == t->offs
        && (uint32_t)(now_ms - t->on_ms) < BAND_SUPPLY_CYCLE_MS) {
        return;
    }
    memset(&t->out, 0, sizeof(t->out));
    off_step(t, in, now_ms);
}

/** @brief The packed word's bit for a nominal voltage, above the voltage's 16
 *         bits and the state's 2. */
#define PACK_NOMINAL (1u << 18)
/** @brief The packed word's bit for a voltage that is known. */
#define PACK_HAS_MV  (1u << 19)
/** @brief The packed word's bit for an output off as read. */
#define PACK_OFF_READ (1u << 20)

uint32_t band_supply_pack(const band_supply_t *s)
{
    if (s == NULL || s->state == (uint8_t)BAND_SUPPLY_OFF) {
        return (s != NULL && s->off_read) ? PACK_OFF_READ : 0u;
    }
    return (uint32_t)s->mv | ((uint32_t)(s->state & 3u) << 16)
           | (s->nominal ? PACK_NOMINAL : 0u) | (s->has_mv ? PACK_HAS_MV : 0u);
}

band_supply_t band_supply_unpack(uint32_t word)
{
    const band_supply_t s = {
        .state   = (uint8_t)((word >> 16) & 3u),
        .nominal = (word & PACK_NOMINAL) != 0u,
        .mv      = (uint16_t)(word & 0xFFFFu),
        .has_mv  = (word & PACK_HAS_MV) != 0u,
        .off_read = (word & PACK_OFF_READ) != 0u,
    };
    return s;
}

bool band_supply_shown(const band_supply_t *s)
{
    for (int i = 0; s != NULL && i < (int)BAND_SUPPLY_COUNT; ++i) {
        if (s[i].state != (uint8_t)BAND_SUPPLY_OFF) {
            return true;
        }
    }
    return false;
}

bool band_supply_on(const band_supply_t *s)
{
    for (int i = 0; s != NULL && i < (int)BAND_SUPPLY_COUNT; ++i) {
        if (s[i].state == (uint8_t)BAND_SUPPLY_ON) {
            return true;
        }
    }
    return false;
}

bool band_supply_unknown(const band_supply_t *s)
{
    for (int i = 0; s != NULL && i < (int)BAND_SUPPLY_COUNT; ++i) {
        if (s[i].state == (uint8_t)BAND_SUPPLY_UNKNOWN) {
            return true;
        }
    }
    return false;
}

bool band_supply_all_off(const band_supply_t *s)
{
    for (int i = 0; s != NULL && i < (int)BAND_SUPPLY_COUNT; ++i) {
        if (s[i].state != (uint8_t)BAND_SUPPLY_OFF || !s[i].off_read) {
            return false;
        }
    }
    return s != NULL;
}

/**
 * @brief Append text to a buffer, cut at its end.
 * @param buf  the text so far
 * @param n    the buffer's size, bytes
 * @param more what to append
 */
static void append(char *buf, size_t n, const char *more)
{
    const size_t len = strlen(buf);
    if (len + 1u < n) {
        snprintf(buf + len, n - len, "%s", more);
    }
}

void band_supply_volts(const band_supply_t *s, char *buf, size_t n)
{
    if (s == NULL || !s->has_mv) {
        snprintf(buf, n, "--V");
    } else if (s->nominal) {
        snprintf(buf, n, "%uV", (unsigned)(s->mv / 1000u));
    } else {
        snprintf(buf, n, "%u.%uV", (unsigned)(s->mv / 1000u),
                 (unsigned)(s->mv % 1000u / 100u));
    }
}

/**
 * @brief Append one output's voltage (band_supply_volts()).
 * @param s   the output
 * @param buf the text so far
 * @param n   its size, bytes
 */
static void append_volts(const band_supply_t *s, char *buf, size_t n)
{
    char v[12];
    band_supply_volts(s, v, sizeof(v));
    append(buf, n, v);
}

void band_supply_label(const band_supply_t *s, band_supply_form_t form,
                       const char *on_word, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return;
    }
    buf[0] = '\0';
    if (!band_supply_shown(s)) {
        return;
    }
    int count = 0;
    int top = -1;
    for (int i = 0; i < (int)BAND_SUPPLY_COUNT; ++i) {
        if (s[i].state == (uint8_t)BAND_SUPPLY_OFF) {
            continue;
        }
        if (form != BAND_SUPPLY_LEAST) {
            if (count > 0) {
                append(buf, n, "+");
            }
            append_volts(&s[i], buf, n);
        }
        ++count;
        if (top < 0 || (s[i].has_mv
                        && (!s[top].has_mv || s[i].mv > s[top].mv))) {
            top = i;
        }
    }
    if (form == BAND_SUPPLY_LEAST) {
        append_volts(&s[top], buf, n);
        if (count > 1) {
            append(buf, n, "+");
        }
    }
    if (band_supply_unknown(s)) {
        append(buf, n, " ?");
    } else if (form == BAND_SUPPLY_FULL && on_word != NULL) {
        append(buf, n, " ");
        append(buf, n, on_word);
    }
}
