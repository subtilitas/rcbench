/*
 * Whether a screen's command that switches an output on is still valid when
 * the control task takes it (shared/safety/cmd_judge.c).
 *
 * The failures this is about: an ON or an ARM asked before a STOP, an OFF,
 * an error or a touch loss that switches an output on after it; and a
 * refusal that names another reason than the first that applies.
 *
 * Each table takes one condition false alone, then every pair of them for
 * the order.  A reference model, the panel's rules as chains of refusals,
 * runs beside the function over every set of flags and over generated
 * counts near each other, near 0 and near 2^32.
 *
 * SPDX-License-Identifier: MIT
 */
#include <string.h>

#include "greatest.h"

#include "cmd_judge.h"
#include "touch_loss.h"

static uint32_t g_rand = 1u;

/** @brief A number from 0 to @p n - 1. */
static unsigned pick(unsigned n)
{
    g_rand = g_rand * 1664525u + 1013904223u;
    return (g_rand >> 16) % n;
}

/** @brief True once in @p n. */
static bool one_in(unsigned n) { return pick(n) == 0u; }

/** @brief A count at a place where a comparison can go wrong. */
static uint32_t count(void)
{
    static const uint32_t k_at[] = { 0u, 1u, 7u, 0x7FFFFFFFu, 0x80000000u,
                                     0xFFFFFFFEu, 0xFFFFFFFFu };
    return k_at[pick(sizeof(k_at) / sizeof(k_at[0]))];
}

/** @brief @p asked as it is now: mostly unchanged, else moved by a little or
 *         by half the range. */
static uint32_t moved(uint32_t asked)
{
    static const uint32_t k_by[] = { 1u, 2u, 0x7FFFFFFFu, 0x80000000u,
                                     0xFFFFFFFFu };
    return one_in(12u) ? asked + k_by[pick(sizeof(k_by) / sizeof(k_by[0]))]
                       : asked;
}

/** @brief A generated touch stream, whole more often than not. */
static cmd_touch_t touch_any(void)
{
    cmd_touch_t t;
    t.asked_gen = count();
    t.now_gen = moved(t.asked_gen);
    t.consumed = count();
    t.notice = one_in(2u) ? t.consumed : t.consumed - pick(3u);
    if (one_in(6u)) {
        t.notice = count();
    }
    return t;
}

/* ----------------------------------------------------- an ON of a supply */

/** @brief An ON that goes, its counts at @p at. */
static cmd_on_t on_good(uint32_t at)
{
    cmd_on_t c;
    memset(&c, 0, sizeof(c));
    c.asked = (cmd_on_counts_t){ at, at + 1u, at + 2u, at + 3u, at + 4u };
    c.now = c.asked;
    c.touch = (cmd_touch_t){ at, at, at, at };
    return c;
}

/** @brief One reason an ON is refused, and its verdict. */
typedef struct {
    void (*set)(cmd_on_t *c);
    cmd_on_verdict_t want;
} on_row_t;

static void on_held(cmd_on_t *c) { c->held = true; }
static void on_update(cmd_on_t *c) { c->updating = true; }
static void on_pairing(cmd_on_t *c) { c->pairing = true; }
static void on_low(cmd_on_t *c) { c->low_mv = 1u; }
static void on_port(cmd_on_t *c) { c->port = true; }
static void on_stop(cmd_on_t *c) { ++c->now.stops; }
static void on_reset(cmd_on_t *c) { ++c->now.resets; }
static void on_off(cmd_on_t *c) { ++c->now.offs; }
static void on_edit(cmd_on_t *c) { ++c->now.edits; }
static void on_error(cmd_on_t *c) { ++c->now.errors; }
static void on_loss(cmd_on_t *c) { ++c->touch.now_gen; }
static void on_notice(cmd_on_t *c) { ++c->touch.notice; }

