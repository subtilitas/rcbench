/**
 * @file
 * @brief See servo_orig.h.
 *
 * SPDX-License-Identifier: MIT
 */
#include "servo_orig.h"

#include <string.h>

#include "servo_limrun.h"

/** @brief The layout's number, in the fifth byte. */
#define LAYOUT 1u
/** @brief Bytes before the first record, and of a record. */
#define HEAD_BYTES 12u
#define REC_BYTES  112u /**< of a record */
#define DONE_BYTES 32u  /**< of a closed one */

/** @brief The first bytes. */
static const uint8_t k_magic[4] = { 'S', 'O', 'R', 'G' };

/* ------------------------------------------------------------ the fields */

/** @brief Whether a field holds what a failed run left or sent.
 *  @param o the record  @param f the field  @param now what it holds
 *  @return true then; false for the original */
static bool of_run(const servo_orig_t *o, unsigned f, uint16_t now)
{
    return now != o->value[f] && (now == o->left[f] || now == o->sent[f]);
}

/** @brief How many of the first fields hold a failed run's value.
 *  @param o the record  @param now what they hold  @param of how many: 2 are
 *         the ends, whose values are a servo's own; the pulses a run sets
 *         are the same for every servo
 *  @return the count */
static unsigned dirty(const servo_orig_t *o, const uint16_t *now, unsigned of)
{
    unsigned n = 0u;
    for (unsigned f = 0u; f < of; ++f) {
        n += of_run(o, f, now[f]) ? 1u : 0u;
    }
    return n;
}

/** @brief Whether a field holds a value the record does not know.
 *  @param o the record  @param now what the fields hold  @return true then */
static bool foreign(const servo_orig_t *o, const uint16_t *now)
{
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        if (now[f] != o->value[f] && !of_run(o, f, now[f])) {
            return true;
        }
    }
    return false;
}

/** @brief Whether the fields hold the originals.
 *  @param o the record  @param now what they hold  @return true then */
static bool whole(const servo_orig_t *o, const uint16_t *now)
{
    return memcmp(o->value, now, sizeof(o->value)) == 0;
}

/** @brief Whether the servo can be the record's: the maker, the number and
 *         the other registers.
 *  @param o the record  @param r the servo  @return true then */
static bool alike(const servo_orig_t *o, const servo_orig_read_t *r)
{
    return o->family == r->family
           && strncmp(o->unit, r->unit, sizeof(o->unit)) == 0
           && memcmp(o->rest, r->rest, sizeof(o->rest)) == 0;
}

/* ------------------------------------------------------------ the records */

/** @brief The first record of a set.  @param bits the set
 *  @return its index; SERVO_ORIG_MAX for none */
static unsigned first(uint8_t bits)
{
    unsigned i = 0u;
    while (i < SERVO_ORIG_MAX && (bits & (1u << i)) == 0u) {
        ++i;
    }
    return i;
}

/** @brief A closed one is forgotten.
 *  @param l the records  @param i which of them */
static void forget(servo_orig_list_t *l, unsigned i)
{
    for (unsigned k = i + 1u; k < l->done_n && k < SERVO_ORIG_DONE; ++k) {
        l->done[k - 1u] = l->done[k];
    }
    --l->done_n;
    memset(&l->done[l->done_n], 0, sizeof(l->done[0]));
}

/** @brief A record is about to go: whether its servo has nothing of a run
 *         left, for servo_orig_closed().
 *  @param l the records  @param i which
 *  @param whole_now false for one that gives way to another servo */
static void tell(servo_orig_list_t *l, unsigned i, bool whole_now)
{
    const servo_orig_t *o = &l->rec[i];
    if (!whole_now || !l->alone || o->id[0] == '\0') {
        return;
    }
    if (l->done_n >= SERVO_ORIG_DONE) {
        forget(l, 0u);
    }
    servo_orig_done_t *d = &l->done[l->done_n++];
    memcpy(d->id, o->id, sizeof(d->id));
    memcpy(d->first, o->first, sizeof(d->first));
    memcpy(d->value, o->value, sizeof(d->value));
}

