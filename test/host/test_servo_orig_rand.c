/*
 * Random work on 3 servos of one model without a number, over
 * shared/servo/servo_orig.c, with a plain model of each beside it: runs that
 * pass, fail, are refused or are cut, RESTORE, values typed on the page or on
 * another programmer, and restarts of the panel.
 *
 * The failure this is about: a RESTORE that writes the values of one servo
 * into another one.  The rule held: what is offered to a servo are values it
 * held itself before its failed run, or nothing is offered.  A record can only
 * break it once two servos could not be told apart: at a session's first read
 * the other one held the four values that the record's own servo holds (same),
 * held since the record was opened (earlier), or can hold after a write nobody
 * saw end (open).  Each such meeting is counted, and what a record gives after
 * one is counted and not judged.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "greatest.h"

#include "servo_limrun.h"
#include "servo_orig.h"

#define SERVOS  3u    /**< servos on the bench                         */
#define ROUNDS  60000 /**< benches                                     */
#define WORK    40    /**< steps on each                               */
#define STATES  256u  /**< states of a servo remembered                */
#define F       SERVO_ORIG_FIELDS

/** @brief A servo as it is. */
typedef struct {
    uint16_t now[F];            /**< what it holds                          */
    uint16_t own[F];            /**< its own values: no failed run's        */
    uint16_t of_run[F];         /**< the bits a run set last, by register: a
                                     KST pulse has two, an end one          */
    bool     run;               /**< any of them: a failed run's            */
    bool     away;              /**< changed on another programmer since    */
    bool     met;               /**< its state went into another's record    */
    unsigned rec;               /**< the record opened for it last, 0 none  */
} model_t;

/** @brief What is known of a record, by the number in its file's name. */
typedef struct {
    unsigned who;               /**< its servo                              */
    uint16_t held[F][STATES];   /**< values of its servo's own since        */
    unsigned held_n[F];         /**< how many                               */
    uint16_t state[STATES][F];  /**< what its servo held since              */
    unsigned state_n;           /**< how many                               */
    bool     mixed;             /**< another servo could not be told apart  */
} truth_t;

