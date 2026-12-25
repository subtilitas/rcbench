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
#define LAYOUT 4u
/** @brief The one before it: four fields, no NEUTRAL. */
#define LAYOUT_OLD 3u
/** @brief Bytes before the first record, and of a record. */
#define HEAD_BYTES 12u
#define REC_BYTES  120u /**< of a record */
#define REC_BYTES_OLD 112u /**< of one of LAYOUT_OLD */
#define DONE_BYTES 30u  /**< of a closed one */
#define DONE_BYTES_OLD 28u /**< of one of LAYOUT_OLD */

/** @brief The first bytes. */
static const uint8_t k_magic[4] = { 'S', 'O', 'R', 'G' };

/* ----------------------------------------------------- which servo it is */

/** @brief Two texts, both there and the same.
 *  @param a the one  @param b the other  @return true then */
static bool both(const char *a, const char *b)
{
    return a[0] != '\0' && strcmp(a, b) == 0;
}

/** @brief Two texts, both there and not the same.
 *  @param a the one  @param b the other  @return true then */
static bool differ(const char *a, const char *b)
{
    return a[0] != '\0' && b[0] != '\0' && strcmp(a, b) != 0;
}

/** @brief One model, and no two serial numbers.
 *  @param a the one  @param b the other  @return true then */
static bool alike(const servo_orig_who_t *a, const servo_orig_who_t *b)
{
    return a->family == b->family && strcmp(a->model, b->model) == 0
           && !differ(a->unit, b->unit);
}

bool servo_orig_own(const servo_orig_t *o, const servo_orig_who_t *w)
{
    if (!alike(&o->who, w)) {
        return false;
    }
    return both(o->who.unit, w->unit) || both(o->who.id, w->id);
}

bool servo_orig_sure(const servo_orig_t *o, const servo_orig_read_t *r)
{
    return servo_orig_own(o, &r->who)
           && (both(o->who.unit, r->who.unit) || servo_orig_fits(o, r));
}

const servo_orig_t *servo_orig_by_no(const servo_orig_list_t *l, uint32_t no)
{
    for (unsigned i = 0u; no != 0u && i < l->n; ++i) {
        if (l->rec[i].no == no) {
            return &l->rec[i];
        }
    }
    return NULL;
}

/** @brief Whether one register holds the old or the new value.
 *  @param now what it holds  @param a the old  @param b the new
 *  @return true then */
static bool either(unsigned now, unsigned a, unsigned b)
{
    return now == a || now == b;
}

/** @brief KST's register 09: the upper four bits of PULSE LOWER and UPPER.
 *  @param v the four fields  @return it */
static unsigned shared_reg(const uint16_t v[SERVO_ORIG_FIELDS])
{
    return ((unsigned)v[SERVO_ORIG_F_LOWER] >> 8u)
           | (((unsigned)v[SERVO_ORIG_F_UPPER] >> 8u) << 8u);
}

/** @brief Whether NEUTRAL, in KST's registers 0B and 0A, is the old or the
 *         new in each.  One that no run of the record wrote says nothing: a
 *         person can have set it since.
 *  @param o the record  @param now what the servo holds; 0 not known
 *  @return true then */
static bool neutral_fits(const servo_orig_t *o, unsigned now)
{
    const unsigned a = o->left[SERVO_ORIG_F_NEUTRAL];
    const unsigned b = o->sent[SERVO_ORIG_F_NEUTRAL];
    return now == 0u || o->value[SERVO_ORIG_F_NEUTRAL] == 0u
           || (either(now & 0xFFu, a & 0xFFu, b & 0xFFu)
               && either(now >> 8u, a >> 8u, b >> 8u));
}

/** @brief One value beside another.
 *  @param a the one  @param b the other  @return true then */
static bool beside(uint16_t a, uint16_t b)
{
    return (a > b ? a - b : b - a) == 1u;
}

