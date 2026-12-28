/**
 * @file
 * @brief Why the panel started, for the fault log and the alert band.
 *
 * See start_reason.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "start_reason.h"
#include "start_reason_test.h"

#include <stdio.h>

#include "ui_screen.h"
#include "ui_text.h"

const char *start_reason_word(start_reason_t r)
{
    static const char *const k_words[START_REASON_COUNT] = {
        [START_UNKNOWN]       = "UNKNOWN",
        [START_POWER_ON]      = "POWER_ON",
        [START_RESET_PIN]     = "RESET_PIN",
        [START_SOFTWARE]      = "SOFTWARE",
        [START_PANIC]         = "PANIC",
        [START_INT_WATCHDOG]  = "INT_WATCHDOG",
        [START_TASK_WATCHDOG] = "TASK_WATCHDOG",
        [START_WATCHDOG]      = "WATCHDOG",
        [START_CPU_LOCKUP]    = "CPU_LOCKUP",
        [START_BROWNOUT]      = "BROWNOUT",
        [START_POWER_GLITCH]  = "POWER_GLITCH",
        [START_DEEP_SLEEP]    = "DEEP_SLEEP",
        [START_USB]           = "USB",
        [START_JTAG]          = "JTAG",
        [START_EFUSE]         = "EFUSE",
    };
    return ((unsigned)r < (unsigned)START_REASON_COUNT) ? k_words[r]
                                                        : k_words[START_UNKNOWN];
}

void start_reason_line(const start_info_t *s, const char *version,
                       uint32_t uptime_s, char *out, size_t n)
{
    char rom[20] = "";
    if (start_reason_word(s->reason) == start_reason_word(START_UNKNOWN)) {
        (void)snprintf(rom, sizeof(rom), " rom=0x%02lX",
                       (unsigned long)s->raw);
    }
    (void)snprintf(out, n, "t=%lus panel start: reset=%s%s%s firmware=%s",
                   (unsigned long)uptime_s, start_reason_word(s->reason), rom,
                   s->radio_restart ? " then=RADIO_RESTART" : "",
                   version != NULL ? version : "?");
}

/**
 * @brief The check word of a kept reason.
 *
 * @param k  The kept reason, its other words set.
 * @return The word.
 */
static uint32_t keep_check(const start_keep_t *k)
{
    return ~(k->magic ^ k->reason ^ k->raw);
}

start_info_t start_keep_begin(start_keep_t *k, start_reason_t own,
                              uint32_t raw, bool radio_restart)
{
    start_info_t s = { .reason = own, .raw = raw, .radio_restart = false };
    if (radio_restart && own == START_SOFTWARE
        && k->magic == START_KEEP_MAGIC && k->check == keep_check(k)
        && k->reason < (uint32_t)START_REASON_COUNT) {
        s.reason        = (start_reason_t)k->reason;
        s.raw           = k->raw;
        s.radio_restart = true;
    }
    k->magic  = START_KEEP_MAGIC;
    k->reason = (uint32_t)s.reason;
    k->raw    = s.raw;
    k->check  = keep_check(k);
    return s;
}

void start_keep_clear(start_keep_t *k)
{
    k->magic = 0u;
    k->check = 0u;
}

bool start_alert_due(bool waiting, bool on_splash, uint32_t showing)
{
    return waiting && !on_splash && showing == 0u;
}

void start_note_show(const char *text, bool good)
{
    if (good) {
        ui_router_set_success_long(text);
    } else {
        ui_router_set_alert(text);
    }
}

bool start_reason_alert(start_reason_t r, char *out, size_t n)
{
    switch (r) {
    case START_PANIC:
    case START_INT_WATCHDOG:
    case START_TASK_WATCHDOG:
    case START_WATCHDOG:
    case START_CPU_LOCKUP:
        (void)snprintf(out, n, TR(ALERT_START_FAULT), start_reason_word(r));
        return true;
    case START_BROWNOUT:
    case START_POWER_GLITCH:
        (void)snprintf(out, n, TR(ALERT_START_SUPPLY), start_reason_word(r));
        return true;
    case START_UNKNOWN:
    case START_POWER_ON:
    case START_RESET_PIN:
    case START_SOFTWARE:
    case START_DEEP_SLEEP:
    case START_USB:
    case START_JTAG:
    case START_EFUSE:
    case START_REASON_COUNT:
    default:
        break;
    }
    if (n > 0u) {
        out[0] = '\0';
    }
    return false;
}

bool start_note_due(const start_note_t *s, bool mounted)
{
    return !s->done && mounted;
}

void start_note_took(start_note_t *s, bool written, bool no_card)
{
    if (written) {
        s->done = true;
    } else if (!no_card) {
        ++s->tries;
        s->done = s->tries >= START_NOTE_TRIES;
    }
}
