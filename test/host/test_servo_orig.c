/**
 * @file
 * @brief The records of what servos held before a failed run
 *         (shared/servo/servo_orig.c).
 *
 * The screens' side is test_kst_panel_orig.c, runs drawn at random are
 * test_servo_orig_rand.c.
 *
 *
 * The failures this is about: a servo known by its number or its label
 * loses the values from before the first failed run, or gets another
 * servo's; a record that goes without a RESTORE, a PASS or a person; an
 * order that puts a later run's values above the first one's.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "greatest.h"
#include "servo_limrun.h"
#include "servo_orig.h"

static servo_orig_list_t l;
static const int8_t k_none[2] = { -1, -1 };

/** @brief A KST servo with the label @p id, its pulses 1125 and 2625. */
static servo_orig_read_t kst(const char *id, uint16_t left, uint16_t right)
{
    servo_orig_read_t r;
    memset(&r, 0, sizeof(r));
    r.who.family = SERVO_LIMRUN_FAM_KST;
    (void)snprintf(r.who.id, sizeof(r.who.id), "%s", id);
    r.now[0] = left;
    r.now[1] = right;
    r.now[2] = 1125u;
    r.now[3] = 2625u;
    return r;
}

/** @brief A classic Hitec servo with the serial number @p unit. */
static servo_orig_read_t classic(const char *unit, uint16_t left,
                                 uint16_t right)
{
    servo_orig_read_t r = kst("", left, right);
    r.who.family = SERVO_LIMRUN_FAM_HITEC_C;
    r.now[2] = r.now[3] = 0u;
    (void)snprintf(r.who.unit, sizeof(r.who.unit), "%s", unit);
    (void)snprintf(r.who.model, sizeof(r.who.model), "HS-7940");
    return r;
}

/** @brief A run on @p r that writes the two ends, reads them back and ends. */
static void run_to(servo_orig_read_t *r, uint16_t left, uint16_t right,
                   bool passed, const char *file)
{
    uint16_t want[SERVO_ORIG_FIELDS];
    memcpy(want, r->now, sizeof(want));
    want[0] = left;
    want[1] = right;
    servo_orig_write(&l, r, want, 0u);
    servo_orig_file(&l, file);
    memcpy(r->now, want, sizeof(want));
    servo_orig_landed(&l, r->now);
    servo_orig_end(&l, passed, !passed, k_none);
}

/** @brief The servo's own record has these two ends. */
static void own_is(const servo_orig_read_t *r, uint16_t left, uint16_t right)
{
    const servo_orig_t *o = servo_orig_of(&l, r);
    CHECK(o != NULL);
    if (o != NULL) {
        CHECK_EQ(o->value[0], left);
        CHECK_EQ(o->value[1], right);
    }
}

/** @brief The list as @p r gets it: the files, a space between two. */
static const char *files(const servo_orig_read_t *r)
{
    static char b[SERVO_ORIG_MAX * SERVO_ORIG_FILE];
    uint8_t at[SERVO_ORIG_MAX];
    const unsigned n = servo_orig_order(&l, r, at);
    b[0] = '\0';
    for (unsigned k = 0u; k < n; ++k) {
        const size_t u = strlen(b);
        (void)snprintf(&b[u], sizeof(b) - u, "%s%s", k != 0u ? " " : "",
                       l.rec[at[k]].file);
    }
    return b;
}

/* A label or a serial number: failed runs in a row keep the first values,
 * the first file and one record; a PASS closes it. */
TEST_CASE(a_known_servo_keeps_the_first_values)
{
    for (int c = 0; c < 2; ++c) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = c == 0 ? kst("SRV-1", 150u, 140u)
                                     : classic("0000123", 150u, 140u);
        run_to(&r, 90u, 80u, false, "A");
        run_to(&r, 70u, 60u, false, "B");
        run_to(&r, 50u, 40u, false, "C");
        CHECK_EQ(l.n, 1u);
        own_is(&r, 150u, 140u);
        CHECK_STR_EQ(l.rec[0].file, "A");
        CHECK_EQ(l.rec[0].left[0], 50u);
        servo_orig_read_t other = c == 0 ? kst("SRV-2", 50u, 40u)
                                         : classic("0000124", 50u, 40u);
        CHECK(servo_orig_of(&l, &other) == NULL);
        CHECK(!servo_orig_fits(&l.rec[0], &other));
        run_to(&other, 30u, 30u, true, "D");
        CHECK_EQ(l.n, 1u);
        run_to(&r, 45u, 45u, true, "E");
        CHECK_EQ(l.n, 0u);
    }
}

/* A label set on another servo since, one of another maker or model: the
 * record under its id is not that servo's. */
TEST_CASE(a_label_moved_to_another_model_owns_nothing)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("SRV-1", 150u, 140u);
    run_to(&r, 90u, 80u, false, "A");
    servo_orig_read_t other = classic("0000123", 90u, 80u);
    (void)snprintf(other.who.id, sizeof(other.who.id), "SRV-1");
    CHECK(servo_orig_of(&l, &other) == NULL);
    CHECK_STR_EQ(files(&other), "");
    run_to(&other, 30u, 30u, true, "B");
    CHECK_EQ(l.n, 1u);
}

/* Two records fit the values read: neither is put first, the newest stands
 * on top as in any list.  With one of them gone the other one is first. */
TEST_CASE(two_that_fit_leave_the_order_as_it_is)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = kst("", 150u, 140u), b = kst("", 130u, 120u);
    servo_orig_read_t c = kst("", 145u, 145u);
    run_to(&a, 90u, 80u, false, "A");
    run_to(&b, 90u, 80u, false, "B");
    run_to(&c, 60u, 60u, false, "C");
    CHECK_STR_EQ(files(&a), "C B A");
    servo_orig_drop(&l, l.rec[1].no);
    CHECK_STR_EQ(files(&a), "A C");
}

