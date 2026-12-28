/**
 * @file
 * @brief The Guition JC3636K518C's encoder decode: see dk518_enc.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dk518_enc.h"

#include <string.h>

/** @brief The time between two readings of dk518_enc_rest(), ms. */
#define REST_STEP_MS 10u

/**
 * @brief A line's level in a pair.
 * @param pair the pair
 * @param i    dk518_line_t
 * @return true for high
 */
static bool level_of(uint8_t pair, unsigned i)
{
    return ((pair >> i) & 1u) != 0u;
}

void dk518_enc_init(dk518_enc_t *e, uint8_t pair, uint64_t us)
{
    memset(e, 0, sizeof *e);
    dk518_enc_resync(e, pair, us);
}

void dk518_enc_resync(dk518_enc_t *e, uint8_t pair, uint64_t us)
{
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        e->line[i].raw = level_of(pair, i);
        e->line[i].since = us;
        e->line[i].open = false;
    }
}

/**
 * @brief Count a line's open detent once it was low long enough.
 * @param e  the decode
 * @param i  dk518_line_t, a line that is low since its last edge
 * @param us the time, not before that edge
 * @return 1 or -1 for a detent of the line's direction, else 0
 */
static int close_low(dk518_enc_t *e, unsigned i, uint64_t us)
{
    dk518_enc_line_t *l = &e->line[i];
    if (!l->open || l->low + (us - l->since) < DK518_LOW_US) {
        return 0;
    }
    l->open = false;
    ++l->count;
    return i == DK518_LINE_CW ? 1 : -1;
}

int dk518_enc_edge(dk518_enc_t *e, uint8_t pair, uint64_t us)
{
    int d = 0;
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        dk518_enc_line_t *l = &e->line[i];
        /* An edge from before a resync: the level taken there is newer. */
        if (level_of(pair, i) == l->raw || us < l->since) {
            continue;
        }
        const uint64_t lasted = us - l->since;
        if (!l->raw) {
            d += close_low(e, i, us);
            if (l->open) {
                l->low += (uint32_t)lasted; /* under DK518_LOW_US */
            }
        } else if (lasted >= DK518_HIGH_US) {
            /* One still open was a spike: dropped here. */
            l->open = true;
            l->low = 0u;
        } else {
            ++l->bounce;
        }
        l->raw = !l->raw;
        l->since = us;
    }
    return d;
}

int dk518_enc_poll(dk518_enc_t *e, uint64_t us)
{
    int d = 0;
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        if (!e->line[i].raw && us >= e->line[i].since) {
            d += close_low(e, i, us);
        }
    }
    return d;
}

uint8_t dk518_enc_wake(uint8_t pair)
{
    /* High is 1 in a pair, so the high lines are the pair. */
    return pair & (uint8_t)((1u << DK518_LINES) - 1u);
}

uint8_t dk518_enc_rest(uint8_t (*levels)(void), void (*wait)(uint32_t ms),
                       uint32_t most_ms)
{
    const uint8_t high = (1u << DK518_LINES) - 1u;
    uint8_t pair = levels();
    for (uint32_t t = 0u; pair != high && t < most_ms; t += REST_STEP_MS) {
        wait(REST_STEP_MS);
        pair = levels();
    }
    return pair;
}

uint8_t dk518_enc_pair(const dk518_enc_t *e)
{
    return (uint8_t)((e->line[DK518_LINE_CW].raw ? 2u : 0u)
                     | (e->line[DK518_LINE_CCW].raw ? 1u : 0u));
}