bool servo_orig_fits(const servo_orig_t *o, const servo_orig_read_t *r)
{
    const uint16_t *now = r->now, *a = o->left, *b = o->sent;
    if (!alike(&o->who, &r->who)
        || (differ(o->who.id, r->who.id) && !both(o->who.unit, r->who.unit))
        || o->who.mid != r->who.mid || o->who.cw != r->who.cw) {
        return false;
    }
    for (unsigned g = 0u; g < 2u; ++g) {
        if (!either(now[g], a[g], b[g])
            && !(o->who.family != (uint8_t)SERVO_LIMRUN_FAM_KST
                 && a[g] != b[g] && beside(now[g], b[g]))) {
            return false;
        }
    }
    return either(now[SERVO_ORIG_F_LOWER] & 0xFFu,
                  a[SERVO_ORIG_F_LOWER] & 0xFFu, b[SERVO_ORIG_F_LOWER] & 0xFFu)
           && either(now[SERVO_ORIG_F_UPPER] & 0xFFu,
                     a[SERVO_ORIG_F_UPPER] & 0xFFu,
                     b[SERVO_ORIG_F_UPPER] & 0xFFu)
           && either(shared_reg(now), shared_reg(a), shared_reg(b))
           && neutral_fits(o, now[SERVO_ORIG_F_NEUTRAL]);
}

const servo_orig_t *servo_orig_of(const servo_orig_list_t *l,
                                  const servo_orig_read_t *r)
{
    for (unsigned i = l->n; i > 0u; --i) {
        const servo_orig_t *o = &l->rec[i - 1u];
        if (servo_orig_own(o, &r->who) && servo_orig_fits(o, r)) {
            return o;
        }
    }
    return NULL;
}

/* --------------------------------------------------------------- the list */

int servo_orig_after(const servo_orig_list_t *l, unsigned i)
{
    servo_orig_read_t r;
    int one = -1;
    if (i >= l->n) {
        return -1;
    }
    r.who = l->rec[i].who;
    memcpy(r.now, l->rec[i].value, sizeof(r.now));
    for (unsigned k = 0u; k < i; ++k) {
        if (l->rec[k].last < l->rec[i].no && servo_orig_fits(&l->rec[k], &r)) {
            if (one >= 0) {
                return -1;
            }
            one = (int)k;
        }
    }
    return one;
}

/** @brief The first record of the row that one is in.
 *  @param l the records  @param i the one  @return its place */
static unsigned root_of(const servo_orig_list_t *l, unsigned i)
{
    for (int k = servo_orig_after(l, i); k >= 0; k = servo_orig_after(l, i)) {
        i = (unsigned)k;            /* always an older one */
    }
    return i;
}

/** @brief The one record that fits a servo.
 *  @param l the records  @param r the servo
 *  @return its place; SERVO_ORIG_MAX for none and for several */
static unsigned only_fit(const servo_orig_list_t *l,
                         const servo_orig_read_t *r)
{
    unsigned fit = SERVO_ORIG_MAX, n = 0u;
    for (unsigned i = 0u; i < l->n; ++i) {
        if (servo_orig_fits(&l->rec[i], r)) {
            fit = i;
            ++n;
        }
    }
    return n == 1u ? fit : SERVO_ORIG_MAX;
}

/** @brief The ranks of the list, one after another. */
enum {
    R_DIRECT = 0, /**< the one RESTORE offers by itself                    */
    R_OWN,        /**< of the servo's number or label                      */
    R_ONLY_FIT,   /**< the only one that fits                              */
    R_OTHER,      /**< the others                                          */
    R_LABEL,      /**< those of another label                              */
    R_COUNT       /**< how many ranks                                      */
};

/** @brief A record's rank in a servo's list: the one RESTORE offers by
 *         itself, the servo's own ones, the only one that fits, the others,
 *         and last those of another label.
 *  @param l the records  @param r the servo  @param i which record
 *  @param only only_fit()  @return it */
static unsigned rank_of(const servo_orig_list_t *l, const servo_orig_read_t *r,
                        unsigned i, unsigned only)
{
    const servo_orig_t *o = &l->rec[i];
    return o == servo_orig_of(l, r)           ? (unsigned)R_DIRECT
           : servo_orig_own(o, &r->who)       ? (unsigned)R_OWN
           : i == only                        ? (unsigned)R_ONLY_FIT
           : differ(o->who.id, r->who.id)     ? (unsigned)R_LABEL
                                              : (unsigned)R_OTHER;
}

unsigned servo_orig_order(const servo_orig_list_t *l,
                          const servo_orig_read_t *r,
                          uint8_t at[SERVO_ORIG_MAX])
{
    unsigned n = 0u, set = 0u;
    const unsigned only = only_fit(l, r);
    for (unsigned k = 0u; k < (unsigned)R_COUNT * l->n; ++k) {
        /* Rank by rank, from the newest on. */
        const unsigned i = l->n - 1u - k % l->n;
        if (rank_of(l, r, i, only) != k / l->n) {
            continue;
        }
        const unsigned root = root_of(l, i);
        for (unsigned j = root; j < l->n && n < SERVO_ORIG_MAX; ++j) {
            if ((set & (1u << j)) == 0u && alike(&l->rec[j].who, &r->who)
                && root_of(l, j) == root) {
                set |= 1u << j;
                at[n++] = (uint8_t)j;
            }
        }
    }
    return n;
}

