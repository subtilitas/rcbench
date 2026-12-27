/**
 * @file link_pw_names.c
 * @brief The POWER page's values in words (link_pw_names.h).
 *
 * SPDX-License-Identifier: MIT
 */
#include "link_pw_names.h"

#include <stdio.h>
#include <string.h>

#include "link_pages_power.h"

/** @brief REASON's names, by value. */
static const char *const k_names[LINK_PW_REASON_COUNT] = {
    "NONE",         "VIN LOW",       "INA SETUP",     "F7 STEP0",
    "NO HEARTBEAT", "CRIT",          "NO ACK",        "CONV WRITE",
    "REF MISMATCH", "RAIL HIGH",     "RAIL NOT UP",   "F7 GATE",
    "F7 DISCHARGE", "F8 HEARTBEAT",  "F9A LOAD",      "F9B GATE",
    "F9B DISCHARGE", "INA CLEAR",    "CONV FAULT",    "GATE BLOCK",
    "PORT SWITCHES NOT FITTED", "EN REFUSED", "PORT SHORT", "TEST RUNNING",
    "PORT NOT FOUND", "PORT STILL LIVE", "INA LOST",
};

const char *link_pw_reason_name(unsigned reason)
{
    return reason < LINK_PW_REASON_COUNT ? k_names[reason] : "?";
}

/**
 * @brief Append a word, after ", " when the text is not empty.
 * @param buf The text.  @param n Its size.  @param len Its length so far.
 * @param w The word.
 * @return The new length.
 */
static size_t add(char *buf, size_t n, size_t len, const char *w)
{
    const int k = snprintf(buf + len, n - len, "%s%s", len > 0u ? ", " : "", w);
    if (k < 0) {
        return len;
    }
    return (size_t)k < n - len ? len + (size_t)k : n - 1u;
}

size_t link_pw_trip_text(uint16_t tripped, char *buf, size_t n)
{
    if (buf == NULL || n == 0u) {
        return 0u;
    }
    buf[0] = '\0';
    size_t len = 0u;
    const uint16_t cf = (uint16_t)(tripped & LINK_PW_PORT_ALL);
    if (cf != 0u) {
        unsigned k = 0u;
        while ((cf & (1u << k)) == 0u) {
            ++k;
        }
        char w[24];
        (void)snprintf(w, sizeof w, "OVERCURRENT S%u%s", k + 1u,
                       (cf & (uint16_t)~(1u << k)) != 0u ? "+" : "");
        len = add(buf, n, len, w);
    }
    static const struct {
        uint16_t    bit;
        const char *word;
    } k_bits[] = {
        { LINK_PW_TRIP_CRIT_N, "CRIT ALERT" },
        { LINK_PW_TRIP_THERMAL, "SWITCH THERMAL" },
        { LINK_PW_TRIP_LIMIT, "SENSE LIMIT" },
        { LINK_PW_TRIP_RAIL, "RAIL STOPPED" },
    };
    for (size_t i = 0; i < sizeof k_bits / sizeof k_bits[0]; ++i) {
        if ((tripped & k_bits[i].bit) != 0u && len + 1u < n) {
            len = add(buf, n, len, k_bits[i].word);
        }
    }
    return len;
}
