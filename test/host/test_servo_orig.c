/*
 * What servos held before a failed run (shared/servo/servo_orig.c).
 *
 * The failures this is about: a second failed run's leftovers kept as the
 * servo's own values; a record that another servo of the model closes or
 * takes; a person's value put back over; a value handed out where two servos
 * could be meant; a record that a restart, a ninth servo or an update
 * turns into another one.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>
#include <string.h>

#include "greatest.h"

#include "servo_limrun.h"
#include "servo_orig.h"

static servo_orig_list_t l;
static const int8_t k_none[2] = { -1, -1 };

/** @brief A KST servo of model @p m with its two ends at @p a and @p b. */
static servo_orig_read_t servo(uint8_t m, uint16_t a, uint16_t b)
{
    servo_orig_read_t r;
    memset(&r, 0, sizeof(r));
    r.family = SERVO_LIMRUN_FAM_KST;
    r.rest[0] = m;
    r.rest[31] = 0x5Au;
    r.now[0] = a;
    r.now[1] = b;
    r.now[2] = 90u;
    r.now[3] = 210u;
    return r;
}

/** @brief A classic Hitec servo with its number. */
static servo_orig_read_t numbered(const char *unit, uint16_t a, uint16_t b)
{
    servo_orig_read_t r = servo(1u, a, b);
    r.family = SERVO_LIMRUN_FAM_HITEC_C;
    (void)snprintf(r.unit, sizeof(r.unit), "%s", unit);
    r.now[2] = r.now[3] = 0u;
    return r;
}

/** @brief A run on @p r: its read, then a write of @p a and @p b that lands
 *         and is read back.  Not ended.  @return the write was allowed */
static bool run_writes(servo_orig_read_t *r, uint16_t a, uint16_t b,
                       const char *file)
{
    uint16_t want[SERVO_ORIG_FIELDS];
    servo_orig_leave(&l);
    servo_orig_read(&l, r);
    memcpy(want, r->now, sizeof(want));
    want[0] = a;
    want[1] = b;
    if (!servo_orig_write(&l, r, want)) {
        return false;
    }
    servo_orig_file(&l, file);
    memcpy(r->now, want, sizeof(want));
    servo_orig_landed(&l, r->now);
    return true;
}

/** @brief And it fails. */
static bool run_fails(servo_orig_read_t *r, uint16_t a, uint16_t b,
                      const char *file)
{
    const bool wrote = run_writes(r, a, b, file);
    servo_orig_end(&l, false, wrote, k_none);
    return wrote;
}

/** @brief A new session reads @p r.  @return its record */
static const servo_orig_t *session(const servo_orig_read_t *r)
{
    servo_orig_leave(&l);
    servo_orig_read(&l, r);
    return servo_orig_of(&l);
}

/** @brief The record holds @p a and @p b and @p file. */
static void holds(const servo_orig_t *o, uint16_t a, uint16_t b,
                  const char *file)
{
    CHECK(o != NULL);
    if (o != NULL) {
        CHECK_EQ(o->value[0], a);
        CHECK_EQ(o->value[1], b);
        CHECK_STR_EQ(o->file, file);
    }
}

/** @brief The panel restarts with @p n bytes of what the list was. */
static void restart(void)
{
    uint8_t buf[SERVO_ORIG_BYTES];
    const size_t n = servo_orig_put(&l, buf);
    memset(&l, 0, sizeof(l));
    CHECK(servo_orig_get(&l, buf, n));
}

/** @brief Whether the servo labelled @p id is told whole for @p a and @p b. */
static bool closed(const char *id, uint16_t a, uint16_t b)
{
    const uint16_t v[2] = { a, b };
    return servo_orig_closed(&l, id, v);
}

TEST_CASE(failed_runs_in_a_row_keep_the_first_values)
{
    for (int again = 1; again < 4; ++again) {
        for (int boot = 0; boot < 2; ++boot) {
            memset(&l, 0, sizeof(l));
            servo_orig_read_t r = servo(1u, 150u, 140u);
            for (int i = 0; i < again; ++i) {
                char file[SERVO_ORIG_FILE];
                (void)snprintf(file, sizeof(file), "KST%05d.TXT", i + 1);
                CHECK(run_fails(&r, (uint16_t)(90 - 10 * i),
                                (uint16_t)(80 - 9 * i), file));
                if (boot != 0) {
                    restart();
                }
            }
            CHECK_EQ(l.n, 1u);
            holds(session(&r), 150u, 140u, "KST00001.TXT");
            /* RESTORE, read back in the same session. */
            r.now[0] = 150u;
            r.now[1] = 140u;
            servo_orig_read(&l, &r);
            CHECK(servo_orig_of(&l) == NULL);
            CHECK_EQ(l.n, 0u);
        }
    }
}

/* A restart between a write and the run's end: the record was kept before
 * the write, which landed or did not, of the first or of a later one. */
