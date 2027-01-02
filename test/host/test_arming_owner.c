/**
 * @file
 * @brief Who asked the arm in force or waiting (arming_owner()): set when the
 *         ask is taken, gone with the arm, and an arm cancelled before it
 *         landed publishes its stamp as refused, so the screen that asked can
 *         read the end.
 *
 * Cases:
 * - the_owner_is_the_one_who_asked_and_none_after_the_arm_ends
 * - an_ask_that_names_no_owner_is_other
 * - an_ask_ignored_leaves_the_owner_of_the_arm_before_it
 * - a_disarm_of_an_arm_still_settling_refuses_its_stamp
 * - a_disarm_of_a_landed_arm_refuses_nothing
 * - a_disarm_of_an_arm_without_a_stamp_or_of_none_refuses_nothing
 * - a_disarm_while_the_roles_switch_refuses_no_stamp
 * - a_receivers_disarm_inhibits_the_heartbeat_of_its_own_run_only
 * - every_pending_disarm_is_one_predicate_of_the_owner
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "arming.h"
#include "link_pages_status.h"
#include "heartbeat.h"

/** @brief What the panel passes: four good intervals, plus one. */
#define SETTLE_MS (HEARTBEAT_GOOD_RUN * HEARTBEAT_PERIOD_MS + HEARTBEAT_PERIOD_MS)

static arming_t a;

TEST_CASE(the_owner_is_the_one_who_asked_and_none_after_the_arm_ends)
{
    arming_init(&a, 0, SETTLE_MS);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_NONE);
    arming_request_arm_owner(&a, 100, 0x02u, 7u, ARMING_OWNER_RECEIVER);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_RECEIVER);
    arming_touch_seen(&a, 100 + SETTLE_MS);
    (void)arming_step(&a, 100 + SETTLE_MS);
    CHECK(a.armed);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_RECEIVER);
    arming_request_disarm(&a);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_NONE);
    arming_touch_seen(&a, 4990);
    arming_request_arm_owner(&a, 5000, 0x01u, 8u, ARMING_OWNER_MOTOR);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_MOTOR);
    CHECK_EQ((int)arming_owner(NULL), (int)ARMING_OWNER_NONE);
}

TEST_CASE(an_ask_that_names_no_owner_is_other)
{
    arming_init(&a, 0, SETTLE_MS);
    arming_request_arm_ask(&a, 100, 0x01u, 3u);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_OTHER);
}

TEST_CASE(an_ask_ignored_leaves_the_owner_of_the_arm_before_it)
{
    arming_init(&a, 0, SETTLE_MS);
    arming_request_arm_owner(&a, 100, 0x01u, 3u, ARMING_OWNER_MOTOR);
    arming_touch_seen(&a, 100 + SETTLE_MS);
    (void)arming_step(&a, 100 + SETTLE_MS);
    CHECK(a.armed);
    a.held = true;                              /* a STOP stands: asks are ignored */
    arming_request_arm_owner(&a, 9000, 0x02u, 4u, ARMING_OWNER_RECEIVER);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_MOTOR);
}

TEST_CASE(a_disarm_of_an_arm_still_settling_refuses_its_stamp)
{
    arming_init(&a, 0, SETTLE_MS);
    arming_request_arm_owner(&a, 100, 0x02u, 11u, ARMING_OWNER_RECEIVER);
    CHECK_EQ(arming_refused_ask(&a), 0u);
    arming_request_disarm(&a);                  /* OFF while it settles */
    CHECK_EQ(arming_refused_ask(&a), 11u);
    CHECK_EQ((int)arming_owner(&a), (int)ARMING_OWNER_NONE);
    /* The first stamp of all counts as any other. */
    arming_request_arm_owner(&a, 200, 0x02u, 1u, ARMING_OWNER_RECEIVER);
    arming_request_disarm(&a);
    CHECK_EQ(arming_refused_ask(&a), 1u);
}

TEST_CASE(a_disarm_of_a_landed_arm_refuses_nothing)
{
    arming_init(&a, 0, SETTLE_MS);
    arming_request_arm_owner(&a, 100, 0x02u, 12u, ARMING_OWNER_RECEIVER);
    arming_touch_seen(&a, 100 + SETTLE_MS);
    (void)arming_step(&a, 100 + SETTLE_MS);
    CHECK(a.armed);
    arming_request_disarm(&a);
    CHECK_EQ(arming_refused_ask(&a), 0u);
}

TEST_CASE(a_disarm_of_an_arm_without_a_stamp_or_of_none_refuses_nothing)
{
    arming_init(&a, 0, SETTLE_MS);
    arming_request_arm_owner(&a, 100, 0x02u, 0u, ARMING_OWNER_RECEIVER);
    CHECK(a.arming);
    arming_request_disarm(&a);                  /* settling, no stamp */
    CHECK_EQ(arming_refused_ask(&a), 0u);
    CHECK(!a.arming);
    arming_request_disarm(&a);                  /* nothing arming */
    CHECK_EQ(arming_refused_ask(&a), 0u);
    arming_request_disarm(NULL);
}

/* The bench is armed for one role set and another is asked: the switch
 * settles with the bench armed, and the disarm that ends it is no refusal of
 * the first arm, which landed. */
