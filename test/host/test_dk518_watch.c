/**
 * @file test_dk518_watch.c
 * @brief The watch over the Guition JC3636K518C's touch controller
 *        (dk518_watch_step() in dk518_input.h), alone and with the still
 *        touch behind it.
 *
 * The failure this is about: a controller that fails again and again, or
 * for good, cancels every touch before its HOLD while the knob goes on
 * sending EVENT, so nothing takes an ARMED bench to SAFE.
 *
 * SPDX-License-Identifier: MIT
 */
#include <stdio.h>

#include "greatest.h"

#include "dialknob.h"
#include "dk518_input.h"

/** @brief The input task's period, ms. */
#define STEP 5u

/** @brief The clock of the case, started near its wrap. */
static uint32_t s_now;

/**
 * @brief Read every 20ms, as the input task does.
 * @param w      the watch
 * @param ok     every read works
 * @param ms     how long
 * @param resets added to: the resets it asked for
 */
static void watch(dk518_watch_t *w, bool ok, uint32_t ms, int *resets)
{
    for (uint32_t t = 0u; t < ms; t += 20u) {
        *resets += dk518_watch_step(w, ok, s_now);
        s_now += 20u;
    }
}

/* The touch is the knob's only way to SAFE.  A gap of 600ms is silent, the
 * reset 500ms into it comes first and repeats every 1,000ms; it answers
 * again 1,000ms after the last failed read of the gap. */
TEST_CASE(a_silent_controller_is_reset_and_switches_the_knob_off)
{
    dk518_watch_t w;
    int resets = 0;
    s_now = 0xFFFFFE00u;
    dk518_watch_init(&w);
    watch(&w, true, 2000u, &resets);
    CHECK_EQ(resets, 0);
    watch(&w, false, 500u, &resets);      /* the last at 480ms */
    CHECK_EQ(resets, 0);
    watch(&w, true, 4000u, &resets);
    watch(&w, false, 520u, &resets);
    CHECK_EQ(resets, 1);
    CHECK(!w.silent);
    watch(&w, true, 4000u, &resets);      /* the reset helped */
    CHECK(!w.silent);
    watch(&w, false, 600u, &resets);
    CHECK_EQ(resets, 2);
    CHECK(!w.silent);
    watch(&w, false, 20u, &resets);
    CHECK(w.silent);
    watch(&w, false, 2900u, &resets);     /* at 1,500 and 2,500ms */
    CHECK_EQ(resets, 5);
    CHECK(w.silent);
    watch(&w, true, 980u, &resets);
    CHECK(w.silent);
    watch(&w, true, 20u, &resets);
    CHECK(!w.silent);
    CHECK_EQ(resets, 5);
}

/* The second gap of 5 failed reads within 3,000ms is silent at once, and
 * for 1,200ms at least, over the panel's 1,000ms; a later one is not. */
TEST_CASE(a_second_gap_within_3s_is_silent_for_longer_than_the_panels_loss)
{
    dk518_watch_t w;
    int resets = 0;
    s_now = 0xFFFFFE00u;
    dk518_watch_init(&w);
    watch(&w, false, 100u, &resets);
    watch(&w, true, 2920u, &resets);
    watch(&w, false, 100u, &resets);      /* 3,020ms after the first */
    CHECK(!w.silent);
    watch(&w, true, 2900u, &resets);
    watch(&w, false, 80u, &resets);
    CHECK(!w.silent);
    watch(&w, false, 20u, &resets);       /* 3,000ms after the second */
    CHECK(w.silent);
    CHECK(DK518_WATCH_LEAST_MS > DK_LOST_MS);
    watch(&w, true, DK518_WATCH_LEAST_MS - 20u, &resets);
    CHECK(w.silent);
    watch(&w, true, 20u, &resets);
    CHECK(!w.silent);
    CHECK_EQ(resets, 0);
}

/** @brief How a failing controller answers. */
typedef struct {
    const char *name;  /**< for the report */
    uint32_t    good;  /**< reads that work, then */
    uint32_t    bad;   /**< reads that fail, over and over; both 0: */
    uint32_t    lives; /**< ms it answers after each reset; it starts
                            dead */
    bool        on;    /**< the knob stays on */
} part_t;