TEST_CASE(a_restart_inside_a_run_keeps_the_values)
{
    for (int c = 0; c < 4; ++c) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = servo(1u, 150u, 140u);
        if (c >= 2) {
            CHECK(run_writes(&r, 100u, 140u, "KST00001.TXT"));
        } else {
            servo_orig_read(&l, &r);
        }
        uint16_t want[SERVO_ORIG_FIELDS];
        memcpy(want, r.now, sizeof(want));
        want[1] = 70u;
        CHECK(servo_orig_write(&l, &r, want));
        restart();
        if (c % 2 == 1) {
            memcpy(r.now, want, sizeof(want));
        }
        const servo_orig_t *o = session(&r);
        if (c == 0) {
            CHECK(o == NULL);       /* nothing landed, nothing to restore */
        } else {
            holds(o, 150u, 140u, c >= 2 ? "KST00001.TXT" : "");
        }
    }
}

TEST_CASE(a_run_that_passes_or_wrote_nothing_closes_its_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    CHECK(run_writes(&r, 90u, 80u, "KST00001.TXT"));
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 0u);
    /* A write refused before it was sent. */
    r = servo(1u, 150u, 140u);
    servo_orig_read(&l, &r);
    CHECK(servo_orig_write(&l, &r, r.now));
    servo_orig_end(&l, false, false, k_none);
    CHECK_EQ(l.n, 0u);
    /* A later run that writes nothing leaves the failed one's. */
    CHECK(run_fails(&r, 90u, 80u, "KST00001.TXT"));
    (void)session(&r);
    servo_orig_end(&l, false, false, k_none);
    CHECK(session(&r) != NULL);
    uint16_t want[SERVO_ORIG_FIELDS] = { 60u, 50u, 90u, 210u };
    CHECK(servo_orig_write(&l, &r, want));
    servo_orig_end(&l, false, false, k_none);
    holds(session(&r), 150u, 140u, "KST00001.TXT");
    /* Its two values sent by that run are not in the servo: no run's. */
    CHECK_EQ(l.rec[0].sent[0], 90u);
    r.now[0] = 60u;
    CHECK(session(&r) == NULL);
}

/* A person sets one end: it is that field's own from then on; the other
 * keeps the value before the run, through a further failed run.  Set where no
 * session saw it, it could be another servo: nothing is offered, and the
 * record stays whole. */
TEST_CASE(a_person_corrects_one_field)
{
    for (unsigned f = 0u; f < 2u; ++f) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = servo(1u, 150u, 140u);
        CHECK(run_fails(&r, 90u, 80u, "KST00001.TXT"));
        const servo_orig_read_t left = r;
        r.now[f] = 120u;
        const uint32_t seq = l.seq;
        CHECK(session(&r) == NULL);
        CHECK_EQ(l.n, 1u);
        CHECK_EQ(l.seq, seq);
        holds(session(&left), 150u, 140u, "KST00001.TXT");
        servo_orig_read(&l, &r);
        const uint16_t a = f == 0u ? 120u : 150u, b = f == 1u ? 120u : 140u;
        holds(session(&r), a, b, "KST00001.TXT");
        CHECK(run_fails(&r, 60u, 50u, "KST00002.TXT"));
        holds(session(&r), a, b, "KST00001.TXT");
        /* The other as well: nothing of a run is left. */
        r.now[0] = 131u;
        r.now[1] = 132u;
        servo_orig_read(&l, &r);
        CHECK(servo_orig_of(&l) == NULL);
        CHECK_EQ(l.n, 0u);
    }
    /* A field the run left as it was is clean from the start. */
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    CHECK(run_fails(&r, 90u, 140u, ""));
    (void)session(&r);
    r.now[0] = 150u;
    servo_orig_read(&l, &r);
    CHECK_EQ(l.n, 0u);
}

/* PULSE LOWER and PULSE UPPER alone. */
TEST_CASE(the_pulses_count_as_the_ends_do)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    const uint16_t want[SERVO_ORIG_FIELDS] = { 150u, 140u, 100u, 200u };
    servo_orig_read(&l, &r);
    CHECK(servo_orig_write(&l, &r, want));
    memcpy(r.now, want, sizeof(want));
    servo_orig_landed(&l, r.now);
    servo_orig_end(&l, false, true, k_none);
    const servo_orig_t *o = session(&r);
    CHECK(o != NULL && o->value[2] == 90u && o->value[3] == 210u);
}

/* Another servo of the model at the values the first one had before its
 * run: it is not the first one, and closes nothing. */
TEST_CASE(another_servo_of_the_model_leaves_the_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = servo(1u, 150u, 140u);
    CHECK(run_fails(&a, 90u, 80u, "KST00001.TXT"));
    servo_orig_read_t b = servo(1u, 150u, 140u);
    CHECK(session(&b) == NULL);
    CHECK(run_writes(&b, 100u, 95u, "KST00002.TXT"));
    servo_orig_end(&l, true, false, k_none);
    CHECK(session(&b) == NULL);
    const servo_orig_read_t c = servo(2u, 90u, 80u);
    CHECK(session(&c) == NULL);     /* another model with the same ends */
    holds(session(&a), 150u, 140u, "KST00001.TXT");
}

/* A run sets PULSE LOWER and UPPER to the same values on every servo: they do
 * not tell one.  And an end that happens to stand at another servo's failed
 * value changes nothing in that one's record. */
