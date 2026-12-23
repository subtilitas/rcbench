/*
 * The offer of a screen's command to the control task's queue
 * (shared/safety/cmd_queue.c).
 *
 * The failures this is about: a command thrown out of a full queue whose
 * sender waits for its answer for ever; one told as lost that the control
 * task takes as well; a dropped output binding shown as if it were written,
 * or one a newer binding replaced told as not written; a throttle's 0% or a
 * servo's HOLD dropped with the bench left driving.
 *
 * The queue is a model of the panel's: a FIFO of 16 with one consumer that
 * can run between any two steps of an offer.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "cmd_queue.h"

#define LEN   16u
#define ITEMS 4000u

static unsigned g_q[LEN];
static unsigned g_head;
static unsigned g_n;
static uint8_t  g_taken[ITEMS + 1u];
static uint8_t  g_told[ITEMS + 1u];
static uint32_t g_rand;

/** @brief The model empty, nothing taken, nothing told. */
static void reset(uint32_t seed)
{
    g_head = 0u;
    g_n = 0u;
    memset(g_taken, 0, sizeof(g_taken));
    memset(g_told, 0, sizeof(g_told));
    g_rand = seed;
}

/** @brief Put @p v at the end.  @return false when full. */
static bool q_send(unsigned v)
{
    if (g_n == LEN) {
        return false;
    }
    g_q[(g_head + g_n) % LEN] = v;
    ++g_n;
    return true;
}

/** @brief Take the oldest into @p v.  @return false when empty. */
static bool q_take(unsigned *v)
{
    if (g_n == 0u) {
        return false;
    }
    *v = g_q[g_head];
    g_head = (g_head + 1u) % LEN;
    --g_n;
    return true;
}

/** @brief The consumer, @p most entries at most. */
static void consume(unsigned most)
{
    unsigned v = 0u;
    while (most-- > 0u && q_take(&v)) {
        ++g_taken[v];
    }
}

/** @brief A number from 0 to @p n - 1. */
static unsigned pick(unsigned n)
{
    g_rand = g_rand * 1664525u + 1013904223u;
    return (g_rand >> 16) % n;
}

/** @brief One offer, as send_cmd() runs it; the consumer between its steps
 *         when @p race. */
static void offer(unsigned v, bool race)
{
    unsigned stale = 0u;
    bool ok = false;
    for (cmdq_op_t op = CMDQ_SEND; op != CMDQ_DONE; op = cmdq_next(op, ok)) {
        if (race && pick(4u) == 0u) {
            consume(pick(LEN + 1u));
        }
        switch (op) {
        case CMDQ_SEND:
        case CMDQ_AGAIN:    ok = q_send(v); break;
        case CMDQ_EVICT:    ok = q_take(&stale); break;
        case CMDQ_TELL_OLD: ++g_told[stale]; break;
        case CMDQ_TELL_NEW: ++g_told[v]; break;
        case CMDQ_DONE:
        default:            break;
        }
    }
}

TEST_CASE(a_full_queue_tells_the_sender_of_the_oldest)
{
    reset(1u);
    for (unsigned v = 1u; v <= LEN; ++v) {
        offer(v, false);
    }
    CHECK_EQ(g_told[1], 0u);
    offer(LEN + 1u, false);
    CHECK_EQ(g_told[1], 1u);
    CHECK_EQ(g_n, LEN);
    consume(LEN);
    CHECK_EQ(g_taken[1], 0u);
    CHECK_EQ(g_taken[2], 1u);
    CHECK_EQ(g_taken[LEN + 1u], 1u);
    CHECK_EQ(g_told[LEN + 1u], 0u);
}

TEST_CASE(every_command_is_taken_or_told_and_never_both)
{
    for (uint32_t seed = 1u; seed <= 20u; ++seed) {
        reset(seed);
        for (unsigned v = 1u; v <= ITEMS; ++v) {
            offer(v, true);
        }
        consume(LEN);
        unsigned told = 0u;
        for (unsigned v = 1u; v <= ITEMS; ++v) {
            CHECK_EQ(g_taken[v] + g_told[v], 1u);
            told += g_told[v];
        }
        CHECK(told > 0u);
    }
}