void servo_orig_wide(const servo_orig_list_t *l, const servo_orig_read_t *r,
                     uint16_t wide[2])
{
    wide[0] = wide[1] = 0u;
    for (unsigned i = 0u; i < l->n; ++i) {
        const servo_orig_t *o = &l->rec[i];
        if (!both(o->who.unit, r->who.unit) && !servo_orig_fits(o, r)) {
            continue;
        }
        /* DIRECTION changed since: the two ends have swapped. */
        const unsigned x = o->who.cw != r->who.cw ? 1u : 0u;
        for (unsigned g = 0u; g < 2u; ++g) {
            if (o->wide[g ^ x] > wide[g]) {
                wide[g] = o->wide[g ^ x];
            }
        }
    }
}

/* ---------------------------------------------------------------- the end */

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

/** @brief A record goes, the ones after it move up.
 *  @param l the records  @param no its number
 *  @param back its values are back or its servo passed */
static void close_one(servo_orig_list_t *l, uint32_t no, bool back)
{
    unsigned k = 0u;
    while (k < l->n && k < SERVO_ORIG_MAX && l->rec[k].no != no) {
        ++k;
    }
    if (no == 0u || k >= l->n || k >= SERVO_ORIG_MAX) {
        return;
    }
    const servo_orig_t *o = &l->rec[k];
    if (back && o->who.id[0] != '\0') {
        if (l->done_n >= SERVO_ORIG_DONE) {
            forget(l, 0u);
        }
        servo_orig_done_t *d = &l->done[l->done_n++];
        memcpy(d->id, o->who.id, sizeof(d->id));
        memcpy(d->value, o->value, sizeof(d->value));
        d->neutral = 0u;    /* a PASS leaves the center as it is */
    }
    for (; k + 1u < l->n && k + 1u < SERVO_ORIG_MAX; ++k) {
        l->rec[k] = l->rec[k + 1u];
    }
    memset(&l->rec[k], 0, sizeof(l->rec[0]));
    --l->n;
    ++l->seq;
}

void servo_orig_restoring(servo_orig_list_t *l, uint32_t no,
                          const uint16_t now[SERVO_ORIG_FIELDS])
{
    const servo_orig_t *o = servo_orig_by_no(l, no);
    if (o != NULL) {
        servo_orig_t *to = &l->rec[o - l->rec];
        memcpy(to->left, now, sizeof(to->left));
        memcpy(to->sent, to->value, sizeof(to->sent));
        if (to->value[SERVO_ORIG_F_NEUTRAL] == 0u) {
            /* No run wrote it: the restore leaves it as it is. */
            to->sent[SERVO_ORIG_F_NEUTRAL] = now[SERVO_ORIG_F_NEUTRAL];
        }
        to->last = ++l->seq;
    }
}

void servo_orig_restored(servo_orig_list_t *l, uint32_t no)
{
    const servo_orig_t *o = servo_orig_by_no(l, no);
    if (o != NULL) {
        const uint16_t neutral = o->value[SERVO_ORIG_F_NEUTRAL];
        const bool told = o->who.id[0] != '\0';
        close_one(l, no, true);
        if (told) {
            l->done[l->done_n - 1u].neutral = neutral;
        }
    }
}

void servo_orig_drop(servo_orig_list_t *l, uint32_t no)
{
    close_one(l, no, false);
}

bool servo_orig_closed(const servo_orig_list_t *l, const char *id,
                       const uint16_t value[2])
{
    for (unsigned i = 0u; i < l->done_n; ++i) {
        if (both(l->done[i].id, id)
            && memcmp(l->done[i].value, value, sizeof(l->done[i].value))
                   == 0) {
            return true;
        }
    }
    return false;
}

uint16_t servo_orig_closed_center(const servo_orig_list_t *l, const char *id)
{
    for (unsigned i = l->done_n; i > 0u; --i) {
        if (both(l->done[i - 1u].id, id) && l->done[i - 1u].neutral != 0u) {
            return l->done[i - 1u].neutral;
        }
    }
    return 0u;
}

/* ---------------------------------------------------------------- the run */