static servo_orig_list_t l;
static model_t  g_s[SERVOS];
static truth_t  g_t[WORK + 2];
static unsigned g_opened;
static uint32_t g_rng;
static bool     g_hitec, g_label;
static struct {
    unsigned long reads, offers, to_other, same, earlier, open, after, wrong,
                  two, doubt, lost;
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

/** @brief Values a servo comes with or a person sets, a run's among them. */
static void some_values(uint16_t v[F])
{
    static const uint16_t k_end[6] = { 150u, 140u, 131u, 120u, 93u, 86u };
    static const uint16_t k_lo[4] = { 1125u, 1000u, 1250u, 1379u };
    static const uint16_t k_hi[4] = { 2625u, 2750u, 2500u, 2369u };
    memset(v, 0, sizeof(uint16_t) * F);
    v[0] = k_end[rnd(6u)];
    v[1] = k_end[rnd(6u)];
    if (!g_hitec) {
        const unsigned p = rnd(4u);
        v[2] = k_lo[p];
        v[3] = k_hi[p];
    }
}

/** @brief The servo as a session reads it. */
static servo_orig_read_t read_of(unsigned s)
{
    servo_orig_read_t r;
    memset(&r, 0, sizeof(r));
    r.family = g_hitec ? SERVO_LIMRUN_FAM_HITEC_D : SERVO_LIMRUN_FAM_KST;
    memcpy(r.now, g_s[s].now, sizeof(r.now));
    return r;
}

/** @brief The registers that a write changed are its maker's.
 *  @param s the servo  @param from what it held  @param run a run wrote */
static void wrote(unsigned s, const uint16_t from[F], bool run)
{
    model_t *m = &g_s[s];
    for (unsigned f = 0u; f < F; ++f) {
        const uint16_t part[2] = { f < 2u ? 0xFFFFu : 0xFFu,
                                   f < 2u ? 0u : 0xFF00u };
        for (unsigned k = 0u; k < 2u; ++k) {
            if (((from[f] ^ m->now[f]) & part[k]) != 0u) {
                m->of_run[f] = (uint16_t)(run ? m->of_run[f] | part[k]
                                              : m->of_run[f] & ~part[k]);
            }
        }
    }
}

/** @brief The servo's state and its own values into its records' truth.  A
 *         value without a register that a run set is its own. */
static void note(unsigned s)
{
    model_t *m = &g_s[s];
    m->run = false;
    for (unsigned f = 0u; f < F; ++f) {
        bool own = m->now[f] == m->own[f];
        const truth_t *t = &g_t[m->rec];
        for (unsigned i = 0u; m->rec != 0u && i < t->held_n[f]; ++i) {
            /* A run can write what the servo came with. */
            own = own || t->held[f][i] == m->now[f];
        }
        if (m->of_run[f] == 0u || own) {
            m->own[f] = m->now[f];
            m->of_run[f] = 0u;
        }
        m->run = m->run || m->of_run[f] != 0u;
    }
    m->met = m->met && m->run;
    m->away = m->away && m->run;
    for (unsigned k = 1u; k <= g_opened; ++k) {
        truth_t *t = &g_t[k];
        if (t->who != s) {
            continue;
        }
        if (t->state_n < STATES) {
            memcpy(t->state[t->state_n++], m->now, sizeof(m->now));
        }
        for (unsigned f = 0u; f < F && t->held_n[f] < STATES; ++f) {
            t->held[f][t->held_n[f]++] = m->own[f];
        }
    }
}

/** @brief The registers a write from the servo's values to @p to reaches
 *         before it is cut: each or none. */
static void cut(unsigned s, const uint16_t to[F])
{
    uint16_t *now = g_s[s].now;
    for (unsigned f = 0u; f < 2u; ++f) {
        if (now[f] != to[f] && rnd(2u) != 0u) {
            now[f] = to[f];
            if (g_hitec && rnd(3u) == 0u) {
                now[f] = (uint16_t)(now[f] + (rnd(2u) != 0u ? 1u : 0xFFFFu));
            }
        }
    }
    const unsigned in = g_hitec ? 0u : rnd(8u);
    for (unsigned f = 2u; f < F; ++f) {
        const uint16_t lo = (in & (f == 2u ? 1u : 2u)) != 0u ? to[f] : now[f];
        const uint16_t hi = (in & 4u) != 0u ? to[f] : now[f];
        now[f] = (uint16_t)((lo & 0xFFu) | (hi & 0xF00u));
    }
}

static void restart(void)
{
    uint8_t buf[SERVO_ORIG_BYTES];
    const size_t n = servo_orig_put(&l, buf);
    memset(&l, 0, sizeof(l));
    if (n == 0u) {
        T_FAIL("no bytes");
    }
    (void)servo_orig_get(&l, buf, n);   /* a list never changed has count 0 */
}

/** @brief The record's truth. */
static truth_t *truth_of(const servo_orig_t *o)
{
    unsigned n = 0u;
    if (sscanf(o->file, "R%u", &n) != 1 || n == 0u || n > g_opened) {
        T_FAIL("a record without its name: \"%s\"", o->file);
        return NULL;
    }
    return &g_t[n];
}

/** @brief A session's first read of @p s met the record of another servo:
 *         whether the two could be told apart.
 *  @param o the record as it was before the read */
static void meet(const servo_orig_t *o, truth_t *t, unsigned s)
{
    const uint16_t *now = g_s[s].now;
    if (memcmp(g_s[t->who].now, now, sizeof(g_s[s].now)) == 0) {
        ++g_n.same;
        t->mixed = true;
        return;
    }
    for (unsigned i = 0u; i < t->state_n; ++i) {
        if (memcmp(t->state[i], now, sizeof(t->state[i])) == 0) {
            ++g_n.earlier;
            t->mixed = true;
            return;
        }
    }
    if (memcmp(o->left, o->sent, sizeof(o->left)) != 0) {
        ++g_n.open;
        t->mixed = true;
    }
}

/** @brief The first read of a session or a run, and what is offered.
 *  @return the record offered; NULL for none */
static const servo_orig_t *first_read(unsigned s)
{
    static servo_orig_list_t was;
    const servo_orig_read_t r = read_of(s);
    was = l;
    servo_orig_leave(&l);
    servo_orig_read(&l, &r);
    ++g_n.reads;
    for (unsigned i = 0u; i < was.n; ++i) {
        /* Before the read: what it changes is after the meeting. */
        servo_orig_list_t one;
        memset(&one, 0, sizeof(one));
        one.rec[0] = was.rec[i];
        one.n = 1u;
        servo_orig_read(&one, &r);
        truth_t *t = truth_of(&was.rec[i]);
        if (one.fits != 0u && t != NULL && t->who != s) {
            meet(&was.rec[i], t, s);
        }
    }
    const servo_orig_t *o = servo_orig_of(&l);
    if (o == NULL) {
        const model_t *m = &g_s[s];
        if (m->run && !m->away && !m->met && !g_t[m->rec].mixed) {
            if (servo_orig_conflict(&l, NULL, NULL)) {
                ++g_n.two;
            } else if (servo_orig_doubted(&l)) {
                ++g_n.doubt;
            } else {
                ++g_n.lost;
            }
        }
        return NULL;
    }
    ++g_n.offers;
    const truth_t *t = truth_of(o);
    if (t == NULL) {
        return NULL;
    }
    g_n.to_other += t->who != s ? 1u : 0u;
    bool good = t->who == s;
    for (unsigned f = 0u; f < F; ++f) {
        bool held = o->value[f] == r.now[f];
        for (unsigned i = 0u; i < t->held_n[f]; ++i) {
            /* A Hitec end reads one beside at times. */
            const unsigned a = t->held[f][i], b = o->value[f];
            held = held || a == b
                   || (g_hitec && (a > b ? a - b : b - a) == 1u);
        }
        good = good && held;
    }
    g_n.after += t->mixed ? 1u : 0u;
    g_n.wrong += t->mixed && !good ? 1u : 0u;
    if (!good && !t->mixed) {
        T_FAIL("servo %u at %u/%u/%u/%u is offered %u/%u/%u/%u, of servo %u",
               s, r.now[0], r.now[1], r.now[2], r.now[3], o->value[0],
               o->value[1], o->value[2], o->value[3], t->who);
    }
    return o;
}

/** @brief The index of the record that the run writes into. */
static unsigned at_record(void)
{
    unsigned i = 0u;
    while (i + 1u < l.n && (l.fits & (1u << i)) == 0u) {
        ++i;
    }
    return i;
}

/** @brief A run on @p s. */
static void run(unsigned s)
{
    static const char *const k_id[SERVOS] = { "KST-1", "KST-2", "KST-3" };
    const char *id = g_label ? k_id[s] : "";
    model_t *m = &g_s[s];
    (void)first_read(s);
    const unsigned writes = 1u + rnd(3u);
    bool open = false, seen = true;
    for (unsigned w = 0u; w < writes; ++w) {
        const servo_orig_read_t r = read_of(s);
        uint16_t to[F];
        memcpy(to, m->now, sizeof(to));
        if (!g_hitec && w == 0u && rnd(2u) != 0u) {
            to[2] = 1250u;
            to[3] = 2500u;
        } else {
            to[0] = (uint16_t)(80u + 7u * rnd(3u));
            to[1] = (uint16_t)(79u + 7u * rnd(3u));
        }
        if (!servo_orig_write(&l, &r, to)) {
            servo_orig_end(&l, false, open, k_none);
            return;
        }
        servo_orig_label(&l, id);
        if (l.opened && !open && w == 0u) {
            char file[SERVO_ORIG_FILE];
            ++g_opened;
            truth_t *t = &g_t[g_opened];
            memset(t, 0, sizeof(*t));
            if (m->run) {
                /* A failed run's values are in it still: its own ones are
                 * those of before that run. */
                memcpy(t->held, g_t[m->rec].held, sizeof(t->held));
                memcpy(t->held_n, g_t[m->rec].held_n, sizeof(t->held_n));
            }
            t->who = s;
            /* What the panel lost of it by such a meeting stays lost. */
            t->mixed = m->run && (m->met || g_t[m->rec].mixed);
            (void)snprintf(file, sizeof(file), "R%u", g_opened);
            servo_orig_file(&l, file);
            note(s);
        }
        const unsigned how = rnd(8u);
        if (how == 0u && !open) {       /* refused: nothing sent */
            servo_orig_end(&l, false, false, k_none);
            return;
        }
        open = true;
        const truth_t *t = truth_of(&l.rec[at_record()]);
        m->met = m->met || (t != NULL && t->who != s);
        if (t != NULL && t->who == s) {
            m->rec = (unsigned)(t - g_t);
        }
        if (how <= 2u) {
            cut(s, to);
            seen = how == 2u && rnd(2u) != 0u;
        } else {
            memcpy(m->now, to, sizeof(to));
        }
        wrote(s, r.now, true);
        note(s);
        if (seen) {
            servo_orig_landed(&l, m->now);
        }
        if (how == 1u && rnd(2u) != 0u) {
            restart();                  /* in the middle of the run */
            return;
        }
        if (how <= 2u) {
            servo_orig_end(&l, false, true, k_none);
            return;
        }
    }
    const bool pass = rnd(3u) == 0u;
    if (pass) {
        memcpy(m->own, m->now, sizeof(m->own));
        memset(m->of_run, 0, sizeof(m->of_run));
        m->run = false;
        m->met = false;
        m->rec = 0u;
        note(s);                        /* passed: they are its own */
    }
    servo_orig_end(&l, pass, !pass, k_none);
}

/** @brief A write from the page to @p to, RESTORE or typed, whole or cut, seen
 *         or not.  Where it lands, the value is the servo's own from then on.
 *  @return false when the session is over with it */
static bool page_write(unsigned s, const uint16_t to[F], bool restore)
{
    model_t *m = &g_s[s];
    const bool half = rnd(4u) == 0u;
    uint16_t from[F];
    memcpy(from, m->now, sizeof(from));
    servo_orig_sent(&l, m->now, to);
    if (half) {
        cut(s, to);
    } else {
        memcpy(m->now, to, sizeof(m->now));
    }
    wrote(s, from, false);
    for (unsigned f = 0u; f < F; ++f) {
        if (m->now[f] == to[f] && (restore || to[f] != from[f])) {
            m->of_run[f] = 0u;          /* whole there: every part is */
        }
    }
    note(s);
    if (rnd(4u) == 0u) {                /* nobody sees how it ended */
        return false;
    }
    const servo_orig_read_t r = read_of(s);
    servo_orig_read(&l, &r);
    return true;
}

/** @brief A person's session on the page. */
static void session(unsigned s)
{
    const servo_orig_t *o = first_read(s);
    for (unsigned k = rnd(3u); k > 0u; --k) {
        uint16_t to[F];
        const bool restore = o != NULL && rnd(2u) != 0u;
        if (restore) {
            memcpy(to, o->value, sizeof(to));
        } else {
            memcpy(to, g_s[s].now, sizeof(to));
            uint16_t v[F];
            some_values(v);
            const unsigned f = rnd(3u);
            to[f] = v[f];
            to[f == 2u ? 3u : f] = v[f == 2u ? 3u : f];
        }
        if (!page_write(s, to, restore)) {
            break;
        }
        o = servo_orig_of(&l);
    }
    servo_orig_leave(&l);
}

/** @brief A value set on another programmer: the panel sees nothing of it. */
static void elsewhere(unsigned s)
{
    uint16_t v[F];
    some_values(v);
    const unsigned f = rnd(2u);
    uint16_t from[F];
    memcpy(from, g_s[s].now, sizeof(from));
    g_s[s].now[f] = v[f];
    wrote(s, from, false);
    g_s[s].away = true;
    note(s);
}

TEST_CASE(a_restore_gives_a_servo_its_own_values_or_none)
{
    const char *seed_text = getenv("SERVO_ORIG_SEED");
    g_rng = seed_text != NULL ? (uint32_t)strtoul(seed_text, NULL, 0)
                              : 0x5EED1234u;
    for (int n = 0; n < ROUNDS && t_case_failed == 0; ++n) {
        const uint32_t seed = g_rng;
        memset(&l, 0, sizeof(l));
        memset(g_s, 0, sizeof(g_s));
        g_opened = 0u;
        g_hitec = rnd(4u) == 0u;
        g_label = rnd(2u) != 0u;
        for (unsigned s = 0u; s < SERVOS; ++s) {
            some_values(g_s[s].now);
            memcpy(g_s[s].own, g_s[s].now, sizeof(g_s[s].own));
        }
        for (int w = 0; w < WORK && t_case_failed == 0; ++w) {
            const unsigned s = rnd(SERVOS), what = rnd(10u);
            if (what < 4u) {
                run(s);
            } else if (what < 8u) {
                session(s);
            } else if (what == 8u) {
                elsewhere(s);
            } else {
                restart();
            }
        }
        if (t_case_failed != 0) {
            printf("      bench %d, seed 0x%08lX\n", n, (unsigned long)seed);
        }
    }
    printf("      %lu first reads, %lu offers, %lu of them of a record "
           "another servo opened\n"
           "      met another servo's record: %lu at the same values, %lu at "
           "earlier ones, %lu at an open write's\n"
           "      %lu offers after such a meeting, %lu of them with another "
           "servo's values; without one: none\n"
           "      no offer for a failed run's values, not changed elsewhere, no "
           "meeting: %lu two records fit, %lu one in doubt, %lu no record\n",
           g_n.reads, g_n.offers, g_n.to_other, g_n.same, g_n.earlier,
           g_n.open, g_n.after, g_n.wrong, g_n.two, g_n.doubt, g_n.lost);
    CHECK(g_n.offers > 100000u);
    CHECK(g_n.same > 0u && g_n.earlier > 0u && g_n.open > 0u);
}

int main(void)
{
    RUN(a_restore_gives_a_servo_its_own_values_or_none);
    return test_summary("servo_orig_rand");
}