/** @brief A record goes, the ones after it move up.
 *  @param l the records  @param i which
 *  @param whole_now nothing of a run is left in its servo */
static void close_one(servo_orig_list_t *l, unsigned i, bool whole_now)
{
    if (i >= l->n || l->n > SERVO_ORIG_MAX) {
        return;
    }
    tell(l, i, whole_now);
    const uint8_t below = (uint8_t)((1u << i) - 1u);
    for (unsigned k = i + 1u; k < l->n && k < SERVO_ORIG_MAX; ++k) {
        l->rec[k - 1u] = l->rec[k];
    }
    --l->n;
    memset(&l->rec[l->n], 0, sizeof(l->rec[0]));
    l->fits = (uint8_t)((l->fits & below) | ((l->fits >> 1u) & ~below));
    ++l->seq;
}

/** @brief The records a servo fits, those that know every value of it before
 *         those that do not; of several with the same originals the oldest.
 *  @param l the records  @param r the servo  @return them, bits */
static uint8_t fitting(servo_orig_list_t *l, const servo_orig_read_t *r)
{
    uint8_t known = 0u, set = 0u;
    for (unsigned i = 0u; i < l->n; ++i) {
        const servo_orig_t *o = &l->rec[i];
        const bool other = foreign(o, r->now);
        if (!alike(o, r)
            || (r->unit[0] == '\0'
                && dirty(o, r->now, other ? 2u : SERVO_ORIG_FIELDS) == 0u)) {
            continue;
        }
        if (other) {
            set |= (uint8_t)(1u << i);
        } else {
            known |= (uint8_t)(1u << i);
        }
    }
    set = known != 0u ? known : set;
    const unsigned a = first(set);
    l->alone = set == (uint8_t)(1u << a);
    if (a >= l->n) {
        return 0u;
    }
    for (unsigned i = a + 1u; i < l->n && i < SERVO_ORIG_MAX; ++i) {
        if ((set & (1u << i)) != 0u
            && !whole(&l->rec[i], l->rec[a].value)) {
            return set;
        }
    }
    return (uint8_t)(1u << a);
}

/** @brief A record of its own for a servo that may be another one: it is not
 *         known by a number, and holds values the record it fits does not
 *         know.  That one stays as it is.
 *  @param l the records  @param i the one it fits
 *  @return the copy's index */
static unsigned copy_of(servo_orig_list_t *l, unsigned i)
{
    const servo_orig_t o = l->rec[i];
    if (l->n == SERVO_ORIG_MAX) {
        close_one(l, i == 0u ? 1u : 0u, false);
    }
    l->rec[l->n] = o;
    l->rec[l->n].id[0] = '\0';      /* the label may be the other one's */
    l->fits = (uint8_t)(1u << l->n);
    ++l->seq;
    return l->n++;
}

/** @brief The servo of a record is read: what a person set, and whether
 *         anything of a run is left.
 *  @param l the records  @param i which  @param r the servo */
static void take(servo_orig_list_t *l, unsigned i, const servo_orig_read_t *r)
{
    servo_orig_t *o = &l->rec[i];
    bool changed = false;
    if (memcmp(o->rest, r->rest, sizeof(o->rest)) != 0) {
        if (o->family != SERVO_LIMRUN_FAM_KST) {
            /* A Hitec end counts from NEUTRAL, and DIRECTION swaps the two:
             * the originals say nothing of the servo as it is now. */
            l->fits = 0u;
            return;
        }
        memcpy(o->rest, r->rest, sizeof(o->rest));
        o->side[0] = -1;            /* REVERSION may be among them */
        o->side[1] = -1;
        changed = true;
    }
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        if (!of_run(o, f, r->now[f])) {
            changed = changed || o->value[f] != r->now[f]
                      || o->left[f] != r->now[f] || o->sent[f] != r->now[f];
            o->value[f] = r->now[f];
            o->left[f]  = r->now[f];
            o->sent[f]  = r->now[f];
        }
    }
    if (dirty(o, r->now, SERVO_ORIG_FIELDS) == 0u) {
        close_one(l, i, true);
    } else if (changed) {
        ++l->seq;
    }
}

