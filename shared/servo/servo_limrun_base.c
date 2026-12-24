/**
 * @file
 * @brief See servo_limrun_base.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "servo_limrun_base.h"

#include <stdio.h>
#include <string.h>

/**
 * @brief Whether the servo read is the one the values are kept for.
 * @param b    The values kept.
 * @param sv   The servo read.
 * @param same The programmer's own answer for a KST or Chaservo servo.
 * @return true when it is.
 */
static bool is_same(const servo_limrun_base_t *b,
                    const servo_limrun_servo_t *sv, bool same)
{
    if (!b->on || !sv->ok || sv->ident.family != b->family
        || sv->type != b->type || sv->reversion != b->reversion
        || sv->mid != b->mid) {
        return false;
    }
    if (b->family == SERVO_LIMRUN_FAM_KST) {
        return same;
    }
    if (b->unit[0] != '\0') {
        return strcmp(b->unit, sv->ident.unit) == 0;
    }
    for (int g = 0; g < 2; ++g) {
        if (sv->angle[g] != b->left[g] && sv->angle[g] != b->sent[g]) {
            return false;
        }
    }
    return true;
}

bool servo_limrun_base_back(servo_limrun_base_t *b,
                            const servo_limrun_servo_t *sv, bool same)
{
    if (!is_same(b, sv, same) || sv->angle[0] < b->value[0]
        || sv->angle[1] < b->value[1]) {
        return false;
    }
    b->on = false;
    return true;
}

void servo_limrun_base_give(servo_limrun_base_t *b, servo_limrun_servo_t *sv,
                            bool same)
{
    sv->base[0] = 0u;
    sv->base[1] = 0u;
    sv->base_backup[0] = '\0';
    /* Closed: RESTORE did its work. */
    if (!is_same(b, sv, same) || servo_limrun_base_back(b, sv, same)) {
        return;
    }
    for (int g = 0; g < 2; ++g) {
        sv->base[g]      = b->value[g];
        sv->base_side[g] = b->side[g];
    }
    snprintf(sv->base_backup, sizeof(sv->base_backup), "%s", b->backup);
}

void servo_limrun_base_end(servo_limrun_base_t *b,
                           const servo_limrun_servo_t *sv,
                           const servo_limrun_base_run_t *e)
{
    if (e->passed) {
        b->on = false;
        return;
    }
    if (!e->restore) {
        return;
    }
    const bool again = sv->base[0] != 0u;
    if (!again) {
        memset(b, 0, sizeof(*b));
        b->on        = true;
        b->family    = sv->ident.family;
        b->reversion = sv->reversion;
        b->type      = sv->type;
        b->mid       = sv->mid;
        snprintf(b->unit, sizeof(b->unit), "%s", sv->ident.unit);
        snprintf(b->backup, sizeof(b->backup), "%s",
                 e->backup != NULL ? e->backup : "");
        b->side[0] = -1;
        b->side[1] = -1;
    }
    for (int g = 0; g < 2; ++g) {
        if (!again) {
            b->value[g] = sv->angle[g];
        }
        if (e->side[g] >= 0) {
            b->side[g] = e->side[g];
        }
        b->left[g] = e->left[g];
        b->sent[g] = e->sent[g];
    }
}