TEST_CASE(a_twin_that_passed_changes_no_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = servo(1u, 150u, 140u);
    a.now[2] = 90u;
    const uint16_t want[SERVO_ORIG_FIELDS] = { 90u, 80u, 100u, 200u };
    servo_orig_read(&l, &a);
    CHECK(servo_orig_write(&l, &a, want));
    servo_orig_file(&l, "KST00001.TXT");
    memcpy(a.now, want, sizeof(want));
    servo_orig_landed(&l, a.now);
    servo_orig_end(&l, false, true, k_none);
    servo_orig_read_t b = servo(1u, 100u, 95u);
    b.now[2] = 100u;
    b.now[3] = 200u;
    CHECK(session(&b) == NULL);
    CHECK_EQ(l.n, 1u);
    b.now[0] = 90u;                 /* by chance */
    CHECK(session(&b) == NULL);
    CHECK_EQ(l.n, 1u);
    holds(session(&a), 150u, 140u, "KST00001.TXT");
    CHECK_EQ(l.rec[0].value[2], 90u);
    /* Also in a full list: the oldest goes, not the one it fits. */
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    CHECK(run_fails(&r, 90u, 80u, "KST00001.TXT"));
    for (unsigned i = 1u; i < SERVO_ORIG_MAX; ++i) {
        servo_orig_read_t q = servo((uint8_t)(i + 1u), 150u, 140u);
        CHECK(run_fails(&q, 90u, 80u, ""));
    }
    r.now[1] = 77u;
    CHECK(session(&r) == NULL);
    CHECK_EQ(l.n, SERVO_ORIG_MAX);
    r.now[1] = 80u;
    holds(session(&r), 150u, 140u, "KST00001.TXT");
}

/* Two alike without a number, each left at the same values. */
TEST_CASE(two_alike_with_other_values_before_are_a_conflict)
{
    for (int same = 0; same < 2; ++same) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t a = servo(1u, 150u, 140u);
        servo_orig_read_t b = servo(1u, 150u, same != 0 ? 140u : 120u);
        const uint16_t b_was[2] = { b.now[0], b.now[1] };
        CHECK(run_fails(&a, 90u, 80u, "KST00001.TXT"));
        CHECK(run_fails(&b, 90u, 80u, "KST00002.TXT"));
        CHECK_EQ(l.n, 2u);
        const servo_orig_t *x = NULL, *y = NULL;
        const servo_orig_t *o = session(&b);
        CHECK_EQ(servo_orig_conflict(&l, &x, &y), same == 0);
        if (same != 0) {
            holds(o, 150u, 140u, "KST00001.TXT");
            continue;
        }
        CHECK(o == NULL);
        CHECK(x != NULL && y != NULL);
        CHECK_STR_EQ(x->file, "KST00001.TXT");
        CHECK_STR_EQ(y->file, "KST00002.TXT");
        /* No run writes, and none of the two is touched by one tried. */
        CHECK(!run_fails(&b, 60u, 50u, "KST00003.TXT"));
        CHECK_EQ(l.n, 2u);
        /* B's own values written: B's record closes, A's stays. */
        (void)session(&b);
        b.now[0] = b_was[0];
        b.now[1] = b_was[1];
        servo_orig_read(&l, &b);
        CHECK(!servo_orig_conflict(&l, NULL, NULL));
        CHECK_EQ(l.n, 1u);
        CHECK(run_writes(&b, 70u, 60u, "KST00003.TXT"));
        servo_orig_end(&l, true, false, k_none);
        holds(session(&a), 150u, 140u, "KST00001.TXT");
    }
}

/* The record that knows every value of the servo goes before one that would
 * take one of them for a person's. */
TEST_CASE(the_closer_record_is_taken)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = servo(1u, 150u, 140u);
    servo_orig_read_t b = servo(1u, 130u, 120u);
    CHECK(run_fails(&a, 90u, 80u, "KST00001.TXT"));
    CHECK(run_fails(&b, 90u, 85u, "KST00002.TXT"));
    holds(session(&a), 150u, 140u, "KST00001.TXT");
    holds(session(&b), 130u, 120u, "KST00002.TXT");
}

/* A serial number tells the servo: at the original values its record
 * closes in any session, and another number never fits. */
TEST_CASE(a_number_tells_the_servo)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = numbered("0012345", 150u, 140u);
    servo_orig_read_t b = numbered("0012346", 150u, 130u);
    CHECK(run_fails(&a, 90u, 80u, "HITEC001.TXT"));
    CHECK(run_fails(&b, 90u, 80u, "HITEC002.TXT"));
    holds(session(&a), 150u, 140u, "HITEC001.TXT");
    holds(session(&b), 150u, 130u, "HITEC002.TXT");
    a.now[0] = 150u;
    a.now[1] = 140u;
    CHECK(session(&a) == NULL);
    CHECK_EQ(l.n, 1u);
    holds(session(&b), 150u, 130u, "HITEC002.TXT");
}

/* Another setting changed on the page in the same session: a KST servo keeps
 * its record, its sides asked anew.  A Hitec one's ends mean something else
 * then. */