/** @brief The record that the run under way writes.
 *  @param l the records  @return it; NULL before its first write */
static servo_orig_t *of_the_run(servo_orig_list_t *l)
{
    const servo_orig_t *o = servo_orig_by_no(l, l->run);
    return o != NULL ? &l->rec[o - l->rec] : NULL;
}

/** @brief A new record, the oldest gone where the list is full.
 *  @param l the records  @param r the servo  @param when the time
 *  @return it */
static servo_orig_t *open_one(servo_orig_list_t *l, const servo_orig_read_t *r,
                              uint32_t when)
{
    uint16_t wide[2];
    servo_orig_wide(l, r, wide);
    l->pushed = l->n >= SERVO_ORIG_MAX;
    if (l->pushed) {
        l->before = l->rec[0];
        close_one(l, l->rec[0].no, false);
    }
    for (unsigned k = l->done_n; k > 0u; --k) {
        if (both(l->done[k - 1u].id, r->who.id)) {
            forget(l, k - 1u);
        }
    }
    servo_orig_t *o = &l->rec[l->n++];
    memset(o, 0, sizeof(*o));
    o->who  = r->who;
    o->no   = ++l->seq;
    o->when = when;
    memcpy(o->value, r->now, sizeof(o->value));
    o->value[SERVO_ORIG_F_NEUTRAL] = 0u;    /* until a run writes it */
    for (unsigned g = 0u; g < 2u; ++g) {
        o->wide[g] = wide[g] > r->now[g] ? wide[g] : r->now[g];
        o->side[g] = -1;
    }
    return o;
}

void servo_orig_begin(servo_orig_list_t *l, const servo_orig_read_t *r)
{
    l->closes_n = 0u;
    l->begun = true;
    for (unsigned i = 0u; i < l->n; ++i) {
        const servo_orig_t *o = &l->rec[i];
        if (both(o->who.unit, r->who.unit)
            || (servo_orig_own(o, &r->who) && servo_orig_fits(o, r))) {
            l->closes[l->closes_n++] = o->no;
        }
    }
}

void servo_orig_write(servo_orig_list_t *l, const servo_orig_read_t *r,
                      const uint16_t want[SERVO_ORIG_FIELDS], uint32_t when)
{
    servo_orig_t *o = of_the_run(l);
    if (!l->begun) {
        servo_orig_begin(l, r);
    }
    if (o == NULL) {
        const servo_orig_t *own = servo_orig_of(l, r);
        l->opened = own == NULL;
        if (own == NULL) {
            o = open_one(l, r, when);
        } else {
            o = &l->rec[own - l->rec];
            l->before = *o;
            if (o->who.id[0] == '\0') {
                /* Told by its number; its label came since. */
                memcpy(o->who.id, r->who.id, sizeof(o->who.id));
            }
        }
        l->run = o->no;
    }
    if (o->value[SERVO_ORIG_F_NEUTRAL] == 0u
        && want[SERVO_ORIG_F_NEUTRAL] != r->now[SERVO_ORIG_F_NEUTRAL]) {
        /* The first write of NEUTRAL: the one to put back. */
        o->value[SERVO_ORIG_F_NEUTRAL] = r->now[SERVO_ORIG_F_NEUTRAL];
        for (unsigned k = 0u; k < l->done_n; ++k) {
            if (both(l->done[k].id, r->who.id)) {
                l->done[k].neutral = 0u;    /* not its center any more */
            }
        }
    }
    memcpy(o->left, r->now, sizeof(o->left));
    memcpy(o->sent, want, sizeof(o->sent));
    o->last = ++l->seq;
}

void servo_orig_landed(servo_orig_list_t *l,
                       const uint16_t now[SERVO_ORIG_FIELDS])
{
    servo_orig_t *o = of_the_run(l);
    if (o == NULL || memcmp(o->left, now, sizeof(o->left)) == 0) {
        /* As before the write: whether it reached the servo is open. */
        return;
    }
    memcpy(o->left, now, sizeof(o->left));
    memcpy(o->sent, now, sizeof(o->sent));
    o->last = ++l->seq;
}

void servo_orig_file(servo_orig_list_t *l, const char *name)
{
    servo_orig_t *o = of_the_run(l);
    if (o == NULL || !l->opened || o->file[0] != '\0' || name == NULL
        || name[0] == '\0') {
        return;
    }
    for (size_t k = 0u; k + 1u < sizeof(o->file) && name[k] != '\0'; ++k) {
        o->file[k] = name[k];
    }
    ++l->seq;
}