/* The first run had no card, the second one saves a file: that file holds
 * what the first run left, and is not the record's. */
TEST_CASE(a_later_runs_file_is_not_the_records)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("SRV-1", 150u, 140u);
    run_to(&r, 90u, 80u, false, "");
    run_to(&r, 70u, 60u, false, "B");
    CHECK_EQ(l.n, 1u);
    CHECK_STR_EQ(l.rec[0].file, "");
    own_is(&r, 150u, 140u);
}

/* A run that finds nothing to write and passes closes the servo's own
 * record as one that wrote does, and another servo's not. */
TEST_CASE(a_pass_without_a_write_closes_its_own_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("SRV-1", 150u, 140u);
    run_to(&r, 90u, 80u, false, "A");
    const servo_orig_read_t other = kst("SRV-2", 90u, 80u);
    servo_orig_begin(&l, &other);
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 1u);
    servo_orig_begin(&l, &r);
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 0u);
}

/* The label set after the first run, a PASS between two failures: the last
 * record is right about itself, and the first one stays, for no PASS of a
 * servo known to be its own came. */
TEST_CASE(a_label_set_late_has_its_own_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("", 150u, 150u);
    run_to(&r, 90u, 80u, false, "A");
    (void)snprintf(r.who.id, sizeof(r.who.id), "SRV-1");
    run_to(&r, 87u, 95u, true, "B");
    CHECK_EQ(l.n, 1u);
    run_to(&r, 70u, 60u, false, "C");
    CHECK_EQ(l.n, 2u);
    own_is(&r, 87u, 95u);
    CHECK_STR_EQ(servo_orig_of(&l, &r)->file, "C");
    CHECK_STR_EQ(files(&r), "C A");
}

/* A run fails, values are set by hand, and a run fails again: each has its
 * record, for a label as for a number, and the later one is offered.  Its
 * values typed over again, none is; both stay in the list, the own ones
 * first.  A PASS closes every record of a number, and of a label the ones that
 * fitted as it began. */
TEST_CASE(values_set_by_hand_get_a_record_of_their_own)
{
    for (int c = 0; c < 2; ++c) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = c == 0 ? kst("SRV-1", 150u, 150u)
                                     : classic("0000123", 150u, 150u);
        run_to(&r, 90u, 80u, false, "A");
        r.now[0] = 120u;
        r.now[1] = 121u;
        CHECK(servo_orig_of(&l, &r) == NULL);
        CHECK_EQ(servo_orig_sure(&l.rec[0], &r), c == 1);
        run_to(&r, 70u, 60u, false, "B");
        CHECK_EQ(l.n, 2u);
        own_is(&r, 120u, 121u);
        CHECK_STR_EQ(files(&r), "B A");
        run_to(&r, 50u, 40u, false, "C");       /* it joins B */
        CHECK_EQ(l.n, 2u);
        own_is(&r, 120u, 121u);
        r.now[0] = 33u;
        CHECK(servo_orig_of(&l, &r) == NULL);
        servo_orig_read_t x = c == 0 ? kst("", 11u, 12u)
                                     : classic("", 11u, 12u);
        run_to(&x, 20u, 21u, false, "X");
        CHECK_STR_EQ(files(&r), "B A X");       /* the own ones first */
        CHECK_STR_EQ(files(&x), "X B A");
        /* Another label's record is the newest, and stands last. */
        servo_orig_read_t y = kst("SRV-2", 13u, 14u);
        y.who.family = r.who.family;
        memcpy(y.who.model, r.who.model, sizeof(y.who.model));
        if (c == 0) {
            run_to(&y, 22u, 23u, false, "Y");
            CHECK_STR_EQ(files(&r), "B A X Y");
            servo_orig_drop(&l, l.rec[l.n - 1u].no);
        }
        r.now[0] = 50u;
        run_to(&r, 45u, 45u, true, "D");
        CHECK_EQ(l.n, c == 0 ? 2u : 1u);
        CHECK_STR_EQ(l.rec[0].file, c == 0 ? "A" : "X");
    }
}

/* Servo A's label sits on servo B: nothing of A's is offered by itself, B's
 * failed run has a record of its own, and B's PASS closes none of A's. */
TEST_CASE(a_label_on_the_wrong_servo_offers_nothing)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = kst("SRV-1", 150u, 150u);
    run_to(&a, 90u, 80u, false, "A");
    servo_orig_read_t b = kst("SRV-1", 101u, 102u);
    CHECK(servo_orig_of(&l, &b) == NULL);
    CHECK(!servo_orig_sure(&l.rec[0], &b));
    uint16_t w[2];
    servo_orig_wide(&l, &b, w);
    CHECK_EQ(w[0], 0u);
    run_to(&b, 60u, 61u, true, "P");
    CHECK_EQ(l.n, 1u);
    run_to(&b, 40u, 41u, false, "B");
    CHECK_EQ(l.n, 2u);
    own_is(&b, 60u, 61u);
    own_is(&a, 150u, 150u);
    run_to(&b, 30u, 31u, true, "Q");
    CHECK_EQ(l.n, 1u);
    own_is(&a, 150u, 150u);
    /* What A's run left is typed into B: it fits, and is offered. */
    b.now[0] = 90u;
    b.now[1] = 80u;
    own_is(&b, 150u, 150u);
}

/* A RESTORE is cut between two registers.  The servo fits the record it came
 * from, which RESTORE offers again, and a run that fails then joins it: the
 * mix is nobody's own.  Another record does not take it. */
