/**
 * @file
 * @brief The RECEIVER screen's cancellation watermark (rx_cancel.h): it only
 *         grows, it is raised to the newest stamp posted by every end, and an
 *         ARM at or below it is cancelled wherever it waits.
 *
 * Cases:
 * - the_watermark_starts_at_zero_and_cancels_nothing
 * - an_end_raises_it_to_the_newest_stamp_posted_and_not_beyond
 * - it_never_goes_down_and_is_never_consumed
 * - a_stamp_posted_after_an_end_is_not_cancelled
 * - an_older_stamp_posted_late_does_not_lower_the_newest
 * - a_queued_arm_ended_under_queue_pressure_is_still_cancelled
 *
 * SPDX-License-Identifier: MIT
 */
#include "greatest.h"

#include "arming.h"
#include "rx_cancel.h"

TEST_CASE(the_watermark_starts_at_zero_and_cancels_nothing)
{
    rx_cancel_reset();
    CHECK_EQ(rx_cancel_upto(), 0u);
    CHECK(!rx_cancelled(0u));
    CHECK(!rx_cancelled(1u));
    rx_cancel_end();                    /* nothing posted: nothing cancelled */
    CHECK_EQ(rx_cancel_upto(), 0u);
}

TEST_CASE(an_end_raises_it_to_the_newest_stamp_posted_and_not_beyond)
{
    rx_cancel_reset();
    rx_cancel_posted(5u);
    rx_cancel_posted(7u);
    CHECK(!rx_cancelled(7u));
    rx_cancel_end();
    CHECK_EQ(rx_cancel_upto(), 7u);
    CHECK(rx_cancelled(5u));
    CHECK(rx_cancelled(7u));
    CHECK(!rx_cancelled(8u));
    CHECK(!rx_cancelled(0u));           /* no stamp: never cancelled */
}

TEST_CASE(it_never_goes_down_and_is_never_consumed)
{
    rx_cancel_reset();
    rx_cancel_posted(9u);
    rx_cancel_end();
    for (unsigned i = 0u; i < 5u; ++i) {
        CHECK(rx_cancelled(9u));        /* reading it consumes nothing */
        CHECK_EQ(rx_cancel_upto(), 9u);
    }
    rx_cancel_posted(3u);               /* an older stamp */
    rx_cancel_end();
    CHECK_EQ(rx_cancel_upto(), 9u);
}

TEST_CASE(a_stamp_posted_after_an_end_is_not_cancelled)
{
    rx_cancel_reset();
    rx_cancel_posted(4u);
    rx_cancel_end();
    rx_cancel_posted(6u);
    CHECK(rx_cancelled(4u));
    CHECK(!rx_cancelled(6u));
    rx_cancel_end();
    CHECK(rx_cancelled(6u));
}

TEST_CASE(an_older_stamp_posted_late_does_not_lower_the_newest)
{
    rx_cancel_reset();
    rx_cancel_posted(8u);
    rx_cancel_posted(2u);
    rx_cancel_end();
    CHECK_EQ(rx_cancel_upto(), 8u);
}

/* The repro: a RECEIVER ARM waits in a queue that drops its oldest entry, the
 * screen ends (leave, touch loss, timeout) while the owner is still NONE, and
 * the cancellation cannot be evicted: the ARM, when it reaches the policy or
 * settles, is cancelled, and no pass consumed anything on the way. */
TEST_CASE(a_queued_arm_ended_under_queue_pressure_is_still_cancelled)
{
    arming_t a;

    rx_cancel_reset();
    arming_init(&a, 0, 3000u);
    rx_cancel_posted(11u);              /* ARM 11 posted, queued */
    rx_cancel_end();                    /* the screen ends; the queue loses entries */
    /* Passes with the owner NONE consume nothing. */
    for (unsigned i = 0u; i < 4u; ++i) {
        CHECK(!arming_disarm_pending(false, arming_owner(&a), arming_ask(&a),
                                     rx_cancel_upto()));
    }
    /* The ARM is applied late by any path that skips the take's check: the
     * pending predicate disarms it at once, before it settles. */
    arming_request_arm_owner(&a, 100, 0x02u, 11u, ARMING_OWNER_RECEIVER);
    CHECK(arming_disarm_pending(false, arming_owner(&a), arming_ask(&a),
                                rx_cancel_upto()));
    CHECK(rx_cancelled(11u));
    /* A MOTOR arm is not the receiver's to end. */
    arming_init(&a, 0, 3000u);
    arming_request_arm_owner(&a, 100, 0x01u, 12u, ARMING_OWNER_MOTOR);
    CHECK(!arming_disarm_pending(false, arming_owner(&a), arming_ask(&a),
                                 12u));
    /* An ARM stamped after the watermark stands. */
    arming_init(&a, 0, 3000u);
    arming_request_arm_owner(&a, 100, 0x02u, 13u, ARMING_OWNER_RECEIVER);
    CHECK(!arming_disarm_pending(false, arming_owner(&a), arming_ask(&a),
                                 rx_cancel_upto()));
}

int main(void)
{
    RUN(the_watermark_starts_at_zero_and_cancels_nothing);
    RUN(an_end_raises_it_to_the_newest_stamp_posted_and_not_beyond);
    RUN(it_never_goes_down_and_is_never_consumed);
    RUN(a_stamp_posted_after_an_end_is_not_cancelled);
    RUN(an_older_stamp_posted_late_does_not_lower_the_newest);
    RUN(a_queued_arm_ended_under_queue_pressure_is_still_cancelled);
    return test_summary("rx_cancel");
}
