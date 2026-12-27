/**
 * @file
 * @brief The summary of a batch.  See plane_sum.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_sum.h"

#include <stdlib.h>
#include <string.h>

#include "plane_batch.h"

/** @brief PULSE CENTER by plane_pulses_t, us. */
static const uint16_t k_center[PLANE_PULSES_COUNT] = { 1500u, 760u, 1500u };

/**
 * @brief The throws of a side, up and down, and which are out.
 * @param s The side.
 * @param r Its row.
 */
static void throws_of(plane_sum_side_t *s, const plane_row_t *r)
{
    s->unsure = r->throws && r->line_unknown;
    s->axis = r->throws && !r->line && !r->line_unknown;
    const int a = r->throw_ddeg[0], b = r->throw_ddeg[1];
    const int v[2] = { a > b ? a : b, -(a > b ? b : a) };
    for (unsigned k = 0u; k < 2u; ++k) {
        s->fig[k].known = r->throws;
        s->fig[k].v = r->throws ? v[k] : 0;
        s->fig[k].out = r->throws && r->goals_known
                        && abs(v[k] - (int)r->goals.throw_ddeg[k])
                               > (int)r->goals.tol_ddeg;
    }
}

/**
 * @brief The ends of a side: up and down by the direction kept, else toward
 *        1000us and 2000us.
 * @param s The side.
 * @param r Its row.
 */
static void ends_of(plane_sum_side_t *s, const plane_row_t *r)
{
    s->by_pulse = r->way == 0u;
    const unsigned low = s->by_pulse ? 0u : r->way - 1u;
    for (unsigned k = 0u; k < 2u; ++k) {
        s->fig[low ^ k].known = r->ends;
        s->fig[low ^ k].v = r->ends ? r->end_us[k] : 0;
    }
}

/**
 * @brief What a side's currents are.
 * @param r Its row.
 * @return A plane_amps_t: measured, or why there are none.
 */
static plane_amps_t amps_of(const plane_row_t *r)
{
    return r->own ? PLANE_AMPS_PORT
           : !r->idle ? PLANE_AMPS_RAIL
           : r->idle_ma > PLANE_SUM_REST_MA ? PLANE_AMPS_BUSY
                                            : PLANE_AMPS_ABOVE;
}

/**
 * @brief TEST's travel and currents of a side.
 * @param s The side.
 * @param r Its row.
 */
static void test_of(plane_sum_side_t *s, const plane_row_t *r)
{
    const uint16_t ma[2] = { r->hold_ma, r->peak_ma };
    const int rest = s->amps == (uint8_t)PLANE_AMPS_ABOVE ? (int)r->idle_ma
                                                          : 0;
    s->fig[0].known = r->travel_ms != 0u;
    s->fig[0].v = r->travel_ms;
    for (unsigned k = 0u; k < 2u; ++k) {
        const int above = (int)ma[k] - rest;
        s->fig[k + 1u].known = ma[k] != 0u;
        s->fig[k + 1u].v = (ma[k] != 0u && above > 0) ? above : 0;
    }
}

/**
 * @brief How a position's row stands to the plane as it is.
 * @param r   The row.
 * @param key The position.
 * @param run The batch's plane_run_t.
 * @param now The plane; NULL for an old batch.
 * @return The mark.
 */
static plane_mark_t mark_of(const plane_row_t *r, plane_key_t key, uint8_t run,
                            const plane_t *now)
{
    if (r->servo[0] == '\0') {
        return PLANE_MARK_NO_SERVO;
    }
    if (now == NULL) {
        return PLANE_MARK_NONE;
    }
    const plane_pos_t *pos = plane_pos(now, key);
    if (pos == NULL || strcmp(pos->servo, r->servo) != 0) {
        return PLANE_MARK_OTHER_SERVO;
    }
    return (run == (uint8_t)PLANE_RUN_RUDDER_AUTO && r->goals_known
            && !plane_batch_goals_stand(now, key, r))
               ? PLANE_MARK_OLD_GOALS : PLANE_MARK_NONE;
}

/**
 * @brief Fill a side.
 * @param s   The side.
 * @param d   The batch.
 * @param key The position.
 * @param now See plane_sum_make().
 */