TEST_CASE(a_cut_restore_stays_with_its_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("SRV-1", 150u, 150u);
    run_to(&r, 93u, 86u, false, "A");
    servo_orig_restoring(&l, 0u, r.now);        /* none picked */
    servo_orig_restoring(&l, 77u, r.now);
    CHECK_EQ(l.rec[0].sent[0], 93u);
    servo_orig_restoring(&l, l.rec[0].no, r.now);
    own_is(&r, 150u, 150u);                     /* nothing landed */
    r.now[1] = 150u;
    own_is(&r, 150u, 150u);
    run_to(&r, 70u, 60u, false, "B");
    CHECK_EQ(l.n, 1u);
    own_is(&r, 150u, 150u);
    CHECK_STR_EQ(l.rec[0].file, "A");
    servo_orig_restoring(&l, l.rec[0].no, r.now);
    r.now[0] = r.now[1] = 150u;
    own_is(&r, 150u, 150u);                     /* whole, not read yet */
    servo_orig_restored(&l, l.rec[0].no);
    CHECK_EQ(l.n, 0u);
}

/* A run reads its servo and stops before a write: the records a PASS of it
 * would have closed stay, and the next run notes its own. */
TEST_CASE(a_run_stopped_before_its_write_closes_nothing)
{
    for (int c = 0; c < 2; ++c) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = c == 0 ? kst("SRV-1", 150u, 140u)
                                     : classic("0000123", 150u, 140u);
        run_to(&r, 90u, 80u, false, "A");
        const servo_orig_t was = l.rec[0];
        servo_orig_begin(&l, &r);
        servo_orig_end(&l, false, false, k_none);
        CHECK_EQ(l.n, 1u);
        CHECK_EQ(memcmp(&l.rec[0], &was, sizeof(was)), 0);
        servo_orig_read_t x = c == 0 ? kst("SRV-2", 90u, 80u)
                                     : classic("0000124", 90u, 80u);
        servo_orig_begin(&l, &x);
        servo_orig_end(&l, true, false, k_none);
        CHECK_EQ(l.n, 1u);              /* nothing noted is left over */
    }
}

/* The number tells the servo; the label comes with a later run that joins
 * the record, and a batch's row is told by it.  Another label on that servo
 * changes nothing. */
TEST_CASE(a_late_label_goes_to_the_record_of_the_number)
{
    static const uint16_t k_was[2] = { 150u, 140u };
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = classic("0000123", 150u, 140u);
    run_to(&r, 90u, 80u, false, "A");
    CHECK_STR_EQ(l.rec[0].who.id, "");
    (void)snprintf(r.who.id, sizeof(r.who.id), "HIT-1");
    own_is(&r, 150u, 140u);
    run_to(&r, 70u, 60u, false, "B");
    CHECK_EQ(l.n, 1u);
    CHECK_STR_EQ(l.rec[0].who.id, "HIT-1");
    (void)snprintf(r.who.id, sizeof(r.who.id), "HIT-2");
    own_is(&r, 150u, 140u);
    run_to(&r, 50u, 40u, false, "C");
    CHECK_EQ(l.n, 1u);
    CHECK_STR_EQ(l.rec[0].who.id, "HIT-1");
    run_to(&r, 45u, 45u, true, "D");
    CHECK_EQ(l.n, 0u);
    CHECK(servo_orig_closed(&l, "HIT-1", k_was));
}

/* The list is full, and the oldest record has the number of the servo that
 * runs: it gives its place, and the PASS closes it all the same.  A FAIL that
 * sent nothing brings it back. */
TEST_CASE(a_pass_closes_the_record_that_gave_its_place)
{
    static const uint16_t k_want[SERVO_ORIG_FIELDS] = { 10u, 11u, 0u, 0u };
    for (int c = 0; c < 2; ++c) {
        memset(&l, 0, sizeof(l));
        servo_orig_read_t r = classic("7", 150u, 140u);
        run_to(&r, 90u, 80u, false, "A");
        for (unsigned k = 0u; k < 7u; ++k) {
            servo_orig_read_t x = classic("", (uint16_t)(100u + k), 99u);
            run_to(&x, 20u, (uint16_t)(30u + k), false, "X");
        }
        r.now[0] = 120u;                    /* by hand */
        if (c == 0) {
            run_to(&r, 45u, 45u, true, "P");
            CHECK_EQ(l.n, 7u);
        } else {
            servo_orig_write(&l, &r, k_want, 0u);
            servo_orig_end(&l, false, false, k_none);
            CHECK_EQ(l.n, 8u);
        }
        CHECK_STR_EQ(l.rec[0].file, c == 0 ? "X" : "A");
    }
}

/* No label and no number: "" is none's, so nobody owns the record, a twin's
 * PASS closes nothing, and each failed run has its own. */
TEST_CASE(without_a_label_nobody_owns_a_record)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = kst("", 150u, 140u);
    run_to(&a, 90u, 80u, false, "A");
    CHECK(servo_orig_of(&l, &a) == NULL);
    servo_orig_read_t twin = kst("", 90u, 80u);
    run_to(&twin, 70u, 60u, true, "B");
    CHECK_EQ(l.n, 1u);
    CHECK_STR_EQ(l.rec[0].file, "A");
    servo_orig_begin(&l, &twin);
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 1u);
}

/* A row of runs, each reading what the one before left: the first one
 * stands on top, a later one says which it is after.  Another servo's record
 * comes after the row that fits. */
TEST_CASE(the_first_of_a_row_stands_above_the_later)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = kst("", 150u, 140u);
    run_to(&a, 90u, 80u, false, "A");
    servo_orig_read_t b = kst("", 120u, 121u);
    run_to(&b, 101u, 102u, false, "B");
    run_to(&a, 70u, 60u, false, "C");
    run_to(&a, 50u, 40u, false, "D");
    CHECK_STR_EQ(files(&a), "A C D B");
    CHECK_STR_EQ(files(&b), "B A C D");
    CHECK_EQ(servo_orig_after(&l, 0u), -1);
    CHECK_EQ(servo_orig_after(&l, 1u), -1);
    CHECK_EQ(servo_orig_after(&l, 2u), 0);
    CHECK_EQ(servo_orig_after(&l, 3u), 2);
    /* One that nobody fits: the newest row first. */
    const servo_orig_read_t none = kst("", 33u, 34u);
    CHECK_STR_EQ(files(&none), "A C D B");
    /* Two that left the same: which one it is after is not said, and none
     * stands on top. */
    servo_orig_read_t c = kst("", 130u, 131u);
    run_to(&c, 50u, 40u, false, "E");
    const servo_orig_read_t same = kst("", 50u, 40u);
    CHECK_STR_EQ(files(&same), "E A C D B");
    run_to(&c, 20u, 21u, false, "F");
    CHECK_EQ(servo_orig_after(&l, 5u), -1);
    /* A Hitec servo has none of these. */
    const servo_orig_read_t h = classic("", 50u, 40u);
    CHECK_STR_EQ(files(&h), "");
}