/** @brief The run's own record closed: the oldest that gave its place to it
 *         is back.  @param l the records */
static void take_back(servo_orig_list_t *l)
{
    if (!l->pushed || l->n >= SERVO_ORIG_MAX) {
        return;
    }
    memmove(&l->rec[1], &l->rec[0], sizeof(l->rec[0]) * l->n);
    l->rec[0] = l->before;
    ++l->n;
    ++l->seq;
}

/** @brief No run writes any more.  @param l the records */
static void run_over(servo_orig_list_t *l)
{
    l->run    = 0u;
    l->begun  = false;
    l->closes_n = 0u;
    l->opened = false;
    l->pushed = false;
}

/** @brief A PASS: the run's record, and those noted as it began, the one
 *         that gave its place to the run's among them.
 *  @param l the records */
static void passes(servo_orig_list_t *l)
{
    close_one(l, l->run, true);
    take_back(l);
    for (unsigned i = 0u; i < l->closes_n; ++i) {
        close_one(l, l->closes[i], true);
    }
}

void servo_orig_end(servo_orig_list_t *l, bool passed, bool open,
                    const int8_t side[2])
{
    servo_orig_t *o = of_the_run(l);
    if (passed) {
        passes(l);
    } else if (o != NULL && !open && l->opened) {
        close_one(l, o->no, false);
        take_back(l);
    } else if (o != NULL && !open) {
        *o = l->before;             /* the write was never sent */
        ++l->seq;
    } else if (o != NULL) {
        for (unsigned g = 0u; g < 2u; ++g) {
            if (side[g] >= 0) {
                o->side[g] = side[g];
            }
        }
        ++l->seq;
    }
    run_over(l);
}