TEST_CASE(another_register_changed_by_a_person)
{
    static const int8_t k_side[2] = { 1, 0 };
    for (int kst = 0; kst < 2; ++kst) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = kst != 0 ? servo(1u, 150u, 140u)
                                       : numbered("0012345", 150u, 140u);
        CHECK(run_writes(&r, 90u, 80u, "KST00001.TXT"));
        servo_orig_end(&l, false, true, k_side);
        CHECK_EQ(l.rec[0].side[0], 1);
        (void)session(&r);
        r.rest[5] = 1u;
        servo_orig_read(&l, &r);
        const servo_orig_t *o = session(&r);
        CHECK_EQ(o != NULL, kst != 0);
        CHECK_EQ(l.n, 1u);
        CHECK_EQ(l.rec[0].side[0], kst != 0 ? -1 : 1);
        CHECK_EQ(l.rec[0].value[0], 150u);
    }
}

/* The ninth servo takes the oldest one's place; the others keep theirs. */
TEST_CASE(the_ninth_servo_takes_the_oldest_ones_place)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r[SERVO_ORIG_MAX + 1u];
    for (unsigned i = 0u; i <= SERVO_ORIG_MAX; ++i) {
        char file[SERVO_ORIG_FILE];
        (void)snprintf(file, sizeof(file), "KST%05u.TXT", i);
        r[i] = servo((uint8_t)(i + 1u), (uint16_t)(150u + i), 140u);
        CHECK(run_fails(&r[i], 90u, 80u, file));
        CHECK_EQ(l.n, i < SERVO_ORIG_MAX ? i + 1u : SERVO_ORIG_MAX);
    }
    restart();
    CHECK(session(&r[0]) == NULL);
    for (unsigned i = 1u; i <= SERVO_ORIG_MAX; ++i) {
        char file[SERVO_ORIG_FILE];
        (void)snprintf(file, sizeof(file), "KST%05u.TXT", i);
        holds(session(&r[i]), (uint16_t)(150u + i), 140u, file);
    }
    /* One in the middle closes: the ones after it move up whole. */
    (void)session(&r[4]);
    r[4].now[0] = 154u;
    r[4].now[1] = 140u;
    servo_orig_read(&l, &r[4]);
    CHECK_EQ(l.n, SERVO_ORIG_MAX - 1u);
    holds(session(&r[5]), 155u, 140u, "KST00005.TXT");
    holds(session(&r[8]), 158u, 140u, "KST00008.TXT");
}

/** @brief A KST pulse with its low byte of @p lo and its upper bits of @p hi:
 *         one register each. */
static uint16_t cut(uint16_t lo, uint16_t hi)
{
    return (uint16_t)((lo & 0xFFu) | (hi & 0xF00u));
}

/** @brief Whether a servo that reads @p a, @p b and PULSE LOWER @p p at first
 *         has the record of 150/140. */
static bool known(uint16_t a, uint16_t b, uint16_t p)
{
    servo_orig_read_t r = servo(1u, a, b);
    r.now[2] = p;
    const servo_orig_t *o = session(&r);
    CHECK(o == NULL || (o->value[0] == 150u && o->value[1] == 140u));
    return o != NULL;
}

/* A write nobody saw end, of the ends and PULSE LOWER 1125 to 1250: of a
 * pulse both registers are the one's or the other's, an end is one of the
 * two.  A read of one of these states takes none of the others away. */
TEST_CASE(an_open_write_leaves_what_it_can_and_no_more)
{
    static const uint16_t want[SERVO_ORIG_FIELDS] = { 90u, 80u, 1250u, 210u };
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    r.now[2] = 1125u;
    servo_orig_read(&l, &r);
    CHECK(servo_orig_write(&l, &r, want));
    restart();
    for (int again = 0; again < 2; ++again) {
        CHECK(known(90u, 140u, 1125u));
        CHECK(known(150u, 80u, 1125u));
        CHECK(known(150u, 140u, cut(1250u, 1125u)));
        CHECK(!known(150u, 140u, cut(1125u, 994u)));    /* the low byte */
        CHECK(!known(150u, 140u, cut(1000u, 1250u)));   /* the upper bits */
        CHECK(!known(91u, 140u, 1125u));
        CHECK(!known(90u, 120u, 1125u));
    }
    /* The ends are one register each: no mix, whatever the values. */
    memset(&l, 0, sizeof(l));
    r = servo(1u, 0x196u, 140u);
    static const uint16_t far_end[SERVO_ORIG_FIELDS] = { 0x25Du, 140u, 90u,
                                                         210u };
    servo_orig_read(&l, &r);
    CHECK(servo_orig_write(&l, &r, far_end));
    r.now[0] = 0x15Du;
    CHECK(session(&r) == NULL);
}

/* Two servos at the same values after A's failed run.  B's run fails too,
 * then A's: the record knows either of them where it was left, each time. */
