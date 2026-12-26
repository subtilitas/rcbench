/**
 * @file
 * @brief The Guition JC3636K518C's encoder decode: see dk518_enc.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "dk518_enc.h"

#include <string.h>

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
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        e->line[i].level = e->line[i].raw;
    }
}

void dk518_enc_resync(dk518_enc_t *e, uint8_t pair, uint64_t us)
{
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        e->line[i].raw = level_of(pair, i);
        e->line[i].since = us;
    }
}

int dk518_enc_poll(dk518_enc_t *e, uint64_t us)
{
    int d = 0;
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        dk518_enc_line_t *l = &e->line[i];
        if (l->raw == l->level || us < l->since
            || us - l->since < DK518_QUIET_US) {
            continue;
        }
        l->level = l->raw;
        if (!l->level) {
            ++l->count;
            d += i == DK518_LINE_CW ? 1 : -1;
        }
    }
    return d;
}

int dk518_enc_edge(dk518_enc_t *e, uint8_t pair, uint64_t us)
{
    const int d = dk518_enc_poll(e, us); /* the levels up to this edge */
    for (unsigned i = 0; i < DK518_LINES; ++i) {
        dk518_enc_line_t *l = &e->line[i];
        if (level_of(pair, i) == l->raw) {
            continue;
        }
        if (us - l->since < DK518_QUIET_US) {
            ++l->bounce;
        }
        l->raw = !l->raw;
        l->since = us;
    }
    return d;
}

uint8_t dk518_enc_pair(const dk518_enc_t *e)
{
    return (uint8_t)((e->line[DK518_LINE_CW].raw ? 2u : 0u)
                     | (e->line[DK518_LINE_CCW].raw ? 1u : 0u));
}