TEST_CASE(the_steps_of_an_offer)
{
    CHECK_EQ(cmdq_next(CMDQ_SEND, true), CMDQ_DONE);
    CHECK_EQ(cmdq_next(CMDQ_SEND, false), CMDQ_EVICT);
    CHECK_EQ(cmdq_next(CMDQ_EVICT, true), CMDQ_TELL_OLD);
    /* Emptied meanwhile: nobody to tell. */
    CHECK_EQ(cmdq_next(CMDQ_EVICT, false), CMDQ_AGAIN);
    CHECK_EQ(cmdq_next(CMDQ_TELL_OLD, false), CMDQ_AGAIN);
    CHECK_EQ(cmdq_next(CMDQ_AGAIN, true), CMDQ_DONE);
    CHECK_EQ(cmdq_next(CMDQ_AGAIN, false), CMDQ_TELL_NEW);
    CHECK_EQ(cmdq_next(CMDQ_TELL_NEW, false), CMDQ_DONE);
    CHECK_EQ(cmdq_next(CMDQ_DONE, false), CMDQ_DONE);
}

TEST_CASE(a_dropped_write_is_answered_once_unless_a_newer_one_was_taken)
{
    uint32_t told = 0u;
    CHECK(!cmdq_lost_owed(0u, 0u, &told));
    CHECK(cmdq_lost_owed(2u, 1u, &told));
    CHECK(!cmdq_lost_owed(2u, 1u, &told));
    /* 3 dropped while 4 waited behind it, and 4 was written. */
    CHECK(!cmdq_lost_owed(3u, 4u, &told));
    CHECK(!cmdq_lost_owed(3u, 4u, &told));
    /* The same number is one taken, not one lost. */
    CHECK(!cmdq_lost_owed(5u, 5u, &told));
    /* Across the wrap. */
    CHECK(cmdq_lost_owed(1u, UINT32_MAX, &told));
    CHECK(!cmdq_lost_owed(UINT32_MAX, 1u, &told));
    told = 0u;
    CHECK(cmdq_lost_owed(0x7FFFFFFFu, 0u, &told));
    CHECK(!cmdq_lost_owed(0x80000000u, 0u, &told));
    CHECK(!cmdq_lost_owed(1u, 0u, NULL));
}

TEST_CASE(a_dropped_stop_disarms_unless_a_newer_drive_was_offered)
{
    cmdq_drives_t d = { 0u, 0u };
    const uint32_t zero = cmdq_drive_offer(&d, CMDQ_DRIVE_THROTTLE);
    const uint32_t hold = cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO_STOP);
    /* Sixteen commands of no drive behind them: both were the last word. */
    for (unsigned i = 0u; i < LEN; ++i) {
        CHECK_EQ(cmdq_drive_offer(&d, CMDQ_DRIVE_NONE), 0u);
    }
    CHECK(cmdq_drop_disarms(&d, CMDQ_DRIVE_THROTTLE, zero));
    CHECK(cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO_STOP, hold));
    /* A newer one of its kind speaks for it, one of the other does not. */
    const uint32_t next = cmdq_drive_offer(&d, CMDQ_DRIVE_THROTTLE);
    CHECK(!cmdq_drop_disarms(&d, CMDQ_DRIVE_THROTTLE, zero));
    CHECK(cmdq_drop_disarms(&d, CMDQ_DRIVE_THROTTLE, next));
    CHECK(cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO_STOP, hold));
    (void)cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO);
    CHECK(!cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO_STOP, hold));
    const uint32_t touch = cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO_STOP);
    CHECK(cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO_STOP, touch));
    (void)cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO_OFF);
    CHECK(!cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO_STOP, touch));
}

TEST_CASE(a_dropped_move_or_off_disarms_nothing)
{
    cmdq_drives_t d = { 0u, 0u };
    CHECK(!cmdq_drop_disarms(&d, CMDQ_DRIVE_NONE, 0u));
    const uint32_t move = cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO);
    CHECK(!cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO, move));
    const uint32_t off = cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO_OFF);
    CHECK(!cmdq_drop_disarms(&d, CMDQ_DRIVE_SERVO_OFF, off));
}

int main(void)
{
    RUN(a_full_queue_tells_the_sender_of_the_oldest);
    RUN(every_command_is_taken_or_told_and_never_both);
    RUN(the_steps_of_an_offer);
    RUN(a_dropped_write_is_answered_once_unless_a_newer_one_was_taken);
    RUN(a_dropped_stop_disarms_unless_a_newer_drive_was_offered);
    RUN(a_dropped_move_or_off_disarms_nothing);
    return test_summary("cmd_queue");
}