TEST_CASE(two_that_cannot_be_told_apart_both_stay_known)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = servo(1u, 150u, 140u);
    CHECK(run_fails(&a, 90u, 80u, "KST00001.TXT"));
    servo_orig_read_t b = a;
    CHECK(run_fails(&b, 70u, 60u, "KST00002.TXT"));
    holds(session(&a), 150u, 140u, "KST00001.TXT");
    holds(session(&b), 150u, 140u, "KST00001.TXT");
    CHECK(run_fails(&a, 50u, 40u, "KST00003.TXT"));
    holds(session(&b), 150u, 140u, "KST00001.TXT");
    holds(session(&a), 150u, 140u, "KST00001.TXT");
    CHECK_EQ(l.n, 1u);
    /* The same after a write nobody saw end: what the servo was read with
     * before B's run stays known, not the state before that write. */
    memset(&l, 0, sizeof(l));
    a = servo(1u, 150u, 140u);
    static const uint16_t want[SERVO_ORIG_FIELDS] = { 90u, 80u, 90u, 210u };
    servo_orig_read(&l, &a);
    CHECK(servo_orig_write(&l, &a, want));
    servo_orig_end(&l, false, true, k_none);
    a.now[0] = 90u;
    b = a;
    CHECK(run_fails(&b, 70u, 60u, ""));
    holds(session(&a), 150u, 140u, "");
    holds(session(&b), 150u, 140u, "");
}

/* A servo changed on another programmer after its failed run: its record no
 * longer fits.  The next failed run opens one whose original 90 is that run's:
 * nothing is offered, nor by a later one, until a person sets that value. */
TEST_CASE(a_leftover_is_never_taken_for_an_original)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    CHECK(run_fails(&r, 90u, 80u, "KST00001.TXT"));
    r.now[1] = 120u;
    CHECK(run_fails(&r, 70u, 60u, "KST00002.TXT"));
    CHECK(session(&r) == NULL);
    r.now[1] = 125u;                    /* on the page, the end that is his */
    servo_orig_read(&l, &r);
    CHECK(servo_orig_of(&l) == NULL);
    restart();
    r.now[0] = 90u;
    CHECK(run_fails(&r, 50u, 40u, "KST00003.TXT"));
    CHECK(session(&r) == NULL);
    r.now[0] = 145u;                    /* and the one in doubt */
    servo_orig_read(&l, &r);
    holds(servo_orig_of(&l), 145u, 125u, "KST00003.TXT");
}

/* PULSE LOWER and UPPER are the registers 07, 08 and 09, half of 09 each: the
 * run's write from 1125/2625 to 1250/2500 cut after any of them, and RESTORE
 * cut on its way back, the panel started again.  The originals stay. */
TEST_CASE(a_write_cut_between_two_registers_keeps_the_originals)
{
    for (unsigned way = 0u; way < 2u; ++way) {
        for (unsigned in = 0u; in < 8u; ++in) {
            memset(&l, 0, sizeof(l));
            servo_orig_read_t r = servo(1u, 150u, 140u);
            r.now[2] = 1125u;
            r.now[3] = 2625u;
            const uint16_t want[SERVO_ORIG_FIELDS] = { 150u, 140u, 1250u,
                                                       2500u };
            servo_orig_read(&l, &r);
            CHECK(servo_orig_write(&l, &r, want));
            servo_orig_file(&l, "KST00001.TXT");
            if (way == 1u) {
                /* The run ended, RESTORE is cut. */
                uint16_t own[SERVO_ORIG_FIELDS];
                memcpy(own, r.now, sizeof(own));
                servo_orig_landed(&l, want);
                servo_orig_end(&l, false, true, k_none);
                memcpy(r.now, want, sizeof(want));
                CHECK(session(&r) != NULL);
                servo_orig_sent(&l, want, own);
                servo_orig_leave(&l);
            }
            restart();
            r.now[2] = cut((in & 1u) != 0u ? 1250u : 1125u,
                           (in & 4u) != 0u ? 1250u : 1125u);
            r.now[3] = cut((in & 2u) != 0u ? 2500u : 2625u,
                           (in & 4u) != 0u ? 2500u : 2625u);
            const servo_orig_t *o = session(&r);
            if (in == 0u) {
                CHECK(o == NULL);
                continue;
            }
            holds(o, 150u, 140u, "KST00001.TXT");
            CHECK(o != NULL && o->value[2] == 1125u && o->value[3] == 2625u);
            /* A further run fails on it: still these. */
            CHECK(run_fails(&r, 90u, 80u, "KST00002.TXT"));
            o = session(&r);
            holds(o, 150u, 140u, "KST00001.TXT");
            CHECK(o != NULL && o->value[2] == 1125u && o->value[3] == 2625u);
            CHECK_EQ(l.n, 1u);
        }
    }
}

/* Another servo of the model, at its own values, while the end of a write is
 * open: it is not offered the first one's. */
TEST_CASE(an_open_write_offers_nothing_to_another_servo)
{
    for (int hitec = 0; hitec < 2; ++hitec) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t a = servo(1u, 1500u, 1500u);
        a.family = hitec != 0 ? SERVO_LIMRUN_FAM_HITEC_D : SERVO_LIMRUN_FAM_KST;
        const uint16_t want[SERVO_ORIG_FIELDS] = { 800u, 900u, 90u, 210u };
        servo_orig_read(&l, &a);
        CHECK(servo_orig_write(&l, &a, want));
        restart();
        servo_orig_read_t b = a;
        b.now[0] = 800u;
        b.now[1] = 1200u;
        CHECK(session(&b) == NULL);
        a.now[0] = 800u;
        holds(session(&a), 1500u, 1500u, "");
    }
}

/* A Hitec end one beside what the write sent, the session lost on it: not a
 * person's.  On a servo with a number any value is the run's until it is
 * read, and a person's from then on. */
