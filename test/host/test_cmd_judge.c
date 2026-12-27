/**
 * @file
 * @brief Whether a screen's command that switches an output on or drives it is
 *         still valid when the control task takes it
 *         (shared/safety/cmd_judge.c).
 *
 * The failures this is about: an ON or an ARM asked before a STOP, an OFF,
 * an error or a touch loss that switches an output on after it; and a
 * refusal that names another reason than the first that applies; and an ARM
 * judged before the touch driver's queue was drained.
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
    c.asked = (cmd_on_counts_t){ at, at + 1u, at + 2u, at + 3u, at + 4u, at };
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
                                     p5 ? 0u : count(), count(), count() };
        c.now = (cmd_on_counts_t){ moved(c.asked.stops), moved(c.asked.resets),
                                   moved(c.asked.offs),
                                   p5 ? 0u : moved(c.asked.edits),
                                   moved(c.asked.errors), count() };
        c.touch = touch_any();
        const ref_on_t want = p5 ? ref_prog5v_on(&c) : ref_supply_on(&c);
        CHECK_EQ(on_as_ref(cmd_on_judge(&c)), want);
        went += want == REF_GO ? 1u : 0u;
        silent += want == REF_SILENT ? 1u : 0u;
    }
    CHECK(went > 20000u);
    CHECK(silent > 20000u);
}

/* ---------------------------------------------- an ARM and what drives */

static const cmd_kind_t k_kinds[] = {
    CMD_KIND_OTHER, CMD_KIND_DRIVE, CMD_KIND_ARM_MOTOR, CMD_KIND_ARM_SERVO,
    CMD_KIND_ARM_BANK, CMD_KIND_DISARM_BANK,
};
#define KINDS (sizeof(k_kinds) / sizeof(k_kinds[0]))

/** @brief A command as the glue asks for it: before the drain and, where
 *         @c pumped, after it. */
typedef struct {
    cmd_facts_t f;
    cmd_after_t after;
    bool        pumped;
} cmd_t;

/** @brief A command that goes, after the drain, its counts at @p at. */
static cmd_t cmd_good(cmd_kind_t kind, uint32_t at)
{
    cmd_t c;
    memset(&c, 0, sizeof(c));
    c.f.kind = kind;
    c.f.asked = (cmd_counts_t){ at, at + 1u, at + 2u, at + 3u, at };
    c.f.now = c.f.asked;
    c.f.pass_ok = true;
    c.after.now = c.f.asked;
    c.after.touch = (cmd_touch_t){ at, at, at, at };
    c.pumped = true;
    return c;
}

/** @brief cmd_judge()'s answer for @p c. */
static cmd_verdict_t judge(const cmd_t *c)
{
    return cmd_judge(&c->f, c->pumped ? &c->after : NULL);
}

#define K(kind) (1u << (unsigned)(kind))
#define ARMS (K(CMD_KIND_ARM_MOTOR) | K(CMD_KIND_ARM_SERVO) \
              | K(CMD_KIND_ARM_BANK))
#define DRIVES (ARMS | K(CMD_KIND_DRIVE))

/** @brief One reason a command is refused, its verdict and whom it holds
 *         back, one bit a kind. */
typedef struct {
    void (*set)(cmd_t *c);
    cmd_verdict_t want;
    unsigned kinds;
} cmd_row_t;

static void f_stop(cmd_t *c) { ++c->f.now.stops; }
static void f_let_go(cmd_t *c) { ++c->f.now.lets_go; }
static void f_reset(cmd_t *c) { ++c->f.now.resets; }
static void f_error(cmd_t *c) { ++c->f.now.errors; }
static void f_held(cmd_t *c) { c->f.held = true; }
static void f_moved(cmd_t *c) { c->f.moved = true; }
static void f_late(cmd_t *c) { c->f.node_off_late = true; }
static void f_prog(cmd_t *c) { c->f.programming = true; }
static void f_pass(cmd_t *c) { c->f.pass_ok = false; }
static void f_fed(cmd_t *c) { c->f.fed = true; }
static void f_update(cmd_t *c) { c->f.updating = true; }
static void f_pairing(cmd_t *c) { c->f.pairing = true; }
static void f_meter(cmd_t *c) { c->f.no_meter = true; }
static void f_pump(cmd_t *c) { c->pumped = false; }
static void a_stop(cmd_t *c) { ++c->after.now.stops; }
static void a_let_go(cmd_t *c) { ++c->after.now.lets_go; }
static void a_reset(cmd_t *c) { ++c->after.now.resets; }
static void a_error(cmd_t *c) { ++c->after.now.errors; }
static void a_moved(cmd_t *c) { c->after.moved = true; }
static void f_loss(cmd_t *c) { ++c->after.touch.now_gen; }
static void f_notice(cmd_t *c) { ++c->after.touch.notice; }
static void f_cancel(cmd_t *c) { c->after.cancelled = true; }