void servo_orig_read(servo_orig_list_t *l, const servo_orig_read_t *r)
{
    const bool first_read = !l->seen;
    if (first_read) {
        l->seen = true;
        l->fits = fitting(l, r);
    }
    if (servo_orig_conflict(l, NULL, NULL)) {
        for (unsigned i = 0u; i < l->n; ++i) {
            if ((l->fits & (1u << i)) != 0u && whole(&l->rec[i], r->now)) {
                l->alone = true;    /* the person told which one it is */
                close_one(l, i, true);
                l->fits = 0u;
                return;
            }
        }
        return;
    }
    unsigned i = first(l->fits);
    if (i < l->n) {
        if (first_read && r->unit[0] == '\0' && foreign(&l->rec[i], r->now)) {
            i = copy_of(l, i);
        }
        take(l, i, r);
    }
}

void servo_orig_leave(servo_orig_list_t *l)
{
    l->seen = false;
    l->fits = 0u;
}

const servo_orig_t *servo_orig_of(const servo_orig_list_t *l)
{
    const unsigned i = first(l->fits);
    return i < l->n && !servo_orig_conflict(l, NULL, NULL) ? &l->rec[i] : NULL;
}

bool servo_orig_conflict(const servo_orig_list_t *l, const servo_orig_t **a,
                         const servo_orig_t **b)
{
    const unsigned i = first(l->fits);
    if (i >= l->n) {
        return false;
    }
    const unsigned k = first((uint8_t)(l->fits & ~(1u << i)));
    if (k >= l->n) {
        return false;
    }
    if (a != NULL) {
        *a = &l->rec[i];
    }
    if (b != NULL) {
        *b = &l->rec[k];
    }
    return true;
}

/* ---------------------------------------------------------------- the run */

/** @brief A text into a cleared field, cut at its end.
 *  @param to the field  @param n its bytes  @param from the text */
static void text(char *to, size_t n, const char *from)
{
    for (size_t k = 0u; k + 1u < n && from[k] != '\0'; ++k) {
        to[k] = from[k];
    }
}

bool servo_orig_write(servo_orig_list_t *l, const servo_orig_read_t *r,
                      const uint16_t want[SERVO_ORIG_FIELDS])
{
    if (servo_orig_conflict(l, NULL, NULL)) {
        return false;
    }
    if (first(l->fits) >= l->n) {
        if (l->n == SERVO_ORIG_MAX) {
            close_one(l, 0u, false);
        }
        servo_orig_t *o = &l->rec[l->n];
        memset(o, 0, sizeof(*o));
        o->family = r->family;
        memcpy(o->unit, r->unit, sizeof(o->unit));
        memcpy(o->rest, r->rest, sizeof(o->rest));
        memcpy(o->value, r->now, sizeof(o->value));
        memcpy(o->first, r->now, sizeof(o->first));
        o->side[0] = -1;
        o->side[1] = -1;
        l->fits = (uint8_t)(1u << l->n);
        ++l->n;
        l->opened = true;
        l->alone  = true;
    }
    servo_orig_t *o = &l->rec[first(l->fits)];
    memcpy(o->left, r->now, sizeof(o->left));
    memcpy(o->sent, want, sizeof(o->sent));
    l->seen = true;
    l->run  = true;
    ++l->seq;
    return true;
}

void servo_orig_label(servo_orig_list_t *l, const char *id)
{
    const unsigned i = first(l->fits);
    if (!l->run || !l->opened || i >= l->n || l->rec[i].id[0] != '\0'
        || id == NULL || id[0] == '\0') {
        return;
    }
    text(l->rec[i].id, sizeof(l->rec[i].id), id);
    for (unsigned k = l->done_n; k > 0u; --k) {
        if (strcmp(l->done[k - 1u].id, l->rec[i].id) == 0) {
            forget(l, k - 1u);
        }
    }
    ++l->seq;
}

