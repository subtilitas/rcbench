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
    /* It passes: closed, whoever opened it. */
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 0u);
}

/* A person sets one end: it is that field's own from then on; the other
 * keeps the value before the run, through a further failed run. */
TEST_CASE(a_person_corrects_one_field)
{
    for (unsigned f = 0u; f < 2u; ++f) {
        for (int seen = 0; seen < 2; ++seen) {
            memset(&l, 0, sizeof(l));
            servo_orig_read_t r = servo(1u, 150u, 140u);
            CHECK(run_fails(&r, 90u, 80u, "KST00001.TXT"));
            if (seen != 0) {
                (void)session(&r);
            }
            r.now[f] = 120u;
            if (seen != 0) {
                servo_orig_read(&l, &r);
            }
            const servo_orig_t *o = session(&r);
            holds(o, f == 0u ? 120u : 150u, f == 1u ? 120u : 140u,
                  "KST00001.TXT");
            CHECK(run_fails(&r, 60u, 50u, "KST00002.TXT"));
            holds(session(&r), f == 0u ? 120u : 150u, f == 1u ? 120u : 140u,
                  "KST00001.TXT");
            /* The other as well: nothing of a run is left. */
            (void)session(&r);
            r.now[0] = 131u;
            r.now[1] = 132u;
            servo_orig_read(&l, &r);
            CHECK(servo_orig_of(&l) == NULL);
            /* Not seen in the session that read the run's values, it could
             * have been another servo: the first record stays whole. */
            CHECK_EQ(l.n, seen != 0 ? 0u : 1u);
            if (seen == 0) {
                r.now[0] = 90u;
                r.now[1] = 80u;
                holds(session(&r), 150u, 140u, "KST00001.TXT");
            }
        }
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
    CHECK(session(&b) != NULL);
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
    CHECK(session(&r) != NULL);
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

/** @brief Whether the servo labelled @p id is told whole for @p a and @p b. */
static bool closed(const char *id, uint16_t a, uint16_t b)
{
    const uint16_t v[2] = { a, b };
    return servo_orig_closed(&l, id, v);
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
            servo_orig_label(&l, "KST_X10-0009Z");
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
    CHECK_EQ(n, 16u + 2u * 112u + 32u);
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
    RUN(a_closed_record_is_told_by_its_label);
    RUN(only_a_servo_known_to_be_whole_is_told);
    RUN(only_whole_and_newer_bytes_are_taken);
    return test_summary("servo_orig");
}