/* A record left later than another one was opened is not before it. */
TEST_CASE(a_record_is_after_an_earlier_write_alone)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = kst("SRV-1", 150u, 140u);
    run_to(&a, 90u, 80u, false, "A");
    servo_orig_read_t b = kst("", 70u, 60u);
    run_to(&b, 50u, 40u, false, "B");
    run_to(&a, 70u, 60u, false, "C");   /* into A: what B read, later */
    CHECK_EQ(l.n, 2u);
    CHECK_EQ(servo_orig_after(&l, 1u), -1);
}

/* The 25% count on the widest ends of the row, also past the first record;
 * another label's do not count, and an offer has the record's own values. */
TEST_CASE(the_widest_ends_stay_known_through_a_row)
{
    uint16_t w[2];
    memset(&l, 0, sizeof(l));
    servo_orig_read_t a = kst("", 150u, 100u);
    servo_orig_wide(&l, &a, w);
    CHECK_EQ(w[0], 0u);
    run_to(&a, 90u, 120u, false, "A");
    run_to(&a, 70u, 60u, false, "B");
    servo_orig_drop(&l, l.rec[0].no);
    CHECK_EQ(l.rec[0].value[0], 90u);
    servo_orig_wide(&l, &a, w);
    CHECK_EQ(w[0], 150u);
    CHECK_EQ(w[1], 120u);
    servo_orig_read_t twin = kst("", 71u, 60u);
    servo_orig_wide(&l, &twin, w);
    CHECK_EQ(w[0], 0u);
    (void)snprintf(l.rec[0].who.id, sizeof(l.rec[0].who.id), "SRV-1");
    servo_orig_wide(&l, &a, w);
    CHECK_EQ(w[0], 150u);               /* no label: it may be */
    (void)snprintf(a.who.id, sizeof(a.who.id), "SRV-2");
    servo_orig_wide(&l, &a, w);
    CHECK_EQ(w[0], 0u);
    CHECK_STR_EQ(files(&a), "B");       /* in the list all the same */
}

/** @brief Whether record 0 fits a KST servo at these four. */
static bool fits(uint16_t a, uint16_t b, uint16_t lo, uint16_t up)
{
    servo_orig_read_t r = kst("", a, b);
    r.now[2] = lo;
    r.now[3] = up;
    return servo_orig_fits(&l.rec[0], &r);
}

/* A write nobody saw end: PULSE LOWER and UPPER lie in 07, 08 and 09, and
 * each of the three holds the old or the new.  An end has one register. */
TEST_CASE(a_cut_write_fits_by_its_registers)
{
    static const uint16_t k_want[SERVO_ORIG_FIELDS] = { 150u, 140u, 0x4E2u, 0x9C4u };
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("", 150u, 140u);      /* 0x465, 0xA41 */
    servo_orig_write(&l, &r, k_want, 0u);
    servo_orig_end(&l, false, true, k_none);
    CHECK(fits(150u, 140u, 0x465u, 0xA41u));
    CHECK(fits(150u, 140u, 0x4E2u, 0x9C4u));
    CHECK(fits(150u, 140u, 0x4E2u, 0xA41u));        /* 07 alone */
    CHECK(fits(150u, 140u, 0x465u, 0xAC4u));        /* 08 alone */
    CHECK(fits(150u, 140u, 0x465u, 0x941u));        /* 09 alone */
    CHECK(!fits(150u, 140u, 0x466u, 0xA41u));
    CHECK(!fits(150u, 140u, 0x465u, 0xA42u));
    CHECK(!fits(150u, 140u, 0x565u, 0xA41u));
    CHECK(!fits(150u, 140u, 0x4E2u, 0x8C4u));
    CHECK(!fits(151u, 140u, 0x465u, 0xA41u));
    /* 09 is one register: both upper halves are the old or the new. */
    static const uint16_t k_both[SERVO_ORIG_FIELDS] = { 150u, 140u, 0x5E2u, 0x9C4u };
    memset(&l, 0, sizeof(l));
    servo_orig_write(&l, &r, k_both, 0u);
    CHECK(fits(150u, 140u, 0x5E2u, 0x9C4u));
    CHECK(fits(150u, 140u, 0x565u, 0x941u));
    CHECK(!fits(150u, 140u, 0x565u, 0xA41u));
    CHECK(!fits(150u, 140u, 0x465u, 0x941u));
    /* The ends of a write that was cut: each the old or the new. */
    static const uint16_t k_ends[SERVO_ORIG_FIELDS] = { 90u, 80u, 0x465u, 0xA41u };
    memset(&l, 0, sizeof(l));
    servo_orig_write(&l, &r, k_ends, 0u);
    CHECK(fits(90u, 140u, 0x465u, 0xA41u));
    CHECK(fits(150u, 80u, 0x465u, 0xA41u));
    CHECK(!fits(91u, 80u, 0x465u, 0xA41u));
    r.now[0] = 90u;
    servo_orig_landed(&l, r.now);                   /* seen: that one alone */
    CHECK(fits(90u, 140u, 0x465u, 0xA41u));
    CHECK(!fits(90u, 80u, 0x465u, 0xA41u));
}