static void side_of(plane_sum_side_t *s, const plane_batch_data_t *d,
                    plane_key_t key, const plane_t *now)
{
    const plane_row_t *r = &d->row[key];
    s->key = key;
    s->mark = (uint8_t)mark_of(r, key, d->run, now);
    s->state = (s->mark == (uint8_t)PLANE_MARK_OLD_GOALS)
                   ? (uint8_t)PLANE_OPEN : r->state;
    s->amps = (uint8_t)amps_of(r);
    if (d->run == (uint8_t)PLANE_RUN_RUDDER_AUTO) {
        throws_of(s, r);
    } else if (d->run == (uint8_t)PLANE_RUN_LIMIT_RUN) {
        ends_of(s, r);
    } else {
        test_of(s, r);
    }
}

/**
 * @brief Whether a side's figures count in a comparison: those of a run that
 *        finished, of the servo and the goals of now.
 * @param s The side.
 * @return True when a side's figures count in a comparison.
 */
static bool counts(const plane_sum_side_t *s)
{
    return s->key != PLANE_K_NONE && s->mark == (uint8_t)PLANE_MARK_NONE
           && s->state != (uint8_t)PLANE_OPEN
           && s->state != (uint8_t)PLANE_SKIPPED;
}

/**
 * @brief Whether figure @p f of two sides may be compared.
 * @param w The row.
 * @param d The batch.
 * @param f The figure.
 * @return PLANE_CMP_OK or why not.
 */
static plane_cmp_t compare(const plane_sum_row_t *w,
                           const plane_batch_data_t *d, unsigned f)
{
    const plane_sum_side_t *l = &w->side[0], *r = &w->side[1];
    if (!counts(l) || !counts(r)) {
        return PLANE_CMP_ALONE;
    }
    if (!l->fig[f].known || !r->fig[f].known) {
        return PLANE_CMP_NONE;
    }
    if (l->unsure != r->unsure) {
        return PLANE_CMP_ABOUT;
    }
    if (l->axis != r->axis) {
        return PLANE_CMP_AXIS;
    }
    if (l->by_pulse || r->by_pulse) {
        return PLANE_CMP_WAY;
    }
    if (d->run != (uint8_t)PLANE_RUN_TEST) {
        return PLANE_CMP_OK;
    }
    if (d->row[l->key].supply_dv != d->row[r->key].supply_dv) {
        return PLANE_CMP_SUPPLY;
    }
    const bool like = l->amps == r->amps
                      && (l->amps == (uint8_t)PLANE_AMPS_ABOVE
                          || l->amps == (uint8_t)PLANE_AMPS_PORT);
    return (f == 0u || like) ? PLANE_CMP_OK : PLANE_CMP_REST;
}

/**
 * @brief The differences of a row.
 * @param w The row.
 * @param d The batch.
 */
static void differ(plane_sum_row_t *w, const plane_batch_data_t *d)
{
    /* Two ends are held against each other by their way from PULSE CENTER. */
    const int mid = (d->run == (uint8_t)PLANE_RUN_LIMIT_RUN
                     && d->pulses < (uint8_t)PLANE_PULSES_COUNT)
                        ? (int)k_center[d->pulses] : 0;
    for (unsigned f = 0u; f < PLANE_SUM_FIGS; ++f) {
        w->diff[f].why = (uint8_t)compare(w, d, f);
        if (w->diff[f].why == (uint8_t)PLANE_CMP_OK) {
            w->diff[f].v = abs(abs((int)w->side[0].fig[f].v - mid)
                               - abs((int)w->side[1].fig[f].v - mid));
        }
    }
}

/**
 * @brief How urgent a position is: a plane_next_t, the lower the sooner.
 * @param s The side; its servo is still there.
 * @param r Its row.
 * @return It; PLANE_NEXT_NOTHING for one with its result.
 */
static plane_next_t next_of(const plane_sum_side_t *s, const plane_row_t *r)
{
    if (r->restore[0] != 0u || r->restore[1] != 0u) {
        return PLANE_NEXT_RESTORE;
    }
    switch ((plane_state_t)s->state) {
    case PLANE_FAILED:  return PLANE_NEXT_FAILED;
    case PLANE_OPEN:    return PLANE_NEXT_OPEN;
    case PLANE_BINDS:   return PLANE_NEXT_BINDS;
    case PLANE_SKIPPED: return PLANE_NEXT_SKIPPED;
    default:            return PLANE_NEXT_NOTHING;
    }
}