bool servo_orig_closed(const servo_orig_list_t *l, const char *id,
                       const uint16_t value[2])
{
    for (unsigned i = 0u; i < l->done_n && id[0] != '\0'; ++i) {
        const servo_orig_done_t *d = &l->done[i];
        if (strcmp(d->id, id) == 0
            && (memcmp(d->first, value, sizeof(d->first)) == 0
                || memcmp(d->value, value, sizeof(d->value)) == 0)) {
            return true;
        }
    }
    return false;
}

void servo_orig_landed(servo_orig_list_t *l,
                       const uint16_t now[SERVO_ORIG_FIELDS])
{
    const unsigned i = first(l->fits);
    if (l->run && i < l->n
        && memcmp(l->rec[i].left, now, sizeof(l->rec[i].left)) != 0) {
        memcpy(l->rec[i].left, now, sizeof(l->rec[i].left));
        ++l->seq;
    }
}

void servo_orig_file(servo_orig_list_t *l, const char *name)
{
    const unsigned i = first(l->fits);
    if (!l->run || !l->opened || i >= l->n || l->rec[i].file[0] != '\0'
        || name == NULL || name[0] == '\0') {
        return;
    }
    text(l->rec[i].file, sizeof(l->rec[i].file), name);
    ++l->seq;
}

void servo_orig_end(servo_orig_list_t *l, bool passed, bool open,
                    const int8_t side[2])
{
    const unsigned i = first(l->fits);
    const bool conflict = servo_orig_conflict(l, NULL, NULL);
    if (i < l->n && !conflict) {
        if (passed || (l->opened && !open)) {
            close_one(l, i, true);
        } else if (l->run) {
            servo_orig_t *o = &l->rec[i];
            for (unsigned g = 0u; g < 2u; ++g) {
                if (side[g] >= 0) {
                    o->side[g] = side[g];
                }
            }
            if (!open) {            /* a write that was never sent */
                memcpy(o->sent, o->left, sizeof(o->sent));
            }
            ++l->seq;
        }
    }
    l->run    = false;
    l->opened = false;
    servo_orig_leave(l);
}

/* --------------------------------------------------------------- the bytes */

/** @brief A CRC-32 (reflected, 0xEDB88320) of bytes.
 *  @param p the bytes  @param n how many  @return it */
static uint32_t crc_of(const uint8_t *p, size_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0u; i < n; ++i) {
        c ^= p[i];
        for (unsigned b = 0u; b < 8u; ++b) {
            c = (c >> 1u) ^ ((c & 1u) != 0u ? 0xEDB88320u : 0u);
        }
    }
    return ~c;
}

/** @brief A number, the low byte first.
 *  @param p receives them  @param v the number  @param n its bytes
 *  @return past them */
static uint8_t *put(uint8_t *p, uint32_t v, unsigned n)
{
    for (unsigned i = 0u; i < n; ++i) {
        *p++ = (uint8_t)(v >> (8u * i));
    }
    return p;
}

/** @brief The number back.
 *  @param p its first byte  @param n its bytes  @return it */
static uint32_t get(const uint8_t *p, unsigned n)
{
    uint32_t v = 0u;
    for (unsigned i = 0u; i < n; ++i) {
        v |= (uint32_t)p[i] << (8u * i);
    }
    return v;
}