/* A Hitec end reads one beside the value sent at times; once it was read it
 * is that value. */
TEST_CASE(a_hitec_end_fits_one_beside)
{
    static const uint16_t k_want[SERVO_ORIG_FIELDS] = { 90u, 140u, 0u, 0u };
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = classic("", 150u, 140u);
    servo_orig_write(&l, &r, k_want, 0u);
    r.now[0] = 91u;
    CHECK(servo_orig_fits(&l.rec[0], &r));
    r.now[0] = 92u;
    CHECK(!servo_orig_fits(&l.rec[0], &r));
    r.now[0] = 91u;
    r.now[1] = 141u;                    /* not written */
    CHECK(!servo_orig_fits(&l.rec[0], &r));
    r.now[1] = 140u;
    servo_orig_landed(&l, r.now);
    r.now[0] = 90u;
    CHECK(!servo_orig_fits(&l.rec[0], &r));
    /* Another NEUTRAL or DIRECTION: the ends count from another origin, and
     * a turned DIRECTION swaps the widest. */
    r.now[0] = 91u;
    CHECK(servo_orig_fits(&l.rec[0], &r));
    r.who.mid = 1500u;
    CHECK(!servo_orig_fits(&l.rec[0], &r));
    r.who.mid = 0u;
    r.who.cw = true;
    CHECK(!servo_orig_fits(&l.rec[0], &r));
    (void)snprintf(r.who.unit, sizeof(r.who.unit), "7");
    (void)snprintf(l.rec[0].who.unit, sizeof(l.rec[0].who.unit), "7");
    uint16_t w[2];
    servo_orig_wide(&l, &r, w);
    CHECK_EQ(w[0], 140u);
    CHECK_EQ(w[1], 150u);
}

/* Nothing sent: a record opened for it goes, one there before is as it was. */
TEST_CASE(a_run_that_sent_nothing_leaves_nothing)
{
    static const uint16_t k_want[SERVO_ORIG_FIELDS] = { 10u, 11u, 1125u, 2625u };
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("SRV-1", 150u, 140u);
    servo_orig_write(&l, &r, k_want, 0u);
    servo_orig_end(&l, false, false, k_none);
    CHECK_EQ(l.n, 0u);
    CHECK_EQ(l.done_n, 0u);
    run_to(&r, 90u, 80u, false, "A");
    const servo_orig_t was = l.rec[0];
    servo_orig_write(&l, &r, k_want, 0u);
    CHECK_EQ(l.rec[0].sent[0], 10u);
    servo_orig_end(&l, false, false, k_none);
    CHECK_EQ(memcmp(&l.rec[0], &was, sizeof(was)), 0);
    /* A run that wrote nothing and failed changes nothing either. */
    servo_orig_end(&l, false, false, k_none);
    servo_orig_end(&l, true, false, k_none);
    CHECK_EQ(l.n, 1u);
}

/* The ninth failed run takes the oldest one's place, and nothing else does. */
TEST_CASE(nine_failed_runs_keep_the_last_eight)
{
    memset(&l, 0, sizeof(l));
    for (unsigned k = 0u; k < 9u; ++k) {
        char name[8];
        servo_orig_read_t r = kst("", (uint16_t)(100u + k), 140u);
        (void)snprintf(name, sizeof(name), "%u", k + 1u);
        run_to(&r, (uint16_t)(50u + k), 60u, false, name);
        CHECK_EQ(l.n, k < 8u ? k + 1u : 8u);
    }
    servo_orig_read_t r = kst("", 33u, 34u);
    CHECK_STR_EQ(files(&r), "9 8 7 6 5 4 3 2");
    /* A run that passes, or that sends nothing, pushes none out. */
    run_to(&r, 20u, 21u, true, "P");
    CHECK_STR_EQ(files(&r), "9 8 7 6 5 4 3 2");
    static const uint16_t k_want[SERVO_ORIG_FIELDS] = { 10u, 11u, 1125u, 2625u };
    servo_orig_write(&l, &r, k_want, 0u);
    CHECK_STR_EQ(l.rec[0].file, "3");
    servo_orig_end(&l, false, false, k_none);
    CHECK_STR_EQ(files(&r), "9 8 7 6 5 4 3 2");
}

/* RESTORE and a PASS are told to a batch's row, DISMISS and a ninth servo
 * are not; a new record of the servo takes it back. */
TEST_CASE(a_closed_record_is_told_by_its_label)
{
    static const uint16_t k_was[2] = { 150u, 140u };
    static const uint16_t k_not[2] = { 150u, 141u };
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst("SRV-1", 150u, 140u);
    run_to(&r, 90u, 80u, false, "A");
    CHECK(!servo_orig_closed(&l, "SRV-1", k_was));
    servo_orig_restored(&l, l.rec[0].no);
    CHECK_EQ(l.n, 0u);
    CHECK(servo_orig_closed(&l, "SRV-1", k_was));
    CHECK(!servo_orig_closed(&l, "SRV-1", k_not));
    CHECK(!servo_orig_closed(&l, "SRV-2", k_was));
    r = kst("SRV-1", 150u, 140u);
    run_to(&r, 90u, 80u, false, "B");
    CHECK(!servo_orig_closed(&l, "SRV-1", k_was));
    servo_orig_drop(&l, l.rec[0].no);
    CHECK_EQ(l.n, 0u);
    CHECK(!servo_orig_closed(&l, "SRV-1", k_was));
    servo_orig_drop(&l, 0u);
    servo_orig_drop(&l, 77u);
    /* Without a label nothing is told: "" is no servo. */
    r = kst("", 150u, 140u);
    run_to(&r, 90u, 80u, false, "C");
    servo_orig_restored(&l, l.rec[0].no);
    CHECK(!servo_orig_closed(&l, "", k_was));
    /* The last eight are known. */
    for (unsigned k = 0u; k < 9u; ++k) {
        char id[8];
        (void)snprintf(id, sizeof(id), "S%u", k);
        r = kst(id, 150u, 140u);
        run_to(&r, 90u, 80u, true, "D");
    }
    CHECK(!servo_orig_closed(&l, "S0", k_was));
    CHECK(servo_orig_closed(&l, "S1", k_was));
    CHECK(servo_orig_closed(&l, "S8", k_was));
}