TEST_CASE(a_hitec_write_nobody_saw_end_keeps_the_originals)
{
    for (int number = 0; number < 2; ++number) {
        for (int c = 0; c < 4; ++c) {
            memset(&l, 0, sizeof(l));
            servo_orig_read_t r = numbered(number != 0 ? "0012345" : "",
                                           1500u, 1400u);
            const uint16_t want[SERVO_ORIG_FIELDS] = { 800u, 700u, 0u, 0u };
            servo_orig_read(&l, &r);
            CHECK(servo_orig_write(&l, &r, want));
            servo_orig_end(&l, false, true, k_none);
            restart();
            static const uint16_t k_at[4][2] = {
                { 799u, 1400u }, { 801u, 701u }, { 799u, 700u },
                { 790u, 1400u },
            };
            r.now[0] = k_at[c][0];
            r.now[1] = k_at[c][1];
            const servo_orig_t *o = session(&r);
            if (c == 3 && number == 0) {
                CHECK(o == NULL);
                CHECK_EQ(l.n, 1u);
                continue;
            }
            holds(o, 1500u, 1400u, "");
            restart();
            holds(session(&r), 1500u, 1400u, "");
            CHECK_EQ(l.n, 1u);
            r.now[0] = 1000u;           /* by a person, seen */
            servo_orig_read(&l, &r);
            CHECK_EQ(l.n, r.now[1] == 1400u ? 0u : 1u);
            if (l.n != 0u) {
                holds(servo_orig_of(&l), 1000u, 1400u, "");
            }
        }
    }
}

/* What the servo held after the write, where it is not what was sent. */
TEST_CASE(the_read_back_is_what_a_run_left)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    const uint16_t want[SERVO_ORIG_FIELDS] = { 90u, 80u, 90u, 210u };
    const uint16_t got[SERVO_ORIG_FIELDS] = { 95u, 80u, 90u, 210u };
    servo_orig_read(&l, &r);
    CHECK(servo_orig_write(&l, &r, want));
    servo_orig_landed(&l, got);
    servo_orig_end(&l, false, true, k_none);
    restart();
    memcpy(r.now, got, sizeof(got));
    holds(session(&r), 150u, 140u, "");
    CHECK_EQ(l.n, 1u);
}

/* A run passes on a servo without a number that fits a record it did not
 * open: the record goes only with its label, and stays for either servo. */
TEST_CASE(a_pass_closes_the_record_of_a_servo_it_knows)
{
    static const struct { const char *of, *run; bool closes; } k[] = {
        { "KST_X10-0001A", "KST_X10-0001A", true },
        { "KST_X10-0001A", "KST_X10-0002B", false },
        { "KST_X10-0001A", "", false }, { "", "KST_X10-0001A", false },
        { "", "", false },
    };
    for (size_t i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (int writes = 0; writes < 2; ++writes) {
            memset(&l, 0, sizeof(l));
            servo_orig_read_t a = servo(1u, 150u, 140u);
            CHECK(run_writes(&a, 90u, 80u, "KST00001.TXT"));
            servo_orig_label(&l, k[i].of);
            servo_orig_end(&l, false, true, k_none);
            servo_orig_read_t b = a;
            if (writes != 0) {
                CHECK(run_writes(&b, 100u, 95u, "KST00002.TXT"));
                servo_orig_label(&l, k[i].run);
                memcpy(b.now, l.rec[0].sent, sizeof(b.now));
                b.now[0] = 101u;            /* a second write */
                CHECK(servo_orig_write(&l, &b, b.now));
                servo_orig_landed(&l, b.now);
            } else {
                (void)session(&b);
            }
            servo_orig_label(&l, k[i].run);
            servo_orig_end(&l, true, false, k_none);
            restart();
            CHECK_EQ(l.n, k[i].closes ? 0u : 1u);
            CHECK_EQ(closed("KST_X10-0001A", 150u, 140u), k[i].closes);
            if (!k[i].closes) {
                /* As it was before that run: the servo that passed has no
                 * record, one at the failed run's values has it. */
                if (writes != 0) {
                    CHECK(session(&b) == NULL);
                }
                holds(session(&a), 150u, 140u, "KST00001.TXT");
            }
        }
    }
    /* A number tells the servo without a label. */
    memset(&l, 0, sizeof(l));
    servo_orig_read_t n = numbered("0012345", 150u, 140u);
    CHECK(run_fails(&n, 90u, 80u, "HITEC001.TXT"));
    CHECK(run_writes(&n, 100u, 95u, "HITEC002.TXT"));
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 0u);
}

/* A write that did not land, the panel started again: the record has a place
 * until a further servo needs one.  A servo like it read at the originals may
 * be another one, so nothing closes. */