size_t servo_orig_put(const servo_orig_list_t *l,
                      uint8_t buf[SERVO_ORIG_BYTES])
{
    uint8_t *p = buf;
    memcpy(p, k_magic, sizeof(k_magic));
    p = put(p + sizeof(k_magic), LAYOUT, 1u);
    p = put(p, l->n, 1u);
    p = put(p, l->done_n, 1u);
    p = put(p, 0u, 1u);
    p = put(p, l->seq, 4u);
    for (unsigned i = 0u; i < l->n; ++i) {
        const servo_orig_t *o = &l->rec[i];
        p = put(p, o->family, 1u);
        p = put(p, 0u, 1u);
        memcpy(p, o->unit, sizeof(o->unit));
        p += sizeof(o->unit);
        memcpy(p, o->rest, sizeof(o->rest));
        p += sizeof(o->rest);
        for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
            p = put(p, o->value[f], 2u);
            p = put(p, o->left[f], 2u);
            p = put(p, o->sent[f], 2u);
        }
        p = put(p, (uint8_t)o->side[0], 1u);
        p = put(p, (uint8_t)o->side[1], 1u);
        memcpy(p, o->file, sizeof(o->file));
        p += sizeof(o->file);
        memcpy(p, o->id, sizeof(o->id));
        p += sizeof(o->id);
        p = put(p, o->first[0], 2u);
        p = put(p, o->first[1], 2u);
    }
    for (unsigned i = 0u; i < l->done_n; ++i) {
        const servo_orig_done_t *d = &l->done[i];
        memcpy(p, d->id, sizeof(d->id));
        p += sizeof(d->id);
        for (unsigned g = 0u; g < 2u; ++g) {
            p = put(p, d->first[g], 2u);
            p = put(p, d->value[g], 2u);
        }
    }
    p = put(p, crc_of(buf, (size_t)(p - buf)), 4u);
    return (size_t)(p - buf);
}

bool servo_orig_get(servo_orig_list_t *l, const uint8_t *buf, size_t n)
{
    if (buf == NULL || n < HEAD_BYTES + 4u
        || memcmp(buf, k_magic, sizeof(k_magic)) != 0 || buf[4] != LAYOUT
        || buf[5] > SERVO_ORIG_MAX || buf[6] > SERVO_ORIG_DONE) {
        return false;
    }
    const size_t body = HEAD_BYTES + REC_BYTES * (size_t)buf[5]
                        + DONE_BYTES * (size_t)buf[6];
    if (n < body + 4u || crc_of(buf, body) != get(&buf[body], 4u)) {
        return false;
    }
    const uint32_t seq = get(&buf[8], 4u);
    if (seq <= l->seq) {
        return false;
    }
    memset(l, 0, sizeof(*l));
    l->n   = buf[5];
    l->done_n = buf[6];
    l->seq = seq;
    const uint8_t *p = &buf[HEAD_BYTES];
    for (unsigned i = 0u; i < l->n; ++i, p += REC_BYTES) {
        servo_orig_t *o = &l->rec[i];
        const uint8_t *q = p + 2u;
        o->family = p[0];
        memcpy(o->unit, q, sizeof(o->unit));
        o->unit[sizeof(o->unit) - 1u] = '\0';
        q += sizeof(o->unit);
        memcpy(o->rest, q, sizeof(o->rest));
        q += sizeof(o->rest);
        for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f, q += 6u) {
            o->value[f] = (uint16_t)get(q, 2u);
            o->left[f]  = (uint16_t)get(q + 2u, 2u);
            o->sent[f]  = (uint16_t)get(q + 4u, 2u);
        }
        o->side[0] = (int8_t)q[0];
        o->side[1] = (int8_t)q[1];
        memcpy(o->file, q + 2u, sizeof(o->file));
        o->file[sizeof(o->file) - 1u] = '\0';
        q += 2u + sizeof(o->file);
        memcpy(o->id, q, sizeof(o->id));
        o->id[sizeof(o->id) - 1u] = '\0';
        q += sizeof(o->id);
        o->first[0] = (uint16_t)get(q, 2u);
        o->first[1] = (uint16_t)get(q + 2u, 2u);
    }
    for (unsigned i = 0u; i < l->done_n; ++i, p += DONE_BYTES) {
        servo_orig_done_t *d = &l->done[i];
        memcpy(d->id, p, sizeof(d->id));
        d->id[sizeof(d->id) - 1u] = '\0';
        const uint8_t *q = p + SERVO_ORIG_ID;
        for (unsigned g = 0u; g < 2u; ++g, q += 4u) {
            d->first[g] = (uint16_t)get(q, 2u);
            d->value[g] = (uint16_t)get(q + 2u, 2u);
        }
    }
    return true;
}