/**
 * @brief Count a position, and take it for what comes next.
 * @param s     The summary.
 * @param key   The position.
 * @param state Its plane_state_t.
 * @param n     What is to be done on it.
 */
static void count_one(plane_sum_t *s, plane_key_t key, uint8_t state,
                      plane_next_t n)
{
    ++s->total;
    ++s->count[state < (uint8_t)PLANE_STATE_COUNT ? state
                                                  : (uint8_t)PLANE_OPEN];
    if (n != PLANE_NEXT_NOTHING
        && (s->next == (uint8_t)PLANE_NEXT_NOTHING || (uint8_t)n < s->next)) {
        s->next = (uint8_t)n;
        s->next_key = key;
    }
}

/**
 * @brief Count a side whose servo is still there.
 * @param s The summary.
 * @param e The side.
 * @param r Its row.
 */
static void count_in(plane_sum_t *s, const plane_sum_side_t *e,
                     const plane_row_t *r)
{
    if (e->mark == (uint8_t)PLANE_MARK_NONE
        || e->mark == (uint8_t)PLANE_MARK_OLD_GOALS) {
        count_one(s, e->key, e->state, next_of(e, r));
    }
}

/**
 * @brief Count the positions whose servo has no result of this batch: another
 *        servo since, or one where there was none.  Each is open.
 * @param s   The summary.
 * @param d   The batch.
 * @param now The plane now.
 */
static void count_new(plane_sum_t *s, const plane_batch_data_t *d,
                      const plane_t *now)
{
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(now, keys);
    for (size_t i = 0u; i < n; ++i) {
        const char *id = plane_pos(now, keys[i])->servo;
        if (id[0] != '\0' && strcmp(id, d->row[keys[i]].servo) != 0
            && plane_batch_takes(now, keys[i], (plane_run_t)d->run)) {
            count_one(s, keys[i], (uint8_t)PLANE_OPEN, PLANE_NEXT_OPEN);
        }
    }
}

/**
 * @brief Whether the plane has other servos or surfaces than the batch's.
 * @param d    The batch.
 * @param then The plane then.
 * @param now  The plane now.
 * @return True when the plane has other servos or surfaces than the batch's.
 */
static bool other(const plane_batch_data_t *d, const plane_t *then,
                  const plane_t *now)
{
    if (then->type != now->type || then->target != now->target
        || memcmp(then->count, now->count, sizeof(now->count)) != 0) {
        return true;
    }
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_pos_t *pos = plane_pos(now, (plane_key_t)k);
        if (strcmp(pos != NULL ? pos->servo : "", d->row[k].servo) != 0) {
            return true;
        }
    }
    return false;
}

void plane_sum_make(plane_sum_t *s, const plane_batch_data_t *d,
                    const plane_t *then, const plane_t *now)
{
    if (s == NULL) {
        return;
    }
    memset(s, 0, sizeof(*s));
    s->next_key = PLANE_K_NONE;
    if (d == NULL || then == NULL) {
        return;
    }
    s->run = d->run;
    s->figs = (d->run == (uint8_t)PLANE_RUN_TEST) ? 3u : 2u;
    s->changed = now != NULL && other(d, then, now);
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = plane_list(then, keys);
    for (size_t i = 0u; i < n; ++i) {
        plane_pos_info_t f;
        (void)plane_pos_info(then, keys[i], &f);
        if (!plane_batch_takes(then, keys[i], (plane_run_t)d->run)) {
            s->apart = (uint8_t)(s->apart
                                 + (d->row[keys[i]].servo[0] != '\0'));
            continue;
        }
        const bool two = f.partner != PLANE_K_NONE;
        if ((two && f.side == PLANE_SIDE_RIGHT)
            || (d->row[keys[i]].servo[0] == '\0'
                && (!two || d->row[f.partner].servo[0] == '\0'))) {
            continue;           /* with its left one, or nothing there */
        }
        plane_sum_row_t *w = &s->row[s->rows++];
        side_of(&w->side[0], d, keys[i], now);
        count_in(s, &w->side[0], &d->row[keys[i]]);
        w->side[1].key = PLANE_K_NONE;
        if (two) {
            side_of(&w->side[1], d, f.partner, now);
            count_in(s, &w->side[1], &d->row[f.partner]);
        }
        differ(w, d);
    }
    if (now != NULL) {
        count_new(s, d, now);
    }
}
