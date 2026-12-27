/**
 * @file
 * @brief The offer of a screen's command to the control task's queue
 *         (shared/safety/cmd_queue.c).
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

/** @brief A command and what it brings along. */
typedef struct {
    const char  *name;
    cmdq_cmd_t   c;
    uint32_t     offer; /**< CMDQ_OFFER_ bits */
    cmdq_drive_t drive;
    uint32_t     drop;  /**< CMDQ_DROP_ bits, the newest of its kind */
} acts_row_t;

#define LG  CMDQ_OFFER_LETS_GO
#define SRV .servo = true

static const acts_row_t k_acts[] = {
    { "motor other", { 0 }, 0u, CMDQ_DRIVE_NONE, 0u },
    { "motor arm", { .ask = CMDQ_ASK_ARM }, CMDQ_OFFER_ARM, CMDQ_DRIVE_NONE,
      CMDQ_DROP_ARM },
    { "motor disarm", { .ask = CMDQ_ASK_DISARM }, LG | CMDQ_OFFER_DISARM,
      CMDQ_DRIVE_NONE, 0u },
    { "throttle", { .ask = CMDQ_ASK_THROTTLE }, 0u, CMDQ_DRIVE_THROTTLE,
      CMDQ_DROP_DISARM },
    { "servo other", { SRV }, 0u, CMDQ_DRIVE_NONE, 0u },
    { "servo arm", { SRV, .ask = CMDQ_ASK_ARM }, CMDQ_OFFER_ARM,
      CMDQ_DRIVE_NONE, CMDQ_DROP_ARM },
    { "servo disarm", { SRV, .ask = CMDQ_ASK_DISARM },
      LG | CMDQ_OFFER_DISARM | CMDQ_OFFER_RELEASE, CMDQ_DRIVE_SERVO_OFF, 0u },
    { "move", { SRV, .ask = CMDQ_ASK_MOVE }, 0u, CMDQ_DRIVE_SERVO, 0u },
    { "center ends a sweep", { SRV, .ask = CMDQ_ASK_MOVE, .ends_sweep = true },
      LG | CMDQ_OFFER_HOLD, CMDQ_DRIVE_SERVO_STOP, CMDQ_DROP_DISARM },
    { "hold", { SRV, .ask = CMDQ_ASK_HOLD }, LG | CMDQ_OFFER_HOLD,
      CMDQ_DRIVE_SERVO_STOP, CMDQ_DROP_DISARM },
    { "release", { SRV, .ask = CMDQ_ASK_RELEASE }, LG | CMDQ_OFFER_RELEASE,
      CMDQ_DRIVE_SERVO_OFF, 0u },
    { "receiver arm", { SRV, .bank = true, .ask = CMDQ_ASK_ARM },
      CMDQ_OFFER_ARM, CMDQ_DRIVE_NONE, CMDQ_DROP_ARM },
    { "receiver disarm", { SRV, .bank = true, .ask = CMDQ_ASK_DISARM }, 0u,
      CMDQ_DRIVE_NONE, 0u },
    { "receiver hold", { SRV, .bank = true, .ask = CMDQ_ASK_HOLD },
      LG | CMDQ_OFFER_HOLD, CMDQ_DRIVE_NONE, 0u },
    { "supply on", { .supply_on = true }, 0u, CMDQ_DRIVE_NONE,
      CMDQ_DROP_SUPPLY },
    { "supply off and on", { .supply_on = true, .supply_off = true },
      CMDQ_OFFER_SUPPLY_OFF, CMDQ_DRIVE_NONE, CMDQ_DROP_SUPPLY },
    { "supply off", { .supply_off = true }, CMDQ_OFFER_SUPPLY_OFF,
      CMDQ_DRIVE_NONE, 0u },
    { "5V on", { .prog_on = true }, 0u, CMDQ_DRIVE_NONE, CMDQ_DROP_PROG },
    { "5V off", { .prog_off = true }, CMDQ_OFFER_PROG_OFF, CMDQ_DRIVE_NONE,
      0u },
    { "binding", { .binding = true }, 0u, CMDQ_DRIVE_NONE,
      CMDQ_DROP_BINDING },
};