/* The bytes: whole, newer and of this layout, or none. */
TEST_CASE(only_whole_and_newer_bytes_are_taken)
{
    static const int8_t k_side[2] = { 1, 0 };
    uint8_t buf[SERVO_ORIG_BYTES], two[SERVO_ORIG_BYTES];
    memset(&l, 0, sizeof(l));
    for (unsigned k = 0u; k < SERVO_ORIG_MAX; ++k) {
        servo_orig_read_t r = classic("0000123", 150u, (uint16_t)(140u + k));
        r.who.unit[0] = (char)('1' + k);
        r.who.mid = 1500u;
        r.who.cw = true;
        (void)snprintf(r.who.id, sizeof(r.who.id), "S%u", k);
        run_to(&r, 1u, 2u, true, "P");
        r.now[0] = 150u;
        const uint16_t want[SERVO_ORIG_FIELDS] = { 90u, 80u, 0u, 0u };
        servo_orig_write(&l, &r, want, 1797000000u);
        servo_orig_file(&l, "HITEC001.TXT");
        servo_orig_file(&l, "SECOND.TXT");
        servo_orig_end(&l, false, true, k_side);
    }
    /* Eight closed ones beside them. */
    for (unsigned k = 0u; k < SERVO_ORIG_DONE; ++k) {
        (void)snprintf(l.done[k].id, sizeof(l.done[k].id), "D%u", k);
        l.done[k].value[1] = (uint16_t)k;
        l.done[k].neutral = (uint16_t)(3400u + k);
    }
    l.done_n = SERVO_ORIG_DONE;
    const size_t n = servo_orig_put(&l, buf);
    CHECK_EQ(n, SERVO_ORIG_BYTES);
    CHECK_EQ(buf[4], 4u);               /* the layout */
    servo_orig_list_t to;
    memset(&to, 0, sizeof(to));
    CHECK(servo_orig_get(&to, buf, n));
    CHECK_EQ(to.n, l.n);
    CHECK_EQ(memcmp(to.rec, l.rec, sizeof(l.rec)), 0);
    CHECK_EQ(memcmp(to.done, l.done, sizeof(l.done)), 0);
    CHECK_STR_EQ(to.rec[0].file, "HITEC001.TXT");
    CHECK_EQ(to.rec[0].when, 1797000000u);
    CHECK_EQ(to.rec[0].side[0], 1);
    CHECK(!servo_orig_get(&to, buf, n));            /* no newer */
    CHECK(servo_orig_same(buf, n, buf, n));
    ++l.seq;
    CHECK_EQ(servo_orig_put(&l, two), n);
    CHECK(servo_orig_same(buf, n, two, n));         /* the count alone */
    CHECK(!servo_orig_same(buf, n, two, n - 1u));
    l.rec[3].left[1] ^= 1u;
    (void)servo_orig_put(&l, two);
    CHECK(!servo_orig_same(buf, n, two, n));
    CHECK(!servo_orig_same(buf, n, two, 0u));
    for (size_t k = 0u; k < n; ++k) {
        memset(&to, 0, sizeof(to));
        buf[k] ^= 0x10u;
        CHECK(!servo_orig_get(&to, buf, n));
        CHECK_EQ(to.n, 0u);
        buf[k] ^= 0x10u;
        if (k < 16u || k > n - 5u) {
            CHECK(!servo_orig_get(&to, buf, k));
        }
    }
    CHECK(!servo_orig_get(&to, NULL, 0u));
}

/** @brief A KST servo with the label @p id and the NEUTRAL @p mid. */
static servo_orig_read_t kst_mid(const char *id, uint16_t mid)
{
    servo_orig_read_t r = kst(id, 150u, 150u);
    r.now[SERVO_ORIG_F_NEUTRAL] = mid;
    return r;
}

/** @brief FINE CENTER writes @p to into @p r and reads it back. */
static void center_to(servo_orig_read_t *r, uint16_t to)
{
    uint16_t want[SERVO_ORIG_FIELDS];
    memcpy(want, r->now, sizeof(want));
    want[SERVO_ORIG_F_NEUTRAL] = to;
    servo_orig_write(&l, r, want, 0u);
    memcpy(r->now, want, sizeof(want));
    servo_orig_landed(&l, r->now);
}

/* FINE CENTER's record: gone once accepted or never sent, kept otherwise, and
 * the first NEUTRAL of two writes. */
TEST_CASE(a_new_center_has_a_record_until_it_is_accepted)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst_mid("A", 3455u);
    center_to(&r, 3425u);
    center_to(&r, 3400u);
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 3455u);
    CHECK_EQ(l.rec[0].left[SERVO_ORIG_F_NEUTRAL], 3400u);
    servo_orig_end_center(&l, false, true);         /* stopped */
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.run, 0u);
    CHECK(servo_orig_of(&l, &r) == &l.rec[0]);
    center_to(&r, 3410u);                           /* the next one joins */
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 3455u);
    servo_orig_end_center(&l, true, true);
    CHECK_EQ(l.n, 0u);      /* the one before was a center's alone */
    CHECK_EQ(l.done_n, 0u);

    memset(&l, 0, sizeof(l));
    center_to(&r, 3440u);
    servo_orig_end_center(&l, true, true);
    CHECK_EQ(l.n, 0u);
    CHECK_EQ(l.done_n, 0u); /* its old values are not back */
    center_to(&r, 3441u);
    servo_orig_end_center(&l, false, false);        /* refused */
    CHECK_EQ(l.n, 0u);
}

