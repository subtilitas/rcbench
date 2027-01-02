/**
 * @file
 * @brief TRAVEL USED of a batch's row in words: how much of the servo's
 *        travel the goals use, and the lever to change.  On the result card
 *        (plane_batch_draw.c) and in the summary (plane_sum_draw.c).
 *
 * SPDX-License-Identifier: MIT
 */

#include <stdio.h>

#include "plane_batch_int.h"
#include "ui_text.h"
#include "ui_theme.h"

/** @brief The row's share: the larger side's.  @param r The row.
 *  @return %; 0 without a check. */
static unsigned used_of(const plane_row_t *r)
{
    return r->used_pct[0] > r->used_pct[1] ? r->used_pct[0] : r->used_pct[1];
}

bool pb_used_text(const plane_row_t *r, char *buf, size_t n, int *ink)
{
    const unsigned used = used_of(r);
    if (used == 0u) {
        return false;
    }
    const servo_linkage_verdict_t v = servo_linkage_verdict((uint16_t)used);
    *ink = v == SERVO_LINKAGE_GOOD ? (int)UI_C_OK : (int)UI_C_WARN;
    (void)snprintf(buf, n, "%u%% %s", used,
                   v == SERVO_LINKAGE_GOOD    ? TR(LK_GOOD)
                   : v == SERVO_LINKAGE_SHORT ? TR(LK_SHORT)
                                              : TR(LK_LITTLE));
    return true;
}

bool pb_linkage_text(const plane_row_t *r, char *buf, size_t n, int *ink)
{
    char used[32];
    if (!pb_used_text(r, used, sizeof(used), ink)) {
        return false;
    }
    (void)snprintf(buf, n, "%s %s", TR(LK_TITLE), used);
    return true;
}

int pb_lever_text(const plane_row_t *r, int i, char *buf, size_t n)
{
    const unsigned arm = r->arm_x10, horn = r->horn_x10;
    const int count = used_of(r) == 0u ? 0
                                       : (arm != 0u ? 1 : 0)
                                             + (horn != 0u ? 1 : 0);
    if (i < 0 || i >= count) {
        return count;
    }
    /* The arm first; the horn is the other way, or the only one. */
    const bool is_horn = i == 1 || arm == 0u;
    const bool little = used_of(r) < SERVO_LINKAGE_GOOD_PCT;
    const unsigned x10 = is_horn ? horn : arm;
    char x[8], t[48];
    (void)snprintf(x, sizeof(x), "%u.%ux", x10 / 10u % 10u, x10 % 10u);
    (void)snprintf(t, sizeof(t), is_horn ? TR(LK_HORN) : TR(LK_ARM), x,
                   is_horn == little ? TR(LK_LONGER) : TR(LK_SHORTER));
    (void)snprintf(buf, n, i == 1 ? TR(PB_LK_OR) : "%s", t);
    return count;
}