/** @brief Every answer but CMD_GO of a command that drives, in the order. */
static const cmd_row_t k_cmd[] = {
    { f_stop,    CMD_STALE,         DRIVES },
    { f_let_go,  CMD_STALE,         DRIVES },
    { f_reset,   CMD_STALE,         DRIVES },
    { f_error,   CMD_STALE,         DRIVES },
    { f_held,    CMD_HELD,          ARMS },
    { f_moved,   CMD_MOVED,         DRIVES },
    { f_late,    CMD_NODE_OFF_LATE, ARMS },
    { f_prog,    CMD_PROGRAMMING,   ARMS },
    { f_pass,    CMD_PASS_OFF,      K(CMD_KIND_ARM_BANK) },
    { f_fed,     CMD_FED,           K(CMD_KIND_ARM_SERVO) },
    { f_update,  CMD_UPDATE,        ARMS },
    { f_pairing, CMD_PAIRING,       ARMS },
    { f_meter,   CMD_NO_METER,      K(CMD_KIND_ARM_MOTOR) },
    { f_pump,    CMD_PUMP,          ARMS },
    { a_stop,    CMD_STALE,         ARMS },
    { a_let_go,  CMD_STALE,         ARMS },
    { a_reset,   CMD_STALE,         ARMS },
    { a_error,   CMD_STALE,         ARMS },
    { a_moved,   CMD_MOVED,         ARMS },
    { f_loss,    CMD_TOUCH,         ARMS },
    { f_notice,  CMD_TOUCH,         ARMS },
    { f_cancel,  CMD_CANCELLED,     K(CMD_KIND_ARM_BANK) },
};
#define CMD_ROWS (sizeof(k_cmd) / sizeof(k_cmd[0]))

TEST_CASE(each_reason_alone_refuses_whom_it_concerns_and_nobody_else)
{
    /* The later starts take each count over the wrap at 2^32. */
    static const uint32_t k_at[] = { 0u, 0xFFFFFFFCu, 0xFFFFFFFDu,
                                     0xFFFFFFFEu, 0xFFFFFFFFu };
    for (unsigned a = 0u; a < 5u; ++a) {
        for (unsigned k = 0u; k < KINDS; ++k) {
            cmd_t c = cmd_good(k_kinds[k], k_at[a]);
            CHECK_EQ(judge(&c), CMD_GO);
            for (unsigned i = 0u; i < CMD_ROWS; ++i) {
                c = cmd_good(k_kinds[k], k_at[a]);
                k_cmd[i].set(&c);
                CHECK_EQ(judge(&c),
                         (k_cmd[i].kinds & K(k_kinds[k])) != 0u ? k_cmd[i].want
                                                                : CMD_GO);
            }
        }
    }
    CHECK_EQ(cmd_judge(NULL, NULL), CMD_STALE);
}

TEST_CASE(of_two_reasons_a_command_names_the_first_that_concerns_it)
{
    for (unsigned k = 0u; k < KINDS; ++k) {
        for (unsigned i = 0u; i < CMD_ROWS; ++i) {
            for (unsigned j = i + 1u; j < CMD_ROWS; ++j) {
                cmd_t c = cmd_good(k_kinds[k], 9u);
                k_cmd[j].set(&c);
                k_cmd[i].set(&c);
                const unsigned me = K(k_kinds[k]);
                const cmd_verdict_t want =
                    (k_cmd[i].kinds & me) != 0u   ? k_cmd[i].want
                    : (k_cmd[j].kinds & me) != 0u ? k_cmd[j].want
                                                  : CMD_GO;
                CHECK_EQ(judge(&c), want);
            }
        }
    }
}

