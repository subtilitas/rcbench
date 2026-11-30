/**
 * @file
 * @brief The `event` column's words, written and read back, and a run's
 *        events as the control task keeps them.  See log_event.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "log_event.h"

#include <stdio.h>
#include <string.h>

/** @brief Each kind's word, in log_ev_kind_t order. */
static const char *const k_words[LOG_EVT_KINDS] = {
    "", "STOP", "ERROR", "SAFE", "OFF", "END", "CARD",
};

/** @brief Each site's word, in log_site_t order. */
static const char *const k_sites[LOG_SITE_COUNT] = {
    "", "LIMIT", "PROG5V", "WATCHDOG", "TOUCH", "SUPPLY", "TRIP",
    "READING", "CARD", "PROG", "DIAL", "NODE", "LINK", "RENDER",
};

const char *log_event_word(log_ev_kind_t kind)
{
    return ((unsigned)kind < (unsigned)LOG_EVT_KINDS) ? k_words[kind] : "";
}

const char *log_site_word(log_site_t site)
{
    return ((unsigned)site < (unsigned)LOG_SITE_COUNT) ? k_sites[site] : "";
}

size_t log_event_format(const log_event_t *e, char *out, size_t n)
{
    if (out == NULL || n == 0u) {
        return 0u;
    }
    out[0] = '\0';
    if (e == NULL) {
        return 0u;
    }
    const char *word = log_event_word((log_ev_kind_t)e->kind);
    if (word[0] == '\0') {
        return 0u;
    }
    const char *site = (e->kind == (uint8_t)LOG_EVT_ERROR)
                           ? log_site_word((log_site_t)e->site) : "";
    const int k = snprintf(out, n, "%s%s%s", word, site[0] != '\0' ? " " : "",
                           site);
    if (k < 0 || (size_t)k >= n) {
        out[0] = '\0';
        return 0u;
    }
    return (size_t)k;
}

/**
 * @brief The word at @p s, to the next space or the end, as an index of
 *        @p table.
 * @param s     The text, white space before it skipped.
 * @param table The words; entry 0 is "".
 * @param count Its entries.
 * @param end   Receives the first byte after the word.
 * @return The index, 1 to @p count - 1; 0 for none.
 */
static unsigned word_at(const char *s, const char *const *table,
                        unsigned count, const char **end)
{
    while (*s == ' ' || *s == '\t') {
        ++s;
    }
    size_t len = 0u;
    while (s[len] != '\0' && s[len] != ' ' && s[len] != '\t'
           && s[len] != '\r' && s[len] != '\n') {
        ++len;
    }
    *end = s + len;
    for (unsigned i = 1u; i < count && len > 0u; ++i) {
        if (strlen(table[i]) == len && strncmp(table[i], s, len) == 0) {
            return i;
        }
    }
    return 0u;
}

bool log_event_parse(const char *cell, log_event_t *out)
{
    log_event_t e = { (uint8_t)LOG_EVT_NONE, (uint8_t)LOG_SITE_NONE };
    bool ok = false;
    if (cell != NULL) {
        const char *rest = cell;
        const unsigned kind = word_at(cell, k_words, LOG_EVT_KINDS, &rest);
        if (kind != 0u) {
            e.kind = (uint8_t)kind;
            ok = true;
            if (kind == (unsigned)LOG_EVT_ERROR) {
                e.site = (uint8_t)word_at(rest, k_sites, LOG_SITE_COUNT,
                                          &rest);
            }
        }
    }
    if (out != NULL) {
        *out = e;
    }
    return ok;
}

void log_event_run_start(log_event_run_t *r)
{
    if (r != NULL) {
        atomic_store(&r->first, (uint_least16_t)0u);
        r->gap = false;
    }
}

/**
 * @brief The kept event out of its packed word.
 * @param r The run's events; NULL for none.
 * @return The event; LOG_EVT_NONE for none.
 */
static log_event_t first_of(const log_event_run_t *r)
{
    log_event_t e = { (uint8_t)LOG_EVT_NONE, (uint8_t)LOG_SITE_NONE };
    if (r != NULL) {
        const uint_least16_t w =
            atomic_load(&r->first);
        e.kind = (uint8_t)(w & 0xFFu);
        e.site = (uint8_t)(w >> 8);
    }
    return e;
}

void log_event_note(log_event_run_t *r, log_ev_kind_t kind, log_site_t site)
{
    if (r == NULL || (kind != LOG_EVT_STOP && kind != LOG_EVT_ERROR)) {
        return;
    }
    const unsigned s = (kind == LOG_EVT_ERROR
                        && (unsigned)site < (unsigned)LOG_SITE_COUNT)
                           ? (unsigned)site : (unsigned)LOG_SITE_NONE;
    uint_least16_t none = 0u;
    (void)atomic_compare_exchange_strong(
        &r->first, &none, (uint_least16_t)((unsigned)kind | (s << 8)));
}

log_event_t log_event_row(const log_event_run_t *r)
{
    const log_event_t e = {
        (uint8_t)((r != NULL && r->gap) ? LOG_EVT_CARD : LOG_EVT_NONE),
        (uint8_t)LOG_SITE_NONE,
    };
    return e;
}

void log_event_posted(log_event_run_t *r, bool taken)
{
    if (r != NULL) {
        r->gap = !taken;
    }
}

log_event_t log_event_run_end(const log_event_run_t *r, bool bench_run,
                              bool outputs_off)
{
    log_event_t e = { (uint8_t)LOG_EVT_END, (uint8_t)LOG_SITE_NONE };
    if (!outputs_off) {
        return e;
    }
    const log_event_t f = first_of(r);
    if (f.kind != (uint8_t)LOG_EVT_NONE) {
        return f;
    }
    e.kind = (uint8_t)(bench_run ? LOG_EVT_SAFE : LOG_EVT_OFF);
    return e;
}