/** @brief Every refusal of an ON, in its order. */
static const on_row_t k_on[] = {
    { on_held,    CMD_ON_HELD },
    { on_update,  CMD_ON_UPDATE },
    { on_pairing, CMD_ON_PAIRING },
    { on_low,     CMD_ON_INPUT_LOW },
    { on_port,    CMD_ON_PORT },
    { on_stop,    CMD_ON_STALE },
    { on_reset,   CMD_ON_STALE },
    { on_off,     CMD_ON_STALE },
    { on_edit,    CMD_ON_STALE },
    { on_error,   CMD_ON_STALE },
    { on_loss,    CMD_ON_TOUCH },
    { on_notice,  CMD_ON_TOUCH },
};
#define ON_ROWS (sizeof(k_on) / sizeof(k_on[0]))

TEST_CASE(each_reason_alone_refuses_an_on)
{
    /* The second start takes every count over the wrap at 2^32. */
    static const uint32_t k_at[] = { 0u, 0xFFFFFFFBu, 0xFFFFFFFFu };
    for (unsigned a = 0u; a < 3u; ++a) {
        cmd_on_t c = on_good(k_at[a]);
        CHECK_EQ(cmd_on_judge(&c), CMD_ON_GO);
        for (unsigned i = 0u; i < ON_ROWS; ++i) {
            c = on_good(k_at[a]);
            k_on[i].set(&c);
            CHECK_EQ(cmd_on_judge(&c), k_on[i].want);
        }
    }
    CHECK_EQ(cmd_on_judge(NULL), CMD_ON_STALE);
}

TEST_CASE(of_two_reasons_an_on_names_the_first)
{
    for (unsigned i = 0u; i < ON_ROWS; ++i) {
        for (unsigned k = i; k < ON_ROWS; ++k) {
            cmd_on_t c = on_good(9u);
            k_on[k].set(&c);
            if (k != i) {
                k_on[i].set(&c);
            }
            CHECK_EQ(cmd_on_judge(&c), k_on[i].want);
        }
    }
}

TEST_CASE(a_count_that_moved_either_way_makes_an_on_stale)
{
    static const uint32_t k_by[] = { 1u, 0xFFFFFFFFu, 0x7FFFFFFFu,
                                     0x80000000u };
    for (unsigned b = 0u; b < 4u; ++b) {
        for (unsigned i = 0u; i < 5u; ++i) {
            cmd_on_t c = on_good(9u);
            uint32_t *const now[] = { &c.now.stops, &c.now.resets, &c.now.offs,
                                      &c.now.edits, &c.now.errors };
            *now[i] += k_by[b];
            CHECK_EQ(cmd_on_judge(&c), CMD_ON_STALE);
        }
    }
}

TEST_CASE(a_loss_notice_counts_up_to_half_the_range_ahead)
{
    cmd_on_t c = on_good(0u);
    c.touch.notice = 0x7FFFFFFFu;
    CHECK_EQ(cmd_on_judge(&c), CMD_ON_TOUCH);
    c.touch.notice = 0x80000000u;
    CHECK_EQ(cmd_on_judge(&c), CMD_ON_GO);
    c.touch.notice = 1u;
    c.touch.consumed = 0xFFFFFFFFu;
    CHECK_EQ(cmd_on_judge(&c), CMD_ON_TOUCH);
    c.touch.notice = 0xFFFFFFFFu;
    c.touch.consumed = 1u;
    CHECK_EQ(cmd_on_judge(&c), CMD_ON_GO);
}

/** @brief What the reference model did with an ON. */
typedef enum { REF_GO, REF_STOP_ALERT, REF_UPD_ALERT, REF_PAIR_ALERT,
               REF_LOW_ALERT, REF_SILENT } ref_on_t;