TEST_CASE(the_receivers_disarm_ends_its_own_arm_only)
{
    static const struct { arming_owner_t owner; cmd_verdict_t want; } k[] = {
        { ARMING_OWNER_NONE,     CMD_GO },
        { ARMING_OWNER_RECEIVER, CMD_GO },
        { ARMING_OWNER_MOTOR,    CMD_NOT_OWNER },
        { ARMING_OWNER_SERVO,    CMD_NOT_OWNER },
        { ARMING_OWNER_OTHER,    CMD_NOT_OWNER },
    };
    for (unsigned i = 0u; i < sizeof(k) / sizeof(k[0]); ++i) {
        for (unsigned n = 0u; n < KINDS; ++n) {
            cmd_t c = cmd_good(k_kinds[n], 9u);
            c.f.owner = k[i].owner;
            CHECK_EQ(judge(&c), k_kinds[n] == CMD_KIND_DISARM_BANK
                                        ? k[i].want : CMD_GO);
        }
    }
}

TEST_CASE(a_count_that_moved_either_way_makes_a_drive_stale)
{
    static const uint32_t k_by[] = { 1u, 0xFFFFFFFFu, 0x7FFFFFFFu,
                                     0x80000000u };
    for (unsigned k = 0u; k < KINDS; ++k) {
        for (unsigned n = 0u; n < 32u; ++n) {
            cmd_t c = cmd_good(k_kinds[k], 9u);
            /* Before the drain, and in it: that one an ARM's alone. */
            cmd_counts_t at = n < 16u ? c.f.now : c.after.now;
            uint32_t *const now[] = { &at.stops, &at.lets_go, &at.resets,
                                      &at.errors };
            *now[n % 4u] += k_by[(n / 4u) % 4u];
            *(n < 16u ? &c.f.now : &c.after.now) = at;
            const unsigned held = n < 16u ? DRIVES : ARMS;
            CHECK_EQ(judge(&c), (held & K(k_kinds[k])) != 0u ? CMD_STALE
                                                             : CMD_GO);
        }
    }
}

TEST_CASE(three_kinds_arm)
{
    for (unsigned k = 0u; k < KINDS; ++k) {
        CHECK_EQ(cmd_kind_arms(k_kinds[k]), (ARMS & K(k_kinds[k])) != 0u);
    }
}

/** @brief What comes while a MOTOR ARM is on its way. */
typedef enum {
    COMES_NOTHING,
    COMES_ERROR_QUEUED,  /**< an error while the ARM waits in the queue    */
    COMES_ERROR_DRAIN,   /**< an error in the drain before it is applied   */
    COMES_STOP_DRAIN,    /**< a stop of the bench's own in that drain      */
} comes_t;

/** @brief The control task's side of one MOTOR ARM on a SAFE bench, with the
 *         arming policy itself: judged, applied, stepped for 1000ms.
 *  @return Whether the bench armed. */
static bool arms_with(comes_t what, uint32_t errors)
{
    static const uint32_t k_ask = 55u;
    arming_t a;
    uint32_t t = 1000u;
    arming_init(&a, t, 300u);
    arming_touch_seen(&a, t);
    cmd_facts_t f;
    memset(&f, 0, sizeof(f));
    f.kind = CMD_KIND_ARM_MOTOR;
    f.asked.stops = arming_stop_count(&a);
    f.asked.errors = errors;
    if (what == COMES_ERROR_QUEUED) {
        ++errors;           /* a SAFE bench: a supply goes off, no DISARM */
    }
    f.now = (cmd_counts_t){ arming_stop_count(&a), 0u, 0u, errors, 0u };
    cmd_verdict_t v = cmd_judge(&f, NULL);
    if (v == CMD_PUMP) {
        if (what == COMES_ERROR_DRAIN) {
            ++errors;
        } else if (what == COMES_STOP_DRAIN) {
            arming_stop(&a);
        }
        cmd_after_t after;
        memset(&after, 0, sizeof(after));
        after.now = (cmd_counts_t){ arming_stop_count(&a), 0u, 0u, errors, 0u };
        v = cmd_judge(&f, &after);
    }
    if (v == CMD_GO) {
        arming_request_arm_owner(&a, t, 1u, k_ask, ARMING_OWNER_MOTOR);
    } else {
        arming_refuse_ask(&a, k_ask);
    }
    bool armed = false;
    for (unsigned i = 0u; i < 200u; ++i) {
        t += 5u;
        arming_touch_seen(&a, t);
        armed = arming_step(&a, t) == ARMING_ACT_ARM || armed;
    }
    CHECK_EQ(arming_refused_ask(&a), armed ? 0u : k_ask);
    return armed;
}

