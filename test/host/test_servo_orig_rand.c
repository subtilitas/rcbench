/**
 * @file
 * @brief The records of what servos held before a failed run (servo_orig.c),
 *         under runs, RESTOREs, typed values, DISMISS and restarts drawn at
 *         random, beside a model that knows which servo is which and what each
 *         one held.
 *
 * The rules it holds, without an exception:
 *
 * - A record has what the servo held before a failed run, unless it still
 *   held what the last failed run left: that run joins the record.
 * - The panel offers a record by itself where the number or the label is its
 *   own and the servo holds what the record's run sent or last saw, the newest
 *   such, and no other.  Labels sit on the wrong servo at times.
 * - The list has every record, with the values its servo held.
 * - A record goes by its RESTORE, a PASS of its number or of its label with
 *   the values, DISMISS, or as the oldest of 8, and by nothing else.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"
#include "servo_limrun.h"
#include "servo_orig.h"

#define SERVOS 3u
#define F      SERVO_ORIG_FIELDS
#define WORK   60       /**< what a bench does            */
#define ROUNDS 8000     /**< benches                      */

/** @brief A servo of the model. */
typedef struct {
    servo_orig_who_t who;     /**< what it tells, its label as set now       */
    uint16_t now[F];          /**< what it holds                             */
} model_t;

/** @brief A record that has to be there. */
typedef struct {
    unsigned servo;           /**< whose                                     */
    uint32_t no;              /**< its number in the list                    */
    uint16_t value[F];        /**< what the servo held                       */
    char     unit[8];         /**< told as it was opened                     */
    char     id[24];          /**< its label then, or a later run's          */
    uint16_t old[F];          /**< what it held before the last write        */
    uint16_t sent[F];         /**< and what that one sent; both the same once
                                   it was read back                          */
} truth_t;

static servo_orig_list_t l;
static model_t  g_s[SERVOS];
static truth_t  g_t[SERVO_ORIG_MAX + 1u];
static unsigned g_open;
static uint32_t g_rng;
static struct {
    unsigned long runs, own, wrong, list, first, above, pushed, cut;
} g_n;
static const int8_t k_none[2] = { -1, -1 };

/** @brief A number below @p n. */
static unsigned rnd(unsigned n)
{
    g_rng ^= g_rng << 13u;
    g_rng ^= g_rng >> 17u;
    g_rng ^= g_rng << 5u;
    return (g_rng >> 3u) % n;
}

/** @brief Values from a few, so that servos hold the same ones often. */
static void some_values(const servo_orig_who_t *w, uint16_t v[F])
{
    static const uint16_t k_end[6] = { 150u, 140u, 120u, 93u, 87u, 86u };
    static const uint16_t k_lo[3] = { 1125u, 1250u, 1379u };
    static const uint16_t k_up[3] = { 2625u, 2500u, 2369u };
    const unsigned p = rnd(3u);
    const bool kst = w->family == (uint8_t)SERVO_LIMRUN_FAM_KST;
    v[0] = k_end[rnd(6u)];
    v[1] = k_end[rnd(6u)];
    v[2] = kst ? k_lo[p] : 0u;
    v[3] = kst ? k_up[p] : 0u;
}

/** @brief The servo as a session reads it. */
static servo_orig_read_t read_of(unsigned s)
{
    servo_orig_read_t r;
    memset(&r, 0, sizeof(r));
    r.who = g_s[s].who;
    memcpy(r.now, g_s[s].now, sizeof(r.now));
    return r;
}

/** @brief A record of the model goes. */
static void forget(unsigned i)
{
    for (; i + 1u < g_open; ++i) {
        g_t[i] = g_t[i + 1u];
    }
    --g_open;
}

/** @brief The number names the model's record @p i as that of servo @p s. */
static bool number(unsigned i, unsigned s)
{
    return g_s[s].who.unit[0] != '\0'
           && strcmp(g_s[s].who.unit, g_t[i].unit) == 0;
}

/** @brief A register holds the old value or the new one. */
static bool one_of(unsigned now, unsigned old, unsigned sent)
{
    return now == old || now == sent;
}

/** @brief Servo @p s holds what the model's record @p i left or sent: end by
 *         end, a Hitec one also beside the value sent, and KST's pulses by
 *         their three registers. */
