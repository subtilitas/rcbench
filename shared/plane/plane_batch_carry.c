/**
 * @file
 * @brief What passes from a batch to the plane, to its next batch and back.
 *        See plane_batch_file.h.
 *
 * SPDX-License-Identifier: MIT
 */

#include "plane_batch_file.h"

#include <stdio.h>
#include <string.h>

bool plane_batch_carry_one(plane_row_t *to, const plane_batch_data_t *from,
                           const char *id)
{
    (void)snprintf(to->servo, sizeof(to->servo), "%s", id);
    for (unsigned f = 0u; f < PLANE_KEYS && id[0] != '\0'; ++f) {
        const plane_row_t *r = &from->row[f];
        if (strcmp(r->servo, id) == 0) {
            to->maker = r->maker;
            to->ident = r->ident;
            memcpy(to->restore, r->restore, sizeof(to->restore));
            return true;
        }
    }
    return false;
}

void plane_batch_then(const plane_batch_data_t *d, const plane_t *now,
                      plane_t *then)
{
    if (d == NULL || now == NULL || then == NULL) {
        return;
    }
    const plane_shape_t *s = &d->shape;
    (void)plane_init(then, (plane_type_t)(s->known ? s->type : now->type));
    memcpy(then->count, s->known ? s->count : now->count,
           sizeof(then->count));
    then->target = s->target;
    then->run = d->run;
    then->batch = d->number;
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        const plane_row_t *r = &d->row[k];
        plane_pos_t *pos = &then->pos[k];
        memcpy(pos->servo, r->servo, sizeof(pos->servo));
        memcpy(pos->run, r->run, sizeof(pos->run));
        pos->port = r->port;
        pos->state = r->state;
        if (r->servo[0] != '\0'
            && strcmp(r->servo, now->pos[k].servo) == 0) {
            memcpy(pos->name, now->pos[k].name, sizeof(pos->name));
        }
    }
}

bool plane_batch_goals_stand(const plane_t *p, plane_key_t key,
                             const plane_row_t *r)
{
    plane_goals_t g;
    return p != NULL && r != NULL && r->goals_known
           && plane_goals(p, plane_group(key), &g)
           && g.throw_ddeg[0] == r->goals.throw_ddeg[0]
           && g.throw_ddeg[1] == r->goals.throw_ddeg[1]
           && g.reserve_pct == r->goals.reserve_pct
           && g.tol_ddeg == r->goals.tol_ddeg;
}

unsigned plane_batch_catch_up(plane_t *p, const plane_batch_data_t *d)
{
    unsigned n = 0u;
    if (p == NULL || d == NULL || d->run != p->run || d->number != p->batch) {
        return 0u;
    }
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t k = plane_list(p, keys);
    for (size_t i = 0u; i < k; ++i) {
        const plane_row_t *r = &d->row[keys[i]];
        const plane_pos_t *pos = &p->pos[keys[i]];
        if (pos->servo[0] == '\0' || strcmp(r->servo, pos->servo) != 0
            || (pos->state == (uint8_t)PLANE_OPEN)
                   == (r->state == (uint8_t)PLANE_OPEN)) {
            continue;
        }
        if (r->state == (uint8_t)PLANE_OPEN) {
            if (p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
                && pos->state == (uint8_t)PLANE_PASSED) {
                (void)plane_set_learned(p, keys[i], NULL);
            }
            n += (plane_set_result(p, keys[i], PLANE_OPEN, NULL) == PLANE_OK)
                     ? 1u : 0u;
            continue;
        }
        const bool ended = r->state != (uint8_t)PLANE_SKIPPED;
        if (ended && p->run == (uint8_t)PLANE_RUN_RUDDER_AUTO
            && !plane_batch_goals_stand(p, keys[i], r)) {
            continue;               /* new goals opened it since */
        }
        n += (plane_set_result(p, keys[i], (plane_state_t)r->state,
                               ended ? r->run : NULL) == PLANE_OK)
                 ? 1u : 0u;
    }
    return n;
}

void plane_batch_plug_at(plane_batch_data_t *d, const plane_t *p,
                         plane_key_t key, unsigned port)
{
    if (d == NULL || p == NULL || key >= PLANE_KEYS || port == 0u
        || port > PLANE_NODE_PORTS) {
        return;
    }
    const uint16_t bit = (uint16_t)(1u << (port - 1u));
    const unsigned own = p->pos[key].port;
    d->row[key].port = (uint8_t)port;
    d->check = (uint16_t)((own == port) ? d->check & ~(unsigned)bit
                                        : d->check | bit);
    if (own != PLANE_PORT_NONE && own != port) {
        d->check = (uint16_t)(d->check | (1u << (own - 1u)));
    }
}

bool plane_batch_plug_opens(plane_batch_data_t *d, const plane_t *p,
                            plane_key_t key, unsigned port)
{
    if (d == NULL || p == NULL || key >= PLANE_KEYS || port == 0u
        || port > PLANE_NODE_PORTS) {
        return false;
    }
    const uint16_t was = d->check;
    const unsigned own = p->pos[key].port;
    d->check = (uint16_t)(was | (1u << (port - 1u))
                          | (own != PLANE_PORT_NONE ? 1u << (own - 1u) : 0u));
    return d->check != was;
}

void plane_batch_as_drawn(plane_batch_data_t *d, const plane_t *p,
                          uint16_t ports)
{
    if (d == NULL || p == NULL) {
        return;
    }
    d->check = (uint16_t)(d->check & ~(unsigned)ports);
    for (unsigned k = 0u; k < PLANE_KEYS; ++k) {
        plane_row_t *r = &d->row[k];
        if (r->port != 0u && (ports & (1u << (r->port - 1u))) != 0u) {
            r->port = strcmp(r->servo, p->pos[k].servo) == 0
                          ? p->pos[k].port : 0u;
        }
    }
}

uint16_t plane_batch_replugged(const plane_t *p, const plane_batch_data_t *d)
{
    uint16_t at = (d != NULL) ? d->check : 0u;
    plane_key_t keys[PLANE_SHOWN_MAX];
    const size_t n = (p != NULL && d != NULL) ? plane_list(p, keys) : 0u;
    for (size_t i = 0u; i < n; ++i) {
        /* Its port had another servo than the plane has now.  Where the
         * plane's own ones were plugged in, `check` holds. */
        const plane_row_t *r = &d->row[keys[i]];
        if (r->port != 0u && strcmp(r->servo, p->pos[keys[i]].servo) != 0) {
            at = (uint16_t)(at | (1u << (r->port - 1u)));
        }
    }
    return at;
}