TEST_CASE(a_record_whose_write_never_landed_gives_way_first)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r[SERVO_ORIG_MAX + 1u];
    for (unsigned i = 0u; i < SERVO_ORIG_MAX; ++i) {
        r[i] = servo((uint8_t)(i + 1u), 150u, 140u);
        if (i >= 3u && i <= 5u) {
            const uint16_t want[SERVO_ORIG_FIELDS] = { 90u, 80u, 90u, 210u };
            (void)session(&r[i]);
            CHECK(servo_orig_write(&l, &r[i], want));
            restart();
        } else {
            CHECK(run_fails(&r[i], 90u, 80u, ""));
        }
    }
    CHECK(session(&r[3]) == NULL);
    /* Read whole, then at the run's value: it had landed after all, and
     * another servo at the originals does not change that. */
    servo_orig_read_t seen = r[4];
    CHECK(session(&seen) == NULL);
    seen.now[0] = 90u;
    holds(session(&seen), 150u, 140u, "");
    CHECK(session(&r[4]) == NULL);
    const servo_orig_read_t twin = servo(1u, 150u, 140u);
    CHECK(session(&twin) == NULL);          /* of one that landed */
    CHECK_EQ(l.n, SERVO_ORIG_MAX);
    restart();
    servo_orig_read_t late = r[3];
    late.now[0] = 90u;
    r[SERVO_ORIG_MAX] = servo(SERVO_ORIG_MAX + 1u, 150u, 140u);
    CHECK(run_fails(&r[SERVO_ORIG_MAX], 90u, 80u, ""));
    CHECK_EQ(l.n, SERVO_ORIG_MAX);
    CHECK(session(&late) == NULL);
    holds(session(&r[0]), 150u, 140u, "");
    holds(session(&seen), 150u, 140u, "");
    late = r[5];                            /* never read: not the first */
    late.now[0] = 90u;
    holds(session(&late), 150u, 140u, "");
}

/* What a batch's row asks: the label's servo has nothing of a run left, over
 * a restart, for its own values, and until its next record. */
TEST_CASE(a_closed_record_is_told_by_its_label)
{
    for (int how = 0; how < 3; ++how) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = servo(1u, 150u, 140u);
        CHECK(run_writes(&r, 90u, 80u, "KST00001.TXT"));
        servo_orig_label(&l, "KST_X10-0001A");
        servo_orig_label(&l, "KST_X10-0002B");  /* the first one stays */
        servo_orig_end(&l, false, true, k_none);
        CHECK(!closed("KST_X10-0001A", 150u, 140u));
        (void)session(&r);
        if (how == 0) {             /* RESTORE */
            r.now[0] = 150u;
            r.now[1] = 140u;
            servo_orig_read(&l, &r);
        } else if (how == 1) {      /* a pass */
            CHECK(run_writes(&r, 70u, 60u, "KST00002.TXT"));
            servo_orig_label(&l, "KST_X10-0001A");
            servo_orig_end(&l, true, false, k_none);
        } else {                    /* one end by hand, then RESTORE */
            r.now[0] = 120u;
            servo_orig_read(&l, &r);
            r.now[1] = 140u;
            servo_orig_read(&l, &r);
            CHECK(closed("KST_X10-0001A", 120u, 140u));
        }
        restart();
        CHECK(closed("KST_X10-0001A", 150u, 140u));
        CHECK(!closed("KST_X10-0001A", 151u, 140u));
        CHECK(!closed("KST_X10-0002B", 150u, 140u));
        CHECK(!closed("", 150u, 140u));
        /* A new failed run on it: not whole any more. */
        r = servo(1u, 150u, 140u);
        CHECK(run_writes(&r, 90u, 80u, "KST00003.TXT"));
        servo_orig_label(&l, "KST_X10-0001A");
        CHECK(!closed("KST_X10-0001A", 150u, 140u));
        servo_orig_end(&l, false, true, k_none);
    }
}

/* Nobody is told whole who may not be: a record that gave way to a ninth
 * servo, and one of two alike with the same values before.  The ninth one
 * closed pushes the first out. */
TEST_CASE(only_a_servo_known_to_be_whole_is_told)
{
    char id[SERVO_ORIG_ID];
    memset(&l, 0, sizeof(l));
    for (unsigned i = 0u; i <= SERVO_ORIG_MAX; ++i) {
        servo_orig_read_t r = servo((uint8_t)(i + 1u), 150u, 140u);
        (void)snprintf(id, sizeof(id), "KST_X10-%04u", i);
        CHECK(run_writes(&r, 90u, 80u, ""));
        servo_orig_label(&l, id);
        servo_orig_end(&l, false, true, k_none);
    }
    CHECK(!closed("KST_X10-0000", 150u, 140u));
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = servo(1u, 150u, 140u), b = a;
    CHECK(run_writes(&a, 90u, 80u, ""));
    servo_orig_label(&l, "KST_X10-000A");
    servo_orig_end(&l, false, true, k_none);
    CHECK(run_writes(&b, 90u, 80u, ""));
    servo_orig_label(&l, "KST_X10-000B");
    servo_orig_end(&l, false, true, k_none);
    CHECK_EQ(l.n, 2u);
    (void)session(&b);
    b.now[0] = 150u;
    b.now[1] = 140u;
    servo_orig_read(&l, &b);
    CHECK_EQ(l.n, 1u);
    CHECK(!closed("KST_X10-000A", 150u, 140u));
    CHECK(!closed("KST_X10-000B", 150u, 140u));
    memset(&l, 0, sizeof(l));
    for (unsigned i = 0u; i <= SERVO_ORIG_DONE; ++i) {
        servo_orig_read_t r = servo((uint8_t)(i + 1u), 150u, 140u);
        (void)snprintf(id, sizeof(id), "KST_X10-%04u", i);
        CHECK(run_writes(&r, 90u, 80u, ""));
        servo_orig_label(&l, id);
        servo_orig_end(&l, true, false, k_none);
        CHECK(closed(id, 150u, 140u));
    }
    CHECK_EQ(l.done_n, SERVO_ORIG_DONE);
    CHECK(!closed("KST_X10-0000", 150u, 140u));
    CHECK(closed("KST_X10-0001", 150u, 140u));
}