static bool left_in(unsigned i, unsigned s)
{
    const uint16_t *n = g_s[s].now, *a = g_t[i].old, *b = g_t[i].sent;
    const bool kst = g_s[s].who.family == (uint8_t)SERVO_LIMRUN_FAM_KST;
    for (unsigned g = 0u; g < 2u; ++g) {
        const bool near = !kst && a[g] != b[g]
                          && (n[g] == b[g] + 1u || n[g] + 1u == b[g]);
        if (!one_of(n[g], a[g], b[g]) && !near) {
            return false;
        }
    }
    const unsigned top = (n[2] >> 8u) * 256u + (n[3] >> 8u);
    return one_of(n[2] & 0xFFu, a[2] & 0xFFu, b[2] & 0xFFu)
           && one_of(n[3] & 0xFFu, a[3] & 0xFFu, b[3] & 0xFFu)
           && one_of(top, (a[2] >> 8u) * 256u + (a[3] >> 8u),
                     (b[2] >> 8u) * 256u + (b[3] >> 8u));
}

/** @brief The model's record @p i is servo @p s's by its number, or by its
 *         label, and the servo holds what it left. */
static bool known_by(unsigned i, unsigned s)
{
    const servo_orig_who_t *w = &g_s[s].who;
    if (w->unit[0] != '\0' && !number(i, s)) {
        return false;               /* the label of another number's servo */
    }
    return (number(i, s) || (w->id[0] != '\0' && strcmp(w->id, g_t[i].id) == 0))
           && left_in(i, s);
}

/** @brief The model's newest record that servo @p s is known by.
 *  @return its place; g_open for none */
static unsigned known(unsigned s)
{
    for (unsigned i = g_open; i > 0u; --i) {
        if (known_by(i - 1u, s)) {
            return i - 1u;
        }
    }
    return g_open;
}

/** @brief The two rules, for a read of servo @p s. */
static void judge(unsigned s)
{
    const servo_orig_read_t r = read_of(s);
    const servo_orig_t *o = servo_orig_of(&l, &r);
    const unsigned k = known(s);
    if (l.n != g_open) {
        T_FAIL("%u records, not %u", l.n, g_open);
        return;
    }
    if ((o != NULL) != (k < g_open)) {
        T_FAIL("servo %u: a record %s", s, o != NULL ? "too many" : "is gone");
        return;
    }
    if (o != NULL) {
        ++g_n.own;
        g_n.wrong += g_t[k].servo != s ? 1u : 0u;
        if (o->no != g_t[k].no
            || memcmp(o->value, g_t[k].value, sizeof(o->value)) != 0) {
            T_FAIL("servo %u is offered %u/%u of servo %u", s, o->value[0],
                   o->value[1], g_t[k].servo);
        }
    }
    uint8_t at[SERVO_ORIG_MAX];
    const unsigned n = servo_orig_order(&l, &r, at);
    unsigned place[SERVO_ORIG_MAX + 1u] = { 0 };
    for (unsigned i = 0u; i < g_open; ++i) {
        /* Every record of the model stands in the list, once, with the
         * values its servo held. */
        unsigned seen = 0u;
        for (unsigned j = 0u; j < n; ++j) {
            if (l.rec[at[j]].no == g_t[i].no) {
                ++seen;
                place[i] = j;
                if (memcmp(l.rec[at[j]].value, g_t[i].value,
                           sizeof(g_t[i].value)) != 0) {
                    T_FAIL("record %u changed", (unsigned)g_t[i].no);
                }
            }
        }
        const bool differ = r.who.unit[0] != '\0' && g_t[i].unit[0] != '\0'
                            && strcmp(r.who.unit, g_t[i].unit) != 0;
        if (seen != (differ ? 0u : 1u)) {
            T_FAIL("servo %u: the record of %u/%u stands %u times", s,
                   g_t[i].value[0], g_t[i].value[1], seen);
            return;
        }
        if (g_t[i].servo == s) {
            ++g_n.list;
            g_n.first += place[i] == 0u ? 1u : 0u;
        }
    }
    for (unsigned j = 0u; j < n; ++j) {
        const int after = servo_orig_after(&l, at[j]);
        for (unsigned i = j; after >= 0 && i < n; ++i) {
            if (at[i] == (unsigned)after) {
                T_FAIL("the later run stands above the first");
            }
        }
        g_n.above += after >= 0 ? 1u : 0u;
    }
}