/** @brief What 30s with a resting finger gave. */
typedef struct {
    int      hold;    /**< HOLD sent, the knob on */
    int      other;   /**< any other gesture */
    uint32_t silence; /**< the longest silence, ms */
    uint32_t safe;    /**< when a HOLD or 1,000ms of silence came first */
} rest_t;

/**
 * @brief A finger rests on the glass for 30s: read every 20ms, stepped
 *        every STEP ms, a reset takes the task 60ms, as in dial_input.c.
 * @param p how the controller answers
 * @return what came of it
 */
static rest_t rest(const part_t *p)
{
    dk518_still_t s;
    dk518_glass_t g;
    dk518_watch_t w;
    rest_t r = { 0, 0, 0u, UINT32_MAX };
    uint32_t reads = 0u;
    uint32_t born = 0u;          /* the last reset; 0: none yet */
    uint32_t off = 0u;           /* silent since */
    uint32_t next = 0u;
    dk518_still_init(&s);
    dk518_glass_init(&g);
    dk518_watch_init(&w);
    for (uint32_t t = 5u; t < 30000u; t += STEP) {
        const uint32_t now = t;
        const bool was = w.silent;
        if (now >= next) {
            next = now + 20u;
            const uint32_t n = p->good + p->bad;
            const bool ok = n != 0u ? reads++ % n < p->good
                                    : born != 0u && now - born < p->lives;
            if (dk518_glass_read(&g, ok ? DK518_READ_DOWN : DK518_READ_FAIL,
                                 180, 180, now)) {
                dk518_still_lost(&s, now);
            }
            if (dk518_glass_again(&g)) {
                dk518_still_again(&s, 180, 180, now);
            }
            if (dk518_watch_step(&w, ok, now)) {
                t += 60u;
                born = t;
            }
        }
        const unsigned a = dk518_still_step(&s, g.down, g.x, g.y, 0, false,
                                            dk518_glass_ms(&g, now), NULL);
        if (w.silent && !was) {
            off = now;
        }
        if (w.silent && now - off > r.silence) {
            r.silence = now - off;
        }
        r.hold += !w.silent && (a & DIAL_BTN_HOLD) != 0u;
        r.other += (a & DIAL_BTN_PRESS) != 0u;
        if (r.safe == UINT32_MAX && (r.hold != 0 || r.silence > DK_LOST_MS)) {
            r.safe = now;
        }
    }
    return r;
}

/* However the controller fails, a resting finger switches the bench SAFE
 * within 3s: by its HOLD, or by a silence over the panel's 1,000ms. */
TEST_CASE(a_resting_finger_or_the_silence_always_gives_safe)
{
    static const part_t k_part[] = {
        { "dies 200ms after each reset", 0u, 0u, 200u, false },
        { "dies 800ms after each reset", 0u, 0u, 800u, false },
        { "40 good, 6 failed", 40u, 6u, 0u, false },
        { "5 good, 60 failed", 5u, 60u, 0u, false },
        { "4 good, 1 failed", 4u, 1u, 0u, true },
        { "always good", 1u, 0u, 0u, true },
        { "never good", 0u, 1u, 0u, false },
        { "1 good, 5 failed", 1u, 5u, 0u, false },
        { "1 good, 4 failed", 1u, 4u, 0u, true },
        { "60 good, 5 failed", 60u, 5u, 0u, false },
        { "160 good, 25 failed", 160u, 25u, 0u, true },
    };
    for (size_t i = 0u; i < sizeof k_part / sizeof k_part[0]; ++i) {
        const rest_t r = rest(&k_part[i]);
        const bool safe = r.safe <= 3000u
                          && r.other == 0
                          && (r.silence == 0u) == k_part[i].on
                          && (r.hold != 0 || r.silence > DK_LOST_MS);
        if (!safe) {
            printf("%s: %d HOLD, %d PRESS, silent %ums, SAFE at %ums\n",
                   k_part[i].name, r.hold, r.other, (unsigned)r.silence,
                   (unsigned)r.safe);
        }
        CHECK(safe);
    }
}

int main(void)
{
    RUN(a_silent_controller_is_reset_and_switches_the_knob_off);
    RUN(a_second_gap_within_3s_is_silent_for_longer_than_the_panels_loss);
    RUN(a_resting_finger_or_the_silence_always_gives_safe);
    return test_summary("dk518_watch");
}