TEST_CASE(every_command_brings_its_flags_and_its_answer)
{
    for (size_t i = 0; i < sizeof(k_acts) / sizeof(k_acts[0]); ++i) {
        const acts_row_t *r = &k_acts[i];
        cmdq_drives_t d = { 0u, 0u };
        const uint32_t acts = cmdq_offer_acts(&r->c);
        const cmdq_drive_t drive = cmdq_drive_of(&r->c);
        const uint32_t no = cmdq_drive_offer(&d, drive);
        const uint32_t drop = cmdq_drop_acts(&d, &r->c, no);
        if (acts != r->offer || drive != r->drive || drop != r->drop) {
            T_FAIL("%s: offer 0x%02x drive %d drop 0x%02x", r->name,
                   (unsigned)acts, (int)drive, (unsigned)drop);
        }
        /* A newer drive of both kinds: only an answer is still owed. */
        (void)cmdq_drive_offer(&d, CMDQ_DRIVE_THROTTLE);
        (void)cmdq_drive_offer(&d, CMDQ_DRIVE_SERVO);
        CHECK_EQ(cmdq_drop_acts(&d, &r->c, no),
                 r->drop == CMDQ_DROP_DISARM ? 0u : r->drop);
    }
}

/* What stops something never depends on the queue alone: it has a flag, or
 * a loss of it disarms.  RECEIVER's DISARM has its watermark (rx_cancel.h). */
TEST_CASE(no_stop_is_lost_with_the_queue_entry)
{
    for (int ask = CMDQ_ASK_OTHER; ask <= CMDQ_ASK_RELEASE; ++ask) {
        for (unsigned b = 0u; b < 8u; ++b) {
            const cmdq_cmd_t c = { .ask = (cmdq_ask_t)ask,
                                   .servo = (b & 1u) != 0u,
                                   .bank = b == 3u || b == 7u,
                                   .ends_sweep = b == 5u || b == 7u };
            const uint32_t acts = cmdq_offer_acts(&c);
            const bool stops = ask == CMDQ_ASK_DISARM
                               || (c.servo && (ask == CMDQ_ASK_HOLD
                                               || ask == CMDQ_ASK_RELEASE
                                               || c.ends_sweep));
            const bool watermark = ask == CMDQ_ASK_DISARM && c.bank;
            CHECK_EQ((acts & CMDQ_OFFER_LETS_GO) != 0u, stops && !watermark);
            CHECK_EQ((acts & CMDQ_OFFER_ARM) != 0u, ask == CMDQ_ASK_ARM);
        }
    }
}

/** @brief Whether each of @p n values is one bit and no two share one. */
static bool apart(const uint32_t *bits, unsigned n)
{
    uint32_t seen = 0u;
    for (unsigned i = 0u; i < n; ++i) {
        if (bits[i] == 0u || (bits[i] & (bits[i] - 1u)) != 0u
            || (seen & bits[i]) != 0u) {
            return false;
        }
        seen |= bits[i];
    }
    return true;
}

/* Two acts on one bit would raise the servo's HOLD with a DISARM, or refuse
 * the PD mini's ON for a dropped ARM. */
TEST_CASE(every_act_of_an_offer_and_of_a_drop_has_a_bit_of_its_own)
{
    static const uint32_t offers[] = {
        CMDQ_OFFER_LETS_GO, CMDQ_OFFER_DISARM, CMDQ_OFFER_RELEASE,
        CMDQ_OFFER_HOLD, CMDQ_OFFER_SUPPLY_OFF, CMDQ_OFFER_PROG_OFF,
        CMDQ_OFFER_ARM,
    };
    static const uint32_t drops[] = {
        CMDQ_DROP_ARM, CMDQ_DROP_SUPPLY, CMDQ_DROP_PROG, CMDQ_DROP_BINDING,
        CMDQ_DROP_DISARM,
    };
    CHECK(apart(offers, sizeof(offers) / sizeof(offers[0])));
    CHECK(apart(drops, sizeof(drops) / sizeof(drops[0])));
}

int main(void)
{
    RUN(every_command_brings_its_flags_and_its_answer);
    RUN(no_stop_is_lost_with_the_queue_entry);
    RUN(a_full_queue_tells_the_sender_of_the_oldest);
    RUN(every_command_is_taken_or_told_and_never_both);
    RUN(every_act_of_an_offer_and_of_a_drop_has_a_bit_of_its_own);
    RUN(the_steps_of_an_offer);
    RUN(a_dropped_write_is_answered_once_unless_a_newer_one_was_taken);
    RUN(a_dropped_stop_disarms_unless_a_newer_drive_was_offered);
    RUN(a_dropped_move_or_off_disarms_nothing);
    return test_summary("cmd_queue");
}