/* A failed run's record is carried through a new center: an accepted one is
 * the servo's, so putting the ends back leaves it; one that was not accepted
 * goes back with them; one that was never sent leaves the record as it was. */
TEST_CASE(an_open_record_goes_with_the_new_center)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst_mid("A", 3455u);
    run_to(&r, 90u, 80u, false, "KST001.TXT");
    servo_orig_end(&l, false, true, k_none);
    CHECK_EQ(l.n, 1u);
    const servo_orig_t was = l.rec[0];
    servo_orig_read_t same = r;
    center_to(&same, 3400u);
    servo_orig_end_center(&l, false, false);
    CHECK_EQ(memcmp(&l.rec[0], &was, sizeof(was)), 0);
    center_to(&r, 3410u);
    servo_orig_end_center(&l, false, true);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 3455u);
    center_to(&r, 3400u);
    servo_orig_end_center(&l, true, true);
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].value[0], 150u);
    CHECK(servo_orig_of(&l, &r) == &l.rec[0]);
    servo_orig_restoring(&l, l.rec[0].no, r.now);
    CHECK_EQ(l.rec[0].sent[0], 150u);
    CHECK_EQ(l.rec[0].sent[SERVO_ORIG_F_NEUTRAL], 3400u);
    servo_orig_restored(&l, l.rec[0].no);
    CHECK_EQ(servo_orig_closed_center(&l, "A"), 0u);
    /* The full list: the oldest is back where the center is accepted. */
    memset(&l, 0, sizeof(l));
    for (unsigned k = 0u; k < SERVO_ORIG_MAX; ++k) {
        char id[4];
        (void)snprintf(id, sizeof(id), "S%u", k);
        servo_orig_read_t o = kst_mid(id, 3455u);
        run_to(&o, 90u, 80u, false, "");
        servo_orig_end(&l, false, true, k_none);
    }
    r = kst_mid("NEW", 3455u);
    center_to(&r, 3400u);
    CHECK_STR_EQ(l.rec[0].who.id, "S1");
    servo_orig_end_center(&l, true, true);
    CHECK_EQ(l.n, SERVO_ORIG_MAX);
    CHECK_STR_EQ(l.rec[0].who.id, "S0");
}

/* A run that writes the ends alone says nothing of NEUTRAL: set by hand since,
 * it is the person's, the record fits, and RESTORE leaves it. */
TEST_CASE(a_center_set_by_hand_after_a_limit_run_is_the_persons)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst_mid("A", 3455u);
    run_to(&r, 90u, 80u, false, "KST001.TXT");
    servo_orig_end(&l, false, true, k_none);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 0u);
    r.now[SERVO_ORIG_F_NEUTRAL] = 3470u;
    CHECK(servo_orig_of(&l, &r) == &l.rec[0]);
    run_to(&r, 100u, 80u, false, "");       /* and the next run joins it */
    servo_orig_end(&l, false, true, k_none);
    CHECK_EQ(l.n, 1u);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 0u);
    servo_orig_restoring(&l, l.rec[0].no, r.now);
    CHECK_EQ(l.rec[0].sent[SERVO_ORIG_F_NEUTRAL], 3470u);
    /* A center written then goes back to the person's, not the first. */
    memcpy(l.rec[0].sent, r.now, sizeof(r.now));
    center_to(&r, 3400u);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 3470u);
    r.now[SERVO_ORIG_F_NEUTRAL] = 3480u;    /* by hand after a run's */
    CHECK(servo_orig_of(&l, &r) == NULL);
}

/* The center that RESTORE brought back is told until the next write of one;
 * a PASS and an accepted center bring none back. */
TEST_CASE(a_center_put_back_is_told)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst_mid("A", 3455u);
    center_to(&r, 3400u);
    servo_orig_end_center(&l, false, true);
    CHECK_EQ(servo_orig_closed_center(&l, "A"), 0u);
    servo_orig_restored(&l, l.rec[0].no);
    CHECK_EQ(servo_orig_closed_center(&l, "A"), 3455u);
    CHECK_EQ(servo_orig_closed_center(&l, "B"), 0u);
    CHECK_EQ(servo_orig_closed_center(&l, ""), 0u);
    uint8_t buf[SERVO_ORIG_BYTES];
    servo_orig_list_t to;
    memset(&to, 0, sizeof(to));
    const size_t n = servo_orig_put(&l, buf);
    CHECK(servo_orig_get(&to, buf, n));
    CHECK_EQ(servo_orig_closed_center(&to, "A"), 3455u);
    r = kst_mid("A", 3455u);
    center_to(&r, 3400u);
    CHECK_EQ(servo_orig_closed_center(&l, "A"), 0u);
    servo_orig_end_center(&l, false, true);
    run_to(&r, 90u, 80u, true, "");         /* a PASS with the new center */
    CHECK_EQ(l.n, 0u);
    CHECK_EQ(servo_orig_closed_center(&l, "A"), 0u);
    CHECK(l.done_n == 1u);
    /* An older record of the servo that takes a new center. */
    memset(&l, 0, sizeof(l));
    r = kst_mid("A", 3455u);
    run_to(&r, 90u, 80u, false, "");
    servo_orig_end(&l, false, true, k_none);
    (void)snprintf(l.done[0].id, sizeof(l.done[0].id), "A");
    l.done[0].neutral = 3455u;
    l.done_n = 1u;
    center_to(&r, 3400u);
    CHECK_EQ(servo_orig_closed_center(&l, "A"), 0u);
}

/* A write cut between NEUTRAL's two registers fits, a value of neither does
 * not; one not known fits any. */