/** @brief The registers a write to @p to reaches before it is cut. */
static void cut(unsigned s, const uint16_t to[F])
{
    uint16_t *now = g_s[s].now;
    const unsigned in = rnd(32u);
    now[0] = (in & 1u) != 0u ? to[0] : now[0];
    now[1] = (in & 2u) != 0u ? to[1] : now[1];
    for (unsigned f = 2u; f < F; ++f) {
        const uint16_t lo = (in & (f == 2u ? 4u : 8u)) != 0u ? to[f] : now[f];
        const uint16_t up = (in & 16u) != 0u ? to[f] : now[f];
        now[f] = (uint16_t)((lo & 0xFFu) | (up & 0xF00u));
    }
}

static void restart(void)
{
    uint8_t buf[SERVO_ORIG_BYTES];
    const size_t n = servo_orig_put(&l, buf);
    memset(&l, 0, sizeof(l));
    (void)servo_orig_get(&l, buf, n);   /* a list never changed has count 0 */
}

/** @brief The write under way is read back: @p now.  Where nothing changed,
 *         whether it reached the servo stays open. */
static void read_back(unsigned at, const uint16_t now[F])
{
    servo_orig_landed(&l, now);
    if (memcmp(g_t[at].old, now, sizeof(g_t[at].old)) != 0) {
        memcpy(g_t[at].old, now, sizeof(g_t[at].old));
        memcpy(g_t[at].sent, now, sizeof(g_t[at].sent));
    }
}

/** @brief A run on @p s, one to four writes: ends as PASS, as FAIL, cut, by a
 *         restart, or with nothing sent. */
static void run(unsigned s)
{
    model_t *m = &g_s[s];
    const unsigned writes = 1u + rnd(4u);
    truth_t new = { .servo = s };
    unsigned at = known(s);
    bool sent = false, pushed = false;
    uint32_t closes[SERVO_ORIG_MAX];
    unsigned closing = 0u;
    truth_t oldest = { .servo = 0u };
    ++g_n.runs;
    memcpy(new.value, m->now, sizeof(new.value));
    memcpy(new.unit, m->who.unit, sizeof(new.unit));
    memcpy(new.id, m->who.id, sizeof(new.id));
    for (unsigned i = 0u; i < g_open; ++i) {
        if (number(i, s) || known_by(i, s)) {
            closes[closing++] = g_t[i].no;
        }
    }
    for (unsigned w = 0u; w < writes; ++w) {
        const servo_orig_read_t r = read_of(s);
        uint16_t to[F], v[F];
        memcpy(to, r.now, sizeof(to));
        some_values(&m->who, v);
        const unsigned f = rnd(2u) * 2u;    /* the ends or the pulses */
        to[f] = v[f];
        to[f + 1u] = v[f + 1u];
        const bool none = !sent && rnd(8u) == 0u;
        servo_orig_write(&l, &r, to, 0u);
        if (none) {
            servo_orig_end(&l, false, false, k_none);
            return;
        }
        if (!sent && at >= g_open) {
            /* Opened: the oldest of 8 gives its place. */
            if (g_open == SERVO_ORIG_MAX) {
                pushed = true;
                oldest = g_t[0];
                forget(0u);
                ++g_n.pushed;
            }
            at = g_open++;
            g_t[at] = new;
            g_t[at].no = l.rec[l.n - 1u].no;
        } else if (!sent && g_t[at].id[0] == '\0') {
            memcpy(g_t[at].id, m->who.id, sizeof(g_t[at].id));
        }
        sent = true;
        memcpy(g_t[at].old, m->now, sizeof(g_t[at].old));
        memcpy(g_t[at].sent, to, sizeof(g_t[at].sent));
        const unsigned how = rnd(8u);
        if (how == 0u) {                    /* cut, seen or not */
            cut(s, to);
            ++g_n.cut;
            if (rnd(2u) != 0u) {
                read_back(at, m->now);
            }
            servo_orig_end(&l, false, true, k_none);
            return;
        }
        memcpy(m->now, to, sizeof(to));
        if (how == 1u) {
            restart();                      /* in the middle of the run */
            return;
        }
        read_back(at, m->now);
    }
    const bool pass = rnd(3u) == 0u;
    if (pass) {
        forget(at);
        if (pushed) {                       /* it needed no place */
            memmove(&g_t[1], &g_t[0], sizeof(g_t[0]) * g_open);
            g_t[0] = oldest;
            ++g_open;
            --g_n.pushed;
        }
        for (unsigned c = 0u; c < closing; ++c) {
            for (unsigned i = 0u; i < g_open; ++i) {
                if (g_t[i].no == closes[c]) {
                    forget(i);
                    break;
                }
            }
        }
    }
    servo_orig_end(&l, pass, !pass, k_none);
}