TEST_CASE(nothing_arms_by_a_hold_before_an_error_or_a_stop)
{
    static const uint32_t k_errors[] = { 0u, 0xFFFFFFFFu };
    for (unsigned i = 0u; i < 2u; ++i) {
        CHECK(arms_with(COMES_NOTHING, k_errors[i]));
        CHECK(!arms_with(COMES_ERROR_QUEUED, k_errors[i]));
        CHECK(!arms_with(COMES_ERROR_DRAIN, k_errors[i]));
        CHECK(!arms_with(COMES_STOP_DRAIN, k_errors[i]));
    }
}

/** @brief What the reference model did with a command. */
typedef struct {
    cmd_verdict_t v;
    bool          pumped;   /**< it drained the driver's queue            */
    bool          refused;  /**< it refused an ARM's stamp                */
    bool          watch;    /**< it stored the watch's start              */
} ref_cmd_t;

/** @brief Reference: the drain's chain of refusals, in one pass.  The facts
 *         after the pump are read there and not before. */
static ref_cmd_t ref_command(const cmd_facts_t *f, const cmd_after_t *a)
{
    ref_cmd_t r = { CMD_GO, false, false, false };
    const bool motor = f->kind == CMD_KIND_ARM_MOTOR;
    const bool servo = f->kind == CMD_KIND_ARM_SERVO
                       || f->kind == CMD_KIND_ARM_BANK;
    const bool bank = f->kind == CMD_KIND_ARM_BANK
                      || f->kind == CMD_KIND_DISARM_BANK;
    const bool arms = motor || servo;
    const bool drives = arms || f->kind == CMD_KIND_DRIVE;

    if (drives && (f->asked.stops != f->now.stops
                   || f->asked.lets_go != f->now.lets_go
                   || f->asked.resets != f->now.resets
                   || f->asked.errors != f->now.errors)) {
        r.v = CMD_STALE;
        r.refused = arms;
        return r;
    }
    r.refused = arms;
    if (arms && f->held) {
        r.v = CMD_HELD;
        return r;
    }
    if (drives && f->moved) {
        r.v = CMD_MOVED;
        return r;
    }
    if (arms && f->node_off_late) {
        r.v = CMD_NODE_OFF_LATE;
        return r;
    }
    if (arms && f->programming) {
        r.v = CMD_PROGRAMMING;
        return r;
    }
    if (arms && servo && bank && !f->pass_ok) {
        r.v = CMD_PASS_OFF;
        return r;
    }
    if (arms && servo && !bank && f->fed) {
        r.v = CMD_FED;
        return r;
    }
    if (arms && f->updating) {
        r.v = CMD_UPDATE;
        return r;
    }
    if (arms && f->pairing) {
        r.v = CMD_PAIRING;
        return r;
    }
    if (arms && motor && f->no_meter) {
        r.v = CMD_NO_METER;
        return r;
    }
    if (arms) {
        r.pumped = true;
        if (f->asked.stops != a->now.stops
            || f->asked.lets_go != a->now.lets_go
            || f->asked.resets != a->now.resets
            || f->asked.errors != a->now.errors) {
            r.v = CMD_STALE;
            return r;
        }
        if (a->moved) {
            r.v = CMD_MOVED;
            return r;
        }
        if (!arm_watch_take_ok(a->touch.asked_gen, a->touch.now_gen,
                               a->touch.notice, a->touch.consumed)) {
            r.v = CMD_TOUCH;
            return r;
        }
    }
    if (f->kind == CMD_KIND_DISARM_BANK && f->owner != ARMING_OWNER_NONE
        && f->owner != ARMING_OWNER_RECEIVER) {
        r.v = CMD_NOT_OWNER;
        return r;
    }
    if (arms && bank && a->cancelled) {
        r.v = CMD_CANCELLED;
        return r;
    }
    r.refused = false;
    r.watch = arms;
    return r;
}