TEST_CASE(a_disarm_while_the_roles_switch_refuses_no_stamp)
{
    arming_init(&a, 0, SETTLE_MS);
    arming_request_arm_owner(&a, 100, 0x02u, 14u, ARMING_OWNER_RECEIVER);
    arming_touch_seen(&a, 100 + SETTLE_MS);
    (void)arming_step(&a, 100 + SETTLE_MS);
    CHECK(a.armed);
    arming_touch_seen(&a, 8990);
    arming_request_arm_owner(&a, 9000, 0x01u, 15u, ARMING_OWNER_MOTOR);
    CHECK(a.arming && a.armed);
    arming_request_disarm(&a);
    CHECK_EQ(arming_refused_ask(&a), 0u);
    CHECK(!a.arming && !a.armed);
}

/* The pump's heartbeat is `arming_heartbeat() && !pending`: a DISARM of the
 * RECEIVER screen posted while an exchange blocks must withhold it for the
 * receiver's run, and leave another screen's run beating. */
TEST_CASE(a_receivers_disarm_inhibits_the_heartbeat_of_its_own_run_only)
{
    const arming_owner_t owners[] = { ARMING_OWNER_RECEIVER, ARMING_OWNER_MOTOR,
                                      ARMING_OWNER_SERVO, ARMING_OWNER_OTHER };

    for (unsigned i = 0u; i < 4u; ++i) {
        const uint32_t now = 100u + SETTLE_MS;
        bool beat;

        arming_init(&a, 0, SETTLE_MS);
        arming_request_arm_owner(&a, 100, 0x02u, 5u, owners[i]);
        arming_touch_seen(&a, now);
        (void)arming_step(&a, now);
        CHECK(a.armed);
        CHECK(arming_heartbeat(&a, now));
        /* the receiver's DISARM is posted, the control task is in an exchange */
        beat = arming_heartbeat(&a, now)
               && !arming_disarm_pending(false, arming_owner(&a), arming_ask(&a), 5u);
        CHECK_EQ(beat, owners[i] != ARMING_OWNER_RECEIVER);
        /* a DISARM of any screen inhibits it whoever owns the run */
        beat = arming_heartbeat(&a, now)
               && !arming_disarm_pending(true, arming_owner(&a), arming_ask(&a), 0u);
        CHECK(!beat);
    }
}

TEST_CASE(every_pending_disarm_is_one_predicate_of_the_owner)
{
    for (int o = ARMING_OWNER_NONE; o <= ARMING_OWNER_OTHER; ++o) {
        const arming_owner_t w = (arming_owner_t)o;

        CHECK(arming_disarm_pending(true, w, 7u, 0u));
        CHECK(arming_disarm_pending(true, w, 0u, 9u));
        CHECK(!arming_disarm_pending(false, w, 7u, 0u));
        /* the watermark: only the receiver's own arm, at or below it */
        CHECK_EQ(arming_disarm_pending(false, w, 7u, 7u),
                 w == ARMING_OWNER_RECEIVER);
        CHECK(!arming_disarm_pending(false, w, 8u, 7u));
        CHECK(!arming_disarm_pending(false, w, 0u, 7u));
    }
    CHECK_EQ(arming_ask(NULL), 0u);
}

/* What the band's SICHER asks of the bench: a STATUS of this link that is not
 * ARMED, and nothing under way at this end. */
TEST_CASE(the_bench_reads_safe_only_with_nothing_under_way)
{
    const uint16_t idle = (uint16_t)LINK_STATE_IDLE;
    arming_init(&a, 0u, 0u);
    CHECK(arming_reads_safe(&a, false, false, true, idle));
    CHECK(!arming_reads_safe(NULL, false, false, true, idle));
    CHECK(!arming_reads_safe(&a, true, false, true, idle));
    CHECK(!arming_reads_safe(&a, false, true, true, idle));
    CHECK(!arming_reads_safe(&a, false, false, false, idle));
    CHECK(!arming_reads_safe(&a, false, false, true,
                             (uint16_t)LINK_STATE_ARMED));
    a.arming = true;                        /* an ARM waits for the line */
    CHECK(!arming_reads_safe(&a, false, false, true, idle));
    a.arming = false;
    a.armed = true;
    CHECK(!arming_reads_safe(&a, false, false, true, idle));
}

int main(void)
{
    RUN(the_owner_is_the_one_who_asked_and_none_after_the_arm_ends);
    RUN(an_ask_that_names_no_owner_is_other);
    RUN(an_ask_ignored_leaves_the_owner_of_the_arm_before_it);
    RUN(a_disarm_of_an_arm_still_settling_refuses_its_stamp);
    RUN(a_disarm_of_a_landed_arm_refuses_nothing);
    RUN(a_disarm_of_an_arm_without_a_stamp_or_of_none_refuses_nothing);
    RUN(a_disarm_while_the_roles_switch_refuses_no_stamp);
    RUN(a_receivers_disarm_inhibits_the_heartbeat_of_its_own_run_only);
    RUN(every_pending_disarm_is_one_predicate_of_the_owner);
    RUN(the_bench_reads_safe_only_with_nothing_under_way);
    return test_summary("arming_owner");
}