/** @brief Reference: the PD mini's ON as a chain of refusals. */
static ref_on_t ref_supply_on(const cmd_on_t *c)
{
    if (c->held) {
        return REF_STOP_ALERT;
    } else if (c->updating) {
        return REF_UPD_ALERT;
    } else if (c->pairing) {
        return REF_PAIR_ALERT;
    } else if (!c->port
        && c->asked.stops == c->now.stops
        && c->asked.resets == c->now.resets
        && c->asked.offs == c->now.offs
        && c->asked.edits == c->now.edits
        && c->asked.errors == c->now.errors
        && arm_watch_take_ok(c->touch.asked_gen, c->touch.now_gen,
                             c->touch.notice, c->touch.consumed)) {
        return REF_GO;
    }
    return REF_SILENT;
}

/** @brief Reference: the ports' 5V's ON as a chain of refusals. */
static ref_on_t ref_prog5v_on(const cmd_on_t *c)
{
    if (c->held) {
        return REF_STOP_ALERT;
    } else if (c->updating) {
        return REF_UPD_ALERT;
    } else if (c->pairing) {
        return REF_PAIR_ALERT;
    } else if (c->low_mv != 0u) {
        return REF_LOW_ALERT;
    } else if (!c->port
        && c->asked.stops == c->now.stops
        && c->asked.resets == c->now.resets
        && c->asked.offs == c->now.offs
        && c->asked.errors == c->now.errors
        && arm_watch_take_ok(c->touch.asked_gen, c->touch.now_gen,
                             c->touch.notice, c->touch.consumed)) {
        return REF_GO;
    }
    return REF_SILENT;
}

/** @brief A verdict as the reference tells it. */
static ref_on_t on_as_ref(cmd_on_verdict_t v)
{
    switch (v) {
    case CMD_ON_GO:        return REF_GO;
    case CMD_ON_HELD:      return REF_STOP_ALERT;
    case CMD_ON_UPDATE:    return REF_UPD_ALERT;
    case CMD_ON_PAIRING:   return REF_PAIR_ALERT;
    case CMD_ON_INPUT_LOW: return REF_LOW_ALERT;
    case CMD_ON_PORT:
    case CMD_ON_STALE:
    case CMD_ON_TOUCH:
    default:               return REF_SILENT;
    }
}

TEST_CASE(both_supplies_judge_an_on_as_the_reference)
{
    unsigned went = 0u;
    unsigned silent = 0u;
    for (unsigned n = 0u; n < 400000u; ++n) {
        cmd_on_t c;
        memset(&c, 0, sizeof(c));
        /* Every set of flags, 64 of them, equally often; every second round
         * without one, so the counts decide. */
        const unsigned bits = (n & 1u) != 0u ? 0u : (n >> 1) % 64u;
        const bool p5 = (bits & 32u) != 0u || (n & 2u) != 0u;
        c.held = (bits & 1u) != 0u;
        c.updating = (bits & 2u) != 0u;
        c.pairing = (bits & 4u) != 0u;
        c.port = (bits & 8u) != 0u;
        c.low_mv = p5 && (bits & 16u) != 0u ? 1u + pick(9000u) : 0u;
        c.asked = (cmd_on_counts_t){ count(), count(), count(),
                                     p5 ? 0u : count(), count() };
        c.now = (cmd_on_counts_t){ moved(c.asked.stops), moved(c.asked.resets),
                                   moved(c.asked.offs),
                                   p5 ? 0u : moved(c.asked.edits),
                                   moved(c.asked.errors) };
        c.touch = touch_any();
        const ref_on_t want = p5 ? ref_prog5v_on(&c) : ref_supply_on(&c);
        CHECK_EQ(on_as_ref(cmd_on_judge(&c)), want);
        went += want == REF_GO ? 1u : 0u;
        silent += want == REF_SILENT ? 1u : 0u;
    }
    CHECK(went > 20000u);
    CHECK(silent > 20000u);
}

int main(void)
{
    RUN(each_reason_alone_refuses_an_on);
    RUN(of_two_reasons_an_on_names_the_first);
    RUN(a_count_that_moved_either_way_makes_an_on_stale);
    RUN(a_loss_notice_counts_up_to_half_the_range_ahead);
    RUN(both_supplies_judge_an_on_as_the_reference);
    return test_summary("cmd_judge");
}