/* The bytes: every record whole, the newest copy taken once, and nothing out
 * of bytes that are cut, changed anywhere or of another layout. */
TEST_CASE(only_whole_and_newer_bytes_are_taken)
{
    static uint8_t buf[SERVO_ORIG_BYTES], old[SERVO_ORIG_BYTES];
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = servo(1u, 150u, 140u);
    CHECK(run_fails(&r, 90u, 80u, "KST00001.TXT"));
    const size_t old_n = servo_orig_put(&l, old);
    servo_orig_read_t q = numbered("0012345", 50u, 40u);
    CHECK(run_writes(&q, 30u, 20u, "HITEC001.TXT"));
    servo_orig_label(&l, "HITEC-0001A");
    servo_orig_end(&l, true, false, k_none);
    q = numbered("0012345", 50u, 40u);
    static const int8_t k_side[2] = { 1, 0 };
    CHECK(run_writes(&q, 30u, 20u, "HITEC001.TXT"));
    servo_orig_end(&l, false, true, k_side);
    const servo_orig_list_t was = l;
    const size_t n = servo_orig_put(&l, buf);
    CHECK_EQ(n, 16u + 2u * 120u + 32u);
    CHECK_EQ(buf[4], 2u);           /* the layout */
    servo_orig_list_t got;
    memset(&got, 0, sizeof(got));
    CHECK(servo_orig_get(&got, old, old_n));
    CHECK_EQ(got.n, 1u);
    CHECK(servo_orig_get(&got, buf, sizeof(buf)));  /* a store of full size */
    CHECK_EQ(got.n, 2u);
    CHECK_EQ(memcmp(got.rec, was.rec, sizeof(got.rec)), 0);
    CHECK_EQ(got.done_n, 1u);
    CHECK_EQ(memcmp(got.done, was.done, sizeof(got.done)), 0);
    /* The same again, and the older one: the list stays as it is. */
    CHECK(!servo_orig_get(&got, buf, n));
    CHECK(!servo_orig_get(&got, old, old_n));
    CHECK_EQ(got.n, 2u);
    memset(&got, 0, sizeof(got));
    CHECK(!servo_orig_get(&got, NULL, 0u));
    for (size_t k = 0u; k < n; ++k) {
        CHECK(!servo_orig_get(&got, buf, k));
        for (unsigned bit = 0u; bit < 8u; ++bit) {
            buf[k] ^= (uint8_t)(1u << bit);
            CHECK(!servo_orig_get(&got, buf, n));
            buf[k] ^= (uint8_t)(1u << bit);
        }
    }
    memset(buf, 0xFF, sizeof(buf));
    CHECK(!servo_orig_get(&got, buf, sizeof(buf)));
    CHECK_EQ(got.n, 0u);
    /* An empty list is a newer one too: what closed does not come back. */
    memset(&l, 0, sizeof(l));
    l.seq = was.seq + 1u;
    CHECK_EQ(servo_orig_put(&l, buf), 16u);
    got = was;
    CHECK(servo_orig_get(&got, buf, sizeof(buf)));
    CHECK_EQ(got.n, 0u);
}

int main(void)
{
    RUN(failed_runs_in_a_row_keep_the_first_values);
    RUN(a_restart_inside_a_run_keeps_the_values);
    RUN(a_run_that_passes_or_wrote_nothing_closes_its_record);
    RUN(a_person_corrects_one_field);
    RUN(the_pulses_count_as_the_ends_do);
    RUN(another_servo_of_the_model_leaves_the_record);
    RUN(a_twin_that_passed_changes_no_record);
    RUN(two_alike_with_other_values_before_are_a_conflict);
    RUN(the_closer_record_is_taken);
    RUN(a_number_tells_the_servo);
    RUN(another_register_changed_by_a_person);
    RUN(the_ninth_servo_takes_the_oldest_ones_place);
    RUN(a_write_cut_between_two_registers_keeps_the_originals);
    RUN(an_open_write_offers_nothing_to_another_servo);
    RUN(an_open_write_leaves_what_it_can_and_no_more);
    RUN(two_that_cannot_be_told_apart_both_stay_known);
    RUN(a_leftover_is_never_taken_for_an_original);
    RUN(a_hitec_write_nobody_saw_end_keeps_the_originals);
    RUN(the_read_back_is_what_a_run_left);
    RUN(a_pass_closes_the_record_of_a_servo_it_knows);
    RUN(a_record_whose_write_never_landed_gives_way_first);
    RUN(a_closed_record_is_told_by_its_label);
    RUN(only_a_servo_known_to_be_whole_is_told);
    RUN(only_whole_and_newer_bytes_are_taken);
    return test_summary("servo_orig");
}
