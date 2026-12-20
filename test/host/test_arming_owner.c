/*
 * Who asked the arm in force or waiting (arming_owner()): set when the ask is
 * taken, gone with the arm, and an arm cancelled before it landed publishes
 * its stamp as refused, so the screen that asked can read the end.
 *
 * Cases:
 * - the_owner_is_the_one_who_asked_and_none_after_the_arm_ends
 * - an_ask_that_names_no_owner_is_other
 * - an_ask_ignored_leaves_the_owner_of_the_arm_before_it
 * - a_disarm_of_an_arm_still_settling_refuses_its_stamp
 * - a_disarm_of_a_landed_arm_refuses_nothing
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "arming.h"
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

int main(void)
{
    RUN(the_owner_is_the_one_who_asked_and_none_after_the_arm_ends);
    RUN(an_ask_that_names_no_owner_is_other);
    RUN(an_ask_ignored_leaves_the_owner_of_the_arm_before_it);
    RUN(a_disarm_of_an_arm_still_settling_refuses_its_stamp);
    RUN(a_disarm_of_a_landed_arm_refuses_nothing);
    return test_summary("arming_owner");
}