void servo_orig_end_center(servo_orig_list_t *l, bool accepted, bool open)
{
    servo_orig_t *o = of_the_run(l);
    if (o != NULL && l->opened && (accepted || !open)) {
        close_one(l, o->no, false);
        take_back(l);
    } else if (o != NULL && !open) {
        *o = l->before;             /* the write was never sent */
        ++l->seq;
    } else if (o != NULL && accepted) {
        /* The new center is the servo's: the ends alone are still to be put
         * back, and RESTORE leaves NEUTRAL as it is. */
        o->value[SERVO_ORIG_F_NEUTRAL] = 0u;
        ++l->seq;
        if (memcmp(o->value, o->left,
                   SERVO_ORIG_F_NEUTRAL * sizeof(o->value[0])) == 0) {
            close_one(l, o->no, false); /* a FINE CENTER's: nothing is left */
        }
    }
    run_over(l);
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

/** @brief Bytes as they are.
 *  @param p receives them  @param from the bytes  @param n how many
 *  @return past them */
static uint8_t *put_text(uint8_t *p, const char *from, size_t n)
{
    memcpy(p, from, n);
    return p + n;
}

/** @brief A text back, its last byte 0.
 *  @param to receives it  @param p its first byte  @param n its bytes
 *  @return past them */
static const uint8_t *get_text(char *to, const uint8_t *p, size_t n)
{
    memcpy(to, p, n);
    to[n - 1u] = '\0';
    return p + n;
}

/** @brief The bytes of a record: 117 and three of 0. */
_Static_assert(1u + 1u + SERVO_IDENT_UNIT + SERVO_ORIG_ID + SERVO_IDENT_MODEL
                   + 2u + 12u + 6u * SERVO_ORIG_FIELDS + 4u + 2u
                   + SERVO_ORIG_FILE <= REC_BYTES, "a record fits its bytes");
_Static_assert(SERVO_ORIG_BYTES == HEAD_BYTES + REC_BYTES * SERVO_ORIG_MAX
                                       + DONE_BYTES * SERVO_ORIG_DONE + 4u,
               "the list fits its bytes");

/** @brief A record as bytes.
 *  @param p receives REC_BYTES  @param o the record */
static void put_one(uint8_t *p, const servo_orig_t *o)
{
    memset(p, 0, REC_BYTES);
    p = put(p, o->who.family, 1u);
    p = put(p, o->who.cw ? 1u : 0u, 1u);
    p = put_text(p, o->who.unit, sizeof(o->who.unit));
    p = put_text(p, o->who.id, sizeof(o->who.id));
    p = put_text(p, o->who.model, sizeof(o->who.model));
    p = put(p, o->who.mid, 2u);
    p = put(p, o->no, 4u);
    p = put(p, o->last, 4u);
    p = put(p, o->when, 4u);
    for (unsigned f = 0u; f < SERVO_ORIG_FIELDS; ++f) {
        p = put(p, o->value[f], 2u);
        p = put(p, o->left[f], 2u);
        p = put(p, o->sent[f], 2u);
    }
    p = put(p, o->wide[0], 2u);
    p = put(p, o->wide[1], 2u);
    p = put(p, (uint8_t)o->side[0], 1u);
    p = put(p, (uint8_t)o->side[1], 1u);
    (void)put_text(p, o->file, sizeof(o->file));
}

/** @brief A record from bytes.
 *  @param o receives it, zeroed  @param p its bytes
 *  @param fields how many fields its layout has */
static void get_one(servo_orig_t *o, const uint8_t *p, unsigned fields)
{
    o->who.family = p[0];
    o->who.cw     = p[1] != 0u;
    p = get_text(o->who.unit, p + 2u, sizeof(o->who.unit));
    p = get_text(o->who.id, p, sizeof(o->who.id));
    p = get_text(o->who.model, p, sizeof(o->who.model));
    o->who.mid = (uint16_t)get(p, 2u);
    o->no      = get(p + 2u, 4u);
    o->last    = get(p + 6u, 4u);
    o->when    = get(p + 10u, 4u);
    p += 14u;
    for (unsigned f = 0u; f < fields; ++f, p += 6u) {
        o->value[f] = (uint16_t)get(p, 2u);
        o->left[f]  = (uint16_t)get(p + 2u, 2u);
        o->sent[f]  = (uint16_t)get(p + 4u, 2u);
    }
    o->wide[0] = (uint16_t)get(p, 2u);
    o->wide[1] = (uint16_t)get(p + 2u, 2u);
    o->side[0] = (int8_t)p[4];
    o->side[1] = (int8_t)p[5];
    (void)get_text(o->file, p + 6u, sizeof(o->file));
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
    for (unsigned i = 0u; i < l->n; ++i, p += REC_BYTES) {
        put_one(p, &l->rec[i]);
    }
    for (unsigned i = 0u; i < l->done_n; ++i) {
        p = put_text(p, l->done[i].id, sizeof(l->done[i].id));
        p = put(p, l->done[i].value[0], 2u);
        p = put(p, l->done[i].value[1], 2u);
        p = put(p, l->done[i].neutral, 2u);
    }
    p = put(p, crc_of(buf, (size_t)(p - buf)), 4u);
    return (size_t)(p - buf);
}

bool servo_orig_same(const uint8_t *a, size_t an, const uint8_t *b, size_t bn)
{
    /* Without the count, the four bytes before the first record, and the
     * check sum. */
    return an == bn && an >= HEAD_BYTES + 4u
           && memcmp(a, b, HEAD_BYTES - 4u) == 0
           && memcmp(&a[HEAD_BYTES], &b[HEAD_BYTES], an - HEAD_BYTES - 4u)
                  == 0;
}

bool servo_orig_get(servo_orig_list_t *l, const uint8_t *buf, size_t n)
{
    if (buf == NULL || n < HEAD_BYTES + 4u
        || memcmp(buf, k_magic, sizeof(k_magic)) != 0
        || (buf[4] != LAYOUT && buf[4] != LAYOUT_OLD)
        || buf[5] > SERVO_ORIG_MAX || buf[6] > SERVO_ORIG_DONE) {
        return false;
    }
    const bool old = buf[4] == LAYOUT_OLD;
    const size_t rec = old ? REC_BYTES_OLD : REC_BYTES;
    const size_t body = HEAD_BYTES + rec * (size_t)buf[5]
                        + (old ? DONE_BYTES_OLD : DONE_BYTES) * (size_t)buf[6];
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
    for (unsigned i = 0u; i < l->n; ++i, p += rec) {
        get_one(&l->rec[i], p, SERVO_ORIG_FIELDS - (old ? 1u : 0u));
    }
    for (unsigned i = 0u; i < l->done_n; ++i, p += old ? 4u : 6u) {
        p = get_text(l->done[i].id, p, sizeof(l->done[i].id));
        l->done[i].value[0] = (uint16_t)get(p, 2u);
        l->done[i].value[1] = (uint16_t)get(p + 2u, 2u);
        l->done[i].neutral  = old ? 0u : (uint16_t)get(p + 4u, 2u);
    }
    return true;
}