/** @brief A person picks a record from the list, or takes one off it. */
static void pick(unsigned s)
{
    uint8_t at[SERVO_ORIG_MAX];
    const servo_orig_read_t r = read_of(s);
    const unsigned n = servo_orig_order(&l, &r, at);
    if (n == 0u) {
        return;
    }
    const servo_orig_t *o = &l.rec[at[rnd(n)]];
    const uint32_t no = o->no;
    unsigned i = 0u;
    while (i < g_open && g_t[i].no != no) {
        ++i;
    }
    if (rnd(4u) == 0u) {
        servo_orig_drop(&l, no);
        forget(i);
    } else if (rnd(4u) == 0u) {
        cut(s, o->value);                   /* it stays */
    } else {
        memcpy(g_s[s].now, o->value, sizeof(g_s[s].now));
        servo_orig_restored(&l, no);
        forget(i);
    }
}

/** @brief A bench: labels on none, some or all, set now or later. */
static void bench(void)
{
    static const char *const k_id[SERVOS] = { "SRV-1", "SRV-2", "SRV-3" };
    const uint8_t fam = rnd(3u) == 0u ? (uint8_t)SERVO_LIMRUN_FAM_HITEC_C
                                      : (uint8_t)SERVO_LIMRUN_FAM_KST;
    const bool unit = fam == (uint8_t)SERVO_LIMRUN_FAM_HITEC_C
                      && rnd(2u) != 0u;
    const unsigned labels = rnd(3u);
    memset(&l, 0, sizeof(l));
    memset(g_s, 0, sizeof(g_s));
    g_open = 0u;
    for (unsigned s = 0u; s < SERVOS; ++s) {
        g_s[s].who.family = fam;
        if (unit) {
            (void)snprintf(g_s[s].who.unit, sizeof(g_s[s].who.unit), "%u",
                           7u + s);
        }
        if (labels == 2u) {
            (void)snprintf(g_s[s].who.id, sizeof(g_s[s].who.id), "%s",
                           k_id[s]);
        }
        some_values(&g_s[s].who, g_s[s].now);
    }
    for (int w = 0; w < WORK && t_case_failed == 0; ++w) {
        const unsigned s = rnd(SERVOS), what = rnd(12u);
        if (what < 6u) {
            run(s);
        } else if (what < 9u) {
            pick(s);
        } else if (what == 9u) {
            some_values(&g_s[s].who, g_s[s].now);   /* typed, or elsewhere */
        } else if (what == 10u) {
            restart();
        } else if (labels == 1u) {
            /* A label set later, not set for a while, or left on the wrong
             * servo. */
            const unsigned who = rnd(2u) != 0u ? s : rnd(SERVOS);
            (void)snprintf(g_s[s].who.id, sizeof(g_s[s].who.id), "%s",
                           rnd(3u) == 0u ? "" : k_id[who]);
        }
        for (unsigned k = 0u; k < SERVOS; ++k) {
            judge(k);
        }
    }
}

TEST_CASE(a_known_servo_gets_its_own_and_the_list_has_every_record)
{
    const char *seed_text = getenv("SERVO_ORIG_SEED");
    g_rng = seed_text != NULL ? (uint32_t)strtoul(seed_text, NULL, 0)
                              : 0x5EED1234u;
    for (int n = 0; n < ROUNDS && t_case_failed == 0; ++n) {
        const uint32_t seed = g_rng;
        bench();
        if (t_case_failed != 0) {
            printf("      bench %d, seed 0x%08lX\n", n, (unsigned long)seed);
        }
    }
    printf("      %lu runs, %lu cut, %lu records gone as the oldest of 8\n"
           "      %lu offers by number or label, each fits; %lu with the label "
           "of another servo that holds the same\n"
           "      %lu looks for a servo's record in the list, each there, %lu "
           "on top; %lu after another\n",
           g_n.runs, g_n.cut, g_n.pushed, g_n.own, g_n.wrong, g_n.list, g_n.first,
           g_n.above);
    CHECK(g_n.own > 100000u && g_n.list > 100000u);
    CHECK(g_n.wrong > 200u);
    CHECK(g_n.pushed > 1000u && g_n.above > 1000u && g_n.cut > 1000u);
}

int main(void)
{
    RUN(a_known_servo_gets_its_own_and_the_list_has_every_record);
    return test_summary("servo_orig_rand");
}