TEST_CASE(a_cut_center_fits_by_its_registers)
{
    memset(&l, 0, sizeof(l));
    servo_orig_read_t r = kst_mid("A", 0xD7Fu);
    uint16_t want[SERVO_ORIG_FIELDS];
    memcpy(want, r.now, sizeof(want));
    want[SERVO_ORIG_F_NEUTRAL] = 0xE05u;
    servo_orig_write(&l, &r, want, 0u);
    servo_orig_end_center(&l, false, true);
    static const struct { uint16_t mid; bool fits; } k[] = {
        { 0xD7Fu, true }, { 0xE05u, true }, { 0xE7Fu, true }, { 0xD05u, true },
        { 0xD06u, false }, { 0xC7Fu, false }, { 0u, true },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        r.now[SERVO_ORIG_F_NEUTRAL] = k[i].mid;
        CHECK_EQ(servo_orig_fits(&l.rec[0], &r), k[i].fits);
    }
}

/* The bytes of layout 3 read with NEUTRAL not known; the next write notes it,
 * and a restore before that leaves it as it is. */
TEST_CASE(records_without_neutral_are_still_read)
{
    static const uint8_t k_rec = 112u;
    uint8_t buf[SERVO_ORIG_BYTES], old[SERVO_ORIG_BYTES];
    memset(&l, 0, sizeof(l));
    for (unsigned k = 0u; k < 2u; ++k) {
        servo_orig_read_t r = kst_mid(k == 0u ? "A" : "B", 0u);
        run_to(&r, (uint16_t)(90u + k), 80u, false, "KST001.TXT");
        servo_orig_end(&l, false, true, k_none);
    }
    (void)snprintf(l.done[0].id, sizeof(l.done[0].id), "D");
    l.done[0].value[1] = 7u;
    l.done_n = 1u;
    (void)servo_orig_put(&l, buf);
    /* As the layout before had them: no fifth field, no filling. */
    const unsigned field = 1u + 1u + SERVO_IDENT_UNIT + SERVO_ORIG_ID
                           + SERVO_IDENT_MODEL + 2u + 12u + 6u * 4u;
    memset(old, 0, sizeof(old));
    memcpy(old, buf, 12u);
    old[4] = 3u;
    for (unsigned k = 0u; k < 2u; ++k) {
        const uint8_t *from = &buf[12u + 120u * k];
        uint8_t *to = &old[12u + k_rec * k];
        memcpy(to, from, field);
        memcpy(&to[field], &from[field + 6u], 6u + SERVO_ORIG_FILE);
    }
    const size_t body = 12u + 2u * k_rec + 28u;
    memcpy(&old[12u + 2u * k_rec], &buf[12u + 240u], 28u);
    uint32_t c = 0xFFFFFFFFu;
    for (size_t i = 0u; i < body; ++i) {
        c ^= old[i];
        for (unsigned b = 0u; b < 8u; ++b) {
            c = (c >> 1u) ^ ((c & 1u) != 0u ? 0xEDB88320u : 0u);
        }
    }
    for (unsigned i = 0u; i < 4u; ++i) {
        old[body + i] = (uint8_t)(~c >> (8u * i));
    }
    servo_orig_list_t to;
    memset(&to, 0, sizeof(to));
    CHECK(servo_orig_get(&to, old, body + 4u));
    CHECK_EQ(to.n, 2u);
    CHECK_EQ(memcmp(to.rec, l.rec, sizeof(l.rec)), 0);
    CHECK_EQ(memcmp(to.done, l.done, sizeof(l.done)), 0);

    l = to;
    servo_orig_read_t r = kst_mid("A", 3455u);
    r.now[0] = 90u;
    r.now[1] = 80u;
    CHECK(servo_orig_of(&l, &r) == &l.rec[0]);
    servo_orig_restoring(&l, l.rec[0].no, r.now);
    CHECK_EQ(l.rec[0].sent[SERVO_ORIG_F_NEUTRAL], 3455u);
    CHECK_EQ(l.rec[0].sent[0], 150u);
    l = to;
    center_to(&r, 3400u);
    CHECK_EQ(l.rec[0].value[SERVO_ORIG_F_NEUTRAL], 3455u);
    CHECK_EQ(l.rec[0].value[0], 150u);
}

int main(void)
{
    RUN(a_known_servo_keeps_the_first_values);
    RUN(a_label_moved_to_another_model_owns_nothing);
    RUN(two_that_fit_leave_the_order_as_it_is);
    RUN(a_later_runs_file_is_not_the_records);
    RUN(a_pass_without_a_write_closes_its_own_record);
    RUN(a_label_set_late_has_its_own_record);
    RUN(values_set_by_hand_get_a_record_of_their_own);
    RUN(a_label_on_the_wrong_servo_offers_nothing);
    RUN(a_cut_restore_stays_with_its_record);
    RUN(a_run_stopped_before_its_write_closes_nothing);
    RUN(a_late_label_goes_to_the_record_of_the_number);
    RUN(a_pass_closes_the_record_that_gave_its_place);
    RUN(without_a_label_nobody_owns_a_record);
    RUN(the_first_of_a_row_stands_above_the_later);
    RUN(a_record_is_after_an_earlier_write_alone);
    RUN(the_widest_ends_stay_known_through_a_row);
    RUN(a_cut_write_fits_by_its_registers);
    RUN(a_hitec_end_fits_one_beside);
    RUN(a_run_that_sent_nothing_leaves_nothing);
    RUN(nine_failed_runs_keep_the_last_eight);
    RUN(a_closed_record_is_told_by_its_label);
    RUN(only_whole_and_newer_bytes_are_taken);
    RUN(a_new_center_has_a_record_until_it_is_accepted);
    RUN(an_open_record_goes_with_the_new_center);
    RUN(a_center_set_by_hand_after_a_limit_run_is_the_persons);
    RUN(a_center_put_back_is_told);
    RUN(a_cut_center_fits_by_its_registers);
    RUN(records_without_neutral_are_still_read);
    return test_summary("servo_orig");
}