TEST_CASE(a_command_is_judged_as_the_reference_judges_it)
{
    unsigned seen[CMD_NOT_OWNER + 1] = { 0u };
    for (unsigned n = 0u; n < 600000u; ++n) {
        /* Every set of the ten flags for every kind, and every second round
         * without one. */
        const unsigned bits = (n & 1u) != 0u ? 0u : (n / 12u) % 1024u;
        cmd_facts_t f;
        memset(&f, 0, sizeof(f));
        f.kind = k_kinds[(n >> 1) % KINDS];
        f.owner = (arming_owner_t)pick(5u);
        f.asked = (cmd_counts_t){ count(), count(), count(), count(), count() };
        f.now = (cmd_counts_t){ moved(f.asked.stops), moved(f.asked.lets_go),
                                moved(f.asked.resets),
                                moved(f.asked.errors), count() };
        f.held = (bits & 1u) != 0u;
        f.node_off_late = (bits & 2u) != 0u;
        f.programming = (bits & 4u) != 0u;
        f.pass_ok = (bits & 8u) == 0u;
        f.fed = (bits & 16u) != 0u;
        f.updating = (bits & 32u) != 0u;
        f.pairing = (bits & 64u) != 0u;
        f.no_meter = (bits & 128u) != 0u;
        f.moved = one_in(16u);
        cmd_after_t a;
        memset(&a, 0, sizeof(a));
        a.now = f.now;
        if (one_in(8u)) {
            a.now = (cmd_counts_t){ moved(f.now.stops), moved(f.now.lets_go),
                                    moved(f.now.resets),
                                    moved(f.now.errors), count() };
        }
        a.touch = touch_any();
        a.cancelled = one_in(4u);
        a.moved = one_in(16u);

        /* As the glue asks: once, and again after the drain. */
        cmd_verdict_t v = cmd_judge(&f, NULL);
        const bool pumped = v == CMD_PUMP;
        if (pumped) {
            v = cmd_judge(&f, &a);
        }
        const ref_cmd_t want = ref_command(&f, &a);
        CHECK_EQ(v, want.v);
        CHECK_EQ(pumped, want.pumped);
        CHECK_EQ(v != CMD_GO && cmd_kind_arms(f.kind), want.refused);
        CHECK_EQ(pumped && v == CMD_GO, want.watch);
        ++seen[want.v];
    }
    for (unsigned v = 0u; v <= CMD_NOT_OWNER; ++v) {
        CHECK(v == CMD_PUMP ? seen[v] == 0u : seen[v] > 100u);
    }
}

/* A frame reads the count, takes the touch events, steps the screens.  The
 * stamp a frame hands out is older than each: an error between a hold's end
 * in one frame and its action in the next refuses the start. */
TEST_CASE(a_start_is_stamped_with_the_count_of_the_frame_before)
{
    cmd_asked_t a = { 0u, 0u };

    cmd_asked_step(&a, 7u, false);
    CHECK_EQ(a.asked, 0u);
    cmd_asked_step(&a, 7u, false);
    CHECK_EQ(a.asked, 7u);
    /* A touch, then an error, then the frame that takes the touch. */
    cmd_asked_step(&a, 8u, false);
    CHECK_EQ(a.asked, 7u);
    /* A hold ends in that frame; its action comes a frame later. */
    cmd_asked_step(&a, 9u, false);
    CHECK_EQ(a.asked, 8u);
    cmd_asked_step(&a, 9u, false);
    CHECK_EQ(a.asked, 9u);
    /* A run off that hold: it stands still to the run's end, and the first
     * frame after it knows the errors of the run. */
    cmd_asked_step(&a, 0xFFFFFFFFu, true);
    cmd_asked_step(&a, 0u, true);
    CHECK_EQ(a.asked, 9u);
    cmd_asked_step(&a, 0u, false);
    CHECK_EQ(a.asked, 0u);
}

int main(void)
{
    RUN(a_start_is_stamped_with_the_count_of_the_frame_before);
    RUN(each_reason_alone_refuses_an_on);
    RUN(of_two_reasons_an_on_names_the_first);
    RUN(a_count_that_moved_either_way_makes_an_on_stale);
    RUN(a_loss_notice_counts_up_to_half_the_range_ahead);
    RUN(both_supplies_judge_an_on_as_the_reference);
    RUN(each_reason_alone_refuses_whom_it_concerns_and_nobody_else);
    RUN(of_two_reasons_a_command_names_the_first_that_concerns_it);
    RUN(the_receivers_disarm_ends_its_own_arm_only);
    RUN(a_count_that_moved_either_way_makes_a_drive_stale);
    RUN(three_kinds_arm);
    RUN(nothing_arms_by_a_hold_before_an_error_or_a_stop);
    RUN(a_command_is_judged_as_the_reference_judges_it);
    return test_summary("cmd_judge");
}
